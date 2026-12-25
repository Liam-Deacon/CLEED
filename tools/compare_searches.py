#!/usr/bin/env python3
"""Compare the search methods of csearch with the same structure.

Each search starts from the structure with all heights moved at random. All methods start from the same places, and only
the first R factors are counted, so that no method may calculate more structures than the others.

    python3 tools/compare_searches.py examples/models/nicu/Ni111_Cu.inp

needs the programs (CLEED_BIN or PATH), the phase shifts (CLEED_PHASE) and the Python package in python/. It writes
searches.json and, with matplotlib, searches.svg. The table says for each method how many searches have come to the best
R factor of all (within --tolerance), the median and the largest of the final R factors, how many structures the successful
searches needed until then (median), and how many structures all searches have calculated (mean).

The simplex method and Powell's method stop by themselves, often long before --evaluations. "repeated" is the simplex method
again and again until all structures are used: first from the same start as the other methods, then from other places near
this start (up to --move for each height).
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "python"))
import cleed  # noqa: E402

METHODS = {
    "simplex": "Simplex",
    "repeated": "Simplex, repeated",
    "powell": "Powell",
    "sa": "Annealing",
    "pso": "Particle swarm",
    "de": "Diff. evolution",
}


def search(structure: Path, method: str, seed: int, evaluations: int, move: float, step: float) -> dict:
    """One search in a copy of the folder, or several ones for "repeated"."""
    random = np.random.default_rng(seed)
    values: list[float] = []
    seconds = 0.0
    n_searches = 0
    first = 0.0  # changes of the heights at the start for all methods
    while n_searches == 0 or (method == "repeated" and len(values) < evaluations):
        options = ["-d", str(step), "--seed", str(seed), "--max-evals", str(evaluations - len(values))]
        with tempfile.TemporaryDirectory(prefix="cleed_") as folder:
            for path in structure.parent.iterdir():
                if path.is_file():
                    shutil.copy(path, folder)
            start = cleed.InputFile.read(structure)
            moves = first + random.uniform(-move, move, len(start.atoms))
            if n_searches == 0:
                first = moves
            for index, (atom, dz) in enumerate(zip(start.atoms, moves)):
                start.move(index, atom.x, atom.y, atom.z + dz)
            start.write(Path(folder, structure.name))
            begin = time.monotonic()
            name = "simplex" if method == "repeated" else method
            result = cleed.search(Path(folder, structure.name), method=name, options=options)
            seconds += time.monotonic() - begin
        values += [round(float(value), 4) for value in result.r_factors[: evaluations - len(values)]]
        n_searches += 1
    return {
        "method": method,
        "seed": seed,
        "options": options,
        "searches": n_searches,
        "seconds": round(seconds, 1),
        "r_factors": values,
    }


def table(results: list[dict], tolerance: float) -> str:
    """How often each method comes close to the best R factor of all searches."""
    best = min(min(result["r_factors"]) for result in results)
    lines = [f"best R factor: {best:.4f}", ""]
    lines.append(f"{'method':8} {'found':>10} {'median':>8} {'worst':>8} {'needed':>7} {'calculated':>11}")
    for method in dict.fromkeys(result["method"] for result in results):
        runs = [result["r_factors"] for result in results if result["method"] == method]
        lowest = [min(run) for run in runs]
        # structures until a search has found the minimum, only for the searches which have found it
        limit = best + tolerance
        needed = [next(i for i, value in enumerate(run, 1) if value <= limit) for run in runs if min(run) <= limit]
        found = f"{len(needed)} of {len(runs)}"
        structures = f"{np.median(needed):.0f}" if needed else "-"
        calculated = np.mean([len(run) for run in runs])
        lines.append(
            f"{method:8} {found:>10} {np.median(lowest):8.4f} {max(lowest):8.4f} {structures:>7} {calculated:11.0f}"
        )
    return "\n".join(lines)


def plot(results: list[dict], evaluations: int, path: Path) -> None:
    """The lowest R factor so far: each search (thin) and the median (thick)."""
    import matplotlib

    matplotlib.use("Agg")
    matplotlib.rcParams.update({"svg.hashsalt": "cleed", "svg.fonttype": "none", "font.size": 9})
    import matplotlib.pyplot as plt
    from matplotlib.ticker import FixedLocator, MaxNLocator, NullLocator

    methods = list(dict.fromkeys(result["method"] for result in results))
    columns = min(3, len(methods))
    rows = -(-len(methods) // columns)
    figure, axes = plt.subplots(
        rows, columns, figsize=(2.4 * columns, 2.2 * rows + 0.3), sharex=True, sharey=True, squeeze=False
    )
    for axis in axes.flat[len(methods) :]:
        axis.set_visible(False)
    for axis, method in zip(axes.flat, methods):
        runs = []
        for result in results:
            if result["method"] == method:
                lowest = np.minimum.accumulate(result["r_factors"])
                runs.append(np.append(lowest, np.full(evaluations - len(lowest), lowest[-1])))
        for run, width, alpha in [(run, 0.7, 0.35) for run in runs] + [(np.median(runs, axis=0), 2, 1)]:
            better = np.append(np.flatnonzero(np.diff(run, prepend=np.inf)), evaluations - 1)  # only the steps
            axis.step(better + 1, run[better], where="post", color="#257de0", linewidth=width, alpha=alpha)
        axis.set_title(METHODS.get(method, method), fontsize=9, loc="left", color="#191919")
        axis.set_xlim(0, evaluations)
        axis.xaxis.set_major_locator(MaxNLocator(3, integer=True))
        axis.set_yscale("log")
        axis.yaxis.set_major_locator(FixedLocator([0.01, 0.03, 0.1, 0.3, 1]))
        axis.yaxis.set_major_formatter("{x:g}")
        axis.yaxis.set_minor_locator(NullLocator())
        axis.grid(color="#e7e7e7", linewidth=0.7)
        axis.set_axisbelow(True)
        axis.spines[["top", "right", "left", "bottom"]].set_visible(False)
        axis.tick_params(length=0, colors="#666666")
    figure.supylabel("lowest R factor", fontsize=9, color="#666666")
    figure.supxlabel("calculated structures", fontsize=9, color="#666666")
    figure.tight_layout()
    figure.savefig(path, metadata={"Date": None})
    plt.close(figure)


def main(arguments: list[str] | None = None) -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("structure", type=Path, help=".inp file, the .bul and .ctr files are in the same folder")
    parser.add_argument("--methods", default=",".join(METHODS), help="default: %(default)s")
    parser.add_argument("--starts", type=int, default=10, help="number of start structures, default %(default)s")
    parser.add_argument("--evaluations", type=int, default=150, help="structures for each search, default %(default)s")
    parser.add_argument("--move", type=float, default=0.2, help="largest change of the heights in Å, default %(default)s")
    parser.add_argument("--step", type=float, default=0.2, help="option -d of csearch in Å, default %(default)s")
    parser.add_argument("--tolerance", type=float, default=0.01, help="'found' means so near to the best R factor")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2), help="searches at the same time")
    parser.add_argument("--output", type=Path, default=Path("searches"), help="files without ending, default %(default)s")
    args = parser.parse_args(arguments)
    if min(args.starts, args.evaluations, args.jobs) < 1:
        parser.error("--starts, --evaluations and --jobs must be at least 1")

    unknown = set(args.methods.split(",")) - set(METHODS)
    if unknown:
        parser.error(f"unknown method: {', '.join(sorted(unknown))}. Known are {', '.join(METHODS)}")

    os.environ["CLEED_THREADS"] = "1"  # the searches run at the same time
    tasks = [(method, seed) for seed in range(1, args.starts + 1) for method in args.methods.split(",")]
    with ThreadPoolExecutor(args.jobs) as pool:
        futures = [
            pool.submit(search, args.structure, method, seed, args.evaluations, args.move, args.step)
            for method, seed in tasks
        ]
        results = [future.result() for future in futures]
    text = table(results, args.tolerance)
    print(text)
    Path(f"{args.output}.json").write_text(json.dumps(results, indent=1) + "\n")
    try:
        plot(results, args.evaluations, Path(f"{args.output}.svg"))
    except ImportError:
        print("no figure, matplotlib is not installed")


if __name__ == "__main__":
    main()
