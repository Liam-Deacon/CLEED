"""tools/compare_searches.py"""

import importlib.util
import json
import os
import shutil
import types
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
        ("sa", [0.9, 0.111, 0.8]),  # just not near enough
        ("sa", [0.6] * 9),
        ("sa", [0.6] * 9),
    ]
    text = tool.table([{"method": method, "values": values} for method, values in runs], tolerance=0.01)
    assert text.startswith("best R factor + penalty: 0.1000\n")
    assert row(text, "simplex") == ["simplex", "2", "of", "3", "0.1080", "0.3000", "3", "3"]
    assert row(text, "de") == ["de", "0", "of", "1", "0.2000", "0.2000", "-", "3"]
    assert row(text, "sa") == ["sa", "0", "of", "3", "0.6000", "0.6000", "-", "7"]
    # the limit counts as found
    assert row(tool.table([{"method": "sa", "values": [0.5, 0.25]}, {"method": "de", "values": [0.0]}], 0.25), "sa")[1] == "1"


def test_log_file(tmp_path):
    """The penalty counts, and refused structures are not left out."""
    log = tmp_path / "x.log"
    log.write_text(
        "=> first line\n"
        "#  1 par: 0.000 -0.100 rf:0.2483 sh: -6.0 rg:0.0000 rt:0.2483  dt: Fri\n"
        "#  2 par: 0.200 0.000 **rfmax: 0.2483** rg:1.5000 rt:1.7483  dt: Fri\n"
        "# 13 par: 0.100 0.000 rf:0.0791 sh: 1.0 rg:0.0774 rt:0.1565  dt: Fri\n"
        "# 14 par: 0.100 0.000 rf:0.0312 sh: 1.0 rg:1.0002 rt:1.0314  dt: Fri\n"  # calculated, but it cannot be the result
        "# 15 par: 0.100 0.000 **rfmax: 0.2483** rg:1.0000 rt:1.2483  dt: Fri\n"
    )
    assert tool.evaluations(log) == [0.2483, None, 0.1565, None, None]


@pytest.fixture
def structure(tmp_path):
    folder = tmp_path / "input"
    shutil.copytree(NICU, folder)
    bulk = cleed.InputFile.read(folder / "Ni111_Cu.bul")
    bulk["ef"], bulk["es"], bulk["lm"] = 170, 10, 5  # quick
    bulk.write(folder / "Ni111_Cu.bul")
    return folder / "Ni111_Cu.inp"


def test_search_methods_have_the_same_starts(structure, tmp_path, monkeypatch, capsys):
    monkeypatch.setenv("CLEED_PHASE", os.environ.get("CLEED_PHASE", str(ROOT / "data" / "phase")))
    monkeypatch.setenv("CLEED_THREADS", "2")  # the tool sets 1, because the searches run at the same time
    calls, original = [], cleed.search

    def search(path, method, options):
        calls.append((method, options, heights(path)))
        return original(path, method=method, options=options)

    monkeypatch.setattr(tool.cleed, "search", search)
    before = {path.name: path.read_bytes() for path in structure.parent.iterdir()}
    output = tmp_path / "step-0.1"  # not a file name with the ending ".1"
    methods = ("simplex", "powell", "sa", "pso", "de")
    tool.main(
        [str(structure), "--methods", ",".join(methods), "--starts", "2", "--evaluations", "30"]
        + ["--move", "0.3", "--step", "0.1", "--jobs", "2", "--output", str(output)]
    )
    assert os.environ["CLEED_THREADS"] == "1"
    results = json.loads(Path(f"{output}.json").read_text())
    assert [(run["method"], run["seed"]) for run in results] == [(method, seed) for seed in (1, 2) for method in methods]
    assert all(len(run["values"]) == 30 for run in results)  # the first structures of a swarm: 10 for each parameter
    first = {(run["method"], run["seed"]): run["values"][0] for run in results}
    assert first["simplex", 1] == first["powell", 1] != first["simplex", 2] == first["powell", 2]
    assert row(capsys.readouterr().out, "de")[3] == "2"
    assert {path.name: path.read_bytes() for path in structure.parent.iterdir()} == before
    if importlib.util.find_spec("matplotlib"):
        figure = Path(f"{output}.svg").read_text()
        assert all(f">{tool.METHODS[method]}<" in figure for method in methods) and "repeated" not in figure

    starts = {}
    for method, options, start in calls:
        assert options[:2] == ["-d", "0.1"] and options[4:] == ["--max-evals", "30"]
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

    atom = start.atoms[2]
    start.move(2, atom.x, atom.y, atom.z + 0.0005)  # csearch still accepts this
    again = tool.moved(start, 0.2, tool.np.random.default_rng(1))
    assert again.atoms[2].z - result.atoms[2].z == pytest.approx(0.0005)
    assert [atom.z for i, atom in enumerate(again.atoms) if i != 2] == [atom.z for i, atom in enumerate(result.atoms) if i != 2]

    # csearch accepts the last two as one height, whatever the order in the file is. Another element is another height.
    start = cleed.InputFile("".join(f"po: {name} {x} 0 {z} dr1 0.05\n" for x, (name, z) in enumerate(
        [("Ni", 2.0), ("Ni", 2.0102), ("Ni", 2.0098), ("O", 2.0), ("Ni", 2.03)])))
    changes = [after.z - before.z for before, after in zip(start.atoms, tool.moved(start, 0.2, tool.np.random.default_rng(1)).atoms)]
    assert changes[1:3] == pytest.approx([changes[0]] * 2) and len({round(change, 3) for change in changes}) == 3


class Search:
    """Instead of csearch: writes a .log file with these values, "error" stops with an error after them.

    The best structure of the search number n (from 1) has its first atom at the height n, and the best angle of incidence
    is n degrees."""

    def __init__(self, *runs):
        self.runs, self.starts, self.angles, self.limits, self.calls = list(runs), [], [], [], []

    def __call__(self, path, method, options):
        self.options = options
        self.calls.append((method, *options[: options.index("--max-evals")]))
        self.starts.append(heights(path))
        bulk = cleed.InputFile.read(path.with_suffix(".bul"))
        self.angles.append(float(bulk["it"]))
        self.limits.append(int(options[options.index("--max-evals") + 1]))
        *values, last = self.runs.pop(0)
        lines = [
            f"# {i} par: 0.1 " + (f"rf:{value} rg:0.0 rt:{value} " if value is not None else "**rfmax: 1** rg:2.0 rt:3.0 ")
            for i, value in enumerate(values if last == "error" else [*values, last], 1)
        ]
        path.with_suffix(".log").write_text("\n".join(lines))
        if last == "error":
            raise cleed.CleedError("no geometry")
        surface = cleed.InputFile.read(path)
        atom = surface.atoms[0]
        surface.move(0, atom.x, atom.y, float(len(self.starts)))
        bulk["it"] = len(self.starts)
        return types.SimpleNamespace(surface=surface, bulk=bulk)


def test_repeated_search(monkeypatch):
    """Again from places near the first start, until all structures are used, refused ones too."""
    search = Search([0.9, 0.8, None, 0.7], [0.6, 0.5, 0.4], [None, "error"], [0.3, 0.0])
    monkeypatch.setattr(tool.cleed, "search", search)
    result = tool.search(NICU / "Ni111_Cu.inp", "repeated", 1, 10, 0.2, 0.1)
    assert search.limits == [10, 6, 3, 2] and result["searches"] == 4
    assert search.calls == [("simplex", "-d", "0.1", "--seed", "1")] * 4
    assert result["values"] == [0.9, 0.8, None, 0.7, 0.6, 0.5, 0.4, None, 0.3, 0.0]
    first = [a - b for a, b in zip(search.starts[0], heights(NICU / "Ni111_Cu.inp"))]
    assert max(map(abs, first)) <= 0.2001 and min(map(abs, first)) > 0
    for other in search.starts[1:]:  # near the first start, not near the structure in the file
        assert 0 < max(abs(a - b) for a, b in zip(other, search.starts[0])) <= 0.2001
    assert len({tuple(start) for start in search.starts}) == 4

    single = Search([0.9, 0.8])
    monkeypatch.setattr(tool.cleed, "search", single)
    result = tool.search(NICU / "Ni111_Cu.inp", "simplex", 1, 10, 0.2, 0.1)
    assert single.starts[0] == search.starts[0] and result["searches"] == 1 and result["values"] == [0.9, 0.8]


def test_refinement(monkeypatch, capsys):
    """The last structures are for a search from the best structure of all searches before."""
    search = Search([0.9, 0.8, 0.7], [0.6, 0.2], [0.5, 0.4, 0.3], [0.19, 0.18])
    monkeypatch.setattr(tool.cleed, "search", search)
    result = tool.search(NICU / "Ni111_Cu.inp", "repeated", 1, 10, 0.2, 0.1, refine=2)
    assert search.limits == [8, 5, 3, 2] and search.calls[3] == ("simplex", "-d", "0.05")
    assert search.starts[3][0] == 2.0 and search.starts[3][1:] == pytest.approx(search.starts[1][1:], abs=1e-3)
    assert result["values"] == [0.9, 0.8, 0.7, 0.6, 0.2, 0.5, 0.4, 0.3, 0.19, 0.18]

    assert search.angles == [0, 0, 0, 2]  # the refinement also starts from the best angles

    search = Search([0.9, 0.8, 0.7], [0.6, "error"])  # the values count also if the refinement fails
    monkeypatch.setattr(tool.cleed, "search", search)
    result = tool.search(NICU / "Ni111_Cu.inp", "sa", 1, 5, 0.2, 0.1, refine=2)
    assert result["values"] == [0.9, 0.8, 0.7, 0.6] and search.calls[0][0] == "sa"
    assert "sa, start 1, refinement: no geometry" in capsys.readouterr().err


def test_rough_structures_of_the_scan_count(monkeypatch, tmp_path, capsys):
    """They need a part of the time of the other structures, so the scan gets fewer of those."""
    search = Search([0.9, 0.5])
    monkeypatch.setattr(tool.cleed, "search", search)
    result = tool.search(NICU / "Ni111_Cu.inp", "scan", 3, 10, 0.2, 0.1, scan=(11, 0.35))
    assert result["values"] == [None] * 4 + [0.9, 0.5] and search.limits == [6]
    assert search.calls == [("scan", "-d", "0.1", "--seed", "3")] and "--scan-points" in search.options
    assert search.options[-4:] == ["--scan-points", "11", "--scan-span", "0.2"]

    search = Search([0.9, 0.5], [0.45])  # and some of them are for the refinement
    monkeypatch.setattr(tool.cleed, "search", search)
    options = ["--methods", "scan", "--starts", "1", "--evaluations", "20", "--refine", "3", "--jobs", "1"]
    options += ["--scan-points", "10", "--scan-cost", "0.5", "--output", str(tmp_path / "x")]
    tool.main([str(NICU / "Ni111_Cu.inp"), *options])
    assert search.limits == [12, 3] and row(capsys.readouterr().out, "scan")[1:4] == ["1", "of", "1"]

    with pytest.raises(cleed.CleedError, match="no time is left for exact structures after 10 rough ones"):
        tool.search(NICU / "Ni111_Cu.inp", "scan", 1, 5, 0.2, 0.1, scan=(10, 0.5))
    for wrong in (["--scan-cost", "0"], ["--scan-cost", "1.1"], ["--scan-points", "0"]):
        with pytest.raises(SystemExit):
            tool.main([str(NICU / "Ni111_Cu.inp"), *wrong])


def test_too_few_structures(monkeypatch):
    """A swarm always calculates its first structures. More than the others may use would not be fair."""
    monkeypatch.setattr(tool.cleed, "search", Search([0.5] * 30))
    with pytest.raises(cleed.CleedError, match="pso needs at least 30 structures"):
        tool.search(NICU / "Ni111_Cu.inp", "pso", 1, 29, 0.2, 0.1)

    monkeypatch.setattr(tool.cleed, "search", Search([0.5] * 30))  # 20 of the 49 are for the refinement
    with pytest.raises(cleed.CleedError, match="pso needs at least 50 structures"):
        tool.search(NICU / "Ni111_Cu.inp", "pso", 1, 49, 0.2, 0.1, refine=20)


def test_name_with_two_dots(monkeypatch, tmp_path):
    """The bulk file has the name up to the first dot, also for the refinement with the best angles."""
    for path in NICU.iterdir():
        shutil.copy(path, tmp_path / path.name.replace("Ni111_Cu.inp", "Ni111_Cu.v2.inp"))
    angles = []

    def search(path, method, options):
        bulk = cleed.InputFile.read(path.parent / "Ni111_Cu.bul")
        angles.append(float(bulk["it"]))
        (path.parent / "Ni111_Cu.log").write_text("# 1 par: 0.1 rf:0.5 rg:0.0 rt:0.5 ")
        bulk["it"] = 17
        return types.SimpleNamespace(surface=cleed.InputFile.read(path), bulk=bulk)

    monkeypatch.setattr(tool.cleed, "search", search)
    tool.search(tmp_path / "Ni111_Cu.v2.inp", "sa", 1, 5, 0.2, 0.1, refine=2)
    assert angles == [0, 17]


def test_options_of_the_program(monkeypatch, tmp_path, capsys):
    search = Search([0.9, 0.5], [0.4, 0.3], [0.9, 0.35], [0.34, 0.33])
    monkeypatch.setattr(tool.cleed, "search", search)
    options = ["--methods", "sa", "--starts", "2", "--evaluations", "4", "--refine", "2", "--step", "0.3", "--jobs", "1"]
    tool.main([str(NICU / "Ni111_Cu.inp"), *options, "--tolerance", "0.02", "--output", str(tmp_path / "x")])
    assert [call[0] for call in search.calls] == ["sa", "simplex"] * 2 and search.limits == [2, 2, 2, 2]
    assert row(capsys.readouterr().out, "sa")[1:4] == ["1", "of", "2"]  # 0.33 is too far away from 0.30
    results = json.loads((tmp_path / "x.json").read_text())
    assert [run["values"] for run in results] == [[0.9, 0.5, 0.4, 0.3], [0.9, 0.35, 0.34, 0.33]]
    assert all((run["refine"], run["limit"], run["step"]) == (2, 4, 0.3) for run in results)

    monkeypatch.setattr(tool.cleed, "search", Search([0.3], [0.33]))
    options = ["--methods", "sa", "--starts", "2", "--evaluations", "4", "--tolerance", "0.04", "--jobs", "1"]
    tool.main([str(NICU / "Ni111_Cu.inp"), *options, "--output", str(tmp_path / "x")])
    assert row(capsys.readouterr().out, "sa")[1:4] == ["2", "of", "2"]


def test_title_of_the_figure(tmp_path):
    pytest.importorskip("matplotlib")
    results = [{"method": "sa", "values": [0.5], "refine": 2}, {"method": "de", "values": [0.4], "refine": 0}]
    tool.plot(results + [{"method": "sa", "values": [None]}], 5, tmp_path / "x.svg")
    figure = (tmp_path / "x.svg").read_text()
    assert "Annealing + simplex<" in figure and "Diff. evolution<" in figure


def test_figure(tmp_path):
    """The thick line is the median of the lowest values so far. A search without a result has no line."""
    pytest.importorskip("matplotlib")
    runs = [[0.5, 0.1, 0.4], [0.5, 0.3, 0.2], [0.5, 0.4, 0.3], [None]]
    tool.plot([{"method": "sa", "values": values} for values in runs], 5, tmp_path / "x.svg")
    figure = (tmp_path / "x.svg").read_text()
    lines = [block for block in figure.split("<path d=")[1:] if "stroke: #257de0" in block]
    assert len(lines) == 4 and sum("stroke-width: 2" in line for line in lines) == 1 and "stroke-width: 2" in lines[-1]
    heights_of = [[float(point.split()[1]) for point in line.split('"')[1].replace("M", "L").split("L")[1:]] for line in lines]
    at = {0.1: heights_of[0][-1], 0.2: heights_of[1][-1], 0.3: heights_of[2][-1]}
    assert at[0.1] > at[0.2] > at[0.3]  # svg counts from the top
    assert heights_of[0][:2] == [heights_of[0][0]] * 2 and heights_of[0][2] == at[0.1]  # a step at the second structure
    places = [float(point.split()[0]) for point in lines[0].split('"')[1].replace("M", "L").split("L")[1:]]
    assert places[2] - places[0] == pytest.approx((places[-1] - places[0]) / 4, abs=0.01)  # from 1 to 5: at 2
    middle = (at[0.2] + at[0.3]) / 2  # median of 0.1, 0.2, 0.3 and infinity: 0.25
    assert middle - 3 < heights_of[-1][-1] < middle + 3

    # R factor 0, for example with calculated curves instead of measured ones: as low as 0.0001, not out of the figure
    for value in 0, 0.0001:
        tool.plot([{"method": "sa", "values": [0.5, value]}], 5, tmp_path / f"{value}.svg")
    assert (tmp_path / "0.svg").read_text() == (tmp_path / "0.0001.svg").read_text()


@pytest.mark.parametrize("runs", [[["error"]], [[0.9, "error"]], [[0.9, 0.8], ["error"]]])
def test_failed_search(runs, monkeypatch):
    """Not a table without this search, and no endless loop."""
    monkeypatch.setattr(tool.cleed, "search", Search(*runs))
    with pytest.raises(cleed.CleedError, match="repeated, start 7: no geometry"):
        tool.search(NICU / "Ni111_Cu.inp", "repeated", 7, 10, 0.2, 0.1)


def test_failed_searches_do_not_stop_the_others(monkeypatch, tmp_path, capsys):
    """They count as not found."""
    monkeypatch.setattr(tool.cleed, "search", Search(["error"], [0.9, 0.7, 0.6, 0.2], [0.8, 0.5, 0.4, 0.3]))
    options = ["--starts", "3", "--evaluations", "4", "--jobs", "1", "--methods", "simplex", "--output", str(tmp_path / "x")]
    tool.main([str(NICU / "Ni111_Cu.inp"), *options])
    out, errors = capsys.readouterr()
    assert row(out, "simplex")[1:4] == ["1", "of", "3"] and "simplex, start 1: no geometry" in errors
    assert row(out, "simplex")[-1] == "4"  # mean of the structures without the failed search
    assert [len(run["values"]) for run in json.loads((tmp_path / "x.json").read_text())] == [1, 4, 4]

    monkeypatch.setattr(tool.cleed, "search", Search(["error"], ["error"], ["error"]))
    with pytest.raises(SystemExit, match="no search has a result"):
        tool.main([str(NICU / "Ni111_Cu.inp"), *options])


@pytest.mark.parametrize("options, text", [(["--methods", "simplex,ga"], "unknown method: ga"), (["--starts", "0"], "at least 1"),
                                           (["--refine", "150"], "less than --evaluations")])
def test_wrong_options(options, text, capsys):
    with pytest.raises(SystemExit):
        tool.main([str(NICU / "Ni111_Cu.inp"), *options])
    assert text in capsys.readouterr().err
