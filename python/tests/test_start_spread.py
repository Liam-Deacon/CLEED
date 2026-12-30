"""Invented curves and fit records. No LEED solver."""
import json
import os
import re
import runpy
import shlex
import subprocess
import sys
from pathlib import Path
from textwrap import dedent

import numpy as np
import pytest

from cleed import CleedWarning, Curves, InputFile, errors
from cleed.fitting import Beam, End, Group, Objective, Parameter, Result, fit

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "examples" / "start_spread.py"
example = runpy.run_path(str(SCRIPT))
spread = example["spread"]
IDENTITY = [[1, 0], [0, 1]]


def _record(*ends):
    setup = dict(schema="cleed.fit/2", surface="po: X 0 0 0\npo: X 1 0 0\n",
                 reference=dict(energy=[50, 450, 850], beams=[(1, 0)], intensity=[[2], [3], [1]]),
                 budget=200, parameters=[Parameter("dx", "angstrom", 0, (-2, 0.04), 0.01)],
                 groups=[Group("dx", [(0, "x", 1), (1, "x", -0.5)])], free=[], vi=4,
                 shift=(0, 0, 1), core_sha256="b" * 64)
    best = min((e for e in ends if e.total is not None), key=lambda e: e.total)
    beam = Beam("(1,0)", best.total, 801, 1, best.total)
    driver = dict(method="simplex", starts=[[-0.1 * i] for i in range(len(ends))], tolerance=1e-5)
    return Result(best.values, "rp", best.total, (beam,), 0, (), sum(e.calls for e in ends), "example/1",
                  {}, setup, driver, ends=ends).to_record()


def _end(x=0, score=0.1, reason="tolerance"):
    return End((x,), score, 12, reason, 801)


def _save(path, record):
    path.write_text(json.dumps(record), encoding="utf-8")
    return path


def _table(text):
    header = "Atom Axis Largest difference (Å) Start"
    lines = [" ".join(line.split()) for line in text.splitlines() if "at its limit" not in line]
    return lines[lines.index(header) + 1:] if header in lines else lines[-1:]


def _path():
    return os.pathsep.join([str(Path(errors.__file__).parents[1]), os.environ.get("PYTHONPATH", "")])


def _cli(folder, *args):
    return subprocess.run([sys.executable, "-X", "utf8", str(SCRIPT), *args], cwd=folder, capture_output=True,
                          encoding="utf-8", env={**os.environ, "PYTHONPATH": _path()})


def test_one_rise(tmp_path, capsys, monkeypatch):
    """0.10 sqrt(8 × 4 / 800) = 0.02. Compare components in Å to the best completed start."""
    record = _record(_end(-0.8, 0.03, "ValueError: stopped"), _end(),
                     _end(0.04, 0.119), _end(-0.03, 0.12), _end(-1, 0.121))
    calls = []
    variance = errors.variance

    def rise(*args):
        calls.append(args)
        return variance(*args)

    monkeypatch.setattr(errors, "variance", rise)
    spread(_save(tmp_path / "a", record), 800)
    assert calls == [(0.1, 4, 800)]
    text = capsys.readouterr().out
    assert "Solver example/1 | No alignment" in text and "#1 ValueError: stopped" in text
    assert "Best #2 R=0.1, limit=0.12" in text
    assert "inside #3 R=0.119" in text and "inside #4 R=0.12" in text
    assert "outside #5 R=0.121" in text
    assert _table(text) == ["0 X x 0.04 #3", "1 X x 0.02 #3",
                            "The difference is below 0.02 Å in 4 of 6 coordinates."]


def test_guide(tmp_path, monkeypatch):
    """Run both parts of the page in an empty folder. Only the difference in x may be another number of Å."""
    page = (ROOT / "doc" / "start_spread.rst").read_text(encoding="utf-8")
    script = dedent(page.split(".. code-block:: python\n\n")[1].split("\n\nThe fit itself")[0])
    command, output = dedent(page.split("source of CLEED::\n\n")[1].split("\n\n")[0]).split("\n", 1)
    monkeypatch.chdir(tmp_path)
    with pytest.warns(CleedWarning, match="different parameter values"):
        exec(script, {})  # nosec B102: the example on our own page
    prompt, python, program, *args = shlex.split(command)
    monkeypatch.setenv("CLEED_SRC", str(ROOT))
    assert (prompt, python, Path(os.path.expandvars(program))) == ("$", "python", SCRIPT)
    result = _cli(tmp_path, *args)
    assert result.returncode == 0, result.stderr
    # Both starts are equally good, so another computer can call the other one the best, with other digits in x.
    assert float(re.search(r"0 X +x +(0\.\d+) ", result.stdout)[1]) > 0.1
    numbers = r"#[12]|(?<= )0\.\d+(?= +#)"
    assert re.sub(numbers, "N", result.stdout).split() == re.sub(numbers, "N", output).split()
    mirror = page.split(".. code-block:: python\n\n")[2]
    result = subprocess.run([sys.executable, "-X", "utf8", "-c", dedent(mirror)], cwd=tmp_path, capture_output=True,
                            encoding="utf-8", env={**os.environ, "PYTHONPATH": _path()})
    assert result.returncode == 0, result.stderr
    assert "Supplied alignment" in result.stdout


def test_cli(tmp_path):
    """Require one record and a finite positive span in eV. Report errors without a traceback."""
    _save(tmp_path / "a", _record(_end(), _end(0.04, 0.119)))
    result = _cli(tmp_path, "--span", "800", "a")
    assert result.returncode == 0 and "Best #1" in result.stdout and "inside #2" in result.stdout
    for args, message in [(("a",), "--span"), (("--span", "nan", "a"), "span"),
                          (("--span", "800", "a", "b"), "unrecognized")]:
        result = _cli(tmp_path, *args)
        assert result.returncode != 0 and message in result.stderr and "Traceback" not in result.stderr


def test_insufficient(tmp_path, capsys):
    """Preserve every stop reason without reporting a fictitious zero in Å."""
    run = _record(_end(), _end(-1, 0.01, "budget"), End(None, None, 0, "interrupted"), _end(reason="early"))
    path = _save(tmp_path / "fit", run)
    spread(path, 800)
    text = capsys.readouterr().out
    assert all(word in text for word in ("#2 budget", "#3 interrupted", "#4 early", "insufficient"))
    assert "Best" not in text and "Å" not in text
    spread(_save(path, _record(_end(), _end(-1, 0.121))), 800)
    text = capsys.readouterr().out
    assert "outside" in text and "insufficient" in text and "Å" not in text
    spread(_save(path, _record(_end(reason="interrupted"))), 800)
    text = capsys.readouterr().out
    assert "Solver example/1" in text and "interrupted" in text and "insufficient" in text


def test_translation_and_identity(tmp_path, capsys):
    """Only the supplied shift in Å cancels a displacement. Identity wins for the other endpoint."""
    r = _record(_end(), _end(-1), _end(0.04))
    r["groups"][0]["terms"][1][2] = 1
    path = _save(tmp_path / "a", r)
    operations = [(IDENTITY, [1, 0], [0, 1])]
    spread(path, 800)
    assert _table(capsys.readouterr().out)[0] == "0 X x 1 #2"
    spread(path, 800, operations)
    assert _table(capsys.readouterr().out)[0] == "0 X x 0.04 #3"
    r["ends"].pop()
    r["driver"]["starts"].pop()
    spread(_save(path, r), 800, operations)
    text = capsys.readouterr().out
    assert "Supplied alignment" in text
    assert _table(text) == ["The difference is below 0.02 Å in 6 of 6 coordinates."]
    atoms = InputFile(r["surface"]).atoms
    _, image = example["_images"](r, [-1], atoms, operations)
    np.testing.assert_allclose(image, [[0, 0, 0], [1, 0, 0]], atol=1e-9, rtol=0)


def test_one_operation_per_structure(tmp_path, capsys):
    """Map like atoms and rotate a displacement in Å."""
    r = _record(_end(-0.96), _end(0.04, 0.11))
    r["surface"] = "po: X 0 0 0\npo: X 0 1 0\n"
    r["parameters"][0]["value"] = -0.96
    r["groups"][0].update(relative=True, terms=[[0, "x", 1.04], [1, "y", -1]])
    path = _save(tmp_path / "fit", r)
    spread(path, 800, [([[0, -1], [1, 0]], [0, 0], [1, 0])])
    assert _table(capsys.readouterr().out) == ["1 X y 0.04 #2",
                                              "The difference is below 0.02 Å in 5 of 6 coordinates."]
    r["groups"][0]["terms"] = [[0, "x", 1]]
    spread(_save(path, r), 800, [(IDENTITY, [-1, 0], [0, 1])])
    assert _table(capsys.readouterr().out)[0] == "0 X x 1 #2"  # tie goes to identity


def test_limits(tmp_path, capsys):
    """Name each parameter in Å which is exactly at a limit in a finished start, never a fixed one."""
    r = _record(_end(0.04), _end(), _end(-2, 0.119), _end(-2, 0.5))
    r["parameters"].append(dict(r["parameters"][0], name="dy", bounds=[0, 0], fixed=True))
    r["groups"].append(dict(parameter="dy", terms=[[0, "y", 1]]))
    for start, end in zip(r["driver"]["starts"], r["ends"]):
        start.append(0)
        end["values"].append(0)
    path = _save(tmp_path / "fit", r)
    turned = [([[0, -1], [1, 0]], [0, 0], [0, 1])]
    for operations in ((), turned):
        spread(path, 800, operations)
        lines = [line for line in capsys.readouterr().out.splitlines() if "limit " in line and line[0] == "#"]
        assert lines == ["#1: dx is at its limit 0.04 angstrom", "#3: dx is at its limit -2 angstrom",
                         "#4: dx is at its limit -2 angstrom"]
    for end in r["ends"][1:]:
        end["reason"] = "budget"
    spread(_save(path, r), 800)
    text = capsys.readouterr().out
    assert "#1: dx is at its limit 0.04 angstrom" in text and "#3: dx" not in text and "insufficient" in text


def test_smallest_r_is_the_best(tmp_path, capsys):
    """Tiny differences of R count too. R = 0 allows no rise."""
    spread(_save(tmp_path / "fit", _record(_end(0.04, 4e-10), _end(0, 0.0), _end(-1, 4.2e-10))), 800)
    text = capsys.readouterr().out
    assert "Best #2 R=0, limit=0 " in text and "outside #1" in text and "outside #3" in text


@pytest.mark.parametrize("matrix,shift,order", [
    (IDENTITY, [0, 0], [0, 0]), (IDENTITY, [0, 0], [1, 0]), (IDENTITY, [0, 0], [0.0, 1]),
    (IDENTITY, [0, float("nan")], [0, 1]), ([[2, 0], [0, 1]], [0, 0], [0, 1]),
])
def test_bad_operation(tmp_path, matrix, shift, order):
    """Reject invalid maps, shifts in Å and exchanges of unlike atoms."""
    r = _record(_end(), _end(-1))
    r["surface"] = "po: X 0 0 0\npo: Y 1 0 0\n"
    with pytest.raises(ValueError, match="order|matrix|shift"):
        spread(_save(tmp_path / "fit", r), 800, [(matrix, shift, order)])


@pytest.mark.parametrize("span", [None, True, "800", 0, -1, float("nan"), float("inf")])
def test_span(tmp_path, span):
    """Reject invalid total energy spans in eV before using the rise."""
    with pytest.raises(ValueError, match="span"):
        spread(_save(tmp_path / "fit", _record(_end(), _end(-1))), span)


def test_separate_fits(tmp_path):
    """40 to 100 and 60 to 120 eV have equal counts but cover different parts of one peak."""
    energy = np.arange(40., 120.5, 0.5)
    reference = Curves(energy, [(1, 0)], 0.15 + 1 / (1 + ((energy[:, None] - 80) / 5) ** 2))

    def short_fit(low):
        grid = energy[(energy >= low) & (energy <= low + 60)]

        def beam(surface, values):
            centre = 80 + 10 * surface.atoms[0].x
            return Curves(grid, [(1, 0)], 0.15 + 1 / (1 + ((grid[:, None] - centre) / 5) ** 2))

        run = Objective(InputFile("po: X 0 0 0"), [Parameter("x", "angstrom", 0, (-1, 1), 0.1)],
                        [Group("x", [(0, "x", 1)])], beam, reference, solver="test/1", inputs={},
                        budget=100, shift=(0, 0, 0.5))
        with pytest.warns(CleedWarning, match="shorter energy range"):
            result = fit(run, [[0.1]])
        assert result.beams[0].points == 121
        return _save(tmp_path / str(low), result.to_record())

    paths = [short_fit(40), short_fit(60)]
    with pytest.raises((TypeError, ValueError)):
        spread(paths, 60)
    assert _cli(tmp_path, "--span", "60", *paths).returncode == 2


def test_control_snapshot(tmp_path, capsys):
    """A fit against a control file is read too. The difference is 0.02 Å."""
    r = _record(_end(0.04), _end(0.02))
    r["reference"] = dict(control="ef=sample ti=(1,0)", files={"sample": "50 2\\n450 3\\n850 1\\n"})
    r["crfac_sha256"] = r.pop("core_sha256")
    spread(_save(tmp_path / "control", r), 800)
    assert _table(capsys.readouterr().out)[0] == "0 X x 0.02 #2"


def test_small_changes(tmp_path, capsys):
    """Only the component reaching exactly 0.02 Å belongs in the table."""
    entry = _record(_end(-0.12), _end(-0.1, 0.11))
    entry["surface"] = "po: Cu 0 0 0\npo: O 1 0 0\n"
    path = _save(tmp_path / "end.json", entry)
    spread(path, 800)
    assert _table(capsys.readouterr().out) == ["0 Cu x 0.02 #2",
                                              "The difference is below 0.02 Å in 5 of 6 coordinates."]
    entry["ends"][1]["values"] = [-0.100001]
    spread(str(_save(path, entry)), 800)
    assert _table(capsys.readouterr().out) == ["The difference is below 0.02 Å in 6 of 6 coordinates."]


def test_solver_setting(tmp_path, capsys):
    """Allow a fixed temperature in K. Reject changes even within bounds, and any variable solver setting."""
    r = _record(_end(), _end(0.04, 0.119))
    r["free"] = ["temperature"]
    temperature = dict(name="temperature", value=300, unit="K", bounds=[200, 400], step=1, fixed=True)
    r["parameters"].append(temperature)
    r["values"].append(300)
    for start, end in zip(r["driver"]["starts"], r["ends"]):
        start.append(300)
        end["values"].append(300)
    path = _save(tmp_path / "fit", r)
    spread(path, 800)
    assert _table(capsys.readouterr().out)[0] == "0 X x 0.04 #2"
    r["ends"][1]["values"][1] = 301
    with pytest.raises(ValueError, match="temperature"):
        spread(_save(path, r), 800)
    r["ends"][1]["values"][1] = 300
    temperature["fixed"] = False
    with pytest.raises(ValueError, match="temperature"):
        spread(_save(path, r), 800)


def test_coordinate_unit(tmp_path):
    """A group that moves atoms must use Å even if its parameter is fixed."""
    r = _record(_end(), _end())
    r["parameters"][0].update(unit="nm", fixed=True)
    with pytest.raises(ValueError, match="angstrom.*dx"):
        spread(_save(tmp_path / "fit", r), 800)


@pytest.mark.parametrize("key,value", [("calls", 0), ("points", 800), ("total", float("nan")),
                                       ("total", -0.1), ("total", 2.1), ("values", [-3]), ("values", [])])
def test_invalid_end(tmp_path, key, value):
    """Reject incomplete scores or invalid displacements in Å."""
    r = _record(_end(), _end(-1))
    r["ends"][1][key] = value
    with pytest.raises(ValueError):
        spread(_save(tmp_path / "a", r), 800)


@pytest.mark.parametrize("field", [
    "vi", "driver", "ends", "parameters", "points", "solver", "free", "groups", "reference", "beams",
])
def test_incomplete_record(tmp_path, field):
    """Require the saved fit settings, potential in eV and point counts."""
    r = _record(_end(), _end(-1))
    del r[field]
    with pytest.raises(KeyError, match=field):
        spread(_save(tmp_path / "fit", r), 800)


@pytest.mark.parametrize("field,value", [("vi", 0), ("vi", float("inf")), ("schema", "cleed.fit/1"), ("factor", "rs")])
def test_wrong_fit(tmp_path, field, value):
    """One Pendry rise requires rp and a positive potential in eV."""
    r = _record(_end(), _end(-1))
    r[field] = value
    with pytest.raises(ValueError, match="rp"):
        spread(_save(tmp_path / "fit", r), 800)


def test_inconsistent_record(tmp_path):
    """Refuse incomplete moves in Å, mismatched starts and inconsistent per-beam counts."""
    path = tmp_path / "fit"
    r = _record(_end(), _end(-1))
    with pytest.raises(ValueError, match="groups"):
        spread(_save(path, dict(r, groups=[])), 800)
    with pytest.raises(ValueError, match="starts"):
        spread(_save(path, dict(r, ends=r["ends"][:1])), 800)
    r["beams"][0]["points"] -= 1
    with pytest.raises(ValueError, match="beams"):
        spread(_save(path, r), 800)


def test_fixed_and_limit(tmp_path, capsys):
    """With 4 eV and 128 eV span, one rise is exactly half of R. Fixed positions coincide in Å."""
    r = _record(_end(0, 0.125, "fixed"), _end(0, 0.1875, "fixed"))
    r["parameters"][0].update(fixed=True, bounds=[0, 0])
    r["driver"]["starts"] = [[0], [0]]
    spread(_save(tmp_path / "fit", r), 128)
    text = capsys.readouterr().out
    assert "limit=0.1875" in text and "inside" in text and "6 of 6 coordinates" in text


def test_separate_coordinates(tmp_path, capsys):
    """Add two changes in Å. The maximum for z comes from a different start than x."""
    r = _record(_end(), _end(0.04, 0.11), _end(-0.01, 0.115))
    r["parameters"].append(dict(r["parameters"][0], name="height", value=1, bounds=[0, 2]))
    r["surface"] = "po: X 0 0 1\npo: X 1 0 0\n"
    r["groups"].append(dict(parameter="height", terms=[[0, "z", 1], [0, "x", 0.1]], relative=False))
    r["values"].append(1)
    for end, start, z in zip(r["ends"], r["driver"]["starts"], [1, 1.01, 1.08]):
        end["values"].append(z)
        start.append(1)
    path = _save(tmp_path / "fit", r)
    spread(path, 800)
    table = _table(capsys.readouterr().out)
    assert "0 X x 0.041 #2" in table and "0 X z 0.08 #3" in table
