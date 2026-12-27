"""The commands in the terminal, for example ``csearch``.

Each command is the program of this package with the same name, wherever ``PATH`` and ``CLEED_BIN`` lead to. It gets the
phase shifts of the package if ``CLEED_PHASE`` is not set, and ``csearch`` starts the other programs of the package.
"""

from __future__ import annotations

import os
import signal
import subprocess
import sys
from functools import partial
from pathlib import Path

from .programs import packaged_program, set_started_programs


def _run(name: str) -> int:
    program = packaged_program(name)
    if program is None:
        print(f"{name} is not in this installation of the Python package cleed", file=sys.stderr)
        return 127
    environment = dict(os.environ)
    if not environment.get("CLEED_PHASE"):
        environment["CLEED_PHASE"] = str(Path(program).parents[1] / "phase")
    set_started_programs(name, environment, packaged_program)
    command = [name, *sys.argv[1:]]
    if os.name == "nt":  # the shell would not wait for a program which replaces this one
        signal.signal(signal.SIGINT, signal.SIG_IGN)  # Ctrl+C also reaches the program, which stops
        return subprocess.run(command, executable=program, env=environment, check=False).returncode
    os.execve(program, command, environment)


caoi_leed = partial(_run, "caoi_leed")
caoi_rfac = partial(_run, "caoi_rfac")
cleed = partial(_run, "cleed")
cleed_nsym = partial(_run, "cleed_nsym")
cleed_sym = partial(_run, "cleed_sym")
crfac = partial(_run, "crfac")
csearch = partial(_run, "csearch")
debye = partial(_run, "debye")
ftsmooth = partial(_run, "ftsmooth")
latt = partial(_run, "latt")
patt = partial(_run, "patt")
