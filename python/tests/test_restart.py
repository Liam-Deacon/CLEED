"""The optional csearch restart check uses files only."""

import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from cleed import _commands
from cleed.__main__ import main

MOVES = "spp: 0 z 1 0\nspp: 1 z 0 1"
VERTICES = "2 3 x\n0.3 0 0\n0.2 0.1 0\n0.4 0 0.1\nWed Dec 30 01:02:03 2026\n"


@pytest.fixture
def project(tmp_path, monkeypatch):
    def unexpected(*args, **kwargs):
        pytest.fail("checking a restart must not run a program")

    monkeypatch.setattr(subprocess, "Popen", unexpected)
    folder = tmp_path / "project"
    folder.mkdir()
    (folder / "phase").mkdir()
    (folder / "data").mkdir()
    for name in ("A", "B", "C", "unused"):
        (folder / "phase" / f"{name}.phs").write_text("2 0 eV\n50\n0.7\n100\n0.6\n")
    (folder / "x.inp").write_text(
        "# initial positions\npo: A 0 0 2\npo: B 0 0 1\nrm: A 0.4\n"
        f"spn: 2\n{MOVES}\nsa: 0\nrft: rp\nrfr: 7\n"
    )
    (folder / "x.bul").write_text("c: first title\npb: C 0 0 0\nit: 0\nip: 2\nei: 50\nef: 100\n")
    (folder / "x.ctr").write_text(
        "# ef=ignore.iv\nef=data/beam 1.iv:ti=(1,0):wt=1\nti=(0,1):ef=beam.iv:wt=2 # ef=ignore.iv\n"
    )
    (folder / "data" / "beam 1.iv").write_text("50 5\n100 3\n")
    (folder / "beam.iv").write_text("50 4\n100 7\n")
    (folder / "x.ver").write_text(VERTICES)
    return folder


def check(folder, *options):
    return main(["restart", str(folder / "x.inp"), "--phase", str(folder / "phase"), *options])


def change(path, before, after):
    text = path.read_text()
    assert before in text
    path.write_text(text.replace(before, after))


def test_old_file_and_new_record(project, capsys):
    record = project / "x.ver.json"
    assert check(project) == 3
    assert "unverified" in capsys.readouterr().err
    assert not record.exists()
    assert check(project, "--save") == 0
    saved = record.read_bytes()
    assert json.loads(saved)["schema"] == "cleed.restart/1"
    assert check(project) == 0
    assert "belongs to this input" in capsys.readouterr().out
    assert (project / "x.ver").read_text() == VERTICES
    change(project / "x.inp", "sa: 0", "sa: 1")
    assert check(project, "--save") == 1
    assert record.read_bytes() == saved
    assert check(project) == 1


@pytest.mark.parametrize("file, before, after, message", [
    ("x.inp", MOVES, "spp: 0 z 0 1\nspp: 1 z 1 0", "ordered moves"),
    ("x.inp", MOVES, "spp: 1 z 0 1\nspp: 0 z 1 0", "ordered moves"),
    ("x.inp", "sa: 0", "sa: 1", "angles"),
    ("x.bul", "ip: 2", "ip: 3", "angles"),
    ("x.inp", "rp", "rs", "R factor"),
    ("x.inp", "rfr: 7", "rfr: 9", "shift range"),
    ("x.inp", "initial positions", "note", "comments"),
    ("x.bul", "first title", "new title", "title"),
    ("x.bul", "ei: 50", "ei:  50", ".bul"),
    ("phase/A.phs", "0.7", "0.8", "A.phs"),
    ("phase/C.phs", "0.6", "0.5", "C.phs"),
    ("x.ctr", "wt=2", "wt=1", "weights"),
    ("x.ctr", "(1,0)", "(1,1)", "beam selection"),
    ("beam.iv", "50 4", "50 5", "beam.iv"),
    ("data/beam 1.iv", "50 5", "50 6", "beam 1.iv"),
    ("x.ver", "0.2 0.1", "0.2 0.2", "vertices"),
])
def test_changed_input(project, capsys, file, before, after, message):
    assert check(project, "--save") == 0
    change(project / file, before, after)
    assert check(project) == 1
    assert message in capsys.readouterr().err


def test_automatic_moves_and_mixed_sites(project, capsys):
    change(project / "x.inp", "spn: 2\n" + MOVES, "sz: 1")
    change(project / "x.inp", "po: A", "PO: A*0.5+C*0.4+vacancy*0.1")
    change(project / "x.bul", "pb: C", "pb: B")
    assert check(project, "--save") == 0
    change(project / "phase/C.phs", "0.7", "0.6")
    change(project / "x.inp", "sz: 1", "sz: 0")
    assert check(project) == 1
    error = capsys.readouterr().err
    assert "C.phs" in error and "ordered moves" in error


def test_copy_with_new_times(project, tmp_path):
    assert check(project, "--save") == 0
    copy = shutil.copytree(project, tmp_path / "copy")
    for path in copy.rglob("*"):
        os.utime(path, (1000000000, 1000000000))
    change(copy / "x.ver", "01:02:03", "04:05:06")
    change(copy / "phase/unused.phs", "0.7", "0.1")
    surface = copy / "x.inp"
    surface.write_bytes(surface.read_text().replace("\n", "\r\n").encode("ascii"))
    assert check(copy) == 0


@pytest.mark.skipif(os.name == "nt", reason="absolute phase file names start with /")
def test_moving_absolute_references(project, tmp_path):
    change(project / "x.inp", " A ", f" {project}/phase/A.phs ")
    change(project / "x.ctr", "ef=beam.iv", f"ef={project}/beam.iv")
    assert check(project, "--save") == 0
    assert str(project) not in (project / "x.ver.json").read_text()
    copy = shutil.copytree(project, tmp_path / "copy")
    for name in ("x.inp", "x.ctr"):
        change(copy / name, str(project), str(copy))
    assert check(copy) == 0


def test_same_curve_names_in_different_folders(project):
    change(project / "x.ctr", "data/beam 1.iv", "data/beam.iv")
    (project / "data/beam 1.iv").rename(project / "data/beam.iv")
    assert check(project, "--save") == 0
    change(project / "data/beam.iv", "100 3", "100 1")
    assert check(project) == 1


@pytest.mark.parametrize("broken", [b"{", b"\xff", b"[]", b'{"inputs": {}}', b'{"inputs": null}', None])
def test_bad_record(project, capsys, broken):
    assert check(project, "--save") == 0
    record = project / "x.ver.json"
    if broken is None:
        data = json.loads(record.read_text())
        data["inputs"]["saved vertices"] = "0" * 64
        broken = json.dumps(data, indent=2, sort_keys=True).encode()
    record.write_bytes(broken)
    assert check(project) == 1
    assert "damaged or unsupported restart record" in capsys.readouterr().err
    assert record.read_bytes() == broken


@pytest.mark.parametrize("file", ["x.ver", "x.bul", "x.ctr", "phase/B.phs", "beam.iv"])
def test_missing_file(project, capsys, file):
    assert check(project, "--save") == 0
    (project / file).unlink()
    assert check(project) == 1
    assert Path(file).name in capsys.readouterr().err


def test_explicit_vertex_file_and_phase_environment(project, monkeypatch, capsys):
    monkeypatch.chdir(project)
    monkeypatch.setattr(sys, "argv", ["cleed", "restart", "x.inp", "-v", "first.ver", "--save"])
    Path("x.ver").rename("first.ver")
    assert _commands.cleed() == 1
    assert "CLEED_PHASE" in capsys.readouterr().err
    assert not Path("first.ver.json").exists()
    monkeypatch.setenv("CLEED_PHASE", "phase")
    assert _commands.cleed() == 0
    assert Path("first.ver.json").is_file()
    monkeypatch.setattr(sys, "argv", sys.argv[:-1])
    assert _commands.cleed() == 0
    assert "belongs to this input" in capsys.readouterr().out


@pytest.mark.skipif(os.name != "posix", reason="POSIX filenames use the bytes in the input file")
def test_file_names_with_accents(project, capsys):
    for file, old, new in [("x.ctr", "beam.iv", "cristal-é.iv"), ("x.inp", " B ", " Brücke ")]:
        path = project / file
        path.write_bytes(path.read_bytes().replace(old.encode(), os.fsencode(new)))
    (project / "beam.iv").rename(project / "cristal-é.iv")
    (project / "phase/B.phs").rename(project / "phase/Brücke.phs")
    assert check(project, "--save") == 0
    assert check(project) == 0
    change(project / "cristal-é.iv", "50 4", "50 6")
    assert check(project) == 1
    assert "cristal-é.iv" in capsys.readouterr().err


@pytest.mark.parametrize("text", ["", "2 3 x\n0.1 0 0\n", VERTICES.replace("0.1", "nan")])
def test_never_record_a_broken_simplex(project, text, capsys):
    (project / "x.ver").write_text(text)
    assert check(project, "--save") == 1
    assert "invalid vertices" in capsys.readouterr().err
    assert not (project / "x.ver.json").exists()
