"""tools/compare_searches.py"""

import importlib.util
import json
import os
import shutil
from pathlib import Path

import pytest

import cleed

ROOT = Path(__file__).resolve().parents[2]
NICU = ROOT / "examples" / "models" / "nicu"

spec = importlib.util.spec_from_file_location("compare_searches", ROOT / "tools" / "compare_searches.py")
tool = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tool)


def row(text, method):
    return next(line for line in text.splitlines() if line.startswith(method)).split()


def test_table():
    runs = [
        ("simplex", [0.9, 0.4, 0.105, 0.1]),  # found with the third structure
        ("simplex", [0.8, 0.108]),  # found with the second one
        ("simplex", [0.7, 0.5, 0.3]),  # another minimum
        ("de", [0.7, 0.2, 0.6]),
    ]
    text = tool.table([{"method": method, "r_factors": values} for method, values in runs], tolerance=0.01)
    assert text.startswith("best R factor: 0.1000\n")
    assert row(text, "simplex") == ["simplex", "2", "of", "3", "0.1080", "0.3000", "2", "3"]
    assert row(text, "de") == ["de", "0", "of", "1", "0.2000", "0.2000", "-", "3"]


@pytest.fixture
def structure(tmp_path):
    folder = tmp_path / "input"
    shutil.copytree(NICU, folder)
    bulk = cleed.InputFile.read(folder / "Ni111_Cu.bul")
    bulk["ef"], bulk["es"], bulk["lm"] = 170, 5, 6  # quick
    bulk.write(folder / "Ni111_Cu.bul")
    return folder / "Ni111_Cu.inp"


def test_search_methods_have_the_same_starts(structure, tmp_path, monkeypatch, capsys):
    monkeypatch.setenv("CLEED_PHASE", os.environ.get("CLEED_PHASE", str(ROOT / "data" / "phase")))
    monkeypatch.setenv("CLEED_THREADS", "2")
    before = {path.name: path.read_bytes() for path in structure.parent.iterdir()}
    output = tmp_path / "step-0.1"  # not a file name with the ending ".1"
    tool.main(
        [str(structure), "--methods", "simplex,powell,de", "--starts", "2", "--evaluations", "5"]
        + ["--step", "0.1", "--jobs", "2", "--output", str(output)]
    )
    results = json.loads(Path(f"{output}.json").read_text())
    assert [(run["method"], run["seed"]) for run in results] == [
        (method, seed) for seed in (1, 2) for method in ("simplex", "powell", "de")
    ]
    assert all(len(run["r_factors"]) == 5 for run in results)
    first = {(run["method"], run["seed"]): run["r_factors"][0] for run in results}
    assert first["simplex", 1] == first["powell", 1] != first["simplex", 2] == first["powell", 2]
    assert "2" == row(capsys.readouterr().out, "de")[3]
    assert {path.name: path.read_bytes() for path in structure.parent.iterdir()} == before


def test_repeated_search(tmp_path, monkeypatch):
    """Again from places near the first start, until all structures are used."""
    starts, limits, lengths = [], [], iter([6, 9, 7])

    def search(path, method, options):
        assert method == "simplex"
        starts.append([atom.z for atom in cleed.InputFile.read(path).atoms])
        limits.append(int(options[options.index("--max-evals") + 1]))
        return type("Result", (), {"r_factors": [0.5] * next(lengths)})()

    monkeypatch.setattr(tool.cleed, "search", search)
    result = tool.search(NICU / "Ni111_Cu.inp", "repeated", 1, 20, 0.2, 0.1)
    assert limits == [20, 14, 5] and result["searches"] == 3 and len(result["r_factors"]) == 20
    zero = [atom.z for atom in cleed.InputFile.read(NICU / "Ni111_Cu.inp").atoms]
    first = [a - b for a, b in zip(starts[0], zero)]
    assert max(map(abs, first)) <= 0.2001 and min(map(abs, first)) > 0
    for other in starts[1:]:  # near the first start, not near the structure in the file
        assert 0 < max(abs(a - b) for a, b in zip(other, starts[0])) <= 0.2001
    assert starts[1] != starts[2]

    lengths = iter([6])
    result = tool.search(NICU / "Ni111_Cu.inp", "simplex", 1, 20, 0.2, 0.1)
    assert starts[-1] == starts[0] and result["searches"] == 1 and len(result["r_factors"]) == 6


@pytest.mark.parametrize("options, text", [(["--methods", "simplex,ga"], "unknown method: ga"), (["--starts", "0"], "at least 1")])
def test_wrong_options(options, text, capsys):
    with pytest.raises(SystemExit):
        tool.main([str(NICU / "Ni111_Cu.inp"), *options])
    assert text in capsys.readouterr().err
