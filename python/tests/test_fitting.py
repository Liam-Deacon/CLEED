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
from cleed import core
from cleed.fitting import FitError, Group, Objective, Parameter, fit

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
    def calculate(surface, values):
        return peaks([atom.z for atom in surface.atoms])

    parameters = [Parameter(name, "angstrom", 0, (-0.4, 0.4), 0.04) for name in "abc"]
    groups = [Group("a", [(0, "z", 1), (3, "z", -0.5)]), Group("b", [(1, "z", 1)]), Group("c", [(2, "z", 1)])]
    return Objective(cleed.InputFile("po: X 0 0 0\n" * 4), parameters, groups, calculate,
                     peaks([*TARGET, -TARGET[0] / 2]), solver="peaks/1", inputs={}, budget=2500, factor="rs", shift=(0, 0, 0.5))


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
    assert len(best.ends) == len(STARTS)
    assert [end.total for end in best.ends] == [r.total for r in singles]
    assert all(end.reason == "tolerance" for end in best.ends)
    assert best.calls == run.calls == sum(r.calls for r in singles)
    assert sum(beam.contribution for beam in best.beams) == pytest.approx(best.total, abs=1e-25)
    record = best.to_record()
    assert record["factor"] == "rs" and record["solver"] == "peaks/1"
    assert record["driver"]["starts"] == list(map(list, STARTS))
    assert record["groups"][0]["terms"][1] == [3, "z", -0.5]
    assert record["points"] == 4 * 161 and record["scale"] is None
    assert record == json.loads(json.dumps(record, allow_nan=False))
    record["reference"]["energy"][0] = 0
    assert best.to_record()["reference"]["energy"][0] == 40


def test_simplex_keeps_fixed_height():
    """Averaging three copies of 0.1 angstrom can round away from the fixed height."""
    parameters = [Parameter(name, "angstrom", 0, (-0.4, 0.4), 0.04) for name in "abc"]
    parameters.append(Parameter("d", "angstrom", 0.1, (0, 1), 0.1, fixed=True))
    groups = [Group(p.name, [(i, "z", 1)]) for i, p in enumerate(parameters)]
    surface = cleed.InputFile("po: X 0 0 0\n" * 3 + "po: X 0 0 0.1")

    def calculate(structure, values):
        assert structure.atoms[3].z == 0.1
        return peaks([atom.z for atom in structure.atoms])

    run = Objective(surface, parameters, groups, calculate, peaks([*TARGET, 0.1]),
                    solver="peaks/1", inputs={}, budget=500, factor="rs", shift=(0, 0, 0.5))
    result = fit(run, [[0, 0, 0, 0.1]])
    assert result.values[-1] == 0.1
    assert result.values[:3] == pytest.approx(TARGET, abs=0.002)


def test_symmetry_and_fixed():
    """Check tied and fixed positions in angstrom, warnings and the evaluation limit."""
    surface = cleed.InputFile("po: A 1 0 2\npo: A -1 0 2\n")
    bulk = cleed.InputFile("a1: 4 0 0\na2: 0 4 0\na3: 0 0 -2\nm1: 1 0\nm2: 0 1\npb: B 0 0 0")
    group = Group.height("z", cleed.find_symmetry(surface, bulk), 0)
    assert tuple(group.terms) == ((0, "z", 1.0), (1, "z", 1.0))

    def calculate(structure, values):
        assert [a.z for a in structure.atoms] == [2.1, 2.1]
        assert structure.atoms[0].x == 1
        warnings.warn("example warning", cleed.CleedWarning, stacklevel=2)
        return peaks([1])

    parameters = [Parameter("z", "angstrom", 2, (1, 3), 0.1), Parameter("x", "angstrom", 1, (1, 1), 0.1, True)]
    run = Objective(surface, parameters, [group, Group("x", [(0, "x", 1)])], calculate, peaks([1]),
                    solver="test/1", inputs={"bulk": str(bulk)}, budget=3, factor="rs", shift=(0, 0, 0.5))
    for trial in [(2.1, 0.5), (3.2, 1)]:
        with pytest.raises(ValueError):
            run(trial)
    with pytest.warns(cleed.CleedWarning, match="example warning"):
        result = run([2.1, 1])
    assert result.warnings == ("example warning (R=0, 161 points)",)
    assert result.inputs == {"bulk": str(bulk)}
    assert result.total == 0 and result.calls == 3 and surface.atoms[0].z == 2
    with pytest.raises(cleed.CleedError, match="budget"):
        run([2.1, 1])


def score(reference, calculate):
    """Compare one trial on the reference grid in eV."""
    return Objective(cleed.InputFile(""), [], [], calculate, reference,
                     solver="curves/1", inputs={}, budget=1, factor="rs", shift=(0, 0, 0.5))


def test_invalid_answers():
    """Reject unusable solver replies without assigning a dimensionless R."""
    reference = peaks([1])

    def failed(_, values):
        raise RuntimeError("calculation failed")

    run = score(reference, failed)
    with pytest.raises(RuntimeError, match="calculation failed"):
        run([])
    assert run.calls == 1
    bad = peaks([1])
    bad.intensity[3, 0] = np.nan
    wrong = cleed.Curves(reference.energy, [(1, 0)], reference.intensity)
    masked = peaks([1])
    masked.intensity = np.ma.masked_array(masked.intensity)
    masked.intensity[10] = np.ma.masked
    complex_energy = cleed.Curves(reference.energy + 1j, reference.beams, reference.intensity)

    def reply(answer):
        return lambda surface, values: answer

    for answer in (None, np.nan, bad, wrong, masked, complex_energy):
        run = score(reference, reply(answer))
        with pytest.raises(ValueError):
            run([])
        assert run.calls == 1
    with pytest.raises(ValueError, match="one R factor"):
        Objective(cleed.InputFile(""), [], [], failed, reference, solver="x", inputs={}, budget=1, factor="rp+rs")


def _smooth_y(intensity: np.ndarray, step: float, vi: float) -> np.ndarray:
    """Imre et al., J. Phys. Condens. Matter 38, 105001 (2026), pp. 8–9, equations (9)–(12)."""
    # Work in E/vi and relative intensities. Multiply both arguments of y2 by curvature squared
    # to avoid division by a small second derivative at an inflection point.
    peak = intensity.max(axis=0)
    samples = intensity / np.where(peak > 0, peak, 1.0)
    middle = samples[1:-1]
    slope = (samples[2:] - samples[:-2]) * (0.5 * vi / step)
    curvature = np.diff(samples, n=2, axis=0) * (vi / step) ** 2
    scaled = 4 * (middle * curvature - 0.5 * slope**2) + 0.15 * curvature**2
    y2 = np.divide(scaled, np.hypot(scaled, curvature**2), out=np.zeros_like(scaled),
                   where=(curvature > 0) & (scaled > 0))
    norm = np.hypot(np.hypot(middle, 2 * slope), y2 * curvature)
    return np.divide(slope, norm, out=np.zeros_like(slope), where=norm > 0) / vi


def _smooth(reference: cleed.Curves, curves: cleed.Curves, vi: float) -> float:
    energy = reference.energy
    if (len(energy) < 4 or not np.array_equal(energy, curves.energy)
            or not np.allclose(np.diff(energy), energy[1] - energy[0], rtol=1e-10, atol=0)):
        raise ValueError("rs needs at least four points on the same uniform energy grid")
    if set(curves.beams) != set(reference.beams):
        raise ValueError("rs needs the same beam indices")
    order = [curves.beams.index(beam) for beam in reference.beams]
    measured, theory = (_smooth_y(table, energy[1] - energy[0], vi)
                        for table in (reference.intensity, curves.intensity[:, order]))
    # Trapezoids on the common interior. The constant energy step cancels in the ratio.
    weights = np.ones(len(measured))
    weights[[0, -1]] = 0.5
    numerator = weights @ (measured - theory) ** 2
    denominator = weights @ (measured**2 + theory**2)
    if (denominator == 0).any():
        raise ValueError("rs is undefined for two curves without structure")
    norm = denominator.sum()
    return float(numerator.sum() / norm)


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

    raw = _smooth(beam(a), beam(b), 4)
    expected = decimal_rs(a, b)
    print("power", power, "raw", raw, "decimal", expected, "relative", abs(raw / expected - 1))
    assert raw == pytest.approx(expected, rel=1e-10, abs=0)
    result = score(beam(a), lambda _, values: beam(b))([])
    assert result.beams[0].value == result.total and result.points == 41
    assert score(beam(a), lambda _, values: beam(3 * a))([]).total <= 1e-14

    def flat(_, named):
        return beam(values)

    for values in (np.zeros_like(x), np.ones_like(x)):
        assert _smooth(beam(a), beam(values), 4) == pytest.approx(1)
        with pytest.raises(ValueError, match="undefined"):
            _smooth(beam(values), beam(values), 4)
        with pytest.raises(cleed.CleedError):
            score(beam(values), flat)([])


def test_pendry(tmp_path):
    """Check file input, control weights and the common energy shift in eV."""
    reference = peaks([0.1, -0.2])
    curves = peaks([0.2, -0.25])
    for i in range(2):
        np.savetxt(tmp_path / str(i), np.c_[reference.energy, reference.intensity[:, i]])
    control = tmp_path / "test.ctr"
    control.write_text("ef=0:ti=(0,0):wt=1.\nef=1:ti=(1,0):wt=2.\n")
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: curves, control, solver="peaks/1", inputs={}, budget=2)
    result = run([])
    direct = cleed.r_factor(control, curves)
    assert result.factor == "rp" and result.total == direct.value and result.shift_ev == direct.shift
    assert result.to_record()["shift"] == [-10, 10, 0.5]
    assert [b.weight for b in result.beams] == [1, 2] and result.points > 0
    assert sum(b.contribution for b in result.beams) == pytest.approx(direct.value, abs=6e-6)
    assert result.to_record()["reference"]["files"]["1"] == (tmp_path / "1").read_text()
    control.write_text("ef=0:ti=(0,0):wt=1.\n")
    with pytest.raises(cleed.CleedError, match="changed"):
        run([])


@pytest.mark.parametrize("factor", ["rp", "rs"])
def test_arrays_and_gaps(tmp_path, factor):
    """Compare in memory and on disk with two disjoint ranges in eV."""
    reference = peaks([0.1])
    theory = peaks([0.2])
    keep = (reference.energy < 85) | (reference.energy > 100)
    reference = cleed.Curves(reference.energy[keep], reference.beams, reference.intensity[keep])
    control = tmp_path / "test.ctr"
    np.savetxt(tmp_path / "beam", np.c_[reference.energy, reference.intensity[:, 0]])
    control.write_text("ef=beam:ti=(0,0):wt=1.\n")
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: theory, reference,
                    solver="peaks/1", inputs={}, budget=1, factor=factor)
    result = run([])
    direct = cleed.r_factor(control, theory, kind=factor)
    assert result.total == pytest.approx(direct.value, abs=1e-6)
    assert result.shift_ev == direct.shift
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
    assert distinct.scatter < 0.05
    for key in ("proportional", "similar", "height"):
        assert fits[key].scatter >= 0.05
        assert fits[key].fractions is None


def direct_crfac(folder, control, theory, options=()):
    """Read the printed R factor, RR, shift and range in eV from the program."""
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
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: theory, control, solver="cosine/1",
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

    def calculate(structure, values):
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
    run = Objective(surface, [], [], lambda _, values: theory, control, solver="cleed_sym/" + (ROOT / "VERSION").read_text().strip(),
                    inputs={"bulk": str(case.bulk), "phase": "examples/measured/ag100"},
                    vi=case.v, shift=(-15, 15, 0.25), budget=1)
    result = run([])
    direct = direct_crfac(tmp_path, control, theory, ["-v", str(case.v), "-s", "-15,15,0.25"])
    print("live ag100", "crfac", direct.value, direct.shift, "fit", result.total, result.shift_ev,
          "beams", len(result.beams), "points", result.points)
    assert result.total == direct.value and result.shift_ev == direct.shift and result.points > 0


def test_raw_and_library():
    """Compare independent and native smooth R on a 0.5 eV grid, then add 5% noise."""
    energy = np.arange(40, 240.5, 0.5)
    rng = np.random.default_rng(5)
    a, b = [cleed.Curves(energy, [(0, 0)], (0.2 + 1 / (1 + ((energy - centre) / 14)**2))[:, None])
            for centre in (130, 131.5)]
    for noise in (False, True):
        if noise:
            for curve in (a, b):
                curve.intensity *= 1 + rng.normal(0, 0.05, curve.intensity.shape)
        raw = _smooth(a, b, 4)
        native = score(a, lambda _, values: b)([]).total
        print("noise", noise, "raw", raw, "library", native, "difference", abs(raw - native))
        assert raw > 0 and native > 0
        if noise:
            assert abs(raw - native) > 0.02
        else:
            assert abs(raw - native) < 0.003


def test_fraction_units_and_noise():
    """Fit one invented beam, using angstrom or pm and different intensity units."""
    example = runpy.run_path(str(ROOT / "examples" / "fraction_profile.py"))
    profile = example["profile"]
    energy = np.arange(50, 150.5, 0.5)
    mean = 2 + 0.4 * np.sin(energy / 6)
    contrast = np.cos(energy / 4)
    slope = contrast + 0.003 * np.sin(energy / 3)
    data = 1.7 * (mean - 0.15 * contrast)

    def beam(column):
        return cleed.Curves(energy, [(1, 0)], column[:, None])

    def domains(factor):
        return {"A": beam(factor * (mean + contrast / 2)), "B": beam(factor * (mean - contrast / 2))}

    pair = domains(1)
    best = example["fit_fraction"](*pair.values(), beam(data))
    assert best.values[0] == pytest.approx(0.35, abs=0.005)
    assert best.to_record()["free"] == ["x"]
    for fixed in (True, False):
        baseline = profile(pair, data, None if fixed else slope)
        for observed, model, units in [(1e7, 1, 1), (1, 1e-4, 1), (300, 1e-4, 1), (1, 1, 100)]:
            result = profile(domains(model), data * observed, None if fixed else slope * model / units,
                             height_step=0.01 * units)
            print("fixed", fixed, "units", observed, model, units, result.condition, result.scatter, result.fractions)
            assert result.condition == pytest.approx(baseline.condition, rel=1e-6)
            assert result.scatter == pytest.approx(baseline.scatter, rel=1e-6)
            assert (result.fractions is not None) == fixed
    rng = np.random.default_rng(1)
    for _ in range(20):
        noisy = data * (1 + rng.normal(0, 0.01, data.shape))
        assert profile(pair, noisy, slope).fractions is None
        assert profile(pair, noisy).fractions is not None
    # Scale multiplies both the domain intensities and the height derivative.
    columns = example["_jacobian"](contrast, mean, 1.7, slope, 0.12, 0.01)
    np.testing.assert_allclose(columns[:, 2], 1.7 * (mean + 0.13 * slope) - 1.7 * (mean + 0.12 * slope))
    assert profile(pair, data, slope, noise=0.0001).fractions is not None
    # Noise levels on opposite sides of the fraction resolution of 0.05.
    low = profile(pair, data, slope, noise=0.0005)
    high = profile(pair, data, slope, noise=0.001)
    assert low.scatter < 0.05 and low.fractions is not None
    assert 0.05 < high.scatter < 0.5 and high.fractions is None
    rng = np.random.default_rng(1)
    sigma = 0.01 * np.sqrt(np.mean(data**2))
    noisy = [profile(pair, data + rng.normal(0, sigma, data.size), slope, noise=0.0005) for _ in range(200)]
    print("stated 0.05%, true 1%, determined", sum(p.fractions is not None for p in noisy), "of", len(noisy))
    assert all(p.fractions is None for p in noisy)
    print("scatter either side of cutoff", low.scatter, high.scatter)


@pytest.mark.parametrize("factor", ["rp", "rs"])
def test_array_comparison(factor):
    """Use the common shift in eV, even with reordered, rounded and additional beams."""
    reference, theory = peaks([0, 0.2]), peaks([-0.6, -0.25, 0])
    reference.beams = [(1/3, 0), (1, 0)]
    theory.beams = [(0.333333, 0), (1, 0), (9, 0)]
    reference.intensity[50, 0] = -0.01
    pairs = [((reference.energy, m), (theory.energy, t)) for m, t in zip(reference.intensity.T, theory.intensity.T)]
    expected = core.r_factor(pairs, factor, 3.5)
    theory.beams.reverse()
    theory.intensity = theory.intensity[:, ::-1]
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: theory, reference,
                    solver="peaks/1", inputs={}, budget=2, vi=3.5, factor=factor)
    reference.intensity[:] = 0
    reference.energy[:] = 0
    got = run([])
    assert got.total == pytest.approx(expected.value, abs=1e-12)
    assert got.shift_ev == expected.shift and got.factor == factor
    assert sum(b.contribution for b in got.beams) == pytest.approx(got.total, abs=1e-12)
    assert got.to_record()["reference"]["intensity"][50][0] == -0.01
    theory.intensity[2, 1] = -0.01
    with pytest.raises(ValueError, match="intensities"):
        run([])


def test_trial_data():
    """Reject a switch from 50–300 to 50–90 eV, a missing beam or a later beam onset."""
    energy = np.arange(50, 300.5, 0.5)
    columns = 2 + np.cos(energy[:, None] / 8 + [0, 1])
    full = cleed.Curves(energy, [(1, 0), (0, 1)], columns)
    answer = full
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: answer, full, solver="trial/1", inputs={}, budget=5)
    assert run([]).points == 1002
    answer = cleed.Curves(energy[:81], full.beams, columns[:81])
    with pytest.raises(ValueError, match="energies changed"):
        run([])
    answer = cleed.Curves(energy, [(1, 0)], columns[:, :1])
    with pytest.raises(ValueError, match="missing theory beam"):
        run([])
    answer = cleed.Curves(energy, full.beams, columns.copy())
    answer.intensity[:3, 0] = 0
    with pytest.raises(ValueError, match="compared points changed"):
        run([])
    answer = cleed.Curves(energy, full.beams[::-1], columns[:, ::-1])
    assert run([]).total == pytest.approx(0, abs=1e-12)


@pytest.mark.parametrize("factor", ["rp", "rs"])
def test_control_sum(tmp_path, factor):
    """Every component of a sum must exist. Data can be outside the control folder.

    The path is relative, because a colon ends it and a Windows drive has one.
    """
    observed = peaks([0])
    data = tmp_path / "observed.dat"
    np.savetxt(data, np.c_[observed.energy, observed.intensity[:, 0]])
    folder = tmp_path / "controls"
    folder.mkdir()
    control = folder / "test.ctr"
    control.write_text("ef=../observed.dat:ti=(1,0)+(0,1):wt=1.\n")
    answer = peaks([-0.1])
    answer.beams = [(1, 0)]
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: answer, control,
                    solver="peaks/1", inputs={}, budget=3, factor=factor)
    with pytest.raises(ValueError, match="missing theory beam"):
        run([])
    answer = peaks([-0.1, 0.3])
    answer.beams = [(1, 0), (0, 1)]
    result = run([])
    direct = direct_crfac(tmp_path, control, answer, ["-r", factor])
    assert result.total == direct.value and result.shift_ev == direct.shift
    assert len(result.to_record()["reference"]["files"]) == 1
    answer.intensity[:2, :] = 0
    with pytest.raises(ValueError, match="compared points"):
        run([])


def test_group_terms_and_solver_names():
    """Accumulate two moves in angstrom and supply all values, including an angle in degrees."""
    surface = cleed.InputFile("po: X 0 0 1.4")
    height = Parameter("height", "angstrom", 1.4, (0, 3), 0.1)
    delta = Parameter("delta", "angstrom", 0, (-1, 1), 0.1)
    angle = Parameter("angle", "degrees", 0, (0, 90), 2)
    groups = [Group("height", [(0, "z", 1)]), Group("delta", [(0, "z", 2)], relative=True)]

    def calculate(structure, values):
        assert values == {"height": 1.5, "delta": 0.2, "angle": 7}
        assert structure.atoms[0].z == pytest.approx(1.9)
        return peaks([0])

    def make(parameters, free):
        return Objective(surface, parameters, groups, calculate, peaks([0]), solver="test/1",
                         inputs={}, budget=1, free=free)

    assert make([height, delta, angle], ["angle"])([1.5, 0.2, 7]).total == 0
    with pytest.raises(ValueError, match="free"):
        make([height, delta, angle], ["angel"])
    with pytest.raises(ValueError, match="free"):
        make([height, delta, angle], [])
    with pytest.raises(ValueError, match="first coordinate"):
        make([Parameter("height", "angstrom", 1, (0, 3), 0.1), delta], [])
    bulk = cleed.InputFile("a1: 4 0 0\na2: 0 4 0\na3: 0 0 -2\nm1: 1 0\nm2: 0 1\npb: B 0 0 0")
    symmetry = cleed.find_symmetry(surface, bulk)
    for index in (-1, 1, 0.5, True):
        with pytest.raises(ValueError, match="atom"):
            Group.height("height", symmetry, index)


def single(calculate, budget=200, target=0.12345, shift=(0, 0, 0.5)):
    """One solver parameter in angstrom with a specified shift scan in eV."""
    return Objective(cleed.InputFile(""), [Parameter("z", "angstrom", 0, (-1, 1), 0.1)], [],
                     calculate, peaks([target]), free=["z"], solver="test/1", inputs={}, budget=budget, shift=shift)


def test_start_history():
    """A late failure preserves its best point in angstrom, then the next start finishes."""
    calls = []

    def calculate(surface, values):
        calls.append(values["z"])
        if len(calls) == 4:
            raise RuntimeError("interrupted solver")
        return peaks([values["z"]])

    run = single(calculate)
    with pytest.warns(cleed.CleedWarning) as caught:
        result = fit(run, [[-0.7], [0.3]], tolerance=1e-6)
    assert any("interrupted solver" in str(w.message) for w in caught)
    one, two = result.ends
    assert one.total > two.total and one.calls == 4 and "interrupted solver" in one.reason
    assert one.values[0] in calls[:3]
    assert two.reason == "tolerance" and result.total == two.total
    assert abs(result.values[0] - 0.12345) < 1e-6
    assert one.calls + two.calls == result.calls == len(calls)
    assert result.to_record()["ends"][0]["calls"] == 4
    assert result.to_record()["ends"][1]["points"] == result.points == two.points
    print("restarts", result.ends)


def test_partial_budget_and_first_failure():
    """Exhaustion and failures at all first points keep call counts and any valid R."""
    run = single(lambda _, values: peaks([values["z"]]), budget=30)
    with pytest.raises(FitError, match="budget") as failure:
        fit(run, [[-0.7], [0.8]], tolerance=1e-8)
    partial = failure.value
    assert partial.best.calls == run.calls == sum(e.calls for e in partial.ends) == 30
    assert partial.best.total == partial.ends[0].total and partial.best.ends == partial.ends
    assert partial.ends[0].reason == "budget" and partial.ends[1].calls == 0
    print("budget", partial.ends)

    def failed(surface, values):
        raise RuntimeError("no curves")

    with pytest.warns(cleed.CleedWarning), pytest.raises(FitError, match="no curves") as failure:
        fit(single(failed), [[0.1], [0.8]])
    assert failure.value.best is None
    assert len(failure.value.ends) == 2
    assert all(e.calls == 1 and e.total is None for e in failure.value.ends)


def test_fit_warnings():
    """Detect a constant answer, ending near a bound and the edge of a scan in eV."""
    with pytest.warns(cleed.CleedWarning) as caught:
        stale = fit(single(lambda _, values: peaks([0])), [[-0.4], [0.4]])
    assert any("same R" in str(item.message) for item in caught)
    assert any("different" in message for message in stale.warnings)
    with pytest.warns(cleed.CleedWarning, match="bound"):
        bound = fit(single(lambda _, values: peaks([values["z"]]), target=1.1), [[0.7]])
    assert bound.values == (1.0,) and bound.ends[0].reason == "tolerance"
    with pytest.warns(cleed.CleedWarning, match="edge"):
        edge = single(lambda _, values: peaks([0]), target=1.2, shift=(-10, 10, 0.5))([0])
    assert edge.shift_ev == 10 and "edge" in edge.warnings[0]
    # Closer than the initial step but far from the final simplex.
    inside = fit(single(lambda _, values: peaks([values["z"]]), target=0.95), [[0.7]])
    assert not any("bound" in message for message in inside.warnings)


def test_shift_changes_overlap():
    """The same solver grid permits overlap changes caused solely by a shared shift in eV."""
    run = single(lambda _, values: peaks([values["z"]]), target=0, shift=(-10, 10, 0.5))
    centre, shifted = run([0]), run([-0.6])
    assert centre.shift_ev == 0 and shifted.shift_ev == 6
    assert shifted.points < centre.points


def test_rounded_energies_and_zero_beam():
    """The same grid in eV can come from text or arange. Fewer than two usable points is an error."""
    energy = np.arange(50, 70, 0.1)
    intensity = (2 + np.sin(energy))[:, None]
    ref = cleed.Curves(energy.round(2), [(1, 0)], intensity)
    assert score(ref, lambda _, values: cleed.Curves(energy, [(1, 0)], intensity))([]).total < 1e-12
    with pytest.warns(cleed.CleedWarning, match="two usable"), pytest.raises(cleed.CleedError):
        score(ref, lambda _, values: cleed.Curves(energy, [(1, 0)], intensity * 0))([])
    observed = np.zeros_like(intensity)
    observed[30] = 1
    with pytest.warns(cleed.CleedWarning, match="two usable measured"), pytest.raises(cleed.CleedError):
        score(cleed.Curves(energy, [(1, 0)], observed), lambda _, values: ref)([])


def test_raw_beam_integrals():
    """Keep inverse eV in Y and pool the independent raw integrals before division."""
    y = _smooth_y(np.array([[1.], [2.], [3.]]), 0.5, 4.)
    assert y[0, 0] == pytest.approx(2 / np.sqrt(2**2 + 4 * 4**2 * 2**2), rel=1e-14)
    a, b = peaks([0, 0]), peaks([0.1, 0])
    a.intensity[:, 1] = b.intensity[:, 1] = 2
    # A flat second beam contributes nothing to either integral.
    a.intensity[:, 1] += 1e-6 * peaks([0]).intensity[:, 0]
    b.intensity[:, 1] = a.intensity[:, 1]
    assert _smooth(a, b, 4) == pytest.approx(_smooth(peaks([0]), peaks([0.1]), 4), rel=1e-9)


def test_weighted_beam_ranges():
    """A 10 eV delay in the second beam changes its contribution to the total."""
    reference, theory = peaks([0, 0]), peaks([0.8, 0.05])
    theory.intensity[:20, 1] = 0
    result = score(reference, lambda _, values: theory)([])
    one, two = result.beams
    assert (one.points, two.points) == (161, 141)
    assert result.total == pytest.approx((80 * one.value + 70 * two.value) / 150, abs=1e-12)
    assert one.contribution == pytest.approx(80 * one.value / 150, abs=1e-12)
    assert two.contribution == pytest.approx(70 * two.value / 150, abs=1e-12)


def test_control_nondefault_shift(tmp_path):
    """Pass 3.5 eV potential, unequal weights and a restricted shift scan through to crfac."""
    reference, theory = peaks([0.1, -0.2]), peaks([-0.55, -0.65])
    for i in range(2):
        np.savetxt(tmp_path / str(i), np.c_[reference.energy, reference.intensity[:, i]])
    control = tmp_path / "test.ctr"
    control.write_text("ef=0:ti=(0,0):wt=0.5\nef=1:ti=(1,0):wt=2.\n")
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: theory, control, solver="peaks/1", inputs={}, budget=1,
                    vi=3.5, shift=(-2, 4, 0.25))
    with pytest.warns(cleed.CleedWarning, match="edge"):
        result = run([])
    direct = direct_crfac(tmp_path, control, theory, ["-s", "-2,4,0.25", "-v", "3.5"])
    assert result.total == direct.value and result.shift_ev == direct.shift == 4
    one, two = result.beams
    assert one.contribution == pytest.approx(one.value / 5)
    assert two.contribution == pytest.approx(two.value * 4 / 5)


@pytest.mark.parametrize("factor", ["rp", "rs"])
def test_same_samples(tmp_path, factor):
    """Compare arrays and crfac on the same two beams, potential and shift grid in eV."""
    observed, theory = peaks([0.1, -0.2]), peaks([-0.55, -0.65])
    for i in range(2):
        np.savetxt(tmp_path / str(i), np.c_[observed.energy, observed.intensity[:, i]])
    control = tmp_path / "test.ctr"
    control.write_text("ef=0:ti=(0,0)\nef=1:ti=(1,0)\n")
    result = Objective(cleed.InputFile(""), [], [], lambda _, values: theory, observed,
                       solver="peaks/1", inputs={}, budget=1, factor=factor, vi=3.5, shift=(-9, 9, 0.25))([])
    direct = direct_crfac(tmp_path, control, theory, ["-r", factor, "-v", "3.5", "-s", "-9,9,0.25"])
    print(factor, "arrays", result.total, result.shift_ev, "crfac", direct.value, direct.shift)
    assert result.total == pytest.approx(direct.value, abs=1e-6)
    assert result.shift_ev == direct.shift != 0
    assert result.points == int(direct.range / 0.25) + 2


def test_signed_control_and_short_file(tmp_path):
    """An interior change to a signed sum changes the energies (eV) used by crfac."""
    theory = peaks([0.1, -0.2])
    theory.intensity[:, 1] = 0
    path = tmp_path / "observed"
    np.savetxt(path, np.c_[theory.energy, theory.intensity[:, 0]])
    control = tmp_path / "test.ctr"
    control.write_text("ef=observed:ti=(0,0)-(1,0)\n")

    def new():
        return Objective(cleed.InputFile(""), [], [], lambda _, values: theory, control,
                         solver="peaks/1", inputs={}, budget=2)

    run = new()
    assert run([]).total == 0
    theory.intensity[40, 1] = 100
    with pytest.raises(ValueError, match="compared points changed.*60 eV"):
        run([])
    path.write_text("40 1\n")
    with pytest.warns(cleed.CleedWarning, match="two measured"), pytest.raises(cleed.CleedError):
        new()([])


def test_all_starts_break_after_valid_trials():
    """No start finishes, but each keeps its valid trial in angstrom and its point count."""
    def calculate(surface, values):
        if values["z"] not in (0.1, 0.3):
            raise RuntimeError("solver stopped")
        return peaks([values["z"]])

    with pytest.warns(cleed.CleedWarning), pytest.raises(FitError, match="all starts failed") as exc:
        fit(single(calculate), [[0.1], [0.3]])
    best = exc.value.best
    assert best.calls == 4 and best.ends == exc.value.ends
    assert all(e.calls == 2 and e.total is not None and e.points == 161 for e in best.ends)
    assert best.total == min(e.total for e in best.ends)


def test_callback_contract():
    """Check the two required arguments before a call, even without any free parameter."""
    def optional(surface, smooth=False):
        pytest.fail("must not call an incompatible solver")

    for invalid in (optional, lambda surface: None, lambda *args: None, lambda s, v, other: None):
        with pytest.raises(TypeError, match=r"calculate\(surface, values\)"):
            score(peaks([0]), invalid)
    fixed = fit(score(peaks([0]), lambda surface, values: peaks([0])), [[]])
    assert fixed.ends[0].reason == "fixed" and fixed.ends[0].points == 161


def test_interrupt_and_warning_keep_results():
    """Ctrl-C and warning filters keep the best R, points and attempted calls."""
    run = single(lambda _, values: peaks([0]))
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        with pytest.raises(cleed.CleedWarning, match="161 points") as exc:
            fit(run, [[0], [0.4]])
    assert len(exc.value.ends) == 2 and exc.value.best.calls == run.calls
    assert all(e.reason == "tolerance" for e in exc.value.ends)

    def stop(surface, values):
        if run.calls == 4:
            raise KeyboardInterrupt
        return peaks([values["z"]])

    run = single(stop)
    with pytest.raises(KeyboardInterrupt) as exc:
        fit(run, [[0], [0.4]])
    first, untried = exc.value.ends
    assert first.reason == "interrupted" and first.calls == exc.value.best.calls == 4
    assert untried.calls == 0 and first.total == exc.value.best.total


@pytest.mark.parametrize("file", [False, True])
def test_short_first_trial(tmp_path, file):
    """A 50 to 90 eV first grid covers only 162 points of two 50 to 300 eV beams."""
    energy = np.arange(50, 300.5, 0.5)
    columns = 2 + np.cos(energy[:, None] / 8 + [0, 1])
    short = cleed.Curves(energy[:81], [(1, 0), (0, 1)], columns[:81])
    reference = cleed.Curves(energy, short.beams, columns)
    if file:
        reference = tmp_path / "test.ctr"
        reference.write_text("ef=0:ti=(1,0)\nef=1:ti=(0,1)\n")
        for i in range(2):
            np.savetxt(tmp_path / str(i), np.c_[energy, columns[:, i]])
    run = Objective(cleed.InputFile(""), [], [], lambda _, values: short, reference,
                    solver="short/1", inputs={}, budget=2)
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        with pytest.raises(cleed.CleedWarning, match="shorter.*R=.*162 points") as exc:
            run([])
    assert exc.value.result.points == 162
    with pytest.warns(cleed.CleedWarning) as caught:
        result = fit(run, [[]])
    assert all("R=" in str(w.message) and "162 points" in str(w.message) for w in caught)
    record = result.to_record()
    assert record["points"] == record["ends"][0]["points"] == 162


def test_different_ends_threshold():
    """A tenth of a 0.1 angstrom step or the tolerance, whichever is larger."""
    for separation, tolerance, expected in [(0.002, 1e-5, False), (0.015, 1e-5, True), (0.015, 0.02, False)]:
        with pytest.warns(cleed.CleedWarning):
            best = fit(single(lambda _, values: peaks([0])), [[0], [separation]], tolerance=tolerance)
        assert any("different" in message for message in best.warnings) == expected


def test_rounding_and_unused_beam():
    """A shift of 1e-12 eV and a disappearing extra beam must not stop a height fit."""
    def calculate(surface, values):
        z = values["z"]
        curves = peaks([z, 0] if z < 0.12 else [z])
        curves.energy += 1e-12 * np.sin(1e3 * z)
        return curves

    result = fit(single(calculate, target=0.11), [[0], [0.2]])
    assert all(e.reason == "tolerance" and abs(e.values[0] - 0.11) < 0.002 for e in result.ends)


def test_angle_changes_onset():
    """A beam opening inside the energy range moves by 2 eV per degree."""
    def calculate(surface, values):
        curves = peaks([0])
        curves.intensity[curves.energy < 60 + 2 * values["angle"]] = 0
        return curves

    angle = Parameter("angle", "degree", 9, (5, 15), 1)
    run = Objective(cleed.InputFile(""), [angle], [], calculate, peaks([0]), free=["angle"],
                    solver="angle/1", inputs={}, budget=2)
    run([9])
    with pytest.raises(ValueError, match=r"beam \(0\.0, 0\.0\).*opens or closes"):
        run([10])


def test_fraction_second_beam():
    """Only beam two identifies the fraction. Use both columns on the grid in eV."""
    profile = runpy.run_path(str(ROOT / "examples" / "fraction_profile.py"))["profile"]
    a, b = peaks([0, 0.4]), peaks([0, -0.4])
    data = 1.7 * (0.35 * a.intensity + 0.65 * b.intensity)
    pair = {"A": a, "B": b}
    result = profile(pair, data)
    assert result.fractions["A"] == pytest.approx(0.35, abs=0.005)
    assert result.scale == pytest.approx(1.7, abs=1e-8)
    with pytest.raises(ValueError, match="per energy and beam"):
        profile(pair, data[:, 0])
    with pytest.raises(ValueError, match="per energy and beam"):
        profile(pair, data, np.ones(len(data)))


def test_rs_different_steps(tmp_path):
    """Use the library for 3 eV theory steps and irregular measured points in eV."""
    ref, theory = peaks([0]), peaks([0.23])
    theory = cleed.Curves(theory.energy[::6], theory.beams, theory.intensity[::6])
    ref.energy[1::2] += 0.05
    np.savetxt(tmp_path / "beam", np.c_[ref.energy, ref.intensity[:, 0]])
    path = tmp_path / "test.ctr"
    path.write_text("ef=beam:ti=(0,0)\n")
    with pytest.warns(cleed.CleedWarning, match="shorter"):
        array, file = [score(r, lambda _, values: theory)([]) for r in (ref, path)]
    assert array.total == pytest.approx(file.total, abs=1e-6)
    assert array.shift_ev == file.shift_ev and array.points == file.points
