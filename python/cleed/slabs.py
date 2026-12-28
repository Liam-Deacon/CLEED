"""Convert between the slabs of other programs (VASP, ASE, ...) and the files of CLEED.

A slab is a crystal of a few layers with vacuum above it. CLEED needs the endless bulk below
the surface instead: the lattice vectors ``a1``, ``a2`` and ``a3`` with the atoms of one bulk
unit in the ``.bul`` file, and the atoms which differ from it in the ``.inp`` file.
"""

from __future__ import annotations

import warnings
from collections.abc import Mapping, Sequence
from typing import NamedTuple

import numpy as np

from .files import _NUMBER, InputFile

_VACUUM = 5.0  # smallest gap (angstrom) which counts as vacuum: more than between layers of graphite
_NEXT = 0.6  # the atoms above those of the bulk may be moved by this distance (angstrom)
_LAYER = 0.7935  # CLEED needs a larger gap between two layers of the bulk: MIN_DIST in leed_def.h (angstrom)
_WIDE = 1.4999  # atoms which are nearer in height are one layer for CLEED: LAYER_DIST in leed_def.h (angstrom)
_TOO_CLOSE = (
    f"CLEED cannot calculate this surface: it needs a gap of {_LAYER:.2f} angstrom between two layers of the bulk. "
    "Surfaces with many steps do not have it. If the crystal has a gap, but an adsorbate is in it, give 'repeat'"
)
_PARAMETERS = {"vr": -10.0, "vi": 4.0, "ei": 50.0, "ef": 300.0, "es": 4.0, "it": 0.0, "ip": 0.0, "ep": 1e-3}


def _reduced(lattice: np.ndarray) -> np.ndarray:
    """The two shortest vectors of a lattice."""
    a, b = lattice
    while True:
        b = b - np.rint(a @ b / (a @ a)) * a
        if b @ b >= a @ a * (1 - 1e-9):
            return np.array([a, b])
        a, b = b, a


def _lateral(vectors: np.ndarray, lattice: np.ndarray) -> np.ndarray:
    """The shortest equivalent of each vector, if x and y are repeated with a reduced lattice."""
    vectors = np.array(vectors, dtype=float)
    vectors[..., :2] -= np.rint(vectors[..., :2] @ np.linalg.inv(lattice)) @ lattice
    steps = np.array([(i, j) for i in (-1, 0, 1) for j in (-1, 0, 1)]) @ lattice
    choices = vectors[..., None, :2] + steps
    best = (choices**2).sum(axis=-1).round(9).argmin(axis=-1)
    vectors[..., :2] = np.take_along_axis(choices, best[..., None, None], axis=-2)[..., 0, :]
    return vectors


class _Repeat(NamedTuple):
    """What a shift from one bulk unit to the next one finds in a slab."""

    unit: int  # atoms in one unit
    partner: np.ndarray  # the shift maps atom i to atom partner[i], for whole planes from below
    count: int  # atoms which obey the shift: those of one unit and all partners
    next: float  # distance of the plane above them from the expected place (more than half of its atoms)


class _Crystal:
    """Atoms which are repeated in x and y, sorted from below."""

    def __init__(self, symbols: np.ndarray, positions: np.ndarray, lattice: np.ndarray, tolerance: float):
        order = np.argsort(positions[:, 2], kind="stable")
        self.symbols, self.positions, self.lattice = symbols[order], positions[order], _reduced(lattice)
        self.tolerance = tolerance
        steps = np.diff(self.positions[:, 2]) > 3 * tolerance
        self.planes = np.flatnonzero(np.r_[True, steps, True])  # first atom of each plane, and the end

    def partners(self, symbols: np.ndarray, positions: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
        """The next atom of the same element for each position, and the vector to it (inf if it is far away)."""
        z = self.positions[:, 2]
        first, end = np.searchsorted(z, positions[:, 2].min() - 1.0), np.searchsorted(z, positions[:, 2].max() + 1.0)
        if first == end:
            return np.zeros(len(positions), dtype=int), np.full(positions.shape, np.inf)
        difference = _lateral(self.positions[None, first:end] - positions[:, None], self.lattice)
        difference[symbols[:, None] != self.symbols[None, first:end]] = np.inf
        partner = (difference**2).sum(axis=-1).argmin(axis=1)
        return first + partner, difference[np.arange(len(partner)), partner]

    def repeated(self, shift: np.ndarray, unit: int | None = None) -> _Repeat:
        """Compare whole planes from below: each atom needs exactly one partner, and no atom may be left."""
        z = self.positions[:, 2]
        if unit is None:
            unit = np.count_nonzero(z < z[0] + shift[2] - 1.5 * self.tolerance)
        count = unit
        found, distance = [], np.array([np.inf])
        for first, end in zip(self.planes, self.planes[1:]):
            if count == len(z):
                distance = np.array([np.inf])
                break
            partner, difference = self.partners(self.symbols[first:end], self.positions[first:end] + shift)
            distance = np.sort(np.sqrt((difference**2).sum(axis=1)))
            after = count + end - first
            if distance[-1] > self.tolerance or after not in self.planes or set(partner) != set(range(count, after)):
                break
            found.append(partner)
            count = after
        partner = np.concatenate(found) if found else np.arange(0)
        return _Repeat(unit, partner, count, float(distance[len(distance) // 2]))


def _surface_frame(cell: np.ndarray, positions: np.ndarray, periodic: bool) -> tuple[np.ndarray, ...]:
    """Turn the slab: a along x, a and b in the plane z = 0, the vacuum above. No mirror image.

    Returns the lattice, the positions, and the matrix which turns the vectors of the slab.
    """
    cell = np.array(cell, dtype=float)
    normal = np.cross(cell[0], cell[1])
    if np.linalg.norm(normal) < 1e-3:
        raise ValueError("the first two lattice vectors of the slab must describe its surface")
    if normal @ cell[2] < 0:
        cell[1] = -cell[1]  # the first vector stays: it is the direction of ip = 0
        normal = -normal
    if abs(np.linalg.norm(cell[1] - cell[0]) / np.linalg.norm(cell[1]) - 1) < 1e-3:
        cell[1] -= cell[0]  # a hexagonal cell with an angle of 120 instead of 60 degrees, as usual
    z = normal / np.linalg.norm(normal)
    x = cell[0] / np.linalg.norm(cell[0])
    turn = np.array([x, np.cross(z, x), z]).T
    cell, positions = cell @ turn, np.asarray(positions, dtype=float) @ turn
    height = cell[2, 2]
    if periodic and height > 1e-3:  # the slab may go through the border of its cell
        positions = positions - np.floor(positions[:, 2:] / height) * cell[2]
        levels = np.sort(positions[:, 2])
        gaps = np.diff(np.append(levels, levels[0] + height))
        if gaps.max() < _VACUUM:
            raise ValueError(
                f"this is not a slab: no vacuum of {_VACUUM:g} angstrom along the third lattice vector"
            )
        top = levels[gaps.argmax()]
        positions = positions - (positions[:, 2:] > top + 1e-6) * cell[2]
    return cell[:2, :2], positions, turn


def _lowest_unit(slab: _Crystal, shift: np.ndarray) -> int:
    """Number of atoms below those which repeat the lowest plane, also if these are moved. 0 if this is not a unit."""

    def near(atoms, vector):
        partner, error = slab.partners(slab.symbols[atoms], slab.positions[atoms] + vector)
        return partner, np.sqrt((error**2).sum(axis=1)) < _NEXT

    partner, moved = near(np.arange(slab.planes[1]), shift)
    if 2 * np.count_nonzero(moved) <= len(moved):
        return 0
    unit = slab.planes[np.searchsorted(slab.planes, partner[moved].min(), side="right") - 1]
    partner, moved = near(np.arange(unit), shift)
    if (partner[moved] < unit).any():
        return 0  # atoms of the next unit are below
    z = slab.positions[:, 2]
    above = np.arange(unit, np.count_nonzero(z < z[0] + shift[2]))
    if len(above) and not near(above, -shift)[1].all():
        return 0  # atoms of the unit are above the next one
    return int(unit)


def _given_shift(slab: _Crystal, repeat: np.ndarray) -> tuple[np.ndarray, int]:
    """The shift which the user gave, as a vector or only as its height, and the atoms of one unit."""
    height = abs(repeat[-1])
    if not np.isfinite(repeat).all() or height <= _LAYER:
        raise ValueError("'repeat' must be the height of the bulk unit, or the vector from one unit to the next")
    if len(repeat) == 3:
        shift = repeat * np.sign(repeat[2])
        unit = _lowest_unit(slab, shift)
        if unit:
            return shift, unit
        raise ValueError(
            "the slab does not repeat with this vector. Give it in the coordinates of the slab. It is also not possible "
            "if atoms of the second unit are lower than atoms of the first one"
        )
    shifts = _lateral(slab.positions - slab.positions[0], slab.lattice)[slab.symbols == slab.symbols[0]]
    shifts = shifts[abs(shifts[:, 2] - height) < _NEXT]
    for exact in shifts[abs(shifts[:, 2] - height) > slab.tolerance]:
        found = slab.repeated(exact)
        if found.count >= max(2 * found.unit, slab.planes[:4].max()):
            raise ValueError(
                f"the slab repeats after {exact[2]:.4f} angstrom, not after {height:g}. If this is only by chance, "
                "give the vector: repeat=(x, y, z)"
            )
    for shift in shifts:
        shift[2] = height
        unit = _lowest_unit(slab, shift)
        if not unit or len(slab.planes) < 3:
            continue
        # One atom alone fits always. Two planes must have the same shift in x and y.
        end = max(unit, slab.planes[2])
        _, error = slab.partners(slab.symbols[:end], slab.positions[:end] + shift)
        if (np.hypot(error[:, 0], error[:, 1]) <= slab.tolerance).all() and (abs(error[:, 2]) < _NEXT).all():
            return shift, unit
    raise ValueError(
        f"the slab does not repeat after {height:g} angstrom, or its upper layers are moved parallel to the "
        "surface. Give the vector from one bulk unit to the next one: repeat=(x, y, z)"
    )


def _bulk_shift(slab: _Crystal) -> np.ndarray:
    """Find the shift from one bulk unit to the next one above."""
    shifts = _lateral(slab.positions - slab.positions[0], slab.lattice)[slab.symbols == slab.symbols[0]]
    best, unclear = None, False
    for shift in shifts[shifts[:, 2] > _LAYER]:  # from the smallest to the largest unit
        found = slab.repeated(shift)
        if found.count < 2 * found.unit:
            continue
        # Two equal layers always look like a crystal. Something above must continue it, or at least not contradict.
        if found.count == 2 * found.unit and found.next >= _NEXT:
            if unclear or found.next < np.inf or found.unit == slab.planes[1]:
                unclear = True
                continue
        # A larger unit may explain more layers, for example in SiC-4H. If the next layer above the smaller one is only
        # a little moved, the larger one must be sure.
        sure = found.count >= 3 * found.unit
        if best is None or found.count > best[1].count and (best[1].next >= _NEXT or sure):
            best = shift, found
        if found.count == len(slab.symbols):
            break
    if best is not None:
        shift, found = best
        layers, unit = np.searchsorted(slab.planes, [found.count, found.unit])
        if found.next < _NEXT and found.count < 3 * found.unit and layers - unit < 3:
            warnings.warn(
                f"a3 is only the distance of the lowest two units ({shift[2]:.4f} angstrom, {layers} layers), the next "
                f"layer does not fit exactly (it is moved by {found.next:.3f} angstrom, or there are other atoms). This is "
                "right if these units were fixed in the calculation, but wrong if the lower side of the slab was "
                "relaxed, too",
                stacklevel=3,
            )
        elif _NEXT <= found.next < np.inf:
            warnings.warn(
                f"only the lowest {layers} layers repeat with a3, the next one is moved by {found.next:.2f} angstrom. "
                "This is right for another structure or a stacking fault at the surface, but wrong if the stacking of "
                "the crystal has a longer period",
                stacklevel=3,
            )
        elif found.count == 2 * found.unit and found.next == np.inf:
            warnings.warn(
                "a3 is the distance of the only two equal units, no layer above them confirms the stacking. Check it, or "
                "use a thicker slab",
                stacklevel=3,
            )
        error = slab.positions[found.partner] - slab.positions[: len(found.partner)] - shift
        return shift + _lateral(error, slab.lattice).mean(axis=0)
    raise ValueError(
        f"the bulk is not clear: the two lowest units of the slab must agree within {slab.tolerance:g} angstrom, and "
        "the layer above must continue the crystal. Use a slab with more fixed layers, or give the vector from one bulk "
        "unit to the next one: repeat=(x, y, z). There must be no adsorbate on the lower side"
    )


def _primitive(unit: _Crystal, lattice: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    """Lattice vectors a1, a2 of the bulk (1x1), and the superstructure matrix of the slab."""
    tolerance = unit.tolerance
    shifts = [np.zeros(2)]
    for atom in range(1, len(unit.symbols)):
        shift = _lateral(unit.positions[atom] - unit.positions[0], unit.lattice)
        if unit.symbols[atom] != unit.symbols[0] or abs(shift[2]) > tolerance:
            continue
        shift[2] = 0.0
        if (np.linalg.norm(unit.partners(unit.symbols, unit.positions + shift)[1], axis=1) <= tolerance).all():
            shifts.append(shift[:2])
    steps = np.array([(i, j) for i in range(-2, 3) for j in range(-2, 3)]) @ unit.lattice
    vectors = (np.array(shifts)[:, None] + steps[None]).reshape(-1, 2)
    length = np.hypot(*vectors.T)
    order = np.argsort(length, kind="stable")
    order = order[length[order] > 3 * tolerance]
    vectors, length = vectors[order], length[order]
    area = np.linalg.det(lattice) / len(shifts)
    # The shortest vector, and the shortest one which completes it. Then choose between those which are as long:
    # near to the vectors of the slab, with an angle of 90 to 180 degrees. Otherwise CLEED chooses others itself.
    cross = abs(vectors[0, 0] * vectors[:, 1] - vectors[0, 1] * vectors[:, 0])
    second = np.flatnonzero(abs(cross - area) < 0.02 * area)
    if len(second) == 0:
        raise ValueError("the lattice of the bulk (1x1) could not be found")
    near = np.flatnonzero((abs(length - length[0]) < 0.01) | (abs(length - length[second[0]]) < 0.01))
    direction = vectors / length[:, None] @ (lattice / np.hypot(*lattice.T)[:, None]).T
    *_, i, j = min(
        (round(length[i] ** 2 + length[j] ** 2, 1), -round(direction[i, 0], 3), -round(direction[j, 1], 3), i, j)
        for i in near
        for j in near
        if abs(vectors[i, 0] * vectors[j, 1] - vectors[i, 1] * vectors[j, 0] - area) < 0.02 * area
        and vectors[i] @ vectors[j] < 1e-4 * area
    )
    matrix = lattice @ np.linalg.inv(vectors[[i, j]])
    whole = np.rint(matrix).astype(int)
    if abs(matrix - whole).max() > 0.02:
        raise ValueError("the lattice of the slab is not a multiple of the lattice of the bulk")
    if len(shifts) == 1:
        return np.linalg.inv(whole) @ lattice, np.eye(2, dtype=int)
    return np.linalg.inv(whole) @ lattice, whole


def _atom_line(key: str, symbol: str, position: np.ndarray, names: Mapping, vibrations: Mapping | str) -> str:
    vibration = vibrations if isinstance(vibrations, str) else vibrations.get(symbol)
    if vibration is None:
        raise ValueError(f"the vibrations of {symbol} are missing (an empty text means that it does not move)")
    x, y, z = np.round(position, 6) + 0.0
    return f"{key}: {names.get(symbol, symbol):<8} {x:11.6f} {y:11.6f} {z:11.6f}  {vibration}".rstrip()


def from_slab(
    slab,
    names: Mapping[str, str] | None = None,
    vibrations: Mapping[str, str] | str = "dr1 0.1",
    parameters: Mapping[str, object] | None = None,
    tolerance: float = 0.002,
    repeat: float | Sequence[float] | None = None,
) -> tuple[InputFile, InputFile]:
    """Convert a slab to the overlayer and the bulk of CLEED.

    ``slab`` is an ``Atoms`` object of `ASE <https://ase-lib.org>`_, for example
    ``ase.io.read("CONTCAR")``. Its first two lattice vectors are the unit cell of the surface, and the
    surface is on the side of the third one. The lower side must be bulk.

    The bulk unit, the lattice (1x1) and the superstructure matrix are found from the positions of
    the atoms: the two lowest units must be equal within ``tolerance`` (angstrom), and the layer above
    them must continue the crystal. Otherwise give ``repeat``, the vector from one bulk unit to the next one
    in the coordinates of the slab, for example ``(0, 0, 4.28)`` for Ru(0001), where a unit has two layers.
    Its height alone is enough if the layers above are not moved parallel to the surface. Whole layers which
    continue the bulk become a part of it. Look at ``a3`` in the bulk file: it is the most important result.

    ``names`` are the phase shift files, for example ``{"Ni": "Ni_BVH"}`` (otherwise the symbol of the
    element), ``vibrations`` the displacements, for example ``{"Ni": "dmt 450 58.7 300"}``, and
    ``parameters`` the other lines of the bulk file, for example ``{"ef": 400}``, or
    ``{"vr": "rundgren -11.89 -0.14 -89.19 18.12"}`` for a potential which depends on the energy. The
    displacement and the potential which are used without these arguments are only rough values.

    Returns the overlayer and the bulk, the first two arguments of ``cleed.calculate``.
    """
    names = names or {}
    symbols = np.array(slab.get_chemical_symbols())
    if len(symbols) < 2:
        raise ValueError("the slab has less than two atoms")
    if not (np.isfinite(slab.positions).all() and np.isfinite(np.array(slab.cell)).all() and tolerance > 0):
        raise ValueError("the positions, the cell and the tolerance must be numbers, and the tolerance more than 0")
    lattice, positions, turn = _surface_frame(np.array(slab.cell), slab.positions, bool(slab.pbc[2]))
    crystal = _Crystal(symbols, positions, lattice, tolerance)
    distance = np.linalg.norm(_lateral(positions[None] - positions[:, None], crystal.lattice), axis=-1)
    first, second = np.unravel_index((distance + np.diag([np.inf] * len(symbols))).argmin(), distance.shape)
    if distance[first, second] < 0.5:
        raise ValueError(
            f"the atoms {first} and {second} (from 0) are at the same place. Atoms at the border of the cell must be "
            "in the slab only once"
        )
    if np.diff(crystal.positions[:, 2]).max() <= _LAYER:
        raise ValueError(_TOO_CLOSE)
    if repeat is None:
        shift, unit = _bulk_shift(crystal), None
    else:
        repeat = np.array(repeat, dtype=float).reshape(-1)
        if len(repeat) not in (1, 3):
            raise ValueError("'repeat' must be one number or a vector (x, y, z)")
        shift, unit = _given_shift(crystal, repeat @ turn if len(repeat) == 3 else repeat)

    # The atoms which are bulk, with one more unit below and above them. The bulk unit is the highest one which ends
    # at a wide gap: CLEED treats atoms with nearly the same height together, but not those of different files.
    found = crystal.repeated(shift, unit)
    size, count = found.unit, found.count
    symbols, positions = crystal.symbols, crystal.positions
    index = np.r_[0:size, 0:count, count - size : count]
    copies = positions[index] + np.repeat([-1, 0, 1], [size, count, size])[:, None] * shift
    z = copies[:, 2].copy()
    if count < len(symbols):
        z[size + count] = min(z[size + count], positions[count, 2])
    # one unit lower if an adsorbate is near to the highest layer, but the bulk must be sure then
    borders = range(count, count - size - (repeat is not None or count >= 3 * size), -1)
    gaps = {i: z[size + i] - z[size + i - 1] for i in borders}
    if max(gaps.values()) <= _LAYER:
        raise ValueError(_TOO_CLOSE)
    # layers which are close together must be in the same file to be calculated accurately
    limit = _WIDE if max(gaps.values()) > _WIDE else max(_LAYER, 0.9 * max(gaps.values()))
    border = next(i for i in borders if gaps[i] > limit)
    unit = _Crystal(symbols[index[border : border + size]], copies[border : border + size], lattice, tolerance)
    a, matrix = _primitive(unit, lattice)
    a3 = _lateral(-shift, a)

    origin = unit.positions[-1]
    bulk_atoms: list[tuple[str, np.ndarray]] = []
    for symbol, position in reversed(list(zip(unit.symbols, unit.positions - origin))):
        position = _lateral(position, a)
        if not any(
            symbol == other and np.linalg.norm(_lateral(position - place, a)) <= 2 * tolerance
            for other, place in bulk_atoms
        ):
            bulk_atoms.append((symbol, position))
    if len(bulk_atoms) * round(np.linalg.det(matrix)) != len(unit.symbols):
        raise ValueError("the atoms of the bulk do not fit to its lattice (1x1), give another tolerance")

    values = {**_PARAMETERS, **(parameters or {})}
    values.setdefault("lm", round(2 * np.sqrt(2 * float(values["ef"]) / 27.2114)))
    lines = [f"# bulk of {slab.get_chemical_formula()}, written by cleed.from_slab"]
    vectors = np.vstack([np.c_[a, [0, 0]], a3])
    lines += [f"a{i + 1}: {x:11.6f} {y:11.6f} {z:11.6f}" for i, (x, y, z) in enumerate(vectors)]
    lines += [f"m{i + 1}: {row[0]:d} {row[1]:d}" for i, row in enumerate(matrix)]
    lines += [_atom_line("pb", *atom, names, vibrations) for atom in bulk_atoms]
    lines += [f"{key}: {value}" for key, value in values.items()]

    above = list(zip(symbols[border:], positions[border:]))
    if not above:  # a clean surface without relaxation: CLEED needs an overlayer, so add one more unit
        above = list(zip(unit.symbols, unit.positions + shift))
    above = [(symbol, _lateral(position - origin, crystal.lattice)) for symbol, position in above]
    overlayer = [f"# atoms above the bulk of {slab.get_chemical_formula()}, written by cleed.from_slab"]
    overlayer += [_atom_line("po", *atom, names, vibrations) for atom in reversed(above)]
    return InputFile("\n".join(overlayer)), InputFile("\n".join(lines))


def _vector(file: InputFile, key: str, size: int) -> np.ndarray:
    numbers, end = [], 0
    while len(numbers) < size and (match := _NUMBER.match(file[key], end)):  # there may be a text behind them
        numbers.append(float(match[1]))
        end = match.end()
    if len(numbers) < 2:
        raise ValueError(f"a vector needs at least two numbers: {key}: {file[key]}")
    return np.array(numbers + [0.0] * (size - len(numbers)))


def _bulk_cell(bulk: InputFile, tolerance: float = 0.01) -> tuple[np.ndarray, np.ndarray]:
    """The lattice vectors, with ``a3`` into the crystal, and the matrix of the superstructure."""
    a = np.array([_vector(bulk, key, 3) for key in ("a1", "a2", "a3")])
    if a[2, 2] == 0:
        raise ValueError("a3 must point into the crystal")
    a[2] *= -np.sign(a[2, 2])  # like CLEED
    if "b1" in bulk and "b2" in bulk:
        matrix = np.array([_vector(bulk, key, 2) for key in ("b1", "b2")]) @ np.linalg.inv(a[:2, :2])
    else:
        rows = zip(("m1", "m2"), np.eye(2))
        matrix = np.array([_vector(bulk, key, 2) if key in bulk else row for key, row in rows])
    whole = np.rint(matrix).astype(int)
    if abs(matrix - whole).max() > tolerance:
        raise ValueError("the superstructure is not a multiple of the lattice of the bulk")
    if round(np.linalg.det(whole)) == 0:
        raise ValueError("the superstructure matrix has the determinant 0")
    return a, whole


def _element(name: str, elements: Mapping[str, str]) -> str:
    from ase.data import atomic_numbers

    symbol = elements.get(name) or name.split("_")[0]
    if "*" in name and name not in elements:
        raise ValueError(f"'{name}' is a mixed site. Which element shall it get? For example elements={{'{name}': 'Ni'}}")
    if symbol not in atomic_numbers or symbol == "X":
        raise ValueError(f"which element is '{name}'? Give it, for example elements={{'{name}': 'Ni'}}")
    return symbol


def to_slab(
    overlayer: InputFile,
    bulk: InputFile | None = None,
    units: int = 3,
    vacuum: float = 15.0,
    elements: Mapping[str, str] | None = None,
):
    """Convert the files of CLEED to a slab, for other programs or for a picture.

    ``units`` is the number of bulk units below the overlayer, and ``vacuum`` the free space above it in
    angstrom. The element is the name of the phase shift file up to the first ``_`` (``Ni_BVH`` is Ni);
    ``elements`` gives those which cannot be found in this way. Without ``bulk`` the overlayer file must
    contain both.

    Returns an ``Atoms`` object of `ASE <https://ase-lib.org>`_, which can write many formats:
    ``cleed.to_slab(surface, bulk).write("POSCAR")``.
    """
    from ase import Atoms

    if units < 1:
        raise ValueError("a slab needs at least one bulk unit")
    if not 0 <= vacuum < np.inf:
        raise ValueError("the vacuum must be 0 or more")
    bulk = bulk or overlayer
    a, whole = _bulk_cell(bulk)
    lattice = whole @ a[:2, :2]
    if np.linalg.det(lattice) < 0:  # VASP needs a right-handed cell
        lattice = lattice[::-1]

    # all places of the lattice (1x1) in one cell of the superstructure
    first = np.gcd(*whole[:, 0])
    second = abs(round(np.linalg.det(whole))) // first
    places = np.array([(i, j) for i in range(first) for j in range(second)]) @ a[:2]

    def atoms_of(file: InputFile, key: str) -> list:  # .atoms has only those of the overlayer if there are both
        return InputFile("\n".join(line for line in file.lines if line.lower().lstrip().startswith(key))).atoms

    bulk_atoms = atoms_of(bulk, "pb:")
    if not bulk_atoms:
        raise ValueError("there are no bulk atoms (pb:)")
    top = max(atom.z for atom in bulk_atoms)
    deep = [atom for atom in bulk_atoms if atom.z - top < a[2, 2]]
    if deep:
        warnings.warn(f"{len(deep)} bulk atoms are below the unit cell, CLEED ignores them", stacklevel=2)
    symbols, positions = [], []
    for atom in (atom for atom in bulk_atoms if atom not in deep):
        for unit in range(units):
            for place in places:
                symbols.append(_element(atom.name, elements or {}))
                positions.append(np.array([atom.x, atom.y, atom.z]) + place + unit * a[2])
    for atom in atoms_of(overlayer, "po:"):
        symbols.append(_element(atom.name, elements or {}))
        positions.append([atom.x, atom.y, atom.z])
    positions = np.array(positions)
    positions[:, 2] -= positions[:, 2].min()
    height = positions[:, 2].max() + vacuum
    cell = [[*lattice[0], 0.0], [*lattice[1], 0.0], [0.0, 0.0, height]]
    slab = Atoms(symbols, positions=positions, cell=cell, pbc=True)
    slab.wrap(pbc=(True, True, False))
    return slab
