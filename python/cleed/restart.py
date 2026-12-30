"""Check the inputs of a saved csearch simplex without starting a calculation."""

import argparse
import json
import os
import re
import sys
from hashlib import sha256
from itertools import takewhile
from pathlib import Path

import numpy as np

from .files import InputFile
from .mixtures import _KEYS, _NUMBER
from .programs import environment_for, find_program
from .slabs import _lateral, _reduced, _vector

_DECIMAL = re.compile(r"\s*(?![-+]?0[xX])" + _NUMBER, re.ASCII)
_SCHEMA = "cleed.restart/1"


def _digest(text):
    return sha256(text.encode("latin-1")).hexdigest()


def _vertices(path):
    # Like sr_rdver, stop at the last coordinate of the last vertex, before the clock.
    lines = iter(path.read_text("latin-1").split("\n"))
    header = next((line for line in lines if not line.startswith("#")), "")
    match = re.match(r"\s*([+-]?\d+)\s+([+-]?\d+)(?![\d_])", header, re.ASCII)
    invalid = ValueError(f"incomplete or invalid vertices in {path}")
    if len(header) >= 255 or not match or int(match[1]) < 1 or int(match[2]) != int(match[1]) + 1:
        raise invalid
    size = int(match[1])
    data = [f"{size} {size + 1}"]
    for line in lines:
        if len(line) >= 255 + 32 * size:  # sr_rdver_read_vertices needs room for the newline and terminator
            raise invalid
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        end = 0
        for _ in range(size + 1):
            field = _DECIMAL.match(line, end)
            if not field or line.startswith("_", field.end()) or not np.isfinite(float(field[0])):
                raise invalid
            end = field.end()
        data.append(line if not line[end:].strip() else line[:end])
        if len(data) == size + 2:
            return size, {"saved vertices": _digest("\n".join(data))}
    raise invalid


def _parameters(surface, bulk):
    """Count geometric and angle parameters as in sr_rdinp and sr_ckrot."""
    def number(key, maximum=1):
        text = surface[key] if key in surface else "0"
        field = re.match(r"[+-]?[0-9]+(?=\s|$)", text if maximum != 1 else text or "1")
        if not field or not 0 <= int(field[0]) <= maximum:
            raise ValueError(f"expected 0 to {maximum} for {key}")
        return int(field[0])

    count, manual = 2 * number("sa"), number("spn", 1000)
    if manual:
        return count + manual
    atoms, free = surface.atoms, 1 if number("sz") else 3
    n = number("sr", 6) if "sr" in surface else 1
    if n == 1:
        return count + free * len(atoms)
    both = InputFile(str(bulk) + str(surface))
    if "b1" in both:
        cell = np.array([_vector(both, key, 2) for key in ("b1", "b2")])
    else:
        matrix = [_vector(both, key, 2) if key in both else row for key, row in zip(("m1", "m2"), np.eye(2))]
        cell = matrix @ np.array([_vector(both, key, 2) for key in ("a1", "a2")])
    if n not in (2, 3, 4, 6) or not 0.001 < abs(np.linalg.det(cell)) < np.inf:
        raise ValueError("cannot count moves for this rotation and lattice")
    lattice = _reduced(cell)
    axis = surface["sr"].split(maxsplit=1)
    origin = _vector(InputFile("axis: " + axis[1]), "axis", 2) if len(axis) == 2 else 0
    xy = np.array([(a.x, a.y) for a in atoms]) - origin
    angles = 2 * np.pi * np.arange(1, n) / n
    c, s = np.cos(angles), np.sin(angles)
    rotated = lattice @ [[c[0], s[0]], [-s[0], c[0]]]
    limit = np.maximum(0.03, 0.01 * np.linalg.norm(lattice, axis=1)) + 1e-9
    if (np.linalg.norm(_lateral(rotated, lattice), axis=1) > limit).any():
        raise ValueError(f"the lattice has no rotation axis of order {n}")

    def groups(points):
        sets = []
        for i, (x, y) in enumerate(points):
            rotated = np.column_stack((c * x - s * y, s * x + c * y))
            distance = np.linalg.norm(_lateral(rotated[:, None] - xy, lattice), axis=2)
            same = [a.name == atoms[i].name and abs(a.z - atoms[i].z) < 0.001 for a in atoms]
            hits = (distance <= 0.03 + 1e-9) & same
            sets.append(set(hits.argmax(axis=1)) if (hits.sum(axis=1) == 1).all() else set())
        return [g if all(sets[j] and sets[j] <= g | {i} for j in g) else set() for i, g in enumerate(sets)]

    # sr_ckrot prefers images nearest the axis if any group fails as written.
    direct, seen = groups(xy), set()
    preferred = direct if all(direct) else groups(_lateral(xy, lattice))
    for i, group in enumerate(preferred):
        if i in seen:
            continue
        group = group if group and not group & seen else direct[i]
        if not group or group & seen:
            raise ValueError("cannot count moves for this rotation (sr)")
        count += 1 if i in group else free
        seen.update(group | {i})
    return count


def _structures(surface, bulk, inputs):
    # Number names by first use to keep the association with each atom and rm line after a move.
    names, tables = {}, {}
    angles, fit, comments = "angles of incidence", "R factor and shift range", "comments and title"
    roles = {"sa": angles, "it": angles, "ip": angles, "rft": fit, "rfr": fit, "c": comments}
    for file, suffix, atom, role in ((surface, ".inp", "po", "surface atoms and ordered moves"),
                                     (bulk, ".bul", "pb", "bulk structure")):
        if atom not in file or not file.atoms:
            raise ValueError(f"no {atom}: atoms in {suffix}")
        groups = {role: [], angles: [], fit: [], comments: [], "line order": []}
        for line in str(file).split("\n"):
            key = line.partition(":")[0].lstrip(" \t").lower()
            group = comments if key.startswith("#") else roles.get(key, role)
            if key in (atom, "rm") and ":" in line:
                prefix, site, tail = re.fullmatch(r"([^:]+:[ \t]*)([^ \t]*)(.*)", line).groups()
                parts = re.split(r"(\*[\d.]+(?:[eE][+-]?\d+)?(?:\+|$))", site)
                for i, name in enumerate(parts[::2]):
                    if name and (len(parts) == 1 or name != "vacancy"):
                        number = names.setdefault(name, len(names) + 1)
                        parts[2 * i] = f"{number}/{Path(name).name}"
                        if key == atom:
                            tables[os.fsdecode(name.encode("latin-1"))] = number
                line = prefix + "".join(parts) + tail
            groups[group].append(line)
            groups["line order"].append(group)
        for group, lines in groups.items():
            inputs[f"{group} ({suffix})"] = _digest("\n".join(lines))
    phase = os.environ.get("CLEED_PHASE")
    for name, number in tables.items():
        if not phase and not name.startswith("/"):
            phase = environment_for("csearch", find_program("csearch"), find_program).get("CLEED_PHASE")
            if not phase:
                raise ValueError("set CLEED_PHASE for this search")
        path = Path(name) if name.startswith("/") else Path(phase) / (name + ".phs")
        inputs[f"phase file {number} ({path.name})"] = _digest(path.read_text("latin-1"))


def _target(path, inputs):
    lines = path.read_text("latin-1").split("\n")
    rows = [(i, line) for i, line in enumerate(lines) if line.strip() and not line.startswith("#")]
    if not rows:
        raise ValueError(f"no measured curves in {path}")
    for count, (index, line) in enumerate(rows, 1):
        fields = list(takewhile(lambda m: not m[4], _KEYS.finditer(line)))
        files = [m for m in fields if m[1]]
        if len(files) != 1 or not any(m[2] for m in fields):
            raise ValueError(f"expected one ef= and a ti= in {path}, line {index + 1}")
        match = files[0]
        curve = Path(os.fsdecode(match[1].encode("latin-1")))
        inputs[f"measured curve {count} ({curve.name})"] = _digest(curve.read_text("latin-1"))
        lines[index] = line[:match.start(1)] + Path(match[1]).name + line[match.end(1):]
    inputs["beam selection and weights (.ctr)"] = _digest("\n".join(lines))


def main(arguments: list[str]) -> int:
    """Save or check a vertex record. Exit codes are dimensionless."""
    parser = argparse.ArgumentParser(prog="cleed restart", description=__doc__, allow_abbrev=False)
    parser.add_argument("input", help=".inp file in the current search folder")
    parser.add_argument("-v", type=Path, metavar="FILE", help="saved vertices (default: PROJECT.ver)")
    parser.add_argument("--save", action="store_true", help="make a new record before changing any inputs")
    options = parser.parse_args(arguments)
    if re.search(r"[/\\]", options.input) or not Path(options.input).is_file():
        raise ValueError("Go to the folder of the search first.")
    project = options.input.partition(".")[0]
    vertices = options.v or Path(project + ".ver")
    record = Path(f"{vertices}.json")
    if not options.save and vertices.is_file() and not os.path.lexists(record):
        print(f"{vertices} is unverified (no restart record)", file=sys.stderr)
        return 3
    size, inputs = _vertices(vertices)
    surface, bulk = InputFile.read(options.input), InputFile.read(project + ".bul")
    _structures(surface, bulk, inputs)
    _target(Path(project + ".ctr"), inputs)
    if not options.save:
        try:
            data = json.loads(record.read_text("utf-8"))
            saved = data["inputs"] if data["schema"] == _SCHEMA else None
        except (ValueError, TypeError, KeyError, RecursionError):
            saved = None
        if not isinstance(saved, dict) or not all(isinstance(v, str) for v in saved.values()):
            raise ValueError(f"damaged or unsupported restart record {record}")
        changed = [key for key in sorted(inputs.keys() | saved.keys()) if inputs.get(key) != saved.get(key)]
        if changed:
            print(f"Do not restart from {vertices}. Changed:", *changed, sep="\n  ", file=sys.stderr)
            return 1
    expected = _parameters(surface, bulk)
    if size != expected:
        raise ValueError(f"{vertices} has {size} parameters, expected {expected} for this input")
    if options.save:
        with record.open("x", encoding="utf-8") as stream:
            json.dump({"schema": _SCHEMA, "inputs": inputs}, stream, indent=2)
    print(f"Written: {record}" if options.save else f"{vertices} belongs to this input")
    return 0
