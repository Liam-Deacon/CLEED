"""Error bars: known answers for simple functions, and a made-up experiment with the real programs."""

import csv
import hashlib
import json
import math
import os
import re
from pathlib import Path

import cleed
import numpy as np
import pytest
from cleed import errors
from cleed.__main__ import main

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / "examples" / "models"


@pytest.fixture(autouse=True)
def phase_shifts(monkeypatch):
    monkeypatch.setenv("CLEED_PHASE", str(ROOT / "data" / "phase"))


class Function:
    """An R factor which is a formula. V_0i = 4 eV and dE = 1600 eV, so var(R) = 0.2 * 0.141421 = 0.0282843."""

    parameters, others = (), ()
    kind, chosen = "rp", ()

    def __init__(self, formula, n, low=-9.0, high=9.0):
        self.formula, self.low, self.high, self.known = formula, low, high, {}
        self.names, self.start = [f"p{number}" for number in range(n)], np.ones(n)

    def __call__(self, moves):
        key = tuple(round(float(value), 6) for value in moves)
        self.known[key] = cleed.RFactor(float(self.formula(np.array(key))), math.sqrt(32 / 1600), 0.0, 1600.0)
        return self.known[key]

    def limit(self, moves):
        return "zr" if min(moves) < self.low - 1e-9 or max(moves) > self.high + 1e-9 else ""


def calculate(formula, n, **limits):
    function = Function(formula, n, **limits)
    result = errors._error_bars(function, 4.0, 0.5, 2, lambda text: None)
    smallest = min(value.value for value in function.known.values())
    assert smallest <= result.r_factor.value <= smallest + 0.005 * result.variance
    return result


def distances(sides):
    return tuple(side.distance for side in sides)


VAR = 0.2 * 0.1414213562
ONE = math.sqrt(VAR / 50)  # error bar for R = 0.2 + 50 x^2: 0.02378 angstrom


def test_complete_error_record():
    """The nearly singular covariance would lose its last digit in the CSV file."""
    given = cleed.RFactor(0.26, 0.125, 0.0, 2048.0)
    minimum = cleed.RFactor(0.25, 0.125, -0.5, 2048.0)
    fixed = (errors.Side(0.0123456789), errors.Side(0.02))
    refitted = (errors.Side(0.5, "zr"), errors.Side(1.0))
    bar = cleed.ErrorBar("height", 2.1, fixed, refitted, (math.nan, 1.01), curve=[(-0.02, 0.3), (0.0, 0.25)],
                         atom=3, axis="z")
    other = cleed.ErrorBar("offset", 0.1, fixed, atom=3, axis="y")
    covariance = np.array([[1, 0.99996], [0.99996, 1]])
    result = cleed.ErrorBars(given, minimum, 4.0, [bar, other], covariance, calculations=31)
    record = result.to_record()
    assert json.loads(json.dumps(record, allow_nan=False)) == record
    assert set(record) == {"schema", "version", "unit", "r_factor", "coordinates", "covariance",
                           "others", "parameters", "calculations", "inputs", "not_included"}
    assert (record["schema"], record["version"], record["unit"]) == ("cleed.errors/1", cleed.__version__, "angstrom")
    assert record["r_factor"] == {"name": "Pendry", "minimum": 0.25, "variance": 0.03125, "limit": 0.28125,
                                  "rr": 0.125, "shift": -0.5, "energy_range": 2048.0, "vi": 4.0, "given": 0.26}
    first, second = record["coordinates"]
    assert first == {
        "name": "height", "atom": 3, "axis": "z", "best": 2.1, "problem": "", "check": [None, 1.01],
        "fixed": [{"distance": 0.0123456789, "limit": ""}, {"distance": 0.02, "limit": ""}],
        "refitted": [{"distance": 0.5, "limit": "zr"}, {"distance": 1.0, "limit": ""}],
        "curve": [[-0.02, 0.3], [0.0, 0.25]],
    }
    assert second["axis"] == "y" and record["covariance"] == [[1, 0.99996], [0.99996, 1]]
    assert record["calculations"] == 31 and record["others"] == record["parameters"] == []
    assert record["inputs"] == {"input": None, "positions": None, "bulk": None, "control": None}
    assert record["not_included"] == ["phase shifts", "vibrations", "optical potential", "angle of incidence",
                                      "atoms missing in the model"]
    result.kind = "rs"
    assert result.to_record()["r_factor"]["name"] == "rs"


def test_unknown_errors_in_record():
    result = calculate(lambda p: 0.2 + 50 * (abs(p[0]) - 0.01) ** 2, 1)
    result.others = [("height", 3.0, -math.inf)]
    result.parameters = [math.nan, math.inf]
    record = json.loads(json.dumps(result.to_record(), allow_nan=False))
    bar, = record["coordinates"]
    assert bar["problem"] == result.coordinates[0].problem != "" and bar["curve"]
    assert bar["fixed"] == bar["refitted"] == [{"distance": None, "limit": ""}] * 2
    assert bar["check"] == [None, None] and record["covariance"] == [[None]]
    assert record["others"] == [{"name": "height", "best": 3.0, "error": None}]
    assert record["parameters"] == [None, None]


def test_record_numpy_scalars():
    result = calculate(lambda p: 0.2 + 50 * p[0] ** 2, 1)
    result.coordinates[0].atom = np.int64(2)
    result.calculations = np.uint32(31)
    result.parameters = [np.bool_(False)]
    record = json.loads(json.dumps(result.to_record(), allow_nan=False))
    assert record["coordinates"][0]["atom"] == 2 and record["calculations"] == 31
    assert record["parameters"][0] is False


def test_formula_of_pendry_by_hand():
    """R = 0.2, V_0i = 4 eV and 1600 eV: 8 * 4 / 1600 = 0.02, its root is 0.141421."""
    assert errors.variance(0.2, 4, 1600) == pytest.approx(0.0282843, abs=1e-7)
    assert errors.variance(0.2, -4, 1600) == errors.variance(0.2, 4, 1600)
    assert calculate(lambda p: 0.2 + p @ p, 1).variance == pytest.approx(VAR)


def test_parabola_has_a_known_answer():
    bar = calculate(lambda p: 0.2 + 50 * p[0] ** 2, 1).coordinates[0]
    assert distances(bar.fixed + bar.refitted) == pytest.approx((ONE,) * 4, rel=1e-3)
    assert bar.best == pytest.approx(1, abs=1e-5) and bar.check == pytest.approx((1, 1), abs=1e-3)


@pytest.mark.parametrize("coupling", [-0.9, 0, 0.6, 0.97])
def test_two_coordinates_which_depend_on_each_other(coupling):
    """R = R0 + a x^2 + 2 c sqrt(a b) x y + b y^2: with the other one fitted again, each error grows by 1 / sqrt(1 - c^2)."""
    a, b = 60.0, 15.0
    result = calculate(lambda p: 0.2 + a * p[0]**2 + 2 * coupling * math.sqrt(a * b) * p[0] * p[1] + b * p[1]**2, 2)
    for bar, curvature in zip(result.coordinates, (a, b)):
        alone = math.sqrt(VAR / curvature)
        assert distances(bar.fixed) == pytest.approx((alone, alone), rel=0.01)
        assert distances(bar.refitted) == pytest.approx((alone / math.sqrt(1 - coupling**2),) * 2, rel=0.01)
        assert bar.check == pytest.approx((1, 1), abs=0.02) and not bar.problem
    # the distance x - y: its variance is that of x, plus that of y, minus twice the covariance
    inverse = np.linalg.inv([[a, coupling * math.sqrt(a * b)], [coupling * math.sqrt(a * b), b]])
    assert result.of([1, -1]) == pytest.approx(math.sqrt(VAR * (inverse[0, 0] + inverse[1, 1] - 2 * inverse[0, 1])), rel=0.01)


def test_a_valley_which_only_one_diagonal_shows():
    """Along y = x this R grows like a normal minimum, along y = -x it stays below 0.2025 to the end. The limit is 0.2283."""
    def formula(p):
        x, y = p
        return 0.2 + 50 * ((x + y) ** 2 - 2 * x * y / (1 + 10000 * (x - y) ** 2))

    assert formula((0.4, -0.4)) < 0.2025
    result = calculate(formula, 2)
    for bar in result.coordinates:
        assert all(math.isnan(side.distance) or side.limit for side in bar.refitted), bar
    assert all(math.isnan(number) or number > 0.4 for number in (result.of([1, 0]), result.of([0, 1])))


@pytest.mark.parametrize("direction", [(1, 1, 1), (1, -1, 0.5), (2, 1, -1)])
def test_a_valley_between_three_coordinates(direction):
    """R grows in all directions, but far more slowly in one. Its end is far outside of the first error bars."""
    valley = np.array(direction) / np.linalg.norm(direction)
    result = calculate(lambda p: 0.2 + 50 * (p @ p - (p @ valley) ** 2) + 0.5 * (p @ valley) ** 2, 3)
    for bar, part in zip(result.coordinates, valley):
        expected = math.sqrt(VAR * (part**2 / 0.5 + (1 - part**2) / 50))
        assert distances(bar.refitted) == pytest.approx((expected, expected), rel=0.02)
        assert bar.check == pytest.approx((1, 1), abs=0.05)


def test_search_which_stopped_beside_the_minimum():
    """The minimum 0.2 is at 0.009 angstrom, and the given structure has 0.204. All numbers must belong to the minimum."""
    result = calculate(lambda p: 0.2 + 50 * (p[0] - 0.009) ** 2, 1)
    bar = result.coordinates[0]
    assert result.given.value == pytest.approx(0.20405) and result.r_factor.value == pytest.approx(0.2, abs=5e-5)
    assert result.variance == pytest.approx(VAR, rel=1e-3) and bar.best == pytest.approx(1.009, abs=2e-3)
    assert distances(bar.fixed + bar.refitted) == pytest.approx((ONE,) * 4, abs=2e-3)
    assert bar.check == pytest.approx((1, 1), abs=0.05)


@pytest.mark.parametrize("distance", [0.01, 0.02, 0.03])
def test_two_minima_have_no_error_bar(distance):
    """The given structure is the maximum between two minima which are not further apart than the error bar."""
    result = calculate(lambda p: 0.2 + 50 * (abs(p[0]) - distance / 2) ** 2, 1)
    bar = result.coordinates[0]
    assert bar.problem and all(math.isnan(side.distance) for side in bar.fixed + bar.refitted)
    assert result.r_factor.value <= result.given.value and math.isnan(result.covariance[0, 0])


def test_curve_which_is_no_parabola():
    """R grows slower than a parabola far from the minimum, like a real one. The points at the ends must count."""
    result = calculate(lambda p: 0.2 + 0.05 * np.tanh(math.sqrt(1000) * np.hypot(p[0], p[1] - 0.3 * p[0]) / 1.5) ** 2, 2)
    for bar in result.coordinates:
        assert not bar.problem and bar.check == pytest.approx((1, 1), abs=0.15)


@pytest.mark.parametrize("n", [2, 3, 4])
def test_two_minima_in_a_direction_by_chance(n):
    """Two equal minima with the distance g in the direction d. R must not be below the limit outside of an error bar."""
    random = np.random.default_rng(n)
    numbers = 0
    for _ in range(12):
        d, g = random.normal(size=n), random.uniform(0.01, 0.06)
        d /= np.linalg.norm(d)

        def along(s, g=g):
            return 2 * s**2 * (s - g) ** 2 / g**2

        try:
            result = calculate(lambda p, d=d: 0.2 + 50 * (p @ p - (p @ d) ** 2 + along(p @ d)), n)
        except cleed.NoMinimumError:
            continue
        s = np.linspace(-0.1, 0.16, 5000)
        room = np.maximum((result.r_factor.value + result.variance - 0.2) / 50 - along(s), 0)
        for bar, part in zip(result.coordinates, d):
            for side, sign in zip(bar.refitted, (-1, 1)):
                places = (sign * (part * s - (bar.best - 1)) + np.sqrt(room * (1 - part**2)))[room > 0]
                assert math.isnan(side.distance) or side.distance > 0.85 * places.max()
                numbers += math.isfinite(side.distance)
    assert numbers < 12 * n  # less than half of them have a number


def test_a_second_minimum_behind_the_end():
    """Near 0 this is the parabola with the error bar 0.0238. At 0.035 angstrom R is below the limit again."""
    bar = calculate(lambda p: 0.2 + 50 * p[0]**2 - 0.045 * math.exp(-((abs(p[0]) - 0.035) / 0.004)**2), 1).coordinates[0]
    assert "does not grow" in bar.problem and all(math.isnan(side.distance) for side in bar.fixed + bar.refitted)


def test_coordinate_which_is_not_determined(capsys):
    result = calculate(lambda p: 0.2 + 50 * p[0] ** 2 + 0.01 * p[1] ** 2, 2)
    first, second = result.coordinates
    assert distances(first.refitted) == pytest.approx((ONE, ONE), rel=0.01)
    for side in second.fixed + second.refitted:
        assert side.limit == "--range 0.5" and side.distance == pytest.approx(0.5, abs=1e-5)
    errors._print(result)
    output = capsys.readouterr().out
    assert ">0.500" in output and "AT LEAST (>): p1:\nthe limit --range 0.5" in output and "AT LEAST (>): p0" not in output


def test_only_the_sum_is_determined():
    result = calculate(lambda p: 0.2 + 50 * (p[0] + p[1]) ** 2, 2)
    for bar in result.coordinates:
        assert distances(bar.fixed) == pytest.approx((ONE, ONE), rel=0.01)
        assert [side.limit for side in bar.refitted] == ["--range 0.5"] * 2
        assert distances(bar.refitted) == pytest.approx((0.5, 0.5), rel=0.02)


def test_error_bar_which_crosses_a_limit_of_the_search():
    """Without limits both error bars are 0.0546 angstrom. The search may not go below -0.030."""
    result = calculate(lambda p: 0.2 + 50 * (p[0] ** 2 + p[1] ** 2 - 1.8 * p[0] * p[1]), 2, low=-0.03)
    for bar in result.coordinates:
        lower, upper = bar.refitted
        assert lower.limit == "zr" and lower.distance == pytest.approx(0.03, abs=1e-3) and str(lower) == ">0.030"
        assert not upper.limit and upper.distance == pytest.approx(ONE / math.sqrt(1 - 0.9**2), rel=0.01)
        assert math.isnan(bar.check[0]) and bar.check[1] == pytest.approx(1, abs=0.05)


@pytest.mark.parametrize("formula, text", [
    (lambda p: 0.2 + 5 * p[0], "-0.020 angstrom for p0"),
    (lambda p: 0.2 - 50 * p[0] ** 2, "angstrom for p0"),
    (lambda p: 0.2 + 50 * (p[0] - 0.02) ** 2 - 0.02 + p[1] ** 2, r"\+0.020 angstrom for p0"),
    # a minimum for each coordinate alone, but not for both together
    (lambda p: 0.2 + 50 * (p[0] ** 2 + p[1] ** 2) - 130 * p[0] * p[1], "angstrom for p0, .* angstrom for p1"),
])
def test_no_minimum(formula, text):
    with pytest.raises(cleed.NoMinimumError, match=text):
        calculate(formula, 2)


def test_coordinates_are_those_of_the_search():
    """O on Ni(111) with a threefold axis: equivalent atoms move together, and csearch says how."""
    folder = MODELS / "nio"
    surface, bulk = (cleed.InputFile.read(folder / f"Ni111_2x2O{end}") for end in (".inp", ".bul"))
    function = errors._Surface(surface, bulk, folder / "Ni111_2x2O.ctr", 4.0, None)
    assert function.names == [
        "z of atom 0 (O_CO_Pendry_cs)", "x of atom 1, 2, 4 (Ni_Wakoh_cs)", "y of atom 1, 2, 4 (Ni_Wakoh_cs)",
        "z of atom 1, 2, 4 (Ni_Wakoh_cs)", "z of atom 3 (Ni_Wakoh_cs)", "x of atom 5, 6, 7 (Ni_Wakoh_cs)",
        "y of atom 5, 6, 7 (Ni_Wakoh_cs)", "z of atom 5, 6, 7 (Ni_Wakoh_cs)", "z of atom 8 (Ni_Wakoh_cs)"]
    assert not function.others and not function.parameters
    moved = function._moved([0, 0.1, 0, 0, 0, 0, 0, 0, 0]) - function.positions
    np.testing.assert_allclose(np.linalg.norm(moved, axis=1), [0, 0.1, 0.1, 0, 0.1, 0, 0, 0, 0], atol=1e-4)
    np.testing.assert_allclose(moved.sum(axis=0), 0, atol=1e-4)  # threefold axis
    assert moved[1] == pytest.approx((0.1, 0, 0))
    assert function.options == ["-s", "-10.0,10.0,0.25", "-v", "4.0"]
    # zr: 1.60 6.00, and atom 3 is at 4.1. The oxygen atom has 0.4 angstrom and the nickel atoms have 1.1 (rm)
    assert function.limit([0, 0, 0, 0, 1.91, 0, 0, 0, 0]) == "zr" and function.limit([0, 0, 0, 0, 0.5, 0, 0, 0, 0]) == ""
    assert function.limit([0, 0, 0, 0, 0, 0, 0, 0, 2.0]) == "rm"
    surface.lines.append("rft: r2")
    with pytest.raises(ValueError, match="only known for rp and rs"):
        errors._Surface(surface, bulk, folder / "Ni111_2x2O.ctr", 4.0, None)


@pytest.fixture
def project(tmp_path):
    """The files of a search whose "experiment" is a calculation with known heights, plus random errors."""
    folder = MODELS / "nicu"
    surface = cleed.InputFile.read(folder / "Ni111_Cu.inp")
    bulk = cleed.InputFile.read(folder / "Ni111_Cu.bul")
    bulk.lines += ["ef: 170", "es: 5", "lm: 5"]
    truth = (6.13, 4.05, 2.04)
    for index, z in enumerate(truth):
        surface.move(index, z=z)
    curves = cleed.calculate(surface, bulk)
    random = np.random.default_rng(1)
    lines = []
    for h, k in ((1, 0), (0, 1), (1, 1)):
        measured = curves[h, k] + 0.1 * curves[h, k].mean() * random.normal(size=len(curves.energy))
        points = [f"{e} {i}\n" for e, i, exists in zip(curves.energy, measured, curves[h, k] > 0) if exists]
        (tmp_path / f"{h}{k}.iv").write_text("".join(points))
        lines.append(f"ef={h}{k}.iv:ti=({h},{k}):id=1:wt=1\n")
    (tmp_path / "x.ctr").write_text("".join(lines))
    surface.move(0, z=6.10)
    surface.write(tmp_path / "x.inp")
    bulk.write(tmp_path / "x.bul")
    return tmp_path, truth


def test_command_with_a_made_up_experiment(project, capsys):
    folder, truth = project
    assert main(["errors", str(folder / "x.inp")]) == 1  # these are the positions before the search
    assert re.search(r"not a minimum.*\n.*angstrom for z of atom 0", capsys.readouterr().err)
    assert not (folder / "x_errors.json").exists()

    cleed.search(folder / "x.inp", options=["-d", "0.03"])
    before = {path.name: path.read_bytes() for path in folder.iterdir()}
    assert main(["errors", str(folder / "x.inp"), "-p", "2", "-v", "4.5"]) == 0
    output, messages = capsys.readouterr()
    assert "only for the minimum which was found" in output
    assert output.startswith("Structure: x.pmin\n") and "V_0i is 4.5 eV here" in messages
    r_min, energies = (float(re.search(rf"{name} = ([\d.]+)", output)[1]) for name in ("R_min", "dE"))
    allowed = float(re.search(r"dE\) = ([\d.]+)", output)[1])
    assert allowed == pytest.approx(r_min * math.sqrt(8 * 4.5 / energies), abs=1e-4)
    with open(folder / "x_errors.csv", encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    assert [row["coordinate"] for row in rows] == ["z of atom 0 (Cu_BVH)", "z of atom 1 (Ni_BVH)", "z of atom 2 (Ni_BVH)"]
    for row, z in zip(rows, truth):
        error = float(row["refitted_lower"])
        assert abs(float(row["best"]) - z) < error < 0.2 and float(row["refitted_upper"]) == pytest.approx(error, rel=0.3)
        assert error > 0.95 * min(float(row["fixed_lower"]), float(row["fixed_upper"]))
        assert row["coordinate"] in output and not row["problem"]
    assert {name: (folder / name).read_bytes() for name in before} == before  # the files of the search stay as they are

    text = (folder / "x_errors_curves.csv").read_text("utf-8").splitlines()
    points = [float(line.rsplit(",", 3)[1]) for line in text[1:] if "atom 0" in line]
    assert points == sorted(points) and points[0] < 0 < points[-1]
    assert output.rstrip().endswith("x_errors.json")
    record = json.loads((folder / "x_errors.json").read_text("utf-8"))
    json.dumps(record, allow_nan=False)
    assert record["inputs"] == {role: hashlib.sha256(before[file]).hexdigest() for role, file in
                                [("input", "x.inp"), ("positions", "x.pmin"), ("bulk", "x.bul"), ("control", "x.ctr")]}
    assert [(bar["atom"], bar["axis"]) for bar in record["coordinates"]] == [(0, "z"), (1, "z"), (2, "z")]
    r = record["r_factor"]
    assert r["vi"] == 4.5 and r["variance"] == pytest.approx(allowed, abs=1e-4)
    assert r["variance"] == errors.variance(r["minimum"], 4.5, r["energy_range"])
    assert r["rr"] == math.sqrt(8 * 4.5 / r["energy_range"])
    assert r["variance"] == r["minimum"] * r["rr"] and r["limit"] == r["minimum"] + r["variance"]


@pytest.fixture
def record_command(tmp_path, monkeypatch):
    """Exercise the command with a known result and no external programs."""
    for suffix, text in [("inp", "po: Cu 0 0 1"), ("bul", "vi: 4"), ("pmin", "po: Cu 0 0 2"), ("ctr", "control")]:
        (tmp_path / f"x.{suffix}").write_bytes(f"c: x.{suffix}\r\n{text}\r# Å\r\n".encode("latin-1"))
    result = calculate(lambda p: 0.2 + 50 * p[0] ** 2, 1)

    def run(surface, bulk, control, **kwargs):
        assert surface.atoms[0].z == 2 and bulk["vi"] == "4"
        assert control == tmp_path / "x.ctr"
        return result

    def save(result, output):
        Path(f"{output}.csv").write_bytes(b"new")
        return [f"{output}.csv"]

    monkeypatch.setattr(errors, "error_bars", run)
    monkeypatch.setattr(errors, "_save", save)
    return ["errors", str(tmp_path / "x.inp")], tmp_path / "x_errors.json", result


def test_record_hashes_parsed_bytes(record_command, tmp_path, monkeypatch):
    args, target, _ = record_command
    digests = {path.name: hashlib.sha256(path.read_bytes()).hexdigest() for path in tmp_path.iterdir()}
    init = cleed.InputFile.__init__

    def edit_after_parsing(self, text):
        init(self, text)
        (tmp_path / self["c"]).write_bytes(b"changed")

    monkeypatch.setattr(cleed.InputFile, "__init__", edit_after_parsing)
    assert main(args) == 0
    assert json.loads(target.read_bytes())["inputs"] == {
        "input": digests["x.inp"], "bulk": digests["x.bul"], "positions": digests["x.pmin"], "control": digests["x.ctr"]}


def test_record_encoding_failure_preserves_previous_files(record_command, monkeypatch):
    args, target, result = record_command
    table = target.with_suffix(".csv")
    target.write_bytes(b"{}\n")
    table.write_bytes(b"old")
    monkeypatch.setattr(result, "to_record", lambda inputs: {"invalid": math.nan})
    assert main(args) == 1
    assert target.read_bytes() == b"{}\n" and table.read_bytes() == b"old"


def test_record_replacement(record_command, monkeypatch, capsys):
    args, target, _ = record_command
    target.write_bytes(b"{}\n")
    expected = set(target.parent.iterdir()) | {target.with_suffix(".csv")}

    def fail(source, destination):
        assert Path(destination) == target and Path(source).parent == target.parent
        data = Path(source).read_bytes()
        assert data == (json.dumps(json.loads(data)) + "\n").encode("utf-8")
        assert target.read_bytes() == b"{}\n"
        raise OSError("cannot replace result")

    with monkeypatch.context() as patch:
        patch.setattr(os, "replace", fail)
        assert main(args) == 1
    assert "cannot replace result" in capsys.readouterr().err and target.read_bytes() == b"{}\n"
    assert main(args) == 0 and json.loads(target.read_bytes())["schema"] == "cleed.errors/1"
    assert set(target.parent.iterdir()) == expected


@pytest.mark.skipif(os.name == "nt", reason="Windows has no such permissions")
def test_record_permissions(record_command):
    args, target, _ = record_command
    assert main(args) == 0  # as readable as the table for others
    assert target.stat().st_mode == target.with_suffix(".csv").stat().st_mode
    target.chmod(0o600)  # a private record stays private
    assert main(args) == 0 and target.stat().st_mode & 0o777 == 0o600


def test_record_refuses_a_foreign_part_file(record_command, capsys):
    args, target, _ = record_command
    target.write_bytes(b"{}\n")
    part = target.with_name(f"{target.name}.{os.getpid()}.part")
    part.symlink_to(target)
    assert main(args) == 1 and "part" in capsys.readouterr().err
    assert part.is_symlink() and target.read_bytes() == b"{}\n"


def with_parameters(surface, *lines):
    """The same structure with parameters which are given by hand."""
    lines = [line for line in surface.lines if not line.startswith(("sz:", "sr:"))] + list(lines)
    return cleed.InputFile("\n".join(lines))


def test_the_factor_of_a_parameter_does_not_change_the_error_in_angstrom(project):
    folder, truth = project
    surface, bulk = (cleed.InputFile.read(folder / name) for name in ("x.inp", "x.bul"))
    surface.move(0, z=truth[0] + 0.04)  # near the minimum with these random errors
    one, two, both = (
        cleed.error_bars(with_parameters(surface, *lines), bulk, folder / "x.ctr") for lines in (
            ("spn: 1", "spp: 0 z 1"), ("spn: 1", "spp: 0 z -2"), ("spn: 1", "spp: 0 z 2", "spp: 1 z 1")))
    for result in (one, two):
        assert [bar.name for bar in result.coordinates] == ["z of atom 0 (Cu_BVH)"] and not result.others
    assert distances(two.coordinates[0].refitted) == pytest.approx(distances(one.coordinates[0].refitted), rel=0.05)
    assert 0.005 < one.coordinates[0].refitted[0].distance < 0.2
    assert two.parameters[0] == pytest.approx(one.parameters[0] / 2, rel=0.05) == pytest.approx(two.of([0.5]))
    # atom 1 moves half as far as atom 0, so its error bar is half of it
    assert [name for name, _, _ in both.others] == ["z of atom 1 (Ni_BVH)"]
    assert both.others[0][2] == pytest.approx(both.of([1]) / 2, rel=1e-3)
    record = both.to_record()
    assert record["parameters"] == both.parameters and record["parameters"][0] == pytest.approx(both.of([0.5]))
    name, best, error = both.others[0]
    assert record["others"] == [{"name": name, "best": best, "error": error}]


def test_record_with_explicit_files_and_no_pmin(project):
    folder, truth = project
    surface = cleed.InputFile.read(folder / "x.inp")
    surface.move(0, z=truth[0] + 0.04)
    with_parameters(surface, "spn: 1", "spp: 0 z 1").write(folder / "other.inp")
    assert main(["errors", str(folder / "other.inp"), "-b", str(folder / "x.bul"),
                 "-c", str(folder / "x.ctr"), "-o", str(folder / "bars")]) == 0
    record = json.loads((folder / "bars.json").read_text("utf-8"))
    assert record["inputs"]["positions"] is None
    for key, file in (("input", "other.inp"), ("bulk", "x.bul"), ("control", "x.ctr")):
        assert record["inputs"][key] == hashlib.sha256((folder / file).read_bytes()).hexdigest()


@pytest.mark.parametrize("lines, message", [
    (("spn: 1", "spp: 0 z 0"), "parameter 1 of the search moves no atom"),
    (("spn: 2", "spp: 0 z 1 0"), "parameter 2 of the search moves no atom"),
    (("spn: 2", "spp: 0 z 1 2"), "move the atoms in the same way"),
])
def test_parameters_without_an_answer(project, lines, message):
    folder, _ = project
    surface, bulk = (cleed.InputFile.read(folder / name) for name in ("x.inp", "x.bul"))
    with pytest.raises(ValueError, match=message):
        cleed.error_bars(with_parameters(surface, *lines), bulk, folder / "x.ctr")


def test_atoms_of_another_search_are_refused(project, capsys):
    folder, _ = project
    (folder / "x.pmin").write_text("po: Ni_BVH 0 0 2 dr1 0.05\n")
    assert main(["errors", str(folder / "x.inp")]) == 1
    assert "other atoms" in capsys.readouterr().err
