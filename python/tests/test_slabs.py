"""Slabs of ASE and files of CLEED. The intensities of the real programs decide what is right."""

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
    """Curves for the beams of the bulk (1x1), which are the same in each cell."""
    surface_file, bulk = cleed.from_slab(slab, names=NAMES, parameters=FAST, **options)
    curves = cleed.calculate(surface_file, bulk)
    return np.array([curves[beam] for beam in ((0, 0), (1, 0), (0, 1), (-1, 0), (0, -1))])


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
    swapped = intensities(slab)
    a, b = (np.array(numbers(cleed.from_slab(slab)[1], key)[:2]) for key in ("a1", "a2"))
    assert a[0] * b[1] - a[1] * b[0] > 0
    np.testing.assert_allclose(swapped, reference, rtol=1e-3)
    assert abs(reference[1] / reference[2] - 1).max() > 0.01  # (1,0) and (0,1) are different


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
    overlayer, bulk = cleed.from_slab(slab)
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
    assert numbers(cleed.from_slab(slab)[1], "a3")[2] == pytest.approx(-3.52 / 3**0.5, abs=1e-5)


def test_one_fixed_unit_needs_its_height():
    slab = hcp0001("Ru", (1, 1, 5), a=2.7, c=4.28, vacuum=10)
    slab.positions[2:, 2] += [0.02, 0.05, -0.08]
    with pytest.raises(ValueError, match="repeat"):
        cleed.from_slab(slab)
    overlayer, bulk = cleed.from_slab(slab, repeat=4.28)
    assert numbers(bulk, "a3") == [0, 0, -4.28]
    assert heights(overlayer) == [2.16, 4.33, 6.34]


@pytest.mark.parametrize("size, atoms, matrix", [((2, 2), 1, [2, 0, 0, 2]), ((3, 1), 1, [3, 0, 0, 1])])
def test_superstructure(size, atoms, matrix):
    slab = fcc111("Ni", (*size, 4), a=3.52, vacuum=10)
    add_adsorbate(slab, "O", 1.2, "fcc")
    overlayer, bulk = cleed.from_slab(slab)
    assert numbers(bulk, "m1") + numbers(bulk, "m2") == matrix
    assert len(bulk.atoms) == atoms
    assert len(overlayer.atoms) == 1


def test_root_three_structure():
    slab = make_supercell(fcc111("Ni", (1, 1, 4), a=3.52, vacuum=10), [[1, 1, 0], [-1, 2, 0], [0, 0, 1]])
    slab += Atoms("O", positions=[slab.positions[slab.positions[:, 2].argmax()] + (0, 0, 1.8)])
    overlayer, bulk = cleed.from_slab(slab)
    matrix = np.array([numbers(bulk, "m1"), numbers(bulk, "m2")])
    assert abs(np.linalg.det(matrix)) == pytest.approx(3)
    lattice = matrix @ np.array([numbers(bulk, "a1")[:2], numbers(bulk, "a2")[:2]])
    np.testing.assert_allclose(lattice @ lattice.T, (slab.cell @ slab.cell.T)[:2, :2], atol=1e-4)
    assert len(overlayer.atoms) == 1


# ---- arguments and errors

def test_names_vibrations_and_parameters():
    overlayer, bulk = cleed.from_slab(
        nickel(), names={"Ni": "Ni_BVH"}, vibrations={"Ni": "dmt 450 58.7 300"}, parameters={"ef": 400, "vr": -8}
    )
    assert "Ni_BVH" in str(bulk) and "dmt 450 58.7 300" in str(bulk)
    assert (bulk["ef"], bulk["vr"], bulk["vi"], bulk["lm"]) == ("400", "-8", "4.0", "11")
    assert overlayer.lines[1].split()[1] == "O" and overlayer.lines[1].split()[5:] == []


@pytest.mark.parametrize(
    "slab, message",
    [
        (crystal("Ni", cubic=True), "vacuum"),
        (Atoms("Ni", positions=[(0, 0, 0)], cell=(2, 2, 20), pbc=True), "less than two"),
        (Atoms("NiCu", positions=[(0, 0, 0), (0, 0, 2)], cell=(2, 2, 20), pbc=True), "not a bulk crystal"),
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
