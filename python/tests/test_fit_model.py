"""Fits to invented curves and two perturbations of a square surface in cleed_nsym."""

from enum import IntEnum
from itertools import permutations
from pathlib import Path

import numpy as np
import pytest

import cleed
from cleed.domains import domains
from cleed.fitting import Group, Objective, Parameter, fit

ROOT = Path(__file__).resolve().parents[2]
ENERGY = np.arange(40.0, 120.5, 0.5)
BEAMS = [(1, 0), (0, 1)]
IDENTITY = ((1, 0), (0, 1))
MIRROR = ((0, 1), (1, 0))
TURN = ((0, 1), (-1, 0))
BULK = cleed.InputFile("""a1: 3.2 0 0
a2: 0 3.2 0
a3: 0 0 -2
m1: 2 0
m2: 0 2
pb: Ni_BVH 0 0 0 dr1 0.08
vr: -8
vi: 4
ei: 80
ef: 120
es: 5
ep: 1e-4
lm: 6
it: 0
ip: 0""")
RING = [(1.6, 0), (0, 1.6), (-1.6, 0), (0, -1.6)]


def _surface(places, amplitude=0.08):
    return cleed.InputFile("\n".join(f"po: Cu_BVH {x} {y} 2 dr1 {amplitude}" for x, y in places))


def _peaks(*centres):
    return np.column_stack([0.15 + 1 / (1 + ((ENERGY - centre) / 5) ** 2) for centre in centres])


def _objective(surface, parameters, groups, calculate, reference, free=()):
    return Objective(surface, parameters, groups, calculate, reference, free=free,
                     solver="peaks/1", inputs={}, budget=300, shift=(0, 0, 0.5))


def test_amplitude_file(tmp_path):
    """Tie two amplitudes and keep a third 0.03 angstrom higher, also when z changes."""
    text = ("pb: B 0 0 0 dr1 0.1\n  PO: X +1-2+3  dr1\t8e-2# top\n"
            "po: Y 0 0 3 dr1 .08\npo: Z 0 1 4 dr1 0.11\npo: W 0 0 5 dr3 .1 .2 .3\n")
    source = cleed.InputFile(text)
    parameters = [Parameter("z", "angstrom", 3, (2, 4), 0.1), Parameter("u", "angstrom", 0.08, (0, 0.2), 0.01)]
    groups = [Group("z", [(0, "z", 1)]), Group("u", [(i, "dr1", 1) for i in range(3)])]
    path = tmp_path / "changed.inp"
    reference = cleed.Curves(ENERGY, BEAMS, _peaks(60, 90))

    def calculate(surface, values):
        surface.write(path)
        return reference

    run = _objective(source, parameters, groups, calculate, reference)
    record = run([3.125, 0.0]).to_record()
    assert str(cleed.InputFile.read(path)) == ("pb: B 0 0 0 dr1 0.1\n  PO: X +1-2 3.125  dr1\t0# top\n"
                                              "po: Y 0 0 3 dr1 0\npo: Z 0 1 4 dr1 0.03\npo: W 0 0 5 dr3 .1 .2 .3\n")
    assert record["surface"] == str(source) == text
    assert record["groups"][1]["terms"][2] == [2, "dr1", 1]
    run([3, 0.08])
    assert str(cleed.InputFile.read(path)) == text


def test_reject_vibration():
    """Only an explicit finite scalar dr1 on a po: line can be fitted, in angstrom."""
    parameter = Parameter("u", "angstrom", 0.08, (-1, 1), 0.01)
    reference = cleed.Curves(ENERGY, BEAMS, _peaks(60, 90))

    def make(text, terms):
        return _objective(cleed.InputFile(text), [parameter], [Group("u", terms)], lambda s, v: reference, reference)

    for tail in ("dr3 1 1 1", "nd3 1 1 1", "dmt 340 63", "", "# dr1 0.08", "dr1", "dr1 0.08/0.09",
                 "dr1 -0.08", "dr1 1e999", "dr1 nan", "dr1 0.08 0.2"):
        with pytest.raises(ValueError, match=tail.split()[0] if tail.startswith(("dr3", "nd3", "dmt")) else "dr1"):
            make(f"po: X 1 2 3 {tail}", [(0, "dr1", 1)])
    with pytest.raises(ValueError, match="overlayer"):
        make("pb: X 1 2 3 dr1 0.08", [(0, "dr1", 1)])
    run = make("po: X 0 0 0 dr1 0.08\npo: Y 1 0 0 dr1 0.03", [(0, "dr1", 1), (1, "dr1", 1)])
    for value in (-0.01, 0.04):
        with pytest.raises(ValueError, match="nonnegative"):
            run([value])


def test_zero_amplitude():
    """A fixed offset can give zero angstrom. Write zero without a minus sign."""
    parameter = Parameter("u", "angstrom", 0.08, (-1, 1), 0.01)
    reference = cleed.Curves(ENERGY, BEAMS, _peaks(60, 90))

    def calculate(surface, values):
        assert [line.split()[-1] for line in surface.lines] == ["0.06", "0"]
        return reference

    pair = cleed.InputFile("po: X 0 0 2 dr1 0.08\npo: Y 1 0 2 dr1 0.02")
    group = Group("u", [(0, "dr1", 1), (1, "dr1", 1)])
    _objective(pair, [parameter], [group], calculate, reference)([0.06])


def test_overlapping_amplitudes():
    """Round the final dr1 once to 12 places in angstrom, independent of group order."""
    parameters = [Parameter(name, "angstrom", start, (-1e5, 1e5), 0.01)
                  for name, start in (("u", 0.08), ("a", 0), ("b", 0))]
    groups = [Group(p.name, [(0, "dr1", 1)], relative=p.name != "u") for p in parameters]
    reference = cleed.Curves(ENERGY, BEAMS, _peaks(60, 90))
    trials = []

    def calculate(surface, values):
        trials.append(surface["po"].split()[-1])
        return reference

    for order in permutations(groups):
        trials.clear()
        run = _objective(_surface([(0, 0)]), parameters, order, calculate, reference)
        for u in (-1e-20, 1e-20, -4e-13, 2e-12):
            run([u, 0.1, -0.1])
        run([2e-12, 1e5, -1e5])
        run([0.08, 4e-13, 4e-13])
        with pytest.raises(ValueError, match="nonnegative"):
            run([-2e-12, 0.1, -0.1])
        assert trials == ["0", "0", "0", "2e-12", "2e-12", "0.080000000001"]


def test_start_keeps_amplitude():
    """The starting values give the surface as it was written, also with more than 12 decimals."""
    text = "po: X 0 0 0 dr1 0.12345678901234"
    parameters = [Parameter(name, "angstrom", 0, (-1, 1), 0.01) for name in ("a", "b")]
    groups = [Group(p.name, [(0, "dr1", 1)], relative=True) for p in parameters]
    reference = cleed.Curves(ENERGY, BEAMS, _peaks(60, 90))
    trials = []

    def calculate(surface, values):
        trials.append(surface.lines[0])
        return reference

    run = _objective(cleed.InputFile(text), parameters, groups, calculate, reference)
    run([0, 0])
    run([0.1, 0])
    assert trials == [text, "po: X 0 0 0 dr1 0.223456789012"]


def test_site_directions():
    """Displacements in angstrom on a rotation axis, diagonal mirror and general site."""
    symmetry = cleed.find_symmetry(_surface([(0, 0)]), BULK)
    assert Group.directions(symmetry, 0) == ()
    with pytest.raises(ValueError, match="rotation axis"):
        Group.in_plane("u", symmetry, 0)
    for atom in (-1, 1, True, 0.0, "0"):
        with pytest.raises(ValueError, match="atom"):
            Group.directions(symmetry, atom)
    assert Group.directions(symmetry, IntEnum("Atom", {"COPPER": 0}).COPPER) == ()
    symmetry = cleed.find_symmetry(_surface([(1, 1), (-1, 1), (-1, -1), (1, -1)]), BULK)
    along, = Group.directions(symmetry, 0)
    np.testing.assert_allclose(along, np.ones(2) / np.sqrt(2), atol=1e-8, rtol=0)
    with pytest.raises(ValueError, match="direction"):
        Group.in_plane("u", symmetry, 0, 1)
    places = [(2, 1), (-1, 2), (-2, -1), (1, -2), (1, 2), (-2, 1), (-1, -2), (2, -1)]
    surface = _surface(places)
    symmetry = cleed.find_symmetry(surface, BULK)
    np.testing.assert_allclose(Group.directions(symmetry, 0), np.eye(2), atol=1e-8, rtol=0)
    groups = [Group.in_plane(name, symmetry, 0, i) for i, name in enumerate("uv")]
    parameters = [Parameter(name, "angstrom", 0, (-0.3, 0.3), 0.01) for name in "uv"]
    reference = cleed.Curves(ENERGY, BEAMS, _peaks(60, 90))

    def calculate(moved, values):
        x, y = 2.12, 0.95
        expected = [(x, y), (-y, x), (-x, -y), (y, -x), (y, x), (-x, y), (-y, -x), (x, -y)]
        np.testing.assert_allclose([(a.x, a.y) for a in moved.atoms], expected, atol=1e-8, rtol=0)
        return reference

    _objective(surface, parameters, groups, calculate, reference)([0.12, -0.05])


def test_domain_beams():
    """Check a quarter turn and a mirror by column, in units of incident intensity."""
    beams = [(1, 0), (0, 1), (-1, 0), (0, -1)]
    table = np.array([[2, 4, 6, 8], [1, 5, 0, 3]], dtype=float)
    curves = cleed.Curves(np.array([80, 90]), beams, table.copy())
    result = domains(curves, [TURN, MIRROR], [0.25, 0.75])
    expected = 0.25 * table[:, [1, 2, 3, 0]] + 0.75 * table[:, [1, 0, 3, 2]]
    np.testing.assert_allclose(result.intensity, expected, atol=1e-12, rtol=0)
    assert result.beams == beams
    np.testing.assert_array_equal(result.energy, curves.energy)
    np.testing.assert_array_equal(curves.intensity, table)
    weights = [0.3, 0.7 + 5e-13]
    copies = [cleed.Curves(curves.energy, beams, table[:, order]) for order in ([1, 2, 3, 0], [1, 0, 3, 2])]
    mixed = domains(curves, [TURN, MIRROR], weights)
    np.testing.assert_array_equal(mixed.intensity, cleed.combine(copies, weights).intensity)
    # Threefold rotation in an oblique reciprocal basis.
    trio = cleed.Curves(curves.energy, [(1, 0), (0, 1), (-1, -1)], table[:, :3])
    np.testing.assert_array_equal(domains(trio, [((0, 1), (-1, -1))], [1]).intensity, table[:, [1, 2, 0]])


def test_domain_errors():
    """Even a domain with zero area must have all beams in case its weight changes."""
    curves = cleed.Curves(ENERGY, BEAMS, _peaks(60, 90))
    for weights in ([0.3, 0.6], [0.4, 0.7], [-0.1, 1.1], [1], [0, np.nan], [np.inf, 0], [[1], [0]]):
        with pytest.raises(ValueError, match="weight"):
            domains(curves, [IDENTITY, MIRROR], weights)
    for invalid in (((1, 1), (0, 1)), ((1, 0), (1, 0)), ((np.nan, 0), (0, 1)), (1, 2)):
        with pytest.raises(ValueError, match="matrix|rotation"):
            domains(curves, [invalid], [1])
    with pytest.raises(ValueError, match=r"domain 2 needs beam \(-1,0\) for \(0,1\): missing"):
        domains(curves, [IDENTITY, TURN], [1, 0])
    close = cleed.Curves(ENERGY, [(0, 1), (0, 1.000001)], curves.intensity)
    with pytest.raises(ValueError, match="ambiguous"):
        domains(close, [IDENTITY], [1])
    masked = np.ma.masked_array(curves.intensity, mask=np.zeros_like(curves.intensity))
    masked[0, 0] = np.ma.masked
    for bad in (curves.intensity.astype(complex), masked):
        with pytest.raises(ValueError, match="real numbers without missing"):
            domains(cleed.Curves(ENERGY, BEAMS, bad), [IDENTITY], [1])
    for energy in (ENERGY[::-1], ENERGY * 0, ENERGY[:, None], np.where(ENERGY == ENERGY[0], np.nan, ENERGY)):
        with pytest.raises(ValueError, match="increasing energies"):
            domains(cleed.Curves(energy, BEAMS, curves.intensity), [IDENTITY], [1])
    for beams in ([1, 0], [(1, 0, 0)] * 2, [(np.inf, 0), (0, 1)]):
        with pytest.raises(ValueError, match="beam indices"):
            domains(cleed.Curves(ENERGY, beams, curves.intensity), [IDENTITY], [1])
    for bad in (curves.intensity[1:], -curves.intensity, curves.intensity * np.nan):
        with pytest.raises(ValueError, match="nonnegative intensity"):
            domains(cleed.Curves(ENERGY, BEAMS, bad), [IDENTITY], [1])


def _recover(run, target):
    result = fit(run, [[p.value for p in run.parameters]])
    print("target", target, "fit", result.values, "Pendry R", result.total, "calls", result.calls)
    assert result.factor == "rp" and result.total <= 1e-5 and result.calls <= 300
    np.testing.assert_allclose(result.values, target, atol=0.0005, rtol=0)
    return result


@pytest.mark.parametrize("fixed", ["weight", "u", None])
def test_recover_amplitude_and_weight(fixed):
    """Recover dr1 in angstrom and mirror area fraction, separately and together."""
    u, weight = 0.137, 0.37
    single = _peaks(59 + 45 * u, 88 - 15 * u)
    reference = cleed.Curves(ENERGY, BEAMS, (1 - weight) * single + weight * single[:, ::-1])
    start = u if fixed == "u" else 0.08
    first_weight = weight if fixed == "weight" else 0.6
    parameters = [Parameter("u", "angstrom", start, (0, 0.25), 0.02, fixed == "u"),
                  Parameter("weight", "fraction", first_weight, (0, 1), 0.08, fixed == "weight")]

    def calculate(surface, values):
        amplitude = float(surface["po"].split()[-1])
        first = cleed.Curves(ENERGY, BEAMS, _peaks(59 + 45 * amplitude, 88 - 15 * amplitude))
        f = values["weight"]
        return domains(first, [IDENTITY, MIRROR], [1 - f, f])

    run = _objective(_surface([(1, 2)], start), parameters, [Group("u", [(0, "dr1", 1)])],
                     calculate, reference, free=["weight"])
    best = _recover(run, [u, weight])
    assert best.to_record()["free"] == ["weight"]
    for p, value in zip(parameters, best.values):
        if p.fixed:
            assert value == p.value


def test_recover_sideways():
    """The peaks measure the displacements of two different partners in angstrom."""
    surface = _surface(RING)
    symmetry = cleed.find_symmetry(surface, BULK)
    group = Group.in_plane("d", symmetry, 0)
    target = 0.113
    reference = cleed.Curves(ENERGY, BEAMS, _peaks(65 + 20 * target, 90 - 15 * target))

    def calculate(moved, values):
        a, b, c, d = moved.atoms
        radius = 1.6 + values["d"]
        np.testing.assert_allclose([(p.x, p.y) for p in (a, b, c, d)],
                                   [(radius, 0), (0, radius), (-radius, 0), (0, -radius)], rtol=0, atol=1e-8)
        return cleed.Curves(ENERGY, BEAMS, _peaks(65 + 20 * (b.y - 1.6), 90 + 15 * (c.x + 1.6)))

    run = _objective(surface, [Parameter("d", "angstrom", 0, (-0.25, 0.25), 0.04)], [group], calculate, reference)
    _recover(run, [target])


def test_indistinguishable_domains():
    """The same intensities for two domains leave their separate fractions unknown."""
    equal = cleed.Curves(ENERGY, BEAMS, _peaks(70, 70))

    def calculate(surface, values):
        return domains(equal, [IDENTITY, MIRROR], [values["f"], 1 - values["f"]])

    run = _objective(cleed.InputFile(""), [Parameter("f", "fraction", 0.5, (0, 1), 0.125)],
                     [], calculate, equal, free=["f"])
    with pytest.warns(cleed.CleedWarning) as caught:
        result = fit(run, [[0.25], [0.75]])
    print(result.warnings)
    assert any("combined weight" in str(item.message) for item in caught)
    assert any("identical intensities" in message for message in result.warnings)
    assert [end.total for end in result.ends] == pytest.approx([0, 0], abs=1e-12)


def test_solver_changes():
    """Read a changed dr1 and check equivalent beams after moving four atoms in angstrom."""
    surface = _surface(RING)
    symmetry = cleed.find_symmetry(surface, BULK)
    groups = [Group("u", [(i, "dr1", 1) for i in range(4)]), Group.in_plane("d", symmetry, 0)]
    parameters = [Parameter("u", "angstrom", 0.08, (0, 0.2), 0.02), Parameter("d", "angstrom", 0, (-0.2, 0.2), 0.02)]
    phase = ROOT / "data" / "phase"
    original = cleed.calculate(surface, BULK, phase=phase)
    independent = cleed.calculate(_surface(RING, 0.14), BULK, phase=phase)
    trials = []

    def calculate(changed, values):
        curves = cleed.calculate(changed, BULK, phase=phase)
        trials.append(curves)
        return curves

    specular = cleed.Curves(original.energy, [(0, 0)], original[0, 0][:, None])
    run = Objective(surface, parameters, groups, calculate, specular, budget=2, shift=(0, 0, 1),
                    solver="cleed_nsym/" + (ROOT / "VERSION").read_text().strip(),
                    inputs={"bulk": str(BULK), "phase": "data/phase"})
    run([0.14, 0])
    run([0.08, 0.09])
    warm, moved = trials
    for curves in (independent, warm, moved):
        assert curves.beams == original.beams
        np.testing.assert_array_equal(curves.energy, original.energy)
    np.testing.assert_allclose(warm.intensity, independent.intensity, rtol=0, atol=1e-8)
    for curves in trials:
        change = abs(curves.intensity - original.intensity).max()
        print("largest intensity change", change)
        assert change > 1e-6
    errors = []
    for h, k in moved.beams:
        beam = moved[h, k]
        if (h or k) and beam.max() > 0:
            for partner in ((-k, h), (k, h)):
                assert partner in moved.beams
                errors.append(abs(beam - moved[partner]).max() / beam.max())
    print("equivalent pairs", len(errors), "largest difference / peak", max(errors))
    assert max(errors) <= 0.001
