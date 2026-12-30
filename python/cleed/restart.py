"""Check the inputs of a saved csearch simplex without starting a calculation."""

from __future__ import annotations

import argparse
import json
import math
import os
import re
import sys
from hashlib import sha256
from pathlib import Path

from .mixtures import _KEYS


def _digest(text: str) -> str:
    return sha256(text.encode("latin-1")).hexdigest()


def _vertices(path: Path) -> str:
    # sr_write_vertex_file appends the local date and time after the last vertex.
    lines = iter(path.read_text("latin-1").split("\n"))
    try:
        header = next(line for line in lines if not line.startswith("#"))
        size, count = map(int, header.split()[:2])
        if size < 1 or count != size + 1:
            raise ValueError
        data = [f"{size} {count}"]
        for line in lines:
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            fields = line.split()
            if len(fields) != count or not all(math.isfinite(float(field)) for field in fields):
                raise ValueError
            data.append(line)
            if len(data) == count + 1:
                return _digest("\n".join(data))
    except (StopIteration, ValueError):
        pass
    raise ValueError(f"incomplete or invalid vertices in {path}")


def _filename(text: str) -> Path:
    # Latin-1 preserves each byte of the file. POSIX uses those bytes for filenames.
    return Path(os.fsdecode(text.encode("latin-1")) if os.name == "posix" else text)


def _site(text, atom, element):
    if "*" not in text:
        return element(text, atom)
    parts = []
    # A plus sign in an exponent is part of the concentration.
    while text:
        part = re.match(r"([^*]+)\*([\d.]+(?:[eE][+-]?\d+)?)(?:\+|$)", text)
        if not part or text.endswith("+"):
            raise ValueError(f"cannot read mixed site {text}")
        name = "vacancy" if part[1] == "vacancy" else element(part[1], atom)
        parts.append(f"{name}*{part[2]}")
        text = text[part.end():]
    return "+".join(parts)


def _structures(surface: Path, bulk: Path, phase: Path | None, inputs: dict) -> None:
    # Keep the association of each phase table with its atoms and rm lines,
    # even when two directories contain different files with the same name.
    names = {}
    tables = set()

    def element(name, atom):
        number = names.setdefault(name, len(names) + 1)
        if atom and name not in tables:
            if name.startswith("/"):
                path = _filename(name)
            elif phase is None:
                raise ValueError(f"give --phase or set CLEED_PHASE for {name}.phs")
            else:
                path = phase / _filename(name + ".phs")
            tables.add(name)
            inputs[f"phase file {number} ({path.name})"] = _digest(path.read_text("latin-1"))
        return f"{number}/{Path(name).name}"

    for path, role, atom in ((surface, "surface atoms and ordered moves", "po"), (bulk, "bulk structure", "pb")):
        groups = {role: [], "angles of incidence": [], "R factor and shift range": [], "comments and title": []}
        order = []
        for line in path.read_text("latin-1").split("\n"):
            key = line.partition(":")[0].lstrip(" \t").lower()
            group = role
            if key == "c" or key.startswith("#"):
                group = "comments and title"
            elif key in ("sa", "it", "ip"):
                group = "angles of incidence"
            elif key in ("rft", "rfr"):
                group = "R factor and shift range"
            elif key in (atom, "rm"):
                match = re.match(r"[^:]+:[ \t]*([^ \t]+)", line)
                if not match:
                    raise ValueError(f"missing atom name in {path}: {line}")
                line = line[:match.start(1)] + _site(match[1], key == atom, element) + line[match.end():]
            groups[group].append(line)
            order.append(group)
        if not any(line.lstrip(" \t").lower().startswith(atom + ":") for line in groups[role]):
            raise ValueError(f"no {atom}: atoms in {path}")
        for group, lines in groups.items():
            inputs[f"{group} ({path.suffix})"] = _digest("\n".join(lines))
        inputs[f"line order ({path.suffix})"] = _digest("\n".join(order))


def _target(path: Path, inputs: dict) -> None:
    # Use the fit control grammar. Associate each ef= with its own beam and weight.
    lines = path.read_text("latin-1").split("\n")
    count = 0
    for index, line in enumerate(lines):
        if not line.strip() or line.startswith("#"):
            continue
        files = []
        beams = None
        for match in _KEYS.finditer(line):
            if match[4]:
                break
            if match[1]:
                files.append(match)
            if match[2]:
                beams = match[2]
        if len(files) != 1 or not beams:
            raise ValueError(f"expected one ef= and a ti= in {path}, line {index + 1}")
        match = files[0]
        curve = path.parent / _filename(match[1])
        count += 1
        inputs[f"measured curve {count} ({curve.name})"] = _digest(curve.read_text("latin-1"))
        lines[index] = line[:match.start(1)] + Path(match[1]).name + line[match.end(1):]
    if not count:
        raise ValueError(f"no measured curves in {path}")
    inputs["beam selection and weights (.ctr)"] = _digest("\n".join(lines))


def _record(inputs: dict) -> str:
    checksum = sha256(json.dumps(inputs, sort_keys=True).encode("ascii")).hexdigest()
    return json.dumps({"schema": "cleed.restart/1", "inputs": inputs, "checksum": checksum}, indent=2, sort_keys=True)


def _read(path: Path) -> dict:
    try:
        text = path.read_text("utf-8")
        inputs = json.loads(text)["inputs"]
        # The writer has one spelling, so duplicate keys cannot hide damage.
        if (isinstance(inputs, dict) and all(isinstance(value, str) for value in inputs.values())
                and text.strip() == _record(inputs)):
            return inputs
    except (ValueError, TypeError, KeyError, RecursionError):
        pass
    raise ValueError(f"damaged or unsupported restart record {path}")


def main(arguments: list[str]) -> int:
    """Save or check a vertex record. Return 0 for success, 1 for refusal or 3 for no record (unitless)."""
    parser = argparse.ArgumentParser(
        prog="cleed restart", description=__doc__, allow_abbrev=False,
        epilog="Exit 0 for a match or a new record, 1 for a change or error, 3 for a missing record.",
    )
    parser.add_argument("input", type=Path, help=".inp file in the search folder")
    parser.add_argument("-v", type=Path, metavar="FILE", help="saved vertices (default: PROJECT.ver)")
    parser.add_argument("--phase", type=Path, default=os.environ.get("CLEED_PHASE") or None,
                        help="phase shift folder used for this search (default: CLEED_PHASE)")
    parser.add_argument("--save", action="store_true", help="make a new record before changing any inputs")
    options = parser.parse_args(arguments)
    surface = options.input
    project = surface.with_name(surface.name.split(".")[0])
    vertices = options.v or project.with_suffix(".ver")
    record = vertices.with_name(vertices.name + ".json")
    if not options.save:
        try:
            saved = _read(record)
        except FileNotFoundError:
            if record.is_symlink() or not vertices.is_file():
                raise ValueError(f"missing vertex file or broken record link for {vertices}") from None
            print(f"{vertices} is unverified (no restart record)", file=sys.stderr)
            return 3

    inputs = {"saved vertices": _vertices(vertices)}
    _structures(surface, project.with_suffix(".bul"), options.phase, inputs)
    _target(project.with_suffix(".ctr"), inputs)
    if options.save:
        with record.open("x", encoding="utf-8", newline="\n") as stream:
            print(_record(inputs), file=stream)
        print(f"Written: {record}")
        return 0

    changed = [key for key in sorted(inputs.keys() | saved.keys()) if inputs.get(key) != saved.get(key)]
    if changed:
        print(f"Do not restart from {vertices}. Changed:", *changed, sep="\n  ", file=sys.stderr)
        return 1
    print(f"{vertices} belongs to this input")
    return 0
