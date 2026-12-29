"""Symmetry of surfaces: made-up structures of all 17 plane groups, and the intensities of the real programs."""

import re
import warnings
from pathlib import Path

import cleed
import numpy as np
import pytest
from cleed import InputFile, find_symmetry
from cleed.__main__ import main

ROOT = Path(__file__).parents[2]
MODELS = ROOT / "examples" / "models"
OXYGEN = "O_CO_Pendry_cs"
SHORT = {"vr": -8, "vi": 4, "ei": 80, "ef": 200, "es": 40, "ep": 1e-4, "lm": 6, "it": 0, "ip": 0}
D, H = 2.489, 2.033  # distances in Ni(111): between atoms, between layers
ROOT3 = np.sqrt(3)

# x, y of the general position of each plane group, as in the International Tables
TURNS = {1: "x,y", 2: "x,y -x,-y", 3: "x,y -y,x-y y-x,-x", 4: "x,y -x,-y -y,x y,-x",
         6: "x,y -y,x-y y-x,-x -x,-y y,y-x x-y,x"}
PLACES = {
    "p1": TURNS[1], "p2": TURNS[2], "pm": "x,y -x,y", "pg": "x,y -x,y+1/2", "cm": "x,y -x,y",
    "p2mm": TURNS[2] + " -x,y x,-y", "p2mg": TURNS[2] + " 1/2-x,y x+1/2,-y",
    "p2gg": TURNS[2] + " 1/2-x,y+1/2 x+1/2,1/2-y", "c2mm": TURNS[2] + " -x,y x,-y",
    "p4": TURNS[4], "p4mm": TURNS[4] + " -x,y x,-y y,x -y,-x",
    "p4gm": TURNS[4] + " 1/2-x,y+1/2 x+1/2,1/2-y y+1/2,x+1/2 1/2-y,1/2-x",
    "p3": TURNS[3], "p3m1": TURNS[3] + " -y,-x y-x,y x,x-y", "p31m": TURNS[3] + " y,x x-y,-y -x,y-x",
    "p6": TURNS[6], "p6mm": TURNS[6] + " -y,-x y-x,y x,x-y y,x x-y,-y -x,y-x",
}


@pytest.fixture(autouse=True)
def phase_shifts(monkeypatch):
    monkeypatch.setenv("CLEED_PHASE", str(ROOT / "data" / "phase"))


def equivalent(group, point):
    """All equivalent places in the conventional cell."""
    names = {"x": point[0], "y": point[1]}
    places = [[eval(term, names) for term in place.split(",")]  # nosec B307: only the text above
              for place in PLACES[group].split()]
    if group[0] == "c":
        places += [[x + 0.5, y + 0.5] for x, y in places]
    return np.array(places)


def apart(vectors, cell):
    """Lengths of vectors parallel to the surface, when all vectors of the cell are 0."""
    parts = vectors @ np.linalg.inv(cell)
    corners = np.array([(i, j) for i in (-1, 0, 1) for j in (-1, 0, 1)])
    return np.linalg.norm((parts - np.rint(parts))[..., None, :] @ cell + corners @ cell, axis=-1).min(axis=-1)


class Surface:
    """A random structure: two orbits of the overlayer, on a bulk with the same cell or on Ni(100) or Ni(111)."""

    def __init__(self, group, random, simple_bulk, noise=0.0):
        self.random = random
        hexagonal, square = group[:2] in ("p3", "p6"), group[:2] == "p4"
        lattice = np.array([[1, 0], [-0.5, ROOT3 / 2]]) if hexagonal else np.eye(2)
        if simple_bulk:
            lattice = D * lattice
            matrix = np.diag([3, 3] if hexagonal else [4, 4] if square else [2, 4])
            if group == "p1" or group == "p2":
                matrix = np.array([[2, 0], [1, 3]])
            cell = matrix @ lattice
            self.bulk = [("Ni_BVH", 0.0, 0.0, 0.0)]
            self.down = -1.76
            if group[0] == "c":  # the smallest cell
                matrix = np.array([[1, 2], [-1, 2]])
        else:
            if group in ("p1", "p2"):
                lattice = np.array([[1, 0], [-0.31, 1.27]])
            elif not (hexagonal or square):
                lattice = np.diag([1, 1.27])
            cell = lattice = 8.1 * lattice
            self.down = -6.3
            self.bulk = self.atoms(group, cell, -5.3, 0, 2)
            if group[0] == "c":
                lattice = np.array([[0.5, 0.5], [-0.5, 0.5]]) @ cell
            matrix = np.eye(2, dtype=int)
        over = self.atoms(group, cell, 1.7, 4.5, 2)
        self.lattice, self.cell = lattice, matrix @ lattice
        self.over, self.bulk = self.once(over, self.cell), self.once(self.bulk, lattice)
        # another choice of the vectors, another direction and another origin
        shear = np.array([[1, random.integers(-1, 2)], [0, 1]])[:: random.choice([1, -1])]
        other = np.array([[1, 0], [random.integers(-1, 2), 1]])
        turn, shift = rotation(random.uniform(0, 360)), random.uniform(-3, 3, 2)
        self.lattice, self.cell = shear @ self.lattice @ turn, other @ self.cell @ turn
        for atoms in (self.bulk, self.over):
            for number, (name, *place) in enumerate(atoms):
                place = np.append(place[:2] @ turn + shift, place[2]) + random.uniform(-noise, noise, 3)
                atoms[number] = (name, *place)

    def atoms(self, group, cell, low, high, orbits):
        """Orbits of two kinds of atoms. All atoms are at least 1.2 A apart."""
        atoms = []
        for name in ("Ni_BVH", "Cu_BVH", OXYGEN)[:orbits]:
            while True:
                places = equivalent(group, self.random.random(2)) @ cell
                z = self.random.uniform(low, high)
                distance = apart(places[:, None] - places[None], cell) + 9 * np.eye(len(places))
                other = [np.hypot(apart(places - atom[1:3], cell), z - atom[3]).min() for atom in atoms]
                if distance.min() > 1.2 and min(other, default=9) > 1.2:
                    break
            atoms += [(name, *place, z) for place in places]
        return atoms

    @staticmethod
    def once(atoms, cell):
        new = []
        for name, x, y, z in atoms:
            if not any(z == other[3] and apart(np.subtract((x, y), other[1:3]), cell) < 1e-6 for other in new):
                new.append((name, x, y, z))
        return new

    def files(self):
        matrix = np.rint(self.cell @ np.linalg.inv(self.lattice)).astype(int)
        return files(self.lattice, (0, 0, self.down), matrix, self.bulk, self.over)

    def has(self, turn, place, glide=(0, 0), limit=0.02):
        """Whether a rotation or reflection at a place puts each atom on another one."""
        for atoms, cell in ((self.bulk, self.lattice), (self.over, self.cell)):
            for name, *atom in atoms:
                image = np.append((np.array(atom[:2]) - place) @ turn + place + glide, atom[2])
                distance = [np.hypot(apart(image[:2] - other[:2], cell), image[2] - other[2])
                            for kind, *other in atoms if kind == name]
                if min(distance) > limit:
                    return False
        return True

    def has_all(self, result, limit):
        """The same for all axes and lines of a result."""
        turns = [(rotation(360 / axis.order), axis[1:], (0, 0)) for axis in result.axes]
        for line in result.lines:
            along = rotation(line.angle)[0]
            turns.append((2 * np.outer(along, along) - np.eye(2), (line.x, line.y), line.glide * along))
        return all(self.has(*turn, limit) for turn in turns)


def rotation(degrees):
    angle = np.radians(degrees)
    return np.array([[np.cos(angle), np.sin(angle)], [-np.sin(angle), np.cos(angle)]])


def files(lattice, down, matrix, bulk, over, parameters=SHORT):
    """Both files, atoms are (name, x, y, z)."""
    bul = [f"a{number}: {x:.6f} {y:.6f} 0" for number, (x, y) in enumerate(lattice, 1)]
    bul += ["a3: " + " ".join(f"{value:.6f}" for value in down)]
    bul += [f"m{number}: {i} {j}" for number, (i, j) in enumerate(matrix, 1)]
    lines = [[f"{key}: {name} {x:.6f} {y:.6f} {z:.6f} dr1 0.08" for name, x, y, z in atoms]
             for key, atoms in (("pb", bulk), ("po", over))]
    bul += lines[0] + [f"{key}: {value}" for key, value in parameters.items()]
    return InputFile("\n".join(lines[1])), InputFile("\n".join(bul))


# ---- real surfaces

def oxygen_on_ni111(size=((2, 0), (0, 2)), oxygen=(0.0, 2 * D / ROOT3, 3.2), units=1):
    """O in the fcc hollow of Ni(111), above one more layer of nickel. The bulk cell is one layer."""
    lattice = D * np.array([[1, 0], [-0.5, ROOT3 / 2]])
    places = [(i, j) @ lattice for i in range(size[0][0]) for j in range(size[1][1])]
    over = [("Ni_BVH", x, y + D / ROOT3, H) for x, y in places] + [(OXYGEN, *oxygen)]
    return files(lattice, (0, -D / ROOT3, -H), size, [("Ni_BVH", 0, 0, 0)], over)


def copper_in_ni111():
    """Ni(111)-(r3xr3)-Cu, one of three atoms is copper. a3 has no threefold axis in this superstructure."""
    lattice = D * np.array([[1, 0], [-0.5, ROOT3 / 2]])
    over = [("Cu_BVH", 0, D / ROOT3, H + 0.05), ("Ni_BVH", D, D / ROOT3, H), ("Ni_BVH", 2 * D, D / ROOT3, H)]
    return files(lattice, (0, -D / ROOT3, -H), ((2, 1), (-1, 1)), [("Ni_BVH", 0, 0, 0)], over)


def clock_on_ni100(turned=0.3):
    """(2x2) on Ni(100) with four first-layer atoms turned around each oxygen atom, like (2x2)p4g-C."""
    middle = D / 2
    corners = np.array([(0, 0), (D, 0), (0, D), (D, D)])
    from_middle = corners - middle
    moved = corners + turned / np.hypot(*from_middle[0]) * np.c_[-from_middle[:, 1], from_middle[:, 0]]
    over = [("Ni_BVH", *place, 1.76) for place in moved]
    over += [(OXYGEN, middle, middle, 2.0), (OXYGEN, 3 * middle, 3 * middle, 2.0)]
    return files(D * np.eye(2), (middle, middle, -1.76), ((2, 0), (0, 2)), [("Ni_BVH", 0, 0, 0)], over)


def zigzag_on_ni110(tilt=0.35):
    """O on the short bridges of Ni(110), moved to alternate sides."""
    long, up = 3.52, 3.52 / np.sqrt(8)
    over = [("Ni_BVH", D / 2 + n * D, long / 2, up) for n in range(2)]
    over += [(OXYGEN, n * D, tilt * (-1) ** n, up + 1.4) for n in range(2)]
    bulk = [("Ni_BVH", 0, 0, 0), ("Ni_BVH", D / 2, long / 2, -up)]
    return files(np.diag([D, long]), (0, 0, -2 * up), ((2, 0), (0, 1)), bulk, over)


def hcp(over, size=((1, 0), (0, 1)), turn=0):
    """A close-packed hexagonal metal, everything turned by a multiple of 60 degrees in the same lattice."""
    lattice = D * np.array([[1, 0], [-0.5, ROOT3 / 2]])
    turned = rotation(60 * turn)
    bulk = [("Ni_BVH", 0, 0, 0), ("Ni_BVH", 0, D / ROOT3, -H)]
    bulk, over = ([(name, *((x, y) @ turned), z) for name, x, y, z in atoms] for atoms in (bulk, over))
    matrix = np.rint(size @ lattice @ turned @ np.linalg.inv(lattice)).astype(int)
    return files(lattice, (0, 0, -2 * H), matrix, bulk, over)


ROW = [(OXYGEN, 0.15 * ROOT3 / 2, D / ROOT3 + 0.15 / 2, 1.2)]  # one O atom in the cell (2x1), on a mirror line
SURFACES = {
    "Ni(111)-p(2x2)-O": (oxygen_on_ni111, "p3m1", 6, 1),
    "Ni(111)-(r3xr3)-Cu": (copper_in_ni111, "p31m", 6, 3),
    "Ni(100)-(2x2)p4g": (clock_on_ni100, "p4gm", 4, 2),
    "Ni(110)-(2x1)p2mg": (zigzag_on_ni110, "p2mg", 2, 1),
    "hcp(0001)-(2x1)": (lambda: hcp(ROW, ((2, 0), (0, 1))), "pm", 2, 1),
}


def largest_difference(curves, result):
    """Of the beams which should be equal, and of the beams which should be dark, in units of the largest intensity."""
    column = {tuple(np.round(beam, 2)): number for number, beam in enumerate(curves.beams)}
    equal = dark = 0.0
    for group in result.equivalent_beams(curves.beams):
        intensity = curves.intensity[:, [column[tuple(np.round(beam, 2))] for beam in group.beams]]
        equal = max(equal, np.ptp(intensity, axis=1).max())
        dark = max(dark, intensity.max()) if group.dark else dark
    largest = np.delete(curves.intensity, column[0, 0], axis=1).max()
    return equal / largest, dark / largest


def move(file, random):
    """Give the parameters of the lines ``spn:`` and ``spp:`` random values, like csearch."""
    lines = [line.split() for line in file.lines if line.startswith("spp:")]
    parameters = random.uniform(-0.1, 0.1, int(file["spn"]) if "spn" in file else 0)
    atoms = file.atoms
    for _, atom, letter, *numbers in lines:
        step = np.dot(np.array(numbers, dtype=float), parameters[:len(numbers)])
        file.move(int(atom), **{letter: getattr(atoms[int(atom)], letter) + step})


def repeat(atoms, cell, copies, direction):
    """The same surface with a larger cell."""
    size = np.eye(2)
    size[direction, direction] = copies
    return [(name, *np.add(place, [*(number * cell[direction]), 0])) for name, *place in atoms
            for number in range(copies)], size @ cell


# ---- the geometry

@pytest.mark.parametrize("group", PLACES)
def test_plane_groups(group):
    random = np.random.default_rng(list(PLACES).index(group))
    for number in range(4):
        surface = Surface(group, random, simple_bulk=number % 2 == 0, noise=0.001 * (number > 1))
        result = find_symmetry(*surface.files())
        assert result.group == group
        assert result.deviation < 0.01 and not result.nearly
        assert max((axis.order for axis in result.axes), default=1) == int(re.sub("[^2346]", "", group)[:1] or 1)
        assert surface.has_all(result, 0.02)
        assert not any(surface.has(rotation(360 / axis.order), np.add(axis[1:], 0.1)) for axis in result.axes)
        # the new files have the same symmetry, now with the axis at the origin
        again = find_symmetry(*result.files(), tolerance=1e-4)
        assert (again.group, again.units, again.messages) == (group, 1, [])
        assert again.axis == pytest.approx((0, 0), abs=1e-5)
        assert again.order == result.order
        # two orbits of atoms which move in all directions, and any movement of them keeps the symmetry
        assert result.parameters == 6
        moved, bulk = result.files()
        move(moved, random)
        assert find_symmetry(moved, bulk, tolerance=1e-4).group == group


def test_search_with_a_cell_which_is_too_large():
    """The line ``sr:`` alone would keep the axes, but not the shift between the two halves of the cell."""
    random = np.random.default_rng(8)
    surface = Surface("p4", random, simple_bulk=True)
    surface.over, surface.cell = repeat(*repeat(surface.over, surface.cell, 2, 0), 2, 1)
    result = find_symmetry(*surface.files())
    assert (result.group, result.parameters, len(surface.over)) == ("p4", 6, 32)
    moved, bulk = result.files()
    move(moved, random)
    assert "spn" in moved and find_symmetry(moved, bulk, tolerance=1e-4)._group.height == result._group.height


def test_number_of_axes_and_lines():
    """Symmetry elements in one cell, as in the drawings of the International Tables."""
    random = np.random.default_rng(3)
    for group, orders, mirrors, glides in (
        ("p2", [2] * 4, 0, 0), ("pm", [], 2, 0), ("pg", [], 0, 2), ("cm", [], 1, 1), ("p2mg", [2] * 4, 2, 2),
        ("p2gg", [2] * 4, 0, 4), ("p4", [4, 4, 2, 2], 0, 0), ("p3", [3] * 3, 0, 0), ("p6", [6, 3, 3, 2, 2, 2], 0, 0),
        ("p3m1", [3] * 3, 3, 3), ("p31m", [3] * 3, 3, 3), ("p4gm", [4, 4, 2, 2], 2, 6),
    ):  # fmt: skip
        result = find_symmetry(*Surface(group, random, simple_bulk=True).files())
        assert [axis.order for axis in result.axes] == orders, group
        assert [sum(line.glide == 0 for line in result.lines), sum(line.glide > 0 for line in result.lines)] == [
            mirrors, glides], group  # fmt: skip


@pytest.mark.parametrize("group", [group for group in PLACES if group not in ("p1", "pg")])
def test_typing_error(group):
    random = np.random.default_rng(5)
    for simple_bulk in (True, False):
        surface = Surface(group, random, simple_bulk)
        overlayer, bulk = surface.files()
        index = int(random.integers(len(overlayer.atoms)))
        right = overlayer.atoms[index]
        overlayer.move(index, x=right.x + 0.03, y=right.y - 0.04)
        result = find_symmetry(overlayer, bulk)
        assert (result.group != group, result.nearly_group) == (True, group)
        assert result.one_is_wrong and all(misfit.file == "po" for misfit in result.nearly)
        misfit = {misfit.index: misfit for misfit in result.nearly}[index]
        # if only two atoms are equivalent, the other one can be the wrong one
        assert len(result.nearly) == (2 if group in ("p2", "pm", "cm") else 1)
        assert misfit.distance == pytest.approx(0.05, abs=0.002)
        assert misfit.expected == pytest.approx((right.x, right.y, right.z), abs=0.002)
        assert f"NEARLY {group}" in str(result)


def simple(over, bulk=((0, 0, 0),), size=((1, 0), (0, 1)), lattice=(3, 3), down=-2, parameters=SHORT):
    """Copper on nickel with a rectangular lattice."""
    return files(np.diag(lattice), (0, 0, down), size, [("Ni_BVH", *atom) for atom in bulk],
                 [("Cu_BVH", *atom) for atom in over], parameters)


def test_which_atom_is_wrong():
    """Not always one of the overlayer: the error can be in the bulk file, or it is not clear."""
    result = find_symmetry(*simple([(0, 0, 2), (1.5, 1.5, 3)], bulk=[(0.04, 0, 0)]))
    assert [(misfit.file, misfit.index) for misfit in result.nearly] == [("pb", 0)] and result.one_is_wrong
    assert "This atom is not at the right place" in str(result)
    result = find_symmetry(*simple([(0, 0, 2)], bulk=[(0.04, 0, 0)]))
    assert [misfit.file for misfit in result.nearly] == ["pb", "po"]
    assert "One of these atoms" in str(result)
    result = find_symmetry(*simple([(0.04, 0, 2), (1.5, 1.55, 3)]))  # two errors
    assert not result.one_is_wrong and len(result.nearly) > 1
    assert "No single atom is wrong" in str(result)
    result = find_symmetry(*simple([(0, 0, 2)], down=-2, lattice=(3, 3.02)))
    assert (result.group, result.nearly_group, result.nearly) == ("p2mm", "p4mm", [])
    assert "vectors a1, a2 and a3 are a little outside" in str(result)


# ---- close to the tolerance

def test_chain_of_atoms():
    """Steps of 0.008 A are below the tolerance, but the first and the last atom do not fit to each other."""
    bulk = [(0, 0, 0), (3, 0, -0.008), (6, 0, -0.016)]
    result = find_symmetry(*simple([(2.25, 0, 2)], bulk, lattice=(9, 3)))
    assert result.group == "pm" and len(result.lines) == 2
    equal = {group.beams for group in result.equivalent_beams([(1, 0), (-1, 0), (0, 1), (0, -1)])}
    assert equal == {((1, 0),), ((-1, 0),), ((0, 1), (0, -1))}


def test_lattice_which_is_not_exact():
    """Correcting a1 and a2 moves atoms which are far away from the origin by more than the tolerance."""
    assert find_symmetry(*simple([(0, 0, 2)], lattice=(3, 3.008))).group == "p4mm"
    assert find_symmetry(*simple([(30, 0, 2)], lattice=(3, 3.008))).group == "p2mm"
    # the error of a3 is repeated in each unit of the bulk
    overlayer, bulk = simple([(0, 0, 2)])
    for shift, group in ((0.0005, "p4mm"), (0.005, "pm")):
        bulk["a3"] = f"{shift} 0 -2"
        assert find_symmetry(overlayer, bulk).group == group


@pytest.mark.parametrize("kind", ["one atom", "all atoms", "chain in the overlayer", "chain in the bulk"])
def test_close_to_the_tolerance(kind):
    """Each axis and line is right for the old atoms, and the new files move no atom by more than the tolerance."""
    random = np.random.default_rng(len(kind))
    lower = 0
    for number in range(12):
        group = list(PLACES)[number % 5 if kind.startswith("chain") else number]  # the others need many atoms
        tolerance = random.choice([0.005, 0.01, 0.05])
        surface = Surface(group, random, simple_bulk=kind == "chain in the bulk" or number % 2 == 0)

        def step(size, random=random):
            vector = random.normal(size=3)
            return vector * size / np.linalg.norm(vector)

        if kind.startswith("chain"):
            copies = 2 if kind == "chain in the bulk" else int(random.integers(2, 4))
            move = step(tolerance * random.uniform(0.4, 1))
            surface.over, surface.cell = atoms, _ = repeat(surface.over, surface.cell, copies, 0)
            if kind == "chain in the bulk":
                surface.over, surface.cell = repeat(surface.over, surface.cell, copies, 1)
                surface.bulk, surface.lattice = atoms, _ = repeat(surface.bulk, surface.lattice, copies, 0)
            for index, (name, *place) in enumerate(atoms):
                atoms[index] = (name, *(np.array(place) + index % copies * move))
        else:
            chosen = range(len(surface.over)) if kind == "all atoms" else [random.integers(len(surface.over))]
            size = 0.6 if kind == "all atoms" else random.choice([0.97, 1.03])
            for index in chosen:
                name, *place = surface.over[index]
                surface.over[index] = (name, *(place + step(tolerance * size)))
        result = find_symmetry(*surface.files(), tolerance)
        lower += result.group != group
        assert surface.has_all(result, tolerance + 1e-5)
        if result.units == 1:
            for new, old in zip(result.files(), (surface.over, surface.bulk)):
                moved = [np.array([atom.x, atom.y, atom.z]) - place + [*result.axis, 0]
                         for atom, (_, *place) in zip(new.atoms, old)]
                assert np.linalg.norm(moved, axis=1).max() < tolerance + 1e-5
        again = find_symmetry(*result.files(), tolerance=1e-4)
        assert (again.group, again.messages) == (result.group, [])
    assert 0 < lower < 12


# ---- vibrations

def test_vibrations_and_names_count():
    overlayer, bulk = oxygen_on_ni111()
    assert find_symmetry(overlayer, bulk).group == "p3m1"
    for old, new, group in (
        ("dr1 0.08", "dr1 0.10", "cm"), ("dr1 0.08", "dr1 0.0801", "p3m1"),  # like the programs: 0.001 bohr
        ("Ni_BVH", "Cu_BVH", "cm"), ("dr1 0.08", "dr3 .1+.1+.1", "cm"), ("dr1 0.08", "dmt 400 58.7", "cm"),
    ):  # fmt: skip
        assert find_symmetry(InputFile(str(overlayer).replace(old, new, 1)), bulk).group == group
    for one, other, same in ((".1+.1+.1", ".2+.2+.2", False), (".1+.1+.1", "0.1 0.1 0.1", True)):
        lines = [line.replace("dr1 0.08", f"dr3 {one}") for line in overlayer.lines]
        lines[0] = lines[0].replace(one, other)
        assert (find_symmetry(InputFile("\n".join(lines)), bulk).group == "p3m1") is same


def test_temperature_of_another_line():
    """``dmt`` without temperature uses the last one, also from a bulk atom which is not used itself."""
    overlayer, bulk = oxygen_on_ni111()
    overlayer = InputFile(str(overlayer).replace("dr1 0.08", "dmt 400 58.7 # top"))
    assert find_symmetry(overlayer, bulk).group == "p3m1"
    warm = InputFile(str(overlayer).replace("58.7 #", "58.7 500 #", 2).replace("58.7 500 #", "58.7 #", 1))
    assert find_symmetry(warm, bulk).group == "cm"  # the first atom has 300 K
    bulk.lines += ["pb: Ni_BVH 0 0 -9 dmt 450 58.7 100"]
    new, new_bulk = find_symmetry(overlayer, bulk).files()
    assert all(line.endswith("dmt 400 58.7 100 # top") for line in new.lines[:4])
    assert "# outside of the bulk unit, not used: pb: Ni_BVH 0 0 -9 dmt 450 58.7 100" in new_bulk.lines


def test_anisotropic_vibrations():
    overlayer, bulk = oxygen_on_ni111()
    result = find_symmetry(InputFile(str(overlayer).replace("dr1 0.08", "nd3 .1 .1 .2")), bulk)
    assert (result.group, result.order, result.bulk_lines) == ("p3m1", 1, [])
    assert "it cannot use nd3" in str(result)
    with pytest.raises(ValueError, match="along x and y"):
        find_symmetry(InputFile(str(overlayer).replace("dr1 0.08", "nd3 .1 .2 .2")), bulk)
    for vibration in ("dr1", "dr3 .1 .1", "dmt 300", "0.08"):
        with pytest.raises(ValueError, match="not complete"):
            find_symmetry(InputFile(str(overlayer).replace("dr1 0.08", vibration)), bulk)


def test_stacking():
    """The next layers decide, also if the file has only one atom for them."""
    lattice = D * np.array([[1, 0], [-0.5, ROOT3 / 2]])
    top = [(OXYGEN, 0, 0, 1.8)]
    nickel = [("Ni_BVH", 0, 0, 0)]
    for down, group in (((0, -D / ROOT3, -H), "p3m1"), ((0, 0, -H), "p6mm"), ((D / 2, 0, -H), "c2mm")):
        assert find_symmetry(*files(lattice, down, np.eye(2, dtype=int), nickel, top)).group == group


def test_wrong_input():
    overlayer, bulk = oxygen_on_ni111()
    with pytest.raises(ValueError, match="same place"):
        find_symmetry(InputFile(f"{overlayer}{overlayer.lines[0]}"), bulk)
    with pytest.raises(ValueError, match="tolerance"):
        find_symmetry(overlayer, bulk, tolerance=0.2)
    with pytest.raises(ValueError, match="no atoms"):
        find_symmetry(InputFile("c: nothing"), bulk)
    with pytest.raises(ValueError, match="not a multiple"):  # the programs refuse it, too
        find_symmetry(overlayer, InputFile(str(bulk).replace("m1: 2 0", "m1: 2.005 0")))


def test_lines_which_are_wrong():
    overlayer, bulk = oxygen_on_ni111()
    for line, wrong in (("sr: 3 0 0", False), (f"sr: 3 {D / 2} {D / ROOT3 / 2}", True), ("sr: 6 0 0", True),
                        ("sr: 2 0 0", True), ("sm: 0 1", False), ("sm: 1 0", True)):  # fmt: skip
        changed = InputFile(f"{bulk}{line}")
        messages = find_symmetry(overlayer, changed).messages
        assert len(messages) == wrong, line
        assert not wrong or messages[0].startswith(f"WRONG in the bulk file: {line[:4]}")


# ---- domains

@pytest.mark.parametrize(
    "surface, kinds",
    [
        (oxygen_on_ni111(), 1),  # the bulk has threefold axes only: no domain turned by 180 degrees
        (oxygen_on_ni111(((2, 0), (0, 1))), 3),
        (hcp([(OXYGEN, 0, 0, 1.5)]), 2),  # terraces with half the height of the cell are turned by 60 degrees
        (hcp(ROW, ((2, 0), (0, 1))), 6),
        (clock_on_ni100(), 1),
        (zigzag_on_ni110(), 1),
    ],
)
def test_domains(surface, kinds):
    assert find_symmetry(*surface).domains == kinds


def test_average_of_domains():
    """One calculation with ``sum`` gives the same as six calculations, one for each kind of domain."""
    size = ((2, 0), (0, 1))
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", cleed.CleedWarning)
        curves = [cleed.calculate(*hcp(ROW, size, turn)) for turn in range(6)]
    column = [{tuple(np.round(beam, 2)): curve.intensity[:, number] for number, beam in enumerate(curve.beams)}
              for curve in curves]  # fmt: skip
    result = find_symmetry(*hcp(ROW, size))
    checked = 0
    for group in result.equivalent_beams(curves[0].beams, domains=True):
        beam = tuple(np.round(group.beams[0], 2))
        wanted = sum(beams.get(beam, 0) for beams in column)
        total = sum(count * column[0][tuple(np.round(other, 2))] for count, other in group.sum)
        assert total / total.max() == pytest.approx(wanted / wanted.max(), rel=1e-3, abs=1e-8), beam
        checked += len(group.sum) > 2
    assert checked > 5


# ---- the programs

@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
@pytest.mark.parametrize("name", SURFACES)
def test_intensities(name):
    make, group, order, units = SURFACES[name]
    overlayer, bulk = make()
    result = find_symmetry(overlayer, bulk)
    assert (result.group, result.order, result.units) == (group, order, units)
    curves = cleed.calculate(overlayer, bulk)
    equal, dark = largest_difference(curves, result)
    assert equal < 1e-5 and dark < 1e-9
    assert any(beams.dark for beams in result.equivalent_beams(curves.beams)) == any(line.glide for line in result.lines
                                                                                     if group in ("p4gm", "p2mg"))

    fast = cleed.calculate(*result.files(), program="cleed_sym")
    assert len(fast.beams) < 0.7 * len(curves.beams)
    column = {tuple(np.round(beam, 2)): number for number, beam in enumerate(curves.beams)}
    same = curves.intensity[:, [column[tuple(np.round(beam, 2))] for beam in fast.beams]]
    np.testing.assert_allclose(fast.intensity, same, rtol=0, atol=1e-5 * same[:, 1:].max())

    atom = overlayer.atoms[-1]
    overlayer.move(len(overlayer.atoms) - 1, x=atom.x + 0.03, y=atom.y + 0.04)
    assert largest_difference(cleed.calculate(overlayer, bulk), result)[0] > 0.01


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
def test_oblique_incidence():
    """Only a mirror line in the plane of incidence is left."""
    overlayer, bulk = oxygen_on_ni111()
    bulk["it"] = 20
    for azimuth, pairs in ((90, True), (30, True), (0, False), (60, False)):
        bulk["ip"] = azimuth
        result = find_symmetry(overlayer, bulk)
        assert result.order == 1 and "needs normal incidence" in str(result)
        curves = cleed.calculate(overlayer, bulk)
        groups = result.equivalent_beams(curves.beams)
        assert max(len(group.beams) for group in groups) == 1 + pairs
        if pairs:
            assert largest_difference(curves, result)[0] < 1e-5
    overlayer["it"], overlayer["ip"] = 20, 90  # only csearch uses these angles
    result = find_symmetry(overlayer, bulk)
    assert max(len(group.beams) for group in result.equivalent_beams(curves.beams)) == 1
    assert "Only csearch uses the angles" in result.messages[0]
    bulk["it"] = 0
    assert find_symmetry(overlayer, bulk).order == 6


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
def test_sums_for_the_control_file(tmp_path):
    """The printed sums of both programs give the same curves, also when crfac reads the result files."""
    overlayer, bulk = hcp(ROW, ((2, 0), (0, 1)))
    for key, value in {"ei": 60, "ef": 240, "es": 6}.items():
        bulk[key] = value
    result = find_symmetry(overlayer, bulk)
    curves = [cleed.calculate(overlayer, bulk), cleed.calculate(*result.files(), program="cleed_sym")]
    sums = [re.findall("ti=(.*)", result.text(curve.beams)) for curve in curves]
    assert len(sums[0]) == len(sums[1]) > 10
    assert all(line in result.text(curves[0].beams) for line in re.findall("  ti=.*", str(result)))
    control = tmp_path / "test.ctr"

    def compare(texts, numbers, curve):
        control.write_text("".join(f"ef=all{number}:ti={texts[number]}\n" for number in numbers))
        return cleed.r_factor(control, curve, options=["-s", "0,0,1"]).value

    for number, text in enumerate(sums[0]):  # the experiment: all domains, from the result of cleed_nsym
        total = sum(curves[0][tuple(map(float, beam))] for beam in re.findall(r"\(([-.\d]+),([-.\d]+)\)", text))
        np.savetxt(tmp_path / f"all{number}", np.c_[curves[0].energy, 1e6 * total])
    # only groups of different sizes: they need weights, because cleed_sym has one beam of each group
    mixed = [number for number, text in enumerate(sums[1]) if "*2" in text]
    assert len(mixed) > 1 and not any("*" in text for text in sums[0])
    # one of the measured curves has zeros at the start, which crfac leaves out
    assert compare(sums[0], mixed, curves[0]) < 1e-5
    assert compare(sums[1], mixed, curves[1]) < 1e-5
    assert compare(sums[0], mixed, curves[1]) > 2e-3  # crfac leaves out the beams which are not there
    checked = [result.check_control(InputFile("\n".join(f"ti={text}" for text in texts)), curve.beams)
               for texts, curve in zip(sums, curves)]
    assert all(line.endswith(": one complete group") for lines in checked for line in lines)


def test_beams_which_are_close_to_each_other(tmp_path):
    """In a 200x1 cell, two decimals are not enough: (0.005,0) would become (0.01,0), which is another beam."""
    result = find_symmetry(*simple([(0.31, 0.27, 2)], size=((200, 0), (0, 1))))
    beams = [(round(number / 200, 3), k) for number in range(8) for k in (0, 1)]
    energy = np.arange(50.0, 251.0, 5.0)
    curves = cleed.Curves(energy, beams, np.array([2 + np.sin(energy / (9 + n)) for n in range(len(beams))]).T)
    sums = re.findall("ti=(.*)", result.text(curves))
    assert len(sums) == len(set(sums)) == len(beams) - 1  # without (0,0)
    for text in sums:
        beam = tuple(map(float, text[1:-1].split(",")))
        np.savetxt(tmp_path / "one", np.c_[energy, curves.intensity[:, beams.index(beam)]])
        (tmp_path / "test.ctr").write_text(f"ef=one:ti={text}\n")
        assert cleed.r_factor(tmp_path / "test.ctr", curves, options=["-s", "0,0,1"]).value < 1e-3
    # without a result file, all beams of the surface are possible
    assert "ti=(0.005,0.000)+(-0.005,0.000)\n" in str(result)
    # crfac takes the nearest beam, also if the right one is not in the file
    control = InputFile("ti=(0.01,0)\nti=(0.5,0)")
    assert result.check_control(control, [(0, 0), (0.005, 0)]) == [
        "line 1: crfac takes (0.005,0.000) instead of (0.010,0.000), it is not in the result file. INCOMPLETE if all "
        "kinds of domains have the same area: (0.005,0.000) needs also (-0.005,0.000)",
        "line 2: ERROR, crfac leaves out (0.500,0.000), it is not in the result file. No beam is left"]
    # both are nearest to the same beam of this surface, so the file does not belong to it
    for beams in ([(0.01, 0), (0.0101, 0)], [(1e-7, 1), (0, 1)]):
        assert "ti=" not in result.text(beams) and "crfac would take the wrong ones" in result.text(beams)
        assert "crfac would take the wrong ones" in result.check_control(control, beams)[0]


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
def test_symmetry_within_the_tolerance(tmp_path, capsys):
    """A copper atom which is 0.009 A too high: the mirror line is found, but the beams are not exactly equal."""
    overlayer, bulk = simple([(0.8, 0.6, 2), (5.2, 0.6, 2.009)], size=((2, 0), (0, 1)))
    result = find_symmetry(overlayer, bulk)
    curves = cleed.calculate(overlayer, bulk)
    one, other = curves[0.5, 0][-1], curves[-0.5, 0][-1]
    assert (result.group, curves.energy[-1]) == ("pm", 200)
    assert (one, other) == pytest.approx((0.0033, 0.0028), abs=5e-5)  # the page of the manual has these numbers
    note, warning = "differ by up to 0.009 A from the exact symmetry", "WARNING: beams which should be equal"
    assert note in str(result) and warning not in str(result)
    assert note in result.text(curves) and warning in result.text(curves)
    # the largest difference, and only this one
    curves.intensity = np.c_[curves[0.5, 0], curves[-0.5, 0], curves[0, 0]]
    curves.beams = [(0.5, 0), (-0.5, 0), (0, 0)]
    assert f"differ by up to {100 * (one - other) / one:.0f} % of their maximum" in result.text(curves)
    assert f"(0.50,0.00) has {one:.4g} and (-0.50,0.00) has {other:.4g} at 200 eV." in result.text(curves)
    curves.intensity[:, 1] = 0.991 * curves.intensity[:, 0]
    assert warning not in result.text(curves)
    curves.intensity[:, 1] = 0.989 * curves.intensity[:, 0]
    assert warning in result.text(curves)
    # the new files are exactly symmetric, and numbers with four decimals are exact enough
    new = result.files()
    exact, curves = find_symmetry(*new), cleed.calculate(*new)
    assert "exact symmetry" not in exact.text(curves) and warning not in exact.text(curves)
    overlayer.move(1, z=2.0001)
    assert "exact symmetry" not in str(find_symmetry(overlayer, bulk))
    overlayer.move(1, z=2.009)
    # the command
    for file, name in ((overlayer, "a.inp"), (bulk, "a.bul"), (cleed.calculate(overlayer, bulk), "a.res")):
        file.write(tmp_path / name)
    names = [str(tmp_path / name) for name in ("a.inp", "a.bul", "a.res")]
    assert main(["symmetry", *names[:2], "--result", names[2]]) == 0
    assert warning in capsys.readouterr().out


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
def test_temperature_changes_the_intensities():
    """The new files give the same intensities, although an atom with a temperature is not in them any more."""
    overlayer, bulk = simple([(0, 0, 2)])
    bulk.lines = [line.replace("dr1 0.08", "dmt 450 58.7") for line in bulk.lines]
    overlayer.lines = [line.replace("dr1 0.08", "dmt 340 63.5") for line in overlayer.lines]
    normal = cleed.calculate(overlayer, bulk).intensity
    bulk.lines.append("pb: Ni_BVH 0 0 -9 dmt 450 58.7 100")
    cold = cleed.calculate(overlayer, bulk).intensity
    assert abs(cold - normal).max() > 0.05 * normal.max()
    np.testing.assert_allclose(cleed.calculate(*find_symmetry(overlayer, bulk).files()).intensity, cold, rtol=1e-4)


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
@pytest.mark.parametrize("name", ["mirror lines", "axis", "cell which is too large"])
def test_search_keeps_the_symmetry(tmp_path, name):
    group = {"mirror lines": "p3m1", "axis": "p3", "cell which is too large": "p4mm"}[name]
    if group == "p4mm":  # with 0.005 A between equivalent atoms: the lines are only for the new files
        old, bulk = simple([(1.5, 0, 2), (4.5, 0, 2.005), (0, 1.5, 2), (3, 1.5, 2)], size=((2, 0), (0, 1)))
        assert "not exact enough for the lines" in str(find_symmetry(old, bulk))
    else:
        turned = rotation(100 if group == "p3" else 90)
        old, bulk = oxygen_on_ni111()
        corners = [np.array([0, 2 * D / ROOT3]) + 1.38 * rotation(120 * n)[0] @ turned for n in range(3)]
        old.lines = old.lines[:4] + [f"po: Cu_BVH {x:.6f} {y:.6f} 4.0 dr1 0.08" for x, y in corners]
    result = find_symmetry(old, bulk)
    assert result.group == group
    overlayer, bulk = result.files()
    for key, value in {"ei": 70, "ef": 190, "es": 60, "ep": 1e-2, "lm": 4}.items():
        bulk[key] = value
    assert result.parameters == {"mirror lines": 5, "axis": 7, "cell which is too large": 1}[name]
    for free in (False, True):
        folder = tmp_path / str(free)
        folder.mkdir()
        if free:
            overlayer.lines = [line for line in overlayer.lines if not line.startswith(("spn", "spp", "sr"))]
        overlayer.lines += ["zr: 1 6", "rm: Ni_BVH 0.8", "rm: Cu_BVH 0.8"]
        overlayer.write(folder / "test.inp")
        bulk.write(folder / "test.bul")
        (folder / "test.ctr").write_text("ef=one:ti=(1,0)\n")
        np.savetxt(folder / "one", np.c_[np.arange(60, 200, 10), 1 + np.sin(np.arange(14))])
        found = cleed.search(folder / "test.inp", options=["--max-evals", "12", "-d", "0.1"])
        assert max(abs(np.subtract((new.x, new.z), (old.x, old.z))).max()
                   for new, old in zip(found.surface.atoms, overlayer.atoms)) > 0.02
        assert (find_symmetry(found.surface, bulk, tolerance=1e-3).group == group) is not free


# ---- the command

def test_command(tmp_path, capsys, monkeypatch):
    from cleed import _commands

    overlayer, bulk = oxygen_on_ni111(oxygen=(D, 2 * D / ROOT3, 3.2))
    overlayer.write(tmp_path / "surface.inp")
    bulk.write(tmp_path / "surface.bul")
    names = [str(tmp_path / "surface.bul"), str(tmp_path / "surface.inp")]
    new = tmp_path / "new"
    monkeypatch.setattr("sys.argv", ["cleed", "symmetry", *names, "--write", str(new)])
    assert _commands.cleed() == 0
    output = capsys.readouterr().out
    assert "Plane group p3m1" in output and "Written: " in output
    assert "subtract (" in output  # the axis is not at the origin in the old files
    files = [InputFile.read(new.with_suffix(ending)) for ending in (".inp", ".bul")]
    assert find_symmetry(*files).axis == (0, 0)
    assert len(files[1]._find("sm")) == 3

    before = new.with_suffix(".bul").read_bytes()
    new.with_suffix(".inp").unlink()
    assert main(["symmetry", *reversed(names), "--write", str(new)]) == 1  # one of both exists
    assert "FileExistsError" in capsys.readouterr().err
    assert new.with_suffix(".bul").read_bytes() == before and not new.with_suffix(".inp").exists()
    assert main(["symmetry", names[0]]) == 1
    assert "one with overlayer atoms" in capsys.readouterr().err


def test_new_files_keep_everything_else(tmp_path, capsys):
    """Comments, line ends, unknown lines and old search parameters."""
    overlayer, bulk = oxygen_on_ni111()
    bulk.lines[0] += "   0.0  # from the X-ray data"
    bulk.lines[2] = bulk.lines[2].replace(":", " :", 0) + " ! layers"
    bulk.lines += ["xx: unknown", "pb: Ni_BVH 0 0 -7 dr1 0.1 ! deep", "sr: 3 0 0"]
    overlayer.lines[1] += " # second"
    overlayer.lines += ["zr: 1 6", "spn: 1", "spp: 4 z 1"]
    (tmp_path / "a.bul").write_bytes(str(bulk).replace("\n", "\r\n").encode("latin-1"))
    (tmp_path / "a.inp").write_bytes(f"# 1 \xc5\n{overlayer}".encode("latin-1"))
    arguments = ["symmetry", str(tmp_path / "a.bul"), str(tmp_path / "a.inp"), "--write", str(tmp_path / "b")]
    assert main(arguments) == 0
    warning = capsys.readouterr().err
    assert "these lines are replaced" in warning
    assert all(line in warning for line in ("spn: 1", "spp: 4 z 1", "sr: 3 0 0"))
    old, new = ((tmp_path / f"{name}.bul").read_bytes().decode("latin-1") for name in "ab")
    assert new.count("\r\n") == new.count("\n")
    old, new = old.split("\r\n"), new.split("\r\n")
    assert new[0].endswith("   0.0  # from the X-ray data") and new[2].endswith(" ! layers")
    assert new[3:5] == old[3:5]  # m1 and m2
    assert "xx: unknown" in new and "# replaced: sr: 3 0 0" in new
    assert "# outside of the bulk unit, not used: pb: Ni_BVH 0 0 -7 dr1 0.1 ! deep" in new
    text = (tmp_path / "b.inp").read_bytes()
    assert b"\r" not in text and text.startswith(b"# 1 \xc5\n") and b"dr1 0.08 # second\n" in text
    for line in ("zr: 1 6", "# replaced: spn: 1", "# replaced: spp: 4 z 1"):
        assert line in text.decode("latin-1").split("\n")
    # everything is in the new files, so nothing is replaced again
    again = find_symmetry(*(InputFile.read(tmp_path / f"b{ending}") for ending in (".inp", ".bul")))
    assert again.replaced == []
    assert [str(file) for file in again.files()] == [str(InputFile.read(tmp_path / f"b{ending}"))
                                                     for ending in (".inp", ".bul")]


CONTROL = """# sums for a square surface with one mirror line
ef=a:ti=(1,0)+(0,1)+(-1,0)+(0,-1):id=1
ef=b:ti=(1.00,0.00)*0.5+(0,1) + 0.5*(-1,0):id=2:wt=1
ef=c:ti=(1,0)+(-1,0)+(0,1)+(0,-1)+(1,1)+(1,-1)+(-1,1)+(-1,-1):id=3
ef=d:ti=(1,0):id=4
ef=e:ti=(1,0)+(1,1):id=5
ef=f:ti=(1,0)-(0,1):id=6
ef=g:ti=(1,0)+(0.4,0):id=7
ef=h:ti=(1,0)(0,1):id=8
ef=i:ti=2*(1,0)+(0,1)+(-1,0)+(0,-1):id=9
"""


def test_control_file(tmp_path, capsys):
    surface = simple([(0.3, 0, 2)])
    result = find_symmetry(*surface)
    assert (result.group, result.domains) == ("pm", 4)
    lines = result.check_control(InputFile(CONTROL))
    for line, wanted in zip(lines, (
        "line 2 (id=1): one complete group",
        "line 3 (id=2): one complete group",  # (0,1) counts twice, because (0,-1) is equal
        "line 4 (id=3): 2 complete groups. Only right if the measured curve is their sum",
        "line 5 (id=4): INCOMPLETE if all kinds of domains have the same area: (1.00,0.00) needs also",
        "line 6 (id=5): MIXES beams which are not equivalent: (1.00,0.00) needs also", "line 7 (id=6): not checked",
        "line 8 (id=7): ERROR, this surface has no beam (0.4,0)", "line 9 (id=8): ERROR, this list cannot be read",
        "line 10 (id=9): INCOMPLETE if all kinds of domains have the same area: (1.00,0.00) needs other weights",
    )):  # fmt: skip
        assert line.startswith(wanted), line
    assert len(lines) == 9
    # with all beams of the higher symmetry equal, one of them is enough
    high = find_symmetry(*simple([(0, 0, 2)]))
    assert [line.split(": ", 1)[1][:6] for line in high.check_control(InputFile(CONTROL))[:5]] == ["one co"] * 2 + [
        "2 comp", "one co", "2 comp"]  # fmt: skip
    # a beam which is not in the result file
    line = high.check_control(InputFile(CONTROL), [(1, 0), (0, 0)])[0]
    assert "crfac leaves out (0.00,1.00), it is not in the result file" in line and line.endswith("one complete group")

    for file, ending in zip(surface, (".inp", ".bul")):
        file.write(tmp_path / f"a{ending}")
    (tmp_path / "a.ctr").write_text(CONTROL)
    names = [str(tmp_path / f"a{ending}") for ending in (".inp", ".bul", ".ctr")]
    assert main(["symmetry", *names[:2], "--control", names[2]]) == 0
    output = capsys.readouterr().out
    assert all(f"\n  {line}\n" in output for line in lines)
    assert (tmp_path / "a.ctr").read_text() == CONTROL


def test_page_of_the_manual(monkeypatch, capsys):
    """The output on the page doc/symmetry.rst is real."""
    page = (ROOT / "doc" / "symmetry.rst").read_text("utf-8")
    blocks = [re.sub("^   ", "", block, flags=re.M).strip("\n") for block in
              re.findall(r"^\.\. code-block:: none\n(?:   :.*\n)?\n((?:   .*\n|\n)+)", page, re.M)]  # fmt: skip
    surface, bulk = (InputFile.read(MODELS / "nio" / f"Ni111_2x2O{ending}") for ending in (".inp", ".bul"))
    assert blocks[0] == str(find_symmetry(surface, bulk))
    surface.move(0, x=0.05)
    assert blocks[1] in str(find_symmetry(surface, bulk))
    assert len(blocks) == 2
    code = re.search(r"^\.\. code-block:: python\n\n((?:   .*\n|\n)+)", page, re.M)[1]
    monkeypatch.chdir(MODELS / "nio")
    exec(re.sub("^   ", "", code, flags=re.M).split("curves =")[0], {})  # nosec B102: our own page
    assert capsys.readouterr().out.strip() == re.search("# (p3m1 .*)", code)[1]


def test_one_file(tmp_path, capsys):
    overlayer, bulk = oxygen_on_ni111()
    (tmp_path / "all.inp").write_text(f"{bulk}{overlayer}")
    assert main(["symmetry", str(tmp_path / "all.inp"), "--write", str(tmp_path / "new")]) == 0
    assert "Plane group p3m1" in capsys.readouterr().out
    assert not (tmp_path / "new.bul").exists()
    new = InputFile.read(tmp_path / "new.inp")
    assert find_symmetry(new).order == 6 and len(new._find("sm")) == 3
