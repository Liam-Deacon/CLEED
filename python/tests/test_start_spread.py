"""Invented fit records only. No solver or R factor calculation."""
import json
import os
import runpy
import subprocess
import sys
from pathlib import Path
from textwrap import dedent

import numpy as np
import pytest

from cleed import InputFile, errors
from cleed.fitting import Beam, End, Group, Parameter, Result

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
    header = "Atom Axis Largest difference (Å) Start At a bound"
    lines = [" ".join(line.split()) for line in text.splitlines()]
    return lines[lines.index(header) + 1:]


def _cli(folder, *args):
    return subprocess.run([sys.executable, "-X", "utf8", str(SCRIPT), *args], cwd=folder, capture_output=True,
                          encoding="utf-8", env={**os.environ, "PYTHONPATH": str(Path(errors.__file__).parents[1])})


def test_one_rise(tmp_path, capsys, monkeypatch):
    """0.10 sqrt(8 × 4 / 800) = 0.02. Compare components in Å to the best completed start."""
    a = _save(tmp_path / "a", _record(_end(-0.8, 0.03, "ValueError: stopped"), _end()))
    b = _save(tmp_path / "b", _record(_end(0.04, 0.119), _end(-0.03, 0.12), _end(-1, 0.121)))
    calls = []
    variance = errors.variance

    def rise(*args):
        calls.append(args)
        return variance(*args)

    monkeypatch.setattr(errors, "variance", rise)
    spread([a, b], 800)
    assert calls == [(0.1, 4, 800)]
    text = capsys.readouterr().out
    assert "Solver example/1 | No alignment" in text and "a#1 ValueError: stopped" in text
    assert f"Best {a}#2 R=0.1, limit=0.12" in text
    assert f"inside {b}#1 R=0.119" in text and f"inside {b}#2 R=0.12" in text
    assert f"outside {b}#3 R=0.121" in text
    assert _table(text) == [f"0 X x 0.04 {b}#1 start", f"1 X x 0.02 {b}#1 start",
                            "The difference is below 0.02 Å in 4 of 6 coordinates."]
    spread([b, a], 800)
    assert capsys.readouterr().out == text


def test_guide(tmp_path):
    """Run the guide command on invented coordinates in Å and compare its entire output."""
    r = _record(_end(), _end(0.04, 0.119))
    r["groups"][0]["terms"][1][2] = -0.25
    _save(tmp_path / "fit.json", r)
    page = (ROOT / "doc" / "start_spread.rst").read_text(encoding="utf-8")
    command, output = dedent(page.split("::\n\n")[1].split("\n\n")[0]).split("\n", 1)
    assert command == "$ python examples/start_spread.py --span 800 fit.json"
    result = _cli(tmp_path, "--span", "800", "fit.json")
    assert result.returncode == 0, result.stderr
    assert result.stdout == output + "\n"


def test_cli_files(tmp_path):
    """A positive finite span in eV is mandatory. Report input problems without a traceback."""
    _save(tmp_path / "a", _record(_end()))
    b = _save(tmp_path / "b", _record(_end(0.04, 0.119)))
    result = _cli(tmp_path, "--span", "800", "b", "a")
    assert result.returncode == 0 and "Best a#1" in result.stdout and "inside b#1" in result.stdout
    _save(b, dict(_record(_end()), vi=5))
    for args, message in [(("a",), "--span"), (("--span", "nan", "a"), "span"), (("--span", "800", "a", "b"), "vi")]:
        result = _cli(tmp_path, *args)
        assert result.returncode != 0 and message in result.stderr and "Traceback" not in result.stderr


def test_insufficient(tmp_path, capsys):
    """Preserve every stop reason without reporting a fictitious zero in Å."""
    run = _record(_end(), _end(-1, 0.01, "budget"), End(None, None, 0, "interrupted"), _end(reason="early"))
    path = _save(tmp_path / "fit", run)
    spread([path], 800)
    text = capsys.readouterr().out
    assert all(word in text for word in ("#2 budget", "#3 interrupted", "#4 early", "insufficient"))
    assert "Best" not in text and "Å" not in text
    spread([_save(path, _record(_end(), _end(-1, 0.121)))], 800)
    text = capsys.readouterr().out
    assert "outside" in text and "insufficient" in text and "Å" not in text
    spread([_save(path, _record(_end(reason="interrupted")))], 800)
    text = capsys.readouterr().out
    assert "Solver example/1" in text and "interrupted" in text and "insufficient" in text


def test_translation_and_identity(tmp_path, capsys):
    """Only the supplied shift in Å cancels a displacement. Identity wins for the other endpoint."""
    r = _record(_end(), _end(-1), _end(0.04))
    r["groups"][0]["terms"][1][2] = 1
    path = _save(tmp_path / "a", r)
    operations = [(IDENTITY, [1, 0], [0, 1])]
    spread([path], 800)
    assert _table(capsys.readouterr().out)[0] == f"0 X x 1 {path}#2 neither"
    spread([path], 800, operations)
    assert _table(capsys.readouterr().out)[0] == f"0 X x 0.04 {path}#3 start"
    r["ends"].pop()
    r["driver"]["starts"].pop()
    spread([_save(path, r)], 800, operations)
    text = capsys.readouterr().out
    assert "Supplied alignment" in text
    assert _table(text) == ["The difference is below 0.02 Å in 6 of 6 coordinates."]
    atoms = InputFile(r["surface"]).atoms
    _, (image, _) = example["_images"](r, [-1], atoms, operations)
    np.testing.assert_allclose(image, [[0, 0, 0], [1, 0, 0]], atol=1e-9, rtol=0)


def test_one_operation_per_structure(tmp_path, capsys):
    """Map like atoms and carry the bound with a rotation of displacement in Å."""
    r = _record(_end(-0.96), _end(0.04, 0.11))
    r["surface"] = "po: X 0 0 0\npo: X 0 1 0\n"
    r["parameters"][0]["value"] = -0.96
    r["groups"][0].update(relative=True, terms=[[0, "x", 1.04], [1, "y", -1]])
    path = _save(tmp_path / "fit", r)
    spread([path], 800, [([[0, -1], [1, 0]], [0, 0], [1, 0])])
    assert _table(capsys.readouterr().out) == [f"1 X y 0.04 {path}#2 start",
                                              "The difference is below 0.02 Å in 5 of 6 coordinates."]
    r["groups"][0]["terms"] = [[0, "x", 1]]
    spread([_save(path, r)], 800, [(IDENTITY, [-1, 0], [0, 1])])
    assert _table(capsys.readouterr().out)[0] == f"0 X x 1 {path}#2 start"  # tie goes to identity


@pytest.mark.parametrize("matrix,shift,order", [
    (IDENTITY, [0, 0], [0, 0]), (IDENTITY, [0, 0], [1, 0]), (IDENTITY, [0, 0], [0.0, 1]),
    (IDENTITY, [0, float("nan")], [0, 1]), ([[2, 0], [0, 1]], [0, 0], [0, 1]),
])
def test_bad_operation(tmp_path, matrix, shift, order):
    """Reject invalid maps, shifts in Å and exchanges of unlike atoms."""
    r = _record(_end(), _end(-1))
    r["surface"] = "po: X 0 0 0\npo: Y 1 0 0\n"
    with pytest.raises(ValueError, match="order|matrix|shift"):
        spread([_save(tmp_path / "fit", r)], 800, [(matrix, shift, order)])


@pytest.mark.parametrize("span", [None, True, "800", 0, -1, float("nan"), float("inf")])
def test_span(tmp_path, span):
    """Reject invalid total energy spans in eV before using the rise."""
    with pytest.raises(ValueError, match="span"):
        spread([_save(tmp_path / "fit", _record(_end(), _end(-1)))], span)


def test_beam_counts(tmp_path):
    """The same total of 801 samples hides unequal coverage for each beam."""
    paths = []
    for k in (400, 401):
        r = _record(_end())
        r["reference"].update(beams=[[1, 0], [0, 1]], intensity=[[2, 4], [3, 2], [1, 3]])
        r["beams"] = [dict(r["beams"][0], beam=name, points=n) for name, n in (("(1,0)", k), ("(0,1)", 801 - k))]
        paths.append(_save(tmp_path / str(k), r))
    with pytest.raises(ValueError, match=r"beams\.points"):
        spread(paths, 800)


def test_control_snapshot(tmp_path, capsys):
    """Detect changed intensities on the same measured energy grid in eV."""
    a, b = tmp_path / "a", tmp_path / "b"
    for path, x in [(a, 0.04), (b, 0.02)]:
        r = _record(_end(x))
        r["reference"] = dict(control="ef=sample ti=(1,0)", files={"sample": "50 2\n450 3\n850 1\n"})
        r["crfac_sha256"] = r.pop("core_sha256")
        _save(path, r)
    spread([a, b], 800)
    assert _table(capsys.readouterr().out)[0] == f"0 X x 0.02 {b}#1 best"
    r["reference"]["files"]["sample"] = "50 2\n450 4\n850 1\n"
    with pytest.raises(ValueError, match="reference"):
        spread([a, _save(b, r)], 800)


def test_small_changes(tmp_path, capsys):
    """Only the component reaching exactly 0.02 Å belongs in the table."""
    entry = _record(_end(-0.12), _end(-0.1, 0.11))
    entry["surface"] = "po: Cu 0 0 0\npo: O 1 0 0\n"
    path = _save(tmp_path / "end.json", entry)
    spread(path, 800)
    assert _table(capsys.readouterr().out) == [f"0 Cu x 0.02 {path}#2 neither",
                                              "The difference is below 0.02 Å in 5 of 6 coordinates."]
    entry["ends"][1]["values"] = [-0.100001]
    spread(str(_save(path, entry)), 800)
    assert _table(capsys.readouterr().out) == ["The difference is below 0.02 Å in 6 of 6 coordinates."]


@pytest.mark.parametrize("field,key,value", [
    ("reference", "energy", [51, 451, 851]), ("beams", "beam", "(0,1)"), ("beams", "weight", 2),
    ("parameters", "bounds", [-3, 2]), ("parameters", "unit", "nm"), ("groups", "terms", [[0, "y", 1]]),
    ("inputs", "bulk", "other"), ("vi", None, 5), ("shift", None, [0, 1, 1]), ("solver", None, "other"),
    ("factor", None, "rs"), ("core_sha256", None, "c" * 64), ("surface", None, "po: X 0 0 0"),
])
def test_mixed_records(tmp_path, field, key, value):
    """Identify changed data or settings including vi in eV and bounds in Å."""
    r = _record(_end())
    other = _record(_end(-1))
    if key:
        target = other[field]
        (target[0] if isinstance(target, list) else target)[key] = value
    else:
        other[field] = value
    label = {"core_sha256": "build", "factor": "rp"}.get(field, field)
    if field == "beams":
        label = "beams.name" if key == "beam" else "beams.weight"
    with pytest.raises(ValueError, match=label):
        spread([_save(tmp_path / "a", r), _save(tmp_path / "b", other)], 800)


@pytest.mark.parametrize("key,value", [("reason", "unknown"), ("calls", 0), ("points", 800),
                                       ("total", float("nan")), ("values", [-3]), ("values", [])])
def test_invalid_end(tmp_path, key, value):
    """Reject incomplete scores or invalid displacements in Å."""
    r = _record(_end(), _end(-1))
    r["ends"][1][key] = value
    with pytest.raises(ValueError):
        spread([_save(tmp_path / "a", r)], 800)


@pytest.mark.parametrize("field", ["vi", "driver", "reference", "beams", "ends", "parameters", "core_sha256", "points"])
def test_incomplete_record(tmp_path, field):
    """No default potential in eV or assumed beam coverage."""
    r = _record(_end(), _end(-1))
    del r[field]
    with pytest.raises(ValueError, match="vi|beams|start|ends|parameters|build|point count"):
        spread([_save(tmp_path / "fit", r)], 800)


def test_fixed_and_limit(tmp_path, capsys):
    """With 4 eV and 128 eV span, one rise is exactly half of R. Fixed positions coincide in Å."""
    r = _record(_end(0, 0.125, "fixed"), _end(0, 0.1875, "fixed"))
    r["parameters"][0].update(fixed=True, bounds=[0, 0])
    r["driver"]["starts"] = [[0], [0]]
    spread([_save(tmp_path / "fit", r)], 128)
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
    spread([path], 800)
    table = _table(capsys.readouterr().out)
    assert f"0 X x 0.041 {path}#2 start" in table and f"0 X z 0.08 {path}#3 neither" in table
