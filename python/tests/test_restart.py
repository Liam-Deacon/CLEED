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
    monkeypatch.setenv("CLEED_PHASE", "phase")
    monkeypatch.chdir(folder)
    return folder


def check(*options):
    return main(["restart", "x.inp", *options])


def change(path, before, after):
    text = path.read_text()
    assert before in text
    path.write_text(text.replace(before, after))


def test_old_file_and_new_record(project, capsys):
    record = project / "x.ver.json"
    assert check() == 3
    assert "unverified" in capsys.readouterr().err
    assert not record.exists()
    assert check("--save") == 0
    saved = record.read_bytes()
    assert check("--save") == 1
    assert record.read_bytes() == saved
    assert json.loads(saved)["schema"] == "cleed.restart/1"
    assert check() == 0
    assert "belongs to this input" in capsys.readouterr().out
    assert (project / "x.ver").read_text() == VERTICES
    change(project / "x.inp", "sa: 0", "sa: 1")
    assert check("--save") == 1
    assert record.read_bytes() == saved
    assert check() == 1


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
    assert check("--save") == 0
    change(project / file, before, after)
    assert check() == 1
    assert message in capsys.readouterr().err


def test_automatic_moves_and_mixed_sites(project, capsys):
    change(project / "x.inp", "spn: 2\n" + MOVES, "sz: 1")
    change(project / "x.inp", "po: A", "PO: A*0.5+C*0.4+vacancy*0.1")
    change(project / "x.bul", "pb: C", "pb: B")
    assert check("--save") == 0
    change(project / "phase/C.phs", "0.7", "0.6")
    change(project / "x.inp", "sz: 1", "sz: 0")
    assert check() == 1
    error = capsys.readouterr().err
    assert "C.phs" in error and "ordered moves" in error


def test_copy_with_new_times(project, tmp_path, monkeypatch):
    assert check("--save") == 0
    copy = shutil.copytree(project, tmp_path / "copy")
    for path in copy.rglob("*"):
        os.utime(path, (1000000000, 1000000000))
    change(copy / "x.ver", "01:02:03", "04:05:06")
    change(copy / "phase/unused.phs", "0.7", "0.1")
    for path in copy.rglob("*"):
        if path.is_file():
            path.write_bytes(path.read_text("latin-1").replace("\n", "\r\n").encode("latin-1"))
    monkeypatch.chdir(copy)
    assert check() == 0


@pytest.mark.skipif(os.name == "nt", reason="absolute phase file names start with /")
def test_moving_absolute_references(project, tmp_path, monkeypatch):
    change(project / "x.inp", " A ", f" {project}/phase/A.phs ")
    change(project / "x.ctr", "ef=beam.iv", f"ef={project}/beam.iv")
    assert check("--save") == 0
    assert str(project) not in (project / "x.ver.json").read_text()
    copy = shutil.copytree(project, tmp_path / "copy")
    for name in ("x.inp", "x.ctr"):
        change(copy / name, str(project), str(copy))
    monkeypatch.chdir(copy)
    assert check() == 0


def test_same_curve_names_in_different_folders(project):
    change(project / "x.ctr", "data/beam 1.iv", "data/beam.iv")
    (project / "data/beam 1.iv").rename(project / "data/beam.iv")
    assert check("--save") == 0
    change(project / "data/beam.iv", "100 3", "100 1")
    assert check() == 1


@pytest.mark.parametrize("broken", [b"{", b"\xff", b"[]", b'{"inputs": {}}', b'{"inputs": null}', None])
def test_bad_record(project, capsys, broken):
    assert check("--save") == 0
    record = project / "x.ver.json"
    if broken is None:
        data = json.loads(record.read_text())
        data["inputs"]["saved vertices"] = 42
        broken = json.dumps(data, indent=2, sort_keys=True).encode()
    record.write_bytes(broken)
    assert check() == 1
    assert "damaged or unsupported restart record" in capsys.readouterr().err
    assert record.read_bytes() == broken


@pytest.mark.parametrize("file", ["x.ver", "x.bul", "x.ctr", "phase/B.phs", "beam.iv"])
def test_missing_file(project, capsys, file):
    assert check("--save") == 0
    (project / file).unlink()
    assert check() == 1
    assert Path(file).name in capsys.readouterr().err


def test_explicit_vertex_file_and_phase_environment(project, monkeypatch, capsys):
    monkeypatch.setenv("CLEED_PHASE", "wrong")
    monkeypatch.setattr(sys, "argv", ["cleed", "restart", "x.inp", "-v", "first.ver", "--save"])
    Path("x.ver").rename("first.ver")
    assert _commands.cleed() == 1
    assert "wrong" in capsys.readouterr().err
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
    assert check("--save") == 0
    assert check() == 0
    change(project / "cristal-é.iv", "50 4", "50 6")
    assert check() == 1
    assert "cristal-é.iv" in capsys.readouterr().err


@pytest.mark.parametrize("text", [
    "", "2 3 x\n0.1 0 0\n", VERTICES.replace("2 3", "2 4"), VERTICES.replace("0.1", "nan"),
])
def test_never_record_a_broken_simplex(project, text, capsys):
    (project / "x.ver").write_text(text)
    assert check("--save") == 1
    assert "invalid vertices" in capsys.readouterr().err
    assert not (project / "x.ver.json").exists()


@pytest.fixture
def single(project):
    Path("x.inp").write_text("po: A 0 0 1\nsz: 1\n")
    Path("x.bul").write_text("pb: A 0 0 0\nit: 0\nip: 0\n")
    Path("x.ctr").write_text("ef=beam.iv:ti=(1,0):wt=1\n")
    Path("x.ver").write_text("1 2\n0.3 0\n0.2 1\n")
    return project


def test_two_search_folders(single, monkeypatch, capsys):
    sub = single / "sub"
    sub.mkdir()
    for name in ("x.inp", "x.bul", "x.ctr", "x.ver", "beam.iv"):
        shutil.copy(single / name, sub)
    shutil.copytree(single / "phase", sub / "phase")
    for name in ("sub/x.inp", "./x.inp", str(single / "x.inp"), "absent.inp"):
        assert main(["restart", name, "--save"]) == 1
        assert "Go to the folder of the search first." in capsys.readouterr().err
    assert not list(single.rglob("*.json"))
    monkeypatch.chdir(sub)
    assert check("--save") == 0
    monkeypatch.chdir(single)
    assert check("--save") == 0
    change(single / "x.bul", "it: 0", "it: 30")
    change(single / "beam.iv", "50 4", "50 9")
    assert main(["restart", "sub/x.inp"]) == 1
    assert "Go to the folder of the search first." in capsys.readouterr().err
    assert check() == 1
    error = capsys.readouterr().err
    assert "angles" in error and "beam.iv" in error
    monkeypatch.chdir(sub)
    assert check() == 0


def test_name_before_first_dot_and_control_comment(single):
    Path("x.inp").rename("x.trial.inp")
    Path("x.ctr").write_text("# note\nef=beam.iv:ti=(1,0) # comment\n")
    assert main(["restart", "x.trial.inp", "--save"]) == 0
    assert Path("x.ver.json").is_file()
    assert main(["restart", "x.trial.inp"]) == 0


def test_phase_directory_of_csearch(single, monkeypatch, capsys):
    programs = single / "install" / "bin"
    programs.mkdir(parents=True)
    for name in ("csearch", "cleed_nsym", "crfac"):
        program = programs / (name + (".exe" if os.name == "nt" else ""))
        program.touch(mode=0o755)
    for variable in ("CLEED_PHASE", "CSEARCH_LEED", "CSEARCH_RFAC"):
        monkeypatch.delenv(variable, raising=False)
    monkeypatch.setenv("CLEED_BIN", str(programs))
    installed = shutil.copytree(single / "phase", programs.parent / "phase")
    assert check("--save") == 1
    assert "set CLEED_PHASE for this search" in capsys.readouterr().err
    assert not Path("x.ver.json").exists()
    monkeypatch.setenv("CLEED_PHASE", str(installed))
    assert check("--save") == 0
    assert check() == 0
    monkeypatch.delenv("CLEED_PHASE")
    assert check() == 1
    assert "set CLEED_PHASE for this search" in capsys.readouterr().err
    change(single / "phase/A.phs", "0.7", "0.8")
    monkeypatch.setenv("CLEED_PHASE", "phase")
    assert check() == 1
    assert "A.phs" in capsys.readouterr().err
    monkeypatch.setenv("CLEED_PHASE", "wrong")
    assert check() == 1
    for args in (["--save"], []):
        with pytest.raises(SystemExit) as error:
            check("--phase", str(installed), *args)
        assert error.value.code == 2


@pytest.mark.parametrize("file,before,after", [
    ("x.inp", "sz: 1", "sz: 1\nsa: 1"),
    ("x.inp", "sz: 1", "sz: -1"),
    ("x.inp", "po:", "PO:"),
    ("phase/A.phs", "0.7", "0.8"),
    ("beam.iv", None, None),
])
def test_single_parameter_changes(single, file, before, after):
    assert check("--save") == 0
    if before is None:
        Path(file).unlink()
    else:
        change(Path(file), before, after)
    assert check() == 1


@pytest.mark.skipif(os.name != "posix", reason="POSIX directory permissions")
def test_read_only_folder(single, capsys):
    mode = single.stat().st_mode
    try:
        single.chmod(0o555)
        if os.access(single, os.W_OK):
            pytest.skip("user can still write to this folder")
        assert check("--save") == 1
        assert "PermissionError" in capsys.readouterr().err
        assert not Path("x.ver.json").exists()
    finally:
        single.chmod(mode)


def test_record_layout_and_changed_entry(single, capsys):
    assert check("--save") == 0
    record = Path("x.ver.json")
    data = json.loads(record.read_text())
    assert set(data) == {"schema", "inputs"}
    record.write_text(json.dumps(data, sort_keys=True))
    assert check() == 0
    data["inputs"]["saved vertices"] = "changed"
    record.write_text(json.dumps(data))
    assert check() == 1
    assert "saved vertices" in capsys.readouterr().err
    data["schema"] = "other"
    record.write_text(json.dumps(data))
    assert check() == 1
    assert "unsupported" in capsys.readouterr().err


@pytest.mark.parametrize("row", [
    "0.3 1_0", "0.3 1e999", "NaN 0", "0.3 infinity", "0.3 name", "0.3_1 0", "0.3 0x1p0",
])
def test_invalid_numbers(single, row, capsys):
    change(Path("x.ver"), "0.3 0", row)
    assert check("--save") == 1
    assert "invalid vertices" in capsys.readouterr().err
    assert not Path("x.ver.json").exists()
    assert check() == 3


def test_vertex_line_must_fit_the_c_buffer(single):
    change(Path("x.ver"), "0.3 0", "0.3 0" + " " * 282)
    assert check("--save") == 1
    assert not Path("x.ver.json").exists()


def test_extra_fields_and_exponents(single):
    Path("x.ver").write_text("# comment\n1 2 extra\n  # skip\n\n.3e+0 0 extra\n+2.E-1-1 extra\n")
    assert check("--save") == 0
    assert check() == 0


def test_carriage_return_between_energy_and_phase(single, capsys):
    phase = single / "phase/A.phs"
    data = b"3 0 eV\n50\n120\n100\n160\n150\n200\n250\n"
    phase.write_bytes(data)
    assert check("--save") == 0
    phase.write_bytes(data.replace(b"\n", b"\r\n"))
    assert check() == 0
    phase.write_bytes(data.replace(b"50\n", b"50\r", 1))
    assert check() == 1
    assert "A.phs" in capsys.readouterr().err


@pytest.mark.parametrize("file", ["x.inp", "x.bul", "x.ctr", "beam.iv", "x.ver"])
def test_lone_carriage_return_is_not_a_line_break(project, file):
    path = project / file
    data = path.read_bytes().replace(b"\r\n", b"\n")
    assert check("--save") == 0
    path.write_bytes(data.replace(b"\n", b"\r", 1))
    assert check() == 1


@pytest.mark.parametrize("file", ["x.inp", "x.bul"])
def test_trailing_blank_line_counts(single, file):
    path = single / file
    assert check("--save") == 0
    path.write_bytes(path.read_bytes() + b"\n")
    assert check() == 1


def test_carriage_return_before_vertex_clock(project):
    path = project / "x.ver"
    assert check("--save") == 0
    path.write_bytes(VERTICES.replace("\nWed", "\rWed").encode())
    assert check() == 1


@pytest.mark.parametrize("surface", ["x.inp", "x.bul"])
def test_each_input_read_once(single, monkeypatch, surface):
    if surface == "x.bul":
        Path("x.bul").write_bytes(Path("x.bul").read_bytes() + Path("x.inp").read_bytes())
    Path("x.ctr").write_text("ef=beam.iv:ti=(1,0)\nef=beam.iv:ti=(0,1)\n")
    read_bytes = Path.read_bytes
    reads = []

    def read(path):
        reads.append(path)
        return read_bytes(path)

    monkeypatch.setattr(Path, "read_bytes", read)
    assert main(["restart", surface, "--save"]) == 0
    files = {surface, "x.bul", "x.ctr", "x.ver", "phase/A.phs", "beam.iv"}
    assert sorted(reads) == sorted(map(Path, files))
    reads.clear()
    assert main(["restart", surface]) == 0
    assert sorted(reads) == sorted(map(Path, [*files, "x.ver.json"]))


@pytest.mark.parametrize("space", ["\t", " \t", "\xa0"])
def test_only_spaces_before_the_name_of_a_curve(single, capsys, space):
    # crfac skips spaces only: any other character belongs to the name of the file.
    Path("x.ctr").write_bytes(f"ef={space}beam.iv:ti=(1,0)\n".encode("latin-1"))
    assert main(["restart", "x.inp", "--save"]) == 1
    assert "only spaces" in capsys.readouterr().err
    assert not Path("x.ver.json").exists()


def test_spaces_and_another_folder_are_no_change(single):
    Path("x.ctr").write_text("ef=  beam.iv:ti=(1,0)\n")
    assert main(["restart", "x.inp", "--save"]) == 0
    (single / "curves").mkdir()
    shutil.copy("beam.iv", "curves")
    Path("x.ctr").write_text("ef=  curves/beam.iv:ti=(1,0)\n")
    assert main(["restart", "x.inp"]) == 0
