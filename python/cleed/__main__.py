"""``python -m cleed`` lists the programs, ``python -m cleed crfac -h`` runs one of them."""

from __future__ import annotations

import subprocess
import sys

from . import __version__
from .programs import PROGRAMS, CleedError, _environment, find_program


def main(arguments: list[str]) -> int:
    if not arguments:
        print(f"cleed {__version__}\n\nusage: python -m cleed <program> [options of the program]\n")
        for name in PROGRAMS:
            try:
                print(f"  {name:<12}{find_program(name)}")
            except CleedError:
                print(f"  {name:<12}not found")
        return 0
    if arguments[0] not in PROGRAMS:
        print(f"unknown program '{arguments[0]}', known: {', '.join(PROGRAMS)}", file=sys.stderr)
        return 2
    try:
        program = find_program(arguments[0])
        environment = _environment(program, None)
        if arguments[0] == "csearch":
            for variable, name in (("CSEARCH_LEED", "cleed_nsym"), ("CSEARCH_RFAC", "crfac")):
                if not environment.get(variable):
                    environment[variable] = find_program(name)
        code = subprocess.run([program, *arguments[1:]], env=environment, check=False).returncode
    except CleedError as error:
        print(error, file=sys.stderr)
        return 127
    return code if code >= 0 else 128 - code  # like a shell after a signal


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
