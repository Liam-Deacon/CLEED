#!/usr/bin/env python3
"""Draw doc/_static/figures/potential_energy.svg: the potential of the crystal against the energy.

    python3 doc/tools/potential_figure.py

Needs numpy and matplotlib.
"""

from pathlib import Path

import matplotlib

matplotlib.use("svg")
import matplotlib.pyplot as plt
import numpy as np

FIGURE = Path(__file__).resolve().parents[1] / "_static" / "figures" / "potential_energy.svg"
INK, SECONDARY, GRID, BLUE = "#191919", "#666666", "#e7e7e7", "#257de0"

# For each surface c0 to c3 of the formula, and points from measured curves. A point is the middle of a range of 100 eV,
# -10 eV plus the shift with the smallest R factor in this range for a calculation with "vr: -10", and the length of
# all curves in this range (eV), which is its weight.
SURFACES = {
    "Ir(100)-(2×1)-O": ((-11.89, -0.14, -89.19, 18.12), [
            (106, -9.75, 492), (201, -7.75, 876), (301, -6.50, 1242), (401, -6.75, 1710), (500, -5.75, 1890),
            (600, -5.25, 2330), (671, -5.75, 329),
    ]),
    "Ag(100)": ((-10.85, 0.00, -67.79, 13.70), [
            (103, -4.75, 186), (200, -3.75, 398), (301, -2.75, 674), (401, -2.25, 768), (500, -2.25, 983),
            (600, -2.50, 796),
    ]),
    "TiTe$_2$": ((-8.74, 0.03, -55.10, 14.29), [
            (109, -4.50, 369), (202, -3.00, 653), (301, -3.00, 758), (401, -2.50, 988), (479, -2.50, 488),
    ]),
}


def potential(energy, c):
    """Real part of the potential in eV."""
    return np.maximum(c[0], c[1] + c[2] / np.sqrt(energy + c[3]))


def main():
    plt.rcParams.update({"font.family": "sans-serif", "svg.hashsalt": "cleed", "svg.fonttype": "path"})
    energy = np.linspace(30, 700, 400)
    figure, axes = plt.subplots(1, len(SURFACES), figsize=(9.4, 3.4), sharey=True)
    for axis, (name, (c, points)) in zip(axes, SURFACES.items()):
        at, wanted, length = np.array(points).T
        difference = np.average(wanted - potential(at, c), weights=length)
        axis.axhline(np.average(wanted, weights=length), color=SECONDARY, lw=1.2, ls="--")
        axis.plot(energy, potential(energy, c) + difference, color=BLUE, lw=2)
        axis.plot(at, wanted, "o", color=INK, ms=5)
        axis.set_title(name, fontsize=11, color=INK, loc="left")
        axis.set_xlabel("Energy (eV)", color=SECONDARY)
        axis.grid(True, axis="y", color=GRID, lw=0.8)
        axis.set_axisbelow(True)
        axis.set_xlim(0, 720)
        axis.spines[["top", "right"]].set_visible(False)
        axis.spines[["left", "bottom"]].set_color(SECONDARY)
        axis.tick_params(colors=SECONDARY, labelsize=9)
        print(f"{name}: moved by {difference:.2f} eV")
    axes[0].set_ylabel("$V_r$ (eV)", color=SECONDARY)
    figure.tight_layout()
    figure.savefig(FIGURE, metadata={"Date": None}, facecolor="white", bbox_inches="tight")


if __name__ == "__main__":
    main()
