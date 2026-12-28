"""Draw the figures of doc/accuracy.rst with the results of a search and of "cleed errors".

    python3 doc/tools/accuracy_figures.py

Needs the programs of CLEED (see CLEED_BIN), numpy and matplotlib. It takes a few minutes.
"""

import csv
import shutil
import sys
import tempfile
from pathlib import Path

import matplotlib
import numpy as np

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "python"))
import cleed  # noqa: E402
from cleed.__main__ import main as command  # noqa: E402

FIGURES = ROOT / "doc" / "_static" / "figures"
INK, SECONDARY, GRID, BLUE, RED = "#191919", "#666666", "#e7e7e7", "#257de0", "#c0354a"


def two_kinds_of_error_bars(rows, path):
    """All pairs of two heights with R below the limit. The third height is always fitted again."""
    names = [row["coordinate"] for row in rows[:2]]
    x, y = (float(row["best"]) for row in rows[:2])
    matrix = np.array([[float(row[f"covariance with {name}"]) for name in names] for row in rows[:2]])
    angle = np.linspace(0, 2 * np.pi, 200)
    border = np.linalg.cholesky(matrix) @ [np.cos(angle), np.sin(angle)]
    fixed, refitted = 1 / np.sqrt(np.linalg.inv(matrix)[0, 0]), np.sqrt(matrix[0, 0])
    touch = matrix[1, 0] / refitted  # height of the points where the area is widest

    plt.rcParams.update({"font.family": "sans-serif", "font.size": 11, "svg.fonttype": "none", "svg.hashsalt": "cleed"})
    figure, axis = plt.subplots(figsize=(5.4, 4.7), layout="constrained")
    axis.fill(x + border[0], y + border[1], fc="#d8e8fb", ec=BLUE, lw=1.5)
    axis.text(x + 0.013, y + 0.0215, "R below the limit", color=BLUE, ha="right")
    axis.plot(x, y, "o", color=INK, ms=5)
    for size, level, start, color, text in (
        (fixed, -0.027, 0, INK, f"(1) nickel fixed: \u00b1{fixed:.3f} \u00c5"),
        (refitted, -0.037, touch, RED, f"(2) nickel fitted again: \u00b1{refitted:.3f} \u00c5"),
    ):
        for sign in (-1, 1):
            axis.plot([x + sign * size] * 2, [y + sign * start, y + level], ":", color=color, lw=1)
            axis.plot(x + sign * size, y + sign * start, "o" if start == 0 else "s", color=color, ms=4)
        axis.annotate("", (x - size, y + level), (x + size, y + level),
                      arrowprops={"arrowstyle": "<->", "color": color, "shrinkA": 0, "shrinkB": 0})
        axis.text(x, y + level - 0.0008, text, color=color, ha="center", va="top")
    axis.plot([x - fixed, x + fixed], [y, y], "-", color=INK, lw=1)
    axis.set(xlim=(x - 0.033, x + 0.033), ylim=(y - 0.044, y + 0.026), aspect="equal",
             xlabel="height of the copper atom (\u00c5)", ylabel="height of the upper nickel layer (\u00c5)")
    axis.tick_params(colors=SECONDARY, labelsize=9)
    axis.spines[["top", "right"]].set_visible(False)
    figure.savefig(path, metadata={"Date": None})


def main():
    with tempfile.TemporaryDirectory() as folder:
        for file in (ROOT / "examples" / "models" / "nicu").iterdir():
            shutil.copy(file, folder)
        project = Path(folder, "Ni111_Cu")
        cleed.search(f"{project}.inp")
        if command(["errors", f"{project}.inp"]) != 0:
            raise SystemExit(1)
        with open(f"{project}_errors.csv", encoding="utf-8", newline="") as file:
            two_kinds_of_error_bars(list(csv.DictReader(file)), FIGURES / "error_bars_two_kinds.svg")
        shutil.copy(f"{project}_errors.png", FIGURES / "error_bars_nicu.png")


if __name__ == "__main__":
    main()
