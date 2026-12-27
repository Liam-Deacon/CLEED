"""``python -m cleed`` lists the programs, ``python -m cleed crfac -h`` runs one of them.

``python -m cleed from-slab`` and ``to-slab`` convert structures of other programs."""

from __future__ import annotations

import argparse
import subprocess
import sys
import warnings
from pathlib import Path

from . import __version__
from .files import InputFile
from .programs import PROGRAMS, CleedError, CleedWarning, _environment, find_program, set_started_programs
from .slabs import from_slab, to_slab


def _pair(text: str) -> tuple[str, str]:
    name, equal, value = text.partition("=")
    if not (name and equal and value):
        raise argparse.ArgumentTypeError(f"'{text}' is not of the form Ni=Ni_BVH")
    return name, value


def _convert(arguments: list[str]) -> int:
    parser = argparse.ArgumentParser(prog="python -m cleed")
    commands = parser.add_subparsers(dest="command", required=True)
    slab = commands.add_parser("from-slab", help="POSCAR, CIF, ... to .inp and .bul")
    slab.add_argument("slab", help="file which ASE can read, for example CONTCAR")
    slab.add_argument("output", help="name of the new files without .inp and .bul")
    slab.add_argument("--name", action="append", type=_pair, default=[], metavar="ELEMENT=FILE",
                      help="phase shift file of an element, for example Ni=Ni_BVH")
    slab.add_argument("--repeat", type=float, nargs="+", metavar="NUMBER",
                      help="height of the bulk unit in angstrom, or x y z of the vector to the next unit")
    slab.add_argument("--tolerance", type=float, default=0.002, help="of the positions in angstrom")
    files = commands.add_parser("to-slab", help=".inp and .bul to POSCAR, CIF, ...")
    files.add_argument("overlayer", help=".inp file")
    files.add_argument("bulk", help=".bul file")
    files.add_argument("output", help="new file, its name decides the format, for example surface.vasp")
    files.add_argument("--units", type=int, default=3, help="number of bulk units")
    files.add_argument("--name", action="append", type=_pair, default=[], metavar="FILE=ELEMENT",
                       help="element of a phase shift file, for example Null=H")
    options = parser.parse_args(arguments)
    try:
        endings = (".inp", ".bul") if options.command == "from-slab" else ("",)
        new = [Path(options.output + ending) for ending in endings]
        for path in new:
            if path.exists():
                raise ValueError(f"{path} exists")
        if options.command == "from-slab":
            from ase.io import read

            overlayer, bulk = from_slab(
                read(options.slab), dict(options.name), tolerance=options.tolerance, repeat=options.repeat
            )
            overlayer.write(new[0])
            bulk.write(new[1])
            print(f"{bulk}\n{overlayer}\nWritten: {new[0]}, {new[1]}")
            print("Check a3, the vibrations (dr1) and the potential (vr, vi).")
        else:
            overlayer, bulk = InputFile.read(options.overlayer), InputFile.read(options.bulk)
            to_slab(overlayer, bulk, options.units, elements=dict(options.name)).write(new[0])
            print(f"Written: {new[0]}")
    except ImportError:
        print("this needs ASE: python -m pip install ase", file=sys.stderr)
        return 1
    except Exception as error:  # ASE has its own errors for each format
        print(f"{type(error).__name__}: {error}", file=sys.stderr)
        return 1
    return 0


def main(arguments: list[str]) -> int:
    if not arguments:
        print(f"cleed {__version__}\n\nusage: python -m cleed <program> [options of the program]\n")
        with warnings.catch_warnings():
            warnings.simplefilter("ignore", CleedWarning)  # the list shows where each program is
            for name in PROGRAMS:
                try:
                    print(f"  {name:<12}{find_program(name)}")
                except CleedError:
                    print(f"  {name:<12}not found")
        print("\nConvert structures of other programs: python -m cleed from-slab -h, to-slab -h")
        return 0
    if arguments[0] in ("from-slab", "to-slab"):
        return _convert(arguments)
    if arguments[0] not in PROGRAMS:
        print(f"unknown program '{arguments[0]}', known: {', '.join(PROGRAMS)}", file=sys.stderr)
        return 2
    try:
        program = find_program(arguments[0])
        environment = _environment(program, None)
        set_started_programs(arguments[0], environment, find_program)
        code = subprocess.run([program, *arguments[1:]], env=environment, check=False).returncode
    except CleedError as error:
        print(error, file=sys.stderr)
        return 127
    return code if code >= 0 else 128 - code  # like a shell after a signal


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
