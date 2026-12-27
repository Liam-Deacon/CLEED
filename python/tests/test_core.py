"""Tests of the library cleed_core: that of CLEED_BIN, of the package, or beside crfac in PATH."""

import os
import re
import shutil
import subprocess
import sys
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


def random_curve(random, energy, first=0):
    """Some peaks. The beam appears at the point ``first``, before it are zeros or tiny numbers of both signs."""
    where, width, height = random.uniform(energy[0], energy[-1], 6), random.uniform(3, 15, 6), random.uniform(0, 1, 6)
    values = 0.02 + sum(h * np.exp(-(((energy - w) / b) ** 2)) for w, b, h in zip(where, width, height))
    values[:first] = random.choice([0.0, 5.82e-11, -1e-9, 3e-11], first)
    return values * random.choice([1.0, 1e-3])


def crfac(folder, pairs, kind, vi, shift):
    """The result of the program for curves in memory, None if it stops with an error."""
    lines = []
    for number, (experiment, _, weight) in enumerate(pairs):
        np.savetxt(folder / f"{number}.txt", np.transpose(experiment), fmt="%.17g")
        lines.append(f"ef={number}.txt:ti=({number},0):id={number}:wt={weight!r}")
    (folder / "all.ctr").write_text("\n".join(lines) + "\n")
    beams = [(float(number), 0.0) for number in range(len(pairs))]
    theory = cleed.Curves(pairs[0][1][0], beams, np.transpose([theory[1] for _, theory, _ in pairs]))
    try:
        return cleed.r_factor(folder / "all.ctr", theory, kind=kind, options=["-v", str(vi), "-s", ",".join(map(str, shift))])
    except cleed.CleedError:
        return None


@pytest.mark.filterwarnings("ignore::cleed.CleedWarning")
@pytest.mark.parametrize("seed", range(25))
def test_same_result_as_crfac_for_random_curves(seed, tmp_path):
    random = np.random.default_rng(seed)
    count = random.integers(5, 80)
    energy = 50 + np.cumsum(random.choice([1.0, 2.0, 3.5], count))
    pairs = []
    for _ in range(random.integers(1, 4)):
        measured = random.uniform(20, 120) + np.cumsum(random.uniform(0.5, 4, random.integers(2, 90)))
        zeros = random.integers(0, len(measured) // 2 + 1)
        theory = random_curve(random, energy, random.integers(0, count // 2) if random.random() < 0.5 else 0)
        pairs.append(((measured, random_curve(random, measured, zeros)), (energy, theory), float(random.uniform(0.1, 5))))
    vi, shift = float(random.choice([0.1, 3, 5])), (-float(random.integers(0, 9)), float(random.integers(0, 9)), 0.5)
    for kind in core.KINDS:
        expected = crfac(tmp_path, pairs, kind, vi, shift)
        if expected is None:
            with pytest.raises(cleed.CleedError, match="nothing to compare"):
                core.r_factor(pairs, kind, vi, shift)
        else:
            result = core.r_factor(pairs, kind, vi, shift)
            np.testing.assert_allclose(result[:2], expected[:2], atol=3e-6, rtol=1e-6)
            np.testing.assert_allclose(result[2:], expected[2:], atol=0.0051, rtol=0)


def test_flat_curves_in_crfac(tmp_path):
    """One pair without structure does not spoil the others, and large values are possible."""
    energy = np.arange(50.0, 53)
    good, flat = (energy, np.array([1.0, 5, 2])), (energy, np.array([3.0, 3, 3]))
    for kind in ("r1", "r2"):
        with pytest.warns(cleed.CleedWarning):
            assert crfac(tmp_path, [(good, good, 1.0), (good, flat, 1.0)], kind, 0.1, (0, 0, 1))[::3] == (0, 2)
        assert crfac(tmp_path, [(good, flat, 1.0)], kind, 0.1, (0, 0, 1)) is None
    assert crfac(tmp_path, [(good, good, 0.0)], "rp", 4, (0, 0, 1)) is None
    nearly = (energy, np.array([1.0, 1.001, 1]))
    assert crfac(tmp_path, [((energy, np.array([1.0, 100, 1])), nearly, 1.0)], "r1", 0.1, (0, 0, 1)).value > 2911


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


def test_double_precision():
    energy = np.array([50.0, 50.0 + 1e-9, 60, 70, 80])  # the first two are equal in single precision
    assert core.r_factor([((energy, peaks(energy)), (energy, peaks(energy)))]).value == pytest.approx(0, abs=1e-9)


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
    library = tmp_path / Path(LIBRARY).name
    library.write_text("this is not a library")
    with pytest.raises(cleed.CleedError, match="cannot be used"):
        core.version()


def test_other_interface(monkeypatch):
    monkeypatch.setattr(core, "ABI", core.ABI + 1)
    core._library.cache_clear()
    with pytest.raises(cleed.CleedError, match="does not fit to this version"):
        core.version()


LIBRARY = core.find_library()


@pytest.mark.parametrize("place", ["lib", "bin", "src/cleed_core", "src/cleed_core/Release"])
def test_where_the_library_is(place, monkeypatch, tmp_path):
    """Installed or in a build folder, with CLEED_BIN or PATH."""
    built = place.startswith("src")
    programs = tmp_path / ("src/rfac" if built else "bin")
    for folder in (programs, tmp_path / place):
        folder.mkdir(parents=True, exist_ok=True)
    copy = tmp_path / place / Path(LIBRARY).name
    shutil.copyfile(LIBRARY, copy)
    program = programs / Path(cleed.find_program("crfac")).name
    program.write_text("")
    program.chmod(0o755)
    (tmp_path / "src").mkdir(exist_ok=True)
    for folder in (programs, copy, *([tmp_path, tmp_path / "src"] if built else [])):
        monkeypatch.setenv("CLEED_BIN", str(folder))
        assert Path(core.find_library()).samefile(copy)
        assert core.version() == cleed_version()
    monkeypatch.delenv("CLEED_BIN")
    monkeypatch.setattr(core, "packaged_program", lambda name: None)
    monkeypatch.setenv("PATH", str(programs))
    assert Path(core.find_library()).samefile(copy)


@pytest.mark.skipif(os.name == "nt", reason="the variables are for Linux and macOS")
def test_library_of_another_cleed(monkeypatch, tmp_path):
    """macOS prefers a file with the same name in DYLD_LIBRARY_PATH to a complete path, Linux does not."""
    shutil.copy(LIBRARY, tmp_path)
    for name in ("DYLD_LIBRARY_PATH", "LD_LIBRARY_PATH"):
        monkeypatch.setenv(name, str(tmp_path))
    code = "import os, cleed.core; print(os.environ.get('DYLD_LIBRARY_PATH')); print(cleed.core.version())"
    result = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True)
    if sys.platform == "darwin" and result.stdout != "None\n" + cleed_version() + "\n":  # not the Python of the system
        assert result.returncode == 1 and "Remove this folder from DYLD_LIBRARY_PATH" in result.stderr
    else:
        assert result.stdout.splitlines()[-1] == cleed_version()


def cleed_version():
    return (ROOT / "VERSION").read_text().strip()


def test_version():
    assert core.version() == cleed_version()
