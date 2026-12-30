"""The console entry point must work without Qt, including on Python 3.9."""

import os
import subprocess
import sys
from pathlib import Path

import cleed
import numpy as np
import pytest

ROOT = Path(__file__).resolve().parents[2]


def test_without_qt():
    code = """
import sys
import cleed.ui
assert "PySide6" not in sys.modules
sys.modules["PySide6"] = None
raise SystemExit(cleed.ui.main())
"""
    child = subprocess.run([sys.executable, "-c", code], text=True, capture_output=True, check=False)
    assert child.returncode == 2
    assert len(child.stderr.splitlines()) == 1
    assert 'pip install ".[ui]"' in child.stderr
    assert "3.10" in child.stderr


def test_simulation_without_window(monkeypatch):
    """Reproduce the simulated reference in the example without using the UI."""
    if os.getenv("CLEED_BIN"):
        monkeypatch.setenv("CLEED_PHASE", str(ROOT / "data/phase"))
    example = Path(cleed.__file__).parent / "ui/example"
    surface = cleed.InputFile.read(example / "demo.inp")
    assert surface.atoms[0].z == 1.90
    surface.move(0, z=2.10)
    curves = cleed.calculate(surface, example / "demo.bul")
    reference = cleed.Curves.read(example / "demo.res")
    np.testing.assert_array_equal(curves.energy, reference.energy)
    np.testing.assert_allclose(curves[0, 0], reference[0, 0], rtol=1e-5, atol=1e-8)


def test_default_runner(tmp_path):
    """The worker hook leaves the installed program and its original arguments alone."""
    from cleed import programs

    surface = cleed.InputFile("po: Cu_BVH 0 0 1")
    bulk = cleed.InputFile("pb: Ni_BVH 0 0 0")
    with pytest.MonkeyPatch.context() as patch:
        patch.setattr(programs, "find_program", lambda name: sys.executable)
        calls = []

        def run(command, *, cwd, env):
            calls.append((command, env["CLEED_PHASE"]))
            assert (cwd / "surface.inp").read_text() == str(surface)
            assert (cwd / "surface.bul").read_text() == str(bulk)
            (cwd / "surface.res").write_text("#bi 0 0 0\n40 0.2\n50 0.3\n")
            return "", ""

        patch.setattr(programs, "_run", run)
        curves = cleed.calculate(surface, bulk, options=["-e"], phase=tmp_path)
        assert calls == [([sys.executable, "-i", "surface.inp", "-b", "surface.bul", "-o", "surface.res", "-e"],
                          str(tmp_path))]
        np.testing.assert_array_equal(curves[0, 0], [0.2, 0.3])
