"""The commands in the terminal, for example ``csearch``.

Each command is the program of this package with the same name, wherever ``PATH`` and ``CLEED_BIN`` lead to. It gets the
phase shifts of the package if ``CLEED_PHASE`` is not set, and ``csearch`` starts the other programs of the package.

``cleed converge``, ``errors``, ``from-slab``, ``mix``, ``restart``, ``symmetry`` and ``to-slab`` are the commands of
``python -m cleed``.
The program ``cleed`` refuses an argument without a ``-``, so nothing else can be meant.
"""

from __future__ import annotations

import os
import signal
import subprocess
import sys
from functools import partial

from .__main__ import COMMANDS, main
from .programs import PROGRAMS, CleedError, environment_for, packaged_program


def _run(name: str) -> int:
    if name == "cleed" and sys.argv[1:2] and sys.argv[1] in COMMANDS:
        return main(sys.argv[1:])
    program = packaged_program(name)
    if program is None:
        print(f"{name} is not in this installation of the Python package cleed", file=sys.stderr)
        return 127
    try:
        environment = environment_for(name, program, packaged_program)
    except CleedError as error:
        print(error, file=sys.stderr)
        return 1
    command = [name, *sys.argv[1:]]
    if os.name == "nt":  # the shell would not wait for a program which replaces this one
        signal.signal(signal.SIGINT, signal.SIG_IGN)  # Ctrl+C also reaches the program, which stops
        return subprocess.run(command, executable=program, env=environment, check=False).returncode
    for number in (signal.SIGPIPE, signal.SIGXFSZ):  # Python ignores them, and the program would inherit this
        signal.signal(number, signal.SIG_DFL)
    os.execve(program, command, environment)


for _name in PROGRAMS:  # not from sys.argv[0]: a user can give another name to a command
    globals()[_name] = partial(_run, _name)
