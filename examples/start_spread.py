"""Which coordinates still differ between the starts of one saved fit? See doc/start_spread.rst."""

import argparse
import json
from pathlib import Path

import numpy as np
from cleed import InputFile, errors, fitting

def _check(ok, message):
    if not ok:
        raise ValueError(message)

def _images(r, values, atoms, operations):
    xyz = np.array([[a.x, a.y, a.z] for a in atoms])
    moves = {p["name"]: (fitting.Parameter(**p), v) for p, v in zip(r["parameters"], values)}
    _check(len(moves) == len(r["parameters"]) == len(values), "check parameters and values")
    for p, value in moves.values():
        _check(p.fixed or p.name not in r["free"], f"fix solver parameter {p.name}")
        _check(p.bounds[0] <= value <= p.bounds[1] and (not p.fixed or value == p.value), f"invalid {p.name}")
    _check(atoms and moves.keys() - set(r["free"]) == {g["parameter"] for g in r["groups"]}, "check atoms and groups")
    for group in r["groups"]:
        p, value = moves[group["parameter"]]
        _check(p.unit == "angstrom", f"use angstrom for {p.name}")
        for i, axis, weight in group["terms"]:
            xyz[i, ("x", "y", "z").index(axis)] += weight * (value - p.value)
    yield np.asarray_chkfinite(xyz)
    for matrix, shift, order in operations:
        m, t = np.array(matrix, float), np.asarray(shift, float)
        _check(m.shape == (2, 2) and np.allclose(m.T @ m, np.eye(2), atol=1e-10, rtol=0), "need orthogonal xy matrix")
        _check(t.shape == (2,) and np.isfinite(t).all(), "need finite xy shift")
        _check(all(type(i) is int for i in order) and sorted(order) == list(range(len(atoms))), "invalid order")
        _check([atoms[i].name for i in order] == [a.name for a in atoms], "order must permute like atoms")
        image = xyz[list(order)]
        image[:, :2] = image[:, :2] @ m.T + t
        yield image

def spread(file, span, operations=()):
    """Compare positions in Å. Give the summed beam overlap in eV."""
    _check(type(span) in (int, float) and 0 < span < np.inf, "need a positive finite span in eV")
    r = json.loads(Path(file).read_text(encoding="utf-8"))
    _check(r["schema"] == "cleed.fit/2" and r["factor"] == "rp" and 0 < r["vi"] < np.inf, "need cleed.fit/2, rp, vi")
    _check(r["ends"] and len(r["ends"]) == len(r["driver"]["starts"]), "check starts and ends")
    _check(r["reference"] and r["points"] == sum(b["points"] for b in r["beams"]), "check reference and beams")
    atoms, rows, operations = InputFile(r["surface"]).atoms, [], tuple(operations)
    for i, e in enumerate(r["ends"], 1):
        if e["reason"] in ("tolerance", "fixed"):
            _check(e["calls"] > 0 and 0 <= e["total"] <= 2 and e["points"] == r["points"] > 0, f"check R/points #{i}")
            rows.append((e["total"], i, list(_images(r, e["values"], atoms, operations))))
        else:
            print(f"#{i}", e["reason"])
    print("Solver", r["solver"], "|", "Supplied alignment" if operations else "No alignment", end=" | ")
    if len(rows) < 2:
        return print("insufficient")
    (score, name, images), *others = sorted(rows)  # the earlier start if two R are equal
    best = images[0]
    limit = score + errors.variance(score, r["vi"], span)
    print(f"Best #{name} R={score:.4g}, limit={limit:.4g} (vi={r['vi']:g} eV, span={span:g} eV)")
    inside = []
    for total, start, choices in others:
        print("inside" if total <= limit else "outside", f"#{start} R={total:.4g}")
        if total <= limit:
            inside.append((abs(min(choices, key=lambda xyz: np.sum((xyz - best) ** 2)) - best), start))
    if not inside:
        return print("insufficient inside the limit")
    large = np.maximum.reduce([row[0] for row in inside]).round(13) >= 0.02
    if large.any():
        print("Atom        Axis   Largest difference (Å)   Start")
    for i, j in zip(*large.nonzero()):
        diff, start = max(inside, key=lambda row: row[0][i, j])
        print(f"{i} {atoms[i].name:<9} {'xyz'[j]}      {diff[i, j]:<24.3g} #{start}")
    print(f"The difference is below 0.02 Å in {best.size - large.sum()} of {best.size} coordinates.")
    for start in sorted([name, *(row[1] for row in inside)]):
        for p, value in zip(r["parameters"], r["ends"][start - 1]["values"]):
            if not p["fixed"] and value in p["bounds"]:
                print(f"#{start}: {p['name']} is at its limit {value:g} {p['unit']}")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Compare fitted coordinates across starts.")
    parser.add_argument("--span", type=float, required=True, help="sum of beam overlaps in eV")
    parser.add_argument("file")
    try:
        spread(**vars(parser.parse_args()))
    except (IndexError, KeyError, TypeError, OSError, ValueError) as error:
        parser.error(str(error))
