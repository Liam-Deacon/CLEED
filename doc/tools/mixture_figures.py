"""Make the pictures and all numbers of doc/mixtures.rst.

    python3 doc/tools/mixture_figures.py folder

Writes the curves and control files of the examples to a new folder, draws doc/_static/figures/mixture_*.svg and prints
the numbers. Needs the packages of the folder python, and the programs in PATH or CLEED_BIN. It takes some minutes.
"""

from __future__ import annotations

import os
import re
import shutil
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "python"))
import cleed  # noqa: E402
from cleed.mixtures import main as mix_command  # noqa: E402

FIGURES = ROOT / "doc" / "_static" / "figures"
NICU = ROOT / "examples" / "models" / "nicu"
INK, SECONDARY, GRID, BLUE, ORANGE = "#191919", "#595959", "#e2e2e2", "#1f6fc9", "#b4530a"
HCP = (1.2450, 0.7188)
#: place of copper, change of its height, and its vibration (example: 0.032)
STRUCTURES = {
    "fcc": ((0.0, 0.0), 0.0, 0.032),
    "hcp": (HCP, 0.0, 0.032),
    "fcc_fitted": ((0.0, 0.0), 0.05, 0.032),
    "hcp_fitted": (HCP, 0.05, 0.032),
    "fcc_low": ((0.0, 0.0), -0.04, 0.032),
    "fcc_high": ((0.0, 0.0), 0.10, 0.032),
    "fcc_vibrates": ((0.0, 0.0), 0.0, 0.075),
    "bare": None,
}


def write(name: str, height: int, title: str, description: str, parts: list[str]) -> None:
    text = f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 520 {height}" role="img" aria-labelledby="t d"
 font-family="sans-serif" font-size="14" fill="{INK}">
<title id="t">{title}</title>
<desc id="d">{description}</desc>
<rect width="520" height="{height}" fill="#fff"/>
"""
    (FIGURES / name).write_text(text + "\n".join(parts) + "\n</svg>\n", encoding="utf-8")


def label(x: float, y: float, text: str, anchor: str = "middle", fill: str = INK, more: str = "") -> str:
    return f'<text x="{x:g}" y="{y:g}" text-anchor="{anchor}" fill="{fill}"{more}>{text}</text>'


def domains() -> None:
    """A sketch: side view along a row of atoms, in which the layers are moved by 0, 1 or 2 thirds of the distance."""
    step, high, radius = 30, 25, 11
    parts = [label(260, 26, "Each area adds its own intensity to the spot", more=' font-weight="bold"')]

    def row(left: float, shift: int, layer: int, color: str) -> list[str]:
        y = 214 - layer * high
        return [
            f'<circle cx="{left + (i + shift / 3) * step:g}" cy="{y}" r="{radius}" fill="{color}"/>' for i in range(4)
        ]

    # Cu has the place of the third layer of nickel below it (fcc), or that of the second one (hcp)
    for number, (name, copper) in enumerate((("Cu on fcc sites", 0), ("Cu on hcp sites", 1), ("bare Ni", None)), 1):
        left = 172 * number - 139
        parts.append(f'<g stroke="{INK}" stroke-width="1.2">')
        for layer in range(3):
            parts += row(left, layer, layer, GRID)
        if copper is not None:
            parts += row(left, copper, 3, ORANGE)
        parts.append("</g>")
        middle = left + 55
        parts.append(f'<path d="M{middle} 118V76m-5 9 5-10 5 10" fill="none" stroke="{BLUE}" stroke-width="2.5"/>')
        index = f'<tspan font-size="11" dy="4">{number}</tspan>'
        parts.append(
            label(middle, 64, f'f{index}<tspan dy="-4"> · I</tspan>{index}', fill=BLUE, more=' font-size="17"')
        )
        parts.append(label(middle, 250, name))
        if number < 3:
            parts.append(label(left + 141, 64, "+", fill=BLUE, more=' font-size="20"'))
    parts.append(label(260, 280, "Side view, not to scale. A real area is much wider.", fill=SECONDARY))
    write(
        "mixture_domains.svg",
        294,
        "Three structures side by side",
        "Side view of three areas of one surface: copper above the third nickel layer, copper above the second nickel "
        "layer, and nickel without copper. The intensities of the three areas are added.",
        parts,
    )


def profile(result: cleed.Mixture, points: list[tuple[float, float]]) -> None:
    """R factor against the fraction of the second structure, with its error bar."""
    left, right, top, bottom, highest = 58, 420, 16, 280, 0.6

    def place(fraction: float, value: float) -> tuple[float, float]:
        return left + fraction * (right - left), bottom - value / highest * (bottom - top)

    parts = [f'<g stroke="{GRID}">']
    parts += [f'<path d="M{left} {place(0, v / 10)[1]:g}H{right}"/>' for v in range(7)]
    parts.append("</g>")
    parts += [label(left - 10, place(0, v / 10)[1] + 5, f"{v / 10:.1f}", "end") for v in range(7)]
    parts += [label(place(v / 5, 0)[0], bottom + 22, f"{20 * v}") for v in range(6)]
    parts.append(label((left + right) / 2, bottom + 46, "copper on hcp sites in %"))
    turned = f' transform="translate(17 {(top + bottom) / 2:g}) rotate(-90)"'
    parts.append(label(0, 0, "R factor of the mixture", more=turned))
    y = place(0, result.r_factor.value + result.var)[1]
    [(low, high)] = result.ranges[1]
    a, b = place(low, 0)[0], place(high, 0)[0]
    parts.append(f'<path d="M{a:.1f} {y:.1f}H{b:.1f}V{bottom}H{a:.1f}z" fill="{BLUE}" fill-opacity="0.18"/>')
    parts.append(f'<path d="M{left} {y:.1f}H{right}" stroke="{SECONDARY}" stroke-dasharray="3 4"/>')
    parts.append(label(right + 8, y + 5, "R + var(R)", "start", SECONDARY))
    line = " ".join("{:.1f},{:.1f}".format(*place(*point)) for point in points)
    parts.append(f'<polyline points="{line}" fill="none" stroke="{ORANGE}" stroke-width="2.5"/>')
    parts.append(label(b + 8, bottom - 10, "error bar", "start", BLUE))
    write(
        "mixture_profile.svg",
        336,
        "R factor against the fraction of copper on hcp sites",
        "The R factor falls from 0.17 without copper on hcp sites to 0.06 at 30 percent, and rises to 0.50 at 100 "
        "percent. The error bar is the range in which the curve is below the limit R + var(R).",
        parts,
    )


def calculate(folder: Path) -> dict[str, cleed.Curves]:
    """The curves of all structures."""
    result = {}
    for name, copper in STRUCTURES.items():
        surface = cleed.InputFile.read(NICU / "Ni111_Cu.inp")
        if copper:
            (x, y), height, vibration = copper
            surface.move(0, x, y, surface.atoms[0].z + height)
            surface.lines = [
                re.sub(r"dr3.*", f"dr3 {vibration} {vibration} {vibration}", line)
                if line.startswith("po: Cu")
                else line
                for line in surface.lines
            ]
        else:
            surface.lines = [line for line in surface.lines if "Cu_BVH" not in line]
        result[name] = cleed.calculate(surface, NICU / "Ni111_Cu.bul")
        result[name].write(folder / f"{name}.res")
    return result


def made_up(control: Path, curves: cleed.Curves, seed: int) -> None:
    """Measured curves for the beams of the example: 4 eV lower, on average 100 counts, on a background of 4 counts.

    The counts have the noise of Poisson, and the camera adds 1 count.
    """
    random, lines = np.random.default_rng(seed), []
    for number, line in enumerate(cleed.files.read_lines(NICU / "Ni111_Cu.ctr")):
        if not line.startswith("ef="):
            continue
        names = re.findall(r"\(([-\d.]+),([-\d.]+)\)", line)
        theory = sum(curves[float(h), float(k)] for h, k in names)
        used = theory > 1e-10
        counts = random.poisson(100 * theory[used] / theory[used].mean() + 4) + random.normal(0, 1, used.sum()) - 4
        file = control.with_name(f"{control.stem}_{number}.dat")
        np.savetxt(file, np.transpose([curves.energy[used] - 4, np.maximum(counts, 0)]), fmt="%.6g")
        lines.append(f"ef={file.name}{line[line.index(':') :]}\n")
    control.write_text("".join(lines), encoding="utf-8")


def trap(curves: dict[str, cleed.Curves]) -> None:
    """Surfaces with copper only on fcc sites. How often does R improve by more than the limit with another structure?"""
    for model, other in (("fcc", "hcp"), ("fcc", "bare"), ("fcc_vibrates", "hcp"), ("fcc_low", "bare")):
        found = []
        for seed in range(100, 120):
            made_up(Path("pure.ctr"), curves["fcc"], seed)
            result = cleed.mix("pure.ctr", [curves[model], curves[other]], shift=(-8, 0, 1))
            better = result.without[1] - result.r_factor.value
            found.append((100 * result.fractions[1], better, result.var, better > result.var))
        print(
            f"{model:13} + {other:5}",
            "fraction {:.1f} %, R better by {:.4f}, limit {:.4f}, above {:.0%}".format(*np.mean(found, axis=0)),
        )


def kept_back(curves: dict[str, cleed.Curves]) -> None:
    """Fit with four of the five curves. Has the fifth one a lower R factor with the additional structure?"""
    for model, other, true in (
        ("fcc", "hcp", 0),
        ("fcc", "hcp", 3),
        ("fcc_vibrates", "hcp", 0),
        ("fcc_low", "bare", 0),
    ):
        surface = cleed.combine([curves["fcc"], curves[other]], [100 - true, true])
        better = 0
        for seed in range(100, 106):
            made_up(Path("pure.ctr"), surface, seed)
            lines = Path("pure.ctr").read_text(encoding="utf-8").splitlines(keepends=True)
            for number, line in enumerate(lines):
                Path("fit.ctr").write_text("".join(lines[:number] + lines[number + 1 :]), encoding="utf-8")
                Path("kept.ctr").write_text(line, encoding="utf-8")
                both = cleed.mix("fit.ctr", [curves[model], curves[other]], shift=(-8, 0, 1))
                one = cleed.r_factor("fit.ctr", curves[model], options=["-s", "-8,0,1"])
                r_one, r_both = (
                    cleed.r_factor("kept.ctr", fit, options=["-s", f"{shift},{shift},1"]).value
                    for fit, shift in ((curves[model], one.shift), (both.curves, both.r_factor.shift))
                )
                better += r_one - r_both > 1e-4
        print(
            f"{true} % {other} on the surface, fitted with {model} + {other}: "
            f"the curve which was kept back is better in {better} of 30 fits"
        )


def main() -> None:
    folder = Path(sys.argv[1])
    folder.mkdir()
    domains()
    curves = calculate(folder)
    for file in NICU.glob("*"):
        if file.suffix in (".ctr", ".fsm", ".smo2"):
            shutil.copy(file, folder)
    os.chdir(folder)
    made_up(Path("made_up.ctr"), cleed.combine([curves["fcc"], curves["hcp"]], [70, 30]), 1)
    both, percent = [curves["fcc"], curves["hcp"]], range(0, 101, 2)
    values = [cleed.r_factor("made_up.ctr", cleed.combine(both, [100 - hcp, hcp])).value for hcp in percent]
    profile(cleed.mix("made_up.ctr", both), [(hcp / 100, value) for hcp, value in zip(percent, values)])
    for arguments in (
        "made_up.ctr fcc.res hcp.res -o mixed.res",
        "Ni111_Cu.ctr fcc.res hcp.res bare.res",
        "Ni111_Cu.ctr fcc_fitted.res hcp_fitted.res bare.res",
        "Ni111_Cu.ctr fcc.res fcc_high.res",
        "Ni111_Cu.ctr fcc_fitted.res fcc_fitted.res --beams 2 (0,1) (1,0)",
    ):
        print("\n$ python3 -m cleed mix -c", arguments, flush=True)
        mix_command(["-c", *arguments.split()])
    print(flush=True)
    trap(curves)
    kept_back(curves)


if __name__ == "__main__":
    main()
