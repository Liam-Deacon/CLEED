"""Fit on complete groups of beams and compare the others at the fitted energy shift."""

from __future__ import annotations

import json
import math
from copy import deepcopy
from hashlib import sha256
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

    energy = None
    beams, columns = [], []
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
    # Alternate whole groups. Put a lone mixed group next to a lone pure group
    # so that they land on opposite sides, even for an odd number of groups.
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
    if seed is not None:
        if type(seed) is not int or seed < 0:
            raise ValueError("use a non-negative integer seed")
        held_out = _draw(groups, seed)
    test = sorted(tuple(map(float, b)) for b in held_out)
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


def _check_plan(plan, beams):
    if _plan(beams, plan["groups"], plan["held_out"], plan["seed"], plan["vi"]) != plan:
        raise ValueError("inconsistent beam split")


def _check_range(intervals, beam):
    span = sum(high - low for low, high in intervals)
    if not _MIN_EV <= span < math.inf:
        raise ValueError(f"beam {beam} needs at least {_MIN_EV:g} eV without gaps, got {span:g} eV")
    return span


def split(reference: Curves | PathType, *, groups=None, symmetry: Symmetry | None = None,
          held_out=None, seed: int | None = None, vi: float = 4.0) -> dict:
    """Return a JSON split of (h, k) groups. Use vi in eV to find gaps in the measured curves.

    Supply either all groups by hand or the result of find_symmetry. Choose the
    held-out beams explicitly or give an integer seed for a stratified half split.
    """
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
    indices = list(map(tuple, beams))
    return Curves(data.energy.copy(), indices, data.intensity[:, [data.beams.index(b) for b in indices]].copy())


def training(reference: Curves | PathType, plan: dict) -> Curves:
    """Return a separate reference for Objective, with only training beams and energies in eV."""
    data = _reference(reference)
    _check_plan(plan, data.beams)
    return _subset(data, plan["training"])


def _compare(observed, theory, vi, grid):
    pairs = [((observed.energy, y), (theory.energy, theory[b])) for b, y in zip(observed.beams, observed.intensity.T)]
    total = core.r_factor(pairs, vi=vi, shift=grid)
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
        if abs(_check_range(intervals, beam) - single.range) > 1e-8:
            raise ValueError(f"inconsistent energy range for beam {beam}")
        points = _points(measured, calculated, vi, total.shift, grid[2])
        rows.append(dict(beam=list(beam), r=single.value, points=points, range_ev=single.range, intervals_ev=intervals))
    rows.sort(key=lambda row: -row["r"])
    return dict(r=total.value, shift_ev=total.shift, points=sum(row["points"] for row in rows),
                range_ev=total.range, beams=rows)


def _samples(data):
    return dict(energy=data.energy.tolist(), beams=list(map(list, data.beams)), intensity=data.intensity.tolist())


def score(reference: Curves | PathType, theory: Curves, plan: dict, result: Result | dict) -> dict:
    """Check a training Result and predict withheld beams at its shift in eV. R is dimensionless.

    Supply the calculated curves of the fitted structure, including held-out beams,
    and either the fit result or the JSON record from its to_record method.
    The returned JSON object includes both tables, worst beam first.
    """
    data = _reference(reference)
    _check_plan(plan, data.beams)
    train = _subset(data, plan["training"])
    record = result.to_record() if isinstance(result, Result) else result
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
    fixed = (fitted["shift_ev"], fitted["shift_ev"], grid[2])
    test = _compare(_subset(data, plan["held_out"]), theory, vi, fixed)
    samples = _samples(_subset(data, sorted(data.beams)))
    digest = sha256(json.dumps(samples, allow_nan=False).encode()).hexdigest()
    return dict(schema="cleed.heldout/1", split=deepcopy(plan), reference_sha256=digest,
                shift_grid_ev=list(grid), training=fitted, held_out=test)


def _coverage(part, beams):
    rows = sorted(part["beams"], key=lambda row: row["beam"])
    if [row["beam"] for row in rows] != beams:
        raise ValueError("beam table does not match the split")
    for row in rows:
        span = _check_range(row["intervals_ev"], row["beam"])
        if (abs(span - row["range_ev"]) > 1e-8 or not 0 <= row["r"] <= 2
                or type(row["points"]) is not int or row["points"] < 2):
            raise ValueError("invalid beam score, range or point count")
    span = sum(row["range_ev"] for row in rows)
    mean = sum(row["r"] * row["range_ev"] for row in rows) / span
    if (not math.isclose(part["range_ev"], span, rel_tol=0, abs_tol=1e-8)
            or sum(row["points"] for row in rows) != part["points"]
            or not 0 <= part["r"] <= 2 or abs(part["r"] - mean) > 1e-12):
        raise ValueError("inconsistent total R, range or point count")
    return part["range_ev"], [(row["intervals_ev"], row["range_ev"], row["points"]) for row in rows]


def _settings(record):
    if record["schema"] != "cleed.heldout/1":
        raise ValueError("unknown held-out record")
    plan = record["split"]
    _check_plan(plan, list(map(tuple, plan["training"] + plan["held_out"])))
    grid = record["shift_grid_ev"]
    first, last, step = grid
    shift = record["training"]["shift_ev"]
    if (not all(map(math.isfinite, grid)) or step <= 0 or not first <= shift <= last + 1e-6 * step
            or shift != record["held_out"]["shift_ev"] or abs(math.remainder(shift - first, step)) > 1e-8):
        raise ValueError("invalid shift grid or held-out shift")
    return (plan, record["reference_sha256"], grid, _coverage(record["training"], plan["training"]),
            _coverage(record["held_out"], plan["held_out"]))


def rank(candidates: dict[str, dict], *, limit: float) -> dict:
    """Rank named score records by held-out Pendry R. The required absolute limit is dimensionless.

    Use the summed held-out range in eV. RR assumes independent peaks.
    Beams of one surface at one angle are not an independent experiment.
    """
    if not candidates or isinstance(limit, bool) or not 0 <= limit <= 2:
        raise ValueError("supply candidates and an absolute R limit from 0 to 2")
    rows, common = [], None
    first = next(iter(candidates.values()))
    for name, record in candidates.items():
        try:
            settings = _settings(record)
        except (KeyError, TypeError, IndexError, OverflowError) as error:
            raise ValueError(f"invalid score record for {name}") from error
        if common is not None and common != settings:
            raise ValueError("different splits, data, vi, shift grids or compared energy ranges")
        common = settings
        rows.append(dict(name=name, training_r=record["training"]["r"], held_out_r=record["held_out"]["r"],
                         shift_ev=record["training"]["shift_ev"]))
    rows.sort(key=lambda row: row["held_out_r"])
    best = rows[0]["held_out_r"]
    span = first["held_out"]["range_ev"]
    vi = first["split"]["vi"]
    pendry = best + variance(best, vi, span)
    inside = [row["name"] for row in rows if row["held_out_r"] <= min(limit, pendry)]
    return dict(outcome="none" if not inside else "one" if len(inside) == 1 else "several",
                inside=inside, limit=limit, pendry_limit=pendry, rr=variance(1.0, vi, span), range_ev=span, ranking=rows)
