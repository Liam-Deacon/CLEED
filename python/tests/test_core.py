"""Tests of the library cleed_core. Its folder is CLEED_BIN or beside crfac in PATH."""

import re
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import cleed
import numpy as np
import pytest
from cleed import core

ROOT = Path(__file__).resolve().parents[2]
NICU = ROOT / "examples" / "models" / "nicu"


@pytest.fixture(scope="module")
def curves():
    with pytest.MonkeyPatch.context() as patch:
        patch.setenv("CLEED_PHASE", str(ROOT / "data" / "phase"))
        return cleed.calculate(NICU / "Ni111_Cu.inp", NICU / "Ni111_Cu.bul")


@pytest.fixture(scope="module")
def pairs(curves):
    """The pairs of the control file."""
    result = []
    for line in (NICU / "Ni111_Cu.ctr").read_text().splitlines():
        if line.startswith("ef="):
            file = re.match(r"ef=([^:]+)", line)[1]
            beams = re.findall(r"\(([-\d.]+),([-\d.]+)\)", line)
            theory = sum(curves[float(h), float(k)] for h, k in beams)
            result.append((np.loadtxt(NICU / file, usecols=(0, 1)).T, (curves.energy, theory)))
    assert len(result) == 5
    return result


def peaks(energy):
    return 1 + np.sin(np.asarray(energy) / 7) + 0.3 * np.cos(np.asarray(energy) / 4)


@pytest.mark.parametrize("kind", list(core.KINDS))
@pytest.mark.parametrize("vi, shift", [(4, (-10, 10, 0.5)), (6, (-3, 7, 0.25)), (3, (-2, -2, 1))])
def test_same_result_as_crfac(kind, vi, shift, curves, pairs):
    options = ["-v", str(vi), "-s", ",".join(map(str, shift))]
    crfac = cleed.r_factor(NICU / "Ni111_Cu.ctr", curves, kind=kind, options=options)
    np.testing.assert_allclose(core.r_factor(pairs, kind, vi, shift), crfac, atol=0.0051, rtol=0)
    np.testing.assert_allclose(core.r_factor(pairs, kind, vi, shift)[:2], crfac[:2], atol=3e-6, rtol=0)


def test_default_values(curves, pairs):
    assert core.r_factor(pairs) == core.r_factor(pairs, "rp", 4, (-10, 10, 0.5))
    assert core.r_factor(pairs).value == pytest.approx(cleed.r_factor(NICU / "Ni111_Cu.ctr", curves).value, abs=3e-6)


def test_kinds_of_arrays():
    """Lists, integers, single precision, other memory layouts and iterators."""
    energy = np.arange(50, 151)
    expected = core.r_factor([((energy, peaks(energy)), (energy, peaks(energy - 2.0)))])
    assert expected.shift == -2 and expected.value < 0.03
    table = np.column_stack([energy, peaks(energy)])  # rows (energy, intensity), so .T is not contiguous
    assert core.r_factor([(table.T, (energy, peaks(energy - 2.0)))]) == expected
    assert core.r_factor(iter([((list(energy), list(peaks(energy))), [energy, peaks(energy - 2.0)], 1)])) == expected
    before = table.copy()
    core.r_factor([(table.T, table.T)])
    np.testing.assert_array_equal(table, before)
    single = table.T.astype(np.float32)
    assert core.r_factor([(single, (energy, peaks(energy - 2.0)))]).value == pytest.approx(expected.value, abs=1e-5)


def test_weights():
    energy = np.arange(50.0, 151)
    good, bad = (energy, peaks(energy)), (energy, peaks(energy * 1.3))
    values = [core.r_factor([(good, good), (good, bad, weight)], shift=(0, 0, 1)).value for weight in (0.01, 1, 100)]
    assert values == sorted(values) and values[0] < 0.02 and values[2] > 1.9 * values[1]


def test_pairs_which_are_not_used():
    energy = np.arange(50.0, 151)
    good, far = (energy, peaks(energy)), (energy + 500, peaks(energy))
    with pytest.warns(cleed.CleedWarning, match="1 of 2 pairs are not used for shift 0.0 eV"):
        assert core.r_factor([(good, good), (good, far)]).value == pytest.approx(0, abs=1e-12)
    with pytest.raises(cleed.CleedError, match="nothing to compare"):
        core.r_factor([(good, far)])


@pytest.mark.parametrize("curve, error, message", [
    (([3, 2, 1], [1, 2, 3]), cleed.CleedError, "increasing energies"),
    (([1, 2, 3], [1, np.nan, 3]), cleed.CleedError, "finite"),
    (([1], [1]), cleed.CleedError, "two or more points"),
    (([1, 2, 3], [1, 2]), ValueError, "theory of pair 1 is not"),
    ([1, 2, 3], ValueError, "shape"),
    (np.ones((3, 2)), ValueError, "shape"),
])
def test_wrong_curves(curve, error, message):
    energy = np.arange(50.0, 151)
    good = (energy, peaks(energy))
    with pytest.raises(error, match=message):
        core.r_factor([(good, good), (good, curve)])


@pytest.mark.parametrize("options", [{"vi": 0}, {"shift": (1, 0, 0.5)}, {"shift": (0, 1, 0)}, {"vi": float("nan")}])
def test_wrong_options(options):
    energy = np.arange(50.0, 151)
    good = (energy, peaks(energy))
    with pytest.raises(cleed.CleedError, match="out of its range"):
        core.r_factor([(good, good)], **options)
    with pytest.raises(cleed.CleedError, match="argument"):
        core.r_factor([])
    with pytest.raises(ValueError, match="possible are rp, r1"):
        core.r_factor([(good, good)], kind="r3")


def test_several_threads(pairs):
    kinds = list(core.KINDS) * 20
    expected = {kind: core.r_factor(pairs, kind) for kind in core.KINDS}
    with ThreadPoolExecutor(8) as pool:
        assert list(pool.map(lambda kind: core.r_factor(pairs, kind), kinds)) == [expected[kind] for kind in kinds]


def test_missing_library(monkeypatch, tmp_path):
    monkeypatch.setenv("CLEED_BIN", str(tmp_path))
    with pytest.raises(cleed.CleedError, match="cleed_core was not found"):
        core.version()


def test_installed_library(monkeypatch, tmp_path):
    """bin/crfac and lib/libcleed_core.so, with CLEED_BIN or PATH."""
    library = Path(core.find_library())
    for folder in ("bin", "lib"):
        (tmp_path / folder).mkdir()
    copy = tmp_path / "lib" / library.name
    copy.write_bytes(library.read_bytes())
    program = tmp_path / "bin" / Path(cleed.find_program("crfac")).name
    program.write_text("")
    program.chmod(0o755)
    monkeypatch.setenv("CLEED_BIN", str(tmp_path / "bin"))
    assert core.find_library() == str(copy)
    monkeypatch.delenv("CLEED_BIN")
    monkeypatch.setenv("PATH", str(tmp_path / "bin"))
    assert core.find_library() == str(copy.resolve())


def test_version():
    assert re.fullmatch(r"\d+\.\d+\.\d+", core.version())
