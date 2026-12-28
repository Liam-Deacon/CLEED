"""Find the symmetry of a surface, and write it in the form which the programs understand.

A surface has one of the 17 plane groups: z of an atom never changes, because there is a crystal below and vacuum above.
Positions are rows of numbers here: x and y in units of the lattice vectors of the bulk (``unit``), and z in angstrom.
An operation moves an atom from ``f`` to ``f @ w + t``. ``w`` has whole numbers, so rounded lattice vectors do not add
up to an error for atoms which are many cells away.

A symmetry which is too low only costs time, but one which is too high gives wrong intensities. Therefore :func:`_find`
only suggests operations, and :func:`_check` decides: all of them together, in the cell of the file, with every atom.
"""

from __future__ import annotations

import functools
import itertools
import re
from collections.abc import Iterable, Iterator, Sequence
from dataclasses import dataclass, field, replace
from typing import NamedTuple

import numpy as np

from .files import _NUMBER, _SAME_BEAM, Curves, InputFile
from .slabs import _bulk_cell, _reduced

_SAME_ATOM = 0.5  # atoms with the same name which are nearer (angstrom) are one atom which was written twice
_SAME_VIBRATION = 5e-4  # angstrom, like the programs
_VIBRATIONS = {"dr1": (1, 1), "dr3": (3, 3), "nd3": (3, 3), "dmt": (2, 3)}  # fewest and most numbers
_WIDE = 10  # atoms between the tolerance and this multiple of it nearly have the symmetry
_DEPTH = 20.0  # angstrom. An error of a3 is repeated in each bulk unit down to this depth
_EXACT = 5e-4  # angstrom. The programs refuse the lines for some structures with larger errors
_ROUNDING = 1e-3  # angstrom. With larger deviations, equal beams are not really equal
_ROWS = 6  # of a printed list
_EYE = np.eye(3)
_PLANE = np.diag([1.0, 1.0, 1e6])  # the cell of the bulk, not repeated in z
_STEPS = np.array([(i, j, 0) for i in range(-2, 3) for j in range(-2, 3)])
_ORDER = {2: 1, -2: 2, -1: 3, 0: 4, 1: 6}  # trace of a rotation: order of the axis


class Axis(NamedTuple):
    """A rotation axis: ``order`` is 2, 3, 4 or 6, x and y are its position in angstrom."""

    order: int
    x: float
    y: float


class Line(NamedTuple):
    """A mirror line (``glide`` is 0) or a glide line, positions and lengths in angstrom."""

    angle: float  #: direction in degrees from the x axis, 0 to 180
    x: float  #: the point of the line which is next to the origin
    y: float
    glide: float  #: length of the shift along the line


class Misfit(NamedTuple):
    """An atom which is not where a higher symmetry puts it."""

    file: str  #: ``po`` or ``pb``
    index: int  #: number of the atom in the file, from 0
    name: str
    distance: float  #: from the expected position, in angstrom
    expected: tuple[float, float, float]


class Beams(NamedTuple):
    """Beams which belong together."""

    beams: tuple[tuple[float, float], ...]
    sum: tuple[tuple[int, tuple[float, float]], ...]  #: number and beam, for ``ti=`` in the control file
    dark: bool  #: the intensity is 0, because of a glide line or a cell which is too large


class _Operation(NamedTuple):
    w: np.ndarray
    t: np.ndarray


@dataclass
class _Atoms:
    """The atoms of one file."""

    labels: list  # name and vibration
    f: np.ndarray
    lines: list[int]  # numbers of the lines
    tails: list[str]  # what follows behind the position
    cell: np.ndarray  # of the file
    free: int | None = None  # this atom may be somewhere else, up to _WIDE times the tolerance. Its image: twice as far

    def __post_init__(self):
        kind = np.array([self.labels.index(label) for label in self.labels])
        self.other = kind[:, None] != kind[None]  # pairs of atoms which cannot be equivalent


@dataclass
class _Structure:
    unit: np.ndarray  # two shortest lattice vectors of the bulk, and z
    down: np.ndarray  # a3
    bulk: _Atoms
    over: _Atoms


@dataclass
class _Checked:
    error: np.ndarray  # largest distance of an atom from the place of its partner, for each operation
    partner: np.ndarray  # [operation, atom, other]: whether the operation puts the atom on the other one
    vectors: np.ndarray  # from the other atom to the image, in angstrom
    move: np.ndarray  # to the exact place, for each atom, in the units of the positions


@dataclass
class _Group:
    operations: list[_Operation]  # exact ones, one for each rotation and reflection
    cell: np.ndarray  # the smallest cell of the surface
    unit: np.ndarray  # lattice vectors which have exactly the symmetry
    deviation: float
    bulk: _Checked
    over: _Checked

    @property
    def vectors(self) -> np.ndarray:
        """The vectors of the smallest cell in angstrom."""
        return (self.cell @ self.unit)[:2, :2]

    @property
    def height(self) -> float:
        """How much symmetry this is: the number of equivalent places in one unit of area."""
        return len(self.operations) / abs(np.linalg.det(self.cell))

    def in_cell(self) -> list[tuple[np.ndarray, np.ndarray]]:
        """The operations in units of the smallest cell, x and y only."""
        inverse = np.linalg.inv(self.cell)
        return [(np.rint(self.cell @ w @ inverse)[:2, :2], _fold(t @ inverse, _EYE)[:2]) for w, t in self.operations]


def _fold(difference: np.ndarray, cell: np.ndarray) -> np.ndarray:
    """Subtract the vectors of the cell, for differences which are nearly such a vector."""
    difference = difference @ np.linalg.inv(cell)
    return (difference - np.rint(difference)) @ cell


def _fixed(atoms: _Atoms) -> np.ndarray:
    return np.arange(len(atoms.f)) != (-1 if atoms.free is None else atoms.free)


def _whole(matrix: np.ndarray) -> bool:
    return bool(abs(matrix - np.rint(matrix)).max() < 1e-6)


def _keeps(w: np.ndarray, cell: np.ndarray) -> bool:
    """Whether an operation puts the lattice of the cell on itself."""
    return _whole(cell @ w @ np.linalg.inv(cell))


def _places(cell: np.ndarray, small: np.ndarray) -> np.ndarray:
    """The points of a lattice in one larger cell."""
    numbers = np.rint(cell @ np.linalg.inv(small)).astype(int)
    first = np.gcd(*numbers[:2, 0])
    second = abs(round(np.linalg.det(numbers[:2, :2]))) // first
    return np.array([(i, j, 0) for i in range(first) for j in range(second)]) @ small


def _order(w: np.ndarray) -> int:
    return _ORDER[round(np.trace(w[:2, :2]))] if np.linalg.det(w) > 0 else 0


# ---- the files

def _numbers(text: str, start: int, most: int) -> list[re.Match]:
    """Up to ``most`` numbers, read like the programs do it: ``.1+.1+.1`` are three."""
    found = []
    while len(found) < most and (match := _NUMBER.match(text, start)):
        found.append(match)
        start = match.end()
    return found


def _atoms(file: InputFile, key: str, inverse: np.ndarray, cell: np.ndarray, temperature: list[float]) -> _Atoms:
    atoms = _Atoms([], np.empty((0, 3)), [], [], cell)
    positions = []
    for number, line in enumerate(file.lines):
        if not line.lower().lstrip(" \t").startswith(key):
            continue
        _, name, places = InputFile(line)._atom_lines()[0]
        tail = line[places[-1][1]:]
        word = re.match(r"\s*([^\s#]*)", tail)
        kind = word[1][:3] if word[1][:3] in _VIBRATIONS else word[1]
        needed, most = _VIBRATIONS.get(kind, (0, 0))
        numbers = _numbers(tail, word.end(), most)
        amounts = [float(match[1]) for match in numbers]
        if len(amounts) < needed or re.match(r"[-+.]*\d", kind):
            raise ValueError(f"the vibration of this atom is not complete: {line}")
        if kind == "dmt" and len(amounts) == 2:  # the programs use the last temperature which they read
            tail = f"{tail[:numbers[1].end()]} {temperature[0]:g}{tail[numbers[1].end():]}"
            amounts.append(temperature[0])
        elif kind == "dmt":
            temperature[0] = amounts[2]
        if kind == "nd3" and amounts[0] != amounts[1]:
            raise ValueError("atoms with different vibrations along x and y (nd3) are not possible here")
        label = (name, kind, *amounts)
        same = (old for old in atoms.labels if old[:2] == label[:2] and len(old) == len(label)
                and np.allclose(old[2:], label[2:], rtol=0, atol=_SAME_VIBRATION))
        atoms.labels.append(next(same, label))
        atoms.tails.append(tail)
        atoms.lines.append(number)
        positions.append([float(line[start:end]) for start, end in places])
    if not positions:
        raise ValueError(f"there are no atoms ({key})")
    atoms.f = np.array(positions) @ inverse
    return replace(atoms)


def _part(atoms: _Atoms, use: np.ndarray) -> _Atoms:
    labels, lines, tails = ([value for value, keep in zip(values, use) if keep]
                            for values in (atoms.labels, atoms.lines, atoms.tails))
    return _Atoms(labels, atoms.f[use], lines, tails, atoms.cell)


def _read(overlayer: InputFile, bulk: InputFile) -> _Structure:
    a, matrix = _bulk_cell(bulk, 1e-3)
    unit, given, cell = np.eye(3), np.eye(3), np.eye(3)
    unit[:2, :2] = _reduced(a[:2, :2])
    inverse = np.linalg.inv(unit)
    given[:2] = np.rint(np.c_[a[:2, :2], [0, 0]] @ inverse)
    cell[:2, :2] = matrix @ given[:2, :2]
    given[2, 2] = cell[2, 2] = _PLANE[2, 2]
    temperature = [300.0]
    below = _atoms(bulk, "pb:", inverse, given, temperature)
    below = _part(below, below.f[:, 2] - below.f[:, 2].max() >= a[2, 2])  # CLEED ignores the others
    s = _Structure(unit, a[2] @ inverse, below, _atoms(overlayer, "po:", inverse, cell, temperature))
    for atoms, key in ((s.bulk, "pb"), (s.over, "po")):
        distance = np.linalg.norm(_fold(atoms.f[:, None] - atoms.f, atoms.cell) @ unit, axis=-1)
        names = np.array([label[0] for label in atoms.labels])
        twice = np.argwhere(np.triu((distance < _SAME_ATOM) & (names[:, None] == names), 1))
        if len(twice):
            raise ValueError("the atoms {} and {} of the lines '{}:' (from 0) are at the same place".format(
                *twice[0], key))
    return s


# ---- find the operations

def _check(atoms: _Atoms, cell: np.ndarray, operations: Sequence[_Operation], unit: np.ndarray, tolerance: float
           ) -> _Checked:
    """Check a complete group of operations with every atom of the file.

    Together with the shifts of the cell, an operation must put each atom on as many others as there are smallest cells
    in the cell of the file. Otherwise the atoms are a chain with steps below the tolerance, and the error is infinite.
    """
    copies = round(abs(np.linalg.det(atoms.cell) / np.linalg.det(cell)))
    images = np.array([atoms.f @ w + t for w, t in operations])
    vectors = _fold(images[:, :, None] - atoms.f, cell)
    apart = vectors @ unit
    length = np.linalg.norm(apart, axis=-1)
    length[:, atoms.other] = np.inf
    fixed = _fixed(atoms)
    pairs = fixed[:, None] & fixed
    partner = length <= np.where(pairs, tolerance, 2 * _WIDE * tolerance)
    # the exact place is the average of all images. The free atom does not count, if there are others
    count = partner[:, fixed].sum(axis=(0, 1))
    weight = partner & (fixed[:, None] | (count == 0))
    move = (vectors * weight[..., None]).sum(axis=(0, 1)) / np.maximum(weight.sum(axis=(0, 1)), 1)[:, None]
    new = atoms.f + move
    rest = _fold(np.array([new @ w + t for w, t in operations])[:, :, None] - new, cell) @ unit
    good = ((partner.sum(axis=1) == copies) & (partner.sum(axis=2) == copies)).all(axis=1)
    good &= (np.linalg.norm(rest, axis=-1) * partner).max(axis=(1, 2)) < 1e-6
    error = np.where(good, (np.where(partner, length, 0) * pairs).max(axis=(1, 2)), np.inf)
    return _Checked(error, partner, apart, move)


def _rarest(atoms: _Atoms, limit: float) -> tuple[int, np.ndarray]:
    """The atom which has the fewest possible partners, and these partners."""
    same = ~atoms.other & (abs(atoms.f[:, None, 2] - atoms.f[None, :, 2]) <= limit)
    atom = int(same.sum(axis=1).argmin())
    return atom, np.flatnonzero(same[atom])


def _smallest_cell(atoms: _Atoms, unit: np.ndarray, tolerance: float, whole: bool) -> np.ndarray:
    """The two shortest vectors which repeat all atoms, with ``whole`` only those of the lattice of the bulk."""
    file_cell = atoms.cell @ unit
    shifts = np.zeros((1, 3))  # in units of the cell of the file
    limit = tolerance if atoms.free is None else 2 * _WIDE * tolerance
    atom, partners = _rarest(atoms, limit)
    for t in _fold(atoms.f[partners] - atoms.f[atom], atoms.cell) * [1, 1, 0]:
        if whole:
            if np.linalg.norm((t - np.rint(t)) @ unit) > 2 * limit:
                continue
            t = np.rint(t)
        t = t @ np.linalg.inv(atoms.cell)
        steps = np.arange(1, len(atoms.f) + 1)[:, None] * t
        closed = np.linalg.norm(_fold(steps, _EYE) @ file_cell, axis=1) <= tolerance * np.arange(1, len(steps) + 1)
        if not closed.any() or closed[0]:
            continue
        order = int(closed.argmax()) + 1  # so many of these shifts give a vector of the cell
        more = (shifts[:, None] + (np.arange(order)[:, None] * np.rint(order * t) / order)).reshape(-1, 3)
        more = more[np.unique(((more + 1e-6) % 1 // 1e-5).astype(int), axis=0, return_index=True)[1]]
        cell = _shortest(more, atoms.cell, unit)
        if len(more) > len(shifts) and _check(atoms, cell, [_Operation(_EYE, 0 * t)], unit, tolerance
                                              ).error[0] <= tolerance:
            shifts = more
    return _shortest(shifts, atoms.cell, unit)


def _shortest(shifts: np.ndarray, cell: np.ndarray, unit: np.ndarray) -> np.ndarray:
    """The two shortest vectors of a lattice, given by one of its larger cells and all its points in this cell."""
    large = np.diag(cell.diagonal())
    large[:2, :2] = np.rint(_reduced((cell @ unit)[:2, :2]) @ np.linalg.inv(unit[:2, :2]))
    vectors = (_fold(shifts @ cell, large)[:, None] + _STEPS @ large).reshape(-1, 3)
    x, y, _ = (vectors @ unit).T
    vectors = vectors[np.lexsort((-y.round(6), -x.round(6), np.hypot(x, y).round(6)))]
    first = next(vector for vector in vectors if abs(vector).max() > 1e-6)
    area = abs(np.linalg.det(cell)) / len(shifts)
    new = (np.array([first, vector, cell[2]]) for vector in vectors)
    return next(cell for cell in new if abs(abs(np.linalg.det(cell)) - area) < 1e-3 * area) + 0.0


def _small_bulk(s: _Structure, tolerance: float) -> _Structure:
    """Use the smallest cell of the bulk as the unit, if the file has a larger one."""
    small = _smallest_cell(s.bulk, s.unit, tolerance, whole=False)
    small[2, 2] = 1
    inverse = np.linalg.inv(small)
    bulk, over = (replace(atoms, f=atoms.f @ inverse, cell=np.rint(atoms.cell @ inverse)) for atoms in (s.bulk, s.over))
    return _Structure(small @ s.unit, s.down @ inverse, bulk, over)


def _of_the_lattice(s: _Structure, tolerance: float) -> Iterator[tuple[float, np.ndarray]]:
    """The rotations and reflections of the bulk lattice, with the error of its vectors. The first is the identity."""
    for step in sorted(itertools.product((-1, 0, 1), repeat=4), key=lambda step: step != (1, 0, 0, 1)):
        w = np.eye(3)
        w[:2, :2] = np.reshape(step, (2, 2))
        longer = np.linalg.norm(w @ s.unit, axis=1) - np.linalg.norm(s.unit, axis=1)
        if abs(step[0] * step[3] - step[1] * step[2]) != 1 or abs(longer).max() > tolerance:
            continue
        left, _, right = np.linalg.svd(np.linalg.solve(s.unit, w @ s.unit))
        error = np.linalg.norm(s.unit @ (left @ right) - w @ s.unit, axis=1).max()
        stacking = np.linalg.norm(_fold(s.down @ w - s.down, _PLANE) @ s.unit)
        error = max(error, stacking * max(1.0, _DEPTH / abs(s.down[2])))
        if error <= tolerance:
            yield float(error), w


def _fit(parts: Sequence[tuple[_Atoms, np.ndarray]], w: np.ndarray, unit: np.ndarray, tolerance: float,
         rise: bool = False) -> tuple[float, np.ndarray] | None:
    """The best shift for a rotation or reflection, with the largest distance of an atom from the next one.

    ``parts`` are atoms and the cells which repeat them. With ``rise`` the shift can have a part along z.
    """
    source = parts[-1][0]
    atom, partners = _rarest(source, np.inf if rise else (3 if source.free is None else 2 * _WIDE) * tolerance)
    best = np.inf, np.zeros(3)
    for some in np.array_split(partners, 1 + len(partners) * len(source.f) ** 2 // 500_000):  # not too much memory
        shifts = (source.f[some] - source.f[atom] @ w) * [1, 1, rise]
        vectors, weights = [], []
        for atoms, cell in parts:
            apart = _fold((atoms.f @ w + shifts[:, None])[:, :, None] - atoms.f, cell) @ unit
            length = np.linalg.norm(apart, axis=-1)
            length[:, atoms.other] = np.inf
            nearest = length.argmin(axis=2)
            vectors.append(np.take_along_axis(apart, nearest[..., None, None], axis=2)[:, :, 0])
            weights.append((_fixed(atoms) & _fixed(atoms)[nearest])[..., None])
        vectors, weights = np.hstack(vectors), np.hstack(weights)
        middle = (vectors * weights).sum(axis=1) / np.maximum(weights.sum(axis=1), 1) * [1, 1, rise]
        errors = np.linalg.norm((vectors - middle[:, None]) * weights, axis=-1).max(axis=1)
        first = int(errors.argmin())
        if errors[first] < best[0]:
            best = float(errors[first]), shifts[first] - middle[first] @ np.linalg.inv(unit)
    return best if best[0] <= tolerance else None


def _closed(found: list[tuple[float, _Operation]]) -> list[tuple[float, _Operation]]:
    """Leave out the worst operations until two of them together always give another one."""
    found = found[:1] + sorted(found[1:], key=lambda element: element[0])
    while True:
        known = {tuple(element.w.flat) for _, element in found}
        if all(tuple((first.w @ second.w).flat) in known for _, first in found for _, second in found):
            return found
        found.pop()


def _exact(operations: list[_Operation], cell: np.ndarray, unit: np.ndarray) -> list[_Operation]:
    """Shifts which fit together exactly.

    Seen from the right origin, each shift is a sum of halves of the vectors of the smallest cell in all 17 groups. This
    origin is on the axis with the highest order, where most of the mirror lines meet, or on a mirror or glide line.
    """
    eye, steps, vectors, inverse = np.eye(2), _STEPS[:, :2], (cell @ unit)[:2, :2], np.linalg.inv(cell)
    ws = [(cell @ element.w @ inverse)[:2, :2] for element in operations]
    ts = [_fold(element.t @ inverse, _EYE)[:2] for element in operations]
    orders = [_order(element.w) for element in operations]
    main = int(np.argmax(orders))
    if orders[main] > 1:
        origins = (ts[main] + steps) @ np.linalg.inv(eye - ws[main])
    elif 0 in orders:
        main = orders.index(0)
        origins = (ts[main] + steps) @ (eye - ws[main]) / 4
    else:
        origins = np.zeros((1, 2))

    def rest(origin: np.ndarray, size: float) -> np.ndarray:  # distance of each shift from a multiple of size
        return _fold(np.array([t - origin @ (eye - w) for w, t in zip(ws, ts)]), eye * size) @ vectors

    def rank(origin: np.ndarray) -> tuple:
        through = np.linalg.norm(rest(origin, 1.0), axis=1) < 0.15 * np.linalg.norm(vectors[0])
        return -np.count_nonzero(through), round(np.linalg.norm(origin @ vectors), 3)

    origin = min(origins, key=rank)
    turns = [np.linalg.solve(vectors, w @ vectors) for w in ws]
    moved = np.linalg.lstsq(np.vstack([eye - turn.T for turn in turns]), rest(origin, 0.5).ravel(), rcond=1e-6)[0]
    errors = rest(origin + moved @ np.linalg.inv(vectors), 0.5) @ np.linalg.inv(vectors)
    return [_Operation(element.w, np.append(t - error, 0) @ cell) for element, t, error in zip(operations, ts, errors)]


def _symmetric_lattice(unit: np.ndarray, operations: Iterable[_Operation]) -> np.ndarray:
    """The average of the lattice vectors with those which are equivalent."""
    new = np.linalg.cholesky(np.mean([w @ unit @ unit.T @ w.T for w, _ in operations], axis=0))
    left, _, right = np.linalg.svd(np.linalg.solve(new, unit))
    return new @ left @ right


def _find(s: _Structure, tolerance: float) -> _Group:
    cell = _smallest_cell(s.over, s.unit, tolerance, whole=True)
    parts = ((s.bulk, _PLANE), (s.over, cell))
    lattice, found = {}, []
    for error, w in _of_the_lattice(s, tolerance):
        lattice[tuple(w.flat)] = error
        if _keeps(w, cell) and (fit := _fit(parts, w, s.unit, tolerance)):
            found.append((max(error, fit[0]), _Operation(w, fit[1])))
    while True:
        found = _closed(found)
        operations = _exact([element for _, element in found], cell, s.unit)
        unit = _symmetric_lattice(s.unit, operations)
        bulk, over = (_check(*part, operations, s.unit, tolerance) for part in parts)
        errors = np.max([[lattice[tuple(w.flat)] for w, _ in operations], bulk.error, over.error], axis=0)
        if len(found) == 1 or errors.max() <= tolerance and all(
                np.linalg.norm((atoms.f + new.move) @ unit - atoms.f @ s.unit, axis=1)[_fixed(atoms)].max(initial=0)
                <= tolerance for (atoms, _), new in zip(parts, (bulk, over))):
            return _Group(operations, cell, unit, float(errors.max()), bulk, over)
        found.pop(1 + int(errors[1:].argmax()))


def _nearly(s: _Structure, group: _Group, tolerance: float) -> tuple[list[Misfit], str, float, bool]:
    """The atoms which prevent a higher symmetry, its name and deviation, and whether one of them alone is enough.

    Each atom in turn may be somewhere else. If all others have the higher symmetry then, it can be the wrong one.
    """
    wide = _find(s, _WIDE * tolerance)
    if wide.height < 1.01 * group.height:
        return [], "", 0.0, False
    files = (("pb", s.bulk, wide.bulk), ("po", s.over, wide.over))

    def misfit(key: str, atoms: _Atoms, index: int, move: np.ndarray) -> Misfit:
        x, y, z = map(float, (atoms.f[index] + move) @ s.unit)
        return Misfit(key, index, atoms.labels[index][0], float(np.linalg.norm(move @ s.unit)), (x, y, z))

    def fits() -> bool:  # fast: another origin moves all images of the atoms by the same vector
        low, high = np.inf, -np.inf
        for _, atoms, new in files:
            use = (new.partner & _fixed(atoms) & _fixed(atoms)[:, None])[..., None]
            low = np.minimum(low, np.where(use, new.vectors, np.inf).min(axis=(1, 2)))
            high = np.maximum(high, np.where(use, new.vectors, -np.inf).max(axis=(1, 2)))
        return bool((high - low).max() <= 2 * tolerance)

    alone = []
    for key, atoms, _ in files:
        for index in range(len(atoms.f)):
            atoms.free = index
            if fits() and (trial := _find(s, tolerance)).height > 0.99 * wide.height:
                alone.append(misfit(key, atoms, index, (trial.bulk if key == "pb" else trial.over).move[index]))
        atoms.free = None
    every = alone or [misfit(key, atoms, index, move) for key, atoms, found in files
                      for index, move in enumerate(found.move) if np.linalg.norm(move @ s.unit) > tolerance]
    every.sort(key=lambda misfit: -misfit.distance)
    return every, _name(wide, _elements(wide)[1]), wide.deviation, bool(alone)


# ---- axes and lines

def _next_to_origin(point: np.ndarray, vectors: np.ndarray) -> np.ndarray:
    """The image of a point which is next to the origin (angstrom)."""
    images = (_fold(point, np.eye(2)) + _STEPS[:, :2]) @ vectors
    length = np.hypot(*images.T).round(5)
    best = images[length == length.min()].round(6)
    return best[np.lexsort((-best[:, 1], -best[:, 0]))[0]] + 0.0


def _elements(group: _Group) -> tuple[list[Axis], list[Line]]:
    axes: list[Axis] = []
    lines: list[Line] = []
    for w, t in group.in_cell():
        order = _order(w)
        if order > 1:
            axes += [Axis(order, *map(float, _next_to_origin(place, group.vectors)))
                     for place in (t + _STEPS[:, :2]) @ np.linalg.inv(np.eye(2) - w)]
        elif order == 0:
            lines += _lines(w, t, group.vectors)
    axes.sort(key=lambda axis: (-axis.order, round(np.hypot(axis.x, axis.y), 4), axis.y, axis.x))
    places: list[Axis] = []
    for axis in axes:  # a sixfold axis is also a threefold and a twofold one
        if not any(np.hypot(*_fold(np.subtract(axis[1:], other[1:]), group.vectors)) < 1e-3 for other in places):
            places.append(axis)
    return places, sorted(lines, key=lambda line: (round(line.angle, 3), line.glide > 0))


def _along(w: np.ndarray, vectors: np.ndarray) -> np.ndarray:
    """The shortest vector of the lattice on a mirror line."""
    on_line = [step for step in _STEPS[:, :2] if step.any() and (step @ w == step).all()]
    return min(on_line, key=lambda step: round(np.hypot(*(step @ vectors)), 6))


def _lines(w: np.ndarray, t: np.ndarray, vectors: np.ndarray) -> list[Line]:
    """The two sets of parallel lines in the smallest cell which belong to a reflection."""
    direction = _along(w, vectors) @ vectors
    length = np.hypot(*direction)
    if tuple(direction[::-1].round(6)) < (0, 0):
        direction = -direction
    normal = np.array([-direction[1], direction[0]]) / length
    period = abs(np.linalg.det(vectors)) / length  # distance of the next row of lattice points
    found: dict[float, float] = {}
    for shift in t + _STEPS[:, :2]:
        place = float(shift @ (np.eye(2) - w) @ vectors @ normal) / 4
        place -= period * np.floor(place / period + 0.5 - 1e-6)
        glide = float(np.hypot(*(shift @ (np.eye(2) + w) @ vectors))) / 2
        key = next((key for key in found if abs(key - place) < 1e-4), place)
        found[key] = min(glide, found.get(key, np.inf))
    angle = round(float(np.degrees(np.arctan2(direction[1], direction[0]))), 8) % 180.0
    return [Line(angle, *map(float, place * normal + 0.0), glide if glide > 1e-4 else 0.0)
            for place, glide in found.items()]


def _name(group: _Group, lines: Sequence[Line]) -> str:
    """The plane group, with its short name in the International Tables."""
    ws = [w for w, _ in group.in_cell()]
    order = max(map(_order, ws))
    reflections = [w for w in ws if _order(w) == 0]
    if not reflections:
        return f"p{max(order, 1)}"
    angles = {round(line.angle, 2) for line in lines}
    mirrors = {round(line.angle, 2) for line in lines if line.glide == 0}
    # in a centred lattice, reflections move some lattice points by a vector along the line
    centred = any((step + step @ w == _along(w, group.vectors)).all() for w in reflections for step in _STEPS[:, :2])
    if order == 1:
        return "cm" if centred else "pm" if mirrors else "pg"
    if order == 2:
        return "c2mm" if centred else {2: "p2mm", 1: "p2mg", 0: "p2gg"}[len(mirrors)]
    if order == 6:
        return "p6mm"
    along = np.hypot(*(np.array([_along(w, group.vectors) for w in reflections]) @ group.vectors).T)
    short = along < 1.2 * np.hypot(*group.vectors[0])  # lines along the shortest vectors
    if order == 3:
        return "p31m" if short.any() else "p3m1"
    return "p4mm" if len(mirrors) == len(angles) else "p4gm"


# ---- the result

@dataclass
class Symmetry:
    """The symmetry of a surface, from :func:`find_symmetry`. ``print`` shows it with all lines for the files."""

    group: str  #: plane group, for example ``p3m1``
    axes: list[Axis]  #: rotation axes in the smallest cell, the highest order first
    lines: list[Line]  #: mirror and glide lines in the smallest cell
    deviation: float  #: largest distance of an atom from the place of its partner, in angstrom
    tolerance: float
    nearly: list[Misfit]  #: atoms which prevent a higher symmetry
    nearly_group: str  #: this higher symmetry, or an empty text
    nearly_deviation: float  #: the tolerance which it would need, in angstrom
    one_is_wrong: bool  #: only one of the atoms in ``nearly`` must be moved, not all of them
    order: int  #: how many equivalent beams the lines for cleed_sym use, 1 if there are none
    axis: tuple[float, float]  #: position of the axis or the mirror lines which they use
    bulk_lines: list[str]  #: ``sr:`` or ``sm:`` for the bulk file, for atoms which were moved with :meth:`files`
    units: int  #: so many bulk units must be written into one for cleed_sym
    search_lines: list[str]  #: ``sr:`` or ``spn:`` and ``spp:`` for the overlayer file
    parameters: int  #: their number in a search
    domains: int  #: kinds of domains with the same energy
    messages: list[str]  #: about lines in the files which do not fit to the symmetry
    _structure: _Structure = field(repr=False)
    _group: _Group = field(repr=False)
    _crystal: list[_Operation] = field(repr=False)
    _files: tuple[InputFile, InputFile | None] = field(repr=False)
    _incidence: np.ndarray | None = field(repr=False)  # direction parallel to the surface, None for normal incidence

    def files(self) -> tuple[InputFile, InputFile]:
        """New files for the overlayer and the bulk, with the lines for this symmetry.

        The axis or the point where the mirror lines meet is at the origin. The atoms, ``a1``, ``a2`` and ``a3`` are
        exactly symmetric: apart from the new origin, no atom moves by more than the tolerance. Lines which are replaced
        (see :attr:`replaced`) stay as comments. All others do not change.
        """
        return _new_files(self)

    @property
    def replaced(self) -> list[str]:
        """The lines with symmetry or search parameters which :meth:`files` replaces."""
        return [file.lines[number].strip() for file, numbers, _ in _changes(self, *self._files) for number in numbers]

    def equivalent_beams(self, beams: Iterable[tuple[float, float]] | None = None, domains: bool = False
                         ) -> list[Beams]:
        """Beams with the same intensity, for the angles of incidence in the bulk file.

        ``beams`` are for example those of a result file (``curves.beams``), otherwise the first ones. With ``domains``
        the experiment shows all kinds of domains, with the same area each. ``sum`` is what must be added from these
        beams, also if they are from ``cleed_sym``, which calculates only one beam of each group.
        """
        return _equivalent_beams(self, beams, domains)

    def check_control(self, control: InputFile, beams: Iterable[tuple[float, float]] | None = None) -> list[str]:
        """Say for each list ``ti=`` of a control file whether its beams belong together.

        ``beams`` are those of the result file. ``crfac`` leaves out the others.
        """
        return _check_control(self, control, beams)

    def text(self, result: Curves | Iterable[tuple[float, float]] | None = None) -> str:
        """The same as ``print``, with the sums ``ti=`` for a result file (:class:`Curves`), or for a list of beams.

        For a result file, it also says whether beams which should be equal have different intensities there.
        """
        return _text(self, result)

    def __str__(self) -> str:
        return self.text()


def find_symmetry(overlayer: InputFile, bulk: InputFile | None = None, tolerance: float = 0.01) -> Symmetry:
    """Find the plane group of a surface, and what CLEED can use of it.

    ``overlayer`` and ``bulk`` are the ``.inp`` and the ``.bul`` file (:class:`InputFile`). Without ``bulk`` the first
    file must contain both. An operation belongs to the symmetry if it puts each atom of the overlayer and of the bulk
    on another one with the same phase shifts and the same vibration, within ``tolerance`` (angstrom).

    All layers of the bulk count, not only the first one: Ni(111) has threefold axes, not sixfold ones.
    """
    if not 1e-4 <= tolerance <= 0.05:
        raise ValueError("the tolerance must be between 0.0001 and 0.05 angstrom")
    s = _small_bulk(_read(overlayer, bulk or overlayer), tolerance)
    group = _find(s, tolerance)
    axes, lines = _elements(group)
    incidence = _incidence(bulk or overlayer)
    order, place, units, bulk_lines = _for_cleed_sym(s, group, axes, lines)
    if incidence is not None or any(label[1] == "nd3" for label in s.bulk.labels + s.over.labels):
        order, units, bulk_lines = 1, 1, []
    crystal = _crystal_operations(s, group, tolerance)
    result = Symmetry(
        _name(group, lines), axes, lines, group.deviation, tolerance, *_nearly(s, group, tolerance), order, place,
        bulk_lines, units, *_search_lines(s, group), len(crystal) // len(group.operations), [], s, group, crystal,
        (overlayer, bulk), incidence)
    result.messages = _check_lines(result)
    return result


def _incidence(bulk: InputFile) -> np.ndarray | None:
    """Direction of the electron beam parallel to the surface. The LEED programs read the angles in the bulk file."""
    theta, phi = (float(bulk[key].split()[0]) if key in bulk else 0.0 for key in ("it", "ip"))
    return np.array([np.cos(np.radians(phi)), np.sin(np.radians(phi)), 0]) if abs(theta) > 1e-6 else None


def _through(group: _Group, place: Sequence[float], near: float = 1e-4) -> list[_Operation]:
    """The operations which do not move a point (angstrom)."""
    point = np.array([*place, 0]) @ np.linalg.inv(group.unit)
    return [element for element in group.operations
            if np.linalg.norm(_fold(point @ element.w + element.t - point, group.cell) @ group.unit) < near]


def _line_direction(matrix: np.ndarray) -> np.ndarray:
    """Unit vector which a reflection, or the projection on its line, does not change."""
    values, vectors = np.linalg.eigh((matrix + matrix.T)[:2, :2] / 2)
    direction = vectors[:, values.argmax()]
    return direction * (-1 if tuple(direction[::-1].round(6)) < (0, 0) else 1) + 0.0


def _exact_down(s: _Structure, group: _Group) -> np.ndarray:
    return np.mean([s.down @ w - np.rint(s.down @ w - s.down) for w, _ in group.operations], axis=0)


def _for_cleed_sym(s: _Structure, group: _Group, axes: list[Axis], lines: list[Line]
                   ) -> tuple[int, tuple[float, float], int, list[str]]:
    """The best that ``cleed_sym`` knows: one axis, or mirror lines through one point."""
    down = _exact_down(s, group)

    def units_for(elements: list[_Operation]) -> int:  # the shift from unit to unit must have the symmetry, too
        shifts = ((units, units * down + place) for units in range(1, 7) for place in _places(s.over.cell, s.bulk.cell))
        return next((units for units, shift in shifts if all(
            abs(_fold(shift @ w - shift, s.over.cell)).max() < 1e-5 for w, _ in elements)), 0)

    best = (0, 0, False, 0.0), 1, (0.0, 0.0), 1, []
    for x, y in dict.fromkeys([axis[1:] for axis in axes] + [(line.x, line.y) for line in lines if not line.glide]):
        fixed = [element for element in _through(group, (x, y))
                 if _keeps(element.w, s.bulk.cell) and _keeps(element.w, s.over.cell)]
        for mirrors in (False, True):
            elements = [element for element in fixed if (_order(element.w) == 0) == mirrors]
            order = 2 * len(elements) if mirrors else max([_order(w) for w, _ in elements], default=1)
            units = units_for(elements)
            rank = -order, units, mirrors, round(np.hypot(x, y), 4)
            if order > 1 and units and rank < best[0]:
                directions = [_line_direction(np.linalg.solve(group.unit, w @ group.unit))
                              for w, _ in elements * mirrors]
                directions.sort(key=lambda direction: np.arctan2(*direction[::-1]))
                best = rank, order, (x, y), units, [
                    f"sm: {x:.6f} {y:.6f}" for x, y in np.round(directions, 6) + 0.0] or [f"sr: {order} 0 0"]
    return best[1:]


def _crystal_operations(s: _Structure, group: _Group, tolerance: float) -> list[_Operation]:
    """Rotations and reflections of the endless crystal, which turn this surface to one with the same energy.

    They may shift the crystal in z. Such domains are on terraces with another height.
    """
    lattice = np.array([*_PLANE[:2], s.down])
    fits = [(error, w, _fit([(s.bulk, lattice)], w, s.unit, tolerance, rise=True))
            for error, w in _of_the_lattice(s, tolerance)]
    crystal = [element for _, element in _closed([(max(error, fit[0]), _Operation(w, fit[1]))
                                                  for error, w, fit in fits if fit])]
    known, every = ({tuple(w.flat) for w, _ in found} for found in (group.operations, crystal))
    return crystal if known <= every else group.operations


def _search_lines(s: _Structure, group: _Group) -> tuple[list[str], int]:
    """Lines for ``csearch`` which keep the symmetry and the smallest cell, and the number of parameters."""
    turns = [np.linalg.solve(group.unit, w @ group.unit)[:2, :2].T for w, _ in group.operations]
    partner = group.over.partner
    coefficients: dict[tuple[int, str], dict[int, float]] = {}
    number = 0
    for atom in range(len(s.over.f)):
        if (atom, "z") in coefficients:
            continue
        # the part of a movement which all operations keep that do not move this atom
        free = np.mean([turn for turn, use in zip(turns, partner[:, atom, atom]) if use], axis=0)
        rank = round(np.trace(free))
        directions = list(np.eye(2)) if rank == 2 else [_line_direction(free)] if rank == 1 else []
        for operation, image in np.argwhere(partner[:, atom]).tolist():
            for index, direction in enumerate(directions):
                for letter, value in zip("xy", turns[operation] @ direction):
                    coefficients.setdefault((image, letter), {})[number + index] = value
            coefficients.setdefault((image, "z"), {})[number + rank] = 1.0
        number += rank + 1
    copies = partner[0].sum(axis=0).max()
    if len(turns) == copies == 1:
        return [], number
    if copies == 1 and max(_order(w) for w, _ in group.operations) == len(turns):
        return ["sz: 0", f"sr: {len(turns)} 0 0"], number
    lines = [f"spn: {number}"]
    for (atom, letter), values in sorted(coefficients.items()):
        row = [values.get(index, 0.0) for index in range(max(values) + 1)]
        if np.any(np.round(row, 7)):
            lines.append(f"spp: {atom} {letter} " + " ".join(f"{round(value, 7) + 0.0:.7g}" for value in row))
    return lines, number


# ---- new files

def _set(file: InputFile, key: str, vector: np.ndarray) -> None:
    """Replace the numbers of a vector, and nothing else in its line."""
    for number in file._find(key)[-1:]:
        line = file.lines[number]
        start = line.index(":") + 1
        end = _numbers(line, start, len(vector))[-1].end()
        file.lines[number] = line[:start] + "".join(f" {value:.6f}" for value in np.round(vector, 6) + 0.0) + line[end:]


def _changes(r: Symmetry, overlayer: InputFile, bulk: InputFile | None) -> list[tuple[InputFile, list[int], list[str]]]:
    """For each file the old lines with symmetry or search parameters, and the new ones, if they are different."""
    axis, search = ("sr", "sm"), ("sr", "sm", "sz", "spn", "spp") if r.search_lines else ("sr", "sm")
    if bulk:
        files = [(bulk, axis, r.bulk_lines), (overlayer, search, r.search_lines)]
    else:
        files = [(overlayer, search, list(dict.fromkeys(r.bulk_lines + r.search_lines)))]
    changes = [(file, sorted(number for key in keys for number in file._find(key)), new) for file, keys, new in files]
    return [(file, numbers, new) for file, numbers, new in changes
            if [file.lines[number].split() for number in numbers] != [line.split() for line in new]]


def _new_files(r: Symmetry) -> tuple[InputFile, InputFile]:
    s, group = r._structure, r._group
    overlayer = r._files[0].copy()
    bulk = r._files[1].copy() if r._files[1] else overlayer
    down = _exact_down(s, group) @ group.unit
    for number in (number for number, line in enumerate(bulk.lines) if line.lower().lstrip(" \t").startswith("pb:")):
        if number not in s.bulk.lines:
            bulk.lines[number] = f"# outside of the bulk unit, not used: {bulk.lines[number]}"
    for file, vectors in ((bulk, s.bulk.cell), (overlayer, s.bulk.cell), (bulk, s.over.cell), (overlayer, s.over.cell)):
        for number, vector in enumerate((vectors[:2] @ group.unit)[:, :2], 1):
            _set(file, f"{'a' if vectors is s.bulk.cell else 'b'}{number}", vector)
    _set(bulk, "a3", r.units * down)
    for file, atoms, checked, units in ((bulk, s.bulk, group.bulk, r.units), (overlayer, s.over, group.over, 1)):
        places = (atoms.f + checked.move) @ group.unit - [*r.axis, 0]
        for number, place, tail in zip(atoms.lines, places, atoms.tails):
            line = file.lines[number]
            head = line[:InputFile(line)._atom_lines()[0][2][0][0]]
            file.lines[number] = "\n".join(
                head + " ".join(f"{value:.6f}" for value in np.round(place + unit * down, 6) + 0.0) + tail
                for unit in range(units))
    for file, old, new in _changes(r, overlayer, bulk if r._files[1] else None):
        for number in old:
            file.lines[number] = f"# replaced: {file.lines[number]}"
        file.lines += new
    return tuple(InputFile("\n".join(file.lines)) for file in (overlayer, bulk))


# ---- beams

class _Pattern:
    """The beams of a surface. Each one is a pair of whole numbers: multiples of the vectors of the superstructure."""

    def __init__(self, r: Symmetry, beams: Iterable[tuple[float, float]] | None = None):
        s, unit = r._structure, r._group.unit[:2, :2]
        self.cell = s.over.cell[:2, :2]
        # a1 and a2 as the programs use them: right-handed, with an angle of 90 degrees or more
        a = s.bulk.cell[:2, :2].copy()
        first, second = a @ unit
        if first @ second > 1e-3 * np.hypot(*first) * np.hypot(*second):
            a[1] = -a[1]
        self.a = a if np.linalg.det(a @ unit) > 0 else a[::-1]
        self.vectors = np.linalg.inv(self.cell).T @ self.a.T  # of the superstructure, as beams (h, k)
        self.lengths = np.linalg.inv(self.a @ unit).T
        self.own = r._group.operations
        self.crystal = r._crystal
        if r._incidence is not None:  # only the mirror line in the plane of incidence is left
            self.own = self.crystal = [element for element in self.own if np.linalg.norm(
                r._incidence @ np.linalg.solve(r._group.unit, element.w @ r._group.unit) - r._incidence) < 1e-3]
        self.shifts = _places(s.over.cell, r._group.cell)
        self.result = None
        if beams is not None:
            beams = [tuple(beam) for beam in beams]
            self.result = [self.number(beam) for beam in beams], np.reshape(beams, (-1, 2))
        self.numbers = self.first() if self.result is None else self.sort(self.result[0])

    def near(self, beam: Sequence[float], lattice: bool = False) -> list[tuple[float, tuple[int, int]]]:
        """The beams which ``crfac`` can take for these indices, with their distance. It takes the first one.

        It looks for them in the result file. Without a file, or with ``lattice``, it can be any beam of the surface.
        """
        if self.result is None or lattice:
            inverse = np.linalg.inv(self.vectors)
            middle, reach = beam @ inverse, _SAME_BEAM * abs(inverse).max(axis=0) + 1e-6
            numbers = list(itertools.product(*(range(int(np.ceil(low)), int(np.floor(high)) + 1)
                                               for low, high in zip(middle - reach, middle + reach))))
            values = np.reshape(numbers, (-1, 2)) @ self.vectors
        else:
            numbers, values = self.result
        distance = abs(values - beam).sum(axis=1)
        return [(float(distance[index]), numbers[index]) for index in distance.argsort(kind="stable")
                if distance[index] < _SAME_BEAM + 1e-6]

    def number(self, beam: Sequence[float]) -> tuple[int, int]:
        """The numbers of a beam which is given with a few decimals."""
        found = self.near(beam, lattice=True)
        if not found:
            raise ValueError("this surface has no beam ({:g},{:g})".format(*beam))
        return found[0][1]

    @functools.cached_property
    def digits(self) -> int | None:
        """So many decimals that each name finds its own beam in ``crfac``, or None if this is not possible."""
        numbers = self.result[0] if self.result else []
        if len(set(numbers)) < len(numbers):
            return None  # two beams of the file are nearest to the same beam of the surface
        # rounding changes both indices by up to half of the last digit, but the own beam must stay the nearest one
        shortest = min((distance for distance, _ in self.near((0, 0), lattice=True)[1:]), default=1.0)

        def fits(number: tuple[int, int], digits: int) -> bool:
            first, *others = self.near(self.rounded(number, digits)) or [(0.0, None)]
            return first[1] == number and not any(distance < first[0] + 1e-6 for distance, _ in others)

        return next((digits for digits in range(2, 7) if 2 * 10**-digits < shortest - 1e-6
                     and all(fits(number, digits) for number in numbers)), None)

    def rounded(self, number: Sequence[int], digits: int) -> list[float]:
        return [float(f"{index:.{digits}f}") + 0.0 for index in self.beam(number)]

    def name(self, number: Sequence[int]) -> str:
        """The indices for a control file."""
        return "({:.{digits}f},{:.{digits}f})".format(*self.rounded(number, self.digits), digits=self.digits)

    def beam(self, number: Sequence[int]) -> tuple[float, float]:
        """The indices (h, k)."""
        return tuple(((number @ self.vectors).round(9) + 0.0).tolist())

    def first(self) -> list[tuple[int, int]]:
        """All beams up to the longest one of (1,0), (0,1) and (1,1)."""
        limit = np.linalg.norm(np.array([[1, 0], [0, 1], [1, 1]]) @ self.lengths, axis=1).max() * 1.001
        size = int(limit * np.linalg.norm(np.linalg.inv(self.vectors @ self.lengths), axis=0).max()) + 1
        numbers = np.array(list(itertools.product(range(-size, size + 1), repeat=2)))
        numbers = numbers[np.linalg.norm(numbers @ self.vectors @ self.lengths, axis=1) <= limit]
        return self.sort(map(tuple, numbers.tolist()))

    def sort(self, numbers: Iterable[tuple[int, int]]) -> list[tuple[int, int]]:
        def key(number: tuple[int, int]) -> tuple:
            h, k = self.beam(number)
            return round(np.hypot(*(np.array([h, k]) @ self.lengths)), 4), round(-h, 4), round(-k, 4)
        return sorted(set(numbers), key=key)

    def turned(self, number: Sequence[int], operations: Iterable[_Operation]
               ) -> list[tuple[tuple[int, int], np.ndarray]]:
        """The images of a beam, with the shifts. Domains can have beams where this surface has none: not these."""
        inverse = np.linalg.inv(self.cell)
        images = [(number @ (self.cell @ np.linalg.inv(w[:2, :2]) @ inverse).T, t) for w, t in operations]
        return [(tuple(np.rint(image).astype(int).tolist()), t) for image, t in images if _whole(image)]

    def groups(self, number: tuple[int, int], domains: bool) -> list[list[tuple[int, int]]]:
        """Groups of beams with the same intensity. Different groups are equal in the average of the domains."""
        groups: list[list[tuple[int, int]]] = []
        for image, _ in self.turned(number, self.crystal if domains else self.own):
            if not any(image in group for group in groups):
                groups.append(self.sort(other for other, _ in self.turned(image, self.own)))
        return groups

    def dark(self, number: tuple[int, int]) -> bool:
        phases = [number @ np.linalg.inv(self.cell).T @ (t + shift)[:2]
                  for image, t in self.turned(number, self.own) if image == number for shift in self.shifts]
        return bool(max(abs(phase - round(phase)) for phase in phases) > 1e-4)


def _sums(pattern: _Pattern, domains: bool) -> Iterator[tuple[list, list, bool]]:
    """Equal beams, the number of times which each one counts in their sum, and whether they are always 0."""
    here, done = set(pattern.numbers), set()
    for number in pattern.numbers:
        if number in done:
            continue
        members, total, dark = [], [], True
        for group in pattern.groups(number, domains):
            known = [other for other in group if other in here]
            done.update(group)
            members += known
            dark = dark and pattern.dark(group[0])
            total += [(1, other) for other in known] if known == group else [(len(group), other) for other in known[:1]]
        common = np.gcd.reduce([count for count, _ in total])
        yield pattern.sort(members), [(int(count // common), other) for count, other in total], dark


def _equivalent_beams(r: Symmetry, beams: Iterable[tuple[float, float]] | None, domains: bool) -> list[Beams]:
    pattern = _Pattern(r, beams)
    return [Beams(tuple(map(pattern.beam, members)), tuple((count, pattern.beam(number)) for count, number in total),
                  dark) for members, total, dark in _sums(pattern, domains)]


def _compare(r: Symmetry, pattern: _Pattern, curves: Curves) -> list[str]:
    """A warning if beams which should be equal have different intensities in a result file."""
    column = {number: index for index, number in enumerate(pattern.result[0])}
    worst, text = 0.01, []
    for members, _, dark in _sums(pattern, domains=False):
        values = curves.intensity[:, [column[number] for number in members]]
        row = int(np.ptp(values, axis=1).argmax())
        low, high = values[row].argmin(), values[row].argmax()
        if not dark and values[row, high] - values[row, low] > worst * values.max():
            worst = (values[row, high] - values[row, low]) / values.max()
            text = [f"  WARNING: beams which should be equal differ by up to {100 * worst:.0f} % of their maximum in "
                    "this result file:", f"  {pattern.name(members[high])} has {values[row, high]:.4g} and "
                    f"{pattern.name(members[low])} has {values[row, low]:.4g} at {curves.energy[row]:g} eV."]
    if text and r.deviation <= _ROUNDING:
        text.append("  Is it the result of other files?")
    return text


_NO_NAMES = "Not possible: some beams have nearly the same indices, crfac would take the wrong ones."
_BEAM = re.compile(r"\s*([-+]?)\s*(?:({0})\s*\*)?\s*\(\s*({0})\s*,\s*({0})\s*\)(?:\s*\*\s*({0}))?\s*".format(
    r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"))


def _check_control(r: Symmetry, control: InputFile, beams: Iterable[tuple[float, float]] | None) -> list[str]:
    pattern, text = _Pattern(r, beams), []
    if not pattern.digits:
        return [_NO_NAMES]
    for line_number, line in enumerate(control.lines, 1):
        found = None if line.startswith("#") else re.search(r"ti=([^:#=]*?)(?=\s*(?:[:#]|$)|\s+\w\w=)", line)
        if found:
            name = re.search(r"id=\s*([-+\w]+)", line)
            title = f"line {line_number}" + (f" (id={name[1]})" if name else "")
            try:
                text.append(f"{title}: {_check_sum(pattern, found[1])}")
            except ValueError as error:
                text.append(f"{title}: ERROR, {error}")
    return text


def _check_sum(pattern: _Pattern, text: str) -> str:
    """Whether a list of beams is complete: the same weight for each beam of the experiment which it contains."""
    total: dict[tuple[int, int], float] = {}
    place, note = 0, ""
    while place < len(text):
        match = _BEAM.match(text, place)
        if not match or place and not match[1]:
            raise ValueError(f"this list cannot be read: {text}")
        beam = float(match[3]), float(match[4])
        wanted, number = pattern.number(beam), next((number for _, number in pattern.near(beam)), None)
        weight = float(match[2] or 1) * float(match[5] or 1) * (-1 if match[1] == "-" else 1)
        if number != wanted:
            note += f"crfac {f'takes {pattern.name(number)} instead of' if number else 'leaves out'} "
            note += f"{pattern.name(wanted)}, it is not in the result file. "
        if number:
            total[number] = total.get(number, 0.0) + weight
        place = match.end()
    if not total:
        raise ValueError(f"{note}No beam is left")
    if min(total.values()) <= 0:
        return note + "not checked, because it has a difference of beams"
    complete, missing, done = 0, [], set()
    for number in total:
        if number in done:
            continue
        groups = [group for group in pattern.groups(number, True) if not pattern.dark(group[0])] or [[number]]
        done.update(itertools.chain(*groups))
        weights = [sum(total.get(other, 0.0) for other in group) / len(group) for group in groups]
        if min(weights) > 0.98 * max(weights):
            complete += 1
            continue
        lacking = [pattern.name(group[0]) for group, weight in zip(groups, weights) if not weight]
        missing.append(f"{pattern.name(number)} needs " + (f"also {', '.join(lacking)}" if lacking else
                                                                  "other weights"))
    if not missing:
        return note + ("one complete group" if complete == 1 else
                       f"{complete} complete groups. Only right if the measured curve is their sum")
    if complete + len(missing) > 1:
        return note + "MIXES beams which are not equivalent: " + "; ".join(missing)
    return note + f"INCOMPLETE if all kinds of domains have the same area: {missing[0]}"


def _check_lines(r: Symmetry) -> list[str]:
    """Compare lines which are already in the files with the symmetry."""
    messages = []
    overlayer, bulk = r._files
    near = 3 * r.tolerance
    for file, title in ((bulk or overlayer, "bulk file" if bulk else "file"), (bulk and overlayer, "overlayer file")):
        if file and "sr" in file:
            order, *place = [float(word) for word in file["sr"].split()[:3]]
            if order > 1 and not any(_order(w) == order for w, _ in _through(r._group, place, near)):
                messages.append(f"WRONG in the {title}: sr: {file['sr']}. There is no such axis at this place.")
    for number in (bulk or overlayer)._find("sm"):
        words = (bulk or overlayer).lines[number].split(":", 1)[1].split("#")[0].split()[:2]
        direction = np.array(words, dtype=float) / np.hypot(*map(float, words))
        mirrors = [_line_direction(np.linalg.solve(r._group.unit, w @ r._group.unit))
                   for w, _ in _through(r._group, (0, 0), near) if _order(w) == 0]
        if not any(abs(np.linalg.det([direction, mirror])) < 0.01 for mirror in mirrors):
            messages.append(f"WRONG in the {'bulk file' if bulk else 'file'}: sm: {' '.join(words)}. There is no such "
                            "mirror line through the origin.")
    if bulk and any(key in overlayer and (key not in bulk or bulk[key] != overlayer[key]) for key in ("it", "ip")):
        messages.append("Only csearch uses the angles it: and ip: in the overlayer file. The beams below are for those "
                        "in the bulk file.")
    return messages


# ---- the text

def _number(value: float, digits: int = 4) -> str:
    return f"{round(value, digits) + 0.0:.{digits}f}"


def _elements_text(r: Symmetry) -> list[str]:
    text = []
    for order in sorted({axis.order for axis in r.axes}, reverse=True):
        places = ", ".join(f"({_number(axis.x)}, {_number(axis.y)})" for axis in r.axes if axis.order == order)
        text.append(f"  {order}-fold axis   {places}")
    together: dict[str, list[str]] = {}
    for line in r.lines:
        if not line.glide:
            together.setdefault(f"({_number(line.x)}, {_number(line.y)})", []).append(f"{line.angle:.1f}")
    text += [f"  mirror line   through {place}, along {', '.join(angles)} degrees"
             for place, angles in together.items()]
    size = round(abs(np.linalg.det(r._structure.over.cell) / np.linalg.det(r._group.cell)))
    if size > 1:
        first, second = (f"({_number(x)}, {_number(y)})" for x, y in r._group.vectors)
        text.append(f"  The cell in the files is {size} times too large, {first} and {second} are enough.")
    return text


def _nearly_text(r: Symmetry) -> list[str]:
    if not r.nearly_group:
        return []
    if not r.nearly:
        reason = "The atoms or the vectors a1, a2 and a3 are a little outside of the tolerance."
    elif not r.one_is_wrong:
        reason = "No single atom is wrong. If the surface is not really distorted, correct these atoms:"
    else:
        reason = ("This" if len(r.nearly) == 1 else "One of these") + " atom" + "s" * (len(r.nearly) > 1)
        reason += " is not at the right place for it. A typing error?"
    text = ["", f"NEARLY {r.nearly_group}, with deviations up to {r.nearly_deviation:.3f} A. {reason}"]
    text += [f"  {misfit.file}: atom {misfit.index} ({misfit.name}, counted from 0) is {misfit.distance:.3f} A away "
             f"from ({', '.join(map(_number, misfit.expected))})" for misfit in r.nearly[:_ROWS]]
    return text + [f"  ... and {len(r.nearly) - _ROWS} more"] * (len(r.nearly) > _ROWS)


def _bulk_text(r: Symmetry) -> list[str]:
    title = "Bulk file, for cleed_sym: "
    if not r.bulk_lines:
        labels = r._structure.bulk.labels + r._structure.over.labels
        return [title + ("nothing, it needs normal incidence (it: 0)" if r._incidence is not None else
                         "nothing, it cannot use nd3" if any(label[1] == "nd3" for label in labels) else
                         "nothing, it does not know glide lines" if r.lines else "nothing")]
    x, y = (_number(value, 6) for value in r.axis)
    mirrors = r.bulk_lines[0].startswith("sm")
    text = [title + f"{r.order} equal beams are calculated as one"]
    text += [f"  {line}" for line in r.bulk_lines] if mirrors else [f"  sr: {r.order} {x} {y}"]
    if mirrors and np.hypot(*r.axis) > 1e-4:
        text.append(f"  First subtract ({x}, {y}) from all atoms: the lines go through the origin. --write does it.")
    if r.units > 1:
        text.append(f"  First write {r.units} bulk units as one, because of the superstructure. --write does it.")
    return text


def _beams_text(r: Symmetry, result: Curves | Iterable[tuple[float, float]] | None) -> list[str]:
    """Lists for the control file."""
    pattern = _Pattern(r, result.beams if isinstance(result, Curves) else result)
    if not pattern.digits:
        return [f"  {_NO_NAMES}"]
    groups = [group for group in _sums(pattern, domains=True) if any(map(any, group[0]))]
    rows = groups if result is not None else groups[:_ROWS]
    text = [f"  always 0: {' '.join(map(pattern.name, members))}" if dark else
            "  ti=" + "+".join(pattern.name(other) + f"*{count}" * (count > 1) for count, other in total)
            for members, total, dark in rows]
    text += [f"  ... and {len(groups) - len(rows)} more up to (1,1)"] * (len(groups) > len(rows))
    if r.deviation > _ROUNDING:
        text += [f"  The atoms differ by up to {r.deviation:.3f} A from the exact symmetry. So equal beams are only "
                 "nearly equal,",
                 "  and those which are always 0 only nearly 0. Calculate with the files of --write, or use a smaller "
                 "--tolerance."]
    return text + (_compare(r, pattern, result) if isinstance(result, Curves) else [])


def _text(r: Symmetry, result: Curves | Iterable[tuple[float, float]] | None) -> str:
    text = [f"Plane group {r.group}   (tolerance {r.tolerance:g} A, largest deviation {r.deviation:.4f} A)"]
    text += _elements_text(r) + _nearly_text(r) + [""] * bool(r.messages) + r.messages
    total = 3 * len(r._structure.over.f)
    if r.deviation > _EXACT and (r.bulk_lines or r.search_lines):
        text += ["", f"cleed_sym: {r.order} equal beams are calculated as one. csearch: {r.parameters} of {total} "
                 "parameters.",
                 "  The atoms are not exact enough for the lines, the programs could refuse them. Use --write."]
    else:
        text += ["", *_bulk_text(r)]
        x, y = (_number(value, 6) for value in r.axis)
        text += ["", f"Overlayer file, for csearch: {r.parameters} of {total} parameters"]
        text += [f"  {line[:-4]} {x} {y}" if line.startswith("sr:") else f"  {line}" for line in r.search_lines
                 ] if len(r.search_lines) <= _ROWS else [
            f"  spn: {r.parameters}, and {len(r.search_lines) - 1} lines spp: which --write puts into a new file"]
    kinds = f"{r.domains} kinds of domains with equal areas" if r.domains > 1 else "one kind of domain"
    text += ["", f"Control file, for {kinds}, and " + ("a result of cleed_nsym:" if result is None else "this result:")]
    text += _beams_text(r, result)
    if result is None and r.order > 1:
        text.append("  A result of cleed_sym does not have all beams. Use --result FILE.res to get the sums for it.")
    if r.domains > 1 and r._incidence is not None:
        text.append("  These are for one kind of domain. Calculate each kind by itself.")
    return "\n".join(text)
