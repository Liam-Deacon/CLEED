"""Redraw the calculated figures for How CLEED calculates.

From the checkout with the cleed package, its programs and NumPy installed:
    python doc/tools/how_it_works.py
All constants and the first-order calculation are for examples/models/nicu only.
"""

from pathlib import Path

import cleed
import numpy as np
from numpy.polynomial.legendre import leggauss, legval, legvander

ROOT = Path(__file__).resolve().parents[2]
FIG = ROOT / "doc/_static/figures"
PHASE = ROOT / "data/phase"
MODEL = ROOT / "examples/models/nicu"
CONTROL = MODEL / "Ni111_Cu.ctr"
BULK = MODEL / "Ni111_Cu.bul"
SURFACE = MODEL / "Ni111_Cu.inp"
HART = 27.2113962
C = HART * 0.529177249**2 / 2  # eV Å², src/include/leed_def.h
A = np.array([[1.245, -2.1564], [1.245, 2.1564]])
G = 2 * np.pi * np.linalg.inv(A)[:, 0]  # (1,0)
ORDER = np.arange(10)
X, W = leggauss(32)
P = legvander(X, 9)


def phases(element, energy):
    """These two files have seven characters per phase. Adjacent signs can touch."""
    lines = (PHASE / f"{element}_BVH.phs").read_text().splitlines()
    grid = np.array(lines[1::2], float)
    rows = np.genfromtxt(lines[2::2], delimiter=7)
    # Cu lacks l=9. As in linpphasend.c, use zero for the missing column.
    return np.array(
        [np.interp((energy + 8) / HART, grid, col) for col in rows.T]
        + [np.zeros_like(energy)] * (10 - rows.shape[1])
    )


def thermal(delta, energy, rms):
    """Project the damped angular sum back onto P_0 ... P_9 by quadrature."""
    t = np.exp(1j * delta) * np.sin(delta)
    angular = P @ ((2 * ORDER + 1) * t)
    factor = np.exp(-(rms**2) * (energy + 8) / C * (1 - X))
    return P.T @ (W * angular * factor) / 2


def single(energy):
    """One encounter with any site, including all repeats of the three bulk planes.

    This is the first term in the atomic scattering matrices, not a Born
    approximation to an atom. Keep exactly the same optical potential, angular
    cutoff, temperature projection, flux and surface step as cleed_nsym.
    """
    k = np.sqrt((energy + 8 + 4j) / C)
    q = np.sqrt(k * k - G @ G)
    flux = np.sqrt(1 - C * (G @ G) / energy)
    delta = {s: phases(s, energy) for s in ("Cu", "Ni")}
    result = []
    for i, e in enumerate(energy):

        # Both helpers run immediately at this energy. Neither escapes the loop.
        def backscatter(element, rms):
            tau = thermal(delta[element][:, i], e, rms)  # noqa: B023
            return legval(-q[i] / k[i], (2 * ORDER + 1) * tau) / k[i]  # noqa: B023

        def path(x, y, z):
            return np.exp(1j * ((k[i] + q[i]) * (6.09 - z) - G @ [x, y]))  # noqa: B023

        surface = path(1.245, -0.7188, 4.06) + path(1.245, 0.7188, 2.03)
        period = path(0, 0, 0) + path(1.245, -0.7188, -2.033) + path(1.245, 0.7188, -4.066)
        bulk = period / (1 - np.exp(1j * (k[i] + q[i]) * 6.099))
        f = backscatter("Cu", 0.032) + backscatter("Ni", 0.025) * (surface + bulk)
        reflected = 2j * np.pi * f / (np.linalg.det(A) * q[i])
        result.append(flux[i] * abs(reflected * np.exp(1.25j * (k[i] + q[i]))) ** 2)
    return np.array(result)


def pendry(beam):
    step = np.diff(beam.energy)

    def y(intensity):
        mid = (intensity[:-1] + intensity[1:]) / 2
        slope = np.diff(intensity) / step
        norm = mid**2 + (4 * slope) ** 2
        return np.divide(mid * slope, norm, out=np.zeros_like(mid), where=norm > 0)

    u, v = y(beam.experiment), y(beam.theory)
    return u, v, (step @ (u - v) ** 2) / (step @ (u * u + v * v))


def scan():
    """A vertical cut like notebook 2. Leave both Ni heights fixed."""
    surface = cleed.InputFile.read(SURFACE)
    surface.move(1, z=4.076)
    surface.move(2, z=2.031)
    heights = np.arange(612, 621) / 100
    values = []
    for z in heights:
        surface.move(0, z=z)
        curves = cleed.calculate(surface, BULK, phase=PHASE)
        values.append(cleed.r_factor(CONTROL, curves))
    return heights, values


# Keep the lines and text editable. All four plots have the same 360-unit width.
def text(x, y, label, anchor="start"):
    return f'<text x="{x}" y="{y}" text-anchor="{anchor}">{label}</text>'


def key(x, y, style, label):
    return f'<path class="{style}" d="M{x} {y-4}h23"/>' + text(x + 28, y, label)


def picture(name, height, title, description, parts):
    svg = f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 360 {height}"
 role="img" aria-labelledby="how-{name}-title how-{name}-desc" class="how-plot">
<title id="how-{name}-title">{title}</title>
<desc id="how-{name}-desc">{description}</desc>
<style>
.how-plot {{background:#fff;color:#182d41;font:13px sans-serif;--wave:#0069b4;--alt:#ae480d}}
.how-plot text {{fill:currentColor}}
.how-plot path {{stroke:currentColor;fill:none;stroke-width:1.6}}
.how-plot .grid {{stroke-width:.65;opacity:.35}}
.how-plot .wave {{stroke:var(--wave);stroke-width:2}}
.how-plot .alt {{stroke:var(--alt);stroke-dasharray:6 3}}
.how-plot .dots {{stroke-dasharray:2 2}}
.how-plot circle {{fill:var(--wave)}}
</style>
"""
    path = FIG / f"how_{name}.svg"
    path.write_text(svg + "\n".join(parts) + "\n</svg>\n", encoding="utf-8")
    print(path.name, path.stat().st_size, "bytes")


class Panel:
    def __init__(self, parts, top, height, title, xticks, yticks):
        self.parts = parts
        self.x = lambda x: 45 + 292 * (x - xticks[0]) / (xticks[-1] - xticks[0])
        self.y = lambda y: top + height * (yticks[-1] - y) / (yticks[-1] - yticks[0])
        parts.append(text(9, top - 12, title))
        for x in xticks:
            parts.append(text(round(self.x(x)), top + height + 17, f"{x:g}", "middle"))
        for y in yticks:
            row = round(self.y(y), 1)
            parts.append(text(39, row + 4, f"{y:g}", "end"))
            parts.append(f'<path class="grid" d="M45 {row}h292"/>')

    def line(self, x, y, style, compact=False):
        points = " ".join(
            f"{u:.0f},{v:.1f}" if compact else f"{u:.1f},{v:.1f}" for u, v in zip(self.x(x), self.y(y))
        )
        self.parts.append(f'<path class="{style}" d="M{points}"/>')

    def dot(self, x, y):
        self.parts.append(f'<circle cx="{self.x(x):.1f}" cy="{self.y(y):.1f}" r="3"/>')


def atom():
    parts = [
        key(48, 19, "wave", "s (ℓ = 0)"),
        key(145, 19, "alt", "p (1)"),
        key(234, 19, "dots", "d (2)"),
    ]
    energy = np.arange(70, 231, 2)
    panel = Panel(
        parts, 57, 87, "Cu phase (rad) against gun energy (eV)", [70, 110, 150, 190, 230], [-3, 0, 3]
    )
    for phase, style in zip(phases("Cu", energy), ("wave", "alt", "dots")):
        panel.line(energy, phase, style)
        panel.dot(150, phase[energy == 150].item())
    parts.extend([key(47, 191, "wave", "all Cu phases"), key(200, 191, "alt", "only s, p, d")])
    panel = Panel(
        parts,
        227,
        109,
        "At 150 eV, |f| (Å) against scattering angle (°)",
        [0, 45, 90, 135, 180],
        [0, 0.5, 1, 1.5],
    )
    angle = np.arange(181)
    delta = phases("Cu", 150)
    terms = (2 * ORDER + 1) * np.exp(1j * delta) * np.sin(delta)
    for cutoff, style in [(10, "wave"), (3, "alt")]:
        f = legval(np.cos(np.radians(angle)), terms[:cutoff]) / np.sqrt((158 + 4j) / C)
        panel.line(angle, abs(f), style)
    picture(
        "atom",
        365,
        "Copper, from phases to scattering",
        "The first three phases vary with energy. Higher partial waves strongly change forward scattering.",
        parts,
    )


def scattering(curves):
    parts = [key(24, 20, "wave", "cleed_nsym"), key(169, 20, "alt", "single scattering")]
    panel = Panel(
        parts, 59, 137, "Beam (1,0), % of incident flux", [110, 130, 150, 170, 190], [0, 1, 2, 3, 4]
    )
    e = curves.energy
    use = (e >= 110) & (e <= 190)
    for y, style in [(curves[1, 0], "wave"), (single(e), "alt")]:
        panel.line(e[use], 100 * y[use], style)
        print(style, "at 150 eV", y[e == 150])
    parts.append(text(190, 235, "Gun energy (eV)", "middle"))
    picture(
        "paths",
        245,
        "One encounter or many?",
        "Single scattering overestimates the peak near 130 eV "
        "and underestimates intensity at 150 eV.",
        parts,
    )


def comparison(curves):
    parts = [key(40, 20, "dots", "experiment"), key(200, 20, "wave", "theory")]
    ticks = [110, 130, 150, 170, 190]
    iv = Panel(parts, 59, 89, "Beam (1,0), smoothed intensity × 100", ticks, [0, 1, 2, 3])
    yp = Panel(parts, 206, 104, "Pendry Y (1/eV)", ticks, [-0.15, 0, 0.15])
    parts.append(text(190, 348, "Experimental energy (eV)", "middle"))
    for shift in (-6, 0, 6):
        options = ["-s", str(shift)]
        result = cleed.r_factor(CONTROL, curves, options=options)
        beam = cleed.compare(CONTROL, curves, options=options)[1]
        u, v, rp = pendry(beam)
        print(shift, rp, result)
        display = "inline" if shift == -6 else "none"
        parts.append(f'<g data-shift="{shift}" display="{display}">')
        for panel, x, obs, calc in [
            (iv, beam.energy, 100 * beam.experiment, 100 * beam.theory),
            (yp, beam.energy[:-1] + 0.25, u, v),
        ]:
            use = (x >= ticks[0]) & (x <= ticks[-1])
            panel.line(x[use], calc[use], "wave", compact=True)
            panel.line(x[use], obs[use], "dots", compact=True)
        parts.append(
            text(
                180,
                375,
                f"{shift:+d} eV    ·    Rₚ  {rp:.3f} for (1,0)    ·    {result.value:.3f} overall",
                "middle",
            )
        )
        parts.append("</g>")
    picture(
        "pendry",
        387,
        "Aligning theory with experiment",
        "The slopes of two smoothed curves give the Y functions below. "
        "The R factors use the whole overlap, including energies outside this view.",
        parts,
    )


def shifts(initial):
    """Record the default crfac grid for the input and the fit in Start here."""
    model = cleed.InputFile.read(SURFACE)
    for atom_index, height in enumerate([6.157515, 4.076178, 2.030643]):
        model.move(atom_index, z=height)
    fitted = cleed.calculate(model, BULK, phase=PHASE)
    energy = np.arange(-10, 10.5, 0.5)

    def scores(curves):
        values = [
            cleed.r_factor(CONTROL, curves, options=["-s", str(x)]).value for x in energy
        ]
        best = cleed.r_factor(CONTROL, curves)
        if min(values) != best.value or energy[np.argmin(values)] != best.shift:
            raise ValueError("The individual shifts disagree with the default crfac scan")
        print("best", best, "range", min(values), max(values))
        return np.array(values)

    before, after = scores(initial), scores(fitted)
    parts = [key(44, 18, "alt", "Input 6.09 Å"), key(194, 18, "wave", "Fit 6.16 Å")]
    panel = Panel(
        parts, 58, 141, "Pendry R for all five curves", [-10, -5, 0, 5, 10], [0, 0.4, 0.8, 1.2]
    )
    panel.line(energy, before, "alt")
    panel.line(energy, after, "wave")
    parts.append(text(190, 237, "Shift added to theory (eV)", "middle"))
    for delta, a, b in zip(energy, before, after):
        x = panel.x(delta)
        parts.append(
            f'<g data-offset="{delta:g}" data-input="{a:.6f}" data-fit="{b:.6f}" '
            f'display="{"inline" if delta == -0.5 else "none"}">'
            f'<path class="dots" d="M{x:.1f} 58V199"/>'
            f'<rect x="{x-3:.1f}" y="{panel.y(a)-3:.1f}" width="6" height="6" fill="var(--alt)"/>'
            f'<circle cx="{x:.1f}" cy="{panel.y(b):.1f}" r="3.5"/></g>'
        )
    for row, label, data in [(262, "Input", before), (282, "Fit", after)]:
        best = data.argmin()
        parts.append(text(180, row, f"{label} minimum   {data[best]:.3f} at {energy[best]:g} eV", "middle"))
    picture(
        "shift",
        294,
        "The change in alignment after fitting the structure",
        "The dashed input curve has its lowest score at −6 eV. "
        "The solid fitted curve has a much lower minimum at −0.5 eV.",
        parts,
    )


def search():
    z, results = scan()
    values = np.array([r.value for r in results])
    # Interpolate the two crossings nearest the best sampled height.
    best = values.argmin()
    limit = values[best] * (1 + results[best].rr)
    left = np.interp(limit, values[best::-1], z[best::-1])
    right = np.interp(limit, values[best:], z[best:])
    print(z, values, "limit", limit, "crossings", left, right)
    parts = [key(26, 19, "wave", "height scan"), key(193, 19, "alt", "error level")]
    panel = Panel(
        parts,
        59,
        152,
        "Rₚ for five curves, nickel fixed",
        [6.12, 6.14, 6.16, 6.18, 6.20],
        [0.06, 0.1, 0.15, 0.2],
    )
    panel.line(z, values, "wave")
    for x, y in zip(z, values):
        panel.dot(x, y)
    panel.line(np.array([z[0], z[-1]]), np.array([limit, limit]), "alt")
    for x in [left, right]:
        panel.line(np.array([x, x]), np.array([limit, 0.06]), "dots")
    parts.extend([text(190, 249, "Copper height (Å)", "middle")])
    picture(
        "search",
        259,
        "Cut through the minimum",
        "The error level crosses the scan on either side of 6.16 Å. Nickel heights stay fixed.",
        parts,
    )


if __name__ == "__main__":
    theory = cleed.calculate(SURFACE, BULK, phase=PHASE)
    atom()
    scattering(theory)
    comparison(theory)
    search()
    shifts(theory)
