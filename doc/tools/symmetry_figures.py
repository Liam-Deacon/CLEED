"""Draw doc/_static/figures/symmetry_elements.svg with the result of cleed.find_symmetry.

    python3 doc/tools/symmetry_figures.py

Needs the package of the folder python.
"""

import itertools
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "python"))
import cleed  # noqa: E402

FIGURES = ROOT / "doc" / "_static" / "figures"
INK, GREY, BLUE, RED = "#191919", "#8a8a8a", "#257de0", "#c2362b"
SCALE = 42  # pixels for one angstrom
SIZE = (420, 400)  # of the drawing, the legend is below


def write(name, title, description, body, height):
    text = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {SIZE[0]} {height}" width="{SIZE[0]}" height="{height}" '
        'role="img" aria-labelledby="t d" font-family="Helvetica, Arial, sans-serif" font-size="14">',
        f'<title id="t">{title}</title>', f'<desc id="d">{description}</desc>',
        f'<rect width="{SIZE[0]}" height="{height}" fill="white"/>', *body, "</svg>", ""]  # fmt: skip
    (FIGURES / name).write_text("\n".join(text))
    print(FIGURES / name)


def label(x, y, text, **style):
    options = " ".join(f'{key.replace("_", "-")}="{value}"' for key, value in {"fill": INK, **style}.items())
    return f'<text x="{x:.0f}" y="{y:.0f}" {options}>{text}</text>'


def triangle(x, y):
    corners = [(x + 9 * np.sin(angle), y - 9 * np.cos(angle)) for angle in np.radians([0, 120, 240])]
    return '<polygon points="' + " ".join(f"{a:.1f},{b:.1f}" for a, b in corners) + f'" fill="{RED}" stroke="white"/>'


def elements(overlayer, bulk, result):
    a = np.array([[float(word) for word in bulk[key].split()[:2]] for key in ("a1", "a2")])
    matrix = np.array([[float(word) for word in bulk[key].split()[:2]] for key in ("m1", "m2")])
    cell = matrix @ a
    middle = cell.sum(axis=0) / 2

    def pixels(point):
        x, y = (np.asarray(point) - middle) * SCALE
        return SIZE[0] / 2 + x, SIZE[1] / 2 - y

    def everywhere(point):
        for i, j in itertools.product(range(-3, 4), repeat=2):
            x, y = pixels(point + (i, j) @ cell)
            if -40 < x < SIZE[0] + 40 and -40 < y < SIZE[1] + 40:
                yield x, y

    body = ['<clipPath id="view"><rect width="420" height="400"/></clipPath><g clip-path="url(#view)">']
    heights = sorted({round(atom.z, 1) for atom in overlayer.atoms if atom.name.startswith("Ni")})
    layers = [atom for atom in overlayer.atoms if atom.name.startswith("Ni") and atom.z > heights[-1] - 0.5]
    lower = [atom for atom in overlayer.atoms if atom.name.startswith("Ni") and atom.z < heights[-1] - 0.5]
    oxygen = [atom for atom in overlayer.atoms if not atom.name.startswith("Ni")]
    for atoms, radius, style in ((lower, 0.32, f'fill="#d9d9d9" stroke="{GREY}"'),
                                 (layers, 1.1, f'fill="none" stroke="{GREY}" stroke-width="1.5"'),
                                 (oxygen, 0.55, f'fill="#cfe2f9" stroke="{BLUE}" stroke-width="2"')):  # fmt: skip
        for atom in atoms:
            body += [f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius * SCALE:.1f}" {style}/>'
                     for x, y in everywhere(np.array([atom.x, atom.y]))]
    body.append("</g>")

    corners = np.array([(0, 0), (1, 0), (1, 1), (0, 1)]) @ cell
    outline = " ".join("{:.1f},{:.1f}".format(*pixels(corner)) for corner in corners)
    body.append(f'<clipPath id="cell"><polygon points="{outline}"/></clipPath><g clip-path="url(#cell)">')
    for line in result.lines:
        along = np.array([np.cos(np.radians(line.angle)), np.sin(np.radians(line.angle))])
        normal = np.array([-along[1], along[0]])
        style = f'stroke="{RED}" stroke-width="3"'
        if line.glide:
            style = f'stroke="{INK}" stroke-width="1.5" stroke-dasharray="7 5"'
        shifts = np.array(list(itertools.product(range(-2, 3), repeat=2))) @ cell
        for row in np.unique(((line.x, line.y) + shifts) @ normal.round(12) // 1e-3) * 1e-3:
            place = row * normal
            ends = [pixels(place + sign * 20 * along) for sign in (-1, 1)]
            body.append('<path d="M{:.1f} {:.1f}L{:.1f} {:.1f}" '.format(*ends[0], *ends[1]) + f"{style}/>")
    body.append(f'</g><polygon points="{outline}" fill="none" stroke="{INK}" stroke-width="1.5"/>')
    for axis in result.axes:
        for i, j in itertools.product(range(-1, 3), repeat=2):
            place = np.array(axis[1:]) + (i, j) @ cell
            if (abs(place @ np.linalg.inv(cell) - 0.5) < 0.5001).all():
                body.append(triangle(*pixels(place)))
    y = SIZE[1] + 24
    body += [f'<circle cx="22" cy="{y - 5}" r="10" fill="#cfe2f9" stroke="{BLUE}" stroke-width="2"/>', label(42, y, "oxygen"),
             f'<circle cx="22" cy="{y + 23}" r="12" fill="none" stroke="{GREY}" stroke-width="1.5"/>',
             label(42, y + 28, "first layer of nickel"),
             f'<circle cx="22" cy="{y + 51}" r="8" fill="#d9d9d9" stroke="{GREY}"/>', label(42, y + 56, "second layer"),
             triangle(232, y - 4), label(262, y, "threefold axis"),
             f'<path d="M216 {y + 23}h34" stroke="{RED}" stroke-width="3"/>', label(262, y + 28, "mirror line"),
             f'<path d="M216 {y + 51}h34" stroke="{INK}" stroke-width="1.5" stroke-dasharray="7 5"/>',
             label(262, y + 56, "glide line")]  # fmt: skip
    write("symmetry_elements.svg", "Symmetry of Ni(111)-p(2x2)-O",
          "Top view of the surface with one oxygen atom in each cell. Three threefold axes are in the cell. Mirror lines go "
          "through the oxygen atom in three directions, and glide lines are half way between them.", body, y + 74)  # fmt: skip


def main():
    model = ROOT / "examples" / "models" / "nio" / "Ni111_2x2O"
    overlayer, bulk = (cleed.InputFile.read(f"{model}{ending}") for ending in (".inp", ".bul"))
    elements(overlayer, bulk, cleed.find_symmetry(overlayer, bulk))


if __name__ == "__main__":
    main()
