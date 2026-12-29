"""A surface with several structures side by side: fractions of the area, fitted to the measured curves.

Domains which are larger than the coherence length of the electrons add their intensities, not their amplitudes.
"""

from __future__ import annotations

import argparse
import math
import re
import sys
import warnings
from collections.abc import Sequence
from dataclasses import dataclass
from itertools import combinations_with_replacement, permutations, product
from pathlib import Path

import numpy as np

from .files import _SAME_BEAM, Curves, PathType, read_lines
from .programs import CleedError, CleedWarning, RFactor, r_factor

KINDS = ("rp", "r1", "r2", "rb", "rs")

_FINEST = 1e-6  # last step of the shares
_GRID = 2000  # number of mixtures before the refinement
_STARTS = 2  # number of them which are refined for each shift
_ROUND = 1e-6  # like E_ROUND of crfac
_EXISTS = 1e-10  # a beam begins with this intensity, ZERO_TOLERANCE of crfac


@dataclass
class Mixture:
    """Result of :func:`mix`. All lists have the sequence of the structures."""

    fractions: np.ndarray  #: fraction of the area for each structure, the sum is 1
    #: for each structure the pieces (lowest, highest) of the fractions with an R factor up to R + var(R), only for ``rp``
    ranges: list[list[tuple[float, float]]] | None
    r_factor: RFactor  #: result of ``crfac`` for the mixture
    alone: list[RFactor | None]  #: the same for each structure alone, ``None`` if ``crfac`` cannot compare it
    compared: list[int]  #: number of lines of the control file which are compared for each structure alone
    absent: list[list[tuple[float, float]]]  #: beams of the control file which the lattice of a structure does not have
    without: np.ndarray  #: R factor of the best mixture without this structure, ``inf`` if only this one has some beams
    steps: np.ndarray  #: fractions for ``profile``
    profile: np.ndarray  #: best R factor (a row for each structure) if its fraction has the value of ``steps``
    curves: Curves  #: the curves of the mixture

    @property
    def var(self) -> float:
        """The error of the R factor, var(R) = R sqrt(8 Vi / range)."""
        return self.r_factor.value * self.r_factor.rr


def _has(beams: np.ndarray, beam: Sequence[float]) -> bool:
    """Whether a file has this beam. The names in the files have six digits, those of the control file can have less."""
    return bool((abs(beams - beam).sum(axis=1) <= 1e-3).any())


def _reduced(vectors: Sequence[np.ndarray]) -> np.ndarray:
    """At most two short vectors with the same lattice: take shorter ones off a longer one, again and again."""
    vectors = list(vectors)
    while True:
        vectors = sorted((vector for vector in vectors if abs(vector).sum() > 1e-3), key=np.linalg.norm)
        for number, vector in enumerate(vectors):
            shorter = [vector - np.dot(n, vectors[:number]) for n in product((-1, 0, 1), repeat=number) if number]
            best = min(shorter, key=np.linalg.norm, default=vector)
            if np.linalg.norm(best) < np.linalg.norm(vector) - 1e-5:
                vectors[number] = best
                break
        else:
            return np.array(vectors).reshape(-1, 2)


def _outside(beam: np.ndarray, lattice: np.ndarray) -> float:
    """Distance of a beam from the next point of the lattice."""
    return abs(beam - np.rint(beam @ np.linalg.pinv(lattice)) @ lattice).sum()


def _lattice(beams: np.ndarray) -> np.ndarray:
    """Two vectors of the reciprocal lattice to which all these beams belong."""
    lattice = np.empty((0, 2))
    for beam in beams:
        if _outside(beam, lattice) > 1e-3:
            lattice = _reduced([*lattice, beam])
    return lattice


def _can_make(beams: np.ndarray, beam: np.ndarray) -> bool:
    """Whether a beam belongs to the reciprocal lattice of these beams, also if it is outside of their range."""
    return bool(_outside(beam, _lattice(beams)) <= _SAME_BEAM)


def _common(structures: Sequence[Curves]) -> tuple[np.ndarray, np.ndarray]:
    """All beams, and their intensities as an array (structure, energy, beam).

    The intensity is 0 if the lattice of a structure does not have the beam, and nan if only its file does not have it.
    """
    energy = structures[0].energy
    for number, curves in enumerate(structures[1:], 2):
        if curves.energy.shape != energy.shape or abs(curves.energy - energy).max() > 0.01:
            raise ValueError(
                f"structure {number} has other energies ({_energies(curves.energy)}) than the first one "
                f"({_energies(energy)}): calculate all with the same ei, ef and es"
            )
    beams = np.empty((0, 2))
    for curves in structures:
        beams = np.vstack([beams, *(beam for beam in np.array(curves.beams, dtype=float) if not _has(beams, beam))])
    intensity = np.zeros((len(structures), len(energy), len(beams)))
    for number, curves in enumerate(structures):
        own = np.array(curves.beams, dtype=float)
        missing = []
        for column, beam in enumerate(beams):
            if _has(own, beam):
                intensity[number, :, column] = curves.intensity[:, abs(own - beam).sum(axis=1).argmin()]
            else:
                missing.append(column)
        lattice = _lattice(own) if missing else own
        intensity[number][:, [column for column in missing if _outside(beams[column], lattice) <= _SAME_BEAM]] = np.nan
    return beams, intensity


def _energies(energy: np.ndarray) -> str:
    return f"{energy[0]:g} to {energy[-1]:g} eV, {len(energy)} values"


def combine(structures: Sequence[Curves], fractions: Sequence[float]) -> Curves:
    """The curves of a surface with known fractions of several structures.

    A structure has the intensity 0 for a beam which its lattice does not have. Beams which are only missing in one of
    the files, for example because it was calculated for a smaller range, are left out.
    """
    fractions = np.array(fractions, dtype=float)
    if len(fractions) != len(structures) or not (fractions >= 0).all() or not 0 < fractions.sum() < np.inf:
        raise ValueError("one fraction for each structure is needed: not negative, and at least one of them above 0")
    beams, intensity = _common(structures)
    mixed = np.tensordot(fractions / fractions.sum(), intensity, axes=1)
    complete = ~np.isnan(mixed).any(axis=0)
    return Curves(
        structures[0].energy.copy(), [tuple(map(float, beam)) for beam in beams[complete]], mixed[:, complete]
    )


# ---------------------------------------------------------------- the files of crfac

_NUMBER = r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"
_KEYS = re.compile(r"ef=\s*([^:]*)|ti=((?:(?![ \t]+(?:#|\w\w=))[^:#])*)|wt=\s*([^\s:#]*)|(#)")
_TERM = re.compile(
    rf"\s*([-+]?)\s*(?:({_NUMBER})\s*\*)?\s*\(\s*({_NUMBER})\s*,\s*({_NUMBER})\s*\)\s*(?:\*\s*({_NUMBER}))?\s*"
)


def _read_control(path: Path) -> list[tuple[Path, str, float]]:
    """File of the experiment, list of beams and weight for each line."""
    result = []
    for line in read_lines(path):
        if not line.strip() or line.startswith("#"):
            continue
        file, beams, weight = "", "", "1"
        for match in _KEYS.finditer(line):
            if match[4]:
                break  # a comment
            file, beams, weight = match[1] or file, match[2] or beams, match[3] or weight
        if not (file and beams):
            raise ValueError(f'"ef=" or "ti=" missing in {path}: {line}')
        result.append((path.parent / file.rstrip(), beams, float(weight)))
    if not result:
        raise ValueError(f"no curves in {path}")
    return result


def _read_experiment(path: Path) -> np.ndarray:
    """Energies and intensities, sorted, with the average for equal energies."""
    rows = []
    for line in read_lines(path):
        words = re.split(r"[\s#,;]+", line.strip())
        if not line.startswith("#") and len(words) > 1:
            try:
                rows.append((float(words[0]), float(words[1])))
            except ValueError:
                continue
    if len(rows) < 2:
        raise ValueError(f"{len(rows)} data points in {path}")
    energy, intensity = np.array(rows).T
    energy, where, count = np.unique(energy, return_inverse=True, return_counts=True)
    return np.array([energy, np.bincount(where.ravel(), intensity) / count])


def _average(
    text: str, structures: Sequence[Curves], beams: np.ndarray, intensity: np.ndarray, used: set[int]
) -> np.ndarray:
    """The sum of beams of one line of the control file, for each structure (rows).

    ``beams`` and ``intensity`` are those of :func:`_common`. ``used`` gets the numbers of the beams.
    """
    result, end, found = np.zeros(intensity.shape[:2]), 0, False
    while end < len(text):
        match = _TERM.match(text, end)
        if not match or (end > 0 and not match[1]):
            raise ValueError(f'"ti={text}" is not a list of beams like (1,0)*0.5+(0,1)*0.5')
        end = match.end()
        beam = np.array([float(match[3]), float(match[4])])
        distance = abs(beams - beam).sum(axis=1)
        values = intensity[:, :, distance.argmin()]
        if distance.min() <= _SAME_BEAM + 1e-12:
            short = np.isnan(values).any(axis=1)
        else:
            short = np.array([_can_make(np.array(curves.beams, dtype=float), beam) for curves in structures])
        if short.any():
            raise ValueError(
                f"the beam ({match[3]},{match[4]}) is not in the file of structure {short.argmax() + 1}, although its "
                "lattice has this beam: calculate it up to a higher energy, or compare the names of the beams"
            )
        if distance.min() > _SAME_BEAM + 1e-12:
            message = f"no structure has the beam ({match[3]},{match[4]}) of the control file"
            warnings.warn(message, CleedWarning, stacklevel=4)
            continue
        used.add(int(distance.argmin()))
        factor = float(match[2] or 1) * float(match[5] or 1) * (-1 if match[1] == "-" else 1)
        result += factor * values
        found = True
    if not found:
        raise ValueError(f'no structure has one of the beams "ti={text}"')
    if (result < 0).any():
        raise ValueError(f'the sum of the beams "ti={text}" has negative intensities')
    return result


# ------------------------------------------------- the calculation of crfac for many mixtures


def _without_zeros(experiment: np.ndarray) -> np.ndarray:
    """cr_prepare: two or more zeros in a row at an end of a measured curve mean "not measured", a single one is a value."""
    used = np.flatnonzero(experiment[1])
    if not len(used):
        return experiment[:, :0]
    first, last = used[0], used[-1] + 1
    return experiment[:, 0 if first == 1 else first : last + 1 if last == experiment.shape[1] - 1 else last]


def _pieces(energy: np.ndarray, vi: float) -> list[slice]:
    """cr_prepare: the parts of a curve between its gaps. A single point between two gaps is left out."""
    steps = np.diff(energy)
    gaps = np.flatnonzero(steps > max(3 * np.median(steps), 2 * vi) + _ROUND) + 1
    ends = [0, *gaps.tolist(), len(energy)]
    return [slice(begin, end) for begin, end in zip(ends, ends[1:]) if end - begin > 1]


def _smooth(energy: np.ndarray, values: np.ndarray, width: float) -> np.ndarray:
    """cr_lorentz: average with a Lorentzian. ``values`` can have several rows."""
    if width < 0.1:
        return values
    result = values.copy()
    reach = width * math.sqrt(1 / 0.001 - 1)
    for i, centre in enumerate(energy):
        part = slice(np.searchsorted(energy, centre - reach), np.searchsorted(energy, centre + reach, "right"))
        if part.stop - part.start > 1:
            weight = np.gradient(energy[part]) / ((energy[part] - centre) ** 2 + width**2)
            result[..., i] = values[..., part] @ weight / weight.sum()
    return result


def _second_derivatives(x: np.ndarray, y: np.ndarray) -> np.ndarray:
    """cr_spline: natural cubic spline."""
    step, second = np.diff(x), np.zeros_like(y)
    right = 6 * np.diff(np.diff(y) / step)
    diagonal = 2 * (step[:-1] + step[1:])
    for k in range(1, len(diagonal)):
        factor = step[k] / diagonal[k - 1]
        diagonal[k] -= factor * step[k]
        right[..., k] -= factor * right[..., k - 1]
    for k in reversed(range(len(diagonal))):
        second[..., k + 1] = (right[..., k] - step[k + 1] * second[..., k + 2]) / diagonal[k]
    return second


def _interpolate(x: np.ndarray, y: np.ndarray, second: np.ndarray, at: np.ndarray) -> np.ndarray:
    """cr_splint"""
    at = np.clip(at, x[0], x[-1])
    high = np.clip(np.searchsorted(x, at), 1, len(x) - 1)
    low = high - 1
    step = x[high] - x[low]
    a, b = (x[high] - at) / step, (at - x[low]) / step
    return (
        a * y[..., low]
        + b * y[..., high]
        + ((a**3 - a) * second[..., low] + (b**3 - b) * second[..., high]) * step**2 / 6
    )


class _Prepared:
    """The curves on the common energies, if the calculated ones begin at the points ``begins`` (one for each pair).

    The intensities of a mixture are F T, with the fractions F and the intensities T of the structures. Smoothing and
    splines are linear, so they are done only once for each structure. The points of all shifts and all pairs of curves
    are one long row. Each pair at one shift is a part of it, and a gap in a curve divides this part into pieces. The names
    in the comments are those of functions of crfac.
    """

    def __init__(
        self,
        pairs: Sequence[tuple[np.ndarray, np.ndarray, float]],
        energy: np.ndarray,
        kind: str,
        vi: float,
        shifts: np.ndarray,
        step: float,
        begins: Sequence[int],
    ):
        self.kind, self.vi = kind, vi
        prepared = []
        for (experiment, theory, weight), begin in zip(pairs, begins):
            both = []
            for x, y in ((experiment[0], experiment[1:]), (energy[begin:], theory[:, begin:])):
                curve = []
                for piece in _pieces(x, vi):
                    smooth = _smooth(x[piece], y[:, piece], vi / 2)
                    curve.append((x[piece], smooth, _second_derivatives(x[piece], smooth)))
                both.append(curve)
            prepared.append((list(product(*both)), weight))
        measured, calculated, distance, sizes, counts, weights = [], [], [], [], [], []
        self.parts = [0]  # the parts of shift i are parts[i] to parts[i + 1]
        for shift in shifts:
            for both, weight in prepared:
                total, common = 0, 0.0
                for experiment, theory in both:  # cr_mklide
                    low = max(experiment[0][0], theory[0][0] + shift)
                    length = min(experiment[0][-1], theory[0][-1] + shift) - low
                    if length <= _ROUND:
                        continue
                    count = max(1, math.ceil(length / step - _ROUND))
                    points = low + np.arange(count + 1) * length / count
                    measured.append(_interpolate(*experiment, points))
                    calculated.append(_interpolate(*theory, points - shift))
                    distance.append(length / count)
                    sizes.append(count + 1)
                    total, common = total + count + 1, common + length
                if total:
                    counts.append(total)
                    weights.append(common * weight)
            self.parts.append(len(counts))
        if not counts:
            return
        self.weights, self.counts = np.array(weights), np.array(counts)
        self.start = np.append(0, np.cumsum(counts))
        self.begin = np.append(0, np.cumsum(sizes))  # first point of each piece
        self.distance = np.repeat(distance, sizes)
        self.width = self.distance.copy()  # cr_width: the steps to the neighbours, half of them for each point
        self.width[self.begin[:-1]] /= 2
        self.width[self.begin[1:] - 1] /= 2
        self.measured = self._linear(np.concatenate(measured, axis=1))
        self.calculated = self._linear(np.concatenate(calculated, axis=1))

    def _linear(self, values: np.ndarray) -> list[np.ndarray]:
        """What the R factor needs and what is linear in the intensities."""
        last = self.begin[1:] - 1
        if self.kind == "rp":  # cr_rp: average and slope between a point and the next one
            following = np.roll(values, -1, axis=1)
            result = [(values + following) / 2, (following - values) / self.distance]
            for array in result:
                array[:, last] = 0
            return result
        if self.kind == "rs":  # cr_rs_derivatives
            before, following = np.roll(values, 1, axis=1), np.roll(values, -1, axis=1)
            slope = (following - before) / (2 * self.distance)
            bend = (following - 2 * values + before) / self.distance**2
            first = self.begin[:-1]
            slope[:, first] = ((following - values) / self.distance)[:, first]
            slope[:, last] = ((values - before) / self.distance)[:, last]
            bend[:, first] = bend[:, last] = 0
            return [values, slope, bend]
        return [values]

    def _y(self, arrays: Sequence[np.ndarray], last: np.ndarray) -> np.ndarray:
        """The Y function between a point and the next one."""
        if self.kind == "rp":
            value, slope = arrays
            return _divide(value * slope, value**2 + (self.vi * slope) ** 2)
        value, slope, bend = arrays
        square = value**2 + (2 * self.vi * slope) ** 2  # cr_rs_y
        inverse = _divide(1.0, bend)
        y1 = 4 / self.vi**2 * (value * inverse - (slope * inverse) ** 2 / 2) + 0.15
        square += np.where((bend > 0) & (y1 > 0), y1**2 / (1 + y1**2) * self.vi**4 * bend**2, 0)
        y = _divide(slope, np.sqrt(square))
        y[:, :-1] = (y[:, :-1] + y[:, 1:]) / 2
        y[:, last] = 0
        return y

    def _parts(self, fractions: np.ndarray, first: int, last: int) -> np.ndarray:
        """R factor of each pair (columns) from part ``first`` to ``last``, nan if two curves cannot be compared."""
        points = slice(self.start[first], self.start[last])
        start, counts = self.start[first:last] - points.start, self.counts[first:last]
        with np.errstate(all="ignore"):  # numpy 2.0 warns on macOS for each product of matrices, without a reason
            theory = [fractions @ array[:, points] for array in self.calculated]
        measured = [array[:, points] for array in self.measured]

        def total(values: np.ndarray) -> np.ndarray:
            return np.add.reduceat(values, start, axis=1)

        def spread(values: np.ndarray) -> np.ndarray:
            return np.repeat(values, counts, axis=1)

        if self.kind in ("rp", "rs"):
            ends = self.begin[(self.begin > points.start) & (self.begin <= points.stop)] - points.start - 1
            y, y_measured = self._y(theory, ends), self._y(measured, ends)
            step = self.distance[points]  # each piece has its own
            return _divide(total((y - y_measured) ** 2 * step), total((y**2 + y_measured**2) * step), np.nan)
        (t,), (e,) = theory, measured
        if self.kind == "rb":  # cr_rb
            product = _divide(total(e * t), np.sqrt(total(t**2) * total(e**2)), np.nan)
            return (1 - product) / (1 - 0.666667)
        width = self.width[points]
        sums = [np.where(abs(total(x)) > 1e-12 * total(abs(x)), total(x), np.nan) for x in (width * e, width * t)]
        difference = e - spread(sums[0] / sums[1]) * t
        if self.kind == "r1":  # cr_r1
            return total(width * abs(difference)) / abs(sums[0])
        return total(width * difference**2) / total(width * e**2)  # cr_r2

    def values(self, fractions: np.ndarray, shifts: Sequence[int]) -> np.ndarray:
        """R factors for each mixture (rows) and each of these shifts (columns), ``inf`` without common energies."""
        result = np.full((len(fractions), len(shifts)), np.inf)
        for column, shift in enumerate(shifts):
            first, last = self.parts[shift], self.parts[shift + 1]
            if first == last:
                continue
            size = max(1, int(1e6 / (self.start[last] - self.start[first])))
            for row in range(0, len(fractions), size):
                parts = self._parts(fractions[row : row + size], first, last)
                weights = np.where(np.isnan(parts), 0, self.weights[first:last])
                total = (np.nan_to_num(parts) * weights).sum(axis=1)
                result[row : row + size, column] = _divide(total, weights.sum(axis=1), np.inf)
        return result


class _Comparison:
    """R factors of many mixtures with the same measured curves.

    ``pairs`` has the measured curve (energy and intensity), the calculated ones (a row for each structure) and the
    weight of each line of the control file. As in ``crfac``, the curve of a mixture begins at the first energy with an
    intensity. This can be another energy for each mixture, so there can be more than one :class:`_Prepared`.
    """

    def __init__(
        self,
        pairs: Sequence[tuple[np.ndarray, np.ndarray, float]],
        energy: np.ndarray,
        kind: str,
        vi: float,
        shift: tuple[float, float, float],
    ):
        first, last, self.step = shift
        self.shifts = first + np.arange(math.floor((last - first) / self.step + _ROUND) + 1) * self.step
        self.energy, self.kind, self.vi = energy, kind, vi
        pairs = [(_without_zeros(experiment), theory, weight) for experiment, theory, weight in pairs]
        exists = [theory > _EXISTS for _, theory, _ in pairs]
        self.pairs = [
            pair
            for pair, has in zip(pairs, exists)
            if has.any(axis=0).argmax() < len(energy) - 1 and has.any() and pair[0].shape[1] > 1
        ]
        if not self.pairs:
            raise CleedError("there is nothing to compare: no measured beam has an intensity in both curves")
        self.makes = np.array([(theory > _EXISTS).any(axis=1) for _, theory, _ in self.pairs]).T
        self.theory = np.concatenate([theory for _, theory, _ in self.pairs], axis=1)
        # what each structure adds to a measured curve, compared with the brightest one
        means = np.array([theory.mean(axis=1) for _, theory, _ in self.pairs])
        self.brightness = (means / means.max(axis=1, keepdims=True)).mean(axis=0)
        self.prepared: dict[tuple[int, ...], _Prepared] = {}

    def values(self, fractions: np.ndarray, shifts: Sequence[int] | None = None) -> np.ndarray:
        """R factors for each mixture (rows) and each shift (columns, all if ``shifts`` is not given).

        It is ``inf`` for a mixture which has no intensity at all for one of the measured beams. ``crfac`` leaves this
        beam out, so the result would not be comparable with that of other mixtures.
        """
        shifts = range(len(self.shifts)) if shifts is None else shifts
        result = np.full((len(fractions), len(shifts)), np.inf)
        with np.errstate(all="ignore"):  # numpy 2.0 warns on macOS for each product of matrices, without a reason
            exists = (fractions @ self.theory).reshape(len(fractions), len(self.pairs), -1) > _EXISTS
        begins = np.where(exists.any(axis=2), exists.argmax(axis=2), len(self.energy))
        if (begins == begins[0]).all():  # the usual case, and much faster than np.unique
            cases, which = begins[:1], np.zeros(len(begins), dtype=int)
        else:
            cases, which = np.unique(begins, axis=0, return_inverse=True)
        for number, case in enumerate(cases):
            if case.max() < len(self.energy) - 1:
                key = tuple(case.tolist())
                if key not in self.prepared:
                    self.prepared[key] = _Prepared(
                        self.pairs, self.energy, self.kind, self.vi, self.shifts, self.step, key
                    )
                chosen = which.ravel() == number
                result[chosen] = self.prepared[key].values(fractions[chosen], shifts)
        return result

    def best(self, fractions: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
        """R factor of each mixture for its best shift, and the number of this shift."""
        values = self.values(fractions)
        return values.min(axis=1), values.argmin(axis=1)


def _divide(a: np.ndarray, b: np.ndarray, otherwise: float = 0.0) -> np.ndarray:
    """a / b, or another number where b is 0."""
    with np.errstate(divide="ignore", invalid="ignore"):
        return np.where(b > 0, a / np.where(b > 0, b, 1), otherwise)


# --------------------------------------------------------------------------------- the fit


def _simplex(count: int, points: int) -> tuple[np.ndarray, float]:
    """Equally spaced mixtures of ``count`` structures, not more than ``points``, and the distance between them."""
    steps = 1
    while steps < 400 and math.comb(steps + count, count - 1) <= points:
        steps += 1
    chosen = np.array(list(combinations_with_replacement(range(count), steps)))
    return np.array([(chosen == number).sum(axis=1) for number in range(count)]).T / steps, 1 / steps


class _Search:
    """The best mixture, and the best one with a given fraction of one structure.

    The search moves shares of the intensity, not of the area: s_i = f_i b_i / sum(f_j b_j), where b_i is the brightness
    of a structure. So the steps are also fine enough if one structure is a hundred times brighter than another one.
    """

    def __init__(self, comparison: _Comparison, count: int):
        self.comparison, self.count = comparison, count
        grid, self.step = _simplex(count, _GRID)
        inside = np.random.default_rng(0).dirichlet(np.ones(count), 500 if count > 4 else 0)
        equal = np.array([np.full(count, 1 / count), comparison.brightness / comparison.brightness.sum()])
        grid = np.vstack([equal, grid, inside])  # equal shares and equal fractions are always refined
        self.grid = self.area(grid)
        values = comparison.values(self.grid)
        self.values = values.min(axis=1)
        if not np.isfinite(self.values).any():
            raise CleedError(
                "there is nothing to compare: the measured and the calculated curves have no common energies"
            )
        found = []
        for shift, column in enumerate(values.T):
            starts: list[int] = []
            for number in column.argsort(kind="stable"):
                if len(starts) == _STARTS or not np.isfinite(column[number]):
                    break
                if all(abs(grid[number] - grid[other]).sum() > 2.5 * self.step for other in starts):
                    starts.append(number)
            if starts:
                found += [self.refine(grid[number], shift, 0.1, 1e-3) for number in (0, 1, *starts)]
        found.sort(key=lambda result: result[0])
        self.minima: list[tuple[float, np.ndarray]] = []  # R factor and shares, at least one for each shift
        self.lowest = np.full(len(comparison.shifts), np.inf)  # R factor of the best mixture for each shift
        self.value = np.inf
        for number, (_, shares, shift) in enumerate(found):
            if number < 8 or np.isinf(self.lowest[shift]):
                self.keep(*self.refine(shares, shift, 1e-3, _FINEST))

    def keep(self, value: float, shares: np.ndarray, shift: int) -> None:
        """Remember this minimum."""
        self.minima.append((value, shares))
        self.lowest[shift] = min(value, self.lowest[shift])
        if value < self.value:
            self.value, self.shares = value, shares

    @property
    def fractions(self) -> np.ndarray:
        """Fractions of the area for the best mixture."""
        return self.area(self.shares[None])[0]

    def area(self, shares: np.ndarray, fixed: tuple[int, float] | None = None) -> np.ndarray:
        """Fractions of the area. If one is ``fixed`` (number and fraction), the shares are those of the others."""
        number, fraction = fixed or (0, 0.0)
        brightness = self.comparison.brightness
        fractions = shares / (np.delete(brightness, number) if fixed else brightness)
        fractions = fractions / fractions.sum(axis=1, keepdims=True) * (1 - fraction)
        return np.insert(fractions, number, fraction, axis=1) if fixed else fractions

    def refine(
        self, shares: np.ndarray, shift: int, step: float, finest: float, fixed: tuple[int, float] | None = None
    ) -> tuple[float, np.ndarray, int]:
        """The next local minimum for this shift: R factor, shares and shift.

        Moves a part of the intensity from one structure to another one, always the best of all these moves. If no move
        is better, the part is halved.
        """
        count = len(shares)
        moves = np.array(
            [[(k == to) - (k == source) for k in range(count)] for to, source in permutations(range(count), 2)]
        )
        value = self.comparison.values(self.area(shares[None], fixed), [shift])[0, 0]
        while len(moves) and step > finest:
            amount = np.minimum(step, (shares * (moves < 0)).sum(axis=1))
            trials = np.maximum(0, shares + amount[:, None] * moves)[amount > 0]
            values = self.comparison.values(self.area(trials, fixed), [shift])[:, 0]
            if values.min() < value - 1e-13:
                value, shares = values.min(), trials[values.argmin()]
            else:
                step /= 2
        return float(value), shares, shift

    def best_with(self, number: int, fraction: float, shifts: Sequence[int] | None = None) -> float:
        """The best R factor in which structure ``number`` has this fraction, the others are fitted again."""
        if self.count == 1:
            return self.value if fraction == 1 else np.inf
        shifts = range(len(self.comparison.shifts)) if shifts is None else shifts
        fixed = (number, fraction)
        grid, step = _simplex(self.count - 1, 100)
        close = [np.delete(shares, number) for value, shares in self.minima if value <= 2 * self.value]
        others = [shares / shares.sum() for shares in close if shares.any()]
        grid = np.vstack([grid, np.full(self.count - 1, 1 / (self.count - 1)), *others])
        values = self.comparison.values(self.area(grid, fixed), shifts)
        if self.count == 2 or not np.isfinite(values).any():
            return float(values.min())
        starts: list[tuple[int, int]] = []
        for row, column in zip(*np.unravel_index(values.argsort(axis=None, kind="stable"), values.shape)):
            if len(starts) == 3 or not np.isfinite(values[row, column]):
                break
            if all(abs(column - c) > 1 or abs(grid[row] - grid[r]).sum() > 2.5 * step for r, c in starts):
                starts.append((row, column))
        finest = 1e-4 if self.value > 1e-3 else _FINEST  # the error bars are very short if R is nearly 0
        value, shares, shift = min(
            (self.refine(grid[row], shifts[column], step, finest, fixed) for row, column in starts), key=lambda r: r[0]
        )
        if value < self.value - 1e-9:  # better than the first search
            area = self.area(shares[None], fixed)[0] * self.comparison.brightness
            self.keep(*self.refine(area / area.sum(), shift, 1e-2, _FINEST))
        return value

    def pieces(self, number: int, limit: float, known: dict[float, float]) -> list[tuple[float, float]]:
        """The fractions whose best R factor is not above ``limit``, as pieces (lowest, highest).

        ``known`` has the best R factor for some fractions, and gets more of them.
        """
        if self.count == 1:
            return [(1.0, 1.0)]
        shifts = np.flatnonzero(self.lowest <= 1.05 * limit + 1e-6)  # the others are above the limit in any case

        def value(fraction: float) -> float:
            if fraction not in known:
                known[fraction] = self.best_with(number, fraction, shifts)
            return known[fraction]

        shares = np.linspace(0, 1, 21)[:, None] * (np.arange(self.count) == number)
        others = np.where(np.arange(self.count) == number, 0, self.shares)
        others = others / others.sum() if others.sum() else (np.arange(self.count) != number) / (self.count - 1)
        shares = shares + (1 - shares[:, [number]]) * others
        for fraction in (*np.linspace(0, 1, 21), *self.area(shares)[:, number]):
            if min(abs(fraction - other) for other in known) > 0.1 * min(fraction, 1 - fraction):
                value(float(fraction))
        for lowest, minimum in self.minima:  # there can be one with quite other fractions at another shift
            if lowest <= limit:
                fraction = float(self.area(minimum[None])[0, number])
                known[fraction] = min(lowest, known.get(fraction, np.inf))
        if self.count == 2:
            known.update(zip(self.grid[:, number].tolist(), self.values.tolist()))
        places = sorted(known)
        for a, b, c in zip(places, places[1:], places[2:]):  # a short piece or a short gap between these places
            sign = 1 if value(b) > limit else -1
            if (
                sign * value(b) <= min(sign * value(a), sign * value(c))
                and min(value(a), value(c)) * sign > limit * sign
            ):
                for _ in range(12):
                    if sign * value(b) <= sign * limit and sign > 0 or value(b) > limit and sign < 0:
                        break
                    middle = (a + b) / 2 if b - a > c - b else (b + c) / 2
                    if sign * value(middle) < sign * value(b):
                        a, b, c = (a, middle, b) if middle < b else (b, middle, c)
                    else:
                        a, c = (middle, c) if middle < b else (a, middle)
        allowed = {fraction: r <= limit for fraction, r in known.items()}
        allowed.update({float(fraction): True for fraction in self.grid[self.values <= limit, number]})

        def border(inside: float, outside: float) -> float:
            begin = inside
            while abs(outside - inside) > 1e-6 + min(0.002, 0.05 * min(inside, 1 - inside), 0.1 * abs(inside - begin)):
                middle = (inside + outside) / 2
                if value(middle) <= limit:
                    inside = middle
                else:
                    outside = middle
            return inside

        places, result = sorted(allowed), []
        for before, place in zip([None, *places], places):
            if allowed[place] and (before is None or not allowed[before]):
                result.append([place if before is None else border(place, before), place])
            elif allowed[place]:
                result[-1][1] = place
            elif before is not None and allowed[before]:
                result[-1][1] = border(before, place)
        return [(low, high) for low, high in result]


def mix(
    control: PathType,
    structures: Sequence[Curves | PathType],
    *,
    kind: str = "rp",
    vi: float = 4.0,
    shift: tuple[float, float, float] = (-10.0, 10.0, 0.5),
) -> Mixture:
    """Find the fractions of several structures which give the lowest R factor.

    ``control`` is the control file of ``crfac`` with the measured curves. ``structures`` are calculated curves or
    result files (``.res``) with the same energies. ``kind``, ``vi`` and ``shift`` are the options ``-r``, ``-v`` and
    ``-s`` of ``crfac``. The shift of the energy is the same for all structures. The R factor of the result comes from
    ``crfac``.

    It is a ``ValueError`` if two structures have the same curves, or if a beam is missing in a file although the
    lattice of this structure has it. If the lattice does not have the beam, its intensity is 0.
    """
    first, last, step, vi = map(float, (*shift, vi))
    if kind not in KINDS:
        raise ValueError(f"unknown R factor {kind!r}, possible are {', '.join(KINDS)}")
    if not (0 < vi < np.inf and 0 < step < np.inf and -np.inf < first <= last < np.inf):
        raise ValueError(
            "the potential and the step of the shifts must be positive, and the last shift not below the first"
        )
    if not structures:
        raise ValueError("there is no structure")
    control = Path(control)
    structures = [curves if isinstance(curves, Curves) else Curves.read(curves) for curves in structures]
    count = len(structures)
    beams, intensity = _common(structures)
    used: set[int] = set()
    pairs = [
        (_read_experiment(file), _average(text, structures, beams, intensity, used), weight)
        for file, text, weight in _read_control(control)
        if weight != 0
    ]
    if not pairs:
        raise ValueError(f"all weights (wt=) are 0 in {control}")
    _refuse_unknown([theory for _, theory, _ in pairs])

    search = _Search(_Comparison(pairs, structures[0].energy, kind, vi, (first, last, step)), count)
    steps = np.linspace(0, 1, 11)
    profile = np.array([[search.best_with(number, fraction) for fraction in steps] for number in range(count)])

    options = ["-v", repr(vi), "-s", f"{first!r},{last!r},{step!r}"]
    known = [dict(zip(steps.tolist(), row)) for row in profile.tolist()]
    while True:
        best, fractions = search.value, search.fractions
        curves = combine(structures, fractions)
        result = r_factor(control, curves, kind=kind, options=options)
        if abs(result.value - best) > 1e-3:
            raise CleedError(
                f"crfac gives {result.value:.6f} for the mixture, the search {best:.6f}: please report this"
            )
        ranges = None
        if kind == "rp":
            limit = best * (1 + result.rr)
            ranges = [search.pieces(number, limit, known[number]) for number in range(count)]
        if search.value == best:  # otherwise there was a better mixture on the way
            break
    alone: list[RFactor | None] = []
    for only in np.eye(count):
        with warnings.catch_warnings():
            warnings.simplefilter("ignore", CleedWarning)  # beams which this structure does not have
            try:
                alone.append(r_factor(control, combine(structures, only), kind=kind, options=options))
            except CleedError:
                alone.append(None)
    absent = [
        [
            (float(h), float(k))
            for h, k in beams[sorted(used)]
            if not _has(np.array(structure.beams, dtype=float), (h, k))
        ]
        for structure in structures
    ]
    compared = [int(row.sum()) for row in search.comparison.makes]
    return Mixture(fractions, ranges, result, alone, compared, absent, profile[:, 0], steps, profile, curves)


def _refuse_unknown(theories: Sequence[np.ndarray]) -> None:
    """The fractions of dark structures, and of those which can replace each other in all curves, cannot be known.

    crfac multiplies each measured curve with its own factor. So a change of the fractions is only visible if it changes
    the shape of at least one curve. This function looks for changes which do not, near a mixture with equal parts.
    """
    for number in range(len(theories[0])):
        if all(theory[number].max() <= _EXISTS for theory in theories):
            raise ValueError(
                f"structure {number + 1} has no intensity for the measured beams, so its fraction cannot be known"
            )
    count = len(theories[0])
    brightness = sum(theory.sum(axis=1) / theory.sum() for theory in theories)
    changes = [np.ones((count, 1))]  # more of all structures is no change of the fractions
    for theory in theories:
        parts = theory / brightness[:, None]
        parts *= count / np.linalg.norm(parts.sum(axis=0))
        mixture = parts.sum(axis=0) / count
        changes.append(parts - np.outer(parts @ mixture, mixture))
    directions, effects, _ = np.linalg.svd(np.hstack(changes), full_matrices=False)
    if effects[-1] <= 1e-3:
        same = np.flatnonzero(abs(directions[:, -1]) > 0.1 * abs(directions[:, -1]).max()) + 1
        raise ValueError(
            f"structures {', '.join(map(str, same[:-1]))} and {same[-1]} have the same curves for all beams of the "
            "control file, or one is only brighter, or a mixture of the others. So their fractions cannot be told "
            "apart: leave one of them out"
        )


# ------------------------------------------------------------------------ the command line


def _numbers(text: str) -> list[float]:
    return [float(word) for word in text.split(",")]


def _beam(text: str) -> tuple[float, float]:
    match = re.fullmatch(rf"\s*\(?\s*({_NUMBER})\s*,\s*({_NUMBER})\s*\)?\s*", text)
    if not match:
        raise ValueError(f"'{text}' is not a beam like (1,0)")
    return float(match[1]), float(match[2])


def _report(result: Mixture, names: Sequence[str]) -> str:
    """The result as a text with two tables."""

    def number(value: float | None, width: int, digits: int = 4) -> str:
        return f"{'-':>{width}}" if value is None or not np.isfinite(value) else f"{value:{width}.{digits}f}"

    def bar(low: float, high: float) -> str:
        """With so many digits that both ends are still inside after rounding."""
        for digits in range(1, 6):
            first, last = math.ceil(low * 100 * 10**digits - _ROUND), math.floor(high * 100 * 10**digits + _ROUND)
            if first <= last:
                return f"{first / 10**digits:.{digits}f} to {last / 10**digits:.{digits}f}"
        return f"{100 * low:.5f}"

    value, rr, shift, width = result.r_factor
    names = [f"{index} {name}" for index, name in enumerate(names, 1)]
    lines = ["structure            fraction %  R alone  shift curves  R without  error bar %"]
    for index, name in enumerate(names):
        alone = result.alone[index]
        bars = [bar(*piece) for piece in (result.ranges[index] if result.ranges else [])]
        lines.append(
            f"{name[:2]} {name[2:][-17:]:<18}{100 * result.fractions[index]:>10.1f}"
            f"{number(alone and alone.value, 9)}{number(alone and alone.shift, 7, 2)}{result.compared[index]:>7}"
            f"{number(result.without[index], 11)}  {', '.join(bars) or '-'}"
        )
    lines += ["", f"Mixture: R = {value:.4f}, RR = {rr:.3f}, shift {shift:.2f} eV, range {width:.0f} eV", ""]
    for name, beams in zip(names, result.absent):
        if beams:
            some = " ".join(f"({h:.4g},{k:.4g})" for h, k in beams)
            lines += [f"The lattice of {name} does not have these beams, their intensity is 0: {some}", ""]
    if len(names) == 1:
        return "\n".join(lines[:-1])
    lines.append("R if one fraction is fixed and the others are fitted again:")
    lines.append("fraction %" + "".join(f"{index + 1:>9}" for index in range(len(names))))
    for step, row in zip(result.steps, result.profile.T):
        lines.append(f"{100 * step:>10.0f}" + "".join(number(r, 9) for r in row))
    lines.append("")
    if result.ranges is None:
        return "\n".join([*lines, "There are no error bars: they are only known for the R factor of Pendry (-r rp)."])
    limit = result.var
    lines.append(f"Error bars: all fractions with R up to R + var(R) = {value:.4f} + {limit:.4f} = {value + limit:.4f}")
    more = result.without - value
    for name, difference in zip(names, more):
        if not np.isfinite(difference):
            lines.append(f"Without {name}, there is no R: no other structure has some of the measured beams.")
            continue
        lines.append(f"Without {name}, R is {max(0, difference):.4f} higher, the limit is {limit:.4f}.")
        if difference <= limit + _ROUND:
            lines.append("  The data do not need this structure.")
        else:
            lines.append("  R improves by more than the limit. This is no proof: a wrong height or")
            lines.append("  vibration in another structure can do the same.")
    return "\n".join(lines)


def main(arguments: Sequence[str]) -> int:
    """``python -m cleed mix``"""
    parser = argparse.ArgumentParser(
        prog="python -m cleed mix",
        description="Fit the fractions of several structures which are side by side on the surface.",
    )
    parser.add_argument(
        "results", nargs="+", metavar="RESULT", help="calculated curves (.res), a file for each structure"
    )
    parser.add_argument("-c", "--control", required=True, help="control file of crfac with the measured curves (.ctr)")
    parser.add_argument("-o", "--output", help="new file for the curves of the mixture, crfac can read it")
    parser.add_argument("-r", "--rfactor", choices=KINDS, default="rp", help="kind of the R factor, default: rp")
    parser.add_argument(
        "-v", "--potential", type=float, default=4.0, help="imaginary part of the potential in eV, default: 4"
    )
    parser.add_argument(
        "-s",
        "--shift",
        type=float,
        nargs=3,
        default=(-10.0, 10.0, 0.5),
        metavar=("FIRST", "LAST", "STEP"),
        help="shifts of the energy in eV, default: -10 10 0.5",
    )
    parser.add_argument(
        "--fractions", type=_numbers, metavar="F1,F2,...", help="known fractions, for example 50,50: no fit"
    )
    parser.add_argument(
        "--beams",
        nargs=3,
        action="append",
        default=[],
        metavar=("NUMBER", "NAME10", "NAME01"),
        help="names of the beams (1,0) and (0,1) in the file of structure NUMBER, "
        "for example --beams 2 '(0,1)' '(1,0)'",
    )
    options = parser.parse_args(arguments)
    try:
        files = [options.control, *options.results, *(file for file, _, _ in _read_control(Path(options.control)))]
        if options.output and Path(options.output).exists() and any(map(Path(options.output).samefile, files)):
            raise ValueError(f"the output file {options.output} is also an input file")
        structures = [Curves.read(file) for file in options.results]
        for number, first, second in options.beams:
            if number not in map(str, range(1, len(structures) + 1)):
                raise ValueError(f"--beams {number}: there is no structure with this number")
            structures[int(number) - 1] = structures[int(number) - 1].renamed(_beam(first), _beam(second))
        if options.fractions:
            curves = combine(structures, options.fractions)
            shift = ",".join(map(repr, options.shift))
            rest = ["-v", repr(options.potential), "-s", shift]
            value = r_factor(options.control, curves, kind=options.rfactor, options=rest)
            print(f"R = {value.value:.6f}, RR = {value.rr:.3f}, shift {value.shift:.2f} eV, range {value.range:.0f} eV")
        else:
            result = mix(
                options.control, structures, kind=options.rfactor, vi=options.potential, shift=tuple(options.shift)
            )
            curves = result.curves
            print(_report(result, options.results))
        if options.output:
            curves.write(options.output)
            print(f"Written: {options.output}")
    except (OSError, ValueError, CleedError) as error:
        print(f"{type(error).__name__}: {error}", file=sys.stderr)
        return 1
    return 0
