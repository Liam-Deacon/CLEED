"""Experimental fits of atomic coordinates, vibrations and named solver parameters."""

from __future__ import annotations

import inspect
import json
import math
import re
import warnings
from collections.abc import Callable, Mapping, Sequence
from dataclasses import asdict, dataclass, field, replace
from hashlib import sha256
from pathlib import Path

import numpy as np

from . import core
from ._fit_curves import Beam, checked, compare, control
from .files import _NUMBER, Curves, InputFile, PathType
from .programs import CleedError, CleedWarning, find_program
from .symmetry import Symmetry, _line_direction


@dataclass(frozen=True)
class Parameter:
    """A fit variable. Bounds, starting value and simplex step use the named unit."""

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


def _index(value, size):
    """Whether value is an integer from zero to size - 1. True and False are no numbers of atoms."""
    return isinstance(value, int) and not isinstance(value, bool) and 0 <= value < size


def _partners(symmetry, atom):
    partner = symmetry._group.over.partner
    if not _index(atom, partner.shape[1]):
        raise ValueError("no such overlayer atom")
    return partner[:, atom]


def _plane(symmetry, atom):
    # Like symmetry._search_lines, change from lattice to Cartesian coordinates.
    partner = _partners(symmetry, atom)
    group = symmetry._group
    turns = np.array([np.linalg.solve(group.unit, w @ group.unit)[:2, :2] for w, _ in group.operations])
    # Averaging the operations fixing the site projects onto the allowed displacements.
    projection = turns[partner[:, atom]].mean(axis=0)
    rank = round(np.trace(projection))
    if rank == 1:
        directions = [_line_direction(projection)]
    else:
        directions = np.eye(2)[:rank]
    return partner, turns, tuple(tuple(map(float, d)) for d in directions)


@dataclass(frozen=True)
class Group:
    """
    Terms (atom from zero, x/y/z/dr1, angstrom per parameter unit) moved by the same parameter.

    Each changed dr1 is rounded once to 12 decimal places in angstrom before checking its sign.
    """

    parameter: str
    terms: Sequence[tuple[int, str, float]]
    relative: bool = False

    @classmethod
    def height(cls, parameter: str, symmetry: Symmetry, atom: int) -> Group:
        """Move the height of an overlayer atom and all its symmetry partners together, in angstrom."""
        images = np.flatnonzero(_partners(symmetry, atom).any(axis=0))
        others = tuple((int(i), "z", 1.0) for i in images if i != atom)
        return cls(parameter, ((int(atom), "z", 1.0), *others))

    @staticmethod
    def directions(symmetry: Symmetry, atom: int) -> tuple[tuple[float, float], ...]:
        """Allowed in-plane unit vectors (x, y), dimensionless. A rotation axis gives an empty tuple."""
        return _plane(symmetry, atom)[2]

    @classmethod
    def in_plane(cls, parameter: str, symmetry: Symmetry, atom: int, direction: int = 0) -> Group:
        """Displace an atom in angstrom along one of directions (from zero) and move its partners."""
        partner, turns, directions = _plane(symmetry, atom)
        if not directions:
            raise ValueError(f"atom {atom} is on a rotation axis and has no in-plane displacement")
        if not _index(direction, len(directions)):
            raise ValueError(f"atom {atom} has {len(directions)} in-plane direction(s), numbered from zero")
        terms = []
        for image in np.flatnonzero(partner.any(axis=0)):
            # Several operations can give the same image. Count its displacement once.
            turn = turns[partner[:, image]].mean(axis=0)
            for axis, weight in zip("xy", directions[direction] @ turn):
                if abs(weight) > 1e-12:
                    terms.append((int(image), axis, float(weight)))
        return cls(parameter, tuple(terms), relative=True)


@dataclass(frozen=True)
class End:
    """Best valid values in parameter units and dimensionless R from one start, or None before any success."""

    values: tuple[float, ...] | None
    total: float | None
    calls: int
    reason: str
    points: int = 0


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
    ends: tuple[End, ...] = ()

    @property
    def points(self) -> int:
        """Total number of compared samples, counted separately for each beam."""
        return sum(beam.points for beam in self.beams)

    def to_record(self) -> dict:
        """Return a detached JSON object with input text, settings, coordinates, eV and dimensionless scores."""
        data = asdict(self)
        setup = data.pop("_setup")
        return json.loads(json.dumps({**setup, **data, "points": self.points}, allow_nan=False))


class FitError(CleedError):
    """An incomplete fit. The best result and per-start ends use the original parameter units."""

    def __init__(self, message, best=None, ends=()):
        super().__init__(message)
        self.best, self.ends = best, ends


class _Budget(CleedError):
    pass


def _dr1(surface, atom, value=None):
    """Read or replace a single isotropic amplitude in angstrom, preserving the rest of the line."""
    number, _, places = surface._atom_lines()[atom]
    line = surface.lines[number]
    if not line.lstrip().lower().startswith("po:"):
        raise ValueError("dr1 fits need overlayer atoms (po:)")
    end = places[-1][1]
    kind = re.match(r"\s*([^\s#]*)", line[end:])
    if kind[1] != "dr1":
        raise ValueError(f"atom {atom} needs dr1, found {kind[1] or 'no vibration'}")
    match = _NUMBER.match(line, end + kind.end())
    if not match or not re.match(r"\s*(?:[#!]|$)", line[match.end():]):
        raise ValueError(f"atom {atom} needs one dr1 amplitude in angstrom")
    original = float(match[1])
    amplitude = original if value is None else value
    if not 0 <= amplitude < math.inf:
        raise ValueError(f"atom {atom} needs a finite, nonnegative dr1 amplitude in angstrom")
    if value is not None and (value != original or match[1].startswith("-")):
        surface.lines[number] = line[:match.start(1)] + str(value or 0) + line[match.end(1):]
    return amplitude


class Objective:
    """Compare calculate(surface, values) against a control file or Curves. Potential and shifts are in eV.

    Give the solver identity including version and identify the other inputs. List parameters used
    only by the solver in free. The budget covers attempted evaluations, including failed ones.
    """

    def __init__(
        self, surface: InputFile, parameters: Sequence[Parameter], groups: Sequence[Group],
        calculate: Callable[[InputFile, dict[str, float]], Curves], reference: PathType | Curves, *,
        solver: str, inputs: Mapping[str, str],
        budget: int, factor: str = "rp", vi: float = 4.0, shift: tuple[float, float, float] = (-10.0, 10.0, 0.5),
        free: Sequence[str] = (),
    ):
        if not solver.strip() or type(budget) is not int or budget <= 0 or not 0 < vi < math.inf:
            raise ValueError("supply a solver identity, a positive integer budget and a positive potential")
        if factor not in ("rp", "rs"):
            raise ValueError("choose one R factor, rp or rs")
        shift = tuple(map(float, shift))
        first, last, step = shift
        if not all(map(math.isfinite, shift)) or first > last or step <= 0:
            raise ValueError("invalid shift range or step")
        self.parameters = tuple(replace(p, bounds=tuple(p.bounds)) for p in parameters)
        self.groups = tuple(replace(g, terms=tuple(map(tuple, g.terms))) for g in groups)
        names = {p.name: p.value for p in self.parameters}
        moved = {g.parameter for g in self.groups}
        if (len(names) != len(self.parameters) or len(set(free)) != len(free)
                or moved & set(free) or names.keys() != moved | set(free)):
            raise ValueError("each distinct parameter needs a group or a name in free")
        self._surface = surface.copy()
        atoms = surface.atoms
        self._initial = {}
        for group in self.groups:
            if not any(w for _, _, w in group.terms):
                raise ValueError("an empty group cannot move")
            for atom, axis, weight in group.terms:
                if not _index(atom, len(atoms)) or axis not in ("x", "y", "z", "dr1") or not math.isfinite(weight):
                    raise ValueError("invalid atom, axis or weight")
                self._initial[atom, axis] = _dr1(surface, atom) if axis == "dr1" else getattr(atoms[atom], axis)
            atom, axis, weight = group.terms[0]
            if not group.relative and (weight != 1 or names[group.parameter] != self._initial[atom, axis]):
                raise ValueError(f"{group.parameter} must start at the first coordinate with weight 1, or use relative=True")
        contract = "calculate(surface, values) must take two required positional arguments"
        try:
            args = tuple(inspect.signature(calculate).parameters.values())
        except (TypeError, ValueError) as error:
            raise TypeError(contract) from error
        if len(args) != 2 or any(p.default is not p.empty or p.kind not in (p.POSITIONAL_ONLY, p.POSITIONAL_OR_KEYWORD)
                                 for p in args):
            raise TypeError(contract)
        self._calculate = calculate
        if isinstance(reference, Curves):
            ref = checked(reference, theory=False)
            self._reference = Curves(ref.energy.copy(), ref.beams, ref.intensity.copy())
            data = dict(energy=ref.energy.tolist(), beams=ref.beams, intensity=ref.intensity.tolist())
            program = {"core_sha256": sha256(Path(core.find_library()).read_bytes()).hexdigest()}
        else:
            self._reference = Path(reference).absolute()
            data = control(self._reference)
            program = {"crfac_sha256": sha256(Path(find_program("crfac")).read_bytes()).hexdigest()}
        self._factor, self._vi, self._shift = factor, vi, shift
        self._solver, self._inputs = solver, dict(inputs)
        self._coverage = None
        self.budget, self.calls = budget, 0
        self._setup = dict(schema="cleed.fit/2", surface=str(surface), reference=data, budget=budget,
                           parameters=[asdict(p) for p in self.parameters], groups=[asdict(g) for g in self.groups],
                           free=list(free), vi=vi, shift=shift, **program)

    def _structure(self, values: Sequence[float]) -> InputFile:
        if len(values) != len(self.parameters):
            raise ValueError("supply one value per parameter, including fixed parameters")
        changes = {}
        for p, value in zip(self.parameters, values):
            if not p.bounds[0] <= value <= p.bounds[1] or (p.fixed and value != p.value):
                raise ValueError(f"invalid value of {p.name}")
            changes[p.name] = value - p.value
        surface = self._surface.copy()
        moved, amplitudes = {}, {}
        for group in self.groups:
            for atom, axis, weight in group.terms:
                key = atom, axis
                delta = weight * changes[group.parameter]
                if axis == "dr1":
                    amplitudes.setdefault(atom, [self._initial[key]]).append(delta)
                else:
                    moved[key] = moved.get(key, self._initial[key]) + delta
        for atom, terms in amplitudes.items():
            if any(terms[1:]):
                _dr1(surface, atom, round(math.fsum(terms), 12))
        for (atom, axis), coordinate in moved.items():
            if coordinate != self._initial[atom, axis]:
                surface.move(atom, **{axis: coordinate})
        return surface

    def __call__(self, values: Sequence[float]) -> Result:
        """Evaluate one vector in parameter units. A failed trial consumes a call and raises."""
        notices = {}
        try:
            result = self._evaluate(values, notices)
        except Exception:
            _finish(None, notices)
            raise
        return _finish(result, notices)

    def _evaluate(self, values, notices):
        if self.calls >= self.budget:
            raise _Budget("fit budget exhausted")
        self.calls += 1
        values = tuple(map(float, values))
        structure = self._structure(values)
        named = {p.name: v for p, v in zip(self.parameters, values)}
        try:
            with warnings.catch_warnings(record=True) as caught:
                warnings.simplefilter("always")
                curves = checked(self._calculate(structure, named), theory=True)
                if isinstance(self._reference, Path) and control(self._reference) != self._setup["reference"]:
                    raise CleedError("the control file or measured data changed during the fit")
                total, shift, parts, coverage = compare(
                    self._reference, curves, self._factor, self._vi, self._shift, self._coverage
                )
                first, last, step = self._shift
                if first != last and (shift <= first or shift + step > last + 1e-6):
                    warnings.warn("energy shift at the edge of the search range", CleedWarning, stacklevel=2)
        finally:
            notices.update((str(item.message), item.category) for item in caught)
        if (not parts or not 0 <= total <= 2 or not math.isfinite(shift)
                or any(not 0 <= b.value <= 2 or b.points < 2 or not 0 < b.weight < math.inf for b in parts)):
            raise CleedError("invalid R factor or beam comparison")
        if self._coverage is None:
            self._coverage = coverage
        return Result(values, self._factor, total, parts, shift, (),
                      self.calls, self._solver, self._inputs.copy(), self._setup)


def _finish(result, notices, ends=(), failure=None):
    """Finish the record before warning filters can turn a diagnostic into an exception."""
    score = "no R, 0 points" if result is None else f"R={result.total:.6g}, {result.points} points"
    if ends and result is not None:
        score = "best " + score
    messages = tuple(f"{message} ({score})" for message in notices)
    if result is not None:
        result = replace(result, warnings=messages, ends=ends)
    if failure is not None:
        failure.best, failure.ends = result, ends
        if isinstance(failure, KeyboardInterrupt):
            raise failure
    try:
        for message, category in zip(messages, notices.values()):
            warnings.warn(message, category, stacklevel=3)
    except Warning as error:
        error.result = error.best = result
        error.ends = ends
        if failure is not None:
            raise failure from error
        raise
    if failure is not None:
        raise failure
    return result


def _simplex(evaluate, parameters, start: Sequence[float], tolerance: float) -> np.ndarray:
    """Run bounded Nelder-Mead and return the final steps in parameter units."""
    initial = evaluate(start)
    vertices = [initial]
    for i, p in enumerate(parameters):
        if p.fixed:
            continue
        point = list(start)
        low, high = p.bounds
        direction = 1 if high - start[i] >= start[i] - low else -1
        point[i] = min(high, max(low, start[i] + direction * p.step))
        vertices.append(evaluate(point))

    if len(vertices) == 1:
        return np.zeros(len(parameters))
    # Arithmetic on a simplex face can round even a constant coordinate away from its starting value.
    low, high = np.array([(p.value, p.value) if p.fixed else p.bounds for p in parameters]).T

    def trial(point):
        return evaluate(np.clip(point, low, high))

    while True:
        vertices.sort(key=lambda result: result.total)
        best, worst = vertices[0], vertices[-1]
        points = np.array([v.values for v in vertices])
        steps = np.max(abs(points - points[0]), axis=0)
        if max(steps) <= tolerance:
            return steps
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


def fit(objective: Objective, starts: Sequence[Sequence[float]], *, tolerance: float = 1e-5, search=None) -> Result:
    """Minimise R from separate starts. Tolerance is the final spread in parameter units.

    The default is a bounded simplex. Alternatively, supply a function
    search(evaluate, parameters, start, tolerance). Call evaluate(point) for each trial
    and minimise its Result.total. Return one finite, non-negative final extent per
    parameter in its unit, zero for fixed values. An extent above tolerance means
    an "early" stop. The custom record stores search.driver under "metadata".
    Retries raise the first evaluation error or interrupt without another calculation,
    and fit handles it as soon as the search returns or raises.

    A failed evaluation ends that start. FitError carries the partial result on exhaustion or
    when no start finished. Each end records the best valid point, including interrupted starts.
    """
    starts = [tuple(map(float, start)) for start in starts]
    if not starts or not 0 < tolerance < math.inf:
        raise ValueError("give at least one start and a positive tolerance")
    if search is None:
        driver = dict(method="simplex", starts=starts, tolerance=tolerance)
    else:
        if not callable(search):
            raise TypeError("search must be callable")
        # Snapshot settings before the first trial, including any nested lists.
        metadata = json.loads(json.dumps(getattr(search, "driver", {}), allow_nan=False))
        driver = dict(method="custom", starts=starts, tolerance=tolerance, metadata=metadata)
    parameters = objective.parameters
    size = 1 + sum(not p.fixed for p in parameters)
    ends, first_scores, notices = [], [], {}
    best = failure = None

    def evaluate(point):
        nonlocal local, previous, steps
        result = objective._evaluate(point, notices)
        if previous is not None:
            steps = np.abs(np.subtract(result.values, previous))
        previous = result.values
        if len(initial) < size:
            initial.append(result.total)
        if local is None or result.total < local.total:
            local = result
        return result

    def guarded(point):
        nonlocal stopped
        if stopped is not None:
            raise stopped
        try:
            return evaluate(point)
        except BaseException as error:
            stopped = error
            raise

    for start in starts:
        before, local, initial = objective.calls, None, []
        previous, steps = None, np.zeros(len(parameters))
        reason = "tolerance" if size > 1 else "fixed"
        try:
            if search is None:
                steps = _simplex(evaluate, parameters, start, tolerance)
            else:
                stopped = None
                try:
                    returned = search(guarded, parameters, start, tolerance)
                finally:
                    if stopped is not None:
                        raise stopped
                extent = np.asarray(returned, dtype=float)
                if local is None:
                    raise ValueError("a search must evaluate at least one point")
                if extent.shape != steps.shape or not np.all(np.isfinite(extent) & (extent >= 0)):
                    raise ValueError("return a finite non-negative extent for each parameter")
                if any(p.fixed and width != 0 for p, width in zip(parameters, extent)):
                    raise ValueError("a fixed parameter must have zero extent")
                steps = extent
                if np.any(steps > tolerance):
                    reason = "early"
        except (_Budget, KeyboardInterrupt) as stop:
            reason = "interrupted" if isinstance(stop, KeyboardInterrupt) else "budget"
            failure = stop if reason == "interrupted" else FitError(str(stop))
        except Exception as error:
            reason = f"{type(error).__name__}: {error}"
            notices[f"start {len(ends) + 1} stopped: {reason}"] = CleedWarning
        calls = objective.calls - before
        if initial:
            first_scores.append(initial[0])
        if search is None and size > 1 and len(initial) == size and len(set(initial)) == 1:
            notices["all initial simplex points have the same R. Does the solver read the structure?"] = CleedWarning
        if local is None:
            ends.append(End(None, None, calls, reason))
        else:
            ends.append(End(local.values, local.total, calls, reason, local.points))
            if best is None or local.total < best.total:
                best = local
            for p, value, step in zip(parameters, local.values, steps):
                if not p.fixed and min(value - p.bounds[0], p.bounds[1] - value) <= step:
                    notices[f"{p.name} is within one step of a bound"] = CleedWarning
        if failure is not None:
            ends.extend(End(None, None, 0, reason) for _ in starts[len(ends):])
            break
    if len(first_scores) > 1 and len(set(first_scores)) == 1:
        notices["all starts have the same initial R. Does the solver read the structure?"] = CleedWarning
    places = [end.values for end in ends if end.reason in ("tolerance", "fixed")]
    limits = [max(tolerance, 0.1 * p.step) for p in parameters]
    if len(places) > 1 and np.any(np.ptp(places, axis=0) > limits):
        notices["starts ended at different parameter values"] = CleedWarning
    if not places and failure is None:
        failure = FitError(f"all starts failed: {ends[0].reason}")
    if best is not None:
        best = replace(best, calls=objective.calls, driver=driver)
    return _finish(best, notices, tuple(ends), failure)
