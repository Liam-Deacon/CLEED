"""Read and write the files of the CLEED programs."""

from __future__ import annotations

import re
from dataclasses import dataclass
from os import PathLike
from pathlib import Path
from typing import Union

import numpy as np

PathType = Union[str, "PathLike[str]"]

_NUMBER = r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"
_ATOM = re.compile(rf"^(\s*p[ob]:\s*)(\S+)(\s+)({_NUMBER})(\s+)({_NUMBER})(\s+)({_NUMBER})(?=\s|$)(.*)$")
_KEY = re.compile(r"^\s*([A-Za-z]\w?):(.*)$")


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
        self.lines = text.splitlines()

    @classmethod
    def read(cls, path: PathType) -> InputFile:
        """Read a file."""
        return cls(Path(path).read_text(encoding="latin-1"))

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
        return [number for number, match in found if match and match[1] == key]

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

    def _atom_lines(self) -> list[tuple[int, re.Match]]:
        found = [(number, _ATOM.match(line)) for number, line in enumerate(self.lines)]
        return [(number, match) for number, match in found if match]

    @property
    def atoms(self) -> list[Atom]:
        """The atoms in the sequence of the file."""
        return [Atom(m[2], float(m[4]), float(m[6]), float(m[8])) for _, m in self._atom_lines()]

    def move(
        self, index: int, x: float | None = None, y: float | None = None, z: float | None = None
    ) -> None:
        """Give atom ``index`` (from 0, see :attr:`atoms`) a new position in angstrom."""
        number, match = self._atom_lines()[index]
        parts = list(match.groups())
        for part, value in ((3, x), (5, y), (7, z)):
            if value is not None:
                if not np.isfinite(value):
                    raise ValueError(f"{value} is not a position")
                parts[part] = f"{value:.6f}"
        self.lines[number] = "".join(parts)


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
        beams, rows = [], []
        for line in Path(path).read_text(encoding="latin-1").splitlines():
            if line.startswith("#bi"):
                h, k = line.split()[2:4]
                beams.append((float(h), float(k)))
            elif line.strip() and not line.startswith("#"):
                rows.append([float(word) for word in line.split()])
        if not beams or not rows or any(len(row) != len(beams) + 1 for row in rows):
            raise ValueError(f"{path} is not a complete result file")
        table = np.array(rows)
        return cls(table[:, 0], beams, table[:, 1:])

    def write(self, path: PathType) -> None:
        """Write a result file which ``crfac`` can read."""
        step = self.energy[1] - self.energy[0] if len(self.energy) > 1 else 1.0
        lines = [
            f"#en {len(self.energy)} {self.energy[0]:f} {self.energy[-1]:f} {step:f}",
            f"#bn {len(self.beams)}",
        ]
        lines += [f"#bi {i} {h:f} {k:f} 0" for i, (h, k) in enumerate(self.beams)]
        for energy, row in zip(self.energy, self.intensity):
            lines.append(f"{energy:.2f} " + " ".join(f"{value:.6e}" for value in row))
        Path(path).write_text("\n".join(lines) + "\n", encoding="latin-1")

    def __getitem__(self, beam: tuple[float, float]) -> np.ndarray:
        """Intensities of one beam: ``curves[1, 0]``."""
        for index, (h, k) in enumerate(self.beams):
            if abs(h - beam[0]) < 1e-3 and abs(k - beam[1]) < 1e-3:
                return self.intensity[:, index]
        raise KeyError(beam)
