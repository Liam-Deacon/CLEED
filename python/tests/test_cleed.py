"""Tests with the real programs. Their folder is CLEED_BIN or PATH."""

import os
import re
import shutil
import signal
import subprocess
import sys
import textwrap
from pathlib import Path

import numpy as np
import pytest

import cleed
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
        assert str(cleed.InputFile.read(path)).split() == text.split(), path


def test_atoms():
    surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
    assert surface.atoms[0] == cleed.Atom("Cu_BVH", 0.0, 0.0, 6.09)
    assert [atom.name for atom in surface.atoms] == ["Cu_BVH", "Ni_BVH", "Ni_BVH"]
    before = str(surface).splitlines()
    surface.move(1, z=-4.1)
    after = str(surface).splitlines()
    assert surface.atoms[1] == cleed.Atom("Ni_BVH", 1.245, -0.7188, -4.1)
    assert [i for i, (a, b) in enumerate(zip(before, after)) if a != b] == [5]
    assert after[5].split() == "po: Ni_BVH 1.2450 -0.7188 -4.100000 dr3 0.025 0.025 0.025".split()
    with pytest.raises(IndexError):
        surface.move(3, z=1)
    with pytest.raises(ValueError):
        surface.move(0, z=float("nan"))


def test_comments_are_no_atoms():
    surface = cleed.InputFile("# po: Ni 0 0 1\npo: Ni 0 0 .5\npo: Ni_a 0. 1e-1 2 dr1 0.1\npo: X 1 2\n")
    assert surface.atoms == [cleed.Atom("Ni", 0, 0, 0.5), cleed.Atom("Ni_a", 0, 0.1, 2)]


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


@pytest.mark.parametrize("text", ["", "#bi 0 0. 0. 0\n", "#bi 0 0. 0. 0\n70. 1. 2.\n"])
def test_incomplete_result_file(text, tmp_path):
    (tmp_path / "x.res").write_text(text)
    with pytest.raises(ValueError):
        cleed.Curves.read(tmp_path / "x.res")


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
    assert len(result) == 5
    for item in result:
        assert item.energy.shape == item.experiment.shape == item.theory.shape
        assert np.all(np.diff(item.energy) > 0)
        assert np.corrcoef(item.experiment, item.theory)[0, 1] > 0.3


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


def test_examples_of_the_manual(tmp_path, monkeypatch, capsys):
    """Run the Python code of doc/python_package.rst, except plots and the long search."""
    page = (ROOT / "doc" / "python_package.rst").read_text("utf-8")
    blocks = re.findall(r"^\.\. code-block:: python\n\n((?:   .*\n|\n)+)", page, re.M)
    shutil.copytree(NICU, tmp_path / "nicu")
    monkeypatch.chdir(tmp_path / "nicu")
    names = {}
    done = 0
    for block in blocks:
        if "matplotlib" not in block and "cleed.search(" not in block:
            exec(textwrap.dedent(block), names)
            done += 1
    assert (len(blocks), done) == (5, 3)
    output = capsys.readouterr().out.splitlines()
    assert output[0] == re.search(r"# (Atom\(.*\))", page)[1]
    values = [float(word) for word in output[-1].strip("[]").split(",")]
    assert len(values) == 6 and min(values) == values[3]


def test_command_line(capsys):
    assert main([]) == 0
    output = capsys.readouterr().out
    assert "cleed_nsym" in output and "not found" not in output.split("cleed_sym")[0]
    assert main(["rm"]) == 2
    command = [sys.executable, "-m", "cleed", "crfac", "-c", "missing.ctr", "-t", "missing.res"]
    environment = {**os.environ, "PYTHONPATH": str(ROOT / "python")}
    assert subprocess.run(command, env=environment, capture_output=True).returncode == 1


@pytest.mark.skipif(os.name == "nt", reason="needs a shell script")
def test_program_which_is_stopped(tmp_path, monkeypatch):
    script = tmp_path / "crfac"
    script.write_text("#!/bin/sh\nkill -ABRT $$\n")
    script.chmod(0o755)
    monkeypatch.setenv("CLEED_BIN", str(tmp_path))
    assert main(["crfac"]) == 128 + signal.SIGABRT
    with pytest.raises(cleed.CleedError, match="status -"):
        cleed.r_factor(NICU / "Ni111_Cu.ctr", NICU / "Ni111_Cu.ctr")
