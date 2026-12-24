"""Spots of LEED patterns for tests/test_patt_pattern.c, calculated in another way than in src/patt.

    python3 tests/patt_reference.py > tests/patt_reference.h

The lattice vectors of a domain are rotated or mirrored themselves, not a matrix. A spot q belongs to a
lattice with the vectors b1, b2 if q b1 and q b2 are whole numbers (Laue conditions). They cannot be larger
than |q| |b1| and |q| |b2|, therefore no spot is missing. The indices are q a1 and q a2.

Multiple scattering: a beam g of the substrate in the circle and any vector q of the superstructure, if g + q
is in the circle. Then |q| is not larger than two times the radius.
"""
from cmath import exp, pi
from fractions import Fraction
from math import floor, sqrt

ROOT3 = sqrt(3)
# name, a1, a2, radius, domains: matrix, rotation in degrees or mirror axis
STRUCTURES = [
    ("fcc100_c2x2", (1, 0), (0, 1), 1.5, [((1, 1), (-1, 1))]),
    ("hexagonal_r7", (1, -ROOT3), (1, ROOT3), 0.8, [((3, 2), (-2, 1)), 120, 120, "y", "x"]),
    ("hexagonal_r7_left_handed", (1, ROOT3), (1, -ROOT3), 0.8, [((3, 2), (-2, 1)), 60, "y"]),
    ("oblique", (1.3, 0.2), (0.4, 2.1), 1.05, [((2, 0), (1, 2)), 180]),
    ("oblique_mirrored", (1.3, 0.2), (0.4, 2.1), 1.05, [((1, 1), (0, 2)), "x"]),
    ("oblique_left_handed", (0.4, 2.1), (1.3, 0.2), 1.2, [((1, 2), (0, 3))]),
    ("rectangular_incommensurate", (1, 0), (0, 1.6), 1.05, [((1.25, 0), (0, 1)), 180]),
    ("hexagonal_incommensurate", (2, 0), (-1, ROOT3), 1.15, [((1.1, 0.2), (-0.2, 1.3)), 120, "x"]),
    ("rotated_by_30_degrees", (2, 0), (-1, ROOT3), 1.05, [((2, 0), (0, 2)), 30]),
    ("square_skewed_vectors", (1, 0), (5, 1), 0.3, [((1, 0), (7, 2)), "x", 90]),
    ("large_determinant", (1, 0), (0, 1), 0.3, [((11, 2), (-1, 10)), "y"]),
    ("clean_surface", (1, 0.1), (-0.3, 1.2), 2.3, []),
]


def dot(p, q):
    return (p.conjugate() * q).real


def vector(b1, b2, n1, n2):
    """q with q b1 = n1 and q b2 = n2"""
    det = b1.real * b2.imag - b1.imag * b2.real
    return complex(n1 * b2.imag - n2 * b1.imag, n2 * b1.real - n1 * b2.real) / det


def inside(q, radius):
    """Is q in the circle? patt also draws spots which are up to 0.1 % outside, none must be there."""
    distance = abs(q) / radius - 1
    assert not -1e-5 < distance < 0.00101, "a spot is on the circle"
    return distance < 0


def lattice(b1, b2, radius):
    """at least all vectors up to this length"""
    n1, n2 = (int(abs(b) * radius) + 1 for b in (b1, b2))
    return [vector(b1, b2, i, j) for i in range(-n1, n1 + 1) for j in range(-n2, n2 + 1)]


def spots(b1, b2, radius):
    return [q for q in lattice(b1, b2, radius) if inside(q, radius)]


def label(q, a1, a2, det):
    values = dot(q, a1), dot(q, a2)
    if all(abs(v - round(v)) < 1e-6 for v in values):
        return ""
    if det is None:
        assert all(abs(abs(v) * 100 % 1 - 0.5) > 1e-6 for v in values), "rounding"
        return ",".join(f"{v:.2f}".replace("-0.00", "0.00") for v in values)
    fractions = [Fraction(round(v * det), det) for v in values]
    assert all(abs(f - v) < 1e-9 for f, v in zip(fractions, values))
    return ", ".join(str(f) for f in fractions)


def text(value):
    return repr(float(value)).removesuffix(".0")


def structure(name, a1, a2, radius, domains):
    lines = [f"c {name}", f"{text(a1[0])} {text(a1[1])}", f"{text(a2[0])} {text(a2[1])}", str(radius), str(len(domains))]
    a1, a2 = complex(*a1), complex(*a2)
    unit = max(abs(vector(a1, a2, 1, 0)), abs(vector(a1, a2, 0, 1)))
    substrate = spots(a1, a2, radius * unit)
    result = [(q, 0, 0, f"{round(dot(q, a1))},{round(dot(q, a2))}") for q in substrate]
    b1 = b2 = None
    for i, domain in enumerate(domains):
        if isinstance(domain, tuple):
            (m11, m12), (m21, m22) = domain
            lines += [f"{m11} {m12}", f"{m21} {m22}"]
            b1, b2 = m11 * a1 + m12 * a2, m21 * a1 + m22 * a2
        elif domain in ("x", "y"):
            lines.append("S" + domain)
            sign = 1 if domain == "x" else -1
            b1, b2 = sign * b1.conjugate(), sign * b2.conjugate()
        else:
            lines.append(f"R{domain}")
            turn = exp(1j * pi * domain / 180)
            b1, b2 = b1 * turn, b2 * turn
        elements = [dot(b, vector(a1, a2, *n)) for b in (b1, b2) for n in ((1, 0), (0, 1))]
        whole = all(abs(e - round(e)) < 1e-6 for e in elements)
        det = round(abs(elements[0] * elements[3] - elements[1] * elements[2])) if whole else None
        superstructure = spots(b1, b2, radius * unit)
        result += [(q, 1, i, label(q, a1, a2, det)) for q in superstructure]
        if not whole:
            for g in substrate:
                for q in lattice(b1, b2, 2.01 * radius * unit):
                    if abs(g) > 1e-9 and abs(q) > 1e-9 and inside(g + q, radius * unit):
                        result.append((g + q, 2, i, ""))
    return "\\n".join(lines), [(q / unit, *rest) for q, *rest in result]


print("/* made by patt_reference.py: do not change it by hand */")
print("typedef struct { double x, y; int type, domain; const char *label; } reference_spot_t;")
print("typedef struct { const char *name, *input; int n_spots; const reference_spot_t *spots; } reference_t;")
table = []
for entry in STRUCTURES:
    contents, found = structure(*entry)
    print(f"\nstatic const reference_spot_t {entry[0]}[] = {{")
    for q, kind, i, name in found:
        x, y = (floor(v * 1e6 + 0.5) / 1e6 + 0.0 for v in (q.real, q.imag))
        print(f'  {{{x:.6f}, {y:.6f}, {kind}, {i}, "{name}"}},')
    print("};")
    table.append(f'  {{"{entry[0]}", "{contents}\\n", {len(found)}, {entry[0]}}},')
print("\nstatic const reference_t references[] = {", *table, "};", sep="\n")
