"""Comparison of fit trials on a fixed set of data. The two CLEED interfaces supply all R factors."""

from __future__ import annotations

import math
import os
import re
import tempfile
import warnings
from dataclasses import dataclass
from pathlib import Path

import numpy as np

from . import core
from .files import Curves
from .mixtures import _TERM, _read_control, _read_experiment
from .programs import CleedError, CleedWarning, r_factor


@dataclass(frozen=True)
class Beam:
    """One comparison at the common shift. R, weight and contribution are dimensionless."""

    beam: str
    value: float
    points: int
    weight: float
    contribution: float


def checked(curves: Curves, *, theory: bool) -> Curves:
    """Validate real intensities on an increasing energy grid in eV."""
    if not isinstance(curves, Curves):
        raise ValueError("expected Curves")
    arrays = (curves.energy, curves.beams, curves.intensity)
    if any(np.iscomplexobj(a) or np.ma.is_masked(a) for a in arrays):
        raise ValueError("expected real samples without missing values")
    energy, beams, intensity = (np.asarray(a, dtype=float) for a in arrays)
    if energy.ndim == 1 and len(energy) < 2:
        warnings.warn("fewer than two energy points", CleedWarning, stacklevel=3)
    if energy.ndim != 1 or len(energy) < 2 or not np.isfinite(energy).all() or not (np.diff(energy) > 0).all():
        raise ValueError("invalid energies in Curves")
    if (beams.ndim != 2 or not len(beams) or beams.shape[1] != 2 or not np.isfinite(beams).all()
            or len(set(map(tuple, beams))) != len(beams)):
        raise ValueError("invalid beams in Curves")
    if (intensity.shape != (len(energy), len(beams)) or not np.isfinite(intensity).all()
            or (theory and (intensity < 0).any())):
        raise ValueError("invalid intensities in Curves")
    return Curves(energy, list(map(tuple, beams.tolist())), intensity)


def control(path: Path) -> dict:
    """Snapshot the control and measured energy (eV) and intensity files, including external files."""
    return {"control": path.read_text("latin-1"),
            "files": {os.path.relpath(file, path.parent): file.read_text("latin-1")
                      for file, _, _ in _read_control(path)}}


_ANGLE_LIMIT = "Angle fits are unsupported when a compared beam opens or closes within the energy range."


def _column(curves, beam):
    try:
        return curves[beam]
    except KeyError:
        raise ValueError(f"missing theory beam {beam}. {_ANGLE_LIMIT}") from None


def _sum(curves, expression):
    # Use the control grammar of cleed mix. Every term must be present, even in a sum.
    values = np.zeros_like(curves.energy)
    end = 0
    while end < len(expression):
        term = _TERM.match(expression, end)
        if not term or (end and not term[1]):
            raise ValueError(f"invalid beam list ti={expression}")
        weight = float(term[2] or 1) * float(term[5] or 1) * (-1 if term[1] == "-" else 1)
        values += weight * _column(curves, (float(term[3]), float(term[4])))
        end = term.end()
    return values


def _support(intensity):
    # cr_beam_exists in crfrmin.c retains all points after the first nonzero intensity,
    # except when a signed control expression makes its running sum vanish again.
    if (intensity >= 0).all():
        return np.maximum.accumulate(intensity > 1e-10)
    used = np.empty(len(intensity), dtype=bool)
    total = 0.0
    for i, value in enumerate(intensity):
        total += value
        used[i] = total > 1e-10
        if not used[i]:
            total = 0.0
    return used


def _parts(energy, vi):
    # crfprepare.c splits the curve before interpolation.
    steps = np.diff(energy)
    gaps = np.flatnonzero(steps > max(3 * np.median(steps), 2 * vi) + 1e-6)
    return [(part[0], part[-1]) for part in np.split(energy, gaps + 1) if len(part) > 1]


def _measured(energy, intensity):
    # crfprepare.c keeps an isolated zero at either end.
    nonzero = np.flatnonzero(intensity)
    if nonzero.size:
        start, stop = nonzero[[0, -1]]
        kept = energy[start if start > 1 else 0:stop + 1 if stop < len(energy) - 2 else None]
        if len(kept) >= 2:
            return kept
    warnings.warn("fewer than two usable measured points for a beam", CleedWarning, stacklevel=4)
    raise CleedError("fewer than two usable measured points for a beam")


def _points(measured, theory, vi, shift, step):
    # cleed_core returns a range, not a count. Count both ends of each overlap (crfmklide.c).
    spans = (min(b, d + shift) - max(a, c + shift) for a, b in _parts(measured, vi)
             for c, d in _parts(theory, vi))
    return sum(1 + max(1, math.ceil(span / step - 1e-6)) for span in spans if span > 1e-6)


def _arrays(reference, curves, columns, support, factor, vi, shift):
    pairs = [((reference.energy, observed), (curves.energy, calculated))
             for observed, calculated in zip(reference.intensity.T, columns)]
    grids = [_measured(*observed) for observed, _ in pairs]
    result = core.r_factor(pairs, factor, vi, shift)
    fixed = (result.shift, result.shift, shift[2])
    parts = []
    for (h, k), pair, mask, grid in zip(reference.beams, pairs, support, grids):
        single = result if len(pairs) == 1 else core.r_factor([pair], factor, vi, fixed)
        count = _points(grid, curves.energy[mask], vi, result.shift, shift[2])
        parts.append((f"({h:g},{k:g})", single.value, count, 1.0, single.range))
    return result, parts, grids


def _files(reference, curves, lines, factor, vi, shift):
    with tempfile.TemporaryDirectory(prefix="cleed-") as folder:
        work = Path(folder)
        options = ["-v", str(vi), "-s", ",".join(map(str, shift)), "-w", str(work / "iv")]
        try:
            result = r_factor(reference, curves, kind=factor, options=options)
        except CleedError as error:
            if "data points in file" in str(error):
                warnings.warn("fewer than two measured points for a beam", CleedWarning, stacklevel=4)
            raise
        parts = []
        for i, (_, name, weight) in enumerate(lines, 1):
            if weight == 0:
                continue
            path = work / f"iv.{i:02d}e"
            if not path.exists():
                warnings.warn(f"no compared points for beam {name}", CleedWarning, stacklevel=4)
                raise CleedError(f"no compared points for beam {name}")
            text = path.read_text("latin-1").splitlines()
            match = re.match(rf"# indiv\. {factor.capitalize()} = (\S+)", text[1]) if len(text) > 1 else None
            if not match:
                raise CleedError(f"missing {factor} for beam {name}")
            points, span, previous = 0, 0.0, None
            for line in text:
                if line.startswith("#"):
                    continue
                if not line.strip():
                    previous = None
                    continue
                energy = float(line.split()[0])
                if previous is not None:
                    span += energy - previous
                points += 1
                previous = energy
            parts.append((name, float(match[1]), points, weight, span))
        return result, parts


def compare(reference, curves, factor, vi, shift, coverage):
    """Return the native score, shift in eV, individual parts and unshifted data used for comparison."""
    if coverage is not None:
        energy, previous, short = coverage
        if len(curves.energy) != len(energy) or not np.allclose(curves.energy, energy, rtol=0, atol=1e-6):
            raise ValueError("theory energies changed between trials")
    if isinstance(reference, Curves):
        active = reference.beams
        columns = [_column(curves, beam) for beam in reference.beams]
    else:
        lines = _read_control(reference)
        active, columns = [], []
        for _, name, weight in lines:
            if weight:
                active.append(name)
                columns.append(_sum(curves, name))
    support = [_support(y) for y in columns]
    if coverage is not None:
        for beam, old, new in zip(active, previous, support):
            if not np.array_equal(old, new):
                energy = curves.energy[np.flatnonzero(old != new)[0]]
                raise ValueError(f"compared points changed for beam {beam} at {energy:g} eV. {_ANGLE_LIMIT}")
    if any(mask.sum() < 2 for mask in support):
        warnings.warn("fewer than two usable theory points for a beam", CleedWarning, stacklevel=3)
        raise CleedError("fewer than two usable theory points for a beam")
    if isinstance(reference, Curves):
        result, parts, grids = _arrays(reference, curves, columns, support, factor, vi, shift)
    else:
        result, parts = _files(reference, curves, lines, factor, vi, shift)
        if coverage is None:
            grids = (_measured(*_read_experiment(path)) for path, _, weight in lines if weight)
    if coverage is None:
        short = any(curves.energy[0] > grid[0] + 1e-6 or curves.energy[-1] < grid[-1] - 1e-6 for grid in grids)
    if short:
        warnings.warn("theory covers a shorter energy range than the reference", CleedWarning, stacklevel=3)
    norm = sum(weight * span for _, _, _, weight, span in parts)
    if not 0 < norm < math.inf:
        raise CleedError("no usable comparison")
    beams = tuple(Beam(name, value, count, weight, value * (span * weight / norm))
                  for name, value, count, weight, span in parts)
    return result.value, result.shift, beams, coverage or (curves.energy.copy(), support, short)
