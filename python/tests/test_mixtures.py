"""Mixtures of structures: the R factors are those of crfac, and the fractions of made-up mixtures come back."""

import os
import re
import sys
from itertools import combinations_with_replacement
from pathlib import Path

import cleed
import numpy as np
import pytest
from cleed import _commands, core, mixtures
from cleed.__main__ import main

ROOT = Path(__file__).resolve().parents[2]
NICU = ROOT / "examples" / "models" / "nicu"
ENERGY = np.arange(60.0, 301, 3)
SHIFT = (-8, -2, 1)  # not the default: this is much faster
OPTIONS = ["-s", "-8,-2,1"]
BEAMS = [(1, 0), (0, 1), (1, 1), (2, 0), (0, 2), (2, 1)]


def peaks(random, energy=ENERGY):
    """A curve with some peaks."""
    where, width, height = random.uniform(50, 310, 12), random.uniform(4, 10, 12), random.uniform(0, 1, 12) ** 2
    return 0.01 + sum(h * np.exp(-(((energy - w) / b) ** 2)) for w, b, h in zip(where, width, height))


def structure(random, beams=BEAMS):
    """Made-up calculated curves."""
    return cleed.Curves(
        ENERGY, [tuple(map(float, beam)) for beam in beams], 0.01 * np.transpose([peaks(random) for _ in beams])
    )


def write_experiment(folder, curves, random, noise=0.0, lines=None):
    """Files of measured curves: energies 5 eV lower than those of the theory, and another scale for each beam."""
    lines = lines or ["({},{})".format(*map(int, beam)) for beam in BEAMS]
    text = "# made-up data\n\n"
    for number, line in enumerate(lines):
        found = re.findall(r"([-+]?)\(([-\d.]+),([-\d.]+)\)", line)
        values = sum(curves[float(h), float(k)] * (-1 if sign == "-" else 1) for sign, h, k in found)
        values = values * random.uniform(0.2, 5)
        values = np.maximum(0, values + noise * values.mean() * random.normal(size=len(values)))
        np.savetxt(folder / f"{number}.dat", np.transpose([curves.energy - 5, values]), fmt="%.8g")
        text += f"ef={number}.dat:ti={line}:id={number}:wt=1.\n"
    (folder / "all.ctr").write_text(text)
    return folder / "all.ctr"


@pytest.mark.parametrize("zeros", [(0, 0), (1, 0), (0, 1), (2, 1), (1, 3), (4, 2)])
def test_zeros_at_the_ends(zeros):
    """Two or more in a row are not measured, a single one is a value. The numpy copy and the library do the same."""
    random = np.random.default_rng(3)
    energy = np.arange(50.0, 80)
    measured, theory = peaks(random, energy), peaks(random, energy)
    measured[: zeros[0]], measured[30 - zeros[1] :] = 0, 0
    inside = slice(zeros[0] if zeros[0] > 1 else 0, 30 - zeros[1] if zeros[1] > 1 else 30)
    np.testing.assert_array_equal(mixtures._without_zeros(np.array([energy, measured])), [energy[inside], measured[inside]])
    result = core.r_factor([((energy, measured), (energy, theory))], "rp", 4, (0, 0, 1))
    expected = core.r_factor([((energy[inside], measured[inside]), (energy, theory))], "rp", 4, (0, 0, 1))
    assert result == expected and result.range == inside.stop - inside.start - 1


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")  # pairs without common energies
@pytest.mark.parametrize("gaps", [0, 2])
@pytest.mark.parametrize("seed", range(20))
def test_same_r_factor_as_the_library(seed, gaps):
    """All kinds, for curves with different energies and weights. In each structure the beam begins somewhere else.

    ``gaps`` is the number of gaps in the curves of both sides. There are also zeros at the ends of the measured curves.
    """
    random = np.random.default_rng(seed)
    count, number = random.integers(8, 80), random.integers(1, 6)
    steps = random.choice([1.0, 2.0, 3.5], count)
    steps[random.integers(1, count, gaps)] += random.uniform(5, 60, gaps)
    energy = 50 + np.cumsum(steps)
    pairs = []
    for _ in range(random.integers(1, 5)):
        steps = random.uniform(0.5, 4, random.integers(2, 90))
        steps[random.integers(1, len(steps), gaps)] += random.uniform(5, 60, gaps)
        measured = random.uniform(20, 120) + np.cumsum(steps)
        intensity = peaks(random, measured)
        if gaps:
            low, high = random.integers(0, len(measured) // 3 + 1, 2)
            intensity[:low], intensity[len(measured) - high :] = 0, 0
        theory = np.array([peaks(random, energy) for _ in range(number)]) * random.choice([1, 1e-3])
        for row in theory:
            row[: random.integers(0, count // 2)] = 0
        pairs.append((np.array([measured, intensity]), theory, float(random.uniform(0.1, 5))))
    vi = float(random.choice([0.1, 3, 5]))
    shift = (-float(random.integers(0, 9)), float(random.integers(0, 9)), float(random.choice([0.25, 0.5, 0.7])))
    fractions = np.vstack([random.dirichlet(np.ones(number), 3), np.eye(number)])
    for kind in mixtures.KINDS:
        comparison = mixtures._Comparison(pairs, energy, kind, vi, shift)
        values, where = comparison.best(fractions)
        for row, value, best in zip(fractions, values, where):
            if np.isinf(value):
                with pytest.raises(cleed.CleedError):
                    core.r_factor([(a, (energy, row @ b), w) for a, b, w in pairs], kind, vi, shift)
                continue
            expected = core.r_factor([(a, (energy, row @ b), w) for a, b, w in pairs], kind, vi, shift)
            assert value == pytest.approx(expected.value, rel=1e-8, abs=1e-8)
            assert comparison.shifts[best] == pytest.approx(expected.shift)


def simplex(count, steps):
    chosen = np.array(list(combinations_with_replacement(range(count), steps)))
    return np.array([(chosen == number).sum(axis=1) for number in range(count)]).T / steps


# the measured curves of the seeds 21 and 23 are a mixture with noise, the others have nothing to do with the structures
@pytest.mark.parametrize("count, steps, seeds", [(2, 1000, range(10, 24)), (3, 60, (0, 3, 21)), (4, 25, (0, 23))])
def test_global_minimum(count, steps, seeds):
    """No point of a fine grid is better. A search which starts only from equal fractions does not find some of them."""
    missed = 0
    for seed in seeds:
        random = np.random.default_rng(seed)
        pairs = []
        fractions = random.dirichlet(np.ones(count))
        for _ in range(4):
            theory = np.array([peaks(random) for _ in range(count)])
            measured = abs(fractions @ theory + random.normal(0, 0.03, len(ENERGY))) if seed > 20 else peaks(random)
            pairs.append((np.array([ENERGY, measured]), theory, 1.0))
        comparison = mixtures._Comparison(pairs, ENERGY, "rp", 4.0, (-3, 3, 1.0))
        search = mixtures._Search(comparison, count)
        values, _ = comparison.best(simplex(count, steps))
        assert search.value < values.min() + 1e-6
        assert comparison.best(search.fractions[None])[0][0] == pytest.approx(search.value, abs=1e-12)
        centre = np.full(count, 1 / count)
        missed += min(search.refine(centre, shift, 0.1, 1e-6)[0] for shift in range(7)) > search.value + 1e-4
    assert missed > 0 or count > 2


def test_several_starts(monkeypatch):
    """Seven structures: starts from the best mixtures of the grid are needed, but not more than there are."""
    for seed in (10, 14):
        random = np.random.default_rng(seed)
        pairs = []
        for _ in range(3):
            theory = np.array([peaks(random) for _ in range(7)])
            pairs.append((np.array([ENERGY, peaks(random)]), theory, 1.0))
        comparison = mixtures._Comparison(pairs, ENERGY, "rp", 4.0, (-3, 3, 1.0))
        found = mixtures._Search(comparison, 7).value
        with monkeypatch.context() as patch:
            patch.setattr(mixtures, "_STARTS", 20)
            assert mixtures._Search(comparison, 7).value > found - 1e-6


def one_beam(folder, theories, measured, energy):
    """Control file for one beam, and the structures. The energies of the experiment are the same."""
    np.savetxt(folder / "one.dat", np.transpose([energy, measured]), fmt="%.16g")
    (folder / "one.ctr").write_text("ef=one.dat:ti=(1,0)\n")
    return folder / "one.ctr", [cleed.Curves(energy, [(1.0, 0.0)], theory[:, None]) for theory in theories]


def wiggles(scale, second):
    """Two curves with a period of 20 eV, half a period apart. The first one is darker by ``scale``."""
    energy = np.arange(50.0, 351, 2)
    wave = np.cos(np.pi * energy / 10)
    first = 0.01 * (1 + 0.9 * wave + second * np.cos(np.pi * energy / 5 + 0.3)) / scale
    return energy, first, 0.01 * (1 - 0.9 * wave)


@pytest.mark.parametrize("scale", [50, 1e4])
def test_bright_and_dark_structure(scale, tmp_path):
    """0.7 % of a structure which is 50 times brighter. There is another minimum at a shift of half a period."""
    energy, dark, bright = wiggles(scale, 0.07)
    fraction = 1 / (3 * scale + 1)
    control, structures = one_beam(tmp_path, [dark, bright], (1 - fraction) * dark + fraction * bright, energy)
    result = cleed.mix(control, structures, shift=(-10, 10, 2))
    assert result.r_factor.value < 1e-9 and result.r_factor.shift == 0
    np.testing.assert_allclose(result.fractions, [1 - fraction, fraction], rtol=1e-3)


def test_error_bar_with_a_gap(tmp_path):
    """The curve of 70 and 30 % looks like that of 30 and 70 %, but not like that of equal parts."""
    energy, first, second = wiggles(1, 0)
    measured = 0.7 * first + 0.3 * second
    measured += 0.06 * measured.mean() * np.sin(energy / 5)
    control, structures = one_beam(tmp_path, [first, second], measured, energy)
    result = cleed.mix(control, structures, shift=(-10, 10, 2))
    limit = result.r_factor.value + result.var
    for number, pieces in enumerate(result.ranges):
        assert len(pieces) == 2 and pieces[0][1] < 0.32 and pieces[1][0] > 0.68
        for low, high in pieces:
            for fraction, inside in ((low - 0.003, False), (low, True), (high, True), (high + 0.003, False)):
                curves = cleed.combine(structures, np.roll([fraction, 1 - fraction], number))
                value = cleed.r_factor(control, curves, options=["-s", "-10,10,2"]).value
                assert (value <= limit + 2e-6) == inside
    report = mixtures._report(result, ["first", "second"])
    assert "R improves by more than the limit" in report
    for number, line in enumerate(re.findall(r"^\d (?:first|second) .*", report, re.M)):
        ends = re.findall(r"([\d.]+) to ([\d.]+)", line)
        assert len(ends) == 2
        for end in (float(end) / 100 for piece in ends for end in piece):  # what is printed is also below the limit
            curves = cleed.combine(structures, np.roll([end, 1 - end], number))
            assert cleed.r_factor(control, curves, options=["-s", "-10,10,2"]).value <= limit + 1e-6


def inside(result):
    """Is the best fraction of each structure in its own error bar?"""
    return all(
        any(low <= fraction <= high for low, high in pieces)
        for fraction, pieces in zip(result.fractions, result.ranges)
    )


def test_other_fractions_at_other_shifts(tmp_path):
    """Three waves, a third of a period apart. Each shift has its own mixture, and all fit almost equally well."""
    random = np.random.default_rng(2)
    energy = np.arange(50.0, 371, 2)
    part = energy[38:-38]
    theory = 0.01 * (1 + 0.84 * np.cos(0.27 * energy + np.arange(3)[:, None] * 2 * np.pi / 3))
    measured = 1 + 0.24 * np.cos(0.27 * part + random.uniform(-3, 3)) + random.normal(0, 0.006, len(part))
    control, _ = one_beam(tmp_path, [], measured, part)
    structures = [cleed.Curves(energy, [(1.0, 0.0)], row[:, None]) for row in theory]
    result = cleed.mix(control, structures, shift=(-10, 10, 2))
    limit, others = result.r_factor.value + result.var, 0
    for shift in range(-10, 11, 2):
        comparison = mixtures._Comparison(
            [(np.array([part, measured]), theory, 1.0)], energy, "rp", 4.0, (shift, shift, 1)
        )
        best = mixtures._Search(comparison, 3)
        if best.value <= limit:
            others += abs(best.fractions - result.fractions).max() > 0.05
            for fraction, pieces in zip(best.fractions, result.ranges):
                assert any(low - 1e-5 <= fraction <= high + 1e-5 for low, high in pieces), shift
    assert others > 3 and inside(result)


@pytest.mark.parametrize("count", [2, 5])
def test_exact_mixture(count, tmp_path):
    """R is practically 0 at one of the shifts, and the intervals are practically points."""
    random = np.random.default_rng(count)
    theory = np.array([peaks(random) for _ in range(count)])
    fractions = np.arange(1, count + 1) / sum(range(1, count + 1))
    control, structures = one_beam(tmp_path, theory, fractions @ theory, ENERGY)
    result = cleed.mix(control, structures, shift=(-6, 6, 2))
    assert result.r_factor.value < 1e-6 and inside(result)
    np.testing.assert_allclose(result.fractions, fractions, atol=1e-4)
    for low, high in (piece for pieces in result.ranges for piece in pieces):
        assert high - low < 1e-3
    mixtures._report(result, "abcde"[:count])


def test_random_cases(tmp_path):
    """Few data points, a coarse grid of shifts, and structures which are similar or have very different brightness."""
    for seed in range(12):
        random = np.random.default_rng(seed)
        count = random.integers(2, 4)
        energy = np.arange(60.0, 60 + 4 * random.integers(12, 40), 4)
        theory = np.array([peaks(random, energy) for _ in range(count)]) * 10 ** random.uniform(-2, 2, (count, 1))
        measured = random.dirichlet(np.ones(count)) @ theory if seed % 2 else peaks(random, energy)
        control, structures = one_beam(tmp_path, theory, measured, energy)
        result = cleed.mix(control, structures, shift=(-6, 6, 3))
        assert inside(result), seed
        assert result.profile.min() > result.r_factor.value - 2e-6, seed


def test_short_pieces_between_the_places_of_the_table():
    """Three structures: pieces of 3 % near 27.5 and 72.5 %, between two values which are both above the limit."""
    energy, first, second = wiggles(1, 0)
    theory = np.array([first, second, 0.01 * peaks(np.random.default_rng(0), energy)])
    measured = 0.725 * first + 0.275 * second
    comparison = mixtures._Comparison([(np.array([energy, measured]), theory, 1.0)], energy, "rp", 4.0, (-10, 10, 2))
    search = mixtures._Search(comparison, 3)
    search.values[:] = np.inf  # without the help of the first grid
    limit = 0.0005
    pieces = search.pieces(1, limit, {step / 10: search.best_with(1, step / 10) for step in range(11)})
    assert len(pieces) == 2 and all(high - low < 0.045 for low, high in pieces)
    for low, high in pieces:
        assert search.best_with(1, low) <= limit < search.best_with(1, low - 0.003)
        assert search.best_with(1, high) <= limit < search.best_with(1, high + 0.003)


def test_curve_with_weight_0(tmp_path):
    """It changes nothing in the fit. The energy range and the error RR are those of crfac."""
    random = np.random.default_rng(8)
    structures = [structure(random) for _ in range(2)]
    control = write_experiment(tmp_path, cleed.combine(structures, [0.7, 0.3]), random, 0.1)
    expected = cleed.mix(control, structures, shift=SHIFT)
    text = control.read_text()
    control.write_text(text + "ef=0.dat:ti=(0,1):wt=0\n")
    result = cleed.mix(control, structures, shift=SHIFT)
    np.testing.assert_allclose(result.fractions, expected.fractions, atol=1e-5)
    assert result.compared == expected.compared
    assert result.r_factor == cleed.r_factor(control, result.curves, options=["-s", "{:g},{:g},{:g}".format(*SHIFT)])
    assert result.var == result.r_factor.value * result.r_factor.rr


def test_eight_structures_with_own_beams(tmp_path):
    """Without one of them there is no R factor, so no mixture with a 0 can be the start."""
    energy = np.arange(60.0, 241, 2)
    third = 0.333333
    own = [(0.5, 0), (0, 0.5), (0.5, 0.5), (third, 0), (0, third), (third, third), (third, -third), (0.2, 0)]
    curves = [
        0.025 * (1.1 + 0.7 * np.sin(energy / (4 + n * 0.6) + n) + 0.3 * np.cos(energy / (13 - n))) for n in range(9)
    ]
    structures = [
        cleed.Curves(
            energy, [(0.0, 0.0), (1.0, 0.0), (0.0, 1.0), beam], np.transpose([curves[n + 1]] * 3 + [curves[n]])
        )
        for n, beam in enumerate(own)
    ]
    mixture = cleed.combine(structures, np.ones(8))
    lines = ["(1,0)", *(f"({h},{k})" for h, k in own)]
    control = write_experiment(tmp_path, mixture, np.random.default_rng(0), 0, lines)
    result = cleed.mix(control, structures, shift=(-5, -5, 1))
    np.testing.assert_allclose(result.fractions, np.full(8, 1 / 8), atol=1e-3)
    assert np.isinf(result.without).all() and all(len(pieces) == 1 for pieces in result.ranges)
    assert "Without 8 h, there is no R" in mixtures._report(result, "abcdefgh")


@pytest.mark.parametrize("other", [0, 1])
def test_beginning_of_a_beam(other, tmp_path):
    """crfac leaves out the energies before the first intensity of the mixture, not those of one structure."""
    random = np.random.default_rng(12)
    first, late = peaks(random), peaks(random)
    late[:30] = 0
    control, structures = one_beam(tmp_path, [first, late], [first, late][other], ENERGY)
    result = cleed.mix(control, structures, shift=(0, 0, 2))
    for number in (0, 1):
        alone = cleed.r_factor(control, structures[number], options=["-s", "0,0,2"])
        assert result.alone[number] == alone
        assert result.profile[number, -1] == pytest.approx(alone.value, abs=1e-6)
    np.testing.assert_allclose(result.fractions[other], 1, atol=1e-3)


@pytest.mark.parametrize("count", [2, 3, 5])
@pytest.mark.parametrize("noise", [0, 0.1])
def test_fractions_come_back(count, noise, tmp_path):
    random = np.random.default_rng(count)
    structures = [structure(random) for _ in range(count)]
    fractions = random.dirichlet(np.full(count, 3.0))
    control = write_experiment(tmp_path, cleed.combine(structures, fractions), random, noise)
    result = cleed.mix(control, structures, shift=SHIFT)
    assert result.r_factor.shift == -5
    assert result.fractions.sum() == pytest.approx(1)
    if noise:
        assert result.r_factor.value > 0.01
        assert all(low <= fraction <= high for fraction, [(low, high)] in zip(fractions, result.ranges))
        np.testing.assert_allclose(result.fractions, fractions, atol=0.1)
    else:
        assert result.r_factor.value < 1e-5
        np.testing.assert_allclose(result.fractions, fractions, atol=0.002)
    # crfac reads the mixture, and there is nothing better in the tables
    result.curves.write(tmp_path / "mixed.res")
    assert cleed.r_factor(control, tmp_path / "mixed.res", options=OPTIONS) == result.r_factor
    assert result.profile.min() > result.r_factor.value - 2e-6
    np.testing.assert_array_equal(result.without, result.profile[:, 0])
    for number, alone in enumerate(result.alone):
        assert alone == cleed.r_factor(control, structures[number], options=OPTIONS)
        assert result.profile[number, -1] == pytest.approx(alone.value, abs=2e-6)


def test_profile_and_error_bar_of_two_structures(tmp_path):
    """With two structures there is nothing to fit again, so both can be compared with crfac."""
    random = np.random.default_rng(1)
    structures = [structure(random), structure(random)]
    control = write_experiment(tmp_path, cleed.combine(structures, [0.3, 0.7]), random, 0.15)
    result = cleed.mix(control, structures, shift=SHIFT)

    def value(fraction):
        return cleed.r_factor(control, cleed.combine(structures, [fraction, 1 - fraction]), options=OPTIONS).value

    values = [value(step) for step in result.steps]
    np.testing.assert_allclose(result.profile[0], values, atol=2e-6)
    np.testing.assert_allclose(result.profile[1], values[::-1], atol=2e-6)
    limit = result.r_factor.value + result.var
    assert result.var == pytest.approx(result.r_factor.value * np.sqrt(8 * 4 / result.r_factor.range), rel=1e-3)
    for end, outside in zip(result.ranges[0][0], (-0.003, 0.003)):
        assert value(end) <= limit + 2e-6 < value(end + outside)


@pytest.mark.parametrize("kind", mixtures.KINDS)
def test_one_structure_is_crfac(kind, tmp_path):
    """With measured curves. Only the R factor of Pendry has an error bar."""
    random = np.random.default_rng(7)
    curves = structure(random, [(1, 0), (0, 1), (0, 2), (2, 0), (1, 1), (2, -1)])
    options = {"vi": 3.5, "shift": (-8, 4, 0.25)}
    result = cleed.mix(NICU / "Ni111_Cu.ctr", [curves], kind=kind, **options)
    crfac = cleed.r_factor(NICU / "Ni111_Cu.ctr", curves, kind=kind, options=["-v", "3.5", "-s", "-8,4,0.25"])
    assert result.r_factor == crfac == result.alone[0]
    assert result.fractions.tolist() == [1]
    assert result.profile[0, -1] == pytest.approx(crfac.value, abs=2e-6)
    assert np.isinf(result.profile[0, :-1]).all()  # the fractions of one structure can only be 100 %
    assert (result.ranges is None) == (kind != "rp")


@pytest.mark.parametrize("kind", ["r1", "r2", "rb", "rs"])
def test_other_r_factors(kind, tmp_path):
    random = np.random.default_rng(3)
    structures = [structure(random) for _ in range(3)]
    control = write_experiment(tmp_path, cleed.combine(structures, [0.2, 0.5, 0.3]), random)
    result = cleed.mix(control, structures, kind=kind, shift=SHIFT)
    np.testing.assert_allclose(result.fractions, [0.2, 0.5, 0.3], atol=0.005)


def test_beams_of_a_superstructure(tmp_path):
    """The clean surface has no beams between those of the crystal. The islands alone have all of them."""
    random = np.random.default_rng(5)
    halves = [(h / 2, k / 2) for h in range(-4, 5) for k in range(-4, 5) if abs(h + k) < 5]
    whole = [(h, k) for h, k in halves if h % 1 == k % 1 == 0]
    islands, clean = structure(random, halves), structure(random, whole)
    clean.intensity *= 2
    lines = ["(1,0)", "(0,1)", "(1,1)", "(0.5,0)+(0,0.5)", "(1.5,0)"]
    control = write_experiment(tmp_path, cleed.combine([islands, clean], [0.4, 0.6]), random, 0, lines)
    result = cleed.mix(control, [clean, islands], shift=SHIFT)
    np.testing.assert_allclose(result.fractions, [0.6, 0.4], atol=0.003)
    assert result.absent == [[(0, 0.5), (0.5, 0), (1.5, 0)], []]
    assert result.compared == [3, 5] and result.alone[0].range < result.alone[1].range
    assert np.isinf(result.without[1]) and np.isfinite(result.without[0])
    assert result.profile[1, 0] == np.inf

    # the lattice has the beam, but the file ends before it
    kept = [number for number, beam in enumerate(islands.beams) if beam != (1.5, 0)]
    short = cleed.Curves(ENERGY, [islands.beams[number] for number in kept], islands.intensity[:, kept])
    with pytest.raises(ValueError, match=r"the beam \(1.5,0\) is not in the file of structure 2, although its lattice"):
        cleed.mix(control, [clean, short])
    assert (1.5, 0) not in cleed.combine([islands, short], [1, 1]).beams

    with pytest.raises(ValueError, match="not in the file of structure 1"):
        cleed.mix(control, [short])
    with pytest.warns(cleed.CleedWarning), pytest.raises(ValueError, match="no structure has one of the beams"):
        cleed.mix(control, [clean])


def test_names_of_a_beam_outside_of_the_file():
    """(3, 1) belongs to the lattice of the first three beams, (2.5, 0) and (1/3, 1/3) do not."""
    beams = np.array([(0, 0), (1, 0), (0, 1), (-1, 0), (0, -1), (1, 1), (-1, -1)], dtype=float)
    assert mixtures._can_make(beams, np.array([3.0, 1])) and mixtures._can_make(beams, np.array([-7.0, 4]))
    assert not mixtures._can_make(beams, np.array([2.5, 0])) and not mixtures._can_make(beams, np.array([0.333, 0.333]))
    centred = np.array([(0, 0), (0.5, 0.5), (0, 0.5)])  # (1/2, 0) is the difference of the other two
    assert mixtures._can_make(centred, np.array([0.5, 0])) and not mixtures._can_make(centred, np.array([0.25, 0]))
    assert mixtures._can_make(centred[:1], np.zeros(2)) and not mixtures._can_make(centred[:2], np.array([1.0, 0]))
    root3 = np.array([(h, k) for h in range(-3, 4) for k in range(-3, 4)]) @ np.array([[1, 1], [-1, 2]]) / 3
    assert mixtures._can_make(root3, np.array([2.667, 3.667])) and not mixtures._can_make(root3, np.array([2.333, 0]))


def test_fractions_which_cannot_be_known(tmp_path):
    """Equal structures, also if they are only equal for the averages of the control file, and dark ones."""
    random = np.random.default_rng(2)
    first, other = structure(random), structure(random)
    control = write_experiment(tmp_path, other, random, 0, ["(1,0)+(0,1)", "(1,1)", "(2,0)+(0,2)"])
    turned = first.renamed((0, 1), (1, 0))
    assert (turned[1, 0] == first[0, 1]).all() and not (turned[1, 0] == first[1, 0]).all()
    with pytest.raises(ValueError, match="structures 1 and 3 have the same curves"):
        cleed.mix(control, [first, other, turned])
    for scale, message in ((3, "structures 1 and 2 have the same curves"), (0, "structure 2 has no intensity")):
        with pytest.raises(ValueError, match=message):
            cleed.mix(control, [first, cleed.Curves(ENERGY, first.beams, scale * first.intensity)])
    # one structure is a mixture of two others
    mixed = cleed.combine([first, other], [0.6, 0.4])
    with pytest.raises(ValueError, match="structures 1, 2 and 4 have the same curves"):
        cleed.mix(control, [first, other, structure(random), mixed])
    mixture = cleed.combine([first, turned], [0.8, 0.2])
    assert (2, 1) not in mixture.beams  # the second file only has it with the name (1,2)
    control = write_experiment(tmp_path, mixture, random, 0, ["(1,0)", "(0,1)", "(2,0)", "(0,2)"])
    np.testing.assert_allclose(cleed.mix(control, [first, turned], shift=SHIFT).fractions, [0.8, 0.2], atol=0.003)


def test_same_shapes_with_other_ratios(tmp_path):
    """In each beam, the second structure is only brighter, but by 2 in the first beam and by 4 in the second one.

    Each measured curve has its own scale. So the two fractions can only be known if there is a third structure.
    """
    random = np.random.default_rng(3)
    first, third = structure(random, BEAMS[:2]), structure(random, BEAMS[:2])
    second = cleed.Curves(ENERGY, first.beams, first.intensity * [2, 4])
    structures = [first, second, third]
    control = write_experiment(tmp_path, cleed.combine(structures, [0.2, 0.3, 0.5]), random, 0, ["(1,0)", "(0,1)"])
    result = cleed.mix(control, structures, shift=SHIFT)
    assert result.r_factor.value < 1e-5
    np.testing.assert_allclose(result.fractions, [0.2, 0.3, 0.5], atol=0.002)
    with pytest.raises(ValueError, match="structures 1 and 2 have the same curves"):
        cleed.mix(control, structures[:2])


def test_new_names():
    curves = cleed.Curves(np.array([50.0, 60]), [(1, 0), (0, 1), (1, 1)], np.array([[1.0, 2, 3], [4, 5, 6]]))
    assert curves.renamed((0, 1), (-1, -1)).beams == [(-1, -1), (1, 0), (0, -1)]
    with pytest.raises(ValueError, match="same direction"):
        curves.renamed((1, 0), (2, 0))


def test_wrong_input(tmp_path):
    random = np.random.default_rng(4)
    first, second = structure(random), structure(random)
    control = write_experiment(tmp_path, first, random)
    second.energy = second.energy + 1
    with pytest.raises(ValueError, match="structure 2 has other energies"):
        cleed.mix(control, [first, second])
    with pytest.raises(ValueError, match="there is no structure"):
        cleed.mix(control, [])
    with pytest.raises(ValueError, match="unknown R factor"):
        cleed.mix(control, [first], kind="rx")
    with pytest.raises(ValueError, match="must be positive"):
        cleed.mix(control, [first], vi=0)
    with pytest.raises(cleed.CleedError, match="no common energies"):
        cleed.mix(control, [first], shift=(900, 900, 1))
    for fractions in ([1, 2], [-1], [0], [np.nan]):
        with pytest.raises(ValueError, match="one fraction for each structure"):
            cleed.combine([first], fractions)
    (tmp_path / "bad.res").write_text("#en 2 60 61 1\n#bn 1\n#bi 0 1\n60 1\n61 2\n")
    with pytest.raises(ValueError, match="bad.res: a beam needs a number and two indices: #bi 0 1"):
        cleed.mix(control, [tmp_path / "bad.res"])
    for line in ("ef=0.dat:id=1", "ef=0.dat:ti=(1,0)(0,1)", "ef=0.dat:ti=1,0"):
        control.write_text(line + "\n")
        with pytest.raises(ValueError, match="missing in|is not a list of beams"):
            cleed.mix(control, [first])


def test_control_file_like_crfac(tmp_path):
    """Factors, signs, comments and blanks. The program compares the result of the search with that of crfac."""
    random = np.random.default_rng(6)
    first, second = structure(random), structure(random)
    control = write_experiment(tmp_path, first, random)
    control.write_text("ef=0.dat:ti=(1,0)-(0,1)\n")
    with pytest.raises(ValueError, match="negative intensities"):
        cleed.mix(control, [first, second])
    np.savetxt(tmp_path / "3.dat", np.loadtxt(tmp_path / "3.dat")[::-1], header="E I\n\n")
    control.write_text(
        "ef=0.dat:ti=2*(1,0)*0.5 + (0,1)*.3:id=1:wt=2.5  # comment: wt=7:ti=(1,1)\n# ef=9.dat:ti=(1,0)\n   \n"
        "id=3:wt=0.5:ti=(1.00,1.01):ef= 1.dat\nef=3.dat:ti= -(2,0)*-1 +1e-1*(0,2) wt=1\n"
        "ef=2.dat:ti=(2,1)+(0.5,5) # last\n"
    )
    assert [weight for _, _, weight in mixtures._read_control(control)] == [2.5, 0.5, 1, 1]
    with pytest.warns(cleed.CleedWarning, match=r"no structure has the beam \(0.5,5\)"):
        result = cleed.mix(control, [first, second], shift=SHIFT)
    for number, alone in enumerate(result.alone):  # the search and the program read the file in the same way
        assert result.profile[number, -1] == pytest.approx(alone.value, abs=2e-6)


def test_command(tmp_path, monkeypatch, capsys):
    random = np.random.default_rng(8)
    first, second = structure(random), structure(random)
    turned = cleed.Curves(ENERGY, [(k, h) for h, k in second.beams], second.intensity)
    write_experiment(tmp_path, cleed.combine([first, second], [0.7, 0.3]), random, 0.05)
    monkeypatch.chdir(tmp_path)
    first.write("first.res")
    turned.write("second.res")
    command = ["mix", "-c", "all.ctr", "first.res", "second.res", "--beams", "2", "(0,1)", "(1,0)", "-o", "mixed.res"]
    assert main([*command, "--shift", "-8", "-2", "1"]) == 0
    output = capsys.readouterr().out
    r_value, shift = re.search(r"Mixture: R = ([\d.]+), .* shift ([-\d.]+) eV", output).groups()
    crfac = cleed.r_factor("all.ctr", "mixed.res", options=OPTIONS)
    assert float(shift) == crfac.shift == -5 and float(r_value) == pytest.approx(crfac.value, abs=6e-5)
    shares = [float(row) for row in re.findall(r"^\d +\w+\.res +([\d.]+)", output, re.M)]
    assert sum(shares) == pytest.approx(100, abs=0.11) and shares[0] == pytest.approx(70, abs=5)
    assert len(re.findall(r"^ +\d+0? +0\.\d{4} +0\.\d{4}$", output, re.M)) == 11
    assert output.count("R improves by more than the limit") == 2 and output.count("This is no proof") == 2

    monkeypatch.setattr(sys, "argv", ["cleed", *command, "--fractions", "70,30"])  # known fractions
    assert _commands.cleed() == 0
    assert re.match(r"R = 0\.0\d+, RR = ", capsys.readouterr().out)
    expected = cleed.combine([first, second], [7, 3])
    np.testing.assert_allclose(cleed.Curves.read("mixed.res").intensity, expected.intensity, rtol=1e-12)

    os.link("first.res", "hard.res")
    for wrong in (
        ["-o", "hard.res"],
        ["-o", "all.ctr"],
        ["-o", "./0.dat"],
        ["--beams", "3", "(1,0)", "(0,1)"],
        ["--beams", "1", "x", "(0,1)"],
        ["--fractions", "1,2,3"],
    ):
        assert main([*command, *wrong]) == 1
        assert "Error" in capsys.readouterr().err


def test_structure_which_is_not_there(tmp_path, capsys):
    """An additional structure always lowers R a little. The report says that this is below the limit."""
    random = np.random.default_rng(9)
    first, second = structure(random), structure(random)
    control = write_experiment(tmp_path, first, random, 0.15)
    result = cleed.mix(control, [first, second], shift=SHIFT)
    assert result.fractions[1] < 0.1 and result.ranges[1][0][0] == 0
    assert 0 <= result.without[1] - result.r_factor.value < result.var
    report = mixtures._report(result, ["first.res", "second.res"])
    assert re.search(r"Without 2 second.res, .*\n  The data do not need this structure", report)
    assert re.search(r"Without 1 first.res, .*\n  R improves by more than the limit", report)
