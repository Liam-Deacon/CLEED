"""Check the inputs of a saved csearch simplex without starting a calculation."""

import argparse
import json
import os
import re
import sys
from hashlib import sha256
from itertools import takewhile
from math import isfinite
from pathlib import Path

from .mixtures import _KEYS, _NUMBER

_DECIMAL = re.compile(r"\s*(?![-+]?0[xX])" + _NUMBER, re.ASCII)
_SCHEMA = "cleed.restart/1"


def _read(path):
    # Only CRLF is a line ending equivalent to LF. A lone CR can change a phase row.
    return path.read_bytes().replace(b"\r\n", b"\n")


def _digest(lines):
    return sha256("\n".join(lines).encode("latin-1")).hexdigest()


def _vertices(path):
    # Hash complete vertex rows, excluding the clock after the last one.
    lines = iter(_read(path).decode("latin-1").split("\n"))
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
            if not field or line.startswith("_", field.end()) or not isfinite(float(field[0])):
                raise invalid
            end = field.end()
        data.append(line)
        if len(data) == size + 2:
            return _digest(data)
    raise invalid


def _structures(surface, bulk, inputs):
    phase = os.environ.get("CLEED_PHASE")
    if not phase:
        raise ValueError("set CLEED_PHASE for this search")
    # Number names by first use to keep the association with each atom and rm line after a move.
    names, tables = {}, {}
    angles, fit, comments = "angles of incidence", "R factor and shift range", "comments and title"
    roles = {"sa": angles, "it": angles, "ip": angles, "rft": fit, "rfr": fit, "c": comments}
    # csearch also accepts one .bul file containing both sets of atoms.
    lines_by_path = {path: _read(path).decode("latin-1").split("\n") for path in {surface, bulk}}
    for path, suffix, atom, role in ((surface, ".inp", "po", "surface atoms and ordered moves"),
                                     (bulk, ".bul", "pb", "bulk structure")):
        found = False
        groups = {role: [], angles: [], fit: [], comments: [], "line order": []}
        for line in lines_by_path[path]:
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
                            found = True
                            tables[os.fsdecode(name.encode("latin-1"))] = number
                line = prefix + "".join(parts) + tail
            groups[group].append(line)
            groups["line order"].append(group)
        if not found:
            raise ValueError(f"no {atom}: atoms in {path}")
        for group, lines in groups.items():
            inputs[f"{group} ({suffix})"] = _digest(lines)
    for name, number in tables.items():
        path = Path(name) if name.startswith("/") else Path(phase) / (name + ".phs")
        inputs[f"phase file {number} ({path.name})"] = sha256(_read(path)).hexdigest()


def _target(path, inputs):
    lines = _read(path).decode("latin-1").split("\n")
    rows = [(i, line) for i, line in enumerate(lines) if line.strip() and not line.startswith("#")]
    if not rows:
        raise ValueError(f"no measured curves in {path}")
    curves = {}
    for count, (index, line) in enumerate(rows, 1):
        fields = list(takewhile(lambda m: not m[4], _KEYS.finditer(line)))
        files = [m for m in fields if m[1]]
        if len(files) != 1 or not any(m[2] for m in fields):
            raise ValueError(f"expected one ef= and a ti= in {path}, line {index + 1}")
        match = files[0]
        if line[match.start():match.start(1)].strip(" ") != "ef=":  # crfac takes a tab as part of the name
            raise ValueError(f"only spaces may stand between ef= and the file name in {path}, line {index + 1}")
        curve = Path(os.fsdecode(match[1].encode("latin-1")))
        if curve not in curves:
            curves[curve] = sha256(_read(curve)).hexdigest()
        inputs[f"measured curve {count} ({curve.name})"] = curves[curve]
        lines[index] = line[:match.start(1)] + Path(match[1]).name + line[match.end(1):]
    inputs["beam selection and weights (.ctr)"] = _digest(lines)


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
    inputs = {"saved vertices": _vertices(vertices)}
    _structures(Path(options.input), Path(project + ".bul"), inputs)
    _target(Path(project + ".ctr"), inputs)
    if options.save:
        with record.open("x", encoding="utf-8") as stream:
            json.dump({"schema": _SCHEMA, "inputs": inputs}, stream, indent=2)
    else:
        try:
            data = json.loads(record.read_bytes().decode("utf-8"))
            saved = data["inputs"] if data["schema"] == _SCHEMA else None
        except (ValueError, TypeError, KeyError, RecursionError):
            saved = None
        if not isinstance(saved, dict) or not all(isinstance(v, str) for v in saved.values()):
            raise ValueError(f"damaged or unsupported restart record {record}")
        changed = [key for key in sorted(inputs.keys() | saved.keys()) if inputs.get(key) != saved.get(key)]
        if changed:
            print(f"Do not restart from {vertices}. Changed:", *changed, sep="\n  ", file=sys.stderr)
            return 1
    print(f"Written: {record}" if options.save else f"{vertices} belongs to this input")
    return 0
