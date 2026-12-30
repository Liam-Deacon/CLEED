"""Compare CLEED with measured curves: calculate the cases again and print one table.

    python run.py                 the quick set, without the two slow surfaces
    python run.py --all           all cases
    python run.py ag100 tite2     only these
    python run.py --errors ag100  also error bars of the fitted coordinates
    python run.py --fit ag100     search again from the ideal surface, which takes minutes to hours
    python run.py --searches tite2   R of the results of all searches, with the settings of the search

It needs the Python package of CLEED (pip install . in the main folder). The rules are in PROTOCOL.rst.
"""

from __future__ import annotations

import argparse
import csv
import os
import subprocess  # nosec B404: starts csearch
import sys
import tempfile
import time
from pathlib import Path
from typing import NamedTuple

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pendry  # noqa: E402

import cleed  # noqa: E402

HERE = Path(__file__).resolve().parent

# imaginary part of the potential in eV
CASES = {"ag100": 4.5, "tite2": 5.8, "ni111-o": 4.0, "ir100-o": 5.7, "fe2o3": 4.4403}
SLOW = ("ir100-o", "fe2o3")
STRUCTURES = ("published", "raised", "start", "fitted", "wrong")

# The nickel curves are not copied. They are read from the older example ``examples/models/nio``.
NICKEL = {"0_1": "nio_0001.fsm", "1_0": "nio_0100.fsm", "1_1": "nio_0101.smo2", "-1_0.5": "nio_1212.fsm",
          "0_-0.5": "nio_1200.fsm", "0_0.5": "nio_0012.fsm", "-1_-0.5": "nio_1201.fsm", "-1_1.5": "nio_0112.fsm",
          "0_-1.5": "nio_3200.fsm", "0_1.5": "nio_0032.fsm"}

class Coordinate(NamedTuple):
    """One number of the tables, in angstrom.

    It is the sum of factor times position over ``terms`` (atom of the file, axis, factor). For the error bar the atoms
    of ``move`` are moved, so that this coordinate changes and those above stay. ``error`` is the published error bar.
    ``mirror``: the mirror image of the surface has the other sign and gives the same curves, so the sign is left out.
    ``known``: a reference value is available.
    """

    name: str
    terms: list[tuple[int, str, float]]
    move: list[tuple[int, str, float]]
    error: float | None = None
    mirror: bool = False
    known: bool = True


def distances(names: dict[str, float]) -> list[Coordinate]:
    """Distances of the layers, from the top. All layers above the changed one move with it."""
    return [Coordinate(name, [(i, "z", 1), (i + 1, "z", -1)], [(j, "z", 1) for j in range(i + 1)], error)
            for i, (name, error) in enumerate(names.items())]


S = 3**0.5 / 2
COORDINATES = {
    "ag100": [
        *distances({"d12": 0.03}),
        Coordinate("d23", [(1, "z", 1)], [(0, "z", 1), (1, "z", 1)], 0.03),
    ],
    "tite2": [  # the errors of the last three are from those of both atoms in table IV of the article
        *distances({"d12 (Te-Ti)": 0.024, "d23 (Ti-Te)": 0.024, "first gap": 0.016, "d45 (Te-Ti)": 0.034,
                    "d56 (Ti-Te)": 0.059, "second gap": 0.038, "d78 (Te-Ti)": 0.110, "d89 (Ti-Te)": 0.120}),
        Coordinate("third gap", [(8, "z", 1)], [(i, "z", 1) for i in range(9)], 0.068),
    ],
    "ni111-o": [
        Coordinate("O above Ni", [(0, "z", 1), (1, "z", -1)], [(0, "z", 1)]),
        Coordinate("Ni up", [(1, "z", 1), (4, "z", -1)], [(4, "z", -1)]),
        Coordinate("Ni sideways", [(1, "x", 0.5), (1, "y", S)],
                   [(1, "x", 0.5), (1, "y", S), (2, "x", 0.5), (2, "y", -S), (3, "x", -1)], mirror=True),
        Coordinate("Ni to the O axis", [(3, "y", 1)],
                   [(1, "x", S), (1, "y", -0.5), (2, "x", -S), (2, "y", -0.5), (3, "y", 1)], known=False),
        Coordinate("d12", [(1, "z", 0.75), (4, "z", 0.25), (5, "z", -0.75), (8, "z", -0.25)],
                   [(i, "z", 1) for i in range(5)], known=False),
        Coordinate("heights in layer 2", [(8, "z", 1), (5, "z", -1)],
                   [(8, "z", 0.75), *((i, "z", -0.25) for i in (5, 6, 7))], known=False),
        Coordinate("d23", [(5, "z", 0.75), (8, "z", 0.25)], [(i, "z", 1) for i in range(9)], known=False),
    ],
    "ir100-o": [
        Coordinate("O above Ir", [(0, "z", 1), (1, "z", -1)], [(0, "z", 1)]),
        Coordinate("d12", [(1, "z", 1), (3, "z", -0.5), (4, "z", -0.5)], [(0, "z", 1), (1, "z", 1), (2, "z", 1)]),
        Coordinate("heights in layer 2", [(3, "z", 1), (4, "z", -1)], [(3, "z", 0.5), (4, "z", -0.5)]),
        Coordinate("Ir-Ir below O", [(2, "x", 2)], [(1, "x", -0.5), (2, "x", 0.5)]),
        Coordinate("d23", [(3, "z", 0.5), (4, "z", 0.5), (5, "z", -1)], [(i, "z", 1) for i in range(5)]),
        Coordinate("d34", [(5, "z", 1), (7, "z", -0.5), (8, "z", -0.5)], [(i, "z", 1) for i in range(7)]),
    ],
}


def measured(case: str) -> dict[str, np.ndarray]:
    """The measured curves of ``curves.csv``: energy and intensity of each beam."""
    if case == "ni111-o":
        return {name: np.loadtxt(HERE.parent / "models" / "nio" / file) for name, file in NICKEL.items()}
    with open(HERE / case / "curves.csv", encoding="utf-8", newline="") as file:
        names, *rows = csv.reader(file)
    return {name: np.array([(float(row[0]), float(row[i])) for row in rows if row[i]])
            for i, name in enumerate(names) if i}


def write_measured(case: str, folder: Path) -> None:
    """Write the control file and one file for each curve, as crfac wants them."""
    (folder / "surface.ctr").write_text((HERE / case / "surface.ctr").read_text("utf-8"), "utf-8")
    for name, points in measured(case).items():
        np.savetxt(folder / f"{name}.dat", points, fmt="%g")


class Row(NamedTuple):
    """One line of the table. The first R factor is that of crfac, the others are those of ``pendry.py``."""

    case: str
    structure: str
    r: float
    rr: float
    r_plain: float
    r_plain_350: float
    shift: float
    range: float
    seconds: float


class Case:
    """The files of one surface and its measured curves, which are written into ``folder`` for crfac."""

    def __init__(self, name: str, folder: Path):
        self.name, self.v, self.folder = name, CASES[name], folder
        self.bulk = cleed.InputFile.read(HERE / name / "surface.bul")
        write_measured(name, folder)
        self.measured = measured(name)
        self.lines = pendry.read_control(str(folder / "surface.ctr"))

    def structures(self) -> list[str]:
        """Those which have a file."""
        return [name for name in STRUCTURES if (HERE / self.name / f"{name}.inp").exists()]

    def read(self, structure: str) -> cleed.InputFile:
        """The input file of a structure. Without a file for the start it is the published one, which is ideal then."""
        path = HERE / self.name / f"{structure}.inp"
        return cleed.InputFile.read(path if path.exists() or structure != "start" else path.with_name("published.inp"))

    def curves(self, surface: cleed.InputFile, symmetry: bool) -> cleed.Curves:
        """Calculate the curves, faster with the symmetry of the reference structure."""
        program = "cleed_sym" if symmetry and self.name != "fe2o3" else "cleed_nsym"
        return cleed.calculate(surface, self.bulk, program=program, phase=HERE / self.name)

    def r(self, curves: cleed.Curves) -> cleed.RFactor:
        """R factor of crfac."""
        return cleed.r_factor(self.folder / "surface.ctr", curves, options=["-v", str(self.v), "-s", "-15,15,0.25"])

    def row(self, structure: str) -> Row:
        """Calculate one structure and compare it."""
        start = time.perf_counter()
        curves = self.curves(self.read(structure), structure != "wrong")
        seconds = time.perf_counter() - start
        r = self.r(curves)
        plain, low = (pendry.r_factor(self.measured, self.lines, curves, self.v, last) for last in (1e9, 350))
        return Row(self.name, structure, r.value, r.rr, plain.value, low.value, r.shift, r.range, seconds)

    def values(self, surface: cleed.InputFile) -> list[float]:
        """The coordinates of the table."""
        atoms = surface.atoms
        values = [sum(factor * getattr(atoms[i], axis) for i, axis, factor in c.terms) for c in COORDINATES[self.name]]
        return [abs(value) if c.mirror else value for c, value in zip(COORDINATES[self.name], values)]

    def errors(self, surface: cleed.InputFile, step: float = 0.03) -> list[float]:
        """Error bars: the change which increases R to R (1 + RR), from a parabola through three values of R."""
        middle = self.r(self.curves(surface, True))
        errors = []
        for coordinate in COORDINATES[self.name]:
            r = []
            for sign in (-1, 1):
                moved = surface.copy()
                for i, axis, factor in coordinate.move:
                    atom = moved.atoms[i]
                    moved.move(i, **{axis: getattr(atom, axis) + sign * step * factor})
                r.append(self.r(self.curves(moved, True)).value)
            bend = (r[0] + r[1] - 2 * middle.value) / (2 * step**2)
            errors.append(float(np.sqrt(middle.value * middle.rr / bend)) if bend > 0 else float("inf"))
        return errors

    def searches(self) -> list[str]:
        """Results of the searches from all starts. For their R factors the settings are those of the search."""
        self.set_search_range()
        return [f"searches/{path.stem}" for path in sorted((HERE / self.name / "searches").glob("*.inp"))]

    def set_search_range(self) -> None:
        """The search of iridium ends at 350 eV and has only the beams which exist there."""
        if self.name != "ir100-o":
            return
        self.bulk["ef"], self.bulk["es"], self.bulk["lm"] = 350.1, 4, 11
        control = self.folder / "surface.ctr"
        lines = [line for line in control.read_text("utf-8").splitlines()
                 if line.startswith("#") or self.measured[line[3:].split(".dat")[0]][0, 0] <= 330]
        control.write_text("\n".join(lines) + "\n", "utf-8")
        self.lines = pendry.read_control(str(control))

    def fit(self) -> cleed.InputFile:
        """Search with the simplex method of csearch from ``start.inp``, with the lines of ``search.txt``."""
        surface = self.read("start")
        surface.lines += [f"{key}: {self.bulk[key]}" for key in ("a1", "a2", "m1", "m2")]
        surface.lines += (HERE / self.name / "search.txt").read_text("utf-8").splitlines()
        surface.write(self.folder / "surface.inp")
        self.set_search_range()
        self.bulk.write(self.folder / "surface.bul")
        rfac = self.folder / "rfac.sh"  # csearch gives no options to crfac, see "csearch" in the documentation
        rfac.write_text(f'#!/bin/sh\nexec "{cleed.programs.find_program("crfac")}" "$@" -v {self.v}\n', "utf-8")
        rfac.chmod(0o755)
        environment = {**os.environ, "CSEARCH_LEED": cleed.programs.find_program("cleed_sym"),
                       "CSEARCH_RFAC": str(rfac), "CLEED_PHASE": str(HERE / self.name)}
        with open(self.folder / "search.out", "w", encoding="utf-8") as output:
            subprocess.run([cleed.programs.find_program("csearch"), "-i", "surface.inp"],  # nosec B603
                           cwd=self.folder, env=environment, stdout=output, stderr=output, check=True)
        best = self.read("start")
        for i, atom in enumerate(cleed.InputFile.read(self.folder / "surface.pmin").atoms):
            best.move(i, atom.x, atom.y, atom.z)
        return best


def print_coordinates(case: Case, errors: bool) -> None:
    """Print the fitted and reference coordinates in angstrom."""
    published, start, fitted = (case.values(case.read(name)) for name in ("published", "start", "fitted"))
    ours = case.errors(case.read("fitted")) if errors else [None] * len(fitted)
    bar = "     -".rjust(7)
    label = "reference" if case.name == "ni111-o" else "published"
    print(f"\n{case.name:<22}{'start':>8}{'fitted':>8}{'+-':>7}{label:>11}{'+-':>7}{'difference':>12}")
    for coordinate, a, b, c, error in zip(COORDINATES[case.name], start, fitted, published, ours):
        literature = f"{c:11.3f}{bar if coordinate.error is None else f'{coordinate.error:7.3f}'}{b - c:12.3f}"
        print(f"  {coordinate.name:<20}{a:8.3f}{b:8.3f}{bar if error is None else f'{error:7.3f}'}"
              f"{literature if coordinate.known else '-'.rjust(11)}")


def main(arguments: list[str] | None = None) -> int:
    """Command line."""
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("case", nargs="*", help=", ".join(CASES))
    parser.add_argument("--all", action="store_true", help="also " + " and ".join(SLOW))
    parser.add_argument("--errors", action="store_true", help="error bars, two more calculations for each coordinate")
    parser.add_argument("--fit", action="store_true", help="search again, and print the structure which was found")
    parser.add_argument("--searches", action="store_true", help="results of the searches from all starts")
    options = parser.parse_args(arguments)
    unknown = set(options.case) - set(CASES)
    if unknown:
        parser.error(f"no such case: {', '.join(sorted(unknown))}")
    names = options.case or [name for name in CASES if options.all or name not in SLOW]
    if options.fit and "fe2o3" in names:
        parser.error("there is no search for fe2o3, one calculation takes minutes")
    print(f"{'case':<9}{'structure':<11}{'R crfac':>8}{'RR':>7}{'R plain':>9}{'to 350 eV':>11}{'shift':>7}{'range':>7}"
          f"{'s':>6}")
    cases = []
    with tempfile.TemporaryDirectory(prefix="cleed-measured-") as folder:
        for name in names:
            work = Path(folder) / name
            work.mkdir()
            case = Case(name, work)
            cases.append(case)
            if options.fit:
                print(case.fit())
                continue
            digits = 4 if options.searches else 3
            for structure in case.searches() if options.searches else case.structures():
                r = case.row(structure)
                print(f"{r.case:<9}{r.structure:<11}{r.r:8.{digits}f}{r.rr:7.3f}{r.r_plain:9.{digits}f}{r.r_plain_350:11.3f}"
                      f"{r.shift:7.2f}{r.range:7.0f}{r.seconds:6.0f}", flush=True)
        for case in cases:
            if not options.fit and not options.searches and "fitted" in case.structures():
                print_coordinates(case, options.errors)
    return 0


if __name__ == "__main__":
    sys.exit(main())
