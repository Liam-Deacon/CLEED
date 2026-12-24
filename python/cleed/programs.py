"""Run the CLEED programs."""

from __future__ import annotations

import os
import re
import shutil
import subprocess
import tempfile
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import NamedTuple, Union

import numpy as np

from .files import Curves, InputFile, PathType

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
    "caoi_leed",
    "caoi_rfac",
)

InputType = Union[InputFile, PathType]


class CleedError(RuntimeError):
    """A program was not found, stopped with an error or did not give a result."""


class RFactor(NamedTuple):
    """Result of ``crfac``."""

    value: float  #: R factor, 0 for identical curves
    rr: float  #: relative error of the R factor (Pendry's RR)
    shift: float  #: energy shift of the theory in eV
    range: float  #: sum of the compared energy ranges in eV


@dataclass
class Comparison:
    """One line of the control file: the curves as ``crfac`` compares them (smoothed)."""

    energy: np.ndarray
    experiment: np.ndarray
    theory: np.ndarray


@dataclass
class SearchResult:
    """Result of ``csearch``."""

    r_factors: np.ndarray  #: R factor of each trial structure
    surface: InputFile  #: the input file with the positions of the best structure
    curves: Curves  #: the calculated curves of the best structure


def find_program(name: str) -> str:
    """Path of a CLEED program.

    It is searched in the folder ``CLEED_BIN`` (an environment variable, a build folder is
    possible too) and then, if this is not set, in ``PATH``.
    """
    folder = os.environ.get("CLEED_BIN")
    if not folder:
        found = shutil.which(name)
        if found:
            return found
        raise CleedError(f"{name} not found: add its folder to PATH or set CLEED_BIN")
    for path in sorted(Path(folder).rglob(name + (".exe" if os.name == "nt" else ""))):
        if path.is_file() and os.access(path, os.X_OK):
            return str(path.resolve())
    raise CleedError(f"{name} not found in {folder} (CLEED_BIN)")


def _environment(program: str, phase: PathType | None) -> dict[str, str]:
    """Environment with CLEED_PHASE: the argument, the variable, or the installed files."""
    environment = dict(os.environ)
    if phase is not None:
        environment["CLEED_PHASE"] = str(Path(phase).resolve())
    elif not environment.get("CLEED_PHASE"):
        installed = Path(program).resolve().parents[1] / "phase"
        if installed.is_dir():
            environment["CLEED_PHASE"] = str(installed)
    return environment


def _run(command: Sequence[str], cwd: PathType | None = None, env: dict | None = None) -> str:
    result = subprocess.run(
        list(command), cwd=cwd, env=env, stdin=subprocess.DEVNULL, capture_output=True,
        text=True, encoding="latin-1", check=False,
    )
    if result.returncode != 0:
        errors = [line for line in result.stderr.splitlines() + result.stdout.splitlines()
                  if "error" in line.lower()] or result.stderr.splitlines()[-5:]
        name = Path(command[0]).name
        raise CleedError("\n".join([f"{name} stopped with status {result.returncode}"] + errors[:5]))
    return result.stdout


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
) -> Curves:
    """Calculate the I(V) curves of a structure.

    ``surface`` and ``bulk`` are files (``.inp`` and ``.bul``) or :class:`InputFile` objects.
    ``phase`` is the folder with the phase shifts. ``options`` are further command line
    options of the program.
    """
    executable = find_program(program)
    with tempfile.TemporaryDirectory(prefix="cleed-") as name:
        work = Path(name)
        _write(surface, work / "surface.inp")
        _write(bulk, work / "surface.bul")
        _run(
            [executable, "-i", "surface.inp", "-b", "surface.bul", "-o", "surface.res", *options],
            cwd=work, env=_environment(executable, phase),
        )
        try:
            return Curves.read(work / "surface.res")
        except (OSError, ValueError) as error:
            raise CleedError(f"{program} did not write a result: {error}") from error


def _crfac(control: PathType, curves: Curves | PathType, kind: str, options: Sequence[str],
           work: Path) -> RFactor:
    control = Path(control).resolve()
    if isinstance(curves, Curves):
        theory = work / "theory.res"
        curves.write(theory)
    else:
        theory = Path(curves).resolve()
    # the names of the experimental files are relative to the control file
    output = _run(
        [find_program("crfac"), "-c", str(control), "-t", str(theory), "-r", kind, *options],
        cwd=control.parent,
    )
    lines = [line for line in output.splitlines() if re.search(r"#.*shift", line)]
    try:
        result = RFactor(*(float(word) for word in lines[-1].split("#")[0].split()))
    except (IndexError, ValueError, TypeError) as error:
        raise CleedError(f"crfac did not give a result: {output.strip()}") from error
    if not np.isfinite(result.value):
        raise CleedError(f"crfac did not give a number: {lines[-1]}")
    return result


def r_factor(
    control: PathType, curves: Curves | PathType, *, kind: str = "rp", options: Sequence[str] = ()
) -> RFactor:
    """Compare calculated curves with the experiment.

    ``control`` is the control file (``.ctr``). ``kind`` is ``rp`` (Pendry), ``r1``, ``r2``,
    ``rb`` or ``rs``. ``options`` are further options, for example ``["-s", "-5,5,0.5"]`` for
    the energy shifts.
    """
    with tempfile.TemporaryDirectory(prefix="cleed-") as name:
        return _crfac(control, curves, kind, options, Path(name))


def compare(
    control: PathType, curves: Curves | PathType, *, options: Sequence[str] = ()
) -> list[Comparison]:
    """The smoothed curves for plots, one element for each line of the control file."""
    with tempfile.TemporaryDirectory(prefix="cleed-") as name:
        work = Path(name)
        _crfac(control, curves, "rp", ["-w", str(work / "curve"), *options], work)
        result = []
        for path in sorted(work.glob("curve.*e"), key=lambda path: int(path.suffix[1:-1])):
            energy, experiment = np.loadtxt(path, usecols=(0, 1), ndmin=2).T
            theory = np.loadtxt(f"{str(path)[:-1]}t", usecols=(0, 1), ndmin=2).T
            result.append(Comparison(energy, experiment, np.interp(energy, *theory)))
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
    written there too. ``method`` and ``options`` are described in the manual of csearch.
    """
    surface = Path(surface).resolve()
    executable = find_program("csearch")
    leed = find_program(program)
    environment = _environment(leed, phase)
    environment.update(CSEARCH_LEED=leed, CSEARCH_RFAC=find_program("crfac"))
    project = surface.parent / surface.name.split(".")[0]
    log, best, curves = (project.with_suffix(suffix) for suffix in (".log", ".pmin", ".rmin"))
    for path in (log, best, curves):  # results of an earlier search
        path.unlink(missing_ok=True)

    _run([executable, "-i", surface.name, "-s", method, *options], cwd=surface.parent, env=environment)
    try:
        values = re.findall(r"^#\s*\d+ par:.* rf:\s*([-+.\deE]+)", log.read_text("latin-1"), re.M)
        found = InputFile.read(best).atoms
        result = InputFile.read(surface)
        for index, atom in enumerate(found):
            result.move(index, atom.x, atom.y, atom.z)
        return SearchResult(np.array(values, dtype=float), result, Curves.read(curves))
    except (OSError, ValueError, IndexError) as error:
        raise CleedError(f"csearch did not write a result: {error}") from error
