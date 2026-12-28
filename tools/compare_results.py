#!/usr/bin/env python3
"""Compare result files of cleed_nsym or cleed_sym from different computers.

python tools/compare_results.py <reference.res> <other.res> [...] [--limit 2e-6]

The compilers and the mathematical libraries round differently. The beams and energies must be the same. The difference
of two intensities is divided by the intensity, or by 1/10000 of the largest one for weaker beams. A number which is not
finite is an error, in both files.

Where the limit comes from: with 17 digits instead of the 7 in the files, the results of four examples on Arm, on Intel
and in WebAssembly differ by 1e-12 or less. So only the last digit of the files can change, by 1. This is 1e-6 or less
of the intensity, and the limit is twice as large.
"""

import argparse
import math
import sys
from pathlib import Path

LIMIT = 2e-6


def read(path):
    """The lines which must be equal, the energies, and the intensities of each energy."""
    lines = Path(path).read_text(encoding="latin-1").splitlines()
    beams = [line.split() for line in lines if line.startswith(("#en", "#bn", "#bi"))]
    rows = [line.split() for line in lines if line.strip() and not line.startswith("#")]
    if not beams or not rows:
        sys.exit(f"{path}: no intensities")
    if not all(math.isfinite(float(value)) for row in rows for value in row):
        sys.exit(f"{path}: a number is not finite")
    return beams, [row[0] for row in rows], [[float(value) for value in row[1:]] for row in rows]


def difference(reference, other):
    """The largest relative difference, see above."""
    if reference[:2] != other[:2] or [len(row) for row in reference[2]] != [len(row) for row in other[2]]:
        return float("inf")
    smallest = 1e-4 * max(abs(value) for row in reference[2] for value in row)
    worst = 0.0
    for row, others in zip(reference[2], other[2]):
        for one, two in zip(row, others):
            if one != two and smallest == 0:    # all intensities of the reference are 0
                return float("inf")
            if one != two:
                worst = max(worst, abs(one - two) / max(abs(one), smallest))
    return worst


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("reference")
    parser.add_argument("others", nargs="+")
    parser.add_argument("--limit", type=float, default=LIMIT)
    options = parser.parse_args()
    reference, worst = read(options.reference), 0.0
    for name in options.others:
        value = difference(reference, read(name))
        worst = max(worst, value)
        text = "other beams, energies or numbers" if value == float("inf") else f"{value:.1e}"
        print(f"{text:10} {'' if value <= options.limit else 'TOO LARGE '}{name}")
    return int(worst > options.limit)


if __name__ == "__main__":
    sys.exit(main())
