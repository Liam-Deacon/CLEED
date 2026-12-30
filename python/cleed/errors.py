"""Error bars of the coordinates which :ref:`csearch` has fitted, after J. B. Pendry, J. Phys. C 13 (1980) 937.

The R factor of the best structure has the uncertainty var(R) = R_min sqrt(8 V_0i / dE). A coordinate can change until R
is larger than R_min + var(R). There are two answers, and the second one is the larger and the honest one:

1. all other coordinates stay fixed,
2. all other coordinates are fitted again for each value of this one.

For (2) a quadratic form is fitted to calculated R factors. Then R is calculated at the ends of each error bar with the
others fitted again, and in the directions in which R grows most slowly. If the form is wrong there, there is no number.
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import os
import re
import shutil
import sys
import tempfile
import warnings
from collections.abc import Callable, Iterable, Sequence
from concurrent.futures import ThreadPoolExecutor
from dataclasses import asdict, dataclass, field
from pathlib import Path

import numpy as np

from .files import InputFile, PathType
from .programs import CleedError, CleedWarning, RFactor, calculate, r_factor, search

_FIRST = 0.02  # first displacement (angstrom)
_STARTS = 3  # new starts if a better structure is found
# the numbers below are parts of var(R)
_FALL = 0.5  # a search stops near the minimum, but not further away than this
_SAME = 0.005  # differences of R below this are not looked at. This is 7 % of the length of an error bar
_NEAR = 0.15  # accuracy of the points at the limit. The error bar is interpolated between them
_END = 0.1  # accuracy of R at the ends of the error bars with the others fitted again, this is 5 % of their length


class NoMinimumError(CleedError):
    """The given structure is not a minimum of the R factor, so there are no error bars."""


@dataclass(frozen=True)
class Side:
    """One side of an error bar, in angstrom and positive."""

    distance: float  #: ``nan`` if it is not known
    limit: str = ""  #: the limit which is reached before R is too large. Then the error bar is **at least** ``distance``

    def __str__(self) -> str:
        return "-" if math.isnan(self.distance) else f"{'>' if self.limit else ''}{self.distance:.3f}"


_UNKNOWN = Side(math.nan)


@dataclass
class ErrorBar:
    """Result for one coordinate of an atom, in angstrom."""

    name: str  #: for example ``z of atom 0 (Cu_BVH)``, the atoms are counted from 0 like in the ``.log`` file
    best: float  #: this coordinate at the smallest R factor
    fixed: tuple[Side, Side]  #: to smaller and larger values if all others are fixed
    refitted: tuple[Side, Side] = (_UNKNOWN, _UNKNOWN)  #: the same if all others are fitted again
    check: tuple[float, float] = (math.nan, math.nan)
    """(R - R_min) / var(R) at both ends of ``refitted``, calculated with all others fitted again. It should be 1."""
    problem: str = ""  #: why there is no error bar. Then ``fixed`` and ``refitted`` are ``nan``
    curve: list[tuple[float, float]] = field(default_factory=list)  #: displacements and R factors, others fixed
    atom: int | None = None  #: first atom of the group, counted from 0
    axis: str | None = None  #: x, y or z


@dataclass
class ErrorBars:
    """Result of ``error_bars``."""

    given: RFactor  #: R factor of the given structure
    r_factor: RFactor  #: R_min, that of the structure ``best``
    vi: float  #: imaginary part of the potential in eV
    coordinates: list[ErrorBar]
    covariance: np.ndarray  #: matrix of the quadratic form for ``refitted``, ``nan`` for those which are not known
    others: list[tuple[str, float, float]] = field(default_factory=list)
    """Name, best value and error bar of coordinates which follow from the ones above, with ``spp`` in the input file"""
    parameters: list[float] = field(default_factory=list)
    """Error bars of the parameters of ``spp``. They are no lengths"""
    calculations: int = 0  #: number of calculated structures
    kind: str = "rp"  #: R factor of the search

    @property
    def variance(self) -> float:
        """Pendry's var(R) for the printed table, using the relative error reported by crfac."""
        return self.r_factor.value * self.r_factor.rr

    def to_record(self, inputs: dict[str, str | None] | None = None) -> dict:
        """Return a JSON record in angstrom, angstrom squared and eV. Pass input files' SHA-256 digests by role."""
        from . import __version__

        def clean(value):
            if isinstance(value, dict):
                return {key: clean(item) for key, item in value.items()}
            if isinstance(value, (list, tuple)):
                return [clean(item) for item in value]
            if isinstance(value, (np.integer, np.bool_)):
                return value.item()
            if isinstance(value, (float, np.floating)):
                return float(value) if math.isfinite(value) else None
            return value

        r = self.r_factor
        minimum, vi, span = float(r.value), float(self.vi), float(r.range)
        allowed = variance(minimum, vi, span)  # the search uses the full precision of the formula
        rr = variance(1.0, vi, span)
        return clean({
            "schema": "cleed.errors/1", "version": __version__, "unit": "angstrom",
            "r_factor": {"name": "Pendry" if self.kind == "rp" else self.kind, "minimum": minimum,
                         "variance": allowed, "limit": minimum + allowed, "rr": rr,
                         "shift": r.shift, "energy_range": span, "vi": vi, "given": self.given.value},
            "coordinates": [asdict(bar) for bar in self.coordinates], "covariance": self.covariance.tolist(),
            "others": [{"name": name, "best": best, "error": error} for name, best, error in self.others],
            "parameters": self.parameters, "calculations": self.calculations,
            "inputs": {key: (inputs or {}).get(key) for key in ("input", "positions", "bulk", "control")},
            "not_included": ["phase shifts", "vibrations", "optical potential", "angle of incidence",
                             "atoms missing in the model"],
        })

    def of(self, factors: Sequence[float]) -> float:
        """Error bar of a sum of the coordinates, for example ``of([1, -1])`` for the distance of two layers.

        It comes from the quadratic form alone and does not know the limits of the search.
        """
        used = np.flatnonzero(factors)
        return float(np.sqrt(np.array(factors)[used] @ self.covariance[np.ix_(used, used)] @ np.array(factors)[used]))


def variance(r_min: float, vi: float, energy_range: float) -> float:
    """Pendry's var(R) = R_min sqrt(8 V_0i / dE)."""
    return r_min * math.sqrt(8 * abs(vi) / energy_range)


def _quadratic_form(points: np.ndarray, values: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    """Least squares fit of value = c + g p + p A p. Returns g and A."""
    n = points.shape[1]
    i, j = np.triu_indices(n)
    terms = np.column_stack([np.ones(len(points)), points, points[:, i] * points[:, j]])
    solution, _, rank, _ = np.linalg.lstsq(terms, values, rcond=1e-9)
    if rank < terms.shape[1]:
        raise CleedError("there are not enough structures inside the limits of the search for error bars. "
                         "The best structure is too near to zr or rm in the input file")
    matrix = np.zeros((n, n))
    matrix[i, j] = solution[n + 1:]
    return solution[1: n + 1], (matrix + matrix.T) / 2


class _Region:
    """The structures around the minimum with an R factor below the limit."""

    def __init__(self, function: _Surface, vi: float, largest: float, pool: ThreadPoolExecutor, report: Callable):
        self.function, self.vi, self.largest, self.pool, self.report = function, vi, largest, pool, report
        self.names = function.names
        self.n = len(self.names)
        self.centre = np.zeros(self.n)
        self.given = function(self.centre)
        if self.allowed == 0:
            raise CleedError("R is 0: the measured curves are the calculated ones, so there is no error bar")
        self.fixed: list[Side] = []
        self.curves: list[list[tuple[float, float]]] = []

    @property
    def allowed(self) -> float:
        smallest = self.function(self.centre)
        return variance(smallest.value, self.vi, smallest.range)

    def fell(self, value: float) -> bool:
        """Is this R so small that the given structure was no minimum?"""
        return value < self.given.value * (1 - _FALL * self.given.rr)

    def excess(self, moves: np.ndarray) -> float:
        """(R - R_min) / var(R)."""
        return (self.function(moves).value - self.function(self.centre).value) / self.allowed

    def outside(self, moves: np.ndarray) -> str:
        """The limit which is exceeded by this structure, "" if there is none."""
        return f"--range {self.largest:g}" if abs(moves).max() > self.largest + 1e-9 else self.function.limit(moves)

    def reach(self, direction: np.ndarray, length: float = math.inf) -> tuple[float, str]:
        """How far this direction can be followed inside the limits, and the limit."""
        far = min(length, 2.1 * self.largest / abs(direction).max())
        reason = self.outside(self.centre + far * direction)
        if not reason:
            return far, ""
        near = 0.0
        while far - near > 1e-6 * far:
            middle = (near + far) / 2
            found = self.outside(self.centre + middle * direction)
            near, far, reason = (near, middle, found) if found else (middle, far, reason)
        return near, reason

    def calculate(self, points: Iterable[np.ndarray]) -> list[float]:
        """The excess of several structures at the same time, ``nan`` outside the limits."""
        return list(self.pool.map(lambda point: math.nan if self.outside(point) else self.excess(point), points))

    def side(self, direction: np.ndarray, first: float) -> tuple[Side, list[tuple[float, float]]]:
        """How far R stays below the limit in this direction, and all points.

        Near a minimum the square root of the excess is a straight line, so this is a search for the zero of a line.
        """
        end, limit = self.reach(direction)
        points = [(0.0, 0.0)]
        distance = min(first, end)
        for _ in range(15):
            if distance <= 0:
                break
            points.append((distance, self.excess(self.centre + distance * direction)))
            if self.fell(self.function(self.centre + distance * direction).value):
                return _UNKNOWN, points[1:]
            below = max((point for point in points if point[1] < 1), key=lambda point: point[0])
            above = min((point for point in points if point[1] >= 1), default=None, key=lambda point: point[0])
            if above is None:
                if distance >= end:
                    break
                factor = 1 / math.sqrt(below[1]) if below[1] > 0.06 else 4
                distance = min(below[0] * max(1.1, 1.05 * factor), end)
            else:
                low, high = math.sqrt(max(below[1], 0)), math.sqrt(above[1])
                distance = below[0] + (above[0] - below[0]) * (1 - low) / (high - low)
                if min(abs(below[1] - 1), abs(above[1] - 1)) < _NEAR:
                    return Side(distance), points[1:]
        return Side(end, limit), points[1:]

    def better(self) -> bool:
        """Is there a structure with a smaller R? Then it is the new centre."""
        best, smallest = min(self.function.known.items(), key=lambda item: item[1].value)
        if smallest.value >= self.function(self.centre).value - _SAME * self.allowed:
            return False
        if self.fell(smallest.value):
            falls = sorted((result.value, moves) for moves, result in self.function.known.items()
                           if result.value < self.given.value)
            lines = [f"  R = {value:.4f} after " + ", ".join(
                f"{move:+.3f} angstrom for {name}" for name, move in zip(self.names, moves) if move)
                for value, moves in falls[:3]]
            raise NoMinimumError("this structure is not a minimum of the R factor, so it has no error bars. "
                                 f"R is {self.given.value:.4f}, but it falls:\n" + "\n".join(lines)
                                 + "\nContinue the search from the best of these places")
        self.centre = np.array(best)
        self.report(f"R = {smallest.value:.4f} is smaller, continue from there")
        return True

    def form(self) -> tuple[np.ndarray, np.ndarray]:
        """The quadratic form, in units of the first error bars. Then all its numbers have a size of about 1."""
        points = (np.array(list(self.function.known)) - self.centre) / self.scale
        values = np.array([(result.value - self.function(self.centre).value) / self.allowed
                           for result in self.function.known.values()])
        near = values < 3
        return _quadratic_form(points[near], values[near])

    def explore(self) -> bool:
        """Points on both sides of each axis and on both diagonals of each pair, then the minimum of the form.

        Returns True if a better structure was found. Then this was the wrong centre.
        """
        unit = np.eye(self.n)
        first = [side.distance or _FIRST for side in self.fixed] or [_FIRST] * 2 * self.n
        jobs = [self.pool.submit(self.side, sign * unit[i], first[2 * i + k])
                for i in range(self.n) for k, sign in enumerate((-1, 1))]
        found = [job.result() for job in jobs]
        if any(math.isnan(side.distance) for side, _ in found):
            return self.better()  # this is the error
        self.fixed = [side for side, _ in found]
        self.curves = [sorted([(-t, e) for t, e in low] + [(0.0, 0.0)] + high)
                       for (_, low), (_, high) in zip(found[::2], found[1::2])]
        ends = np.array([side.distance for side in self.fixed]).reshape(self.n, 2)
        self.scale = np.where(ends.min(axis=1) > 0.2 * ends.max(axis=1), ends.min(axis=1), ends.max(axis=1))
        if not self.scale.all():
            raise CleedError(f"{self.names[int(self.scale.argmin())]} cannot move at all inside the limits of the search")
        self.calculate(self.centre + 0.7 * sign * self.scale * (unit[i] + other * unit[j])
                       for i in range(self.n) for j in range(i) for other in (1, -1) for sign in (1, -1))
        moved = self.better()
        for _ in range(3):
            slope, matrix = self.form()
            if np.linalg.eigvalsh(matrix)[0] < 1e-3:
                break
            self.calculate([self.centre - np.linalg.solve(matrix, slope) / 2 * self.scale])
            if not self.better():
                break
            moved = True
        return moved

    def refit(self, number: int, end: np.ndarray, matrix: np.ndarray) -> np.ndarray:
        """The best structure near ``end`` with the same value of this coordinate: all others are fitted again."""
        rest = np.array([i for i in range(self.n) if i != number], dtype=int)
        # in these directions the form grows by t^2, and they do not depend on each other
        directions = np.zeros((len(rest), self.n))
        if len(rest):
            directions[:, rest] = np.linalg.inv(np.linalg.cholesky(matrix[np.ix_(rest, rest)]))
        directions *= self.scale
        for _ in range(5):
            step, before = 0.4, self.excess(end)
            shift = np.zeros(self.n)
            tries = [end]
            for direction in directions:
                point = end + step * direction
                if self.outside(point):
                    direction = -direction
                    point = end + step * direction
                if self.outside(point):
                    continue
                slope = (self.excess(point) - before - step**2) / step
                shift += float(np.clip(-slope / 2, -1, 1)) * direction
                tries.append(point)
            if not self.outside(end + shift):
                tries.append(end + shift)
            end = min(tries, key=self.excess)
            if before - self.excess(end) < 0.03:
                break
        return end

    def refitted_side(self, number: int, step: np.ndarray, matrix: np.ndarray) -> tuple[Side, float]:
        """One side of an error bar (2), and the excess at its end.

        ``step`` leads to its end in the quadratic form. The end is moved until the calculated excess is 1.
        """
        for _ in range(4):
            part, limit = self.reach(step, 1.0)
            end = self.refit(number, self.centre + part * step, matrix)
            value, distance = self.excess(end), abs(float(end[number] - self.centre[number]))
            if limit and value <= 1:
                return Side(distance, limit), math.nan
            if abs(value - 1) < _END:
                further = self.centre + 1.4 * (end - self.centre)  # about 2 for a parabola
                if not self.outside(further) and self.excess(further) < 1.3:
                    break
                return Side(distance), value
            step = (end - self.centre) / math.sqrt(min(max(value, 0.1), 10))
        return _UNKNOWN, math.nan


def error_bars(
    surface: InputFile | PathType,
    bulk: InputFile | PathType,
    control: PathType,
    *,
    vi: float = 4.0,
    largest: float = 0.5,
    processes: int = 1,
    phase: PathType | None = None,
    report: Callable[[str], object] = lambda text: None,
) -> ErrorBars:
    """Error bars of the coordinates of a search, after Pendry.

    :param surface: the ``.inp`` file of the search **with the positions of the best structure**, for example
        ``cleed.search(...).surface``
    :param bulk: the ``.bul`` file
    :param control: the ``.ctr`` file with the measured curves
    :param vi: imaginary part of the potential for the R factor in eV, the one which was used for the fit. ``csearch``
        uses 4 eV.
    :param largest: largest displacement of an atom in angstrom
    :param processes: number of calculations at the same time
    :param phase: folder of the phase shifts
    :param report: is called with a line of text after each part of the calculation
    :raises NoMinimumError: if the structure is not at a minimum of the R factor
    """
    surface, bulk = (file if isinstance(file, InputFile) else InputFile.read(file) for file in (surface, bulk))
    return _error_bars(_Surface(surface, bulk, control, vi, phase), vi, largest, processes, report)


def _error_bars(function: _Surface, vi: float, largest: float, processes: int, report: Callable) -> ErrorBars:
    with ThreadPoolExecutor(processes) as pool:
        region = _Region(function, vi, largest, pool, report)
        report(f"R factor {region.given.value:.4f}, {region.n} coordinates")
        for _ in range(_STARTS + 1):
            if region.explore():
                continue
            report(f"others fixed: done after {len(function.known)} calculations")
            result = _refitted(region)
            if result is not None and not region.better():
                break
        else:
            raise NoMinimumError(f"no minimum of the R factor was found after {_STARTS} new starts, so there are no error "
                                 "bars. Continue the search with smaller steps")
    result.others = [(name, value + float(factors @ region.centre), result.of(factors))
                     for name, value, factors in function.others]
    result.parameters = [result.of(factors) for factors in function.parameters]
    result.calculations = len(function.known)
    result.kind = function.kind
    for bar, (atoms, axis) in zip(result.coordinates, function.chosen):
        bar.atom, bar.axis = atoms[0], "xyz"[axis]
    return result


def _refitted(region: _Region) -> ErrorBars | None:
    """The error bars (2) around the centre of the region, or None if it was not the minimum."""
    n, scale, centre = region.n, region.scale, region.centre
    smallest, allowed = region.function(centre), region.allowed
    bars = [ErrorBar(name, float(start + move), (region.fixed[2 * i], region.fixed[2 * i + 1]),
                     curve=[(t, smallest.value + excess * allowed) for t, excess in region.curves[i]])
            for i, (name, start, move) in enumerate(zip(region.names, region.function.start, centre))]

    def shape() -> tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
        slope, matrix = region.form()
        if np.linalg.eigvalsh(matrix)[0] > 0.01:
            region.calculate([centre - np.linalg.solve(matrix, slope) / 2 * scale])  # perhaps R is smaller there
        sizes, directions = np.linalg.eigh(matrix)
        sizes = np.maximum(sizes, 1e-4)  # R does not grow at all in such a direction
        inverse = directions / sizes @ directions.T
        return (directions * sizes) @ directions.T, inverse, np.sqrt(np.diag(inverse)), sizes, directions

    # R grows slowly if some coordinates change together: follow this direction to the limit
    _, _, _, sizes, directions = shape()
    weak = [sign * direction * scale for size, direction in zip(sizes, directions.T) if size < 0.3 for sign in (1, -1)]
    list(region.pool.map(lambda direction: region.side(direction, 1.0), weak))
    for _ in range(3):
        matrix, inverse, errors, sizes, directions = shape()
        steps = (inverse / errors).T * scale  # row i leads to the end of error bar i, all others are at their best values
        ends = [sign * steps[i] for i in range(n) for sign in (-1, 1)]
        found = [value for value in region.calculate(centre + end for end in ends) if not math.isnan(value)]
        if all(abs(value - 1) < _NEAR for value in found):
            break
    if region.better():
        return None
    covariance = inverse * np.outer(scale, scale)

    # Go in the directions in which R grows most slowly to the limit, and half way in all others. There is a second minimum
    # or a flat valley if R is too small half way.
    strange = False
    lengths = [(k, sign, length) for k in range(n) for sign in (1, -1) for length in ((0.5, 1) if k < 2 else (0.5,))]
    values = region.calculate(centre + sign * length * directions[:, k] / math.sqrt(sizes[k]) * scale
                              for k, sign, length in lengths)
    for (k, sign, length), value in zip(lengths, values):
        if math.isnan(value) or (0.7 < value < 1.6 if length == 1 else 0.1 < value < 0.7):
            continue
        share = directions[:, k] ** 2 / sizes[k] / np.diag(inverse)
        concerned = [i for i in range(n) if share[i] > 0.02]
        text, limit = "R is no parabola", ""
        if value < length**2:
            limit = region.side(sign * directions[:, k] * scale, length / math.sqrt(sizes[k]))[0].limit
            text = f"R stays below the limit up to {limit}" if limit else "R grows more slowly than a parabola"
        if len(concerned) > 1:
            text += f" if these change together: {'; '.join(bars[i].name for i in concerned)}"
        for i in concerned:
            bars[i].problem = bars[i].problem or text
        strange = strange or not limit

    if not strange:
        jobs = {(i, k): region.pool.submit(region.refitted_side, i, sign * steps[i], matrix)
                for i in range(n) if not bars[i].problem for k, sign in enumerate((-1, 1))}
        for i, bar in enumerate(bars):
            if not bar.problem:
                bar.refitted, bar.check = zip(jobs[i, 0].result(), jobs[i, 1].result())
                if any(math.isnan(side.distance) for side in bar.refitted):
                    bar.problem = "R does not grow above the limit like at a minimum if the others are fitted again"
                    strange = True
    # no calculated structure with R below the limit may be outside of an error bar
    for moves, factor in region.function.known.items():
        if factor.value < smallest.value + 0.95 * allowed:
            for bar, move in zip(bars, moves - centre):
                if abs(move) > 1.05 * bar.refitted[int(move > 0)].distance:  # not true for nan
                    bar.problem = bar.problem or "a structure with R below the limit is outside of the error bar"
                    strange = True
    if strange:  # the strange one was fitted again for all others, so nobody knows if their error bars are right
        for bar in bars:
            bar.problem = bar.problem or "R is no parabola for another coordinate, which was fitted again for this one"
    for i, bar in enumerate(bars):
        form = float(errors[i] * scale[i])
        if bar.problem or any(not (side.limit or 0.75 < side.distance / form < 1.33) for side in bar.refitted):
            covariance[i, :] = covariance[:, i] = math.nan  # the form is not good enough here
        if bar.problem:
            bar.fixed = bar.refitted = (_UNKNOWN, _UNKNOWN)
            bar.check = (math.nan, math.nan)
    known = [check for bar in bars for check in bar.check if not math.isnan(check)]
    if known:
        region.report(f"others fitted again: (R - R_min) / var(R) is {min(known):.2f} to {max(known):.2f} at the ends")
    return ErrorBars(region.given, smallest, region.vi, bars, covariance)


def _coordinates(moves: np.ndarray, symmetric: bool) -> tuple[list[tuple[list[int], int]], list[tuple[list[int], int]]]:
    """Which coordinates of the atoms describe all movements of the search, and which ones follow from them?

    ``moves`` has the change of each coordinate for each parameter (parameters, atoms, axes). A coordinate is given as the
    numbers of its atoms and the axis. Atoms which are equal by symmetry, or always move in the same way, are taken together.
    """
    groups: list[list[int]] = []
    for atom in range(moves.shape[1]):
        if not moves[:, atom].any():
            continue
        for group in groups:
            one, two = moves[:, group[0]], moves[:, atom]
            turned = np.allclose(one[:, :2] @ one[:, :2].T, two[:, :2] @ two[:, :2].T, atol=5e-3)
            if np.allclose(one, two) or symmetric and turned and np.allclose(one[:, 2], two[:, 2]):
                group.append(atom)
                break
        else:
            groups.append([atom])
    chosen: list[tuple[list[int], int]] = []
    others: list[tuple[list[int], int]] = []
    rows: list[np.ndarray] = []
    for group in groups:
        for axis in range(3):
            row = moves[:, group[0], axis]
            if row.any():
                new = np.linalg.matrix_rank([*rows, row / np.linalg.norm(row)], tol=1e-2) > len(rows)
                (chosen if new else others).append((group, axis))
                if new:
                    rows.append(row / np.linalg.norm(row))
    if len(chosen) < len(moves):
        without = [str(number) for number, move in enumerate(moves, 1) if not move.any()]
        if without:
            raise ValueError(f"parameter {', '.join(without)} of the search moves no atom: its coefficients in the lines "
                             "spp are 0. Remove it from the input file")
        raise ValueError("some parameters of the search (spp) move the atoms in the same way, so only their sum can be "
                         "determined. Remove one of them from the input file")
    return chosen, others


class _Surface:
    """The R factor as a function of the coordinates of the atoms which the search can change."""

    def __init__(self, surface: InputFile, bulk: InputFile, control: PathType, vi: float, phase: PathType | None):
        self.control, self.phase = control, phase
        self.kind = surface["rft"][:2].lower() if "rft" in surface else "rp"
        if self.kind not in ("rp", "rs"):
            raise ValueError(f"'rft: {surface['rft']}' in the input file: these error bars are only known for rp and rs")
        shift = int(float(surface["rfr"].split()[0]) / 0.25 + 1e-6) * 0.25 if "rfr" in surface else 10.0
        self.options = ["-s", f"{-shift},{shift},0.25", "-v", str(vi)]  # like csearch
        self.base, self.bulk, self.moves, self.radii = self._ask_csearch(surface, bulk)
        self.known: dict[tuple[float, ...], RFactor] = {}
        self.positions = np.array([(atom.x, atom.y, atom.z) for atom in self.base.atoms])
        self.low, self.high = sorted(float(word) for word in surface["zr"].split()[:2])
        self.cell = self._vectors(surface, "b")
        if not self.cell.any():  # like csearch
            self.cell = self._vectors(surface, "m") @ self._vectors(surface, "a")

        by_hand = "spn" in surface and int(surface["spn"].split()[0]) > 0
        chosen, others = _coordinates(self.moves, symmetric=not by_hand)
        self.chosen = chosen
        self.names = [self._name(*coordinate) for coordinate in chosen]
        self.start = np.array([self.positions[atoms[0], axis] for atoms, axis in chosen])
        # the coordinates are matrix @ parameters. From here on only the coordinates are used
        self.inverse = np.linalg.inv([self.moves[:, atoms[0], axis] for atoms, axis in chosen])
        self.parameters = list(self.inverse) if by_hand else []
        self.others = [(self._name(atoms, axis), float(self.positions[atoms[0], axis]),
                        self.moves[:, atoms[0], axis] @ self.inverse) for atoms, axis in others]
        if self.limit(np.zeros(len(chosen))):
            raise ValueError("the structure is outside of the limits 'zr' or 'rm' of the input file")

    @staticmethod
    def _vectors(surface: InputFile, letter: str) -> np.ndarray:
        """x and y of two vectors of the lattice."""
        return np.array([[float(word) for word in surface[key].split()[:2]] if key in surface else [0.0, 0.0]
                         for key in (f"{letter}1", f"{letter}2")])

    def _name(self, atoms: list[int], axis: int) -> str:
        return f"{'xyz'[axis]} of atom {', '.join(map(str, atoms))} ({self.base.atoms[atoms[0]].name})"

    def _ask_csearch(self, surface: InputFile, bulk: InputFile) -> tuple[InputFile, InputFile, np.ndarray, np.ndarray]:
        """Ask csearch itself what it varies: one structure with four energies, and an invented measured curve."""
        first, step = float(bulk["ei"].split()[0]), float(bulk["es"].split()[0]) if "es" in bulk else 4.0
        short = bulk.copy()
        short.lines.append(f"ef: {first + 3.1 * step}")
        with tempfile.TemporaryDirectory(prefix="cleed-") as name, warnings.catch_warnings():
            warnings.simplefilter("ignore", CleedWarning)  # the complete calculation gives them again
            work = Path(name)
            surface.write(work / "a.inp")
            short.write(work / "a.bul")
            (work / "a.ctr").write_text("ef=a.iv:ti=(0,0):id=1:wt=1\n", encoding="latin-1")
            (work / "a.iv").write_text("".join(f"{first + i * step} {i % 2 + 1}\n" for i in range(4)), encoding="latin-1")
            result = search(work / "a.inp", phase=self.phase, options=["--max-evals", "1"])
            atoms = InputFile.read(work / "a.pmin")
            log = (work / "a.log").read_text("latin-1")
        rows = {axis: re.findall(rf"^{axis}_par:([-+.\d \t]*)$", log, re.M) for axis in "xyz"}
        moves = np.zeros((len(rows["z"][0].split()), len(atoms.atoms), 3))
        for number, axis in enumerate("xyz"):
            for atom, row in enumerate(rows[axis]):
                moves[:, atom, number] = [float(word) for word in row.split()]
        bulk = bulk.copy()
        bulk.lines += [f"{key}: {result.bulk[key]}" for key in ("it", "ip") if key in result.bulk]
        return atoms, bulk, moves, np.array([float(word) for word in re.findall(r"r_min:\s*([\d.]+)", log)])

    def _moved(self, changes: Sequence[float]) -> np.ndarray:
        return self.positions + np.tensordot(self.inverse @ np.asarray(changes), self.moves, axes=1)

    def __call__(self, changes: Sequence[float]) -> RFactor:
        key = tuple(round(float(value), 6) for value in changes)
        if key not in self.known:
            moved = self.base.copy()
            for index, (old, new) in enumerate(zip(self.positions, self._moved(key))):
                if np.any(old != new):
                    moved.move(index, *map(float, new))
            curves = calculate(moved, self.bulk, phase=self.phase)
            self.known[key] = r_factor(self.control, curves, kind=self.kind, options=self.options)
        return self.known[key]

    def limit(self, changes: Sequence[float]) -> str:
        """The limit of the search which this structure exceeds, "" if there is none. The rules are those of csearch."""
        places = self._moved(changes)
        if places[:, 2].min() < self.low - 1e-6 or places[:, 2].max() > self.high + 1e-6:
            return "zr"
        area = abs(np.linalg.det(self.cell))
        for one in range(len(places)):
            for two in range(one + 1, len(places)):
                closest = self.radii[one] + self.radii[two] - 1e-6
                x, y, height = places[two] - places[one]
                if abs(height) >= closest:
                    continue
                part = np.linalg.solve(self.cell.T, (x, y))
                part -= np.rint(part)
                # so many cells in both directions can contain an atom which is that near
                reach = closest + np.linalg.norm(part @ self.cell)
                far = [math.ceil(reach * np.linalg.norm(self.cell[other]) / area) for other in (1, 0)]
                cells = np.stack(np.meshgrid(*(np.arange(-n, n + 1) for n in far)), axis=-1).reshape(-1, 2)
                if (np.linalg.norm((part + cells) @ self.cell, axis=1) ** 2).min() + height**2 < closest**2:
                    return "rm"
        return ""


def _read_input(path: Path) -> tuple[InputFile, str]:
    """Parse and hash the same bytes, with the encoding and line endings of InputFile.read."""
    data = path.read_bytes()
    text = data.decode("latin-1").replace("\r\n", "\n").replace("\r", "\n")
    return InputFile(text), hashlib.sha256(data).hexdigest()


def _with_best_positions(surface: InputFile, bulk: InputFile, project: Path) -> tuple[Path, str | None]:
    """Apply the best positions if present. Return the structure path and the digest of the .pmin file, if used."""
    best, angles = project.with_suffix(".pmin"), project.with_suffix(".bmin")
    if not best.exists():
        return project.with_suffix(".inp"), None
    positions, digest = _read_input(best)
    atoms = positions.atoms
    if [atom.name for atom in atoms] != [atom.name for atom in surface.atoms]:
        raise ValueError(f"{best} has other atoms than the input file. Is it from another search?")
    for index, atom in enumerate(atoms):
        surface.move(index, atom.x, atom.y, atom.z)
    if angles.exists():
        others = [line for line in surface.lines if not re.match(r"[ \t]*i[tp]:", line, re.I)]
        found = InputFile.read(angles)
        surface.lines = others + [f"{key}: {found[key]}" for key in ("it", "ip") if key in found and key in bulk]
    return best, digest


def _print(result: ErrorBars) -> None:
    value, _, shift, energies = result.r_factor
    print(f"R_min = {value:.4f}, V_0i = {result.vi:g} eV, dE = {energies:g} eV, shift {shift:g} eV")
    print(f"var(R) = R_min sqrt(8 V_0i / dE) = {result.variance:.4f}, limit R_min + var(R) = {value + result.variance:.4f}")
    if result.given.value > value:
        print(f"The given structure has R = {result.given.value:.4f}. The positions below are better.")
    width = max(len(name) for name in ("coordinate (angstrom)", *(bar.name for bar in result.coordinates),
                                       *(name for name, _, _ in result.others)))
    print(f"\n{'':{width}}           (1) others fixed  (2) others fitted again")
    print(f"{'coordinate (angstrom)':{width}}     best      -       +        -       +     check")
    for bar in result.coordinates:
        sides = [f"{side!s:>6}" for side in (*bar.fixed, *bar.refitted)]
        check = " ".join("   -" if math.isnan(value) else f"{value:.2f}" for value in bar.check)
        print(f"{bar.name:{width}}  {bar.best:7.3f}  {sides[0]}  {sides[1]}   {sides[2]}  {sides[3]}   {check}")
    for name, best, error in result.others:
        text = f"{'-' if math.isnan(error) else f'{error:.3f}':>6}"
        print(f"{name:{width}}  {best:7.3f}  {'':16} {text}  {text}   from the ones above")
    if result.parameters:
        values = ", ".join(f"{number}: {'-' if math.isnan(error) else f'{error:.4f}'}"
                           for number, error in enumerate(result.parameters, 1))
        print(f"Parameters of spp in the input file (no lengths), error bar (2): {values}")
    print("\n(2) is the error bar for a publication. (1) is too small if the coordinates\ndepend on each other.")
    print("check: (R - R_min) / var(R), calculated at the ends of (2). It should be near 1.")
    limits = {bar.name: [side.limit for side in (*bar.fixed, *bar.refitted) if side.limit] for bar in result.coordinates}
    for limit in dict.fromkeys(limit for reached in limits.values() for limit in reached):
        names = "; ".join(name for name, reached in limits.items() if limit in reached)
        place = f"the limit {limit}{'' if limit.startswith('-') else ' of the input file'}"
        print(f"AT LEAST (>): {names}:\n{place} comes before R is too large. The error bar is larger than this number")
    for problem in dict.fromkeys(bar.problem for bar in result.coordinates if bar.problem):
        names = "; ".join(bar.name for bar in result.coordinates if bar.problem == problem)
        print(f"NO ERROR BAR: {names}:\n{problem}")
    if any(bar.problem for bar in result.coordinates):
        print("Look at the curves in the new files. Perhaps there is a second minimum")
    print("This is only for the minimum which was found. Another structure can fit as well:\n"
          "repeat the search from other places.")
    print("Not included: errors of phase shifts, vibrations, V_0i, angle of incidence, and of\n"
          "the model, for example missing atoms.")


def _save(result: ErrorBars, output: str) -> list[str]:
    """The table, the curves and, with matplotlib, a picture."""
    def text(side: Side) -> str:
        return "" if math.isnan(side.distance) else f"{'>' if side.limit else ''}{side.distance:.4g}"

    with open(f"{output}.csv", "w", newline="", encoding="utf-8") as file:
        table = csv.writer(file)
        table.writerow(["coordinate", "best", "fixed_lower", "fixed_upper", "refitted_lower", "refitted_upper", "check_lower",
                        "check_upper", "problem", *(f"covariance with {bar.name}" for bar in result.coordinates)])
        for bar, row in zip(result.coordinates, result.covariance):
            table.writerow([bar.name, f"{bar.best:.6g}", *map(text, (*bar.fixed, *bar.refitted)),
                            *("" if math.isnan(value) else f"{value:.3f}" for value in bar.check), bar.problem,
                            *("" if math.isnan(value) else f"{value:.4g}" for value in row)])
    with open(f"{output}_curves.csv", "w", newline="", encoding="utf-8") as file:
        table = csv.writer(file)
        table.writerow(["coordinate", "displacement", "value", "r_factor"])
        for bar in result.coordinates:
            table.writerows([bar.name, f"{t:.6f}", f"{bar.best + t:.6f}", f"{r:.6f}"] for t, r in bar.curve)
    try:
        from matplotlib.backends.backend_agg import FigureCanvasAgg
        from matplotlib.figure import Figure
    except ImportError:
        return [f"{output}.csv", f"{output}_curves.csv"]
    columns = min(3, len(result.coordinates))
    rows = math.ceil(len(result.coordinates) / columns)
    figure = Figure(figsize=(3.6 * columns, 2.9 * rows), layout="constrained")
    FigureCanvasAgg(figure)
    smallest, limit = result.r_factor.value, result.r_factor.value + result.variance
    for axis, bar in zip(figure.subplots(rows, columns, squeeze=False).flat, result.coordinates):
        t, r = np.array(bar.curve).T
        fine = np.linspace(t[0], t[-1], 200)
        root = np.interp(fine, t, np.sqrt(np.maximum(r - smallest, 0)))  # a straight line for a parabola
        axis.plot(bar.best + t, r, "o", color="#257de0", ms=4, label="(1) others fixed")
        axis.plot(bar.best + fine, smallest + root**2, "-", color="#257de0", lw=1)
        axis.plot([], [], "--", color="#d1495b", lw=1.5, label="(2) others fitted again")
        if not bar.problem:
            for side, sign, check in zip(bar.refitted, (-1, 1), bar.check):
                if not side.limit:  # a parabola to the calculated end
                    fine = np.linspace(0, 1.3 * side.distance, 40)
                    rise = check * (fine / side.distance) ** 2
                    axis.plot(bar.best + sign * fine, smallest + result.variance * rise, "--", color="#d1495b", lw=1.5)
                    axis.plot(bar.best + sign * side.distance, smallest + result.variance * check, "x", color="#d1495b", ms=6)
        axis.axhline(limit, color="#777777", lw=0.8)
        axis.set_ylim(smallest - 0.3 * result.variance, smallest + 3 * result.variance)
        axis.set_xlabel(f"{bar.name} (\u00c5)", fontsize=8)
        axis.set_ylabel("R factor", fontsize=8)
        axis.tick_params(labelsize=7)
    figure.legend(*figure.axes[0].get_legend_handles_labels(), loc="outside upper center", ncols=2, fontsize=8, frameon=False)
    for axis in figure.axes[len(result.coordinates):]:
        axis.remove()
    figure.savefig(f"{output}.png", dpi=150)
    return [f"{output}.csv", f"{output}_curves.csv", f"{output}.png"]


def main(arguments: Sequence[str]) -> int:
    """The command ``cleed errors``."""
    parser = argparse.ArgumentParser(prog="cleed errors", description="Error bars of the coordinates of a search, after "
                                     "Pendry. The positions are those of the file .pmin beside the input file, if it exists.")
    parser.add_argument("input", type=Path, help=".inp file of the search")
    parser.add_argument("-b", "--bulk", type=Path, help="default: the same name with .bul")
    parser.add_argument("-c", "--control", type=Path, help="default: the same name with .ctr")
    parser.add_argument("-v", "--potential", type=float, default=4.0, metavar="EV",
                        help="V_0i for the R factor, the same as in the fit. csearch uses 4 eV, this is the default")
    parser.add_argument("--range", type=float, default=0.5, metavar="ANGSTROM", help="largest displacement, default 0.5")
    parser.add_argument("-p", "--processes", type=int, default=1, help="calculations at the same time, default 1")
    parser.add_argument("-o", "--output", help="start of the names of the new files, default: <input>_errors")
    options = parser.parse_args(arguments)
    project = options.input.with_suffix("")
    inputs = {}
    surface, inputs["input"] = _read_input(options.input)
    bulk, inputs["bulk"] = _read_input(options.bulk or project.with_suffix(".bul"))
    structure, inputs["positions"] = _with_best_positions(surface, bulk, project)
    print(f"Structure: {structure.name}", flush=True)
    control = options.control or project.with_suffix(".ctr")
    inputs["control"] = hashlib.sha256(control.read_bytes()).hexdigest()
    if "vi" in bulk and abs(float(bulk["vi"].split()[0]) - options.potential) > 0.01:
        print(f"V_0i is {options.potential:g} eV here (-v), but vi in the bulk file is {bulk['vi'].split()[0]}. Take the value "
              "of the R factor in your fit", file=sys.stderr)
    if "sa" in surface and surface["sa"].split()[:1] != ["0"]:
        print("The angles of incidence stay fixed (sa: 1 in the input file)", file=sys.stderr)
    result = error_bars(surface, bulk, control, vi=options.potential,
                        largest=options.range, processes=options.processes,
                        report=lambda text: print(text, file=sys.stderr, flush=True))
    print()
    _print(result)
    output = options.output or f"{project}_errors"
    target = Path(f"{output}.json")
    # A new file next to the result ("x" refuses an existing name or link). Unlike a file of tempfile it gets the usual
    # permissions, or those of the record which it replaces.
    temporary = Path(f"{output}.json.{os.getpid()}.part")
    stream = open(temporary, "x", encoding="utf-8", newline="\n")
    try:
        with stream:
            if target.exists():
                shutil.copymode(target, temporary)
            json.dump(result.to_record(inputs), stream, allow_nan=False)
            stream.write("\n")
        files = _save(result, output)
        os.replace(temporary, target)
    except BaseException:
        temporary.unlink(missing_ok=True)
        raise
    files.append(f"{output}.json")
    print(f"{result.calculations} structures were calculated. New files:\n{', '.join(files)}")
    return 0
