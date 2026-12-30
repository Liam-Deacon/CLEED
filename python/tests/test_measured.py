"""examples/measured: CLEED against measured curves"""

import importlib.util
import math
import sys
from pathlib import Path
from types import SimpleNamespace

import numpy as np
import pytest

import cleed

ROOT = Path(__file__).resolve().parents[2]
MEASURED = ROOT / "examples" / "measured"
if not MEASURED.is_dir():
    pytest.skip("the measured examples are not here", allow_module_level=True)


def load(name):
    spec = importlib.util.spec_from_file_location(name, MEASURED / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module  # run.py imports pendry
    spec.loader.exec_module(module)
    return module


pendry = load("pendry")
run = load("run")


def test_nickel_reference():
    """Only O and the first nickel layer rise by 0.037 angstrom in the second reference."""
    folder = MEASURED / "ni111-o"
    original, raised = (cleed.InputFile.read(folder / name) for name in ("published.inp", "raised.inp"))

    def geometry(surface, height):
        oxygen, a, b, c, free, *second = surface.atoms
        assert free.name == "Ni_free" and len(second) == 4
        assert free.z - np.mean([atom.z for atom in second]) == pytest.approx(height)
        bonds = [math.dist((atom.x, atom.y, atom.z), (oxygen.x, oxygen.y, oxygen.z)) for atom in (a, b, c)]
        return bonds + [atom.z - free.z for atom in (a, b, c)]

    assert geometry(raised, 1.950) == pytest.approx(geometry(original, 1.913))
    for old, new in zip(original.atoms, raised.atoms):
        assert (old.name, old.x, old.y) == (new.name, new.x, new.y)
        assert new.z - old.z == pytest.approx(0 if old.name == "Ni_bulk" else 0.037)

    def vibrations(surface):
        return [line.split()[5:] for line in surface.lines if line.startswith("po:")]

    assert vibrations(original) == vibrations(raised)


@pytest.mark.parametrize("name", run.CASES)
def test_files(name):
    """All curves, phase shifts and atoms are there, and the coordinates of the tables belong to the atoms."""
    folder = MEASURED / name
    # Listing the structures only needs the case name. Avoid writing the curves to disk.
    listed = run.Case.structures(SimpleNamespace(name=name))
    assert ("raised" in listed) == (folder / "raised.inp").is_file()
    curves = run.measured(name)
    assert set(pendry.read_control(str(folder / "surface.ctr"))) == set(curves)
    assert all(len(points) > 50 and (np.diff(points[:, 0]) > 0).all() for points in curves.values())
    tables = {path.stem for path in folder.glob("*.phs")}
    structures = [folder / f"{structure}.inp" for structure in run.STRUCTURES]
    assert structures[0].exists()
    for path in [folder / "surface.bul", *filter(Path.exists, structures)]:
        assert {atom.name for atom in cleed.InputFile.read(path).atoms} <= tables, path
    for path in folder.glob("*.phs"):
        assert "calculated by" not in path.read_text("latin-1")  # phaseshifts writes the name of the user


@pytest.mark.parametrize("name", run.COORDINATES)
def test_coordinates(name, tmp_path):
    """The move for the error bar changes its own coordinate by the step, and none of those before it."""
    case = run.Case(name, tmp_path)
    surface = case.read("published")
    before = np.array(case.values(surface))
    for number, coordinate in enumerate(run.COORDINATES[name]):
        moved = surface.copy()
        for i, axis, factor in coordinate.move:
            moved.move(i, **{axis: getattr(surface.atoms[i], axis) + 0.01 * factor})
        change = np.array(case.values(moved)) - before
        assert change[number] == pytest.approx(0.01, abs=2e-5), coordinate.name
        if name in ("ag100", "tite2"):
            assert np.delete(change, number) == pytest.approx(0, abs=2e-5), coordinate.name


@pytest.mark.parametrize("name", run.COORDINATES)
def test_all_fitted_coordinates(name):
    """The table has as many coordinates as the search has parameters, and they do not depend on each other."""
    search = dict(line.split(":", 1) for line in (MEASURED / name / "search.txt").read_text().splitlines()[:1])
    lines = [line.split() for line in (MEASURED / name / "search.txt").read_text().splitlines() if line.startswith("spp:")]
    number = int(search["spn"])
    effect = []  # of each parameter on each coordinate
    for coordinate in run.COORDINATES[name]:
        terms = {(i, axis): factor for i, axis, factor in coordinate.terms}
        effect.append([sum(terms.get((int(line[1]), line[2]), 0) * float(line[3 + k]) for line in lines)
                       for k in range(number)])
    assert len(effect) == number
    assert np.linalg.matrix_rank(np.array(effect), tol=1e-3) == number


def test_searches(tmp_path):
    """The results of all starts are there, and the best one is ``fitted.inp``."""
    for name, best, number in (("tite2", 4, 9), ("ir100-o", 1, 7)):
        folder = tmp_path / name
        folder.mkdir()
        case = run.Case(name, folder)
        assert case.searches() == [f"searches/{i}" for i in range(number)]
        fitted, found = case.read("fitted"), case.read(f"searches/{best}")
        assert [(a.name, a.x, a.y, a.z) for a in fitted.atoms] == [(a.name, a.x, a.y, a.z) for a in found.atoms]
        assert float(case.bulk["ef"]) == pytest.approx(510.1 if name == "tite2" else 350.1)


def test_pendry_formula():
    """I = exp(a E) has L = a everywhere, so the R factor of two such curves is known without a program."""
    energy, v = np.arange(100, 301, 1.0), 4.0
    a, b = 0.02, 0.05
    curves = cleed.Curves(energy, [(1.0, 0.0)], np.exp(b * energy)[:, None])
    result = pendry.r_factor({"10": np.c_[energy, np.exp(a * energy)]}, {"10": [(1, 0, 1)]}, curves, v)
    y = [x / (1 + (v * x) ** 2) for x in (a, b)]
    assert result.value == pytest.approx((y[0] - y[1]) ** 2 / (y[0] ** 2 + y[1] ** 2), rel=2e-3)


def test_pendry_shift_and_domains():
    """Two domains with different weights, and the calculated energies are 3 eV too low."""
    def peaks(energy, *places):
        return sum(1 / (1 + ((energy - at) / 5) ** 2) for at in places)
    energy = np.arange(100, 301, 1.0)
    beams = [(130, 165, 210, 260), (145, 180, 225, 280)]
    curves = cleed.Curves(energy, [(0.0, 1.0), (1.0, 0.0)], np.transpose([peaks(energy + 3, *b) for b in beams]))
    measured = {"01": np.c_[energy, 0.8 * peaks(energy, *beams[0]) + 0.2 * peaks(energy, *beams[1])]}
    result = pendry.r_factor(measured, {"01": [(0, 1, 0.8), (1, 0, 0.2)]}, curves, 4.0)
    assert result.shift == 3
    assert result.value < 2e-4


def silver(folder, last, names):
    """Ag(100) up to a lower energy, with the beams which have measured points there."""
    case = run.Case("ag100", folder)
    case.bulk["ef"] = last
    case.lines = {name: case.lines[name] for name in names}
    lines = (folder / "surface.ctr").read_text().splitlines()
    (folder / "surface.ctr").write_text("\n".join(line for line in lines if line[3:6] in names) + "\n")
    return case


def test_silver(tmp_path):
    """The published structure of Ag(100) fits to the measured curves, a wrong one does not. Only up to 250 eV."""
    case = silver(tmp_path, 250.1, ("1_0", "1_1", "2_0"))
    found = {}
    for structure in ("published", "wrong"):
        curves = case.curves(case.read(structure), True)
        found[structure] = case.r(curves).value, pendry.r_factor(case.measured, case.lines, curves, case.v).value
    assert found["published"] == pytest.approx((0.0670, 0.1422), abs=0.002)
    assert found["wrong"] == pytest.approx((0.4046, 0.4176), abs=0.002)


@pytest.mark.skipif(sys.platform == "win32", reason="csearch gets its options from a shell script")
def test_search(tmp_path):
    """The search makes R smaller, and csearch uses the same R factor as the table."""
    case = silver(tmp_path, 150.1, ("1_0", "1_1"))
    best = case.fit()
    start, end = (case.r(case.curves(surface, True)).value for surface in (case.read("start"), best))
    assert end < start - 0.001
    log = (tmp_path / "surface.log").read_text()
    lowest = min(float(line.split("rf:")[1].split()[0]) for line in log.splitlines() if "rf:" in line)
    assert end == pytest.approx(lowest, abs=0.002)
