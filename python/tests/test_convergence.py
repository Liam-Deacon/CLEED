"""Test of the settings lm and ep with the real programs, for a few energies."""

import csv
from pathlib import Path

import cleed
import numpy as np
import pytest
from cleed import _commands, convergence
from cleed.__main__ import main

ROOT = Path(__file__).resolve().parents[2]
NICU = ROOT / "examples" / "models" / "nicu"
PHASE = ROOT / "data" / "phase"


@pytest.fixture(autouse=True)
def phase_shifts(monkeypatch):
    monkeypatch.setenv("CLEED_PHASE", str(PHASE))


@pytest.fixture
def bulk():
    bulk = cleed.InputFile.read(NICU / "Ni111_Cu.bul")
    bulk["ef"] = 190
    return bulk


def short_phase_shifts(folder, last):
    """The same phase shifts without those above l = last. The first line still promises 9, like that of Cu_BVH."""
    for name in ("Cu_BVH", "Ni_BVH"):
        lines = (PHASE / f"{name}.phs").read_text("latin-1").split("\n")
        for number in range(2, len(lines), 2):
            lines[number] = " ".join(found[1] for found in convergence._NUMBER.finditer(lines[number]))
            lines[number] = " ".join(lines[number].split()[: last + 1])
        (folder / f"{name}.phs").write_text("\n".join(lines))


def test_highest_l(tmp_path):
    assert convergence.highest_l("Ni_BVH", PHASE) == 9
    assert convergence.highest_l("Cu_BVH", PHASE) == 8  # its first line promises 9
    assert convergence.highest_l("Ni_Wakoh_cs", PHASE) == 11
    path = tmp_path / "a.phs"
    path.write_text("# comment\n2 3 eV\n10.\n0.1-0.2 .3 .4\n20.\n-0.1-0.2 0.3\n\n")
    assert convergence.highest_l("a", tmp_path) == 2
    if str(path).startswith("/"):  # the LEED programs know a full path only by this sign, so not on Windows
        assert convergence.highest_l(str(path)) == 2


def test_beams_of_a_control_file(tmp_path):
    (tmp_path / "a.ctr").write_text(
        "# ef=x:ti=(9,9)\nef=a(1).iv:ti=(1.00,1.00)+(2.00,-1.00):id=1:wt=1.\nwt=1:ti=0.2*(1,1)-(0.33, 0)*2:ef=b.iv\n\n")
    assert convergence.beams_of(tmp_path / "a.ctr") == [(1, 1), (2, -1), (0.33, 0)]


def test_a_chance_agreement_does_not_count():
    steps = [convergence.Step("lm", str(i), 0, r, 0, 0) for i, r in enumerate([0.1, 0.004, 0.02, 0.0049, 0.0001, 0])]
    assert [convergence._first_good(steps, accuracy) for accuracy in (0.005, 0.03, 0.2)] == [3, 1, 0]


def test_difference_of_known_curves():
    energy = np.arange(50.0, 200, 4)
    wave = 1.5 + np.sin(energy / 8)
    start = np.where(energy < 80, 0, wave)  # a beam which leaves the crystal at 80 eV
    one = cleed.Curves(energy, [(0, 0), (1, 0), (2, 0)], np.column_stack([100 * wave, wave, 0.01 * start]))
    assert convergence.difference(one, one, one.beams, 4) == (0, 0)
    # another scale: the same for Pendry, and a change of 30 % of the only strong beam. (0,0) and (2,0) do not count
    two = cleed.Curves(energy, one.beams, one.intensity * [5, 0.7, 9])
    r_factor, change = convergence.difference(one, two, one.beams, 4)
    assert r_factor < 1e-12 and change == pytest.approx(0.3)
    shifted = cleed.Curves(energy, [(1, 0)], (1.5 + np.sin(energy / 8 + 0.5))[:, None])
    assert 0.02 < convergence.difference(one, shifted, [(1, 0)], 4)[0] < 1


@pytest.mark.parametrize("lm, same", [(7, True), (0, False)])
def test_the_last_energy_only_changes_the_others_without_lm(bulk, lm, same):
    """The beams are chosen for each energy. But without ``lm`` the programs take it from ``ef``."""
    bulk["lm"] = lm
    longer = bulk.copy()
    longer["ef"] = 330
    one, two = (cleed.calculate(NICU / "Ni111_Cu.inp", file) for file in (bulk, longer))
    assert all(np.array_equal(one[beam], two[beam][: len(one.energy)]) for beam in one.beams) == same


def test_converge(bulk):
    result = cleed.converge(NICU / "Ni111_Cu.inp", bulk, NICU / "Ni111_Cu.ctr", processes=2)
    lm, ep = ([step for step in result.steps if step.setting == name] for name in ("lm", "ep"))
    assert [step.value for step in lm][:4] == ["4", "5", "6", "7"] and lm[-1].r_factor == lm[-1].largest == 0
    assert np.all(np.diff([step.r_factor for step in lm]) <= 0) and max(step.r_factor for step in ep) < 0.005
    assert result.converged and result.highest_l == {"Cu_BVH": 8, "Ni_BVH": 9}
    assert result.finest == {"lm": "9", "ep": "1.e-5"}  # not less than lm in the bulk file
    assert result.beams == [(1, 1), (2, -1), (1, 0), (0, 1), (0, 2), (2, 0)]
    # the recommended lines are good enough in a calculation of their own, and one step less of lm is not
    exact, good, less = (cleed.calculate(NICU / "Ni111_Cu.inp", cleed.InputFile(f"{bulk}lm: {lm}\nep: {ep}\n"))
                         for lm, ep in (("9", "1.e-5"), result.settings.values(), (int(result.settings["lm"]) - 1, "1.e-5")))
    good, less = (convergence.difference(exact, curves, result.beams, 4)[0] for curves in (good, less))
    assert good == pytest.approx(result.r_factor, abs=5e-4) and good < 0.005 < less


def test_two_steps_with_the_same_error(bulk, tmp_path, capsys):
    """Here lm: 6 and lm: 7 are almost the same (R = 0.0006), but both are wrong: R = 0.011 and 0.007 to lm: 9."""
    bulk["ei"], bulk["ef"], bulk["lm"] = 310, 334, 5
    (tmp_path / "a.ctr").write_text("ef=a.iv:ti=(0,1):id=1:wt=1\n")
    results = [cleed.converge(NICU / "Ni111_Cu.inp", bulk, tmp_path / "a.ctr", processes=number) for number in (1, 3)]
    for result in results:
        lm = [step for step in result.steps if step.setting == "lm"]
        assert lm[3].change < 0.001 and lm[2].r_factor > 0.01 and lm[3].r_factor > 0.005
        assert result.settings["lm"] == "8" and result.finest["lm"] == "9" and not result.converged
    assert [step.r_factor for step in results[0].steps] == [step.r_factor for step in results[1].steps]
    convergence._print(results[0], 0.005)
    assert "ONLY ONE STEP: the phase shifts end at l = 9" in capsys.readouterr().out


def test_the_finest_calculation_is_two_steps_better(bulk):
    bulk["lm"] = 4
    result = cleed.converge(NICU / "Ni111_Cu.inp", bulk, NICU / "Ni111_Cu.ctr")
    assert result.settings["lm"] == "5" and result.finest == {"lm": "7", "ep": "1.e-5"} and result.converged


def test_phase_shifts_which_end_too_early(bulk, tmp_path, monkeypatch, capsys):
    short_phase_shifts(tmp_path, 5)
    monkeypatch.setenv("CLEED_PHASE", str(tmp_path))
    bulk.write(tmp_path / "a.bul")
    table = tmp_path / "a.csv"
    assert main(["converge", str(NICU / "Ni111_Cu.inp"), "-b", str(tmp_path / "a.bul"), "-o", str(table)]) == 0
    output, _ = capsys.readouterr()
    assert "end at: Cu_BVH l = 5, Ni_BVH l = 5" in output and "NOT CONVERGED: the phase shifts end" in output
    assert "lines are enough" not in output
    with open(table, encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    assert [row["value"] for row in rows if row["setting"] == "lm"] == ["4", "5"]
    assert float(rows[1]["r_step"]) > 0.005


def test_settings_which_are_not_good_enough(bulk, tmp_path, capsys):
    bulk["lm"] = 4
    bulk.write(tmp_path / "a.bul")
    assert main(["converge", str(NICU / "Ni111_Cu.inp"), "-b", str(tmp_path / "a.bul"), "-p", "2"]) == 0
    output, _ = capsys.readouterr()
    assert "Your bulk file (lm: 4, ep: 1.e-2)" in output and "NOT GOOD ENOUGH" in output and "NOT CONVERGED" not in output


def test_cleed_in_the_terminal_knows_the_commands(monkeypatch, capsys):
    """``cleed`` is also the name of a program."""
    for command in ("converge", "errors"):
        monkeypatch.setattr("sys.argv", ["cleed", command, "missing.inp"])
        assert _commands.cleed() == 1
        assert "FileNotFoundError" in capsys.readouterr().err
