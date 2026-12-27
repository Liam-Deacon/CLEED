"""Which programs are used: those of CLEED_BIN, of the package, or of PATH. And the commands in the terminal."""

import os
import shutil
import signal
import subprocess
import sys
import sysconfig
import warnings
from pathlib import Path

import cleed
import pytest
from cleed import _commands
from cleed.__main__ import main
from cleed.programs import PROGRAMS, environment_for, packaged_program

ROOT = Path(__file__).resolve().parents[2]
NICU = ROOT / "examples" / "models" / "nicu"
SUFFIX = ".exe" if os.name == "nt" else ""
COMMANDS = [name for name in PROGRAMS if name != "mkiv"]  # it needs libtiff

needs_programs = pytest.mark.skipif(packaged_program("cleed_nsym") is None, reason="the package has no programs")


def make_program(folder, name):
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / (name + SUFFIX)
    path.write_text("#!/bin/sh\necho another CLEED >&2\nexit 3\n")
    path.chmod(0o755)
    return str(path)


@pytest.fixture
def places(tmp_path, monkeypatch):
    """The same program in all three places."""
    monkeypatch.setattr(cleed, "__path__", [str(tmp_path / "package")])
    monkeypatch.setenv("CLEED_BIN", str(tmp_path / "chosen"))
    monkeypatch.setenv("PATH", str(tmp_path / "path"))
    folders = {"CLEED_BIN": "chosen", "package": "package/_programs/bin", "PATH": "path"}
    return {place: make_program(tmp_path / folder, "cleed_nsym") for place, folder in folders.items()}


def test_order(places, monkeypatch):
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        assert cleed.find_program("cleed_nsym") == places["CLEED_BIN"]
        monkeypatch.delenv("CLEED_BIN")
        assert cleed.find_program("cleed_nsym") == places["package"]
        os.remove(places["package"])
        assert os.path.samefile(cleed.find_program("cleed_nsym"), places["PATH"])  # Windows: cleed_nsym.EXE
    os.remove(places["PATH"])
    with pytest.raises(cleed.CleedError, match="PATH"):
        cleed.find_program("cleed_nsym")


def test_another_cleed_is_not_used_without_a_word(places, monkeypatch, tmp_path, capsys):
    monkeypatch.delenv("CLEED_BIN")
    mkiv = make_program(tmp_path / "path", "mkiv")
    with pytest.warns(cleed.CleedWarning, match="mkiv is not in the Python package"):
        assert os.path.samefile(cleed.find_program("mkiv"), mkiv)
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        assert main([]) == 0
    assert os.path.normcase(mkiv) in os.path.normcase(capsys.readouterr().out)


def test_programs_of_the_search(places, monkeypatch, tmp_path, capsys):
    crfac = make_program(tmp_path / "package" / "_programs" / "bin", "crfac")

    def started(program="csearch", **variables):
        environment = environment_for(program, places["package"], packaged_program, **variables)
        return {name: value for name, value in environment.items() if name.startswith(("CSEARCH_", "CAOI_"))}

    own = {"CSEARCH_LEED": places["package"], "CSEARCH_RFAC": crfac}
    assert started() == own
    assert started(CSEARCH_LEED="cleed_nsym", CSEARCH_RFAC="crfac" + SUFFIX) == own
    # the commands of this environment, for example from "export CSEARCH_LEED=$(which cleed_nsym)"
    monkeypatch.setattr(sys, "argv", [str(tmp_path / "scripts" / "csearch")])
    assert started(CSEARCH_LEED=str(tmp_path / "scripts" / ("cleed_nsym" + SUFFIX))) == own
    assert started(CSEARCH_LEED=places["package"]) == own
    assert capsys.readouterr().err == ""
    # programs of the user
    assert started(CSEARCH_RFAC="old-rfac") == {**own, "CSEARCH_RFAC": "old-rfac"}
    assert capsys.readouterr().err == "csearch: CSEARCH_RFAC is old-rfac, not the program of the Python package\n"
    assert started(CSEARCH_LEED=places["PATH"]) == {**own, "CSEARCH_LEED": places["PATH"]}
    assert "CSEARCH_LEED is " + places["PATH"] in capsys.readouterr().err

    assert started("crfac", CSEARCH_LEED=places["PATH"]) == {"CSEARCH_LEED": places["PATH"]}
    assert started("caoi_leed") == {}
    caoi = make_program(tmp_path / "package" / "_programs" / "bin", "caoi_leed")
    assert started("caoi_leed", CAOI_LEED="cleed_nsym") == {"CAOI_LEED": places["package"]}
    assert started(CSEARCH_LEED="caoi_leed", CAOI_LEED="cleed_nsym") == {
        **own, "CSEARCH_LEED": caoi, "CAOI_LEED": places["package"]}
    assert capsys.readouterr().err == ""


def test_program_which_would_start_itself(places, monkeypatch, tmp_path, capsys):
    make_program(tmp_path / "package" / "_programs" / "bin", "csearch")
    for value in ("csearch", places["PATH"].replace("cleed_nsym", "csearch"), "caoi_leed"):
        monkeypatch.setenv("CSEARCH_LEED", value)
        monkeypatch.setenv("CAOI_LEED", "csearch")
        assert _commands.csearch() == 1
        assert "so csearch would start itself" in capsys.readouterr().err


@pytest.mark.skipif(os.name == "nt", reason="these characters are not possible in a file name, or have no meaning")
def test_folder_with_special_characters(monkeypatch, tmp_path):
    """The programs put the path between quotation marks."""
    monkeypatch.setattr(cleed, "__path__", [str(tmp_path / 'a $HOME `pwd` "b" \\')])
    program = make_program(tmp_path / 'a $HOME `pwd` "b" \\' / "_programs" / "bin", "cleed_nsym")
    environment = environment_for("csearch", program, packaged_program)
    assert subprocess.run(f'"{environment["CSEARCH_LEED"]}"', shell=True, stderr=subprocess.DEVNULL).returncode == 3


def test_place_of_the_runtime_library(places):
    """On Windows the programs need vcruntime140.dll, which is beside python.exe."""
    path = environment_for("crfac", places["package"], packaged_program)["PATH"]
    if os.name == "nt":
        assert path == os.environ["PATH"] + os.pathsep + sys.base_prefix
        assert all(Path(sys.base_prefix, name).is_file() for name in ("vcruntime140.dll", "vcruntime140_1.dll"))
    else:
        assert path == os.environ["PATH"]


def test_command_without_its_program(places, monkeypatch, capsys):
    """It must not start itself, although it is in PATH and perhaps in CLEED_BIN."""
    os.remove(places["package"])
    assert _commands.cleed_nsym() == 127
    assert "cleed_nsym is not in this installation" in capsys.readouterr().err


def command(name):
    path = shutil.which(name, path=sysconfig.get_path("scripts"))
    assert path, name
    return path


@needs_programs
@pytest.mark.parametrize("name", COMMANDS)
def test_command_is_the_program(name, tmp_path, monkeypatch):
    monkeypatch.setenv("CLEED_BIN", str(tmp_path))
    program = packaged_program(name)
    results = [subprocess.run([path, "-h"], cwd=tmp_path, capture_output=True) for path in (command(name), program)]
    output, direct = [(result.returncode, result.stdout + result.stderr) for result in results]
    assert direct[0] < 2 and direct[1]
    assert output == (direct[0], direct[1].replace(program.encode(), name.encode()))


@needs_programs
@pytest.mark.skipif(os.name == "nt", reason="Windows has no signals for this")
@pytest.mark.parametrize("module", [False, True])
def test_reader_has_stopped(module):
    """For example "patt -h | head -1": Python ignores this signal, the programs must not."""
    reading, writing = os.pipe()
    os.close(reading)
    with open(writing, "wb") as pipe:
        start = [sys.executable, "-m", "cleed", "patt"] if module else [command("patt")]
        status = subprocess.run([*start, "-h"], stdout=pipe).returncode
    assert status == (128 + signal.SIGPIPE if module else -signal.SIGPIPE)


@needs_programs
def test_search_in_the_terminal(tmp_path, monkeypatch):
    """Another CLEED in PATH, and the variables as the documentation of csearch sets them."""
    for name in COMMANDS:
        make_program(tmp_path / "path", name)
    work = tmp_path / "with blank and ä"
    shutil.copytree(NICU, work)
    bulk = cleed.InputFile.read(work / "Ni111_Cu.bul")
    bulk["ef"] = 150
    bulk.write(work / "Ni111_Cu.bul")
    monkeypatch.setenv("PATH", str(tmp_path / "path") + os.pathsep + os.environ["PATH"])
    monkeypatch.setenv("CLEED_PHASE", str(ROOT / "data" / "phase"))
    for names in ({}, {"CSEARCH_LEED": "cleed_nsym", "CSEARCH_RFAC": "crfac"}):
        result = subprocess.run([command("csearch"), "-i", "Ni111_Cu.inp", "--max-evals", "2"], cwd=work,
                                env={**os.environ, **names}, capture_output=True, text=True)
        assert result.returncode == 0, result.stderr
        assert "another CLEED" not in result.stderr
        assert " rf:" in (work / "Ni111_Cu.log").read_text("latin-1")


@needs_programs
def test_phase_shifts_of_the_package(tmp_path, monkeypatch):
    for name in ("CLEED_PHASE", "CLEED_BIN"):
        monkeypatch.delenv(name, raising=False)
    (tmp_path / "zno.bul").write_text("c: ZnO\na1: 3.25 0 0\na2: -1.625 2.8146 0\na3: 0 0 -5.207\nm1: 1 0\nm2: 0 1\n"
                                      "vr: -10\nvi: 4\npb: Zn 0 0 0 dr1 0.05\nei: 50\nef: 60\nes: 5\nit: 0\nip: 0\n"
                                      "ep: 1.e-2\nlm: 6\n")
    (tmp_path / "zno.inp").write_text("po: Zn 0 0 3 dr1 0.05\n")
    subprocess.run([command("cleed_nsym"), "-i", "zno.inp", "-b", "zno.bul", "-o", "zno.res"], cwd=tmp_path,
                   check=True, capture_output=True)
    np_result = cleed.Curves.read(tmp_path / "zno.res")
    assert list(np_result.energy) == [50, 55, 60]
    assert (cleed.calculate(tmp_path / "zno.inp", tmp_path / "zno.bul").intensity == np_result.intensity).all()
