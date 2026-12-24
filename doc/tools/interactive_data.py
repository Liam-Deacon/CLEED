#!/usr/bin/env python3
"""Calculate the data of the interactive figure in doc/start_here.rst.

    CLEED_BIN=<directory with the programs> python3 doc/tools/interactive_data.py

Needs the Python package of this repository (python3 -m pip install .). The curves are those
which crfac compares: smoothed, and the theory with the best energy shift.
"""

import json
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import cleed
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
EXAMPLE = ROOT / "examples" / "models" / "nicu"
TARGET = ROOT / "doc" / "_static" / "interactive" / "nicu_data.js"
HEIGHTS = np.round(np.arange(5.80, 6.4001, 0.02), 2)
ENERGY = np.arange(70, 499, 3)
BEAMS = ["(1,1)+(2,-1)", "(1,0)", "(0,1)", "(0,2)", "(2,0)"]  # sequence of the control file


def curve(energy, intensity):
    """Values at ENERGY from 0 to 100, None outside of the measured range."""
    values = np.interp(ENERGY, energy, intensity, left=np.nan, right=np.nan)
    scaled = values * 100 / intensity.max()
    return [None if np.isnan(value) else max(0, round(value)) for value in scaled]


def structure(z):
    surface = cleed.InputFile.read(EXAMPLE / "Ni111_Cu.inp")
    surface.move(0, z=z)
    surface.move(1, z=4.076)  # the two nickel layers as in the best structure
    surface.move(2, z=2.031)
    curves = cleed.calculate(surface, EXAMPLE / "Ni111_Cu.bul", phase=ROOT / "data" / "phase")
    result = cleed.r_factor(EXAMPLE / "Ni111_Cu.ctr", curves)
    compared = cleed.compare(EXAMPLE / "Ni111_Cu.ctr", curves)
    return result, compared


def main():
    with ThreadPoolExecutor(8) as pool:
        results = list(pool.map(structure, HEIGHTS))
    data = {
        "energy": ENERGY.tolist(),
        "beams": BEAMS,
        "nickel": 4.076,
        "experiment": [curve(item.energy, item.experiment) for item in results[0][1]],
        "structures": [
            {"z": z, "r": round(result.value, 3), "shift": result.shift,
             "theory": [curve(item.energy, item.theory) for item in compared]}
            for z, (result, compared) in zip(HEIGHTS.tolist(), results)
        ],
    }
    text = json.dumps(data, separators=(",", ":"))
    TARGET.write_text("/* made by doc/tools/interactive_data.py */\nwindow.CLEED_NICU=" + text + ";\n")
    for item in data["structures"]:
        print(f"{item['z']:.2f} A  R_P = {item['r']:.3f}  shift {item['shift']:5.1f} eV")
    print(f"{TARGET}: {TARGET.stat().st_size // 1024} kB")


if __name__ == "__main__":
    main()
