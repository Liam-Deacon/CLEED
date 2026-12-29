"""Experimental fits of atomic coordinates. See the fitting page for the two comparison conventions."""

from __future__ import annotations

import json
import math
import re
import tempfile
import warnings
from collections.abc import Callable, Mapping, Sequence
from dataclasses import asdict, dataclass, field, replace
from hashlib import sha256
from pathlib import Path

import numpy as np

from .files import Curves, InputFile, PathType
from .mixtures import _read_control
from .programs import CleedError, find_program, r_factor
from .symmetry import Symmetry


@dataclass(frozen=True)
class Parameter:
    """A coordinate variable. Bounds, starting value and simplex step use the named unit."""

    name: str
    unit: str
    value: float
    bounds: tuple[float, float]
    step: float
    fixed: bool = False

    def __post_init__(self):
        low, high = self.bounds
        if not self.name or not self.unit or not all(map(math.isfinite, (low, high, self.value, self.step))):
            raise ValueError("a parameter needs a name, unit and finite numbers")
        if not low <= self.value <= high or (low == high and not self.fixed) or self.step <= 0:
            raise ValueError(f"check the bounds, value and step of {self.name}")


@dataclass(frozen=True)
class Group:
    """Terms (atom from zero, axis, angstrom per parameter unit) moved by the same parameter."""

    parameter: str
    terms: Sequence[tuple[int, str, float]]

    @classmethod
    def height(cls, parameter: str, symmetry: Symmetry, atom: int) -> Group:
        """Move the height of an overlayer atom and all its symmetry partners together, in angstrom."""
        partners = symmetry._group.over.partner  # the same images as symmetry._search_lines
        if not 0 <= atom < partners.shape[1]:
            raise ValueError("no such overlayer atom")
        images = np.flatnonzero(partners[:, atom].any(axis=0))
        return cls(parameter, tuple((int(i), "z", 1.0) for i in images))


@dataclass(frozen=True)
class Beam:
    """One comparison at the common shift. R, control weight and contribution to total R are dimensionless."""

    beam: str
    value: float
    points: int
    weight: float
    contribution: float


@dataclass(frozen=True)
class Result:
    """One evaluated structure. R is dimensionless, shift_ev is in eV and intensity scale is undetermined."""

    values: tuple[float, ...]
    factor: str
    total: float
    beams: tuple[Beam, ...]
    shift_ev: float
    warnings: tuple[str, ...]
    calls: int
    solver: str
    inputs: dict[str, str]
    _setup: dict = field(repr=False)
    driver: dict | None = None
    scale: None = None

    @property
    def points(self) -> int:
        """Total number of compared samples, counted separately for each beam."""
        return sum(beam.points for beam in self.beams)

    def to_record(self) -> dict:
        """Return a detached JSON object with input text, settings, coordinates, eV and dimensionless scores."""
        data = asdict(self)
        setup = data.pop("_setup")
        return json.loads(json.dumps({**setup, **data, "points": self.points}, allow_nan=False))


def _checked(curves: Curves) -> Curves:
    if not isinstance(curves, Curves):
        raise ValueError("expected Curves")
    arrays = (curves.energy, curves.beams, curves.intensity)
    if any(np.iscomplexobj(a) or np.ma.is_masked(a) for a in arrays):
        raise ValueError("expected real samples without missing values")
    energy, beams, intensity = (np.asarray(a, dtype=float) for a in arrays)
    if (energy.ndim != 1 or len(energy) < 2 or not np.isfinite(energy).all() or not (np.diff(energy) > 0).all()
            or beams.ndim != 2 or not len(beams) or beams.shape[1] != 2 or not np.isfinite(beams).all()
            or len(set(map(tuple, beams))) != len(beams)
            or intensity.shape != (len(energy), len(beams)) or not np.isfinite(intensity).all() or (intensity < 0).any()):
        raise ValueError("invalid energies, beams or intensities in Curves")
    return Curves(energy, [tuple(map(float, beam)) for beam in beams], intensity)


def _smooth_y(intensity: np.ndarray, step: float, vi: float) -> np.ndarray:
    """Imre et al., J. Phys. Condens. Matter 38, 105001 (2026), pp. 8–9, equations (9)–(12)."""
    # Work in E/vi and relative intensities. Multiply both arguments of y2 by curvature squared
    # to avoid division by a small second derivative at an inflection point.
    peak = intensity.max(axis=0)
    samples = intensity / np.where(peak > 0, peak, 1.0)
    middle = samples[1:-1]
    slope = (samples[2:] - samples[:-2]) * (0.5 * vi / step)
    curvature = np.diff(samples, n=2, axis=0) * (vi / step) ** 2
    scaled = 4 * (middle * curvature - 0.5 * slope**2) + 0.15 * curvature**2
    y2 = np.divide(scaled, np.hypot(scaled, curvature**2), out=np.zeros_like(scaled),
                   where=(curvature > 0) & (scaled > 0))
    norm = np.hypot(np.hypot(middle, 2 * slope), y2 * curvature)
    return np.divide(slope, norm, out=np.zeros_like(slope), where=norm > 0) / vi


def _smooth(reference: Curves, curves: Curves, vi: float) -> tuple[float, float, tuple[Beam, ...]]:
    energy = reference.energy
    if (len(energy) < 4 or not np.array_equal(energy, curves.energy)
            or not np.allclose(np.diff(energy), energy[1] - energy[0], rtol=1e-10, atol=0)):
        raise ValueError("rs needs at least four points on the same uniform energy grid")
    if set(curves.beams) != set(reference.beams):
        raise ValueError("rs needs the same beam indices")
    order = [curves.beams.index(beam) for beam in reference.beams]
    measured, theory = (_smooth_y(table, energy[1] - energy[0], vi)
                        for table in (reference.intensity, curves.intensity[:, order]))
    # Trapezoids on the common interior. The constant energy step cancels in the ratio.
    weights = np.ones(len(measured))
    weights[[0, -1]] = 0.5
    numerator = weights @ (measured - theory) ** 2
    denominator = weights @ (measured**2 + theory**2)
    if (denominator == 0).any():
        raise ValueError("rs is undefined for two curves without structure")
    norm = denominator.sum()
    parts = tuple(Beam(f"({h:g},{k:g})", float(n / d), len(weights), 1.0, float(n / norm))
                  for (h, k), n, d in zip(reference.beams, numerator, denominator))
    return float(numerator.sum() / norm), 0.0, parts


def _control(path: Path) -> dict:
    return {"control": path.read_text("latin-1"),
            "files": {str(file.relative_to(path.parent)): file.read_text("latin-1")
                      for file, _, _ in _read_control(path)}}


def _pendry(reference: Path | Curves, curves: Curves, vi: float, shift: tuple) -> tuple[float, float, tuple[Beam, ...]]:
    with tempfile.TemporaryDirectory(prefix="cleed-") as folder:
        work = Path(folder)
        if isinstance(reference, Curves):
            lines = []
            for i, (h, k) in enumerate(reference.beams):
                np.savetxt(work / f"{i}.dat", np.c_[reference.energy, reference.intensity[:, i]])
                lines.append(f"ef={i}.dat:ti=({h},{k}):wt=1.")
            reference = work / "fit.ctr"
            reference.write_text("\n".join(lines) + "\n", encoding="ascii")
        options = ["-v", str(vi), "-s", ",".join(map(str, shift)), "-w", str(work / "iv")]
        result = r_factor(reference, curves, options=options)
        parts = []
        for i, (_, name, weight) in enumerate(_read_control(reference), 1):
            if weight == 0:
                continue
            path = work / f"iv.{i:02d}e"
            if not path.exists():
                raise CleedError(f"no comparison for beam {name}")
            lines = path.read_text("latin-1").splitlines()
            match = re.match(r"# indiv\. Rp = (\S+)", lines[1]) if len(lines) > 1 else None
            if not match:
                raise CleedError(f"missing Pendry factor for beam {name}")
            # crfac writes an empty line between disjoint ranges. Never count gaps in the weight.
            points, span, previous = 0, 0.0, None
            for line in lines:
                if line.startswith("#"):
                    continue
                if not line.strip():
                    previous = None
                    continue
                energy = float(line.split()[0])
                if previous is not None:
                    span += energy - previous
                points += 1
                previous = energy
            parts.append((name, float(match[1]), points, weight, span * weight))
        norm = sum(part[-1] for part in parts)
        if not 0 < norm < math.inf:
            raise CleedError("no usable Pendry comparison")
        beams = tuple(Beam(name, value, points, weight, value * amount / norm)
                      for name, value, points, weight, amount in parts)
        return result.value, result.shift, beams


class Objective:
    """Compare calculate(surface) with a control file or Curves. Potential and shifts are in eV.

    The solver identity must include its version. Give additional inputs and options as text or
    immutable references. The budget is shared by all evaluations, including failed calculations.
    """

    def __init__(
        self, surface: InputFile, parameters: Sequence[Parameter], groups: Sequence[Group],
        calculate: Callable[[InputFile], Curves], reference: PathType | Curves, *,
        solver: str, inputs: Mapping[str, str], budget: int, factor: str = "rp", vi: float = 4.0,
        shift: tuple[float, float, float] | None = None,
    ):
        if not solver.strip() or type(budget) is not int or budget <= 0 or not 0 < vi < math.inf:
            raise ValueError("supply a solver identity, a positive integer budget and a positive potential")
        if factor not in ("rp", "rs"):
            raise ValueError("choose one R factor, rp or rs")
        self.parameters = tuple(replace(p, bounds=tuple(p.bounds)) for p in parameters)
        self.groups = tuple(Group(g.parameter, tuple(map(tuple, g.terms))) for g in groups)
        names = {p.name for p in self.parameters}
        if len(names) != len(self.parameters) or names != {g.parameter for g in self.groups}:
            raise ValueError("each distinct parameter needs a group")
        self._surface = surface.copy()
        count = len(surface.atoms)
        for group in self.groups:
            if not group.terms or not any(w for _, _, w in group.terms):
                raise ValueError("an empty group cannot move")
            for atom, axis, weight in group.terms:
                if (type(atom) is not int or not 0 <= atom < count or axis not in ("x", "y", "z")
                        or not math.isfinite(weight)):
                    raise ValueError("invalid atom, axis or weight")
        if factor == "rs" and (shift is not None or not isinstance(reference, Curves)):
            raise ValueError("rs takes unshifted Curves on a common grid")
        if factor == "rp":
            if shift is None:
                shift = (-10.0, 10.0, 0.5)
            shift = tuple(map(float, shift))
            first, last, step = shift
            if not all(map(math.isfinite, shift)) or first > last or step <= 0:
                raise ValueError("invalid shift range or step")
        if isinstance(reference, Curves):
            reference = _checked(reference)
            self._reference = Curves(reference.energy.copy(), list(reference.beams), reference.intensity.copy())
            data = dict(energy=reference.energy.tolist(), beams=np.asarray(reference.beams).tolist(),
                        intensity=reference.intensity.tolist())
        else:
            self._reference = Path(reference).absolute()
            data = _control(self._reference)
        self._calculate, self._factor = calculate, factor
        self._vi, self._shift = vi, shift
        self._solver, self._inputs = solver, dict(inputs)
        self.budget, self.calls = budget, 0
        self._setup = dict(schema="cleed.fit/1", surface=str(surface), reference=data, budget=budget,
                           parameters=[asdict(p) for p in self.parameters], groups=[asdict(g) for g in self.groups],
                           vi=vi, shift=shift)
        if factor == "rp":
            self._setup["crfac_sha256"] = sha256(Path(find_program("crfac")).read_bytes()).hexdigest()

    def _structure(self, values: Sequence[float]) -> InputFile:
        if len(values) != len(self.parameters):
            raise ValueError("supply one value per parameter, including fixed parameters")
        changes = {}
        for p, value in zip(self.parameters, values):
            if not p.bounds[0] <= value <= p.bounds[1] or (p.fixed and value != p.value):
                raise ValueError(f"invalid value of {p.name}")
            changes[p.name] = value - p.value
        surface = self._surface.copy()
        atoms = surface.atoms
        moved = {}
        for group in self.groups:
            for atom, axis, weight in group.terms:
                key = atom, axis
                moved[key] = moved.get(key, getattr(atoms[atom], axis)) + weight * changes[group.parameter]
        for (atom, axis), coordinate in moved.items():
            if coordinate != getattr(atoms[atom], axis):
                surface.move(atom, **{axis: coordinate})
        return surface

    def __call__(self, values: Sequence[float]) -> Result:
        """Evaluate one vector in parameter units. A failed trial consumes a call and raises."""
        if self.calls >= self.budget:
            raise CleedError("fit budget exhausted")
        self.calls += 1
        values = tuple(map(float, values))
        with warnings.catch_warnings(record=True) as caught:
            warnings.simplefilter("always")
            curves = _checked(self._calculate(self._structure(values)))
            if self._factor == "rp":
                if isinstance(self._reference, Path) and _control(self._reference) != self._setup["reference"]:
                    raise CleedError("the control file or measured data changed during the fit")
                total, shift, parts = _pendry(self._reference, curves, self._vi, self._shift)
            else:
                total, shift, parts = _smooth(self._reference, curves, self._vi)
        if (not parts or not 0 <= total <= 2 or not math.isfinite(shift)
                or any(not 0 <= b.value <= 2 or b.points < 2 or not 0 < b.weight < math.inf for b in parts)):
            raise CleedError("invalid R factor or beam comparison")
        return Result(values, self._factor, total, parts, shift, tuple(str(w.message) for w in caught),
                      self.calls, self._solver, self._inputs.copy(), self._setup)


def _simplex(objective: Objective, start: Sequence[float], tolerance: float) -> Result:
    """Ordinary Nelder-Mead with bounds, in the units of each parameter."""
    initial = objective(start)
    vertices = [initial]
    for i, p in enumerate(objective.parameters):
        if p.fixed:
            continue
        point = list(start)
        low, high = p.bounds
        direction = 1 if high - start[i] >= start[i] - low else -1
        point[i] = min(high, max(low, start[i] + direction * p.step))
        vertices.append(objective(point))

    if len(vertices) == 1:
        return initial
    # Arithmetic on a simplex face can round even a constant coordinate away from its starting value.
    low, high = np.array([(p.value, p.value) if p.fixed else p.bounds for p in objective.parameters]).T

    def trial(point):
        return objective(np.clip(point, low, high))

    while True:
        vertices.sort(key=lambda result: result.total)
        best, worst = vertices[0], vertices[-1]
        points = np.array([v.values for v in vertices])
        if np.max(abs(points - points[0])) <= tolerance:
            return best
        centre = points[:-1].mean(axis=0)
        delta = centre - points[-1]
        reflected = trial(centre + delta)
        if reflected.total < best.total:
            expanded = trial(centre + 2 * delta)
            vertices[-1] = min(reflected, expanded, key=lambda result: result.total)
        elif reflected.total < vertices[-2].total:
            vertices[-1] = reflected
        else:
            outside = reflected.total < worst.total
            contracted = trial(centre + (0.5 if outside else -0.5) * delta)
            if contracted.total < min(reflected.total, worst.total):
                vertices[-1] = contracted
            else:
                vertices[1:] = [trial((points[0] + point) / 2) for point in points[1:]]


def fit(objective: Objective, starts: Sequence[Sequence[float]], *, tolerance: float = 1e-5) -> Result:
    """Return the lowest R from the supplied simplex starts. Tolerance is the spread in parameter units."""
    starts = [tuple(map(float, start)) for start in starts]
    if not starts or not 0 < tolerance < math.inf:
        raise ValueError("give at least one start and a positive tolerance")
    best = min((_simplex(objective, start, tolerance) for start in starts), key=lambda result: result.total)
    return replace(best, calls=objective.calls, driver=dict(method="simplex", starts=starts, tolerance=tolerance))
