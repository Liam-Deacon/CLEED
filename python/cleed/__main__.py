"""``python -m cleed`` lists the programs, ``python -m cleed crfac -h`` runs one of them.

``python -m cleed converge`` tests the accuracy of a calculation and ``errors`` gives the error bars of a search.
``symmetry`` finds the symmetry of a surface, ``mix`` fits the fractions of several structures on one surface, and
``from-slab`` and ``to-slab`` convert structures of other programs."""

from __future__ import annotations

import argparse
import subprocess
import sys
import warnings
from pathlib import Path

from . import __version__, convergence, errors, mixtures, restart
from .files import Curves, InputFile
from .programs import PROGRAMS, CleedError, CleedWarning, environment_for, find_program
from .slabs import from_slab, to_slab
from .symmetry import find_symmetry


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


def _symmetry(arguments: list[str]) -> int:
    parser = argparse.ArgumentParser(
        prog="python -m cleed symmetry",
        description="Find the plane group of a surface and the lines for the input files.",
    )
    parser.add_argument("files", nargs="+", metavar="file", help=".bul and .inp file, or one file with all atoms")
    parser.add_argument("--tolerance", type=float, default=0.01,
                        help="of the positions in angstrom (default: %(default)s)")
    parser.add_argument("--write", metavar="NAME", help="write NAME.inp and NAME.bul with the axis at the origin")
    parser.add_argument("--result", metavar="FILE.res", help="show the sums ti= for the beams in this result file")
    parser.add_argument("--control", metavar="FILE.ctr", help="check the sums ti= in this control file")
    options = parser.parse_args(arguments)
    try:
        files = [InputFile.read(name) for name in options.files]
        overlayer, bulk = (
            [number for number, file in enumerate(files)
             if any(line.lower().lstrip(" \t").startswith(key) for line in file.lines)]
            for key in ("po:", "pb:")
        )
        if len(files) > 2 or len(overlayer) != 1 or len(bulk) != 1:
            raise ValueError("this needs one file with bulk atoms (pb:) and one with overlayer atoms (po:)")
        new = [(options.write + ending, options.files[number]) for ending, (number,) in
               ((".inp", overlayer), (".bul", bulk))][:len(files)] if options.write else []
        for path, _ in new:
            if Path(path).exists():
                raise FileExistsError(f"{path} exists")
        result = find_symmetry(files[overlayer[0]], files[bulk[0]] if len(files) == 2 else None, options.tolerance)
        curves = Curves.read(options.result) if options.result else None
        print(result.text(curves))
        if options.control:
            print(f"\nControl file {options.control}")
            for line in result.check_control(InputFile.read(options.control), curves and curves.beams):
                print(f"  {line}")
        old = result.replaced if new else []
        if old:
            print("Warning: these lines are replaced. They stay as comments in the new files.", *old[:6],
                  *[f"... and {len(old) - 6} more"] * (len(old) > 6), sep="\n  ", file=sys.stderr)
        for (path, source), file in zip(new, result.files()):
            newline = "\r\n" if b"\r\n" in Path(source).read_bytes() else "\n"
            with open(path, "x", encoding="latin-1", newline=newline) as stream:
                stream.write(str(file))
            print(f"Written: {path}")
    except (OSError, ValueError) as error:
        print(f"{type(error).__name__}: {error}", file=sys.stderr)
        return 1
    return 0


def _analyse(command: str, arguments: list[str]) -> int:
    def show(message: object, *_: object) -> None:
        print(f"warning: {message}", file=sys.stderr)

    with warnings.catch_warnings():
        warnings.showwarning = show
        try:
            return _ANALYSES[command](arguments)
        except (CleedError, OSError, ValueError, KeyError) as error:
            print(f"{type(error).__name__}: {error}", file=sys.stderr)
            return 1


#: commands of this file. The others are programs.
_ANALYSES = {"converge": convergence.main, "errors": errors.main, "restart": restart.main}
COMMANDS = (*_ANALYSES, "from-slab", "mix", "symmetry", "to-slab")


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
        print("\nAre lm and ep good enough?            python -m cleed converge -h"
              "\nError bars of the result of a search: python -m cleed errors -h"
              "\nCheck saved vertices before restart:  python -m cleed restart -h"
              "\nFind the symmetry of a surface:       python -m cleed symmetry -h"
              "\nSeveral structures on one surface:    python -m cleed mix -h"
              "\nConvert structures of other programs: python -m cleed from-slab -h, to-slab -h")
        return 0
    if arguments[0] in _ANALYSES:
        return _analyse(arguments[0], arguments[1:])
    if arguments[0] == "symmetry":
        return _symmetry(arguments[1:])
    if arguments[0] == "mix":
        return mixtures.main(arguments[1:])
    if arguments[0] in COMMANDS:
        return _convert(arguments)
    if arguments[0] not in PROGRAMS:
        print(f"unknown program '{arguments[0]}', known: {', '.join(PROGRAMS)}", file=sys.stderr)
        return 2
    try:
        program = find_program(arguments[0])
        environment = environment_for(arguments[0], program, find_program)
        code = subprocess.run([program, *arguments[1:]], env=environment, check=False).returncode
    except CleedError as error:
        print(error, file=sys.stderr)
        return 127
    return code if code >= 0 else 128 - code  # like a shell after a signal


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
