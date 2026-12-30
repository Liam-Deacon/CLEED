"""Tests with invented curves and surfaces. All energies are in eV."""

import json
import math
import re
import textwrap
from contextlib import nullcontext
from copy import deepcopy
from decimal import Decimal
from pathlib import Path
from unittest.mock import patch

import numpy as np
import pytest

import cleed
from cleed import heldout
from cleed import Curves, InputFile, core
from cleed.fitting import Objective, Parameter, fit
from cleed.heldout import rank, score, split, training

ENERGY = np.arange(40., 140.5, 0.5)
BEAMS = [(1, 0), (0.5, 0), (2, 0), (1.5, 0)]
GROUPS = [[b] for b in BEAMS]
GRID = (0, 0, 0.5)


def peaks(offsets=(0, 0, 0, 0), energy=ENERGY):
    x = energy[:, None] - np.asarray(offsets) - np.arange(4)
    values = 0.2 + np.exp(-((x - 75) / 6)**2) + 0.6 * np.exp(-((x - 110) / 4)**2)
    return Curves(energy.copy(), BEAMS.copy(), values)


def manual(data, vi=4, test=BEAMS[2:]):
    return split(data, groups=GROUPS, held_out=test, vi=vi)


def trial(data, theory, plan, grid=GRID):
    run = Objective(InputFile(""), [], [], lambda _, values: training(theory, plan), training(data, plan),
                    solver="peaks/1", inputs={}, budget=1, vi=plan["vi"], shift=grid)
    return run([])


def prediction(theory, *, data=None, grid=GRID, vi=4, test=BEAMS[2:]):
    if data is None:
        data = peaks()
    plan = manual(data, vi, test)
    return score(data, theory, plan, trial(data, theory, plan, grid))


def round_trip(record):
    return json.loads(json.dumps(record, allow_nan=False))


def test_seed_and_strata():
    data = peaks()
    data.beams += [(-1, 0), (2.5, 0), (3, 0)]
    data.intensity = np.column_stack((data.intensity, data.intensity[:, :3]))
    groups = [[BEAMS[0], (-1, 0)], *GROUPS[1:], [(2.5, 0)], [(3, 0)]]
    draws = set()
    for seed in range(16):
        plan = split(data, groups=groups, seed=seed)
        assert plan == round_trip(plan) == split(data, groups=groups[::-1], seed=seed)
        assert plan["seed"] == seed
        for key in ("training", "held_out"):
            side = plan[key]
            assert {float(h).is_integer() for h, _ in side} == {True, False}
            assert ([1, 0] in side) == ([-1, 0] in side)
            assert sum(list(group[0]) in side for group in groups) == 3
        draws.add(str(plan["held_out"]))
    assert len(draws) > 1
    with pytest.raises(ValueError, match="integer and fractional"):
        manual(peaks(), test=BEAMS[::2])
    with pytest.raises(ValueError, match="two whole groups"):
        manual(peaks(), test=[BEAMS[0]])
    with pytest.raises(ValueError, match="exactly once"):
        split(peaks(), groups=GROUPS + [GROUPS[0]], seed=3)
    with pytest.raises(ValueError, match="duplicate"):
        manual(peaks(), test=BEAMS[2:] * 2)


def test_one_mixed_group_and_one_rare_order():
    # One mixed group and a singleton are the only two sources of fractional beams.
    data = peaks()
    data.beams.extend([(3, 0), (4, 0)])
    data.intensity = np.column_stack((data.intensity, data.intensity[:, :2]))
    mixed = [BEAMS[:2], *[[beam] for beam in data.beams[2:]]]
    plan = split(data, groups=mixed, seed=2)
    assert len(plan["held_out"]) in (3, 4)
    assert ([0.5, 0] in plan["held_out"]) != ([1.5, 0] in plan["held_out"])
    rare = split(data, groups=[BEAMS[1::2], *[[beam] for beam in data.beams if beam[0] % 1 == 0]], seed=1)
    assert ([0.5, 0] in rare["held_out"]) == ([1.5, 0] in rare["held_out"])


def test_surface_equivalence():
    surface = InputFile("a1: 3 0 0\na2: 0 3 0\na3: 0 0 -2\nm1: 1 0\nm2: 0 1\n"
                        "pb: X 0 0 0 dr1 0.08\npo: X 0 0 2 dr1 0.08\n")
    symmetry = cleed.find_symmetry(surface)
    data = peaks()
    data.beams = [(1, 0), (0, 1), (1, 1), (2, 0), (2, 1)]
    data.intensity = data.intensity[:, [0, 0, 1, 2, 3]]
    plan = split(data, symmetry=symmetry, seed=20)
    assert [[0, 1], [1, 0]] in plan["groups"]
    for how in (dict(symmetry=symmetry), dict(groups=plan["groups"])):
        with pytest.raises(ValueError, match="divide equivalent"):
            split(data, held_out=[(1, 0), (2, 1)], **how)


def test_minimum_measured_and_compared_ranges():
    short = peaks(energy=np.r_[40:50:0.5, 90:100:0.5])
    with pytest.raises(ValueError, match="20 eV.*19 eV"):
        manual(short)
    data = peaks()
    data.intensity[41:, 3] = 0
    assert prediction(peaks(), data=data)["held_out"]["range_ev"] == 120
    theory = peaks()
    theory.intensity[:161, 3] = 0
    with pytest.raises(ValueError, match="20 eV.*19.5 eV"):
        prediction(theory)


def test_held_out_shift_and_table():
    data = peaks()
    theory = peaks((0, 0, 4, 0))
    theory.energy -= 2
    theory.intensity[:10, 3] = 0
    keep = (data.energy <= 80) | (data.energy >= 100)
    data = Curves(data.energy[keep], BEAMS, data.intensity[keep])
    plan = manual(data)
    with pytest.warns(cleed.CleedWarning, match="shorter"):
        result = trial(data, theory, plan, (-5, 5, 0.5))
    assert result.shift_ev == 2
    theory.beams.reverse()
    theory.intensity = theory.intensity[:, ::-1]
    report = score(data, theory, plan, result)
    test = report["held_out"]
    assert test["shift_ev"] == report["training"]["shift_ev"] == 2
    assert test["range_ev"] == pytest.approx(135, abs=1e-8, rel=0)
    assert test["points"] == 274
    assert [row["beam"] for row in test["beams"]] == [[2, 0], [1.5, 0]]
    assert [row["points"] for row in test["beams"]] == [142, 132]
    assert test["beams"][1]["intervals_ev"] == [[48, 80], [100, 133]]
    pairs = []
    for beam, start in zip(BEAMS[2:], (43, 48)):
        use = (data.energy >= start) & (data.energy <= 133)
        pairs.append(((data.energy[use], data[beam][use]), (theory.energy, theory[beam])))
    fixed = (2, 2, 0.5)
    expected = core.r_factor(pairs, shift=fixed)
    assert test["r"] == pytest.approx(expected.value, abs=1e-12)
    for row, pair in zip(test["beams"], pairs):
        single = core.r_factor([pair], shift=fixed)
        assert row["r"] == pytest.approx(single.value, abs=1e-12)
        assert row["range_ev"] == pytest.approx(single.range, abs=1e-8, rel=0)
    assert core.r_factor(pairs, shift=(-5, 5, 0.5)).value < test["r"]
    print("fixed shift and comparison", test)


def test_search_cannot_see_withheld_data():
    def search(data):
        path = []
        plan = manual(data)

        def calculate(_, values):
            z = values["z"]
            path.append(z)
            return training(peaks((8*z, -8*z, z, z)), plan)

        run = Objective(InputFile(""), [Parameter("z", "angstrom", 0, (-0.4, 0.4), 0.05)], [],
                        calculate, training(data, plan), free=["z"], solver="peaks/1", inputs={}, budget=100,
                        shift=(-5, 5, 0.5))
        result = fit(run, [[0]])
        z, = result.values
        full = peaks((8*z, -8*z, z, z))
        return result.to_record(), path, score(data, full, plan, result)

    before, after = (search(peaks((3, 1, h, h))) for h in (2, -8))
    assert before[:2] == after[:2]
    assert before[0]["shift_ev"] == 2
    assert before[0]["reference"]["beams"] == [[0.5, 0], [1, 0]]
    assert before[2]["training"] == after[2]["training"]
    assert before[2]["held_out"]["r"] < after[2]["held_out"]["r"]
    print("identical trial sequence", before[1], "training R", before[0]["total"])


def test_training_winner_loses_and_none():
    overfit = prediction(peaks((0, 0, 9, 9)))
    wrong = prediction(peaks((0, 0, -10, -10)))
    right = prediction(peaks((1, -1, 0, 0)))
    assert overfit["training"]["r"] < right["training"]["r"]
    assert right["held_out"]["r"] == pytest.approx(0, abs=1e-12)
    result = rank({"A": overfit, "B": right}, limit=0.10)
    assert result["outcome"] == "one" and result["inside"] == ["B"]
    assert result["ranking"][0]["name"] == "B"
    missing = rank({"A": overfit, "C": wrong}, limit=0.10)
    assert missing["outcome"] == "none" and missing["inside"] == []
    print("training reversal", result, "omitted match", missing)


def test_several_and_required_limit():
    a = prediction(peaks((0, 0, 0.5, 0.5)), vi=3.5)
    b = prediction(peaks((0, 0, 0.501, 0.501)), vi=3.5)
    choices = {"A": a, "B": b}
    result = rank(round_trip(choices), limit=0.10)
    assert result["outcome"] == "several" and result["inside"] == ["A", "B"]
    best = a["held_out"]["r"]
    assert result["rr"] == pytest.approx(math.sqrt(8 * 3.5 / 200), abs=1e-12)
    assert best > 0 and result["pendry_limit"] == pytest.approx(best * (1 + math.sqrt(8 * 3.5 / 200)), abs=1e-12)
    assert rank(choices, limit=best)["inside"] == ["A"]
    assert rank(choices, limit=math.nextafter(best, 0))["outcome"] == "none"
    with pytest.raises(TypeError):
        rank(choices)
    with pytest.raises(ValueError, match="limit"):
        rank(choices, limit=float("nan"))
    print("similar predictions", result)


def test_reject_incomparable_records():
    base = prediction(peaks())
    different = [
        prediction(peaks(), test=BEAMS[:2]),
        prediction(peaks(), vi=3),
        # Extra theory coverage keeps both windows identical despite different shift bounds.
        prediction(peaks(energy=np.arange(35., 145.5, 0.5)), grid=(-1, 1, 0.5)),
        prediction(peaks(), grid=(0, 0, 1)),
        prediction(peaks(), data=peaks((1, 0, 0, 0))),
        prediction(peaks(), data=peaks((0, 0, 1, 0))),
    ]
    delayed = peaks()
    delayed.intensity[:10, 2] = 0
    different.append(prediction(delayed))
    for other in different:
        with pytest.raises(ValueError, match="different"):
            rank({"A": base, "B": round_trip(other)}, limit=0.1)

    # Equal lengths at different energies must still be refused.
    with pytest.warns(cleed.CleedWarning, match="shorter"):
        early = prediction(peaks(energy=ENERGY[:-10]))
        late = prediction(peaks(energy=ENERGY[10:]))
    assert early["training"]["range_ev"] == late["training"]["range_ev"]
    with pytest.raises(ValueError, match="different"):
        rank({"early": early, "late": late}, limit=0.1)


def test_different_fitted_shifts_same_coverage():
    grid = (-5, 5, 0.5)
    extended = np.arange(35., 145.5, 0.5)
    early = prediction(peaks([-2] * 4, extended), grid=grid)
    late = prediction(peaks([2] * 4, extended), grid=grid)
    result = rank({"early": early, "late": late}, limit=0.1)
    assert {row["shift_ev"] for row in result["ranking"]} == {-2, 2}
    assert result["range_ev"] == 200


def test_replay_checks_each_training_beam():
    data, theory = peaks(), peaks()
    data.intensity[:, 1] = data.intensity[:, 0]
    plan = manual(data)
    result = trial(data, theory, plan)
    saved = round_trip(result.to_record())
    assert score(data, theory, plan, saved) == score(data, theory, plan, result)
    theory.intensity[:, :2] = theory.intensity[:, [1, 0]]
    assert trial(data, theory, plan).total == result.total
    with pytest.raises(ValueError, match="training fit"):
        score(data, theory, plan, saved)


def test_json_and_broken_records():
    reference, theory = peaks(), peaks((0, 0, 1, 2))
    plan = split(reference, groups=GROUPS, seed=123)
    result = trial(reference, theory, plan)
    plan = round_trip(plan)
    report = score(reference, theory, plan, result)
    restored = round_trip(report)
    assert report == restored
    with pytest.raises(ValueError, match="score again"):
        rank({"old": dict(restored, schema="cleed.heldout/1")}, limit=0.1)
    assert rank({"A": restored}, limit=0.1) == round_trip(rank({"A": report}, limit=0.1))
    plan["training"].clear()
    assert report["split"]["training"]
    with pytest.raises(ValueError, match="inconsistent beam split"):
        training(reference, plan)
    for field, value in (("points", 0), ("range_ev", 99), ("r", float("nan")), ("shift_ev", 1), ("beams", [])):
        bad = deepcopy(report)
        bad["held_out"][field] = value
        with pytest.raises(ValueError):
            rank({"good": report, "bad": bad}, limit=0.1)
    del restored["shift_grid_ev"]
    with pytest.raises(ValueError, match="invalid score record"):
        rank({"A": restored}, limit=0.1)


def test_check_fit_and_missing_beams():
    data, theory = peaks(), peaks()
    plan = manual(data)
    result = trial(data, theory, plan)
    with pytest.raises(ValueError, match="training reference"):
        score(data, theory, manual(data, test=BEAMS[:2]), result)
    with pytest.raises(ValueError, match="same vi"):
        score(data, theory, manual(data, vi=3), result)
    with pytest.raises(ValueError, match="training fit"):
        score(data, peaks((2, 0, 0, 0)), plan, result)
    with pytest.raises(ValueError, match="missing beam"):
        score(data, training(theory, plan), plan, result)
    theory.intensity[:, 2] = 0
    with pytest.raises(ValueError, match="20 eV total excluding gaps, got 0 eV"):
        score(data, theory, plan, result)


def test_simple_control(tmp_path):
    data = peaks()
    lines = []
    for i, (h, k) in enumerate(BEAMS):
        np.savetxt(tmp_path / f"{i}.dat", np.column_stack((data.energy, data.intensity[:, i])))
        lines.append(f"ef={i}.dat:ti=({h},{k}):wt=1\n")
    control = tmp_path / "data.ctr"
    control.write_text("".join(lines))
    theory = peaks((0.1, 0, -2, 0.3))
    assert prediction(theory, data=control) == prediction(theory, data=data)
    for change in (":wt=2", "+(1,0):wt=1", "*0.5:wt=1"):
        control.write_text("".join(lines).replace(":wt=1", change))
        with pytest.raises(ValueError, match="unscaled beam and unit weight"):
            manual(control)
    control.write_text("".join(lines))
    np.savetxt(tmp_path / "3.dat", np.column_stack((data.energy + 1, data.intensity[:, 3])))
    with pytest.raises(ValueError, match="same energy grid"):
        manual(control)


def test_page():
    page = Path(__file__).resolve().parents[2] / "doc" / "held_out_beams.rst"
    example = re.search(r"^\.\. code-block:: python\n\n((?:   .*\n|\n)+)", page.read_text("utf-8"), re.M)
    source = textwrap.dedent(example[1])
    source = "\n" * example.string.count("\n", 0, example.start(1)) + source
    exec(compile(source, str(page), "exec"), {})  # nosec B102: the example on our own page


def test_training_limit_before_pendry():
    poor = prediction(peaks((12, 12, 0, 0)))
    good = prediction(peaks((0, 0, 0.5, 0.5)))
    outside = prediction(peaks((0, 0, 1, 1)))
    miss = prediction(peaks((0, 0, 12, 12)))
    assert poor["training"]["r"] > 0.1 and poor["held_out"]["r"] == 0
    empty = rank({"poor": poor}, limit=0.1)
    assert empty["outcome"] == "none" and empty["pendry_limit"] is None
    choices = dict(poor=poor, good=good, outside=outside, miss=miss)
    result = rank(choices, limit=0.1)
    assert result["inside"] == ["good"]
    assert result["pendry_limit"] == pytest.approx(good["held_out"]["r"] * 1.4, abs=1e-12)
    reasons = {row["name"]: row["reason"] for row in result["ranking"]}
    assert "training" in reasons["poor"] and "held-out" in reasons["miss"]
    assert "Pendry" in reasons["outside"] and not reasons["good"]
    separate = rank(choices, limit=0.1, training_limit=poor["training"]["r"])
    assert separate["inside"] == ["poor"]
    near = prediction(peaks((1, 1, 0, 0)))
    assert rank({"near": near}, limit=0.1, training_limit=0)["outcome"] == "none"
    with pytest.raises(ValueError, match="limit"):
        rank(choices, limit=0.1, training_limit=float("nan"))
    print("two limits", result)


def test_review_grid_and_opening():
    energy = np.arange(40., 141.)
    data = peaks(energy=energy)
    grid = (-5, 5, 0.5)
    full = {str(j): prediction(peaks([j] * 4, energy), grid=grid, data=data) for j in (0, 2)}
    assert rank(full, limit=0.1)["range_ev"] == 180
    for report in full.values():
        assert all(row["intervals_ev"] == [[45, 135]] and row["points"] == 181 for row in report["held_out"]["beams"])
    records = {}
    for offset in (0, 2, 5):
        theory = peaks([offset] * 4, energy)
        theory.intensity[:20, 3] = 0
        with pytest.warns(cleed.CleedWarning, match="edge") if offset == 5 else nullcontext():
            report = prediction(theory, grid=grid, data=data)
        assert report["training"]["shift_ev"] == report["held_out"]["shift_ev"] == -offset
        assert report["training"]["range_ev"] == 2 * (100 - offset)
        rows = sorted(report["held_out"]["beams"], key=lambda b: b["beam"])
        assert [row["intervals_ev"] for row in rows] == [[[65, 135]], [[45, 135]]]
        assert [row["points"] for row in rows] == [141, 181]
        pairs = [((energy[start:96], data[b][start:96]), (energy, theory[b])) for start, b in zip((5, 25), BEAMS[2:])]
        direct = core.r_factor(pairs, shift=(-offset, -offset, 0.5))
        assert report["held_out"]["r"] == pytest.approx(direct.value, abs=1e-12)
        records[str(offset)] = report
    assert rank(records, limit=0.1)["range_ev"] == 160
    print("fixed windows", [(r["training"]["shift_ev"], r["held_out"]["range_ev"]) for r in records.values()])


def test_window_mismatch_and_short_window():
    grid = (-5, 5, 0.5)
    full = prediction(peaks(), grid=grid)
    delayed = peaks()
    delayed.intensity[:40, 2] = 0
    with pytest.raises(ValueError, match="different") as problem:
        rank({"full": full, "delayed": prediction(delayed, grid=grid)}, limit=0.1)
    message = str(problem.value)
    assert all(word in message for word in ("beam", "2.0", "45.0", "65.0", "135.0", "calculate", "40", "140"))
    print("window diagnostic", message)
    delayed.intensity[:141, 2] = 0
    with pytest.raises(ValueError, match="20 eV.*19.5 eV"):
        prediction(delayed, grid=grid)


def test_only_held_out_windows_must_match():
    delayed = peaks()
    delayed.intensity[:10, 0] = 0
    assert rank({"a": prediction(peaks()), "b": prediction(delayed)}, limit=0.1)["range_ev"] == 200


def test_gap_and_last_sampled_shift():
    # Grid from -2 to 2.4 by 1 eV stops at 2. No comparison across the theory gap.
    theory = peaks(energy=ENERGY[(ENERGY <= 80) | (ENERGY >= 100)])
    report = prediction(theory, grid=(-2, 2.4, 1))
    for row in report["held_out"]["beams"]:
        assert row["intervals_ev"] == [[42, 78], [102, 138]]
        assert row["points"] == 74

    # Trimming must not turn the last unmeasured zero into a measured endpoint.
    data = peaks()
    data.intensity[:11, 2:] = 0
    trimmed = prediction(peaks(), data=data, grid=(-5, 5, 0.5))
    assert all(row["intervals_ev"] == [[45.5, 135]] for row in trimmed["held_out"]["beams"])

    # A coarse grid can step across a gap. Both sampled shifts cover 80 to 90 eV.
    sparse = peaks(energy=ENERGY[(ENERGY <= 80) | (ENERGY >= 90)])
    with pytest.warns(cleed.CleedWarning, match="edge"):
        rows = prediction(sparse, grid=(-10, 10, 20))["held_out"]["beams"]
    assert all(row["intervals_ev"] == [[50, 70], [80, 90], [100, 130]] for row in rows)

    decimal = peaks(energy=ENERGY[(ENERGY <= 68) | (ENERGY >= 80)])
    rows = prediction(decimal, grid=(-0.2, 12, 0.1))["held_out"]["beams"]
    assert all(row["intervals_ev"] == [[52, 67.5], [92, 139.5]] for row in rows)
    with pytest.raises(ValueError, match="sparse"):
        prediction(sparse, data=peaks(energy=ENERGY[::20]), grid=(-2, 2, 1))


def test_training_skips_invalid_predictions():
    data = peaks()
    plan = manual(data)
    expected = trial(data, peaks(), plan).to_record()
    for bad in (np.nan, -1):
        theory = peaks()
        theory.intensity[:, 2] = bad
        result = trial(data, theory, plan)
        assert result.to_record() == expected
        with pytest.raises(ValueError, match="intensities"):
            score(data, theory, plan, result)
    theory.intensity[:, 0] = np.nan
    with pytest.raises(ValueError, match="intensities"):
        training(theory, plan)


def test_supported_fit_schema():
    data = peaks()
    plan = manual(data)
    record = round_trip(trial(data, data, plan).to_record())
    for schema in ("cleed.fit/999", None):
        record["schema"] = schema
        with pytest.raises(ValueError, match="cleed.fit/2"):
            score(data, data, plan, record)
    with pytest.raises(ValueError, match="cleed.fit/2"):
        score(data, data, plan, {})


def test_saved_intervals():
    # Even when the lengths still add to 100 eV, these intervals are invalid.
    for intervals in ([[0, 1000], [1000, 100]], [[40, 100], [80, 120]], [[90, 140], [40, 90]],
                      [[40, 140], [140, 140]], [[40, math.inf]], [[math.nan, 140]]):
        bad = prediction(peaks())
        bad["training"]["beams"][0]["intervals_ev"] = intervals
        with pytest.raises(ValueError, match="interval"):
            rank({"bad": bad}, limit=0.1)


def test_saved_digest():
    record = prediction(peaks())
    for digest in ("invented", "a" * 63, "0" * 64 + "\n", "z" * 64):
        record["reference_sha256"] = digest
        with pytest.raises(ValueError, match="digest"):
            rank({"bad": record}, limit=0.1)
    record["reference_sha256"] = "Ab10" * 16
    assert rank({"valid": record}, limit=0.1)["inside"] == ["valid"]


def test_replay_uses_lists():
    data = peaks()
    plan = round_trip(split(data, groups=GROUPS, seed=17))
    result = trial(data, data, plan)
    with patch.object(heldout, "_draw", side_effect=AssertionError("redrew a saved split")):
        assert training(data, plan).beams == list(map(tuple, plan["training"]))
        a = score(data, data, plan, result)
        b = deepcopy(a)
        b["split"]["seed"] = 123
        assert rank({"A": a, "B": b}, limit=0.1)["inside"] == ["A", "B"]
        plan["held_out"] = plan["training"]
        with pytest.raises(ValueError, match="split"):
            training(data, plan)


def test_range_message():
    with pytest.raises(ValueError, match="20 eV total excluding gaps"):
        manual(peaks(energy=np.r_[40:50:0.5, 90:100:0.5]))


def test_single_rr():
    a = prediction(peaks((0, 0, 0.5, 0.5)))
    with patch.object(heldout, "variance", wraps=heldout.variance) as variance:
        result = rank({"A": a}, limit=0.1)
        variance.assert_called_once()
    assert result["pendry_limit"] == a["held_out"]["r"] * (1 + result["rr"])


def test_saved_ranges():
    record = prediction(peaks())
    part = record["held_out"]
    for width in (1e308, 5e307):  # First the total overflows, then only the weighted sum.
        for row in part["beams"]:
            row.update(intervals_ev=[[0., width]], range_ev=width, r=2.)
        part.update(range_ev=2 * width, r=0.)
        with pytest.raises(ValueError):
            rank({"wrong": record}, limit=0.1)
    for value in (math.nan, math.inf):
        bad = prediction(peaks())
        bad["training"]["beams"][0]["range_ev"] = value
        with pytest.raises(ValueError, match="beam score"):
            rank({"bad": bad}, limit=0.1)
        bad = prediction(peaks())
        bad["held_out"]["range_ev"] = value
        with pytest.raises(ValueError):
            rank({"bad": bad}, limit=0.1)


@pytest.mark.parametrize("wrap", [lambda record: [("A", record)], lambda record: {42: record}])
def test_rank_candidates(wrap):
    with pytest.raises(ValueError):
        rank(wrap(prediction(peaks())), limit=0.1)


@pytest.mark.parametrize("limits", [
    {"limit": "0.1"}, {"limit": None}, {"limit": np.array([0.1])}, {"limit": np.bool_(True)},
    {"limit": 0.1, "training_limit": []},
])
def test_rank_limits(limits):
    with pytest.raises(ValueError):
        rank({"A": prediction(peaks())}, **limits)


@pytest.mark.parametrize("grid", [[-5, 5, 1e-320], [-1, 1e6, 1], [-1e7, 0, 100], [0, 0, 1001]])
def test_rank_grid(grid):
    record = prediction(peaks())
    record["shift_grid_ev"] = [0, 1e6, 1]
    assert rank({"A": record}, limit=0.1)["inside"] == ["A"]
    record["shift_grid_ev"] = grid
    with pytest.raises(ValueError, match="shift grid"):
        rank({"bad": record}, limit=0.1)


def test_rank_vi():
    record = prediction(peaks())
    record["split"]["vi"] = 1e308
    with pytest.raises(ValueError, match="vi"):
        rank({"bad": record}, limit=0.1)


def test_empty_held_out():
    data = peaks()
    plan = manual(data)
    plan["held_out"] = []
    with pytest.raises(ValueError, match="two whole groups"):
        training(data, plan)


def test_decimal_limits():
    limits = {"limit": Decimal("0.1"), "training_limit": Decimal("0.2")}
    assert rank({"A": prediction(peaks())}, **limits)["inside"] == ["A"]
    with pytest.raises(ValueError, match="ranking arguments"):  # Decimal refuses to compare it
        rank({"A": prediction(peaks())}, limit=Decimal("NaN"))


def test_internal_errors_stay_visible():
    """Only a wrong record is a ValueError. A fault of the program must not look like one."""
    record = prediction(peaks())
    with patch.object(heldout, "variance", side_effect=TypeError("internal")), pytest.raises(TypeError, match="internal"):
        rank({"A": record}, limit=0.1)
