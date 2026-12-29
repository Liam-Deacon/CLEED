"""Experimental fits. The reference calculation uses the published equations in scalar decimal arithmetic."""

import json
import runpy
import subprocess
import sys
import warnings
from decimal import Decimal, localcontext
from pathlib import Path

import numpy as np
import pytest

import cleed
from cleed.fitting import Group, Objective, Parameter, fit

ROOT = Path(__file__).resolve().parents[2]
TARGET = (0.12, -0.08, 0.055)
STARTS = [(0, 0, 0), (0.2, 0.1, -0.1), (-0.12, -0.16, 0.15), (0.07, -0.15, -0.08), (-0.1, 0.08, 0.09)]


def peaks(positions):
    """One peak per height in angstrom, on a 0.5 eV grid."""
    energy = np.arange(40.0, 120.5, 0.5)
    columns = [0.15 + 1 / (1 + ((energy - 70 - 10 * z) / 5) ** 2) for z in positions]
    return cleed.Curves(energy, [(i, 0) for i in range(len(columns))], np.column_stack(columns))


def objective():
    """Build an invented height fit in angstrom."""
    def calculate(surface):
        return peaks([atom.z for atom in surface.atoms])

    parameters = [Parameter(name, "angstrom", 0, (-0.4, 0.4), 0.04) for name in "abc"]
    groups = [Group("a", [(0, "z", 1), (3, "z", -0.5)]), Group("b", [(1, "z", 1)]), Group("c", [(2, "z", 1)])]
    return Objective(cleed.InputFile("po: X 0 0 0\n" * 4), parameters, groups, calculate,
                     peaks([*TARGET, -TARGET[0] / 2]), solver="peaks/1", inputs={}, budget=2500, factor="rs")


def test_restarts():
    """Recover three positions in angstrom from each start and verify the JSON record."""
    singles = [fit(objective(), [start]) for start in STARTS]
    for start, result in zip(STARTS, singles):
        error = max(abs(np.array(result.values) - TARGET))
        print("start", start, "end", result.values, "error (angstrom)", error, "calls", result.calls)
        assert error <= 0.002 and result.calls <= 500
    run = objective()
    best = fit(run, STARTS)
    assert best.total == min(r.total for r in singles)
    assert best.calls == run.calls == sum(r.calls for r in singles)
    assert sum(beam.contribution for beam in best.beams) == pytest.approx(best.total, abs=1e-25)
    record = best.to_record()
    assert record["factor"] == "rs" and record["solver"] == "peaks/1"
    assert record["driver"]["starts"] == list(map(list, STARTS))
    assert record["groups"][0]["terms"][1] == [3, "z", -0.5]
    assert record["points"] == 4 * 159 and record["scale"] is None
    assert record == json.loads(json.dumps(record, allow_nan=False))
    record["reference"]["energy"][0] = 0
    assert best.to_record()["reference"]["energy"][0] == 40


def test_simplex_keeps_fixed_height():
    """Averaging three copies of 0.1 angstrom can round away from the fixed height."""
    parameters = [Parameter(name, "angstrom", 0, (-0.4, 0.4), 0.04) for name in "abc"]
    parameters.append(Parameter("d", "angstrom", 0.1, (0, 1), 0.1, fixed=True))
    groups = [Group(p.name, [(i, "z", 1)]) for i, p in enumerate(parameters)]
    surface = cleed.InputFile("po: X 0 0 0\n" * 3 + "po: X 0 0 0.1")

    def calculate(structure):
        assert structure.atoms[3].z == 0.1
        return peaks([atom.z for atom in structure.atoms])

    run = Objective(surface, parameters, groups, calculate, peaks([*TARGET, 0.1]),
                    solver="peaks/1", inputs={}, budget=500, factor="rs")
    result = fit(run, [[0, 0, 0, 0.1]])
    assert result.values[-1] == 0.1
    assert result.values[:3] == pytest.approx(TARGET, abs=0.002)


def test_symmetry_and_fixed():
    """Check tied and fixed positions in angstrom, warnings and the evaluation limit."""
    surface = cleed.InputFile("po: A 1 0 2\npo: A -1 0 2\n")
    bulk = cleed.InputFile("a1: 4 0 0\na2: 0 4 0\na3: 0 0 -2\nm1: 1 0\nm2: 0 1\npb: B 0 0 0")
    group = Group.height("z", cleed.find_symmetry(surface, bulk), 0)
    assert tuple(group.terms) == ((0, "z", 1.0), (1, "z", 1.0))

    def calculate(structure):
        assert [a.z for a in structure.atoms] == [2.1, 2.1]
        assert structure.atoms[0].x == 1
        warnings.warn("example warning", cleed.CleedWarning, stacklevel=2)
        return peaks([1])

    parameters = [Parameter("z", "angstrom", 2, (1, 3), 0.1), Parameter("x", "angstrom", 1, (1, 1), 0.1, True)]
    run = Objective(surface, parameters, [group, Group("x", [(0, "x", 1)])], calculate, peaks([1]),
                    solver="test/1", inputs={"bulk": str(bulk)}, budget=3, factor="rs")
    for trial in [(2.1, 0.5), (3.2, 1)]:
        with pytest.raises(ValueError):
            run(trial)
    result = run([2.1, 1])
    assert result.warnings == ("example warning",)
    assert result.inputs == {"bulk": str(bulk)}
    assert result.total == 0 and result.calls == 3 and surface.atoms[0].z == 2
    with pytest.raises(cleed.CleedError, match="budget"):
        run([2.1, 1])


def score(reference, calculate):
    """Compare one trial on the reference grid in eV."""
    return Objective(cleed.InputFile(""), [], [], calculate, reference,
                     solver="curves/1", inputs={}, budget=1, factor="rs")


def test_invalid_answers():
    """Reject unusable solver replies without assigning a dimensionless R."""
    reference = peaks([1])

    def failed(_):
        raise RuntimeError("calculation failed")

    run = score(reference, failed)
    with pytest.raises(RuntimeError, match="calculation failed"):
        run([])
    assert run.calls == 1
    bad = peaks([1])
    bad.intensity[3, 0] = np.nan
    missing = cleed.Curves(np.delete(reference.energy, 25), [(0, 0)], np.delete(reference.intensity, 25, axis=0))
    shifted = cleed.Curves(reference.energy + 0.1, reference.beams, reference.intensity)
    wrong = cleed.Curves(reference.energy, [(1, 0)], reference.intensity)
    masked = peaks([1])
    masked.intensity = np.ma.masked_array(masked.intensity)
    masked.intensity[10] = np.ma.masked
    complex_energy = cleed.Curves(reference.energy + 1j, reference.beams, reference.intensity)
    for answer in (None, np.nan, bad, missing, shifted, wrong, peaks([1, 1]), masked, complex_energy):
        run = score(reference, lambda _, answer=answer: answer)
        with pytest.raises(ValueError):
            run([])
        assert run.calls == 1
    with pytest.raises(ValueError, match="uniform"):
        score(missing, lambda _: missing)([])
    with pytest.raises(ValueError, match="one R factor"):
        Objective(cleed.InputFile(""), [], [], failed, reference, solver="x", inputs={}, budget=1, factor="rp+rs")


def decimal_rs(one, two):
    """Evaluate dimensionless smooth R with 60-digit arithmetic at 4 eV."""
    # Directly from Imre et al., equations (5), (9) to (12). The grid spacing is 0.5 eV.
    def y(left, middle, right):
        first = right - left
        second = 4 * (left + right - 2 * middle)
        norm = middle**2 + 4 * vi**2 * first**2
        if second > 0:
            one = 4 / vi**2 * (middle / second - first**2 / (2 * second**2)) + Decimal("0.15")
            if one > 0:
                two = one / (1 + one**2).sqrt()
                norm += two**2 * vi**4 * second**2
        return first / norm.sqrt() if norm else Decimal(0)

    with localcontext() as context:
        context.prec = 60
        vi = Decimal(4)
        numerator = denominator = Decimal(0)
        for i in range(1, len(one) - 1):
            a, b = (y(*map(Decimal, values[i - 1:i + 2])) for values in (one, two))
            weight = 1 if i in (1, len(one) - 2) else 2
            numerator += weight * (a - b) ** 2
            denominator += weight * (a**2 + b**2)
        return float(numerator / denominator)


@pytest.mark.parametrize("power", [2, 4])
def test_smooth_factor(power):
    """Compare dimensionless R on two analytic curves, including an isolated zero."""
    energy = np.arange(40.0, 60.5, 0.5)
    x = (energy - 50) / 4
    a = x**power
    b = 0.015 + (x - 0.125)**power / (1 + x**2)

    def beam(values):
        return cleed.Curves(energy, [(1, 0)], values[:, None])

    run = score(beam(a), lambda _: beam(b))
    expected = decimal_rs(a, b)
    result = run([])
    print("power", power, "rs", result.total, "decimal", expected, "relative", abs(result.total / expected - 1))
    assert result.total == pytest.approx(expected, rel=1e-10, abs=0)
    assert result.beams[0].value == result.total and result.points == 39
    assert score(beam(a), lambda _: beam(3 * a))([]).total <= 1e-14
    for values in (np.zeros_like(x), np.ones_like(x)):
        assert score(beam(a), lambda _, values=values: beam(values))([]).total == pytest.approx(1)
        with pytest.raises(ValueError, match="undefined"):
            score(beam(values), lambda _, values=values: beam(values))([])


def test_pendry(tmp_path):
    """Check file input, control weights and the common energy shift in eV."""
    reference = peaks([0.1, -0.2])
    curves = peaks([0.2, -0.25])
    for i in range(2):
        np.savetxt(tmp_path / str(i), np.c_[reference.energy, reference.intensity[:, i]])
    control = tmp_path / "test.ctr"
    control.write_text("ef=0:ti=(0,0):wt=1.\nef=1:ti=(1,0):wt=2.\n")
    run = Objective(cleed.InputFile(""), [], [], lambda _: curves, control, solver="peaks/1", inputs={}, budget=2)
    result = run([])
    direct = cleed.r_factor(control, curves)
    assert result.factor == "rp" and result.total == direct.value and result.shift_ev == direct.shift
    assert [b.weight for b in result.beams] == [1, 2] and result.points > 0
    assert sum(b.contribution for b in result.beams) == pytest.approx(direct.value, abs=6e-6)
    assert result.to_record()["reference"]["files"]["1"] == (tmp_path / "1").read_text()
    control.write_text("ef=0:ti=(0,0):wt=1.\n")
    with pytest.raises(cleed.CleedError, match="changed"):
        run([])


def test_pendry_arrays_and_gaps(tmp_path):
    """Compare in memory and on disk with two disjoint ranges in eV."""
    reference = peaks([0.1])
    theory = peaks([0.2])
    keep = (reference.energy < 85) | (reference.energy > 100)
    reference = cleed.Curves(reference.energy[keep], reference.beams, reference.intensity[keep])
    control = tmp_path / "test.ctr"
    np.savetxt(tmp_path / "beam", np.c_[reference.energy, reference.intensity[:, 0]])
    control.write_text("ef=beam:ti=(0,0):wt=1.\n")
    run = Objective(cleed.InputFile(""), [], [], lambda _: theory, reference, solver="peaks/1", inputs={}, budget=1)
    result = run([])
    direct = cleed.r_factor(control, theory)
    assert (result.total, result.shift_ev) == (direct.value, direct.shift)
    assert result.points == int(direct.range / 0.5) + 2
    assert result.beams[0].contribution == pytest.approx(result.total, abs=6e-6)


def test_fraction_profile():
    """Check the unitless profile and the effect of refitting height in angstrom."""
    fits = runpy.run_path(str(ROOT / "examples" / "fraction_profile.py"))["examples"]()
    distinct, exchanged, height = (fits[key] for key in ("distinct", "exchanged", "height"))
    assert distinct.condition < 100 and abs(distinct.fractions["A"] - 0.35) <= 0.005
    assert abs(distinct.scale - 1.7) < 1e-8
    assert distinct.fractions == pytest.approx(exchanged.fractions, abs=1e-10)
    np.testing.assert_allclose(distinct.residual, exchanged.residual[::-1], atol=1e-10, rtol=0)
    assert height.condition > 100 and height.residual[60] < distinct.residual[60] / 10
    assert fits["proportional"].residual.max() < 1e-10
    for key in ("proportional", "similar"):
        assert fits[key].condition >= 1e6 or np.ptp(fits[key].residual) <= 1e-8
        assert fits[key].fractions is None


def direct_crfac(folder, control, theory, options=()):
    """Read the printed Pendry score, RR, shift and range in eV from the program."""
    path = folder / "direct.res"
    theory.write(path)
    command = [cleed.find_program("crfac"), "-c", control.name, "-t", str(path), *options]
    output = subprocess.run(command, cwd=control.parent, check=True, capture_output=True, text=True)
    return cleed.RFactor(*map(float, output.stdout.splitlines()[-1].split()[:4]))


def measured_case(name, folder, monkeypatch):
    """Prepare the measured example with its optical potential in eV."""
    monkeypatch.setattr(sys, "path", sys.path.copy())
    return runpy.run_path(str(ROOT / "examples" / "measured" / "run.py"))["Case"](name, folder)


@pytest.mark.parametrize("name", ["ag100", "tite2", "ni111-o", "ir100-o", "fe2o3", "nicu", "nio", "rubenz"])
def test_measured_controls(name, tmp_path, monkeypatch):
    """Exercise the measured controls with one deterministic theory, independent of scattering tables."""
    from cleed.convergence import beams_of

    examples = ROOT / "examples"
    options, settings = [], {}
    if name in ("nicu", "nio", "rubenz"):
        control, = (examples / "models" / name).glob("*.ctr")
    else:
        case = measured_case(name, tmp_path, monkeypatch)
        control = tmp_path / "surface.ctr"
        settings = dict(vi=case.v, shift=(-15, 15, 0.25))
        options = ["-v", str(case.v), "-s", "-15,15,0.25"]
    energy = np.arange(1.0, 1001.0)
    beams = beams_of(control)
    theory = cleed.Curves(energy, beams, 2 + np.cos(energy[:, None] / 8 + np.arange(len(beams))))
    run = Objective(cleed.InputFile(""), [], [], lambda _: theory, control, solver="cosine/1",
                    inputs={}, budget=1, **settings)
    result = run([])
    direct = direct_crfac(tmp_path, control, theory, options)
    print(name, "crfac", direct.value, direct.shift, "fit", result.total, result.shift_ev,
          "beams", len(result.beams), "points", result.points)
    assert result.factor == "rp" and result.total == direct.value and result.shift_ev == direct.shift
    count = sum(line.startswith("ef=") for line in control.read_text("latin-1").splitlines())
    assert result.points > 0 and len(result.beams) == count
    assert sum(b.contribution for b in result.beams) == pytest.approx(direct.value, abs=6e-6)


def test_live_calculation(tmp_path):
    """Use the installed non-symmetric solver and the Cu/Ni example."""
    folder = ROOT / "examples" / "models" / "nicu"
    surface = cleed.InputFile.read(folder / "Ni111_Cu.inp")
    bulk = cleed.InputFile.read(folder / "Ni111_Cu.bul")
    control = folder / "Ni111_Cu.ctr"
    phase = ROOT / "data" / "phase"
    calculations = []

    def calculate(structure):
        curves = cleed.calculate(structure, bulk, phase=phase)
        calculations.append(curves)
        return curves

    run = Objective(surface, [], [], calculate, control, solver="cleed_nsym/" + (ROOT / "VERSION").read_text().strip(),
                    inputs={"bulk": str(bulk), "phase": "data/phase"}, budget=1)
    result = run([])
    direct = direct_crfac(tmp_path, control, calculations[0])
    print("live nicu", "crfac", direct.value, direct.shift, "fit", result.total, result.shift_ev,
          "beams", len(result.beams), "points", result.points)
    assert result.total == direct.value and result.shift_ev == direct.shift and len(result.beams) == 5


def test_live_silver(tmp_path, monkeypatch):
    """Compare the published Ag structure with the measured curves, including the shift in eV."""
    case = measured_case("ag100", tmp_path, monkeypatch)
    surface = case.read("published")
    control = tmp_path / "surface.ctr"
    theory = case.curves(surface, True)
    run = Objective(surface, [], [], lambda _: theory, control, solver="cleed_sym/" + (ROOT / "VERSION").read_text().strip(),
                    inputs={"bulk": str(case.bulk), "phase": "examples/measured/ag100"},
                    vi=case.v, shift=(-15, 15, 0.25), budget=1)
    result = run([])
    direct = direct_crfac(tmp_path, control, theory, ["-v", str(case.v), "-s", "-15,15,0.25"])
    print("live ag100", "crfac", direct.value, direct.shift, "fit", result.total, result.shift_ev,
          "beams", len(result.beams), "points", result.points)
    assert result.total == direct.value and result.shift_ev == direct.shift and result.points > 0
