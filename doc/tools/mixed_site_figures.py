"""Make the pictures and numbers of doc/mixed_sites.rst.

    python3 doc/tools/mixed_site_figures.py folder

Writes the files of the example to a new folder, draws doc/_static/figures/mixed_sites*.svg and prints the numbers.
Needs the package of the folder python, and the programs in PATH or CLEED_BIN. It takes some minutes.
"""

from __future__ import annotations

import os
import re
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "python"))
import cleed  # noqa: E402

FIGURES = ROOT / "doc" / "_static" / "figures"
NICU = ROOT / "examples" / "models" / "nicu"
INK, SECONDARY, GRID, BLUE, ORANGE = "#191919", "#595959", "#e2e2e2", "#1f6fc9", "#b4530a"
COPPER, PLATINUM = "Cu_BVH", "Pt_rel_tjl"
HEIGHTS = 6.09, 6.14, 6.19
CONCENTRATIONS = [round(0.1 * number, 1) for number in range(11)]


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


def sites() -> None:
    """A sketch: the surface from above. 30 % of the atoms are orange, on random sites or in one area."""
    rows, columns, step = 8, 8, 27
    number = round(0.3 * rows * columns)
    mixed = np.random.default_rng(3).permutation(rows * columns) < number
    areas = np.arange(rows * columns) % columns * rows + np.arange(rows * columns) // columns >= rows * columns - number
    parts = []
    for left, orange, title, below, formula in (
        (22, mixed, "Mixed sites", "one line po: with both elements", "add the amplitudes"),
        (282, areas, "Two areas", "one calculation for each area", "add the intensities"),
    ):
        middle = left + (columns - 1) * step / 2 + 13
        parts.append(label(middle, 24, title, more=' font-weight="bold"'))
        parts.append(f'<g stroke="{INK}" stroke-width="1">')
        for site, is_orange in enumerate(orange):
            x, y = left + 13 + site % columns * step, 48 + site // columns * step
            parts.append(f'<circle cx="{x}" cy="{y}" r="12" fill="{ORANGE if is_orange else GRID}"/>')
            if is_orange:
                parts.append(f'<path d="M{x - 5} {y}H{x + 5}" stroke="#fff" stroke-width="2.5"/>')
        parts.append("</g>")
        parts.append(label(middle, 276, below))
        parts.append(label(middle, 298, formula, fill=BLUE))
    write(
        "mixed_sites.svg",
        312,
        "Mixed sites and areas",
        "Two surfaces from above, each with 30 percent copper atoms and 70 percent nickel atoms on the same lattice. "
        "Left: the copper atoms are on random sites. Right: all copper atoms are together in one area.",
        parts,
    )


def curve(curves: list[tuple[str, str, list[float], float]]) -> None:
    """R factor against the concentration: name, colour, R factors, limit of the error bar."""
    left, right, top, bottom, highest = 58, 420, 16, 280, 0.8

    def place(part: float, value: float) -> tuple[float, float]:
        return left + part * (right - left), bottom - value / highest * (bottom - top)

    parts = [f'<g stroke="{GRID}">']
    parts += [f'<path d="M{left} {place(0, v / 5)[1]:g}H{right}"/>' for v in range(5)]
    parts.append("</g>")
    parts += [label(left - 10, place(0, v / 5)[1] + 5, f"{v / 5:.1f}", "end") for v in range(5)]
    parts += [label(place(v / 5, 0)[0], bottom + 22, f"{20 * v}") for v in range(6)]
    parts.append(label((left + right) / 2, bottom + 46, "concentration in %"))
    turned = f' transform="translate(17 {(top + bottom) / 2:g}) rotate(-90)"'
    parts.append(label(0, 0, "R factor", more=turned))
    for name, color, values, limit in curves:
        dash = ' stroke-dasharray="7 4"' if color == BLUE else ""
        line = " ".join("{:.1f},{:.1f}".format(*place(*point)) for point in zip(CONCENTRATIONS, values))
        parts.append(f'<polyline points="{line}" fill="none" stroke="{color}" stroke-width="2.5"{dash}/>')
        parts += [
            '<circle cx="{:.1f}" cy="{:.1f}" r="4.5" fill="{}"/>'.format(*place(part, value), color)
            for part, value in zip(CONCENTRATIONS, values)
            if value <= limit
        ]
        parts.append(label(right + 8, place(1, values[-1])[1] + 5, name, "start", color))
    write(
        "mixed_sites_loop.svg",
        336,
        "R factor against the concentration",
        "For copper in nickel, the R factor is between 0.08 and 0.10 at all concentrations. For platinum in nickel, it "
        "has a deep minimum at 30 percent and rises to 0.14 at 0 percent and to 0.61 at 100 percent.",
        parts,
    )


def surface(element: str, part: float, height: float) -> cleed.InputFile:
    """Ni(111) with a top layer in which a part of the atoms are of the other element."""
    text = (NICU / "Ni111_Cu.inp").read_text(encoding="latin-1")
    line = f"po: {element}*{part}+Ni_BVH*{round(1 - part, 6)} 0. 0. {height} dr1 0.055/0.043\n"
    return cleed.InputFile(re.sub(r"po: Cu_BVH.*\n", line, text))


def loop(element: str, control: str | Path, bulk: cleed.InputFile) -> tuple[list[float], float]:
    """Best R factor of the three heights for each concentration, and the limit R + var(R)."""
    values = []
    for part in CONCENTRATIONS:
        fits = [
            (cleed.r_factor(control, cleed.calculate(surface(element, part, height), bulk)), height)
            for height in HEIGHTS
        ]
        best, height = min(fits, key=lambda fit: fit[0].value)
        values.append((best.value, best.value * (1 + best.rr)))
        print(f"{part:.1f}  {best.value:.4f}  {height}", flush=True)
    limit = min(values)[1]
    inside = [part for part, (value, _) in zip(CONCENTRATIONS, values) if value <= limit]
    print(f"{element}: R + var(R) = {limit:.4f}, below it: {inside[0]} to {inside[-1]}\n", flush=True)
    return [value for value, _ in values], limit


def made_up(control: Path, curves: cleed.Curves) -> None:
    """Measured curves for the beams of the example, 4 eV lower, with the noise of 100 counts for each point."""
    random, lines = np.random.default_rng(1), []
    for number, line in enumerate(cleed.files.read_lines(NICU / "Ni111_Cu.ctr")):
        if line.startswith("ef="):
            names = re.findall(r"\(([-\d.]+),([-\d.]+)\)", line)
            theory = sum(curves[float(h), float(k)] for h, k in names)
            used = theory > 1e-10
            counts = random.poisson(100 * theory[used] / theory[used].mean())
            np.savetxt(control.with_name(f"{number}.dat"), np.transpose([curves.energy[used] - 4, counts]), fmt="%g")
            lines.append(f"ef={number}.dat{line[line.index(':') :]}\n")
    control.write_text("".join(lines), encoding="utf-8")


def main() -> None:
    folder = Path(sys.argv[1])
    folder.mkdir()
    os.environ.setdefault("CLEED_PHASE", str(ROOT / "data" / "phase"))
    sites()
    text = (NICU / "Ni111_Cu.bul").read_text(encoding="latin-1")
    results = [("Cu, measured", ORANGE, *loop(COPPER, NICU / "Ni111_Cu.ctr", cleed.InputFile(text)))]
    bulk = cleed.InputFile(re.sub(r"ef:.*", "ef: 286.1", text))  # the phase shifts of platinum end at 300 eV
    surface(PLATINUM, 0.3, HEIGHTS[1]).write(folder / "platinum.inp")
    made_up(folder / "made_up.ctr", cleed.calculate(folder / "platinum.inp", bulk))
    results.append(("Pt, made up", BLUE, *loop(PLATINUM, folder / "made_up.ctr", bulk)))
    curve(results)


if __name__ == "__main__":
    main()
