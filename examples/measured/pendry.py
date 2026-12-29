"""Pendry's R factor, written from the article and not from the source of crfac.

J. B. Pendry, J. Phys. C 13 (1980) 937, https://doi.org/10.1088/0022-3719/13/5/024

crfac smooths the curves first, so its values are lower. This file does not smooth. It needs only numpy.
"""

from __future__ import annotations

import re
from typing import NamedTuple

import numpy as np

STEP = 0.5  # eV


class Result(NamedTuple):
    """R factor, the best shift of the calculated curves in eV, and the range of all beams together in eV."""

    value: float
    shift: float
    range: float


def y_function(intensity: np.ndarray, step: float, v: float) -> np.ndarray:
    """Y = L / (1 + V² L²) with L = I'/I, written without a division by I, which can be 0."""
    slope = np.gradient(intensity, step)
    return intensity * slope / (intensity**2 + (v * slope) ** 2 + 1e-300)


def spline(x: np.ndarray, y: np.ndarray, at: np.ndarray) -> np.ndarray:
    """Natural cubic spline through the points ``x``, ``y`` at the places ``at``."""
    h, slope = np.diff(x), np.diff(y) / np.diff(x)
    matrix = np.diag(np.r_[1, 2 * (h[:-1] + h[1:]), 1]) + np.diag(np.r_[h[:-1], 0], -1) + np.diag(np.r_[0, h[1:]], 1)
    second = np.linalg.solve(matrix, np.r_[0, 6 * np.diff(slope), 0])
    i = np.clip(np.searchsorted(x, at) - 1, 0, len(h) - 1)
    a, b = (x[i + 1] - at) / h[i], (at - x[i]) / h[i]
    return a * y[i] + b * y[i + 1] + ((a**3 - a) * second[i] + (b**3 - b) * second[i + 1]) * h[i] ** 2 / 6


def read_control(path: str) -> dict[str, list[tuple[float, float, float]]]:
    """Lines of a control file of crfac: the name of each measured curve, and its beams (h, k, weight)."""
    lines = {}
    with open(path, encoding="utf-8") as file:
        for name, beams in re.findall(r"^ef=([^:]+)\.dat:ti=([^:]+):", file.read(), re.M):
            found = re.findall(r"\(([-\d.]+),([-\d.]+)\)(?:\*([\d.]+))?", beams)
            lines[name] = [(float(h), float(k), float(weight or 1)) for h, k, weight in found]
    return lines


def r_factor(measured: dict[str, np.ndarray], control: dict[str, list], curves, v: float, last: float = 1e9) -> Result:
    """Smallest R factor for all shifts from -15 to 15 eV in steps of 0.25 eV.

    Parameters
    ----------
    measured
        Energy and intensity of each curve, two columns.
    control
        From :func:`read_control`.
    curves : cleed.Curves
        The calculated curves.
    v
        Imaginary part of the potential in eV.
    last
        Measured energies above this one are not used.
    """
    pairs = []
    for name, beams in control.items():
        energy, intensity = measured[name].T
        theory = sum(weight * curves[h, k] for h, k, weight in beams)
        there = np.flatnonzero(theory > 0)  # a beam does not exist below its first energy
        use = energy <= last
        if use.sum() > 5 and len(there) > 5:
            pairs.append((energy[use], intensity[use], curves.energy[there[0]:], theory[there[0]:]))
    best = Result(np.inf, 0.0, 0.0)
    for shift in np.arange(-15, 15.01, 0.25):
        difference = total = length = 0.0
        for energy, intensity, energy_theory, theory in pairs:
            first = max(energy[0], energy_theory[0] + shift)
            grid = np.arange(np.ceil(first / STEP) * STEP, min(energy[-1], energy_theory[-1] + shift) + 1e-6, STEP)
            if len(grid) < 5:
                continue
            experiment = y_function(np.interp(grid, energy, intensity), STEP, v)
            calculated = y_function(np.maximum(spline(energy_theory, theory, grid - shift), 0), STEP, v)
            difference += ((experiment - calculated) ** 2).sum()
            total += (experiment**2 + calculated**2).sum()
            length += grid[-1] - grid[0]
        if total and difference / total < best.value:
            best = Result(difference / total, float(shift), length)
    return best
