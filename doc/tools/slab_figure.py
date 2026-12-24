"""Draw doc/_static/figures/slab_to_cleed.svg with the result of cleed.from_slab.

    python3 doc/tools/slab_figure.py

Needs the packages of the folder python, ase and matplotlib.
"""

import sys
from pathlib import Path

import matplotlib
import numpy as np

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from ase.build import add_adsorbate, fcc111  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "python"))
import cleed  # noqa: E402

INK, SECONDARY, GRID, BLUE = "#191919", "#666666", "#e7e7e7", "#257de0"
RADIUS = {"Ni": 1.0, "O": 0.62}


def column(axis, symbol, x, z, step, face, edge, shifts=range(-3, 6), style="-"):
    for i in shifts:
        axis.add_patch(plt.Circle((x + i * step, z), RADIUS[symbol], fc=face, ec=edge, lw=1.2, ls=style, zorder=4 if symbol == "O" else 3))


def main():
    slab = fcc111("Ni", (1, 1, 6), a=3.52, vacuum=10)
    slab.positions[4:, 2] += [0.02, 0.09]
    add_adsorbate(slab, "O", 1.15, "fcc")
    slab.positions[:, 2] -= slab.positions[0, 2]
    overlayer, bulk = cleed.from_slab(slab)
    a3 = np.array([float(word) for word in bulk["a3"].split()])
    step = 3.52 / 2**0.5 * 3**0.5  # side view along the first lattice vector: only y and z
    top = slab.positions[3, 2]  # the highest layer which is still bulk

    plt.rcParams.update({"font.family": "sans-serif", "font.size": 10, "svg.fonttype": "none", "svg.hashsalt": "cleed"})
    figure, (left, right) = plt.subplots(1, 2, figsize=(8.6, 5.0), sharey=True)
    for atom in slab:
        column(left, atom.symbol, atom.position[1], atom.position[2], step,
               "white" if atom.symbol == "Ni" else BLUE, INK if atom.symbol == "Ni" else BLUE)
    column(right, "Ni", slab.positions[3, 1], top, step, GRID, INK)
    for unit in range(1, 4):
        column(right, "Ni", slab.positions[3, 1] + unit * a3[1], top + unit * a3[2], step, "white", "#b3b3b3", style=":")
    for atom in overlayer.atoms:
        column(right, atom.name, slab.positions[3, 1] + atom.y, top + atom.z, step,
               "white" if atom.name == "Ni" else BLUE, INK if atom.name == "Ni" else BLUE)

    x = slab.positions[3, 1] + step
    right.annotate("", (x + a3[1], top + a3[2]), (x, top), zorder=5,
                   arrowprops={"arrowstyle": "-|>", "color": INK, "lw": 2, "shrinkA": 0, "shrinkB": 0})
    right.text(x + 1.15, top + a3[2] / 2 - 0.1, "a3", color=INK, weight="bold", va="center", zorder=6)

    for axis, title in ((left, "slab of another program"), (right, "the same surface for CLEED")):
        axis.set_xlim(-0.6, 11.2)
        axis.set_ylim(-1.6, 14.6)
        axis.set_aspect("equal")
        axis.axis("off")
        axis.set_title(title, color=INK, fontsize=11)
    left.text(5.3, 13.4, "vacuum", ha="center", color=SECONDARY)
    note = {"color": SECONDARY, "va": "center", "clip_on": False}
    right.text(11.5, (top + overlayer.atoms[0].z + top + overlayer.atoms[-1].z) / 2,
               "overlayer (.inp):\natoms which differ\nfrom the bulk", **note)
    right.text(11.5, top, "bulk unit (.bul)", **note)
    right.text(11.5, top + 2 * a3[2], "repeated by a3,\nwithout end", **note)
    figure.subplots_adjust(left=0.01, right=0.83, top=0.93, bottom=0.01, wspace=0.05)
    path = ROOT / "doc" / "_static" / "figures" / "slab_to_cleed.svg"
    figure.savefig(path, metadata={"Date": None}, facecolor="white", bbox_inches="tight")
    print(path)


if __name__ == "__main__":
    main()
