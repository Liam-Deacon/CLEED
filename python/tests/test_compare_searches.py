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


def heights(path):
    return [atom.z for atom in cleed.InputFile.read(path).atoms]


def test_table():
    runs = [
        ("simplex", [0.9, 0.4, 0.105, 0.1]),  # found with the third structure
        ("simplex", [0.8, None, 0.108]),  # found with the third one, the second was refused
        ("simplex", [0.7, 0.5, 0.3]),  # another minimum
        ("de", [0.7, 0.2, 0.6]),
    ]
    text = tool.table([{"method": method, "values": values} for method, values in runs], tolerance=0.01)
    assert text.startswith("best R factor + penalty: 0.1000\n")
    assert row(text, "simplex") == ["simplex", "2", "of", "3", "0.1080", "0.3000", "3", "3"]
    assert row(text, "de") == ["de", "0", "of", "1", "0.2000", "0.2000", "-", "3"]


def test_log_file(tmp_path):
    """The penalty counts, and refused structures are not left out."""
    log = tmp_path / "x.log"
    log.write_text(
        "=> first line\n"
        "#  1 par: 0.000 -0.100 rf:0.2483 sh: -6.0 rg:0.0000 rt:0.2483  dt: Fri\n"
        "#  2 par: 0.200 0.000 **rfmax: 0.2483** rg:1.5000 rt:1.7483  dt: Fri\n"
        "# 13 par: 0.100 0.000 rf:0.0791 sh: 1.0 rg:0.0774 rt:0.1565  dt: Fri\n"
    )
    assert tool.evaluations(log) == [0.2483, None, 0.1565]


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
    calls, original = [], cleed.search

    def search(path, method, options):
        calls.append((method, options, heights(path)))
        return original(path, method=method, options=options)

    monkeypatch.setattr(tool.cleed, "search", search)
    before = {path.name: path.read_bytes() for path in structure.parent.iterdir()}
    output = tmp_path / "step-0.1"  # not a file name with the ending ".1"
    methods = ("simplex", "powell", "sa", "pso", "de")
    tool.main(
        [str(structure), "--methods", ",".join(methods), "--starts", "2", "--evaluations", "5"]
        + ["--move", "0.3", "--step", "0.1", "--jobs", "2", "--output", str(output)]
    )
    results = json.loads(Path(f"{output}.json").read_text())
    assert [(run["method"], run["seed"]) for run in results] == [(method, seed) for seed in (1, 2) for method in methods]
    assert all(len(run["values"]) == 5 for run in results)
    first = {(run["method"], run["seed"]): run["values"][0] for run in results}
    assert first["simplex", 1] == first["powell", 1] != first["simplex", 2] == first["powell", 2]
    assert "2" == row(capsys.readouterr().out, "de")[3]
    assert {path.name: path.read_bytes() for path in structure.parent.iterdir()} == before
    if importlib.util.find_spec("matplotlib"):
        figure = Path(f"{output}.svg").read_text()
        assert all(f">{tool.METHODS[method]}<" in figure for method in methods) and "repeated" not in figure

    starts = {}
    for method, options, start in calls:
        assert options[:2] == ["-d", "0.1"] and options[4:] == ["--max-evals", "5"]
        starts.setdefault(options[3], {})[method] = start
    assert starts.keys() == {"1", "2"} and starts["1"]["simplex"] != starts["2"]["simplex"]
    for seed in starts:
        assert starts[seed].keys() == set(methods)
        assert all(start == starts[seed]["simplex"] for start in starts[seed].values())
        changes = [a - b for a, b in zip(starts[seed]["simplex"], heights(structure))]
        assert 0 < min(map(abs, changes)) and max(map(abs, changes)) <= 0.3001


def test_equivalent_atoms_stay_together():
    """The three-fold axis of this example needs atoms at the same height."""
    start = cleed.InputFile.read(ROOT / "examples" / "models" / "nio" / "Ni111_2x2O.inp")
    result = tool.moved(start, 0.2, tool.np.random.default_rng(1))
    changes = [after.z - before.z for before, after in zip(start.atoms, result.atoms)]
    assert len(changes) == 9
    assert changes[1:5] == pytest.approx([changes[1]] * 4) and changes[5:] == pytest.approx([changes[5]] * 4)
    assert len({round(changes[i], 3) for i in (0, 1, 5)}) == 3
    assert [(atom.x, atom.y) for atom in start.atoms] == [(atom.x, atom.y) for atom in result.atoms]


class Search:
    """Instead of csearch: writes a .log file with these values, "error" stops with an error after them."""

    def __init__(self, *runs):
        self.runs, self.starts, self.limits = list(runs), [], []

    def __call__(self, path, method, options):
        assert method == "simplex"
        self.starts.append(heights(path))
        self.limits.append(int(options[options.index("--max-evals") + 1]))
        *values, last = self.runs.pop(0)
        lines = [
            f"# {i} par: 0.1 " + (f"rf:{value} rg:0.0 rt:{value} " if value else "**rfmax: 1** rg:2.0 rt:3.0 ")
            for i, value in enumerate(values if last == "error" else [*values, last], 1)
        ]
        path.with_suffix(".log").write_text("\n".join(lines))
        if last == "error":
            raise cleed.CleedError("no geometry")


def test_repeated_search(monkeypatch):
    """Again from places near the first start, until all structures are used, refused ones too."""
    search = Search([0.9, 0.8, None, 0.7], [0.6, 0.5, 0.4], [None, "error"], [0.3, 0.2, 0.1])
    monkeypatch.setattr(tool.cleed, "search", search)
    result = tool.search(NICU / "Ni111_Cu.inp", "repeated", 1, 10, 0.2, 0.1)
    assert search.limits == [10, 6, 3, 2] and result["searches"] == 4
    assert result["values"] == [0.9, 0.8, None, 0.7, 0.6, 0.5, 0.4, None, 0.3, 0.2]  # not more than 10
    first = [a - b for a, b in zip(search.starts[0], heights(NICU / "Ni111_Cu.inp"))]
    assert max(map(abs, first)) <= 0.2001 and min(map(abs, first)) > 0
    for other in search.starts[1:]:  # near the first start, not near the structure in the file
        assert 0 < max(abs(a - b) for a, b in zip(other, search.starts[0])) <= 0.2001
    assert len({tuple(start) for start in search.starts}) == 4

    single = Search([0.9, 0.8])
    monkeypatch.setattr(tool.cleed, "search", single)
    result = tool.search(NICU / "Ni111_Cu.inp", "simplex", 1, 10, 0.2, 0.1)
    assert single.starts[0] == search.starts[0] and result["searches"] == 1 and result["values"] == [0.9, 0.8]


@pytest.mark.parametrize("runs", [[["error"]], [[0.9, "error"]], [[0.9, 0.8], ["error"]]])
def test_failed_search(runs, monkeypatch):
    """Not a table without this search, and no endless loop."""
    monkeypatch.setattr(tool.cleed, "search", Search(*runs))
    with pytest.raises(cleed.CleedError, match="repeated, start 7: no geometry"):
        tool.search(NICU / "Ni111_Cu.inp", "repeated", 7, 10, 0.2, 0.1)


@pytest.mark.parametrize("options, text", [(["--methods", "simplex,ga"], "unknown method: ga"), (["--starts", "0"], "at least 1")])
def test_wrong_options(options, text, capsys):
    with pytest.raises(SystemExit):
        tool.main([str(NICU / "Ni111_Cu.inp"), *options])
    assert text in capsys.readouterr().err
