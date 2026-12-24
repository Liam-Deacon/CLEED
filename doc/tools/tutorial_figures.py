#!/usr/bin/env python3
"""Run the example of doc/start_here.rst and draw its figures.

    python3 doc/tools/tutorial_figures.py <directory with the programs>

The programs are cleed_nsym, crfac and csearch. The figures are written to
doc/_static/figures. Needs numpy and matplotlib.
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import matplotlib

matplotlib.use("svg")
import matplotlib.pyplot as plt
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
FIGURES = ROOT / "doc" / "_static" / "figures"
INK, SECONDARY, GRID, THEORY = "#191919", "#666666", "#e7e7e7", "#257de0"
BEAMS = {1: "(1,1)", 2: "(1,0)", 3: "(0,1)", 4: "(0,2)", 5: "(2,0)"}


def find(directory: Path, name: str) -> str:
    """Program in the directory, or anywhere in a build directory (macOS: *.app)."""
    for path in sorted(directory.rglob(name)):
        if path.is_file() and os.access(path, os.X_OK):
            return str(path)
    sys.exit(f"{name} not found in {directory}")


def run(command, cwd):
    result = subprocess.run(command, cwd=cwd, capture_output=True, text=True, check=True)
    return result.stdout


def r_factor(output: str):
    """R factor and energy shift from the output of crfac."""
    line = [text for text in output.splitlines() if "Rp" in text][-1].split()
    return float(line[0]), float(line[2])


def style(axis):
    axis.spines[["top", "right"]].set_visible(False)
    axis.spines[["left", "bottom"]].set_color(SECONDARY)
    axis.tick_params(colors=SECONDARY, labelsize=9)
    axis.xaxis.label.set_color(SECONDARY)
    axis.yaxis.label.set_color(SECONDARY)


def save(figure, name):
    figure.savefig(FIGURES / name, metadata={"Date": None}, facecolor="white", bbox_inches="tight")
    plt.close(figure)


def plot_curves(directory: Path, results):
    figure, axes = plt.subplots(1, 2, figsize=(8.2, 5.4), sharey=True, sharex=True)
    for axis, (prefix, title, (r, shift)) in zip(axes, results):
        for number, beam in BEAMS.items():
            offset = 1.15 * (len(BEAMS) - number)
            for kind, colour, width in (("e", INK, 1.2), ("t", THEORY, 1.8)):
                energy, intensity = np.loadtxt(
                    directory / f"{prefix}.{number:02d}{kind}", comments="#", usecols=(0, 1)
                ).T
                axis.plot(energy, intensity / intensity.max() + offset, color=colour, lw=width)
            axis.axhline(offset, color=GRID, lw=0.8, zorder=0)
            if axis is axes[0]:
                axis.text(62, offset + 0.12, beam, ha="right", color=INK, fontsize=10)
        axis.set_title(f"{title}\n$R_P$ = {r:.2f}, energy shift {shift:.1f} eV", fontsize=11, color=INK, loc="left")
        axis.set_xlabel("Energy (eV)")
        axis.set_yticks([])
        axis.set_xlim(65, 505)
        style(axis)
        axis.spines["left"].set_visible(False)
    axes[0].set_ylabel("Intensity of the beam (each scaled to its maximum)", labelpad=34)
    handles = [plt.Line2D([], [], color=INK, lw=1.2), plt.Line2D([], [], color=THEORY, lw=1.8)]
    figure.legend(handles, ["experiment", "calculation"], loc="lower center", ncol=2, frameon=False,
                  fontsize=10, labelcolor=INK, bbox_to_anchor=(0.53, -0.04))
    figure.tight_layout()
    save(figure, "tutorial_iv_curves.svg")


def plot_search(log: Path):
    values = [float(m) for m in re.findall(r"^#\s*\d+ par:.* rt:\s*([0-9.]+)", log.read_text(), re.M)]
    step = np.arange(1, len(values) + 1)
    best = np.minimum.accumulate(values)
    figure, axis = plt.subplots(figsize=(6.4, 3.2))
    axis.plot(step, values, "o", color="#9dc8f7", ms=5)
    axis.step(step, best, where="post", color=THEORY, lw=2)
    axis.text(step[-1] + 0.6, best[-1], f"best: {best[-1]:.3f}", va="center", color=INK, fontsize=10)
    high = int(np.argmax(values[5:])) + 5
    axis.annotate("one trial structure", (step[high], values[high]), xytext=(step[high] + 4, values[high] + 0.12),
                  va="center", color=INK, fontsize=10, arrowprops={"arrowstyle": "-", "color": SECONDARY, "lw": 0.8})
    axis.set_xlabel("Trial structure")
    axis.set_ylabel("$R_P$")
    axis.set_ylim(0, 1)
    axis.set_xlim(0, len(values) + 7)
    axis.yaxis.grid(True, color=GRID, lw=0.8)
    axis.set_axisbelow(True)
    style(axis)
    save(figure, "tutorial_search.svg")
    return len(values), best[-1]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    programs = Path(sys.argv[1]).resolve()
    leed, rfac, search = (find(programs, name) for name in ("cleed_nsym", "crfac", "csearch"))
    os.environ.update(CLEED_PHASE=str(ROOT / "data" / "phase"), CSEARCH_LEED=leed, CSEARCH_RFAC=rfac)
    plt.rcParams.update({"font.family": "sans-serif", "svg.hashsalt": "cleed", "svg.fonttype": "path"})

    with tempfile.TemporaryDirectory() as name:
        work = Path(name)
        for path in (ROOT / "examples" / "models" / "nicu").iterdir():
            shutil.copy(path, work)
        run([leed, "-i", "Ni111_Cu.inp", "-b", "Ni111_Cu.bul", "-o", "first.res"], work)
        before = r_factor(run([rfac, "-c", "Ni111_Cu.ctr", "-t", "first.res", "-w", "before"], work))
        run([search, "-i", "Ni111_Cu.inp"], work)
        after = r_factor(run([rfac, "-c", "Ni111_Cu.ctr", "-t", "Ni111_Cu.rmin", "-w", "after"], work))
        plot_curves(work, [("before", "Atoms at the positions of nickel", before), ("after", "After the search", after)])
        steps, best = plot_search(work / "Ni111_Cu.log")
        print(f"before: R_P = {before[0]:.4f}, shift {before[1]} eV")
        print(f"after:  R_P = {after[0]:.4f}, shift {after[1]} eV, {steps} trial structures")
        print((work / "Ni111_Cu.pmin").read_text())


if __name__ == "__main__":
    main()
