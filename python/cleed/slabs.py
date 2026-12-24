"""Convert between the slabs of other programs (VASP, ASE, ...) and the files of CLEED.

A slab is a crystal of a few layers with vacuum above it. CLEED needs the endless bulk below
the surface instead: the lattice vectors ``a1``, ``a2`` and ``a3`` with the atoms of one bulk
unit in the ``.bul`` file, and the atoms which differ from it in the ``.inp`` file.
"""

from __future__ import annotations

import re
from collections.abc import Mapping

import numpy as np

from .files import InputFile

_VACUUM = 5.0  # smallest gap (angstrom) which counts as vacuum: more than between layers of graphite
_NEXT = 0.6  # the atoms above those of the bulk may be moved by this distance (angstrom)
_PARAMETERS = {"vr": -10.0, "vi": 4.0, "ei": 50.0, "ef": 300.0, "es": 4.0, "it": 0.0, "ip": 0.0, "ep": 1e-3}


def _lateral(vectors: np.ndarray, lattice: np.ndarray) -> np.ndarray:
    """The shortest equivalent of each vector, if x and y are repeated with a lattice."""
    vectors = np.array(vectors, dtype=float)
    vectors[..., :2] -= np.rint(vectors[..., :2] @ np.linalg.inv(lattice)) @ lattice
    steps = np.array([(i, j) for i in (-1, 0, 1) for j in (-1, 0, 1)]) @ lattice
    choices = vectors[..., None, :2] + steps
    best = (choices**2).sum(axis=-1).round(9).argmin(axis=-1)
    vectors[..., :2] = np.take_along_axis(choices, best[..., None, None], axis=-2)[..., 0, :]
    return vectors


class _Crystal:
    """Atoms which are repeated in x and y."""

    def __init__(self, symbols: np.ndarray, positions: np.ndarray, lattice: np.ndarray):
        order = np.argsort(positions[:, 2], kind="stable")
        self.symbols, self.positions, self.lattice = symbols[order], positions[order], lattice

    def partners(self, symbols: np.ndarray, positions: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
        """The next atom of the same element for each position, and its distance."""
        difference = _lateral(self.positions[None] - positions[:, None], self.lattice)
        distance = np.sqrt((difference**2).sum(axis=-1))
        distance[symbols[:, None] != self.symbols[None]] = np.inf
        partner = distance.argmin(axis=1)
        return partner, distance[np.arange(len(partner)), partner]

    def repeated(self, shift: np.ndarray, tolerance: float) -> tuple[int, int, float]:
        """Atoms in one unit, atoms above them which are repeated by a shift, error of the next one."""
        z = self.positions[:, 2]
        unit = np.count_nonzero(z < z[0] + shift[2] - tolerance)
        _, distance = self.partners(self.symbols[unit:], self.positions[unit:] - shift)
        good = distance <= tolerance
        count = len(good) if good.all() else int(good.argmin())
        # only whole layers, and only if all atoms below have a partner in them
        while 0 < count < len(good) and z[unit + count] - z[unit + count - 1] < tolerance:
            count -= 1
        while count:
            below = z[:unit] < z[unit + count - 1] - shift[2] + tolerance
            _, up = self.partners(self.symbols[:unit][below], self.positions[:unit][below] + shift)
            if (up <= tolerance).all():
                break
            count -= 1
        return unit, count, float(distance[count]) if count < len(good) else 0.0


def _surface_frame(cell: np.ndarray, positions: np.ndarray, periodic: bool) -> tuple[np.ndarray, np.ndarray]:
    """Turn the slab: a along x, a and b in the plane z = 0, the vacuum above. No mirror image."""
    cell = np.array(cell, dtype=float)
    normal = np.cross(cell[0], cell[1])
    if np.linalg.norm(normal) < 1e-3:
        raise ValueError("the first two lattice vectors of the slab must describe its surface")
    if normal @ cell[2] < 0:
        cell[[0, 1]] = cell[[1, 0]]
        normal = -normal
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
    return cell[:2, :2], positions


def _bulk_shift(slab: _Crystal, tolerance: float, repeat: float | None) -> tuple[np.ndarray, int]:
    """Shift from one bulk unit to the next one above, and the number of atoms which obey it."""
    shifts = _lateral(slab.positions - slab.positions[0], slab.lattice)[slab.symbols == slab.symbols[0]]
    if repeat is not None:
        shifts = shifts[abs(shifts[:, 2] - repeat) < _NEXT]
        shifts[:, 2] = repeat
        found = [(slab.repeated(shift, tolerance), shift) for shift in shifts]
        found = [((unit, count, error), shift) for (unit, count, error), shift in found if error < _NEXT]
        if not found:
            raise ValueError(f"the slab does not repeat after {repeat:g} angstrom")
        (unit, count, _), shift = min(found, key=lambda item: (item[0][2], -item[0][1]))
        return shift, unit + count
    unclear = False
    for shift in shifts[shifts[:, 2] > max(tolerance, 0.1)]:  # from the smallest to the largest unit
        unit, count, error = slab.repeated(shift, tolerance)
        if count < unit:
            continue
        if error < _NEXT or count >= 2 * unit:
            partner, _ = slab.partners(slab.symbols[:count], slab.positions[:count] + shift)
            error = _lateral(slab.positions[partner] - slab.positions[:count] - shift, slab.lattice)
            return shift + error.mean(axis=0), unit + count
        unclear = True
    raise ValueError(
        (
            "the stacking of the bulk is not clear, because the layer above the lowest two units does not "
            "continue them"
            if unclear
            else "the lower layers of the slab are not a bulk crystal: at least two equal units (for example two "
            f"layers of fcc, four of hcp) must agree within {tolerance:g} angstrom"
        )
        + ". Give the height of the bulk unit with 'repeat', use a slab with more fixed layers, or a larger "
        "tolerance. There must be no adsorbate on the lower side"
    )


def _primitive(unit: _Crystal, tolerance: float) -> tuple[np.ndarray, np.ndarray]:
    """Lattice vectors a1, a2 of the bulk (1x1), and the superstructure matrix of the slab."""
    lattice = unit.lattice
    shifts = [np.zeros(2)]
    for atom in range(1, len(unit.symbols)):
        shift = _lateral(unit.positions[atom] - unit.positions[0], lattice)
        if unit.symbols[atom] != unit.symbols[0] or abs(shift[2]) > tolerance:
            continue
        shift[2] = 0.0
        if (unit.partners(unit.symbols, unit.positions + shift)[1] <= tolerance).all():
            shifts.append(shift[:2])
    if len(shifts) == 1:
        return lattice, np.eye(2, dtype=int)
    steps = np.array([(i, j) for i in range(-2, 3) for j in range(-2, 3)]) @ lattice
    vectors = (np.array(shifts)[:, None] + steps[None]).reshape(-1, 2)
    length = np.hypot(*vectors.T)
    vectors, length = vectors[length > 0.1], length[length > 0.1]
    direction = vectors / length[:, None] @ (lattice / np.hypot(*lattice.T)[:, None]).T
    area = np.linalg.det(lattice) / len(shifts)
    near = np.argsort(length, kind="stable")[: 40]
    pairs = [
        (round(length[i] ** 2 + length[j] ** 2, 2), -round(direction[i, 0] + direction[j, 1], 3), i, j)
        for i in near
        for j in near
        if abs(vectors[i, 0] * vectors[j, 1] - vectors[i, 1] * vectors[j, 0] - area) < 0.02 * area
    ]
    if not pairs:
        raise ValueError("the lattice of the bulk (1x1) could not be found")
    _, _, i, j = min(pairs)
    matrix = lattice @ np.linalg.inv(vectors[[i, j]])
    whole = np.rint(matrix).astype(int)
    if abs(matrix - whole).max() > 0.02:
        raise ValueError("the lattice of the slab is not a multiple of the lattice of the bulk")
    return np.linalg.inv(whole) @ lattice, whole


def _atom_line(key: str, symbol: str, position: np.ndarray, names: Mapping, vibrations: Mapping | str) -> str:
    vibration = vibrations if isinstance(vibrations, str) else vibrations.get(symbol, "")
    x, y, z = np.round(position, 6) + 0.0
    return f"{key}: {names.get(symbol, symbol):<8} {x:11.6f} {y:11.6f} {z:11.6f}  {vibration}".rstrip()


def from_slab(
    slab,
    names: Mapping[str, str] | None = None,
    vibrations: Mapping[str, str] | str = "dr1 0.1",
    parameters: Mapping[str, object] | None = None,
    tolerance: float = 0.002,
    repeat: float | None = None,
) -> tuple[InputFile, InputFile]:
    """Convert a slab to the overlayer and the bulk of CLEED.

    ``slab`` is an ``Atoms`` object of `ASE <https://ase-lib.org>`_, for example
    ``ase.io.read("CONTCAR")``. Its first two lattice vectors are the unit cell of the surface, and the
    surface is on the side of the third one. The lower side must be bulk.

    The bulk unit, the lattice (1x1) and the superstructure matrix are found from the positions of
    the atoms: the two lowest units must be equal within ``tolerance`` (angstrom). If only one unit is
    fixed, give its height ``repeat``, for example 4.28 for Ru(0001), where it has two layers. Layers which
    continue the bulk become a part of it. Look at ``a3`` in the bulk file: it is the most important result.

    ``names`` are the phase shift files, for example ``{"Ni": "Ni_BVH"}`` (otherwise the symbol of the
    element), ``vibrations`` the displacements, for example ``{"Ni": "dmt 450 58.7 300"}``, and
    ``parameters`` the other lines of the bulk file, for example ``{"ef": 400}``. The displacement and the
    potential which are used without these arguments are only rough values.

    Returns the overlayer and the bulk, the first two arguments of ``cleed.calculate``.
    """
    names = names or {}
    symbols = np.array(slab.get_chemical_symbols())
    if len(symbols) < 2:
        raise ValueError("the slab has less than two atoms")
    lattice, positions = _surface_frame(np.array(slab.cell), slab.positions, bool(slab.pbc[2]))
    crystal = _Crystal(symbols, positions, lattice)
    shift, count = _bulk_shift(crystal, tolerance, repeat)

    # The bulk unit is the highest one which is still bulk.
    symbols, positions = crystal.symbols, crystal.positions
    top = positions[count - 1, 2]
    in_unit = np.arange(len(symbols)) < count
    in_unit &= positions[:, 2] > top - shift[2] + tolerance
    unit = _Crystal(symbols[in_unit], positions[in_unit], lattice)
    a, matrix = _primitive(unit, tolerance)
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

    above = [
        (symbol, _lateral(position - origin, lattice))
        for symbol, position in zip(symbols[count:], positions[count:])
    ]
    if not above:  # a clean surface without relaxation: CLEED needs an overlayer, so add one more unit
        above = [
            (symbol, _lateral(position - origin + shift, lattice))
            for symbol, position in zip(unit.symbols, unit.positions)
        ]
    overlayer = [f"# atoms above the bulk of {slab.get_chemical_formula()}, written by cleed.from_slab"]
    overlayer += [_atom_line("po", *atom, names, vibrations) for atom in reversed(above)]
    return InputFile("\n".join(overlayer)), InputFile("\n".join(lines))


def _vector(file: InputFile, key: str, size: int) -> np.ndarray:
    numbers = [float(word) for word in file[key].split()[:size]]
    return np.array(numbers + [0.0] * (size - len(numbers)))


def _element(name: str, elements: Mapping[str, str]) -> str:
    from ase.data import atomic_numbers

    symbol = elements.get(name) or re.match("[A-Za-z]*", name)[0]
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
    angstrom. The element is the beginning of the name of the phase shift file (``Ni_BVH`` is Ni);
    ``elements`` gives those which cannot be found in this way. Without ``bulk`` the overlayer file must
    contain both.

    Returns an ``Atoms`` object of `ASE <https://ase-lib.org>`_, which can write many formats:
    ``cleed.to_slab(surface, bulk).write("POSCAR")``.
    """
    from ase import Atoms

    if units < 1:
        raise ValueError("a slab needs at least one bulk unit")
    bulk = bulk or overlayer
    a = np.array([_vector(bulk, key, 3) for key in ("a1", "a2", "a3")])
    if "b1" in bulk and "b2" in bulk:
        matrix = np.array([_vector(bulk, key, 2) for key in ("b1", "b2")]) @ np.linalg.inv(a[:2, :2])
    else:
        rows = zip(("m1", "m2"), np.eye(2))
        matrix = np.array([_vector(bulk, key, 2) if key in bulk else row for key, row in rows])
    whole = np.rint(matrix).astype(int)
    if abs(matrix - whole).max() > 0.01:
        raise ValueError("the superstructure is not a multiple of the lattice of the bulk")
    number = abs(round(np.linalg.det(whole)))
    if number == 0:
        raise ValueError("the superstructure matrix has the determinant 0")
    lattice = whole @ a[:2, :2]

    # all places of the lattice (1x1) in one cell of the superstructure
    size = abs(whole).sum() + 1
    grid = np.array([(i, j) for i in range(-size, size) for j in range(-size, size)])
    inside = grid @ np.linalg.inv(whole)
    places = grid[((inside > -1e-6) & (inside < 1 - 1e-6)).all(axis=1)] @ a[:2]

    def atoms_of(file: InputFile, key: str) -> list:  # .atoms has only those of the overlayer if there are both
        return InputFile("\n".join(line for line in file.lines if line.lower().lstrip().startswith(key))).atoms

    symbols, positions = [], []
    for atom in atoms_of(bulk, "pb:"):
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
