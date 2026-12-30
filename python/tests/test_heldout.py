"""Tests with invented curves and surfaces. All energies are in eV."""

import json
import math
import re
import textwrap
from copy import deepcopy
from pathlib import Path

import numpy as np
import pytest

import cleed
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
    run = Objective(InputFile(""), [], [], lambda _, values: theory, training(data, plan),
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
    assert test["range_ev"] == pytest.approx(155, abs=1e-8, rel=0)
    assert test["points"] == 314
    assert [row["beam"] for row in test["beams"]] == [[2, 0], [1.5, 0]]
    assert [row["points"] for row in test["beams"]] == [162, 152]
    assert test["beams"][1]["intervals_ev"] == [[45, 80], [100, 140]]
    pairs = [((data.energy, data[b]), (theory.energy, theory[b])) for b in BEAMS[2:]]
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
        prediction(peaks(), grid=(-1, 1, 0.5)),
        prediction(peaks(), grid=(0, 0, 1)),
        prediction(peaks(), data=peaks((1, 0, 0, 0))),
        prediction(peaks(), data=peaks((0, 0, 1, 0))),
    ]
    for column in (0, 2):
        delayed = peaks()
        delayed.intensity[:10, column] = 0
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
    with pytest.warns(cleed.CleedWarning, match="not used"), pytest.raises(cleed.CleedError):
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
