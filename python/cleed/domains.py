"""Incoherent sums of intensities from different orientations of one structure."""

from __future__ import annotations

import warnings
from collections.abc import Sequence

import numpy as np

from .files import Curves
from .programs import CleedWarning


def _columns(beams, operation, number):
    # In an oblique reciprocal basis even a mirror need not be an orthogonal matrix.
    if not any(np.allclose(matrix, np.eye(2), rtol=0, atol=1e-10) for matrix in (
        operation @ operation.T, np.linalg.matrix_power(operation, 4), np.linalg.matrix_power(operation, 6)
    )):
        raise ValueError(f"domain {number} needs a rotation or reflection of the beam indices")
    columns = []
    for (h, k), source in zip(beams, beams @ operation):
        # Allow for the six decimal places of beam names in a result file.
        matches = np.flatnonzero(abs(beams - source).sum(axis=1) <= 1e-5)
        if len(matches) != 1:
            reason = "missing" if not len(matches) else "ambiguous"
            raise ValueError(f"domain {number} needs beam ({source[0]:g},{source[1]:g}) for ({h:g},{k:g}): {reason}")
        columns.append(int(matches[0]))
    if len(set(columns)) != len(columns):
        raise ValueError(f"domain {number} maps several beams to the same input beam")
    return columns


def _numbers(curves, operations, weights):
    """The five arrays of a sum, checked."""
    arrays = (operations, weights, curves.energy, curves.beams, curves.intensity)
    if any(np.iscomplexobj(a) or np.ma.is_masked(a) for a in arrays):
        raise ValueError("domains need real numbers without missing values")
    return tuple(np.asarray(a, dtype=float) for a in arrays)


def _check_domains(operations, weights):
    if operations.ndim != 3 or operations.shape[1:] != (2, 2) or not np.isfinite(operations).all():
        raise ValueError("give a finite 2 by 2 matrix for each domain")
    if (weights.shape != (len(operations),) or not (weights >= 0).all()
            or not abs(weights.sum() - 1) <= 1e-12):
        raise ValueError("give one nonnegative weight per domain, with sum one")


def _check_curves(energy, beams, intensity):
    if energy.ndim != 1 or not len(energy) or not np.isfinite(energy).all() or not (np.diff(energy) > 0).all():
        raise ValueError("give increasing energies in eV")
    if beams.ndim != 2 or beams.shape[1] != 2 or not len(beams) or not np.isfinite(beams).all():
        raise ValueError("give finite beam indices (h, k)")
    if (intensity.shape != (len(energy), len(beams)) or not np.isfinite(intensity).all()
            or (intensity < 0).any()):
        raise ValueError("give a finite nonnegative intensity for each energy and beam")


def domains(curves: Curves, operations: Sequence, weights: Sequence[float]) -> Curves:
    """
    Add intensities at normal incidence, preserving energies (eV) and beam order.

    Each operation has the two rows used by Curves.renamed. Output beam (h, k)
    needs input beam (h, k) @ operation. The area fractions are dimensionless.
    """
    operations, weights, energy, beams, intensity = _numbers(curves, operations, weights)
    _check_domains(operations, weights)
    _check_curves(energy, beams, intensity)
    copies = np.empty((len(operations), *intensity.shape))
    for i, operation in enumerate(operations):
        copies[i] = intensity[:, _columns(beams, operation, i + 1)]
        for j in range(i):
            if np.array_equal(copies[j], copies[i]):
                warnings.warn(f"domains {j + 1} and {i + 1} have identical intensities. "
                              "Only their combined weight affects these curves.", CleedWarning, stacklevel=2)
    mixed = np.tensordot(weights / weights.sum(), copies, axes=1)
    return Curves(energy.copy(), list(map(tuple, beams.tolist())), mixed)
