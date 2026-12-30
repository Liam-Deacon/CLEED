"""Run the CLEED programs."""

from __future__ import annotations

import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import warnings
from collections.abc import Callable, Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import NamedTuple, Union

import numpy as np

from .files import Curves, InputFile, PathType, read_lines

PROGRAMS = (
    "cleed",
    "cleed_nsym",
    "cleed_sym",
    "crfac",
    "csearch",
    "latt",
    "mkiv",
    "ftsmooth",
    "debye",
    "patt",
    "caoi_leed",
    "caoi_rfac",
)

#: programs which start others, with the variables for these and their defaults
_STARTED = {
    "csearch": {"CSEARCH_LEED": "cleed_nsym", "CSEARCH_RFAC": "crfac"},
    "caoi_leed": {"CAOI_LEED": ""},
    "caoi_rfac": {"CAOI_RFAC": ""},
}

InputType = Union[InputFile, PathType]

_lock = threading.Lock()
_running: set[Path] = set()  # projects of searches, whose files must not be mixed


class CleedError(RuntimeError):
    """A program was not found, stopped with an error or did not give a result."""


class CleedWarning(UserWarning):
    """A warning of a program, for example about curves which are not used."""


class RFactor(NamedTuple):
    """Result of ``crfac``."""

    value: float  #: R factor, 0 for identical curves
    rr: float  #: relative error of the R factor (Pendry's RR)
    shift: float  #: energy shift of the theory in eV
    range: float  #: sum of the compared energy ranges in eV


@dataclass
class Comparison:
    """One line of the control file: the curves as ``crfac`` compares them (smoothed)."""

    beams: str  #: the beams of the theory as in the control file, e.g. ``(1.00,0.00)``
    file: str  #: the file of the experiment
    energy: np.ndarray
    experiment: np.ndarray
    theory: np.ndarray


@dataclass
class SearchResult:
    """Result of ``csearch``."""

    r_factors: np.ndarray  #: R factor of each trial structure
    surface: InputFile  #: the input file with the positions of the best structure, and with its angles if it had some
    bulk: InputFile  #: the bulk file with the angles of incidence, the best ones with ``sa: 1``
    curves: Curves  #: the calculated curves of the best structure
    r_factor: float  #: R factor of the best structure, which has the lowest sum of R factor and penalty
    penalty: float  #: penalty of the best structure for its distances and ranges (``rg`` in the ``.log`` file)


def packaged_program(name: str) -> str | None:
    """Path of a program which was installed together with this package, or ``None``."""
    for folder in sys.modules[__package__].__path__:  # two folders after "pip install --editable"
        path = Path(folder, "_programs", "bin", name + (".exe" if os.name == "nt" else ""))
        if path.is_file() and os.access(path, os.X_OK):
            return os.path.abspath(path)
    return None


def find_program(name: str) -> str:
    """Path of a CLEED program.

    It is searched in the folder ``CLEED_BIN`` (an environment variable, a build folder is
    possible too). If this is not set, it is the program which was installed together with this
    package. The last place is ``PATH``: there is a :class:`CleedWarning` if the other programs
    are those of the package, because this one can belong to another version of CLEED.
    """
    folder = os.environ.get("CLEED_BIN")
    if not folder:
        packaged = packaged_program(name)
        if packaged:
            return packaged
        found = shutil.which(name)
        if found:
            if packaged_program("cleed_nsym"):
                warnings.warn(f"{name} is not in the Python package, {found} is used. It can be another version of CLEED",
                              CleedWarning, stacklevel=2)
            return os.path.abspath(found)  # the programs run in another folder
        raise CleedError(f"{name} not found: add its folder to PATH or set CLEED_BIN")
    for path in sorted(Path(folder).rglob(name + (".exe" if os.name == "nt" else ""))):
        if path.is_file() and os.access(path, os.X_OK):
            return os.path.abspath(path)
    raise CleedError(f"{name} not found in {folder} (CLEED_BIN)")


def environment_for(name: str, program: str, find: Callable[[str], str | None], phase: PathType | None = None,
                    **variables: str) -> dict[str, str]:
    """Environment for the program ``name`` with the path ``program``.

    ``phase`` is the folder of the phase shifts, otherwise that of ``CLEED_PHASE``, or the folder beside the LEED program.
    ``variables`` have priority over those of the user. ``find`` gives the path of a program which this one starts.
    """
    environment = {**os.environ, **variables}
    started = _started_programs(name, environment, find)
    for variable, path in started.items():
        environment[variable] = _in_quotes(path) if os.path.isfile(path) else path
    if phase:
        environment["CLEED_PHASE"] = os.path.abspath(phase)
    elif not environment.get("CLEED_PHASE"):
        leed = started.get("CAOI_LEED") or started.get("CSEARCH_LEED") or program
        installed = Path(shutil.which(leed) or leed).resolve().parent.parent / "phase"
        if installed.is_dir():
            environment["CLEED_PHASE"] = str(installed)
    if os.name == "nt":  # vcruntime140.dll is beside python.exe, and Windows does not have it everywhere
        environment["PATH"] = os.pathsep.join(filter(None, [environment.get("PATH"), sys.base_prefix]))
    return environment


def _started_programs(program: str, environment: dict[str, str], find: Callable[[str], str | None],
                      before: tuple[str, ...] = ()) -> dict[str, str]:
    """The programs which ``csearch``, ``caoi_leed`` and ``caoi_rfac`` start, with the variables for them.

    The name of a CLEED program and a command of this package stand for the program which ``find`` gives. Everything else
    belongs to the user and stays what it is, with a message. It is an error if one of our programs would start itself.
    """
    before += (program,)
    started = {}
    for variable, default in _STARTED.get(program, {}).items():
        value = environment.get(variable) or default
        if not value:
            continue
        plain = re.sub(r"\.exe$", "", value, flags=re.I) if os.name == "nt" else value
        name = os.path.normcase(os.path.basename(plain))
        ours = name in PROGRAMS and (os.path.basename(plain) == plain or _is_command(plain))
        if name in before and (ours or _same(value, packaged_program(name))):
            raise CleedError(f"{program}: {variable} is {value}, so {name} would start itself without an end")
        if ours:
            value = find(name) or value
        else:
            if os.path.dirname(value) and os.path.isfile(value):
                value = os.path.abspath(value)  # a search runs in another folder
            if packaged_program("cleed_nsym") and not _same(value, packaged_program(name)):
                print(f"{program}: {variable} is {value}, not the program of the Python package", file=sys.stderr)
        started[variable] = value
        if name not in before:
            started.update(_started_programs(name, environment, find, before))
    return started


def _is_command(path: str) -> bool:
    """Whether this is a command of this package (``[project.scripts]``), and not a program of the user beside them."""
    path += ".exe" if os.name == "nt" else ""
    folders = [os.path.dirname(other) for other in (sys.argv[0], sys.executable)]
    return (any(_same(path, os.path.join(folder, os.path.basename(path))) for folder in folders)
            and os.path.isfile(path) and b"cleed._commands" in Path(path).read_bytes())


def _same(path: str, other: str | None) -> bool:
    return other is not None and os.path.realpath(path) == os.path.realpath(other)


def _in_quotes(path: str) -> str:
    """The programs put the path into a command for the shell, between quotation marks."""
    return path if os.name == "nt" else re.sub(r'([$`"\\])', r"\\\1", path)


def _run(command: Sequence[str], cwd: PathType | None = None, env: dict | None = None) -> tuple[str, str]:
    result = subprocess.run(
        list(command), cwd=cwd, env=env, stdin=subprocess.DEVNULL, capture_output=True,
        text=True, encoding="latin-1", check=False,
    )
    if result.returncode != 0:
        errors = [line for line in result.stderr.splitlines() + result.stdout.splitlines()
                  if "error" in line.lower()] or result.stderr.splitlines()[-5:]
        name, reason = Path(command[0]).name, f"stopped with status {result.returncode}"
        if result.returncode < 0:
            reason = f"crashed ({signal.Signals(-result.returncode).name})"
        raise CleedError("\n".join([f"{name} {reason}"] + errors[:5]))
    return result.stdout, result.stderr


def _warn(errors: str, shift: float | None = None, border: float | None = None) -> None:
    """Pass the warnings of a program on, each of them once.

    Normal are lines for other programs in the input files, and tables of phase shifts without
    the highest l (like those of CLEED). ``crfac`` repeats its warnings for all energy shifts,
    only those for ``shift`` matter. A search tries many structures. Warnings that the lowest
    atom of the overlayer is too close to the bulk only matter if the distance is ``border``,
    that of the best structure.
    """
    normal = ("could not interpret line", "phase shifts missing in file")
    messages = {}
    close, nearest = None, 0.006
    for line in errors.split("\n"):
        if not re.match(r" *\*+ warning ", line):
            continue
        message = line.partition("): ")[2].strip()
        with_shift = re.search(r"for shift ([-+.\d]+) eV", message)
        if any(text in message for text in normal) or (with_shift and float(with_shift[1]) != shift):
            continue
        distance = re.search(r"the lowest overlayer atom is (?:only )?([\d.]+) A (above|below)", message)
        if border is not None and distance:
            difference = abs(float(distance[1]) * (1 if distance[2] == "above" else -1) - border)
            if difference < nearest:  # the program prints two digits
                close, nearest = message, difference
            continue
        messages[message] = None
    if close is not None:
        messages[close] = None
    for message in messages:
        warnings.warn(message, CleedWarning, stacklevel=3)


def _write(source: InputType, path: Path) -> None:
    if isinstance(source, InputFile):
        source.write(path)
    else:
        shutil.copyfile(source, path)


def calculate(
    surface: InputType,
    bulk: InputType,
    *,
    program: str = "cleed_nsym",
    phase: PathType | None = None,
    options: Sequence[str] = (),
    _execute: Callable[..., tuple[str, str]] | None = None,
) -> Curves:
    """Calculate the I(V) curves of a structure.

    ``surface`` and ``bulk`` are files (``.inp`` and ``.bul``) or :class:`InputFile` objects.
    ``phase`` is the folder with the phase shifts. ``options`` are further command line
    options of the program.
    """
    if program == "caoi_leed":
        raise ValueError("caoi_leed writes one file for each angle: use the command caoi_leed, or cleed.search")
    executable = find_program(program)
    with tempfile.TemporaryDirectory(prefix="cleed-") as name:
        work = Path(name)
        _write(surface, work / "surface.inp")
        _write(bulk, work / "surface.bul")
        # The window supplies a cancellable runner with the same arguments and output as _run.
        execute = _run if _execute is None else _execute
        _, errors = execute(
            [executable, "-i", "surface.inp", "-b", "surface.bul", "-o", "surface.res", *options],
            cwd=work, env=environment_for(program, executable, find_program, phase or os.environ.get("CLEED_PHASE")),
        )
        try:
            curves = Curves.read(work / "surface.res")
        except (OSError, ValueError) as error:
            raise CleedError(f"{program} did not write a result: {error}") from error
    _warn(errors)
    return curves


def _crfac(control: PathType, curves: Curves | PathType, kind: str, options: Sequence[str],
           work: Path) -> tuple[RFactor, str]:
    control = Path(os.path.abspath(control))  # not resolve(), the data are beside a link
    if isinstance(curves, Curves):
        theory = work / "theory.res"
        curves.write(theory)
    else:
        theory = os.path.abspath(curves)
    executable = find_program("crfac")
    # the names of the experimental files are relative to the control file
    output, errors = _run(
        [executable, "-c", str(control), "-t", str(theory), "-r", kind, *options],
        cwd=control.parent, env=environment_for("crfac", executable, find_program),
    )
    lines = [line for line in output.splitlines() if re.search(r"#.*shift", line)]
    try:
        result = RFactor(*(float(word) for word in lines[-1].split("#")[0].split()))
    except (IndexError, ValueError, TypeError) as error:
        raise CleedError(f"crfac did not give a result: {output.strip()}") from error
    if not np.isfinite(result.value):
        raise CleedError(f"crfac did not give a number: {lines[-1]}")
    return result, errors


def r_factor(
    control: PathType, curves: Curves | PathType, *, kind: str = "rp", options: Sequence[str] = ()
) -> RFactor:
    """Compare calculated curves with the experiment.

    ``control`` is the control file (``.ctr``). The names of the experimental files in it are
    relative to its folder. ``kind`` is ``rp`` (Pendry), ``r1``, ``r2``, ``rb`` or ``rs``.
    ``options`` are further options, for example ``["-s", "-5,5,0.5"]`` for the energy shifts.
    A :class:`CleedWarning` tells if curves are not used, because they have no common energies.
    """
    with tempfile.TemporaryDirectory(prefix="cleed-") as name:
        result, errors = _crfac(control, curves, kind, options, Path(name))
    _warn(errors, result.shift)
    return result


def compare(
    control: PathType, curves: Curves | PathType, *, options: Sequence[str] = ()
) -> list[Comparison]:
    """The smoothed curves for plots, one element for each line of the control file.

    Lines whose curves have no common energies are left out.
    """
    if "-w" in options or "--write" in options:
        raise ValueError("compare uses the option -w itself")
    lines = [line for line in read_lines(control) if line.strip() and not line.startswith("#")]
    with tempfile.TemporaryDirectory(prefix="cleed-") as name:
        work = Path(name)
        _crfac(control, curves, "rp", ["-w", str(work / "curve"), *options], work)
        result = []
        for number, line in enumerate(lines, 1):
            path = work / f"curve.{number:02d}e"
            if path.exists():
                values = dict(re.findall(r"(ef|ti)=\s*([^:]*)", line))
                energy, experiment = np.loadtxt(path, usecols=(0, 1), ndmin=2).T
                theory = np.loadtxt(path.with_suffix(f".{number:02d}t"), usecols=1, ndmin=1)
                result.append(Comparison(
                    values.get("ti", "").strip(), values.get("ef", "").strip(),
                    energy, experiment, theory,
                ))
        return result


def search(
    surface: PathType,
    *,
    method: str = "simplex",
    program: str = "cleed_nsym",
    phase: PathType | None = None,
    options: Sequence[str] = (),
) -> SearchResult:
    """Search for the best structure.

    ``surface`` is the ``.inp`` file. Its folder must also contain the ``.bul`` and ``.ctr``
    files with the same name. The files of the search (``.log``, ``.pmin`` and others) are
    written there too, therefore each search at the same time needs its own folder. ``method``
    and ``options`` are described in the manual of csearch.
    """
    surface = Path(os.path.abspath(surface))
    executable = find_program("csearch")
    environment = environment_for("csearch", executable, find_program, phase or os.environ.get("CLEED_PHASE"),
                                  CSEARCH_LEED=program if program in PROGRAMS else find_program(program),
                                  CSEARCH_RFAC="crfac")
    project = surface.parent / surface.name.split(".")[0]
    log, best, best_bulk, curves = files = [
        project.with_name(project.name + suffix) for suffix in (".log", ".pmin", ".bmin", ".rmin")
    ]
    before = [path.stat().st_mtime_ns if path.exists() else None for path in files]

    key = project.resolve()
    with _lock:
        if key in _running:
            raise CleedError(f"there is already a search of {project}, use a copy of the folder")
        _running.add(key)
    try:
        _, errors = _run(
            [executable, "-i", surface.name, "-s", method, *options], cwd=surface.parent, env=environment
        )
        if any(path.stat().st_mtime_ns == time for path, time in zip(files, before)):
            raise ValueError("the files are those of an earlier search")
        values = re.findall(r"^#\s*\d+ par:.* rf:\s*([-+.\deE]+).* rg:\s*([-+.\deE]+)", log.read_text("latin-1"), re.M)
        # this number does not count the structures which were refused without a calculation, other than those in the log
        number = re.search(r"SEARCH No:\s*(\d+)", best.read_text("latin-1"))
        if number is None or not 1 <= int(number[1]) <= len(values):
            raise ValueError(f"no number of the structure in {best}")
        moved, atoms = InputFile.read(surface), InputFile.read(best).atoms
        if [atom.name for atom in atoms] != [atom.name for atom in moved.atoms]:
            raise ValueError(f"other atoms in {best}")
        for index, atom in enumerate(atoms):
            moved.move(index, atom.x, atom.y, atom.z)
        bulk = InputFile.read(best_bulk)
        # csearch prefers the angles in this file to those in the bulk file, so they must be the best ones too
        others = [line for line in moved.lines if not re.match(r"[ \t]*i[tp]:", line, re.I)]
        if len(others) < len(moved.lines):
            moved.lines = others + [f"{key}: {bulk[key]}" for key in ("it", "ip") if key in bulk]
        result = SearchResult(
            np.array([r_factor for r_factor, _ in values], dtype=float),
            moved,
            bulk,
            Curves.read(curves),
            *map(float, values[int(number[1]) - 1]),
        )
    except (OSError, ValueError, IndexError) as error:
        raise CleedError(f"csearch did not write a result: {error}") from error
    finally:
        with _lock:
            _running.discard(key)
    _warn(errors, border=min(atom.z for atom in result.surface.atoms) - max(atom.z for atom in result.bulk.atoms))
    return result
