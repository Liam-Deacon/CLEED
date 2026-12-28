"""Are ``lm`` and ``ep`` of the bulk file good enough? The curves are compared with those of a much finer calculation."""

from __future__ import annotations

import argparse
import csv
import math
import re
import sys
import time
import warnings
from collections.abc import Callable, Sequence
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

import numpy as np

from . import core
from .files import _NUMBER, Curves, InputFile, PathType, read_lines
from .programs import calculate, environment_for, find_program

ACCURACY = 0.005  #: largest R factor between two calculations which counts as "the same"
_LM_FIRST = 4
_EP = ("1.e-2", "1.e-3", "1.e-4")
_EP_FINEST = "1.e-5"
_HARTREE = 27.2114


@dataclass
class Step:
    """One value of a setting."""

    setting: str  #: ``lm`` or ``ep``
    value: str  #: as in the bulk file
    change: float  #: Pendry R factor to the curves of the value before, ``nan`` for the first one
    r_factor: float  #: Pendry R factor to the finest calculation
    largest: float  #: largest change of a strong beam to the finest one, 1 is the height of its highest maximum
    seconds: float  #: time of this calculation


@dataclass
class Convergence:
    """Result of ``converge``."""

    steps: list[Step]  #: those of ``lm`` with the finest ``ep``, then those of ``ep`` with the recommended ``lm``
    settings: dict[str, str]  #: the recommended values of ``lm`` and ``ep``
    r_factor: float  #: Pendry R factor between these settings and the finest calculation
    finest: dict[str, str]  #: ``lm`` and ``ep`` of the finest calculation
    present: dict[str, str]  #: the values in the given bulk file
    r_present: float  #: Pendry R factor between these and the finest calculation
    converged: bool  #: is the finest calculation at least two steps of ``lm`` better, and is ``r_factor`` small enough?
    highest_l: dict[str, int]  #: the last l in the phase shift file of each kind of atom
    beams: list[tuple[float, float]]  #: the compared beams


def highest_l(name: str, folder: PathType = "") -> int:
    """The highest l which a phase shift file really contains. The first line of a file can promise more."""
    path = Path(name if name.startswith("/") else Path(folder, name + ".phs"))
    lines = [line for line in read_lines(path) if line.strip() and not line.startswith("#")]
    promised = int(lines[0].split()[1])
    counts = []
    for line in lines[2::2]:
        count, end = 0, 0
        while match := _NUMBER.match(line, end):
            count, end = count + 1, match.end()
        if count == 0:
            break  # the table ends here, also for the LEED program
        counts.append(count)
    return min(promised, min(counts) - 1)


def beams_of(control: PathType) -> list[tuple[float, float]]:
    """All beams of a control file, each once."""
    lists = [re.search(r"ti=([^:]*)", line) for line in read_lines(control) if not line.lstrip().startswith("#")]
    pairs = [pair for found in lists if found for pair in re.findall(r"\(([^,()]+),([^,()]+)\)", found[1])]
    return list(dict.fromkeys((float(h), float(k)) for h, k in pairs))


def _curve(curves: Curves, beam: tuple[float, float]) -> tuple[np.ndarray, np.ndarray]:
    """Energies and intensities from where the beam leaves the crystal."""
    intensity = curves[beam]
    first = int(np.argmax(intensity > 0))
    return curves.energy[first:], intensity[first:]


def difference(reference: Curves, curves: Curves, beams: Sequence[tuple[float, float]], vi: float) -> tuple[float, float]:
    """Pendry R factor between two calculations, and the largest change of a strong beam.

    The beams are compared one by one without a shift of the energy. A beam is strong if its highest maximum is at least a
    tenth of that of the strongest one, without (0,0). The change is divided by the highest maximum of the same beam.
    """
    pairs, sizes, changes = [], [], []
    for beam in beams:
        one, two = _curve(reference, beam), _curve(curves, beam)
        if len(one[0]) < 3 or not one[1].any():
            continue
        pairs.append((one, two))
        sizes.append(one[1].max() if beam != (0, 0) or len(beams) == 1 else 0.0)
        changes.append(abs(reference[beam] - curves[beam]).max() / one[1].max())
    strong = np.array(sizes) >= 0.1 * max(sizes)
    return core.r_factor(pairs, vi=vi, shift=(0, 0, 0.5)).value, float(np.array(changes)[strong].max())


def converge(
    surface: InputFile | PathType,
    bulk: InputFile | PathType,
    control: PathType | None = None,
    *,
    accuracy: float = ACCURACY,
    processes: int = 1,
    phase: PathType | None = None,
    report: Callable[[str], object] = lambda text: None,
) -> Convergence:
    """Find ``lm`` and ``ep`` whose intensities are almost those of a calculation which is finer in both at the same time.

    ``lm`` of this finest calculation is raised until the curves of two smaller values, one and two steps below, are good
    enough. It is not smaller than ``lm`` in the bulk file. This is a comparison and no proof.

    :param surface: the ``.inp`` file
    :param bulk: the ``.bul`` file. Its energies are used.
    :param control: the ``.ctr`` file, to compare only the measured beams. Without it all beams are compared.
    :param accuracy: largest Pendry R factor between the recommended settings and the finest calculation
    :param processes: number of calculations at the same time
    :param phase: folder of the phase shifts
    :param report: is called with a line of text after each part of the calculation
    """
    surface, bulk = (file if isinstance(file, InputFile) else InputFile.read(file) for file in (surface, bulk))
    program = find_program("cleed_nsym")
    folder = environment_for("cleed_nsym", program, find_program, phase).get("CLEED_PHASE", "")
    last = {atom.name: highest_l(atom.name, folder) for atom in surface.atoms + bulk.atoms}
    top = max(last.values())
    vi = abs(float(bulk["vi"].split()[0])) if "vi" in bulk else 4.0
    present = {"lm": bulk["lm"].split()[0] if "lm" in bulk else "0", "ep": bulk["ep"].split()[0] if "ep" in bulk else "1.e-4"}
    if int(present["lm"]) <= 0:  # like the LEED program
        present["lm"] = str(round(2 * math.sqrt(2 * float(bulk["ef"].split()[0]) / _HARTREE)))
    fine = min(_EP_FINEST, present["ep"], key=lambda text: float(text.lower().replace("d", "e")))
    known: dict[tuple[int, str], tuple[Curves, float]] = {}

    def run(lm: int, ep: str) -> Curves:
        if (lm, ep) not in known:
            changed = bulk.copy()
            changed.lines += [f"lm: {lm}", f"ep: {ep}"]  # the last line counts
            start = time.perf_counter()
            curves = calculate(surface, changed, phase=phase)
            known[lm, ep] = curves, time.perf_counter() - start
            report(f"lm {lm}, ep {ep}: {known[lm, ep][1]:.1f} s")
        return known[lm, ep][0]

    def ladder(name: str, settings: Sequence[tuple[int, str]]) -> list[Step]:
        """Compare each of these calculations with the finest one."""
        steps = []
        for number, setting in enumerate(settings):
            change = difference(run(*settings[number - 1]), run(*setting), beams, vi)[0] if number else math.nan
            both = difference(run(*finest), run(*setting), beams, vi)
            steps.append(Step(name, str(setting[name == "ep"]), change, *both, known[setting][1]))
        return steps

    beams = beams_of(control) if control is not None else []
    with ThreadPoolExecutor(processes) as pool, warnings.catch_warnings():
        warnings.filterwarnings("ignore", "input phase shifts are only used up to")  # on purpose here
        lowest = min(_LM_FIRST, top)
        exists = run(lowest, fine).beams
        beams = [beam for beam in beams or exists if any(abs(np.subtract(beam, other)).sum() < 0.02 for other in exists)]
        highest = min(max(int(present["lm"]), lowest + 2), top)
        while True:
            # values above highest are only a guess for the next turns. The result does not depend on them
            last_of_these = min(max(highest, lowest + len(known) + processes - 1), top)
            list(pool.map(lambda lm: run(lm, fine), range(lowest, last_of_these + 1)))
            finest = (highest, fine)
            steps = ladder("lm", [(lm, fine) for lm in range(lowest, highest + 1)])
            chosen = _first_good(steps, accuracy)
            if chosen <= len(steps) - 3 or highest == top:
                break
            highest += 1
        while True:  # both errors together can be too large
            lm = int(steps[chosen].value)
            list(pool.map(run, [lm] * len(_EP), _EP))
            second = ladder("ep", [(lm, ep) for ep in dict.fromkeys((*_EP, fine))])
            best = _first_good(second, accuracy)
            if best < len(second) - 1 or chosen >= max(len(steps) - 3, 0):
                break
            chosen += 1
        now = difference(run(*finest), run(min(int(present["lm"]), top), present["ep"]), beams, vi)[0]
    return Convergence(
        steps + second, {"lm": str(lm), "ep": second[best].value}, second[best].r_factor, {"lm": str(highest), "ep": fine},
        present, now, highest - lm >= 2 and best < len(second) - 1, last, beams,
    )


def _first_good(steps: Sequence[Step], accuracy: float) -> int:
    """The first step from which on all are good enough, so a chance agreement does not count."""
    return max((i + 1 for i, step in enumerate(steps) if step.r_factor > accuracy), default=0)


def _print(result: Convergence, accuracy: float) -> None:
    finest = ", ".join(f"{key}: {value}" for key, value in result.finest.items())
    print(f"The finest calculation has {finest}. All others are compared with it.")
    print("R: Pendry's R factor to the finest calculation. step: to the line before.")
    print("change: largest change of a strong beam, compared with its highest maximum\n")
    for setting, other in (("lm", f"ep: {result.finest['ep']}"), ("ep", f"lm: {result.settings['lm']}")):
        print(f"{setting:<8}R        step     change    time      ({other})")
        for step in result.steps:
            if step.setting == setting:
                before = f"{step.change:.4f}" if math.isfinite(step.change) else "-"
                print(f"{step.value:<7} {step.r_factor:.4f}   {before:<7} {100 * step.largest:6.1f} %  {step.seconds:5.1f} s")
        print()
    present = ", ".join(f"{key}: {value}" for key, value in result.present.items())
    good = "good enough" if result.r_present <= accuracy else "NOT GOOD ENOUGH"
    print(f"Your bulk file ({present}) is {good}: R = {result.r_present:.4f}.")
    if not result.converged and result.present["lm"] == result.finest["lm"]:
        print("But its lm is that of the finest calculation, so this is no test of lm.")
    settings = "\n".join(f"{key}: {value}" for key, value in result.settings.items())
    names = ", ".join(f"{name} l = {highest}" for name, highest in result.highest_l.items())
    steps = int(result.finest["lm"]) - int(result.settings["lm"])
    if steps and result.r_factor <= accuracy:
        print(f"For R up to {accuracy:g} these lines are enough (R = {result.r_factor:.4f}):\n\n{settings}\n")
    print("This is the change against the finest calculation which was done, and no proof.\n"
          "An error which both have is not seen.")
    print(f"The phase shift files end at: {names}.")
    if not result.converged:
        if steps >= 2:
            print("NOT CONVERGED: ep still changes the intensities.")
        elif steps and result.r_factor <= accuracy:
            print(f"ONLY ONE STEP: the phase shifts end at l = {result.finest['lm']}, so lm: {result.settings['lm']} was not "
                  "compared with a clearly\nfiner calculation. Make files with a higher l for a real test.")
        else:
            print(f"NOT CONVERGED: the phase shifts end before the intensities are stable.\nThe last step to lm: "
                  f"{result.finest['lm']} still changes them. Make files with a higher l, or use\na smaller ef.")
    short = [name for name, highest in result.highest_l.items() if highest < int(result.finest["lm"])]
    if short:
        print(f"Above its last l there is nothing for {', '.join(short)}. This part was not tested.")


def main(arguments: Sequence[str]) -> int:
    """The command ``cleed converge``."""
    parser = argparse.ArgumentParser(prog="cleed converge", description="Are lm and ep of the bulk file good enough for this "
                                     "structure? No file is changed.")
    parser.add_argument("input", type=Path, help=".inp file")
    parser.add_argument("-b", "--bulk", type=Path, help="default: the same name with .bul")
    parser.add_argument("-c", "--control", type=Path,
                        help="compare the beams of this control file. Default: the same name with .ctr, or all beams without it")
    parser.add_argument("--accuracy", type=float, default=ACCURACY, metavar="R",
                        help=f"largest R factor to the finest calculation, default {ACCURACY}")
    parser.add_argument("-p", "--processes", type=int, default=1, help="calculations at the same time, default 1")
    parser.add_argument("-o", "--output", help="also write the table to this CSV file")
    options = parser.parse_args(arguments)
    bulk = InputFile.read(options.bulk or options.input.with_suffix(".bul"))
    control = options.control or options.input.with_suffix(".ctr")
    if not options.control and not control.exists():
        control = None
    result = converge(options.input, bulk, control, accuracy=options.accuracy, processes=options.processes,
                      report=lambda text: print(text, file=sys.stderr, flush=True))
    print(f"\n{len(result.beams)} beams{f' of {control}' if control else ''}\n")
    _print(result, options.accuracy)
    if options.output:
        with open(options.output, "w", newline="", encoding="utf-8") as file:
            table = csv.writer(file)
            table.writerow(["setting", "value", "r_factor", "r_step", "largest_change", "seconds"])
            table.writerows([step.setting, step.value, f"{step.r_factor:.6f}", f"{step.change:.6f}", f"{step.largest:.6f}",
                             f"{step.seconds:.2f}"] for step in result.steps)
        print(f"Written: {options.output}")
    return 0
