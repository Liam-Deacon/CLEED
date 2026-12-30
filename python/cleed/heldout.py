"""Fit on complete groups of beams and compare the others at the fitted energy shift."""

from __future__ import annotations

import json
import math
import re
from collections.abc import Mapping
from copy import deepcopy
from decimal import Decimal
from hashlib import sha256
from numbers import Real
from pathlib import Path

import numpy as np

from . import core
from ._fit_curves import _measured, _parts, _points, _support, checked
from .errors import variance
from .files import _SAME_BEAM, Curves, PathType
from .fitting import Result
from .mixtures import _TERM, _read_control, _read_experiment
from .symmetry import Symmetry

_MIN_EV = 20.0


def _reference(source):
    if isinstance(source, Curves):
        return checked(source, theory=False)
    energy, beams, columns = None, [], []
    for path, name, weight in _read_control(Path(source)):
        term = _TERM.fullmatch(name)
        if not term or term[1] == "-" or term[2] or term[5] or weight != 1:
            raise ValueError("each control line needs one unscaled beam and unit weight")
        beams.append((float(term[3]), float(term[4])))
        grid, values = _read_experiment(path)
        if energy is not None and not np.array_equal(energy, grid):
            raise ValueError("the control curves need the same energy grid")
        energy = grid
        columns.append(values)
    return checked(Curves(energy, beams, np.column_stack(columns)), theory=False)


def _match(beam, available):
    distance = abs(np.asarray(available) - beam).sum(axis=1)
    if distance.min() > _SAME_BEAM:
        raise ValueError(f"missing beam {beam}")
    if np.count_nonzero(distance == distance.min()) > 1:
        raise ValueError(f"ambiguous beam {beam}")
    return available[distance.argmin()]


def _orders(group):
    return {all(abs(i - round(i)) <= 1e-6 for i in beam) for beam in group}


def _draw(groups, seed):
    # Alternate whole groups, putting a lone mixed group next to a lone pure group.
    rng = np.random.default_rng(seed)
    kinds = [{True, False}, {True}, {False}]
    strata = [[group for group in groups if _orders(group) == kind] for kind in kinds]
    ordered = []
    for pool in [strata[0], *sorted(strata[1:], key=len)]:
        ordered.extend(pool[i] for i in rng.permutation(len(pool)))
    return [beam for group in ordered[::2] for beam in group]


def _plan(beams, groups, held_out, seed, vi):
    if not 0 < vi < math.inf:
        raise ValueError("vi must be positive and finite in eV")
    groups = sorted(sorted(tuple(map(float, b)) for b in group) for group in groups)
    if any(not group for group in groups) or sorted(b for group in groups for b in group) != sorted(beams):
        raise ValueError("groups must cover every measured beam exactly once")
    if seed is not None and (type(seed) is not int or seed < 0):
        raise ValueError("use a non-negative integer seed")
    chosen = _draw(groups, seed) if held_out is None else held_out
    test = sorted(tuple(map(float, b)) for b in chosen)
    if len(set(test)) != len(test) or not set(test) <= set(beams):
        raise ValueError("unknown or duplicate held-out beam")
    selected = set(test)
    for group in groups:
        if selected.intersection(group) and not selected.issuperset(group):
            raise ValueError(f"cannot divide equivalent beams {group}")
    sides = [group[0] in selected for group in groups]
    if min(sides.count(True), sides.count(False)) < 2:
        raise ValueError("each part needs at least two whole groups of beams")
    for integer in (True, False):
        locations = [side for group, side in zip(groups, sides) if integer in _orders(group)]
        if len(locations) >= 2 and len(set(locations)) == 1:
            raise ValueError("put integer and fractional orders in both parts when possible")
    return dict(schema="cleed.split/1", seed=seed, vi=float(vi), groups=[[list(b) for b in g] for g in groups],
                training=[list(b) for b in sorted(set(beams) - selected)], held_out=list(map(list, test)))


def _check_plan(plan, beams=None):
    if beams is None:
        beams = {tuple(b) for g in plan["groups"] for b in g}
    if _plan(beams, plan["groups"], plan["held_out"], plan["seed"], plan["vi"]) != plan:
        raise ValueError("inconsistent beam split")


def _check_range(intervals, beam):
    if (any(not -math.inf < a < b < math.inf for a, b in intervals)
            or any(c < b for (_, b), (c, _) in zip(intervals, intervals[1:]))):
        raise ValueError(f"invalid energy interval for beam {beam}")
    span = sum(b - a for a, b in intervals)
    if not _MIN_EV <= span < math.inf:
        raise ValueError(f"beam {beam} needs at least {_MIN_EV:g} eV total excluding gaps, got {span:g} eV")
    return span


def split(reference: Curves | PathType, *, groups=None, symmetry: Symmetry | None = None,
          held_out=None, seed: int | None = None, vi: float = 4.0) -> dict:
    """Split whole (h, k) groups by hand or by seed. Use vi in eV to find gaps. Return a JSON object."""
    if (groups is None) == (symmetry is None) or (seed is None) == (held_out is None):
        raise ValueError("supply groups or symmetry, and either held_out or seed")
    data = _reference(reference)
    if symmetry is not None:
        groups = [[_match(b, data.beams) for b in group.beams] for group in symmetry.equivalent_beams(data.beams)]
    plan = _plan(data.beams, groups, held_out, seed, vi)
    for beam, observed in zip(data.beams, data.intensity.T):
        _check_range(_parts(_measured(data.energy, observed), vi), beam)
    return plan


def _subset(data, beams):
    indices, columns = list(map(tuple, beams)), list(map(tuple, data.beams))
    if any(columns.count(b) != 1 for b in indices):
        raise ValueError("missing or duplicate beam in Curves")
    values = np.asanyarray(data.intensity)[:, [columns.index(b) for b in indices]]
    return Curves(np.asanyarray(data.energy).copy(), indices, values)


def training(reference: Curves | PathType, plan: dict) -> Curves:
    """Select training columns of measured or calculated curves before validation. Energies are in eV."""
    _check_plan(plan)
    data = reference if isinstance(reference, Curves) else _reference(reference)
    return checked(_subset(data, plan["training"]), theory=False)


def _last(first, stop, step):
    # Include the same last trial as cr_find_best_shift, even if stop is between trials.
    return first + math.floor((stop - first) / step + 1e-6) * step


def _window(measured, energy, support, grid, vi):
    parts = _parts(support, vi) if len(support) > 1 else []
    if not parts:
        return np.zeros(len(energy), dtype=bool)
    first, last, step = grid[0], _last(*grid), grid[2]
    keep = (energy >= max(measured[0], parts[0][0] + last)) & (energy <= min(measured[-1], parts[-1][1] + first))
    if len(parts) > 1:
        shifts = first + step * np.arange(round((last - first) / step) + 1)
        for (_, a), (b, _) in zip(parts, parts[1:]):
            # Equal counts mean no shifted gap has a + shift < energy < b + shift.
            keep &= np.searchsorted(a + shifts, energy) == np.searchsorted(b + shifts, energy, side="right")
    return keep


def _compare(observed, theory, vi, grid, shift=None):
    pairs = []
    for beam, values in zip(observed.beams, observed.intensity.T):
        energy, y = observed.energy, theory[beam]
        if shift is not None:
            keep = _window(_measured(energy, values), energy, theory.energy[_support(y)], grid, vi)
            energy, values = energy[keep], values[keep]
            _check_range(_parts(energy, vi) if len(energy) > 1 else [], beam)
        pairs.append(((energy, values), (theory.energy, y)))
    total = core.r_factor(pairs, vi=vi, shift=grid if shift is None else (shift, shift, grid[2]))
    fixed = (total.shift, total.shift, grid[2])
    rows = []
    for beam, pair in zip(observed.beams, pairs):
        single = core.r_factor([pair], vi=vi, shift=fixed)
        measured = _measured(*pair[0])
        calculated = theory.energy[_support(pair[1][1])]
        intervals = []
        for a, b in _parts(measured, vi):
            for c, d in _parts(calculated, vi):
                low, high = max(a, c + total.shift), min(b, d + total.shift)
                if high - low > 1e-6:
                    intervals.append([float(low), float(high)])
        if shift is not None and intervals != [list(part) for part in _parts(measured, vi)]:
            raise ValueError(f"measured grid too sparse to preserve gaps in the fixed window for beam {beam}")
        if not math.isclose(_check_range(intervals, beam), single.range, rel_tol=0, abs_tol=1e-8):
            raise ValueError(f"inconsistent energy range for beam {beam}")
        points = _points(measured, calculated, vi, total.shift, grid[2])
        rows.append(dict(beam=list(beam), r=single.value, points=points, range_ev=single.range, intervals_ev=intervals))
    rows.sort(key=lambda row: -row["r"])
    return dict(r=total.value, shift_ev=total.shift, points=sum(row["points"] for row in rows),
                range_ev=total.range, beams=rows)


def _samples(data):
    return dict(energy=data.energy.tolist(), beams=list(map(list, data.beams)), intensity=data.intensity.tolist())


def score(reference: Curves | PathType, theory: Curves, plan: dict, result: Result | dict) -> dict:
    """Replay a fit result or its record. Score held-out beams at the fitted shift in eV, worst R first."""
    data = _reference(reference)
    _check_plan(plan, data.beams)
    train = _subset(data, plan["training"])
    record = result.to_record() if isinstance(result, Result) else result
    if not isinstance(record, dict) or record.get("schema") != "cleed.fit/2":
        raise ValueError("expected a cleed.fit/2 record")
    if record["factor"] != "rp" or record["vi"] != plan["vi"] or record["reference"] != _samples(train):
        raise ValueError("expected a Pendry fit to this training reference with the same vi")
    theory = checked(theory, theory=True)
    if len({_match(b, theory.beams) for b in data.beams}) != len(data.beams):
        raise ValueError("two measured beams match the same theory beam")

    grid, vi = record["shift"], plan["vi"]
    fitted = _compare(train, theory, vi, grid)
    ordered = sorted(fitted["beams"], key=lambda row: row["beam"])
    if (fitted["shift_ev"] != record["shift_ev"] or fitted["r"] != record["total"]
            or [(row["r"], row["points"]) for row in ordered] != [(b["value"], b["points"]) for b in record["beams"]]):
        raise ValueError("theory does not reproduce the training fit")
    test = _compare(_subset(data, plan["held_out"]), theory, vi, grid, fitted["shift_ev"])
    samples = _samples(_subset(data, sorted(data.beams)))
    digest = sha256(json.dumps(samples, allow_nan=False).encode()).hexdigest()
    return dict(schema="cleed.heldout/2", split=deepcopy(plan), reference_sha256=digest,
                shift_grid_ev=list(grid), training=fitted, held_out=test)


def _coverage(part, beams):
    rows = sorted(part["beams"], key=lambda row: row["beam"])
    if [row["beam"] for row in rows] != beams:
        raise ValueError("beam table does not match the split")
    for row in rows:
        span = _check_range(row["intervals_ev"], row["beam"])
        if (not math.isfinite(row["range_ev"]) or abs(span - row["range_ev"]) > 1e-8 or not 0 <= row["r"] <= 2
                or type(row["points"]) is not int or row["points"] < 2):
            raise ValueError("invalid beam score, range or point count")
    span = sum(row["range_ev"] for row in rows)
    mean = sum(row["r"] * row["range_ev"] for row in rows) / span
    if (not all(map(math.isfinite, (part["range_ev"], span, mean)))
            or not math.isclose(part["range_ev"], span, rel_tol=0, abs_tol=1e-8)
            or sum(row["points"] for row in rows) != part["points"]
            or not 0 <= part["r"] <= 2 or abs(part["r"] - mean) > 1e-12):
        raise ValueError("inconsistent total R, range or point count")
    return {tuple(row["beam"]): row["intervals_ev"] for row in rows}


def _settings(record):
    if record["schema"] != "cleed.heldout/2":
        raise ValueError("expected cleed.heldout/2 with fixed windows, score again from the fit and curves")
    plan, digest, grid = record["split"], record["reference_sha256"], record["shift_grid_ev"]
    _check_plan(plan)
    if not re.fullmatch("[a-fA-F0-9]{64}", digest):
        raise ValueError("invalid reference digest")
    first, last, step = grid  # Match check_options in cleed_rfactor.c.
    shift = record["training"]["shift_ev"]
    if (plan["vi"] > 1e3 or not -1e6 <= first <= last <= 1e6 or not 0 < step <= 1e3 or (last - first) / step > 1e6
            or not first <= shift <= last + 1e-6 * step or shift != record["held_out"]["shift_ev"]
            or abs(math.remainder(shift - first, step)) > 1e-8):
        raise ValueError("invalid vi, shift grid or held-out shift")
    _coverage(record["training"], plan["training"])
    return (dict(plan, seed=None), digest.lower(), grid), _coverage(record["held_out"], plan["held_out"])


def rank(candidates: Mapping[str, dict], *, limit: float, training_limit: float | None = None) -> dict:
    """Rank by dimensionless held-out Pendry R. The training limit defaults to the same absolute limit.

    A consistent record is no proof of its origin.
    """
    training_limit = limit if training_limit is None else training_limit
    try:
        rows, vi, span = _rows(candidates, limit, training_limit)
    except (ArithmeticError, AttributeError, LookupError, TypeError) as error:
        raise ValueError("invalid score record or ranking arguments") from error
    rows.sort(key=lambda row: row["held_out_r"])
    rr = variance(1., vi, span)
    pendry = next((row["held_out_r"] * (1 + rr) for row in rows if not row["reason"]), None)
    for row in rows:
        if not row["reason"] and row["held_out_r"] > pendry:
            row["reason"] = "Pendry limit"
    inside = [row["name"] for row in rows if not row["reason"]]
    return dict(outcome="none" if not inside else "one" if len(inside) == 1 else "several",
                inside=inside, limit=limit, training_limit=training_limit, pendry_limit=pendry,
                rr=rr, range_ev=span, ranking=rows)


def _rows(candidates, limit, training_limit):
    """Check the arguments and all records. Return the scores, vi and the held-out range, both in eV."""
    if not isinstance(candidates, Mapping) or not candidates or not all(isinstance(k, str) for k in candidates):
        raise ValueError("supply a nonempty mapping from candidate names to scores")
    if any(not isinstance(v, (Real, Decimal)) or isinstance(v, bool) or not 0 <= v <= 2 for v in (limit, training_limit)):
        raise ValueError("supply absolute R limits from 0 to 2")
    rows = []
    for name, record in candidates.items():
        settings, windows = _settings(record)
        if not rows:
            common, expected, span = settings, windows, record["held_out"]["range_ev"]
        if common != settings:
            raise ValueError("different splits, data, vi or shift grids")
        for beam, window in windows.items():
            other = expected[beam]
            if window != other:
                grid = record["shift_grid_ev"]
                low = min(window[0][0], other[0][0]) - _last(*grid)
                high = max(window[-1][1], other[-1][1]) - grid[0]
                raise ValueError(f"different windows for beam {beam}: {other} and {window} eV. "
                                 f"Check the beam opening and calculate from {low:g} to {high:g} eV.")
        train, test = record["training"]["r"], record["held_out"]["r"]
        reason = ", ".join(label for label, failed in (("training limit", train > training_limit),
                                                       ("held-out limit", test > limit)) if failed)
        rows.append(dict(name=name, training_r=train, held_out_r=test, shift_ev=record["training"]["shift_ev"],
                         reason=reason))
    return rows, common[0]["vi"], span
