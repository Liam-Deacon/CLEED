"""Tests with the real programs: those of CLEED_BIN, of the package, or of PATH."""

import os
import re
import shutil
import signal
import subprocess
import sys
import textwrap
import warnings
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import cleed
import numpy as np
import pytest
from cleed.__main__ import main

ROOT = Path(__file__).resolve().parents[2]
NICU = ROOT / "examples" / "models" / "nicu"


@pytest.fixture(autouse=True)
def phase_shifts(monkeypatch):
    monkeypatch.setenv("CLEED_PHASE", str(ROOT / "data" / "phase"))


@pytest.fixture
def bulk():
    """Only a few energies."""
    bulk = cleed.InputFile.read(NICU / "Ni111_Cu.bul")
    bulk["ef"] = 220
    return bulk


@pytest.fixture(scope="module")
def curves():
    os.environ.setdefault("CLEED_PHASE", str(ROOT / "data" / "phase"))
    return cleed.calculate(NICU / "Ni111_Cu.inp", NICU / "Ni111_Cu.bul")


def test_input_file_is_not_changed_by_reading():
    for path in (ROOT / "examples").rglob("*.inp"):
        text = path.read_text("latin-1")
        assert str(cleed.InputFile.read(path)).rstrip("\n") == text.rstrip("\n"), path


def test_letters_which_are_not_ascii(tmp_path):
    """The second byte of "Å" in UTF-8 is a line break for str.splitlines()."""
    text = "# heights in Å po: Cu_BVH 0.6 0.3 8.2\npo: Å 0 0 1 # Å\n"
    (tmp_path / "x.inp").write_text(text, encoding="utf-8")
    surface = cleed.InputFile.read(tmp_path / "x.inp")
    assert [atom.z for atom in surface.atoms] == [1]
    surface.write(tmp_path / "y.inp")
    assert (tmp_path / "y.inp").read_text("utf-8") == text


def test_atoms_of_overlayer_and_bulk_in_one_file():
    both = cleed.InputFile("pb: Ni 0 0 0\npo: Cu 0 0 2\n\tpo: Cu 0 0 3\n")
    assert [(atom.name, atom.z) for atom in both.atoms] == [("Cu", 2), ("Cu", 3)]
    both.move(0, z=2.5)
    both.move(1, z=3.5)
    assert both.lines[1:] == ["po: Cu 0 0 2.5", "\tpo: Cu 0 0 3.5"]
    assert [atom.name for atom in cleed.InputFile("pb: Ni 0 0 0\n").atoms] == ["Ni"]


def test_copy():
    first = cleed.InputFile("po: Cu 0 0 2\n")
    second = first.copy()
    second.move(0, z=3)
    assert (first.atoms[0].z, second.atoms[0].z) == (2, 3)


def test_atoms():
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    assert surface.atoms[0] == cleed.Atom("Cu_BVH", 0.0, 0.0, 6.09)
    assert [atom.name for atom in surface.atoms] == ["Cu_BVH", "Ni_BVH", "Ni_BVH"]
    before = str(surface).splitlines()
    surface.move(1, z=-4.1)
    after = str(surface).splitlines()
    assert surface.atoms[1] == cleed.Atom("Ni_BVH", 1.245, -0.7188, -4.1)
    assert [i for i, (a, b) in enumerate(zip(before, after)) if a != b] == [5]
    assert after[5].split() == "po: Ni_BVH 1.2450 -0.7188 -4.1 dr3 0.025 0.025 0.025".split()
    with pytest.raises(IndexError):
        surface.move(3, z=1)
    with pytest.raises(ValueError):
        surface.move(0, z=float("nan"))


def test_comments_are_no_atoms():
    surface = cleed.InputFile("# po: Ni 0 0 1\npo: Ni 0 0 .5\npo: Ni_a 0. 1e-1 2 dr1 0.1\nc: po: X\n")
    assert surface.atoms == [cleed.Atom("Ni", 0, 0, 0.5), cleed.Atom("Ni_a", 0, 0.1, 2)]


@pytest.mark.parametrize("line", [
    "PO: Cu_BVH  0.0000 -0.0000  6.0900 dr3  0.032  0.032  0.032",
    "  po:Cu_BVH 0.0-0.0+6.0900 dr3  0.032  0.032  0.032",
    "po: Cu_BVH\t0 -0 609e-2 dr3  0.032  0.032  0.032",
])
def test_atoms_are_read_like_the_programs_do(line, bulk):
    normal = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    other = normal.copy()
    number = next(i for i, text in enumerate(other.lines) if text.startswith("po: Cu"))
    other.lines[number] = line
    assert other.atoms == normal.atoms
    for position in (None, 6.15):
        if position:
            normal.move(0, z=position)
            other.move(0, x=0, z=position)
        np.testing.assert_array_equal(
            cleed.calculate(other, bulk).intensity, cleed.calculate(normal, bulk).intensity
        )


@pytest.mark.parametrize("line", ["po: Cu_BVH 1 23", "po: Cu_BVH 0. 0. 609.d-2", "po: Cu_BVH 0. 0. 6,09",
                                  "po: Cu_BVH 0. 0. 609e-2dr3 0.032 0.032 0.032"])
def test_incomplete_atom(line, bulk):
    with pytest.raises(ValueError, match=line):
        assert cleed.InputFile(line + "\n").atoms
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    surface.lines[next(i for i, text in enumerate(surface.lines) if text.startswith("po: Cu"))] = line
    with pytest.raises(cleed.CleedError, match="missing or not complete"):
        cleed.calculate(surface, bulk)


def test_parameters_are_read_like_the_programs_do(bulk):
    for line in ("Ef: 158 # comment", " \tEF: 154"):
        bulk.lines.append(line)
        value = int(line.split()[1])
        assert float(bulk["ef"].split()[0]) == value
        assert cleed.calculate(NICU / "Ni111_Cu.inp", bulk).energy[-1] == value
    search = cleed.InputFile("spn: 1\n")
    search["spn"] = 2
    assert search.lines == ["spn: 2"]


@pytest.mark.parametrize("wrong, bulk_file, message", [
    ("pp: Cu_BVH 0 0 6.09", False, "unknown keyword"),
    ("pb: Cu_BVH 0 0 6.09", False, "an atom \"pb:\" in the file .* of the overlayer is not used"),
    ("lx: 5", True, "unknown keyword"),
    ("po: Cu_BVH 0 0 6.09", True, "an atom \"po:\" in the file .* of the bulk is not used"),
])
def test_line_without_effect(wrong, bulk_file, message, bulk):
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    (bulk if bulk_file else surface).lines.append(wrong)
    with pytest.warns(cleed.CleedWarning, match=f"{message}.*: {wrong}") as record:
        cleed.calculate(surface, bulk)
    assert len(record) == 1


def test_parameters():
    bulk = cleed.InputFile("ei: 70.\n# ei: 80\nm1: 1. 0.\npb: a 0 0 0\npb: b 0 0 1\n")
    assert bulk["ei"] == "70." and "ef" not in bulk
    bulk["ei"] = 50
    bulk["ef"] = 100
    assert bulk.lines == ["ei: 50", "# ei: 80", "m1: 1. 0.", "pb: a 0 0 0", "pb: b 0 0 1", "ef: 100"]
    with pytest.raises(KeyError):
        bulk["es"]
    with pytest.raises(ValueError):
        bulk["pb"] = "c 0 0 0"


def test_calculate(curves):
    assert len(curves.energy) == 108
    assert curves.energy[0] == 70 and curves.energy[1] == 74
    assert curves.intensity.shape == (108, len(curves.beams))
    assert curves.beams[0] == (0, 0)
    assert 0 < curves[1, 0].max() < 0.1
    np.testing.assert_allclose(curves[1, 0], curves[-1, 1], rtol=1e-3)  # threefold axis
    with pytest.raises(KeyError):
        curves[7, 7]


def test_curves_can_be_written(curves, tmp_path):
    curves.write(tmp_path / "copy.res")
    copy = cleed.Curves.read(tmp_path / "copy.res")
    assert copy.beams == curves.beams
    np.testing.assert_array_equal(copy.energy, curves.energy)
    np.testing.assert_array_equal(copy.intensity, curves.intensity)


@pytest.mark.parametrize("text", [
    "", "#bi 0 0. 0. 0\n", "#bi 0 0. 0. 0\n70. 1. 2.\n", "#bi 1 0. 0. 0\n70. 1.\n",
    "#en 2 70. 74. 4.\n#bi 0 0. 0. 0\n70. 1.\n", "#bn 2\n#bi 0 0. 0. 0\n70. 1.\n",
])
def test_incomplete_result_file(text, tmp_path):
    (tmp_path / "x.res").write_text(text)
    with pytest.raises(ValueError):
        cleed.Curves.read(tmp_path / "x.res")


@pytest.mark.parametrize("text, message", [
    ("#bn 2\n#bi 0 0. 0. 0\n#bi 0 1. 0. 0\n#bi 1 1. 0. 0\n70. 1. 2.\n", "the same beam twice: #bi 0 1. 0. 0"),
    ("#bn 2\n#bi 0 0. 0. 0\n#bi 1 0. 0. 0\n70. 1. 2.\n", "the same beam twice: #bi 1 0. 0. 0"),
    ("#en 2 1 2 1\n#bn 1\n#bi 0 0. 0. 0\n70. 1.\n#en 2 1 2 1\n#bn 1\n#bi 0 1. 0. 0\n74. 1.\n",
     "a second list of beams"),
])
def test_result_file_with_two_lists_of_beams(text, message, tmp_path):
    (tmp_path / "x.res").write_text(text)
    with pytest.raises(ValueError, match=message):
        cleed.Curves.read(tmp_path / "x.res")


def test_comments_which_begin_like_a_list_of_beams(tmp_path):
    (tmp_path / "x.res").write_text(
        "#bn 1\n#bnote: my note\n#bigger: a note\n#bi 0 0. 0. 0\n#ending 5\n70. 1.\n#bnote: 2\n74. 1.\n")
    assert cleed.Curves.read(tmp_path / "x.res").beams == [(0, 0)]


def test_beams_have_the_number_of_their_line(tmp_path):
    (tmp_path / "x.res").write_text(
        "#bi 1 1. 0. 0\n#bi 0 0. 0. 0\n#bi 2 .333333 0. 0\n70.004 1e-3 2e-3 3e-3\n"
    )
    curves = cleed.Curves.read(tmp_path / "x.res")
    assert (curves[0, 0], curves[1, 0], curves[1 / 3, 0], curves[0.33, 0]) == (1e-3, 2e-3, 3e-3, 3e-3)
    curves.write(tmp_path / "y.res")
    again = cleed.Curves.read(tmp_path / "y.res")
    assert again.energy[0] == 70.004
    np.testing.assert_allclose(again.beams, curves.beams, atol=1e-6)


def test_symmetric_program_gives_the_same(bulk):
    full = cleed.calculate(NICU / "Ni111_Cu.inp", bulk)
    symmetric = cleed.calculate(NICU / "Ni111_Cu.inp", bulk, program="cleed_sym")
    assert len(symmetric.beams) < len(full.beams)
    for beam in ((0, 0), (1, 0), (0, 1)):
        np.testing.assert_allclose(symmetric[beam], full[beam], rtol=2e-2)


def test_r_factor(curves):
    result = cleed.r_factor(NICU / "Ni111_Cu.ctr", curves)
    assert 0.2 < result.value < 0.3
    assert 0.1 < result.rr < 0.2
    assert -10 <= result.shift <= 10 and result.range > 1000
    other = cleed.r_factor(NICU / "Ni111_Cu.ctr", curves, kind="r2", options=["-s", "2,2"])
    assert other.shift == 2 and other.value != result.value


def test_r_factor_is_that_of_the_program(tmp_path):
    """The same as the commands of the manual, without this package."""
    result = tmp_path / "x.res"
    subprocess.run(
        [cleed.find_program("cleed_nsym"), "-i", "Ni111_Cu.inp", "-b", "Ni111_Cu.bul", "-o", str(result)],
        cwd=NICU, check=True, capture_output=True,
    )
    output = subprocess.run(
        [cleed.find_program("crfac"), "-c", "Ni111_Cu.ctr", "-t", str(result)],
        cwd=NICU, check=True, capture_output=True, text=True,
    ).stdout.splitlines()[-1]
    curves = cleed.calculate(NICU / "Ni111_Cu.inp", NICU / "Ni111_Cu.bul")
    expected = tuple(float(word) for word in output.split()[:4])
    assert cleed.r_factor(NICU / "Ni111_Cu.ctr", curves) == expected
    assert cleed.r_factor(NICU / "Ni111_Cu.ctr", result) == expected


def test_moving_the_atom_changes_the_r_factor(curves):
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    surface.move(0, z=5.99)
    moved = cleed.calculate(surface, NICU / "Ni111_Cu.bul")
    assert cleed.r_factor(NICU / "Ni111_Cu.ctr", moved).value > 0.7


def test_compare(curves):
    result = cleed.compare(NICU / "Ni111_Cu.ctr", curves)
    assert [item.beams for item in result] == [
        "(1.00,1.00)+(2.00,-1.00)", "(1.00,0.00)", "(0.00,1.00)", "(0.00,2.00)", "(2.00,0.00)"]
    assert result[1].file == "nicu_10.fsm"
    with pytest.raises(ValueError):
        cleed.compare(NICU / "Ni111_Cu.ctr", curves, options=["-w", "x"])
    for item in result:
        assert item.energy.shape == item.experiment.shape == item.theory.shape
        assert np.all(np.diff(item.energy) > 0)
        assert np.corrcoef(item.experiment, item.theory)[0, 1] > 0.3


def test_compare_without_common_energies(curves, tmp_path):
    (tmp_path / "far.iv").write_text("".join(f"{e} {1 + 0.5 * np.sin(e)}\n" for e in range(600, 651)))
    shutil.copy(NICU / "nicu_10.fsm", tmp_path)
    control = tmp_path / "x.ctr"
    control.write_text("# comment\nef=far.iv:ti=(0,1):id=1\n\nef= nicu_10.fsm:ti=(1,0):id=1:wt=1\n")
    assert [(item.file, item.beams) for item in cleed.compare(control, curves)] == [("nicu_10.fsm", "(1,0)")]


def test_relative_folder_of_phase_shifts(bulk, monkeypatch):
    monkeypatch.chdir(ROOT)
    monkeypatch.setenv("CLEED_PHASE", os.path.join("data", "phase"))
    assert len(cleed.calculate(NICU / "Ni111_Cu.inp", bulk).energy) > 1


def test_errors(bulk, tmp_path, monkeypatch):
    with pytest.raises(cleed.CleedError, match="cleed_nsym"):
        cleed.calculate(cleed.InputFile("po: Unknown 0 0 1\n"), bulk)
    with pytest.raises(cleed.CleedError, match="crfac"):
        cleed.r_factor(tmp_path / "missing.ctr", tmp_path / "missing.res")
    with pytest.raises(FileNotFoundError):
        cleed.calculate(tmp_path / "missing.inp", bulk)
    monkeypatch.setenv("CLEED_BIN", str(tmp_path))
    with pytest.raises(cleed.CleedError, match="not found"):
        cleed.find_program("cleed_nsym")


def test_folder_with_a_space_and_no_changes(bulk, tmp_path):
    folder = tmp_path / "my surface"
    shutil.copytree(NICU, folder)
    before = sorted(path.name for path in folder.iterdir())
    curves = cleed.calculate(folder / "Ni111_Cu.inp", folder / "Ni111_Cu.bul")
    cleed.compare(folder / "Ni111_Cu.ctr", curves)
    assert sorted(path.name for path in folder.iterdir()) == before


def test_search(bulk, tmp_path):
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "6"])
    assert len(result.r_factors) >= 6
    assert result.r_factors.min() < result.r_factors[0]
    assert result.surface.atoms[0].z != 6.09
    assert result.surface["sr"] == "3 0.0 0.0"
    # the result belongs together: the best structure gives the best curves and R factor
    curves = cleed.calculate(result.surface, bulk)
    np.testing.assert_allclose(curves[1, 0], result.curves[1, 0], rtol=1e-2, atol=1e-6)
    value = cleed.r_factor(tmp_path / "Ni111_Cu.ctr", result.curves).value
    assert value == pytest.approx(result.r_factors.min(), abs=1e-3)
    assert value == pytest.approx(result.r_factor, abs=1e-3)


def test_search_with_a_penalty(bulk, tmp_path):
    """The lowest R factor can belong to a structure with a penalty. It is not the best one then."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    text = (tmp_path / "Ni111_Cu.inp").read_text("latin-1")
    (tmp_path / "Ni111_Cu.inp").write_text(re.sub("(?m)^zr:.*$", "zr: 1.60 5.25", text), "latin-1")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "2"])
    value = cleed.r_factor(tmp_path / "Ni111_Cu.ctr", result.curves).value
    assert value == pytest.approx(result.r_factor, abs=1e-3)
    assert result.r_factor == result.r_factors[0] > 2 * result.r_factors[1]  # the second one is higher, its penalty is above 1
    trials = re.findall(r"^#.* par:.* rg:(\S+)", (tmp_path / "Ni111_Cu.log").read_text("latin-1"), re.M)
    assert result.penalty == float(trials[0]) > 0 and float(trials[1]) > 1

    # structures which are refused have a number in the log file, but not in the file of the best structure
    result = cleed.search(tmp_path / "Ni111_Cu.inp", method="pso", options=["--seed", "1", "--max-evals", "60"])
    trials = re.findall(r"^#.* par:.*", (tmp_path / "Ni111_Cu.log").read_text("latin-1"), re.M)
    assert len(trials) == 60 > len(result.r_factors)
    totals = [float(line.split(" rt:")[1].split()[0]) for line in trials if "rfmax" not in line]
    best = int(np.argmin(totals))
    assert "rfmax" in " ".join(trials[: best + 1]) and result.r_factor == result.r_factors[best]
    assert result.r_factor + result.penalty == pytest.approx(min(totals), abs=1.1e-4)
    value = cleed.r_factor(tmp_path / "Ni111_Cu.ctr", result.curves).value
    assert value == pytest.approx(result.r_factor, abs=1e-3)


def test_search_with_another_r_factor(bulk, tmp_path):
    """The lines rft and rfr of the input file: type of the R factor and largest shift."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    with open(tmp_path / "Ni111_Cu.inp", "a", encoding="utf-8") as file:
        file.write("rft: r2\nrfr: 2.5\n")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "2"])
    value = cleed.r_factor(
        tmp_path / "Ni111_Cu.ctr", result.curves, kind="r2", options=["-s", "-2.5,2.5,0.25"]
    )
    assert value.value == pytest.approx(result.r_factors.min(), abs=1e-3)
    assert abs(value.shift) <= 2.5


def test_search_far_from_the_range_of_z(bulk, tmp_path):
    """Only the first two structures are calculated: this is an error, not a result."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    text = (tmp_path / "Ni111_Cu.inp").read_text("latin-1")
    (tmp_path / "Ni111_Cu.inp").write_text(re.sub("(?m)^zr:.*$", "zr: 50. 60.", text), "latin-1")
    with pytest.raises(cleed.CleedError, match="no geometry inside the limits"):
        cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "2"])
    (tmp_path / "Ni111_Cu.inp").write_text(re.sub("(?m)^zr:.*$", "", text), "latin-1")
    with pytest.raises(cleed.CleedError, match='"zr: <z_min> <z_max>".*missing'):
        cleed.search(tmp_path / "Ni111_Cu.inp")


def test_examples_of_the_manual(tmp_path, monkeypatch, capsys):
    """Run the Python code of doc/python_package.rst, except plots and the long search."""
    page = (ROOT / "doc" / "python_package.rst").read_text("utf-8")
    blocks = re.findall(r"^\.\. code-block:: python\n\n((?:   .*\n|\n)+)", page, re.M)
    shutil.copytree(NICU, tmp_path / "nicu")
    monkeypatch.chdir(tmp_path / "nicu")
    names = {}
    done = 0
    if "CONTCAR" in page:
        build = pytest.importorskip("ase.build")
        slab = build.fcc111("Ni", (1, 1, 5), a=3.52, vacuum=10)
        build.add_adsorbate(slab, "O", 1.2, "fcc")
        slab.write("CONTCAR", format="vasp")
    for block in blocks:
        if "matplotlib" not in block and "cleed.search(" not in block:
            exec(textwrap.dedent(block), names)  # nosec B102: the examples of our own documentation
            done += 1
    assert (len(blocks), done) == (8, 6)
    output = capsys.readouterr().out.splitlines()
    assert output[0] == re.search(r"# (Atom\(.*\))", page)[1]
    values = [float(word) for word in next(line for line in output if re.match(r"\[.*,.*\]$", line)).strip("[]").split(",")]
    assert any(line.startswith("pb: Ni_BVH") for line in output)  # from_slab
    assert len(values) == 6 and min(values) == values[3]
    assert sum(line.startswith("RFactor(value=0.") for line in output) == 2  # of the files and of the arrays


@pytest.mark.parametrize("both", [True, False])
def test_search_of_the_angles(both, bulk, tmp_path):
    """The best curves need the best angles too."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    surface.lines += ["sa: 1", "it: 0", " IT: 3", "ip: 33"]  # the last line counts
    surface.write(tmp_path / "Ni111_Cu.inp")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "30", "-d", "0.1"])
    assert float(result.bulk["it"]) == pytest.approx(3, abs=1) and float(result.bulk["it"]) != 3
    assert [result.surface[key] for key in ("it", "ip")] == [result.bulk[key] for key in ("it", "ip")]
    result.surface["it"] = result.surface["it"]  # possible, because there is only one line
    curves = cleed.calculate(result.surface, result.bulk)
    np.testing.assert_allclose(curves[1, 0], result.curves[1, 0], rtol=1e-2, atol=1e-6)

    # another search from the result starts with the best structure and the best angles
    result.surface.write(tmp_path / "Ni111_Cu.inp")
    if both:
        result.bulk.write(tmp_path / "Ni111_Cu.bul")
    again = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "1"])
    assert again.r_factors[0] == pytest.approx(result.r_factor, abs=1e-3)  # 0.009 higher with the angles of the start


@pytest.mark.parametrize("lines, angles", [(["it: -10"], (10, 180)), (["it: 10", "ip: 20"], (10, 20)), ([], None)])
def test_angles_which_are_not_searched(lines, angles, bulk, tmp_path):
    """csearch turns the azimuth by 180 degrees instead of a negative angle, and writes it only into the bulk file."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    surface.lines += lines
    surface.write(tmp_path / "Ni111_Cu.inp")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "1"])
    if angles:
        assert (float(result.surface["it"]), float(result.surface["ip"])) == angles
    else:  # nothing new in a file without angles
        assert "it" not in result.surface and "ip" not in result.surface
    result.surface.write(tmp_path / "Ni111_Cu.inp")
    again = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "1"])
    assert again.r_factor == pytest.approx(result.r_factor, abs=1e-3)


def test_beam_which_disappears(bulk, tmp_path):
    """The beam (-2,-1) only exists up to the last energy if the angle is large. The search goes on without it, and such a
    structure never wins."""
    for key, value in {"ef": 200, "es": 3, "lm": 6, "it": 12, "ip": 0}.items():
        bulk[key] = value
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    curves = cleed.calculate(surface, bulk)
    lines = []
    for h, k in ((1, 0), (0, 1), (-2, -1)):
        exists = curves[h, k] > 0
        np.savetxt(tmp_path / f"{h}{k}.dat", np.column_stack([curves.energy, 1000 * curves[h, k]])[exists])
        lines.append(f"ef={h}{k}.dat:ti=({h},{k}):id=1:wt=1.\n")
    assert 5 < np.count_nonzero(exists) < 20
    (tmp_path / "Ni111_Cu.ctr").write_text("".join(lines))
    bulk.write(tmp_path / "Ni111_Cu.bul")
    surface.lines += ["sa: 1", "it: 7", "ip: 0"]
    surface.write(tmp_path / "Ni111_Cu.inp")
    # three heights, theta / 5 degrees and phi / 50 degrees: the last corner is at 2 degrees, the reflected one near 12
    corners = [[0] * 5, [0.05, 0, 0, 0, 0], [0, 0.05, 0, 0, 0], [0, 0, 0.05, 0, 0], [0, 0, 0, 0, 0.02], [0, 0, 0, -1, 0]]
    text = "".join(" ".join(map(str, [0.0, *corner])) + "\n" for corner in corners)
    (tmp_path / "start.ver").write_text("5 6 start\n" + text)
    result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["-v", "start.ver", "--max-evals", "8"])
    # at 7 degrees 8 of its 15 points are lost, at 2 degrees all
    np.testing.assert_allclose(result.r_factors[:5], 10 * 8 / 15, atol=0.2)
    assert result.r_factors[5] > 10
    assert result.r_factor < 0.1 and float(result.bulk["it"]) == pytest.approx(12, abs=1)

    # no structure has this beam: there is a result, but with a warning
    (tmp_path / "Ni111_Cu.ctr").write_text("".join(lines).replace("(-2,-1)", "(-9,-9)"))
    with pytest.warns(cleed.CleedWarning, match="at least one measured beam"):
        result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "1"])
    assert 10 < result.r_factor < 12


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
def test_lost_beams_in_a_scan_of_the_angle(bulk, tmp_path):
    """The measured angle is 10 degrees, and the height of the model is wrong. (2,0) and (1,1) emerge later with a larger
    angle, and from 18 degrees on they do not exist: the other beams fit better at 24 degrees than all at 10 degrees."""
    for key, value in {"ef": 200, "es": 3, "lm": 6, "it": 10, "ip": 0}.items():
        bulk[key] = value
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    curves = cleed.calculate(surface, bulk)
    lines = []
    for h, k in ((1, 0), (0, 1), (-1, 0), (0, -1), (2, 0), (1, 1)):
        exists = curves[h, k] > 0
        np.savetxt(tmp_path / f"{h}{k}.dat", np.column_stack([curves.energy, 1000 * curves[h, k]])[exists])
        lines.append(f"ef={h}{k}.dat:ti=({h},{k}):id=1:wt=1.\n")
    control = tmp_path / "scan.ctr"
    control.write_text("".join(lines))
    surface.lines = [line.replace("6.0900", "5.8000") for line in surface.lines]
    without, counted = [], []
    for angle in (10, 10.5, 11, 12, 13, 14, 17, 24):
        bulk["it"] = angle
        curves = cleed.calculate(surface, bulk)
        without.append(cleed.r_factor(control, curves))
        counted.append(cleed.r_factor(control, curves, options=["-l"]))
        assert counted[-1][2:] == without[-1][2:]  # the same shift and range
    r, r_counted = np.array(without)[:, 0], np.array(counted)[:, 0]
    assert r.argmin() == 7 and r_counted.argmin() == 0
    lost = r_counted - r
    assert lost[0] == 0 and (np.diff(lost) > 0).all() and 20 < lost[-1] < 22


def test_bulk_file_without_angles(bulk, tmp_path):
    """Possible if the angles are 0."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.lines = [line for line in bulk.lines if not line.startswith(("it:", "ip:"))]
    bulk.write(tmp_path / "Ni111_Cu.bul")
    with open(tmp_path / "Ni111_Cu.inp", "a") as file:
        file.write("\nit: 0\n")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "1"])
    assert "it" not in result.surface and "it" not in result.bulk


@pytest.mark.parametrize("method", ["powell", "sa"])
def test_limit_of_evaluations(method, bulk, tmp_path):
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", method=method, options=["--max-evals", "7"])
    assert len(result.r_factors) == 7


def test_scan(bulk, tmp_path):
    """Rough structures decide where the simplex searches start. The result is from exact calculations."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    options = ["--scan-points", "25", "--scan-span", "0.3", "--max-evals", "14"]
    result = cleed.search(tmp_path / "Ni111_Cu.inp", method="scan", options=options)
    log = (tmp_path / "Ni111_Cu.log").read_text("latin-1")
    rough = {tuple(line.split()[2:5]): float(line.split("sum:")[1]) for line in log.splitlines() if line.startswith("scan ")}
    exact = re.findall(r"^#.* par: (\S+) (\S+) (\S+) rf:(\S+)", log, re.M)
    assert len(rough) == 25 and len(result.r_factors) == len(exact) == 14
    assert min(rough, key=rough.get) == exact[0][:3]  # the first search starts from the best rough structure
    assert float(exact[0][3]) != pytest.approx(min(rough.values()), abs=1e-3)  # and calculates it again

    # the best structure, calculated with the settings of the bulk file
    assert [result.bulk[key] for key in ("lm", "ep", "es", "ei")] == [bulk[key] for key in ("lm", "ep", "es", "ei")]
    assert result.r_factor == result.r_factors.min()
    curves = cleed.calculate(result.surface, bulk)
    value = cleed.r_factor(tmp_path / "Ni111_Cu.ctr", curves).value
    assert value == pytest.approx(result.r_factor, abs=1e-3)


def test_first_step_of_powell(bulk, tmp_path):
    """The option -d is the first step along each parameter."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    cleed.search(tmp_path / "Ni111_Cu.inp", method="powell", options=["-d", "0.03", "--max-evals", "3"])
    log = (tmp_path / "Ni111_Cu.log").read_text("latin-1")
    steps = [float(line.split("par:")[1].split()[0]) for line in log.splitlines() if " par:" in line]
    assert steps[:2] == [0, 0.03] and abs(steps[2]) >= 0.03
    assert "largest number of calculations (--max-evals)" in log


def test_result_in_the_log_file(bulk, tmp_path):
    """The last lines of the log file of Powell's method are the best of all calculated structures."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", method="powell", options=["--max-evals", "9"])
    log = (tmp_path / "Ni111_Cu.log").read_text("latin-1")
    trials = [float(line.split("par:")[1].split()[0]) for line in log.splitlines() if " par:" in line]
    assert len(trials) == 9
    best = int(result.r_factors.argmin())
    assert float(re.search(r"rmin = ([0-9.]+)", log)[1]) == pytest.approx(result.r_factors[best], abs=1e-4)  # 4 digits in the log file
    assert float(re.search(r"Optimum parameter set:\n([-0-9.]+) ", log)[1]) == pytest.approx(trials[best], abs=1e-3)


@pytest.mark.parametrize("options, text", [([], None), (["--max-iters", "1"], "iterations (--max-iters)")])
def test_end_of_powell(options, text, bulk, tmp_path):
    """A complete search: all parameters are changed, and the log file only names a limit which was reached."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk["ef"], bulk["es"], bulk["lm"] = 170, 5, 6  # quick
    bulk.write(tmp_path / "Ni111_Cu.bul")
    result = cleed.search(tmp_path / "Ni111_Cu.inp", method="powell", options=options)
    log = (tmp_path / "Ni111_Cu.log").read_text("latin-1")
    trials = np.array([line.split("par:")[1].split()[:3] for line in log.splitlines() if " par:" in line], dtype=float)
    assert len(trials) == len(result.r_factors) and 10 < len(trials) < 200
    assert (np.abs(trials).max(axis=0) >= 0.0999).all()  # the first step of each parameter
    final = [float(word) for word in re.search(r"Optimum parameter set:\n(.*)", log)[1].split()]
    best = trials[result.r_factors == result.r_factors.min()]  # 4 digits, so more than one is possible
    assert np.abs(best - final).max(axis=1).min() < 1e-3
    assert float(re.search(r"rmin = ([0-9.]+)", log)[1]) == pytest.approx(result.r_factors.min(), abs=1e-4)
    assert (f"largest number of {text}" in log) if text else ("has stopped" not in log)


def parameters_of_the_search(folder):
    """The three parameters of each calculation, from the log file."""
    log = (folder / "Ni111_Cu.log").read_text("latin-1")
    lines = re.findall(r"^#\s*\d+ par:(.*?) rf:", log, re.M)
    return np.array([[float(word) for word in line.split()] for line in lines]), log


def test_simulated_annealing(bulk, tmp_path):
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    surface = tmp_path / "Ni111_Cu.inp"
    options = ["-d", "0.05", "--max-evals", "50", "--seed", "3"]
    result = cleed.search(surface, method="sa", options=options)
    parameters, log = parameters_of_the_search(tmp_path)
    assert parameters.shape == (50, 3) and len(result.r_factors) == 50
    assert "=> Best parameter set:" in log and "=> First temperature:" in log

    # the start, then two steps of 0.05 along each parameter: each from one of the points before
    assert np.all(parameters[0] == 0)
    for number in range(1, 7):
        steps = np.abs(parameters[:number] - parameters[number])
        expected = np.where(np.arange(3) == (number - 1) % 3, 0.05, 0)
        assert np.any(np.all(np.abs(steps - expected) < 1.1e-3, axis=1)), number

    # better than the start, and the files belong to the best geometry
    assert result.r_factors.min() < 0.8 * result.r_factors[0]
    value = cleed.r_factor(tmp_path / "Ni111_Cu.ctr", result.curves).value
    assert value == pytest.approx(result.r_factors.min(), abs=1e-3)
    curves = cleed.calculate(result.surface, result.bulk)
    np.testing.assert_allclose(curves[1, 0], result.curves[1, 0], rtol=1e-2, atol=1e-6)

    # the seed decides
    again = cleed.search(surface, method="sa", options=[*options[:3], "8", "--seed", "3"])
    same = cleed.search(surface, method="sa", options=[*options[:3], "8", "--seed", "3"])
    assert len(again.r_factors) == 8 and list(again.r_factors) == list(same.r_factors)
    np.testing.assert_array_equal(parameters_of_the_search(tmp_path)[0][:7], parameters[:7])
    other = cleed.search(surface, method="sa", options=[*options[:3], "8", "--seed", "4"])
    assert list(other.r_factors) != list(same.r_factors)


@pytest.mark.parametrize("step", ["0", "-0.1", "0,1", "text", "nan"])
def test_wrong_first_step(step, bulk, tmp_path):
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    with pytest.raises(cleed.CleedError, match="must be a number above 0"):
        cleed.search(tmp_path / "Ni111_Cu.inp", options=["-d", step])


def test_failed_search_keeps_the_earlier_result(bulk, tmp_path):
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "2"])
    before = {path.name: path.read_bytes() for path in tmp_path.glob("*.?min")}
    assert len(before) == 3
    with pytest.raises(cleed.CleedError):
        cleed.search(tmp_path / "Ni111_Cu.inp", method="unknown")
    assert before == {path.name: path.read_bytes() for path in tmp_path.glob("*.?min")}


def test_curves_which_are_not_used(bulk):
    """At 220 eV and below, two of the five beams have no common energies."""
    curves = cleed.calculate(NICU / "Ni111_Cu.inp", bulk)
    with pytest.warns(cleed.CleedWarning) as record:
        result = cleed.r_factor(NICU / "Ni111_Cu.ctr", curves)
    assert len(record) == 2
    assert all(f"for shift {result.shift:.1f} eV" in str(item.message) for item in record)


def test_no_warnings_for_the_example(curves, recwarn):
    cleed.calculate(NICU / "Ni111_Cu.inp", NICU / "Ni111_Cu.bul")
    cleed.r_factor(NICU / "Ni111_Cu.ctr", curves)
    assert [str(item.message) for item in recwarn] == []


def test_overlayer_close_to_the_bulk(bulk):
    """The warning of the program with its advice arrives in Python."""
    text = (NICU / "Ni111_Cu.inp").read_text("latin-1")
    line = next(line for line in text.splitlines() if line.startswith("po:"))
    words = line.split()
    words[4] = "1.2"
    surface = cleed.InputFile(text.replace(line, " ".join(words)))
    with pytest.warns(cleed.CleedWarning, match="only 1.20 A above the highest bulk atom.* Copy the upper bulk atoms .* 1.50 A or more"):
        cleed.calculate(surface, bulk)


@pytest.mark.parametrize("height, step, number", [(1.3, 0.05, 1), (1.45, 0.6, 0)])
def test_search_close_to_the_bulk(height, step, number, bulk, tmp_path, monkeypatch):
    """The program warns for each trial structure, the search only if the best one is too close to the bulk."""
    messages = []
    run = cleed.programs._run

    def record_messages(*arguments, **options):
        output, errors = run(*arguments, **options)
        messages.extend(re.findall(r"lowest overlayer atom is only ([\d.]+) A above", errors))
        return output, errors

    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    surface.lines[:] = [line.replace("zr: 1.60", "zr: 0.50") for line in surface.lines]
    atom = surface.atoms[-1]
    surface.move(len(surface.atoms) - 1, atom.x, atom.y, height)
    surface.write(tmp_path / "Ni111_Cu.inp")
    monkeypatch.setattr("cleed.programs._run", record_messages)
    with warnings.catch_warnings(record=True) as record:
        warnings.simplefilter("always")
        result = cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "12", "-d", str(step)])
    assert len(messages) > 1  # several trial structures
    texts = [str(item.message) for item in record if "lowest overlayer atom" in str(item.message)]
    assert len(texts) == number
    if number:
        assert f"only {result.surface.atoms[-1].z:.2f} A above" in texts[0]


def test_wrong_vibrations(bulk):
    surface = cleed.InputFile((NICU / "Ni111_Cu.inp").read_text("latin-1").replace("dr3", "dr4"))
    with pytest.warns(cleed.CleedWarning, match="[Cc]ould not interpret input"):
        cleed.calculate(surface, bulk, program="cleed_sym")


@pytest.mark.skipif(os.name == "nt", reason="links need permissions on Windows")
def test_link_to_a_control_file(curves, tmp_path):
    """The experimental files are beside the link."""
    (tmp_path / "x.ctr").symlink_to(NICU / "Ni111_Cu.ctr")
    with pytest.raises(cleed.CleedError):
        cleed.r_factor(tmp_path / "x.ctr", curves)
    for path in NICU.glob("nicu_*"):
        shutil.copy(path, tmp_path)
    assert cleed.r_factor(tmp_path / "x.ctr", curves) == cleed.r_factor(NICU / "Ni111_Cu.ctr", curves)


def test_folder_of_phase_shifts(bulk, monkeypatch, tmp_path):
    for name in ("Cu_BVH.phs", "Ni_BVH.phs"):
        shutil.copy(ROOT / "data" / "phase" / name, tmp_path)
    monkeypatch.setenv("CLEED_PHASE", str(tmp_path / "missing"))
    for program in ("cleed_nsym", "cleed_sym"):
        with pytest.raises(cleed.CleedError, match=r"missing.[CN][ui]_BVH\.phs.*CLEED_PHASE"):
            cleed.calculate(NICU / "Ni111_Cu.inp", bulk, program=program)
    cleed.calculate(NICU / "Ni111_Cu.inp", bulk, phase=tmp_path)


def test_options_reach_the_programs(bulk, curves):
    with pytest.raises(cleed.CleedError):
        cleed.calculate(NICU / "Ni111_Cu.inp", bulk, options=["-i", "missing.inp"])
    normal = cleed.compare(NICU / "Ni111_Cu.ctr", curves)
    smooth = cleed.compare(NICU / "Ni111_Cu.ctr", curves, options=["-v", "20"])
    assert smooth[1].theory.max() < 0.95 * normal[1].theory.max()


def test_program_and_method_of_the_search(bulk, tmp_path, monkeypatch):
    calls = []

    def run(command, cwd=None, env=None):
        calls.append((command, env))
        raise cleed.CleedError("stop")

    monkeypatch.setattr("cleed.programs._run", run)
    with pytest.raises(cleed.CleedError, match="stop"):
        cleed.search(
            tmp_path / "x.inp", method="pso", program="cleed_sym", phase=tmp_path, options=["-d", ".1"]
        )
    ((command, environment),) = calls
    assert command[1:] == ["-i", "x.inp", "-s", "pso", "-d", ".1"]
    assert "cleed_sym" in Path(environment["CSEARCH_LEED"]).name
    assert environment["CLEED_PHASE"] == str(tmp_path)
    # the program for several angles starts another one
    monkeypatch.setenv("CAOI_LEED", "cleed_nsym")
    with pytest.raises(cleed.CleedError, match="stop"):
        cleed.search(tmp_path / "x.inp", program="caoi_leed")
    assert calls[1][1]["CAOI_LEED"] == cleed.find_program("cleed_nsym")
    with pytest.raises(ValueError, match="caoi_leed writes one file for each angle"):
        cleed.calculate(NICU / "Ni111_Cu.inp", bulk, program="caoi_leed")
    assert len(calls) == 2  # nothing was calculated


def test_search_with_the_command_line(bulk, tmp_path, monkeypatch):
    for name in ("CSEARCH_LEED", "CSEARCH_RFAC"):
        monkeypatch.delenv(name, raising=False)
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")
    monkeypatch.chdir(tmp_path)
    assert main(["csearch", "-i", "Ni111_Cu.inp", "--max-evals", "2"]) == 0
    assert (tmp_path / "Ni111_Cu.pmin").exists()


def test_two_searches_in_one_folder(bulk, tmp_path):
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path)
    bulk.write(tmp_path / "Ni111_Cu.bul")

    def run(_):
        try:
            return cleed.search(tmp_path / "Ni111_Cu.inp", options=["--max-evals", "2"])
        except cleed.CleedError as error:
            return str(error)

    with ThreadPoolExecutor(2) as pool:
        results = list(pool.map(run, range(2)))
    assert sum("already a search" in item for item in results if isinstance(item, str)) == 1
    assert isinstance(run(0), cleed.SearchResult)


def test_command_line(capsys):
    assert main([]) == 0
    output = capsys.readouterr().out
    assert "cleed_nsym" in output and "not found" not in output.split("cleed_sym")[0]
    assert main(["rm"]) == 2
    command = [sys.executable, "-m", "cleed", "crfac", "-c", "missing.ctr", "-t", "missing.res"]
    environment = {**os.environ, "PYTHONPATH": str(Path(cleed.__file__).parents[1])}
    assert subprocess.run(command, env=environment, capture_output=True).returncode == 1


@pytest.mark.skipif(os.name == "nt", reason="needs a shell script")
def test_program_which_is_stopped(tmp_path, monkeypatch):
    script = tmp_path / "crfac"
    script.write_text("#!/bin/sh\nkill -ABRT $$\n")
    script.chmod(0o755)
    monkeypatch.setenv("CLEED_BIN", str(tmp_path))
    assert main(["crfac"]) == 128 + signal.SIGABRT
    with pytest.raises(cleed.CleedError, match="SIGABRT"):
        cleed.r_factor(NICU / "Ni111_Cu.ctr", NICU / "Ni111_Cu.ctr")
