"""Slabs of ASE and files of CLEED. The intensities of the real programs decide what is right."""

import re
import warnings
from pathlib import Path

import cleed
import numpy as np
import pytest

pytest.importorskip("ase")
from ase import Atoms  # noqa: E402
from ase.build import add_adsorbate, bcc110, fcc100, fcc110, fcc111, hcp0001, surface  # noqa: E402
from ase.build import bulk as crystal  # noqa: E402
from ase.build import make_supercell  # noqa: E402
from ase.io import read  # noqa: E402
from cleed import slabs  # noqa: E402
from cleed.__main__ import main  # noqa: E402

ROOT = Path(__file__).parents[2]
NAMES = {"Ni": "Ni_BVH", "Cu": "Cu_BVH", "O": "O_CO_Pendry_cs"}
FAST = {"ei": 100, "ef": 200, "es": 50, "ep": 1e-4, "lm": 6}


@pytest.fixture(autouse=True)
def phase_shifts(monkeypatch):
    monkeypatch.setenv("CLEED_PHASE", str(ROOT / "data" / "phase"))


def numbers(file, key):
    return [float(word) for word in file[key].split()]


def heights(file):
    return sorted(round(atom.z, 3) for atom in file.atoms)


def intensities(slab, **options):
    """Curves of the beam (0,0) and the six next ones, each turned by 60 degrees to the one before."""
    surface_file, bulk = cleed.from_slab(slab, names=NAMES, parameters=FAST, **options)
    curves = cleed.calculate(surface_file, bulk)
    return np.array([curves[beam] for beam in ((0, 0), (1, 0), (0, 1), (-1, 1), (-1, 0), (0, -1), (1, -1))])


def neighbours(solid):
    """Distances of the 30 next atoms of the first atom."""
    big = solid.repeat((7, 7, 7))
    distance = np.linalg.norm(big.positions - big.positions[(7**3 // 2) * len(solid)], axis=1)
    return np.sort(distance)[:31]


def nickel(layers=5, size=(1, 1), oxygen="fcc"):
    slab = fcc111("Ni", (*size, layers), a=3.52, vacuum=10)
    slab.positions[slab.positions[:, 2] > slab.positions[:, 2].max() - 0.1, 2] += 0.05
    if oxygen:
        add_adsorbate(slab, "O", 1.2, oxygen)
    return slab


# ---- the examples, which were written by hand

@pytest.mark.parametrize("name", ["nicu/Ni111_Cu", "nio/Ni111_2x2O"])
def test_example_there_and_back(name, tmp_path):
    folder = ROOT / "examples" / "models"
    overlayer = cleed.InputFile.read(folder / f"{name}.inp")
    bulk = cleed.InputFile.read(folder / f"{name}.bul")
    bulk["ef"] = 90
    slab = cleed.to_slab(overlayer, bulk)
    slab.write(tmp_path / "POSCAR", format="vasp")
    slab = read(tmp_path / "POSCAR")

    atoms = {atom.name[:2].strip("_"): atom.name for atom in overlayer.atoms + bulk.atoms}
    vibrations = {"Ni": "dr3 0.025 0.025 0.025", "O": "dr3 0.061 0.061 0.061", "Cu": "dr3 0.032 0.032 0.032"}
    lines = {key: bulk[key] for key in ("vr", "vi", "ei", "ef", "es", "ep", "lm")}
    new = cleed.from_slab(slab, names=atoms, vibrations=vibrations, parameters=lines)
    assert [numbers(new[1], key) for key in ("m1", "m2")] == [numbers(bulk, key) for key in ("m1", "m2")]
    before, after = cleed.calculate(overlayer, bulk), cleed.calculate(*new)
    assert sorted(before.beams) == sorted(after.beams)
    for beam in before.beams:
        np.testing.assert_allclose(after[beam], before[beam], rtol=1e-3, atol=1e-7)


def test_mixed_site_there_and_back():
    name, vibration = "Cu_BVH*0.3+Ni_BVH*0.7", "dr1 0.05/0.06"
    overlayer, bulk = cleed.from_slab(
        nickel(oxygen=None), names={"Ni": name}, vibrations={"Ni": vibration}, parameters=FAST
    )
    assert {atom.name for atom in overlayer.atoms + bulk.atoms} == {name}
    assert all(line.endswith(vibration) for line in bulk.lines if line.startswith("pb:"))
    with pytest.raises(ValueError, match="is a mixed site. Which element shall it get"):
        cleed.to_slab(overlayer, bulk)
    slab = cleed.to_slab(overlayer, bulk, elements={name: "Ni"})
    assert set(slab.get_chemical_symbols()) == {"Ni"}
    curves = cleed.calculate(overlayer, bulk)
    pure = cleed.calculate(*cleed.from_slab(slab, names={"Ni": "Ni_BVH"}, parameters=FAST))
    assert sorted(curves.beams) == sorted(pure.beams)
    assert not np.allclose(curves[(1, 0)], pure[(1, 0)], rtol=1e-3)


# ---- the same crystal, described in different ways

@pytest.fixture(scope="module")
def reference():
    with pytest.MonkeyPatch.context() as patch:
        patch.setenv("CLEED_PHASE", str(ROOT / "data" / "phase"))
        return intensities(nickel())


def test_number_of_layers_does_not_matter(reference):
    np.testing.assert_allclose(intensities(nickel(layers=8)), reference, rtol=1e-3)


def test_cell_of_the_slab_does_not_matter(reference):
    """An oxygen atom in each unit cell: a 2x2 cell with four of them is the same crystal."""
    slab = nickel().repeat((2, 2, 1))
    assert numbers(cleed.from_slab(slab)[1], "m1") == [2, 0]
    np.testing.assert_allclose(intensities(slab), reference, rtol=1e-3)


def test_orientation_does_not_matter(reference):
    slab = nickel()
    slab.rotate(37, (1, 2, 3), rotate_cell=True)
    np.testing.assert_allclose(intensities(slab), reference, rtol=1e-3)


def test_place_in_the_cell_does_not_matter(reference):
    slab = nickel()
    slab.pbc = True
    slab.cell[2] += slab.cell[0] * 0.3  # the third vector need not be vertical
    slab.translate((0.4, 0.3, 14.0))
    slab.wrap()
    assert np.ptp(slab.positions[:, 2]) > 15  # in two parts
    np.testing.assert_allclose(intensities(slab), reference, rtol=1e-3)


def test_no_mirror_image(reference):
    """With b before a the vacuum is on the other side of a x b. A mirror image would exchange beams."""
    slab = nickel()
    slab.set_cell(slab.cell[[1, 0, 2]])
    a, b = (np.array(numbers(cleed.from_slab(slab)[1], key)[:2]) for key in ("a1", "a2"))
    assert a[0] * b[1] - a[1] * b[0] > 0
    # the first vector is turned by 60 degrees, and the indices with it
    np.testing.assert_allclose(intensities(slab), reference[[0, 2, 3, 4, 5, 6, 1]], rtol=1e-3)
    assert abs(reference[1] / reference[2] - 1).max() > 0.01  # (1,0) and (0,1) are different


@pytest.mark.parametrize("cell", [(1, 0), (1, 1), (0, 1), (2, 1), (-1, 1), (-3, 1)])
@pytest.mark.parametrize("size", [1, 2])
def test_indices_belong_to_the_written_vectors(cell, size):
    """CLEED chooses other vectors if the angle is less than 90 degrees. Then its indices would be wrong."""
    slab = make_supercell(nickel(size=(size, size), oxygen=None), [[*cell, 0], [-cell[1], cell[0] or 1, 0], [0, 0, 1]])
    bulk = cleed.from_slab(slab)[1]
    a = np.array([numbers(bulk, key)[:2] for key in ("a1", "a2")])
    assert np.linalg.det(a) > 0 >= a[0] @ a[1]


def test_first_vector_is_the_azimuth():
    """The sign of the second vector must not turn the crystal below the electron beam."""
    curves = []
    for sign in (1, -1):
        slab = nickel()
        slab.positions[-1] += (0.4, 0.7, 0)
        slab.cell[1] *= sign
        files = cleed.from_slab(slab, names=NAMES, parameters={**FAST, "it": 20, "ip": 0})
        assert numbers(files[1], "a1")[1] == 0 < numbers(files[1], "a1")[0]
        curves.append(cleed.calculate(*files)[0, 0])
    np.testing.assert_allclose(*curves, rtol=1e-3)


def test_potential_which_depends_on_the_energy():
    curves = []
    for potential in ("rundgren -9.5 0 -90 30", -7.5, -9.5):  # the first one is -7.5 eV at 114 eV
        files = cleed.from_slab(nickel(), names=NAMES, parameters={**FAST, "ei": 114, "ef": 114, "vr": potential})
        assert files[1]["vr"] == str(potential)
        curves.append(cleed.calculate(*files).intensity)
    np.testing.assert_array_equal(curves[0], curves[1])
    assert abs(curves[0] / curves[2] - 1).max() > 0.01


def test_hollow_sites_are_different(reference):
    assert abs(intensities(nickel(oxygen="hcp")) / reference - 1).max() > 0.1


# ---- the bulk unit

NIO, ZNO = crystal("NiO", "rocksalt", a=4.18, cubic=True), crystal("ZnO", "wurtzite", a=3.25, c=5.2)
SI, RU = crystal("Si", "diamond", a=5.43, cubic=True), crystal("Ru", "hcp", a=2.7, c=4.28)
NI, FE = crystal("Ni", "fcc", a=3.52), crystal("Fe", "bcc", a=2.87)


@pytest.mark.parametrize(
    "slab, height, atoms, solid",
    [
        (fcc111("Ni", (1, 1, 4), a=3.52), 3.52 / 3**0.5, 1, NI),
        (fcc100("Ni", (1, 1, 4), a=3.52), 3.52 / 2, 1, NI),
        (fcc110("Ni", (1, 1, 4), a=3.52), 3.52 / 8**0.5, 1, NI),
        (bcc110("Fe", (1, 1, 4), a=2.87), 2.87 / 2**0.5, 1, FE),
        (hcp0001("Ru", (1, 1, 6), a=2.7, c=4.28), 4.28, 2, RU),
        (surface(NIO, (1, 0, 0), 4), 2.09, 2, NIO),
        (surface(NIO, (1, 1, 1), 4), 4.18 / 3**0.5, 2, NIO),
        (surface(ZNO, (0, 0, 1), 4), 5.2, 4, ZNO),
        (surface(SI, (1, 0, 0), 3), 5.43 / 2, 2, SI),
    ],
    ids=["fcc111", "fcc100", "fcc110", "bcc110", "hcp0001", "NiO100", "NiO111", "ZnO", "Si100"],
)
def test_bulk_unit(slab, height, atoms, solid):
    slab.center(vacuum=10, axis=2)
    _, bulk = cleed.from_slab(slab)
    a = np.array([numbers(bulk, key) for key in ("a1", "a2", "a3")])
    assert a[2, 2] == pytest.approx(-height, abs=1e-5)
    assert len(bulk.atoms) == atoms
    volume = solid.get_volume() / len(solid) * atoms
    assert abs(np.linalg.det(a)) == pytest.approx(volume, rel=1e-4)
    # the bulk alone, without vacuum, has the distances of the crystal
    unit = Atoms([atom.name for atom in bulk.atoms], [(atom.x, atom.y, atom.z) for atom in bulk.atoms], cell=a, pbc=True)
    np.testing.assert_allclose(neighbours(unit), neighbours(solid), atol=1e-4)


def test_termination_of_the_surface():
    """The same atom is on top as in the slab, also if the surface is not relaxed."""
    slab = surface(crystal("ZnO", "wurtzite", a=3.25, c=5.2), (0, 0, 1), 4, vacuum=10)
    top = slab.symbols[slab.positions[:, 2].argmax()]
    overlayer, _ = cleed.from_slab(slab)
    assert max(overlayer.atoms, key=lambda atom: atom.z).name == top


def test_small_differences_are_not_lost():
    """A layer which is 0.003 angstrom off must stay in the overlayer: it changes the intensities by percents."""
    slab = fcc111("Ni", (1, 1, 6), a=3.52, vacuum=10)
    slab.positions[5, 2] -= 0.003
    assert len(cleed.from_slab(slab)[0].atoms) == 1
    assert len(cleed.from_slab(slab, tolerance=0.01)[0].atoms) == 1  # one more unit, because all is bulk
    assert heights(cleed.from_slab(slab)[0]) != heights(cleed.from_slab(slab, tolerance=0.01)[0])


def test_relaxed_layers_are_not_bulk():
    slab = fcc111("Ni", (1, 1, 6), a=3.52, vacuum=10)
    slab.positions[4:, 2] += [0.03, -0.02]
    overlayer, bulk = cleed.from_slab(slab)
    step = 3.52 / 3**0.5
    assert heights(overlayer) == [round(step + 0.03, 3), round(2 * step - 0.02, 3)]
    assert numbers(bulk, "a3")[2] == pytest.approx(-step, abs=1e-5)


def test_two_layers_moved_together_are_not_a_larger_unit():
    slab = fcc111("Ni", (1, 1, 4), a=3.52, vacuum=10)
    slab.positions[2:, 2] += 0.1
    with pytest.warns(UserWarning, match="moved by 0.100 angstrom"):
        bulk = cleed.from_slab(slab)[1]
    assert numbers(bulk, "a3")[2] == pytest.approx(-3.52 / 3**0.5, abs=1e-5)


def test_one_fixed_unit_needs_its_vector():
    slab = hcp0001("Ru", (1, 1, 5), a=2.7, c=4.28, vacuum=10)
    slab.positions[2:, 2] += [0.02, 0.05, -0.08]
    with pytest.raises(ValueError, match="repeat"):
        cleed.from_slab(slab)
    for repeat in (4.28, (0, 0, 4.28), (0, 0, -4.28)):
        overlayer, bulk = cleed.from_slab(slab, repeat=repeat)
        assert numbers(bulk, "a3") == [0, 0, -4.28]
        assert heights(overlayer) == [2.16, 4.33, 6.34]
    for wrong in (2.14, (0, 0, 2.14), 6.4, (0.7, 0, 4.28), 0, -np.inf, (1, 2), (1, 0, 0)):
        with pytest.raises(ValueError, match="repeat"):
            cleed.from_slab(slab, repeat=wrong)


@pytest.mark.parametrize("repeat", [4.28, (0, 0, 4.28)])
@pytest.mark.parametrize("moves", [(-0.02, -0.05, -0.08), (-0.02, 0.05, 0.08), (0, -0.3, 0), (0.3, 0.25, 0.3)])
def test_layers_may_move_down(repeat, moves):
    """A layer below its place in the crystal is still the first one of the next unit."""
    slab = hcp0001("Ru", (1, 1, 5), a=2.7, c=4.28, vacuum=10)
    slab.positions[2:, 2] += moves
    overlayer, bulk = cleed.from_slab(slab, repeat=repeat)
    fixed = 3 if moves[0] == 0 else 2
    assert [round(atom.z, 3) for atom in bulk.atoms] == [0, -2.14]
    assert heights(overlayer) == [round(2.14 * (i - fixed + 1) + moves[i - 2], 3) for i in range(fixed, 5)]


def test_slab_which_is_relaxed_on_both_sides():
    slab = fcc111("Ni", (1, 1, 7), a=3.52, vacuum=10)
    assert_no_warning(slab)
    slab.positions[0, 2] += 0.04
    slab.positions[-1, 2] -= 0.04
    with pytest.warns(UserWarning, match="lower side of the slab was relaxed"):
        cleed.from_slab(slab)
    slab.positions[1, 2] -= 0.01  # now the first two layers are nearer than all others
    with pytest.warns(UserWarning, match="a3 is only"):
        cleed.from_slab(slab)


@pytest.mark.parametrize("cut", range(4))
def test_long_period(cut):
    """The lowest layers of SiC-4H can look like cubic SiC, but the crystal has four double layers."""
    shift = [(0, 0), (1 / 3, 2 / 3), (2 / 3, 1 / 3), (1 / 3, 2 / 3)]
    places = [(*place, (i + z) / 4) for i, place in enumerate(shift) for z in (0, 0.75)]
    unit = Atoms("SiCSiCSiCSiC", scaled_positions=places, cell=crystal("X", "hcp", a=3.08, c=10.08).cell, pbc=True)
    slab = unit.repeat((1, 1, 3))
    slab = slab[2 * cut :]
    slab.center(vacuum=10, axis=2)
    assert_no_warning(slab)
    bulk = cleed.from_slab(slab)[1]
    assert numbers(bulk, "a3") == [0, 0, -10.08] and len(bulk.atoms) == 8
    if cut % 2 == 0:  # less than two units: three double layers are still like cubic SiC
        with pytest.warns(UserWarning, match="only the lowest . layers repeat"):
            cleed.from_slab(slab[:14])
    else:
        with pytest.raises(ValueError, match="bulk is not clear"):
            cleed.from_slab(slab[:12])


def assert_no_warning(slab, cell=None):
    if cell:
        slab.set_cell([*slab.cell[:2], cell])
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        cleed.from_slab(slab)


def test_height_must_agree_with_the_fixed_layers():
    slab = hcp0001("Ru", (1, 1, 5), a=2.7, c=4.32, vacuum=10)
    with pytest.raises(ValueError, match="after 4.3200 angstrom, not after 4.28"):
        cleed.from_slab(slab, repeat=4.28)


def test_layers_moved_sideways_need_a_vector():
    """One fixed layer, all others moved parallel to the surface: the height is not enough."""
    slab = fcc111("Ni", (1, 1, 5), a=3.52, vacuum=10)
    vector = slab.positions[1] - slab.positions[0]
    right = cleed.from_slab(slab, repeat=vector[2])[1]["a3"]
    slab.positions[1:, 0] += 0.2
    with pytest.raises(ValueError, match="parallel to the surface"):
        cleed.from_slab(slab, repeat=vector[2])
    slab.rotate(37, (1, 2, 3), rotate_cell=True)  # the vector turns with the slab
    turned = Atoms("H", positions=[vector])
    turned.rotate(37, (1, 2, 3))
    overlayer, bulk = cleed.from_slab(slab, repeat=turned.positions[0])
    np.testing.assert_allclose(numbers(bulk, "a3"), [float(word) for word in right.split()], atol=2e-6)
    assert len(overlayer.atoms) == 4


def assert_same_atoms(slab, overlayer, bulk):
    """Build the crystal from the files, without to_slab, and look for each atom of the slab. No mirror image."""
    a = np.array([numbers(bulk, key) for key in ("a1", "a2", "a3")])
    matrix = np.array([numbers(bulk, "m1"), numbers(bulk, "m2")])
    names = [atom.name for atom in overlayer.atoms]
    places = [(atom.x, atom.y, atom.z) for atom in overlayer.atoms]
    size = int(abs(matrix).sum()) + 1
    grid = np.array([(i, j) for i in range(-size, size) for j in range(-size, size)])
    inside = grid @ np.linalg.inv(matrix)
    grid = grid[((inside > -1e-6) & (inside < 1 - 1e-6)).all(axis=1)]
    assert len(grid) == round(np.linalg.det(matrix))
    top = max(atom.z for atom in overlayer.atoms)
    for unit in range(int((np.ptp(slab.positions @ slab.cell.reciprocal()[2] / np.linalg.norm(slab.cell.reciprocal()[2])) + 1) / -a[2, 2]) + 2):
        for atom in bulk.atoms:
            names += [atom.name] * len(grid)
            places += list(np.array([atom.x, atom.y, atom.z]) + grid @ a[:2] + unit * a[2])
    names, places = np.array(names), np.array(places)

    slab = slab.copy()
    normal = np.cross(slab.cell[0], slab.cell[1])
    slab.rotate(normal * np.sign(normal @ slab.cell[2]), "z", rotate_cell=True)
    slab.rotate(-np.degrees(np.arctan2(slab.cell[0, 1], slab.cell[0, 0])), "z", rotate_cell=True)
    lattice = (matrix @ a[:2])[:, :2]
    same = slab.cell[:2, :2] @ np.linalg.inv(lattice)
    np.testing.assert_allclose(same, np.rint(same), atol=1e-3)
    assert abs(np.linalg.det(same)) == pytest.approx(1, abs=1e-3)

    highest = slab.positions[:, 2].argmax()
    for start in np.flatnonzero((names == slab.symbols[highest]) & (abs(places[:, 2] - top) < 1e-3)):
        difference = places[None] - (slab.positions - slab.positions[highest] + places[start])[:, None]
        steps = difference[..., :2] @ np.linalg.inv(lattice)
        difference[..., :2] = (steps - np.rint(steps)) @ lattice
        found = (np.linalg.norm(difference, axis=2) < 3e-3) & (names == np.array(slab.get_chemical_symbols())[:, None])
        if (found.sum(axis=1) == 1).all() and (found.sum(axis=0) <= 1).all():
            deep = places[:, 2] - top > slab.positions[:, 2].min() - slab.positions[highest, 2] - 1e-2
            assert np.count_nonzero(deep) == len(slab)  # no atom too much
            return
    raise AssertionError("the atoms are not those of the slab")


@pytest.mark.parametrize("fault", ["none", "vacancy", "lower vacancy", "one atom moved", "atom in a layer", "other element"])
def test_every_atom_is_in_the_result(fault):
    """Incomplete or changed layers must not become a part of the endless bulk."""
    slab = fcc111("Ni", (2, 2, 7), a=3.52, vacuum=10)
    if fault == "vacancy":
        del slab[-1]
    elif fault == "lower vacancy":
        del slab[-6]
    elif fault == "one atom moved":
        slab.positions[-5, 2] += 0.02
        slab.positions[-4:, 2] += 0.03
    elif fault == "atom in a layer":
        slab += Atoms("H", positions=[slab.positions[-5] + (1.2, 0.3, 0)])
    elif fault == "other element":
        slab.symbols[-6] = "Cu"
    overlayer, bulk = cleed.from_slab(slab)
    assert len(bulk.atoms) == 1
    assert_same_atoms(slab, overlayer, bulk)


def test_missing_row():
    slab = fcc110("Au", (1, 2, 7), a=4.08, vacuum=10)
    del slab[12]
    overlayer, bulk = cleed.from_slab(slab)
    assert abs(np.linalg.det([numbers(bulk, "m1"), numbers(bulk, "m2")])) == pytest.approx(2)
    assert (len(bulk.atoms), len(overlayer.atoms)) == (1, 1)
    assert_same_atoms(slab, overlayer, bulk)


def test_crystal_without_symmetry():
    """A mirror image, exchanged vectors or a wrong direction of a3 would be visible here."""
    solid = Atoms("NiCuO", positions=[(0, 0, 0), (1.1, 0.4, 1.0), (0.5, 1.9, 2.1)],
                  cell=[(3.1, 0, 0), (-0.7, 3.6, 0), (0.6, 1.1, 3.3)], pbc=True)
    slab = make_supercell(solid, [[2, 1, 0], [-1, 2, 0], [0, 0, 4]])
    slab.set_cell([*slab.cell[:2], (0, 0, 40)])
    slab.positions[slab.positions[:, 2].argsort()[-4:], :] += [(0.1, 0.05, 0.02), (0, 0.1, 0.1), (0.07, 0, 0), (0, 0, 0.1)]
    slab.rotate(37, (1, 2, 3), rotate_cell=True)
    overlayer, bulk = cleed.from_slab(slab, tolerance=0.001)
    assert len(bulk.atoms) == 3
    assert_same_atoms(slab, overlayer, bulk)
    again = cleed.to_slab(overlayer, bulk, units=5)
    lowest = again[again.positions[:, 2] > np.ptp(again.positions[:, 2]) - np.ptp((slab.positions @ slab.cell[2]) / 40) - 0.01]
    assert_same_atoms(lowest, overlayer, bulk)
    new = cleed.from_slab(again, tolerance=0.001)
    assert [numbers(new[1], key) for key in ("m1", "m2")] == [numbers(bulk, key) for key in ("m1", "m2")]
    assert_same_atoms(lowest, *new)


def test_double_layers_stay_together():
    """CLEED needs atoms with nearly the same height in one file, the intensities were wrong by 40 % for ZnO."""
    zinc_oxide = surface(crystal("ZnO", "wurtzite", a=3.25, c=5.2), (0, 0, 1), 4, vacuum=10)
    zinc_oxide = zinc_oxide[zinc_oxide.positions[:, 2].argsort()]
    for first in range(4):
        for moved in range(4):
            slab = zinc_oxide[first:]
            slab.positions[len(slab) - moved :, 2] -= 0.03 * np.arange(moved) + 0.004
            overlayer, bulk = cleed.from_slab(slab)
            assert min(atom.z for atom in overlayer.atoms) > 0.8
            assert -max(atom.z for atom in bulk.atoms) == 0
            assert numbers(bulk, "a3")[2] == pytest.approx(-5.2, abs=1e-5) and len(bulk.atoms) == 4
            assert_same_atoms(slab, overlayer, bulk)


@pytest.mark.parametrize("first", range(4))
def test_only_one_fixed_unit_with_double_layers(first):
    """The bulk unit of the result can begin below the lowest atom of the slab."""
    slab = surface(crystal("ZnO", "wurtzite", a=3.25, c=5.2), (0, 0, 1), 3, vacuum=10)
    slab = slab[slab.positions[:, 2].argsort()][first:]
    slab.positions[4:, 2] += 0.04
    overlayer, bulk = cleed.from_slab(slab, repeat=(0, 0, 5.2))
    assert min(atom.z for atom in overlayer.atoms) > 0.8
    assert numbers(bulk, "a3") == [0, 0, -5.2] and len(bulk.atoms) == 4
    assert_same_atoms(slab, overlayer, bulk)


def test_adsorbate_near_the_highest_bulk_layer():
    slab = fcc111("Ni", (2, 2, 6), a=3.52, vacuum=10)
    add_adsorbate(slab, "O", 0.4, "fcc")
    overlayer, bulk = cleed.from_slab(slab)
    assert [atom.name for atom in overlayer.atoms] == ["O"] + ["Ni"] * 4
    assert_same_atoms(slab, overlayer, bulk)
    # only two layers, but the user knows the crystal
    slab = slab[-9:]
    overlayer, bulk = cleed.from_slab(slab, repeat=slab.positions[4] - slab.positions[0])
    assert [atom.name for atom in overlayer.atoms] == ["O"] + ["Ni"] * 4
    assert_same_atoms(slab, overlayer, bulk)


@pytest.mark.parametrize("move", [0, 0.3])
def test_layer_between_the_bulk_layers(move):
    """Oxygen 1 angstrom above a layer: this layer and everything above it belong to the overlayer."""
    slab = fcc111("Ni", (1, 1, 6), a=3.52, vacuum=10)
    slab += Atoms("O", positions=[slab.positions[3] + (0, 0, 1.0)])
    slab.positions[4:6, 2] += move
    overlayer, bulk = cleed.from_slab(slab)
    assert [atom.name for atom in overlayer.atoms] == ["Ni", "Ni", "O", "Ni"]
    assert [atom.name for atom in bulk.atoms] == ["Ni"]
    assert_same_atoms(slab, overlayer, bulk)


@pytest.mark.parametrize("height, count", [(1.45, 2), (1.55, 1)])
def test_border_is_in_a_wide_gap(height, count):
    """Layers which are nearer than 1.5 angstrom are in the same file, because CLEED treats them together."""
    slab = fcc111("Ni", (1, 1, 6), a=3.52, vacuum=10)
    add_adsorbate(slab, "O", height, "fcc")
    overlayer, bulk = cleed.from_slab(slab)
    assert len(overlayer.atoms) == count
    assert_same_atoms(slab, overlayer, bulk)


def test_limits_are_those_of_the_programs():
    """A gap which is wide enough here must be wide enough for the programs, too: rounded numbers must not matter."""
    header = (ROOT / "src" / "include" / "leed_def.h").read_text("latin-1")
    value = {name: float(re.search(rf"#define\s+{name}\s+([\d.e-]+)", header)[1])
             for name in ("BOHR", "MIN_DIST", "LAYER_DIST", "GEO_TOLERANCE")}
    for limit, name in ((slabs._LAYER, "MIN_DIST"), (slabs._WIDE, "LAYER_DIST")):
        smallest = (value[name] - value["GEO_TOLERANCE"]) * value["BOHR"]
        assert smallest < limit <= value[name] * value["BOHR"]


@pytest.mark.parametrize("narrow, wide, border", [(1.40, 1.55, 1.55), (1.40, 1.502, 1.502), (1.30, 1.45, 1.40), (1.40, 1.30, 1.40)])
def test_border_with_two_different_gaps(narrow, wide, border):
    """The border is in a gap of more than 1.5 angstrom, or in one of at least 90 % of the largest one."""
    z = np.cumsum([0] + [narrow, wide] * 4)[:-1]
    atoms = [(1.25 * (i % 2), 1.25 * (i % 2), height) for i, height in enumerate(z)]
    slab = Atoms(["Ni", "Cu"] * 4 + ["O"], [*atoms, (0, 0, z[-1] + 1.40)], cell=(2.5, 2.5, 30), pbc=True)
    overlayer, bulk = cleed.from_slab(slab, repeat=(0, 0, narrow + wide))
    assert min(heights(overlayer)) == pytest.approx(border, abs=1e-6)
    assert_same_atoms(slab, overlayer, bulk)


def test_smallest_gap():
    """The programs calculate a crystal with equal gaps of 0.794 angstrom, but none with 0.79 angstrom."""
    for gap, possible in ((0.794, True), (0.79, False)):
        slab = Atoms("Ni8", [(1.7 * (i % 2), 1.7 * (i % 2), gap * i) for i in range(8)], cell=(3.4, 3.4, 20), pbc=True)
        if possible:
            surface_file, bulk = cleed.from_slab(slab, names=NAMES, parameters=FAST)
            with pytest.warns(cleed.CleedWarning, match="largest distance between the bulk layers is only 0.79 A"):
                cleed.calculate(surface_file, bulk)
        else:
            with pytest.raises(ValueError, match="needs a gap of 0.79 angstrom"):
                cleed.from_slab(slab)


def test_border_without_a_wide_gap():
    """All layers of Ni(110) have a distance of 1.24 angstrom. The border is above the bulk, not near the oxygen."""
    slab = fcc110("Ni", (1, 1, 8), a=3.52, vacuum=10)
    add_adsorbate(slab, "O", 0.9, "hollow")
    overlayer, bulk = cleed.from_slab(slab)
    assert [atom.name for atom in overlayer.atoms] == ["O", "Ni"]
    assert_same_atoms(slab, overlayer, bulk)


def test_graphite():
    """Half of the atoms of each layer are above atoms of the layer below."""
    layers = [(0, 0, 0.25), (1 / 3, 2 / 3, 0.25), (0, 0, 0.75), (2 / 3, 1 / 3, 0.75)]
    unit = Atoms("C4", scaled_positions=layers, cell=crystal("X", "hcp", a=2.464, c=6.711).cell, pbc=True)
    slab = unit.repeat((1, 1, 3))
    slab.center(vacuum=10, axis=2)
    assert_no_warning(slab)
    overlayer, bulk = cleed.from_slab(slab)
    assert numbers(bulk, "a3") == pytest.approx([0, 0, -6.711]) and len(bulk.atoms) == 4
    assert_same_atoms(slab, overlayer, bulk)
    for repeat in (3.3555, slab.positions[2] - slab.positions[0]):
        with pytest.raises(ValueError, match="does not repeat"):
            cleed.from_slab(slab, repeat=repeat)
    # two layers which are equal only by chance, and the next one is nearer than 0.8 angstrom
    slab = surface(unit, (0, 1, 1), 3, vacuum=10)
    lowest = slab.positions[:, 2].argmin()
    del slab[lowest]
    with pytest.raises(ValueError, match="cannot calculate"):
        cleed.from_slab(slab)


def test_one_other_atom_above_the_fixed_layers():
    slab = fcc111("Ni", (2, 2, 5), a=3.52, vacuum=10)
    slab.symbols[8] = "Cu"
    slab.positions[8:, 2] += 0.05
    with pytest.warns(UserWarning, match="lowest two units"):
        overlayer, bulk = cleed.from_slab(slab)
    assert_same_atoms(slab, overlayer, bulk)


def test_atom_of_the_unit_above_the_next_one():
    """The layers above the only fixed unit are so much lower that the sequence of the atoms is another one."""
    slab = Atoms("NiO", positions=[(0, 0, 0), (1.5, 1.5, 2.7)], cell=(3, 3, 3), pbc=True).repeat((1, 1, 4))
    slab.positions[2:, 2] -= 0.5
    slab.center(vacuum=10, axis=2)
    with pytest.raises(ValueError, match="does not repeat"):
        cleed.from_slab(slab, repeat=(0, 0, 3))


def test_ordered_alloy():
    """The two atoms of copper in one layer are not equivalent for the atom of gold."""
    unit = Atoms("AuCu3", scaled_positions=[(0, 0, 0), (0, 0.5, 0.5), (0.5, 0, 0.5), (0.5, 0.5, 0)], cell=[3.75] * 3, pbc=True)
    slab = unit.repeat((1, 1, 4))
    slab = slab[slab.positions[:, 2].argsort()]
    for first in (0, 2):
        part = slab[first:]
        part.center(vacuum=10, axis=2)
        overlayer, bulk = cleed.from_slab(part)
        assert sorted(atom.name for atom in bulk.atoms) == ["Au", "Cu", "Cu", "Cu"]
        assert (numbers(bulk, "m1"), numbers(bulk, "m2")) == ([1, 0], [0, 1])
        assert_same_atoms(part, overlayer, bulk)


def test_rounded_positions():
    """All layers are used for a3, not only the lowest two."""
    slab = fcc111("Ni", (1, 1, 7), a=3.52, vacuum=10)
    slab.positions -= slab.positions[0]
    slab.positions = slab.positions.round(3)
    assert numbers(cleed.from_slab(slab)[1], "a3")[2] == pytest.approx(-3.52 / 3**0.5, abs=1e-4)


@pytest.mark.parametrize("shear", [-2e-5, 2e-5, -2e-4, 2e-4, -0.02, 0.02])
def test_angle_near_90_degrees(shear):
    """The lattice must stay as it is, and CLEED must not change the names of the beams."""
    slab = fcc100("Ni", (1, 1, 5), a=3.52, vacuum=10)
    cell = slab.cell.copy()
    cell[1, 0] = shear
    slab.set_cell(cell, scale_atoms=True)
    overlayer, bulk = cleed.from_slab(slab)
    assert_same_atoms(slab, overlayer, bulk)
    a1, a2 = (np.array(numbers(bulk, key)) for key in ("a1", "a2"))
    assert a1 @ a2 < 1e-3 * np.linalg.norm(a1) * np.linalg.norm(a2)
    if abs(shear) < 1e-3:
        np.testing.assert_allclose([a1, a2], np.array(slab.cell)[:2], atol=1e-6)


def test_names_of_the_beams_for_a_turned_cell():
    """The same surface in a larger cell: a1 is not along x. Compare the beams with the same wave vectors."""
    slab = fcc100("Ni", (1, 1, 5), a=3.52, vacuum=10)
    slab.positions[-1] += (0.04, 0.07, 0.1)
    slab += Atoms("O", positions=[slab.positions[-1] + (0.5, 0.8, 1.2)])
    large = make_supercell(slab, [[2, 1, 0], [1, 2, 0], [0, 0, 1]])
    curves = []
    for one in (slab, large):
        overlayer, bulk = cleed.from_slab(one, names={"Ni": "Ni_BVH", "O": "O_CO_Pendry_cs"},
                                          parameters={"ei": 100, "ef": 104, "lm": 5})
        result = cleed.calculate(overlayer, bulk)
        # from the coordinates of the files to those of the slab
        angle = np.arctan2(one.cell[0, 1], one.cell[0, 0])
        turn = np.array([[np.cos(angle), np.sin(angle)], [-np.sin(angle), np.cos(angle)]])
        reciprocal = np.linalg.inv(np.array([numbers(bulk, "a1")[:2], numbers(bulk, "a2")[:2]]) @ turn).T
        curves.append({tuple((np.array(beam) @ reciprocal).round(2) + 0.0): result[beam] for beam in result.beams})
    assert len(curves[0]) > 8
    for beam, intensity in curves[0].items():
        np.testing.assert_allclose(curves[1][beam], intensity, atol=1e-4)


def test_atom_at_both_borders_of_the_cell():
    slab = fcc100("Ni", (1, 1, 5), a=3.52, vacuum=10)
    slab += Atoms("Ni5", positions=slab.positions + slab.cell[0])
    with pytest.raises(ValueError, match="at the same place.*only once"):
        cleed.from_slab(slab)


def test_atoms_outside_of_an_oblique_cell():
    slab = fcc111("Ni", (1, 1, 6), a=3.52, vacuum=10)
    expected = cleed.from_slab(slab)
    slab.pbc = True
    slab.cell[2] += (0.7, 0.4, 0)
    slab.positions += np.arange(-2, 4)[:, None] * slab.cell[2]
    assert [str(file) for file in cleed.from_slab(slab)] == [str(file) for file in expected]


def test_corundum():
    """The lowest two layers of aluminium are not a crystal of aluminium."""
    height, x = 0.3522, 0.3063
    metal = [(0, 0, z) for z in (height, 0.5 - height, -height, 0.5 + height)]
    oxygen = [(x, 0, 0.25), (0, x, 0.25), (-x, -x, 0.25), (-x, 0, 0.75), (0, -x, 0.75), (x, x, 0.75)]
    places = [np.array(place) + shift for place in metal + oxygen
              for shift in ((0, 0, 0), (2 / 3, 1 / 3, 1 / 3), (1 / 3, 2 / 3, 2 / 3))]
    symbols = ["Al"] * 12 + ["O"] * 18
    unit = Atoms(symbols, scaled_positions=places, cell=crystal("X", "hcp", a=4.7589, c=12.991).cell, pbc=True)
    unit.wrap()
    slab = unit.repeat((1, 1, 2))
    slab = slab[slab.positions[:, 2].argsort()]
    planes = np.flatnonzero(np.diff(slab.positions[:, 2], prepend=-1) > 0.01)
    assert len(planes) == 36
    for first in planes[:6]:
        part = slab[first:]
        part.center(vacuum=10, axis=2)
        overlayer, bulk = cleed.from_slab(part)
        assert sorted(atom.name for atom in bulk.atoms) == ["Al"] * 4 + ["O"] * 6
        assert numbers(bulk, "a3")[2] == pytest.approx(-12.991 / 3, abs=1e-4)
        assert_same_atoms(part, overlayer, bulk)


def test_stacking_must_be_clear():
    """Two layers which are moved together look like a crystal with a double unit."""
    moved = fcc100("Ni", (1, 1, 4), a=3.52, vacuum=10)
    moved.positions[2:, 0] += 0.7
    fault = fcc111("Ni", (1, 1, 4), a=3.52, vacuum=10)
    fault.positions[2:, :2] = fault.positions[:2, :2]
    short = fcc111("Ni", (1, 1, 2), a=3.52, vacuum=10)
    add_adsorbate(short, "O", 1.2, "fcc")
    for slab in (moved, fault, short):
        with pytest.raises(ValueError, match="bulk is not clear"):
            cleed.from_slab(slab)
        vector = slab.positions[1] - slab.positions[0]
        assert numbers(cleed.from_slab(slab, repeat=vector)[1], "a3")[2] == pytest.approx(-vector[2], abs=1e-5)


@pytest.mark.parametrize("size", [(1, 1), (2, 1)])
def test_oblique_cells(size):
    """The same crystal, described with a very oblique cell."""
    slab = surface(crystal("Ni", cubic=True), (3, 1, 1), 5, vacuum=10).repeat((*size, 1))
    for skew in (0, 3, -7, 20):
        other = slab.copy()
        other.set_cell([slab.cell[0], slab.cell[1] + skew * slab.cell[0], slab.cell[2]])
        overlayer, bulk = cleed.from_slab(other)
        assert len(bulk.atoms) == 1
        assert numbers(bulk, "a3") == pytest.approx(numbers(cleed.from_slab(slab)[1], "a3"), abs=2e-6)
        assert_same_atoms(slab, overlayer, bulk)


def graphite_with_lithium(units):
    """Four layers of carbon, stacked ABAB, for one layer of lithium."""
    layers = [[(0, 0, i / 4), ((1 + i % 2) / 3, (2 - i % 2) / 3, i / 4)] for i in range(4)]
    unit = Atoms("C8", scaled_positions=sum(layers, []), cell=crystal("X", "hcp", a=2.464, c=13.55).cell, pbc=True)
    unit.positions[:, 2] *= 3.35 * 4 / 13.55
    unit = make_supercell(unit, [[2, 1, 0], [-1, 1, 0], [0, 0, 1]])
    unit += Atoms("Li", positions=[(0, 0, 11.8)])
    slab = unit.repeat((1, 1, units))
    slab.center(vacuum=10, axis=2)
    return slab


def test_layer_which_interrupts_a_short_period():
    slab = graphite_with_lithium(3)
    assert_no_warning(slab)
    overlayer, bulk = cleed.from_slab(slab)
    assert numbers(bulk, "a3")[2] == pytest.approx(-13.55, abs=1e-5)
    assert sorted(atom.name for atom in bulk.atoms) == ["C"] * 24 + ["Li"]
    assert_same_atoms(slab, overlayer, bulk)


def test_layer_which_interrupts_only_two_units():
    """Nothing shows here that the layer of lithium belongs to the crystal."""
    slab = graphite_with_lithium(2)
    with pytest.warns(UserWarning, match="lowest two units.*or there are other atoms"):
        cleed.from_slab(slab)


@pytest.mark.parametrize("moved, possible", [(0.05, True), (0.12, False)])
def test_atom_of_the_second_unit_below_the_first_one(moved, possible):
    """BaTiO3(001) with one fixed unit. Barium of the second unit must not be a part of the first one."""
    heights = [("Ba", 0, 0, 0), ("Ti", 0.5, 0.5, 0.5215), ("O", 0.5, 0.5, -0.0244)]
    heights += [("O", 0.5, 0, 0.4878), ("O", 0, 0.5, 0.4878)]
    symbols, *places = zip(*heights)
    slab = Atoms(symbols, scaled_positions=np.transpose(places), cell=[3.992, 3.992, 4.036], pbc=True).repeat((1, 1, 3))
    slab.center(vacuum=10, axis=2)
    slab.positions[5, 2] -= moved
    if possible:
        overlayer, bulk = cleed.from_slab(slab, repeat=(0, 0, 4.036))
        assert sorted(atom.name for atom in bulk.atoms) == ["Ba", "O", "O", "O", "Ti"]
        assert len(overlayer.atoms) == 10
    else:
        with pytest.raises(ValueError, match="atoms of the second unit are lower"):
            cleed.from_slab(slab, repeat=(0, 0, 4.036))


def test_adsorbate_between_the_layers():
    slab = fcc111("Ni", (1, 1, 2), a=3.52, vacuum=10)
    slab += Atoms("O", positions=[slab.positions[1] + (0, 1.437, 0.75)])
    with pytest.raises(ValueError, match="not clear|repeat"):
        cleed.from_slab(slab)
    overlayer, bulk = cleed.from_slab(slab, repeat=slab.positions[1] - slab.positions[0])
    assert len(bulk.atoms) == 1 and len(overlayer.atoms) == 2


def test_three_fixed_layers_are_enough():
    slab = fcc111("Ni", (1, 1, 6), a=3.52, vacuum=10)
    slab.positions[3:, 2] += 0.05
    assert_no_warning(slab)


def test_hexagonal_slab_which_is_relaxed_on_the_lower_side():
    slab = hcp0001("Mg", (1, 1, 7), a=3.21, c=5.21, vacuum=10)
    slab.positions[:3, 2] += [0.24, 0.16, 0.08]
    slab.positions[-1, 2] -= 0.04
    with pytest.warns(UserWarning, match="lowest two units"):
        cleed.from_slab(slab)
    slab = hcp0001("Mg", (1, 1, 7), a=3.21, c=5.21, vacuum=10)
    slab.positions[-2:, 2] += [0.02, -0.04]  # five layers are enough
    assert_no_warning(slab)


def test_only_two_units():
    """Nothing contradicts the stacking, but nothing confirms it."""
    unit = Atoms("NiCuO", positions=[(0, 0, 0), (1.1, 0.4, 1.0), (0.5, 1.9, 2.1)],
                 cell=[(3.1, 0, 0), (-0.7, 3.6, 0), (0.6, 1.1, 3.3)], pbc=True)
    slab = unit.repeat((1, 1, 2))
    slab.set_cell([*slab.cell[:2], (0, 0, 40)])
    with pytest.warns(UserWarning, match="no layer above them confirms"):
        overlayer, bulk = cleed.from_slab(slab)
    assert_same_atoms(slab, overlayer, bulk)
    assert_no_warning(unit.repeat((1, 1, 3)), cell=(0, 0, 40))


def test_long_cells_and_steps():
    """The (1x1) cell is found also if it is very long. CLEED cannot calculate steps with a small height."""
    long = make_supercell(bcc110("Fe", (1, 1, 4), a=2.87, vacuum=10), [[1, 0, 0], [0, 30, 0], [0, 0, 1]])
    bulk = cleed.from_slab(long)[1]
    assert abs(np.linalg.det([numbers(bulk, "m1"), numbers(bulk, "m2")])) == pytest.approx(30)
    for steps, layers in (((2, 1, 1), 5), ((5, 1, 1), 3)):  # the second one has less than two units
        with pytest.raises(ValueError, match="steps"):
            cleed.from_slab(surface(crystal("Ni", cubic=True), steps, layers, vacuum=10))
    slab = surface(crystal("Ni", cubic=True), (2, 1, 0), 5, vacuum=10)
    add_adsorbate(slab, "O", 2.0, (0.5, 0.5))  # the gap to the adsorbate does not help
    with pytest.raises(ValueError, match="steps"):
        cleed.from_slab(slab)


@pytest.mark.parametrize("height", [1.2, 1.8])
@pytest.mark.parametrize("size, atoms, matrix", [((2, 2), 1, [2, 0, 0, 2]), ((3, 1), 1, [3, 0, 1, 1])])
def test_superstructure(size, atoms, matrix, height):
    slab = fcc111("Ni", (*size, 4), a=3.52, vacuum=10)
    add_adsorbate(slab, "O", height, "fcc")
    overlayer, bulk = cleed.from_slab(slab)
    assert numbers(bulk, "m1") + numbers(bulk, "m2") == matrix
    assert len(bulk.atoms) == atoms
    # with the highest layer of the crystal if the oxygen is close to it
    assert len(overlayer.atoms) == (1 if height > 1.5 else 1 + size[0] * size[1])


def test_root_three_structure():
    slab = make_supercell(fcc111("Ni", (1, 1, 4), a=3.52, vacuum=10), [[1, 1, 0], [-1, 2, 0], [0, 0, 1]])
    slab += Atoms("O", positions=[slab.positions[slab.positions[:, 2].argmax()] + (0, 0, 1.8)])
    overlayer, bulk = cleed.from_slab(slab)
    matrix = np.array([numbers(bulk, "m1"), numbers(bulk, "m2")])
    assert abs(np.linalg.det(matrix)) == pytest.approx(3)
    lattice = matrix @ np.array([numbers(bulk, "a1")[:2], numbers(bulk, "a2")[:2]])
    assert np.hypot(*lattice.T) == pytest.approx(slab.cell.lengths()[:2])
    assert lattice[0] @ lattice[1] == pytest.approx(-lattice[0] @ lattice[0] / 2)  # 120 degrees
    assert len(overlayer.atoms) == 1


# ---- arguments and errors

def test_names_vibrations_and_parameters():
    overlayer, bulk = cleed.from_slab(
        nickel(), names={"Ni": "Ni_BVH"}, vibrations={"Ni": "dmt 450 58.7 300", "O": ""}, parameters={"ef": 400, "vr": -8}
    )
    assert "Ni_BVH" in str(bulk) and "dmt 450 58.7 300" in str(bulk)
    assert (bulk["ef"], bulk["vr"], bulk["vi"], bulk["lm"]) == ("400", "-8", "4.0", "11")
    assert overlayer.lines[1].split()[1] == "O" and overlayer.lines[1].split()[5:] == []
    with pytest.raises(ValueError, match="vibrations of O are missing"):
        cleed.from_slab(nickel(), vibrations={"Ni": "dr1 0.1"})


@pytest.mark.parametrize(
    "slab, message",
    [
        (crystal("Ni", cubic=True), "vacuum"),
        (Atoms("Ni", positions=[(0, 0, 0)], cell=(2, 2, 20), pbc=True), "less than two"),
        (Atoms("NiCu", positions=[(0, 0, 0), (0, 0, 2)], cell=(2, 2, 20), pbc=True), "bulk is not clear"),
        (Atoms("Ni2", positions=[(0, 0, 0), (0, 0, 2)], cell=[(1, 0, 0), (2, 0, 0), (0, 0, 20)]), "first two lattice"),
    ],
)
def test_what_is_not_a_slab(slab, message):
    with pytest.raises(ValueError, match=message):
        cleed.from_slab(slab)


def test_adsorbate_on_both_sides():
    slab = nickel()
    slab += Atoms("O", positions=[slab.positions[0] - (0, 0, 1.2)])
    with pytest.raises(ValueError, match="lower side"):
        cleed.from_slab(slab)


def test_elements_of_a_slab():
    text = "a1: 2 0 0\na2: 0 2 0\na3: 0 0 -2\npb: Ni_BVH 0 0 0\npo: Null 0 0 2\n"
    with pytest.raises(ValueError, match="Null"):
        cleed.to_slab(cleed.InputFile(text))
    slab = cleed.to_slab(cleed.InputFile(text), units=2, vacuum=12, elements={"Null": "O"})
    assert slab.get_chemical_formula() == "Ni2O"
    assert slab.cell.lengths().tolist() == [2, 2, 16]


@pytest.mark.parametrize("name", ["Zn-ZnO_O", "ni", "Ni2", "NiO_x", "_Ni", "X"])
def test_element_must_be_clear(name):
    """Zn-ZnO_O is a phase shift file of oxygen."""
    text = f"a1: 2 0 0\na2: 0 2 0\na3: 0 0 -2\npb: Zn 0 0 0\npo: {name} 0 0 2\n"
    with pytest.raises(ValueError, match="which element"):
        cleed.to_slab(cleed.InputFile(text))


def test_bulk_like_cleed():
    """CLEED turns a3 into the crystal, and ignores atoms below the unit cell."""
    text = "a1: 3 0\na2: 0 3\na3: 0.4 0.2 2\npb: Ni 0 0 0\npb: Ni 0 0 -3\npo: O 0 0 1"
    with pytest.warns(UserWarning, match="1 bulk atoms"):
        slab = cleed.to_slab(cleed.InputFile(text), units=2, vacuum=10)
    assert slab.get_chemical_formula() == "Ni2O"
    order = np.argsort(-slab.positions[:, 2])
    np.testing.assert_allclose(slab.positions[order], [(0, 0, 3), (0, 0, 2), (2.6, 2.8, 0)], atol=1e-9)


@pytest.mark.parametrize(
    "change, options, message",
    [
        (("pb: Ni 0 0 0", ""), {}, "no bulk atoms"),
        (("a3: 0 0 -2", "a3: 1 0 0"), {}, "a3"),
        (("a1: 2 0 0", "a1: 2"), {}, "two numbers: a1"),
        (("a1: 2 0 0", "a1: 2, 0 0"), {}, "two numbers: a1"),
        (("a3: 0 0 -2", "a3: 0 0 -2\nm1: 1.5 0\nm2: 0 1"), {}, "not a multiple"),
        (("a3: 0 0 -2", "a3: 0 0 -2\nm1: 1 1\nm2: 2 2"), {}, "determinant 0"),
        (None, {"vacuum": -1}, "vacuum"),
        (None, {"vacuum": np.nan}, "vacuum"),
        (None, {"units": 0}, "unit"),
    ],
)
def test_slab_errors(change, options, message):
    text = "a1: 2 0 0\na2: 0 2 0\na3: 0 0 -2\npb: Ni 0 0 0\npo: O 0 0 2\n"
    with pytest.raises(ValueError, match=message):
        cleed.to_slab(cleed.InputFile(text.replace(*change) if change else text), **options)


@pytest.mark.parametrize("matrix", [[3, 1, 3, 2], [3, 2, 3, 1], [1, 0, 1000, 1], [2, -1, 1, 2], [-3, 1, 2, -2], [0, 1, 1, 0]])
def test_number_of_atoms_in_the_superstructure(matrix):
    m1, m2 = matrix[:2], matrix[2:]
    text = f"a1: 2 0 0\na2: 0 2 0\na3: 0 0 -2\nm1: {m1[0]} {m1[1]}\nm2: {m2[0]} {m2[1]}\npb: Ni 0 0 0\npo: O 0 0 2\n"
    slab = cleed.to_slab(cleed.InputFile(text), units=2)
    assert len(slab) == 2 * abs(round(np.linalg.det([m1, m2]))) + 1
    distances = slab.get_all_distances(mic=True) + 9 * np.eye(len(slab))
    assert distances.min() == pytest.approx(2)


@pytest.mark.parametrize("matrix", [[[1, 0], [0, -2]], [[0, 1], [1, 0]], [[1, 1], [2, -1]]])
def test_slab_is_right_handed(matrix):
    """VASP refuses other cells. The atoms must stay where they are."""
    text = "a1: 2 0\na2: 0 2.5\na3: 0 0 -2\nm1: {} {}\nm2: {} {}\npb: Ni 0 0 0\npo: O 0.3 0.4 2 dr1 0.1\n"
    file = cleed.InputFile(text.format(*np.ravel(matrix)))
    slab = cleed.to_slab(file, units=2)
    assert slab.cell.handedness == 1
    assert len(slab) == 2 * abs(round(np.linalg.det(matrix))) + 1
    distances = slab.get_distances(-1, slice(-1), mic=True)
    assert min(distances) == pytest.approx(np.sqrt(0.3**2 + 0.4**2 + 2**2))


def test_text_behind_the_numbers():
    """Like CLEED: z can be left out, and a text can follow."""
    text = "a1: 2 0 vector 1\na2: 0 2.\na3: 0 0 -2 # down\nm1: 1 0 matrix\nm2: 0 1\npb: Ni 0 0 0\npo: O 0 0 2 dr1 0.1\n"
    slab = cleed.to_slab(cleed.InputFile(text), units=2, vacuum=10)
    np.testing.assert_allclose(slab.cell.array, np.diag([2, 2, 14]))


def test_lattice_vectors_of_the_superstructure():
    text = "a1: 2 0 0\na2: 0 2 0\na3: 1 1 -1.4\nb1: 2 2\nb2: -2 2\npb: Ni 0 0 0\npo: O 0 0 1\n"
    slab = cleed.to_slab(cleed.InputFile(text), units=2)
    assert slab.get_chemical_formula() == "Ni4O"
    assert slab.cell.lengths()[:2] == pytest.approx([8**0.5, 8**0.5])
    # O is 1 angstrom above the first atom, two atoms of the layer below are at (1, 1, -1.4)
    assert sorted(slab.get_all_distances(mic=True)[0]) == pytest.approx([0, 1, 3.96**0.5, 3.96**0.5, 2])


# ---- command line

def test_command_line(tmp_path, monkeypatch, capsys):
    monkeypatch.chdir(tmp_path)
    nickel().write("CONTCAR", format="vasp")
    assert main(["from-slab", "CONTCAR", "Ni111_O", "--name", "Ni=Ni_BVH", "--name", "O=O_CO_Pendry_cs"]) == 0
    assert "a3:" in capsys.readouterr().out
    bulk = cleed.InputFile.read("Ni111_O.bul")
    assert [atom.name for atom in bulk.atoms] == ["Ni_BVH"]
    assert main(["to-slab", "Ni111_O.inp", "Ni111_O.bul", "again.vasp", "--units", "4"]) == 0
    assert read("again.vasp").get_chemical_formula() == "Ni5O"


def test_command_line_options(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    slab = nickel()
    slab.positions[:4, 2] += [0, 0.004, -0.001, 0.008]
    slab.write("CONTCAR", format="vasp")
    for name, options, moved in (("strict", [], 3), ("loose", ["--tolerance", "0.01"], 1)):
        assert main(["from-slab", "CONTCAR", name, *options]) == 0
        assert [atom.name for atom in cleed.InputFile.read(f"{name}.inp").atoms] == ["O"] + ["Ni"] * moved
    text = "a1: 2 0\na2: 0 2\na3: 0 0 -2\npb: mine 0 0 0\npo: O 0 0 2 dr1 0.1\n"
    Path("mine.inp").write_text(text)
    for units in (2, 5):
        assert main(["to-slab", "mine.inp", "mine.inp", f"{units}.vasp", "--name", "mine=Fe", "--units", str(units)]) == 0
        assert read(f"{units}.vasp").get_chemical_formula() == f"Fe{units}O"


def test_command_line_repeat(tmp_path, monkeypatch, capsys):
    monkeypatch.chdir(tmp_path)
    slab = hcp0001("Ru", (1, 1, 5), a=2.7, c=4.28, vacuum=10)
    slab.positions[2:, 2] += [0.02, 0.05, -0.08]
    slab.write("CONTCAR", format="vasp")
    assert main(["from-slab", "CONTCAR", "none"]) == 1
    assert "bulk is not clear" in capsys.readouterr().err
    assert main(["from-slab", "CONTCAR", "height", "--repeat", "4.28"]) == 0
    assert main(["from-slab", "CONTCAR", "vector", "--repeat", "0", "0", "-4.28"]) == 0
    assert Path("height.bul").read_text() == Path("vector.bul").read_text()


def test_command_line_keeps_files(tmp_path, monkeypatch, capsys):
    monkeypatch.chdir(tmp_path)
    nickel().write("CONTCAR", format="vasp")
    Path("mine.inp").write_text("important")
    assert main(["from-slab", "CONTCAR", "mine"]) == 1
    assert "mine.inp exists" in capsys.readouterr().err
    assert Path("mine.inp").read_text() == "important" and not Path("mine.bul").exists()
    Path("again.vasp").write_text("important")
    nickel_files = main(["from-slab", "CONTCAR", "other"])
    assert nickel_files == 0
    assert main(["to-slab", "other.inp", "other.bul", "again.vasp"]) == 1
    assert Path("again.vasp").read_text() == "important"


@pytest.mark.parametrize("arguments", [["missing", "x"], ["CONTCAR", "x", "--name", "Ni"], ["CONTCAR", "x", "--tolerance", "a"]])
def test_command_line_errors(arguments, tmp_path, monkeypatch, capsys):
    monkeypatch.chdir(tmp_path)
    nickel().write("CONTCAR", format="vasp")
    try:
        status = main(["from-slab", *arguments])
    except SystemExit as stop:  # of argparse
        status = stop.code
    assert status != 0
    assert "Traceback" not in capsys.readouterr().err
    assert not Path("x.bul").exists()
