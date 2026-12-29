"""Can two invented domains be told apart? Run with python examples/fraction_profile.py.

Scale multiplies both domains. The optional height changes both intensities linearly.
Only for this noiseless example. The thresholds are not estimates of experimental errors.
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from cleed import Curves, combine


@dataclass
class Profile:
    """Relative residuals at 1% intervals, condition number, scale, height (angstrom) and fractions."""

    residual: np.ndarray
    condition: float
    fractions: dict[str, float] | None = None
    scale: float | None = None
    height: float | None = None


def profile(domains: dict[str, Curves], data: np.ndarray, slope: np.ndarray | None = None) -> Profile:
    """Fit raw intensities at fixed fractions. The optional slope is intensity per angstrom."""
    a, b = domains.values()
    norm = np.linalg.norm(data)
    trials = []
    for i in range(101):
        x = i / 100
        mixed = combine([a, b], [x, 1 - x]).intensity[:, 0]
        # At fixed x the coefficients are the scale and the product of scale and height.
        design = mixed[:, None] if slope is None else np.column_stack((mixed, slope))
        coefficients = np.linalg.lstsq(design, data, rcond=None)[0]
        trials.append((np.linalg.norm(data - design @ coefficients) / norm, x, mixed, coefficients))

    residual = np.array([row[0] for row in trials])
    _, fraction, curve, coefficients = trials[residual.argmin()]
    scale = float(coefficients[0])
    jacobian = [scale * (a.intensity - b.intensity)[:, 0], curve]
    height = None
    if slope is not None:
        height = float(coefficients[1] / scale)
        jacobian[1] = curve + height * slope
        jacobian.append(scale * slope)
    # Unit steps in x and scale, one angstrom in height. Keep small columns small.
    condition = float(np.linalg.cond(np.column_stack(jacobian) / norm))
    if condition >= 1e6 or np.ptp(residual) <= 1e-8:
        return Profile(residual, condition)
    first, second = domains
    return Profile(residual, condition, {first: fraction, second: 1 - fraction}, scale, height)


def examples() -> dict[str, Profile]:
    """Generate one beam from 50 to 150 eV. The height offset is zero angstrom."""
    energy = np.arange(50.0, 150.5, 0.5)
    mean = 2 + 0.4 * np.sin(energy / 6)
    difference = np.cos(energy / 4)

    def beam(values):
        return Curves(energy, [(1, 0)], values[:, None])

    a = beam(mean + 0.5 * difference)
    b = beam(mean - 0.5 * difference)
    data = 1.7 * combine([a, b], [0.35, 0.65]).intensity[:, 0]
    result = {
        "distinct": profile({"A": a, "B": b}, data),
        "exchanged": profile({"B": b, "A": a}, data),
        "height": profile({"A": a, "B": b}, data, difference + 0.003 * np.sin(energy / 3)),
    }
    for name, other in [("proportional", 2 * mean), ("similar", mean + 1e-9 * difference)]:
        pair = {"A": beam(mean), "B": beam(other)}
        data = 1.7 * combine(list(pair.values()), [0.35, 0.65]).intensity[:, 0]
        result[name] = profile(pair, data)
    return result


if __name__ == "__main__":
    fits = examples()
    for name, result in fits.items():
        print(name, "condition", result.condition, result.fractions or "not determined",
              "scale", result.scale, "height (angstrom)", result.height)
    print("x", *fits)
    for i in range(101):
        print(i / 100, *(fit.residual[i] for fit in fits.values()))
