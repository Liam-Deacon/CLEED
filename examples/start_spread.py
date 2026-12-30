import argparse
import json
from pathlib import Path

import numpy as np

from cleed import InputFile, errors, fitting


def _check(ok, message):
    if not ok:
        raise ValueError(message)


def _images(r, values, atoms, operations):
    pars = [fitting.Parameter(**p) for p in r["parameters"]]
    moves = {p.name: (p, v) for p, v in zip(pars, values)}
    _check(atoms and pars and r.get("free") == [] and all(p.unit == "angstrom" for p in pars), "use angstrom groups")
    _check(len(moves) == len(pars) == len(values), "inconsistent parameters or values")
    _check(set(moves) == {g["parameter"] for g in r["groups"] if g["terms"]}, "inconsistent groups")
    xyz = np.array([[a.x, a.y, a.z] for a in atoms])
    bound = np.zeros_like(xyz, dtype=bool)
    for group in r["groups"]:
        p, value = moves[group["parameter"]]
        _check(p.bounds[0] <= value <= p.bounds[1] and (not p.fixed or value == p.value), f"invalid {p.name}")
        for i, axis, weight in group["terms"]:
            _check(type(i) is int and 0 <= i < len(atoms) and axis in ("x", "y", "z"), "invalid atom or axis")
            j = "xyz".index(axis)
            xyz[i, j] += weight * (value - p.value)
            bound[i, j] |= bool(weight and value in p.bounds)
    yield np.asarray_chkfinite(xyz), bound
    for matrix, shift, order in operations:
        m, t = np.asarray(matrix, float), np.asarray(shift, float)
        _check(t.shape == (2,) and np.isfinite(t).all(), "need finite xy shift")
        _check(m.shape == (2, 2) and np.allclose(m.T @ m, np.eye(2), atol=1e-10, rtol=0), "need orthogonal xy matrix")
        _check(all(type(i) is int for i in order) and sorted(order) == list(range(len(atoms))), "invalid order")
        _check([atoms[i].name for i in order] == [a.name for a in atoms], "order must permute like atoms")
        image, flags = xyz[list(order)], bound[list(order)]
        image[:, :2] = image[:, :2] @ m.T + t
        flags[:, :2] = flags[:, :2] @ (m.T != 0)
        yield image, flags


def spread(files, span, operations=()):
    """Show differences in Å within one Pendry rise. Give the summed beam overlap span in eV."""
    _check(type(span) in (int, float) and 0 < span < np.inf, "need a positive finite span in eV")
    common, rows, operations = {}, [], tuple(operations)
    for path in sorted(set(map(Path, [files] if isinstance(files, (str, Path)) else files))):
        r = json.loads(path.read_text(encoding="utf-8"))
        json.dumps(r, allow_nan=False)  # Reject nonfinite numbers even in the reference curves.
        _check(r.get("schema") == "cleed.fit/2" and r.get("factor") == "rp", "need cleed.fit/2 with factor rp")
        _check(r.get("ends") and len(r["ends"]) == len((r.get("driver") or {}).get("starts", [])), "check starts/ends")
        beams = [(b["beam"], b["weight"], b["points"]) for b in r.get("beams", [])]
        _check(beams and all(w > 0 and n >= 2 for _, w, n in beams), "invalid beams")
        _check(r.get("reference") and r.get("solver") and (r.get("vi") or 0) > 0, "check reference, solver and vi")
        setup = {k: r.get(k) for k in "reference solver inputs vi shift surface groups parameters".split()}
        setup["beams.name"], setup["beams.weight"], setup["beams.points"] = zip(*beams)
        for k, v in dict(setup, build=r.get("core_sha256") or r.get("crfac_sha256")).items():
            _check(v is not None and v == common.setdefault(k, v), f"{path}: missing or different {k}")
        atoms = InputFile(r["surface"]).atoms
        for i, end in enumerate(r["ends"], 1):
            start, reason = f"{path}#{i}", str(end.get("reason"))
            if reason in ("budget", "interrupted", "early") or ": " in reason:
                print(start, reason)
                continue
            _check(reason in ("tolerance", "fixed") and end.get("calls", 0) > 0, f"{start}: unknown completion")
            _check(type(end.get("total")) in (int, float) and 0 <= end["total"] <= 2, f"{start}: invalid R")
            _check(end.get("points") == r.get("points") == sum(b[2] for b in beams), f"{start}: different point count")
            rows.append((end["total"], start, tuple(_images(r, end.get("values") or [], atoms, operations))))
    print("Solver", common.get("solver", "-"), "|", "Supplied alignment" if operations else "No alignment", end=" | ")
    if len(rows) < 2:
        return print("insufficient")
    (score, name, images), *others = sorted(rows)
    best, base = images[0]
    limit = score + errors.variance(score, common["vi"], span)
    print(f"Best {name} R={score}, limit={limit:.12g} (vi={common['vi']:g} eV, span={span:g} eV)")
    inside = []
    for total, start, choices in others:
        print("inside" if total <= limit else "outside", start, f"R={total}")
        if total <= limit:
            xyz, flags = min(choices, key=lambda row: np.sum((row[0] - best) ** 2))
            inside.append((abs(xyz - best), start, flags))
    if not inside:
        return print("insufficient inside the limit")
    print("Atom        Axis   Largest difference (Å)   Start           At a bound")
    large = np.maximum.reduce([row[0] for row in inside]).round(13) >= 0.02  # Match .12g at the cutoff.
    for i, j in zip(*large.nonzero()):
        diff, start, flags = max(inside, key=lambda row: row[0][i, j])
        at = " and ".join(label for label, hit in (("best", base[i, j]), ("start", flags[i, j])) if hit)
        print(f"{i} {atoms[i].name:<9} {'xyz'[j]}      {diff[i, j]:<24.12g} {start:<15} {at or 'neither'}")
    print(f"The difference is below 0.02 Å in {best.size - large.sum()} of {best.size} coordinates.")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Compare fitted coordinates across starts.")
    parser.add_argument("--span", type=float, required=True, help="sum of beam overlaps in eV")
    parser.add_argument("files", nargs="+")
    try:
        spread(**vars(parser.parse_args()))
    except (KeyError, TypeError, OSError, ValueError) as error:
        parser.error(str(error))
