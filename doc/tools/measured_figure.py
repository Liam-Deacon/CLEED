#!/usr/bin/env python3
"""Draw doc/_static/figures/measured_curves.svg: four beams of Ag(100), measured and calculated.

    CLEED_BIN=<directory with the programs> python3 doc/tools/measured_figure.py

Needs the Python package of this repository. The curves are not smoothed. Each one is divided by its mean value in the
range which is drawn, and the calculated one has the energy shift which crfac found.
"""

import sys
import tempfile
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "examples" / "measured"))
import run  # noqa: E402

BEAMS = {"1_0": (1, 0), "1_1": (1, 1), "2_0": (2, 0), "2_1": (2, 1)}
TARGET = ROOT / "doc" / "_static" / "figures" / "measured_curves.svg"
WIDTH, LEFT, RIGHT, TOP, PANEL = 420, 12, 408, 74, 112  # px of the drawing
FIRST, LAST = 45, 700  # eV


def path(energy, intensity, base, height):
    """The points of a curve as text for SVG."""
    x = LEFT + (energy - FIRST) / (LAST - FIRST) * (RIGHT - LEFT)
    return "L".join(f"{a:.1f} {b:.1f}" for a, b in zip(x, base - height * intensity))


def main():
    with tempfile.TemporaryDirectory() as folder:
        case = run.Case("ag100", Path(folder))
        curves = case.curves(case.read("fitted"), True)
        shift = case.r(curves).shift
    bottom = TOP + PANEL * len(BEAMS)
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WIDTH} {bottom + 48}" role="img" '
        'aria-labelledby="t d" font-family="Helvetica, Arial, sans-serif" font-size="16" fill="#191919">',
        '<title id="t">Measured and calculated curves of Ag(100)</title>',
        '<desc id="d">Four beams up to 694 eV. The peaks of the calculated curves are at the energies of the '
        'measured peaks. Some heights are different.</desc>',
        f'<rect width="{WIDTH}" height="{bottom + 48}" fill="#ffffff"/>',
        '<text x="12" y="24" font-weight="bold">Ag(100), intensity against energy</text>',
        '<rect x="12" y="40" width="30" height="14" fill="#dddddd" stroke="#666666"/>',
        '<text x="50" y="53">measured</text>',
        '<path d="M150 47h34" stroke="#1b66bd" stroke-width="2.4"/><text x="192" y="53">calculated with CLEED</text>',
    ]
    for number, (name, beam) in enumerate(BEAMS.items()):
        base = TOP + PANEL * (number + 1) - 6
        energy, intensity = case.measured[name].T
        grid = np.arange(np.ceil(energy[0]), energy[-1] + 0.1, 3)
        measured = np.interp(grid, energy, intensity)
        there = (curves[beam] > 0) & (curves.energy + shift >= grid[0]) & (curves.energy + shift <= grid[-1])
        moved, theory = curves.energy[there] + shift, curves[beam][there]
        measured, theory = measured / measured.mean(), theory / theory.mean()
        height = (PANEL - 16) / max(measured.max(), theory.max())
        area = path(grid, measured, base, height)
        ends = [f"{LEFT + (e - FIRST) / (LAST - FIRST) * (RIGHT - LEFT):.1f} {base}" for e in (grid[0], grid[-1])]
        parts += [
            f'<path d="M{ends[0]}L{area}L{ends[1]}z" fill="#dddddd" stroke="#666666"/>',
            f'<path d="M{path(moved, theory, base, height)}" fill="none" stroke="#1b66bd" stroke-width="2"/>',
            f'<path d="M{LEFT} {base}H{RIGHT}" stroke="#191919"/>',
            f'<text x="{RIGHT}" y="{base - PANEL + 26}" text-anchor="end">beam ({beam[0]},{beam[1]})</text>',
        ]
    for energy in range(100, 701, 100):
        x = LEFT + (energy - FIRST) / (LAST - FIRST) * (RIGHT - LEFT)
        anchor = "end" if energy == 700 else "middle"
        parts.append(f'<path d="M{x:.1f} {bottom - 6}v6" stroke="#191919"/>'
                     f'<text x="{x:.1f}" y="{bottom + 16}" text-anchor="{anchor}">{energy}</text>')
    parts.append(f'<text x="{(LEFT + RIGHT) / 2}" y="{bottom + 38}" text-anchor="middle">energy in eV</text>')
    TARGET.write_text("\n".join([*parts, "</svg>"]) + "\n", encoding="utf-8")
    print(f"{TARGET}, shift {shift} eV")


if __name__ == "__main__":
    main()
