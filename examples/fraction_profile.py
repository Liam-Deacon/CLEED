"""Two invented domains. Run with python examples/fraction_profile.py.

The R factor can fit a fraction but cannot identify an intensity scale.
Use raw intensities to examine scale, height and the scatter expected from noise.
This check cannot detect systematic model errors that mimic a change in fraction.
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from cleed import Curves, InputFile, combine
from cleed.fitting import Objective, Parameter, fit


@dataclass
class Profile:
    """Relative residuals, unit-column condition and fraction scatter. Height uses the supplied length unit."""

    residual: np.ndarray
    condition: float
    scatter: float
    fractions: dict[str, float] | None = None
    scale: float | None = None
    height: float | None = None


def fit_fraction(a: Curves, b: Curves, reference: Curves):
    """Fit the fraction of A from zero to one at fixed height and zero shift in eV."""
    def calculate(surface, values):
        x = values["x"]
        return combine([a, b], [x, 1 - x])

    x = Parameter("x", "fraction", 0.5, (0, 1), 0.01)
    run = Objective(InputFile(""), [x], [], calculate, reference, solver="invented-domains/1",
                    inputs={"domains": "examples/fraction_profile.py"}, budget=200, free=["x"],
                    factor="rs", shift=(0, 0, 0.5))
    return fit(run, [[0.2], [0.8]])


def _jacobian(contrast, curve, scale, slope, height, height_step):
    # Changes in intensity for 0.01 fraction, 1% scale and 0.01 angstrom (or its equivalent).
    columns = [scale * contrast * 0.01, scale * (curve if slope is None else curve + height * slope) * 0.01]
    if slope is not None:
        columns.append(scale * slope * height_step)
    return np.column_stack(columns)


def profile(domains, data, slope=None, *, noise=0.01, height_step=0.01) -> Profile:
    """Fit intensities with independent noise relative to their RMS. Slope is intensity per height unit.

    Data and slope have one row per energy (eV) and one column per beam in the first domain.
    Use height_step=0.01 for angstrom, 1 for pm. The predicted scatter is in absolute fraction units.
    A systematic error of the model can escape this check.
    """
    a, b = domains.values()
    # Use the same beam order for both domains, including the derivative of the mixture.
    if set(a.beams) != set(b.beams) or not np.array_equal(a.energy, b.energy):
        raise ValueError("supply both domains on the same grid with the same beams")

    def samples(values):
        array = np.asarray(values, dtype=float)
        if array.shape != a.intensity.shape and not (len(a.beams) == 1 and array.shape == a.energy.shape):
            raise ValueError("supply one sample per energy and beam")
        return array.ravel()

    data = samples(data)
    if slope is not None:
        slope = samples(slope)
    left = samples(a.intensity)
    right = samples(np.column_stack([b[beam] for beam in a.beams]))
    norm = np.linalg.norm(data)
    trials = []
    for i in range(101):
        x = i / 100
        mixed = x * left + (1 - x) * right
        # At fixed x the coefficients are the scale and its product with height.
        design = mixed[:, None] if slope is None else np.column_stack((mixed, slope))
        coefficients = np.linalg.lstsq(design, data, rcond=None)[0]
        trials.append((np.linalg.norm(data - design @ coefficients) / norm, x, mixed, coefficients))

    residual = np.array([row[0] for row in trials])
    _, fraction, curve, coefficients = trials[residual.argmin()]
    scale = float(coefficients[0])
    noise = max(noise, residual.min())
    height = None if slope is None else float(coefficients[1] / scale)
    jacobian = _jacobian(left - right, curve, scale, slope, height, height_step) / norm
    lengths = np.linalg.norm(jacobian, axis=0)
    unit = jacobian / np.where(lengths > 0, lengths, 1)
    condition = float(np.linalg.cond(unit))
    if np.linalg.matrix_rank(unit) < unit.shape[1]:
        return Profile(residual, condition, np.inf)
    # RMS noise after division by the data norm is noise / sqrt(number of samples).
    response = np.linalg.pinv(unit)[0] * (0.01 / lengths[0])
    scatter = float(noise * np.linalg.norm(response) / np.sqrt(len(data)))
    if scatter >= 0.05:
        return Profile(residual, condition, scatter)
    first, second = domains
    return Profile(residual, condition, scatter, {first: fraction, second: 1 - fraction}, scale, height)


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
    best = fit_fraction(a, b, beam(data))
    print("Fixed height", best.factor, "fraction of A", best.values[0], "calls", best.calls)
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
    print("This scatter check cannot detect a systematic model error that mimics a change in fraction.")
    fits = examples()
    for name, result in fits.items():
        print(name, "condition", result.condition, "scatter", result.scatter, result.fractions or "not determined",
              "scale", result.scale, "height (angstrom)", result.height)
    print("x", *fits)
    for i in range(101):
        print(i / 100, *(fit.residual[i] for fit in fits.values()))
