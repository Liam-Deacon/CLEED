"""Read and write the files of the CLEED programs."""

from __future__ import annotations

import re
from dataclasses import dataclass
from os import PathLike
from pathlib import Path
from typing import Union

import numpy as np

PathType = Union[str, "PathLike[str]"]

# Like the C code: blanks and tabs before the key, upper or lower case, and no blank is
# needed between numbers with a sign.
_ATOM = re.compile(r"[ \t]*(p[ob]):\s*(\S+)\s+", re.IGNORECASE | re.ASCII)
# like the programs: "1.d-4" and "0,1" are errors, but "0.0-1.5" are two numbers
_NUMBER = re.compile(r"\s*([-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)(?=[\s+#-]|$)")
_KEY = re.compile(r"[ \t]*([A-Za-z]\w*):([^#]*)")
_SAME_BEAM = 0.02  # tolerance of crfac for the sum of both differences


def read_lines(path: PathType) -> list[str]:
    """Lines of a text file (not with ``splitlines``, which also splits at a part of "Å")."""
    return Path(path).read_text(encoding="latin-1").rstrip("\n").split("\n")


@dataclass(frozen=True)
class Atom:
    """One atom of the overlayer (``po:``) or of the bulk (``pb:``), positions in angstrom."""

    name: str
    x: float
    y: float
    z: float


class InputFile:
    """An ``.inp`` or ``.bul`` file. Lines which are not changed stay exactly as they are."""

    def __init__(self, text: str):
        self.lines = text.rstrip("\n").split("\n") if text else []

    @classmethod
    def read(cls, path: PathType) -> InputFile:
        """Read a file."""
        return cls("\n".join(read_lines(path)))

    def write(self, path: PathType) -> None:
        """Write a file."""
        Path(path).write_text(str(self), encoding="latin-1")

    def __str__(self) -> str:
        return "\n".join(self.lines) + "\n"

    def copy(self) -> InputFile:
        """A copy which can be changed without changing this one."""
        return InputFile(str(self))

    def _find(self, key: str) -> list[int]:
        found = [(number, _KEY.match(line)) for number, line in enumerate(self.lines)]
        return [number for number, match in found if match and match[1].lower() == key.lower()]

    def __contains__(self, key: str) -> bool:
        return bool(self._find(key))

    def __getitem__(self, key: str) -> str:
        """Value of a parameter, for example ``bulk["ef"]``. The programs use the last one."""
        numbers = self._find(key)
        if not numbers:
            raise KeyError(key)
        return _KEY.match(self.lines[numbers[-1]])[2].strip()

    def __setitem__(self, key: str, value: object) -> None:
        """Set a parameter which occurs only once, for example ``bulk["ef"] = 300``."""
        numbers = self._find(key)
        if len(numbers) > 1:
            raise ValueError(f"there are {len(numbers)} lines with '{key}:', change .lines instead")
        line = f"{key}: {value}"
        if numbers:
            self.lines[numbers[0]] = line
        else:
            self.lines.append(line)

    def _atom_lines(self) -> list[tuple[int, str, list[tuple[int, int]]]]:
        """Number of the line, name, and the places of x, y and z for each atom."""
        overlayer, bulk = [], []
        for number, line in enumerate(self.lines):
            key = re.match("[ \t]*p([ob]):", line, re.IGNORECASE)
            if not key:
                continue
            start = _ATOM.match(line)
            places, end = [], start.end() if start else 0
            while start and len(places) < 3 and (match := _NUMBER.match(line, end)):
                places.append(match.span(1))
                end = match.end()
            if len(places) < 3:
                raise ValueError(f"an atom needs a name and three coordinates: {line}")
            (overlayer if key[1] in "oO" else bulk).append((number, start[2], places))
        return overlayer or bulk

    @property
    def atoms(self) -> list[Atom]:
        """The atoms in the sequence of the file.

        These are the atoms of the overlayer (``po:``), or those of the bulk (``pb:``) if there
        are no others.
        """
        return [
            Atom(name, *(float(self.lines[number][start:end]) for start, end in places))
            for number, name, places in self._atom_lines()
        ]

    def move(
        self, index: int, x: float | None = None, y: float | None = None, z: float | None = None
    ) -> None:
        """Give atom ``index`` (from 0, see :attr:`atoms`) a new position in angstrom."""
        number, _, places = self._atom_lines()[index]
        line = self.lines[number]
        for (start, end), value in reversed(list(zip(places, (x, y, z)))):
            if value is not None:
                if not np.isfinite(value):
                    raise ValueError(f"{value} is not a position")
                before, after = line[:start], line[end:]
                line = before + " " * (not before.endswith(" ")) + f"{value:.10g}"
                line += " " * (after[:1] not in ("", " ")) + after
        self.lines[number] = line


@dataclass
class Curves:
    """Calculated intensities, the content of a ``.res`` file.

    ``energy`` has n elements (eV), ``beams`` has the indices (h, k) of m beams, and
    ``intensity`` has n rows and m columns. The intensity of the incident beam is 1.
    """

    energy: np.ndarray
    beams: list[tuple[float, float]]
    intensity: np.ndarray

    @classmethod
    def read(cls, path: PathType) -> Curves:
        """Read a result file (``.res``)."""
        beams, rows, counts = {}, [], {}
        for line in read_lines(path):
            words = line.split()
            if words and words[0] == "#bi":
                try:
                    number, beam = int(words[1]), (float(words[2]), float(words[3]))
                except (IndexError, ValueError):
                    raise ValueError(f"{path}: a beam needs a number and two indices: {line}") from None
                if number in beams or beam in beams.values():
                    raise ValueError(f"{path} has the same beam twice: {line}")
                beams[number] = beam
            elif words and words[0] in ("#en", "#bn"):
                if words[0] == "#bn" and "bn" in counts:
                    raise ValueError(f"{path} has a second list of beams (#bn)")
                counts[line[1:3]] = int(words[1])
            elif words and not line.startswith("#"):
                rows.append([float(word) for word in words])
        complete = (
            beams and rows
            and sorted(beams) == list(range(counts.get("bn", len(beams))))
            and len(rows) == counts.get("en", len(rows))
            and all(len(row) == len(beams) + 1 for row in rows)
        )
        if not complete:
            raise ValueError(f"{path} is not a complete result file")
        table = np.array(rows)
        return cls(table[:, 0], [beams[index] for index in range(len(beams))], table[:, 1:])

    def write(self, path: PathType) -> None:
        """Write a result file which ``crfac`` can read."""
        step = self.energy[1] - self.energy[0] if len(self.energy) > 1 else 1.0
        lines = [
            f"#en {len(self.energy)} {self.energy[0]:f} {self.energy[-1]:f} {step:f}",
            f"#bn {len(self.beams)}",
        ]
        lines += [f"#bi {i} {h:f} {k:f} 0" for i, (h, k) in enumerate(self.beams)]
        for energy, row in zip(self.energy, self.intensity):
            lines.append(" ".join(repr(float(value)) for value in (energy, *row)))
        Path(path).write_text("\n".join(lines) + "\n", encoding="latin-1")

    def renamed(self, first: tuple[float, float], second: tuple[float, float]) -> Curves:
        """The same curves with other names of the beams.

        ``first`` and ``second`` are the names which the new beams (1,0) and (0,1) have now. An example is a domain which is
        rotated by 180 degrees on a surface with a threefold axis: ``curves.renamed((0, 1), (1, 0))``. This is only
        correct at normal incidence.
        """
        matrix = np.array([first, second], dtype=float)
        if abs(np.linalg.det(matrix)) < 1e-6:
            raise ValueError(f"{first} and {second} have the same direction")
        beams = np.array(self.beams) @ np.linalg.inv(matrix)
        return Curves(self.energy, [(float(h), float(k)) for h, k in np.round(beams, 6) + 0.0], self.intensity)

    def __getitem__(self, beam: tuple[float, float]) -> np.ndarray:
        """Intensities of one beam: ``curves[1, 0]``, or ``curves[0.33, 0]`` for 1/3."""
        distances = abs(np.array(self.beams) - beam).sum(axis=1)
        if distances.min() > _SAME_BEAM:
            raise KeyError(beam)
        return self.intensity[:, distances.argmin()]
