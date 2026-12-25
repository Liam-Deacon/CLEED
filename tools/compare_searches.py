#!/usr/bin/env python3
"""Compare the search methods of csearch with the same structure.

Each search starts from the structure with all heights moved at random. Atoms with the same name and height (up to 0.01 Å)
get the same change, because they can belong together (sr: in the input file). All methods get the same start structures, and no method
may use more structures than the others.

    python3 tools/compare_searches.py examples/models/nicu/Ni111_Cu.inp

needs the programs (CLEED_BIN or PATH), the phase shifts (CLEED_PHASE) and the Python package in python/. The files of the
structure must be in one folder, without folders in it. It writes searches.json and, with matplotlib, searches.svg.

The value of a structure is what csearch minimises: R factor + penalty (rt in the .log file). The table says for each
method how many searches have come to the best value of all (within --tolerance), the median and the largest of the final
values, how many structures the successful searches needed until then (median), and how many structures the searches with
a result have used (mean). A structure with a penalty above 1 cannot be the result. csearch calculates it only as one of the first two.
It also counts as used, and is null in searches.json.

The simplex method and Powell's method stop by themselves, often long before --evaluations. "repeated" is the simplex method
again and again until all structures are used: first from the same start as the other methods, then from other places near
this start (up to --move for each height).

"scan" first calculates up to --scan-points rough structures, up to --move away from the start (0.4 Å if --move is 0). A
rough structure needs only a part of the time of an exact one. It counts as this part (--scan-cost), so that all methods get about the same time. The
part depends on the structure: measure it, because a value which is too small is not fair to the other methods. These
structures are null in searches.json. "scan" and "repeated" know how large --move is, the other methods only know --step.

The other methods stop near a minimum, but not always in it. With --refine 60 each search leaves its last 60 structures for
a simplex search from its best structure (and angles, if they are fitted), with a first step of 0.05 Å.
"""

from __future__ import annotations

import argparse
import json
import math
import os
import re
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
    "scan": "Rough scan",
}


def evaluations(log: Path) -> list[float | None]:
    """R factor + penalty of each structure in a .log file of csearch, None if it cannot be the result (penalty above 1)."""
    lines = re.findall(r"^#\s*\d+ par:.*\b(rfmax|rf):.* rg:\s*(\S+)\s+rt:\s*(\S+)", log.read_text("latin-1"), re.M)
    return [None if kind == "rfmax" or float(penalty) > 1 else float(value) for kind, penalty, value in lines]


def moved(start: cleed.InputFile, move: float, random: np.random.Generator) -> cleed.InputFile:
    """Another structure, each height changed by up to `move`. Atoms with the same name and height stay together."""
    result = start.copy()
    changes = random.uniform(-move, move, len(start.atoms))
    order = sorted(range(len(start.atoms)), key=lambda index: (start.atoms[index].name, start.atoms[index].z))
    for number, index in enumerate(order):
        atom, below = start.atoms[index], order[number - 1]
        if number and start.atoms[below].name == atom.name and atom.z - start.atoms[below].z < 0.01:
            changes[index] = changes[below]
        result.move(index, atom.x, atom.y, atom.z + changes[index])
    return result


def one_search(structure: Path, start: list[cleed.InputFile], method: str, options: list[str]) -> tuple:
    """csearch in a copy of the folder. `start` is a structure, and a bulk file if it is not the one in the folder.

    Returns the values of all structures, the best structure with its bulk file (or None), and the error."""
    with tempfile.TemporaryDirectory(prefix="cleed_") as folder:
        for path in structure.parent.iterdir():
            if path.is_file():
                shutil.copy(path, folder)
        project = structure.name.split(".")[0]
        for file, name in zip(start, (structure.name, project + ".bul")):
            file.write(Path(folder, name))
        log = Path(folder, project + ".log")
        log.unlink(missing_ok=True)
        best = error = None
        try:
            result = cleed.search(Path(folder, structure.name), method=method, options=options)
            best = [result.surface, result.bulk]
        except cleed.CleedError as exception:
            error = exception
        return evaluations(log) if log.exists() else [], best, error


def search(
    structure: Path,
    method: str,
    seed: int,
    limit: int,
    move: float,
    step: float,
    refine: int = 0,
    scan: tuple[int, float] = (200, 0.4),
) -> dict:
    """One search, or several ones for "repeated". The last `refine` structures are for the refinement of the best one.

    `scan` is the number of rough structures and the time of one of them, as a part of the time of an exact one."""
    random = np.random.default_rng(seed)
    first = start = moved(cleed.InputFile.read(structure), move, random)
    values: list[float | None] = [None] * math.ceil(scan[0] * scan[1]) if method == "scan" else []
    if len(values) >= limit - refine:
        raise cleed.CleedError(f"{method}: no time is left for exact structures after {scan[0]} rough ones")
    best, best_value = None, np.inf
    begin = time.monotonic()
    n_searches = 0
    while n_searches == 0 or (method == "repeated" and len(values) < limit - refine):
        left = limit - refine - len(values)
        options = ["-d", str(step), "--seed", str(seed), "--max-evals", str(left)]
        if method == "scan":
            options += ["--scan-points", str(scan[0])] + (["--scan-span", str(move)] if move > 0 else [])
        new, end, error = one_search(structure, [start], "simplex" if method == "repeated" else method, options)
        if len(new) > left:  # a swarm always calculates all its structures once
            raise cleed.CleedError(f"{method} needs at least {len(new) + refine} structures for this example")
        # a repeated search can end with an error if only a few structures are left, or if its start is outside of zr:
        if not new or (error and n_searches == 0):
            raise cleed.CleedError(f"{method}, start {seed}: {error or 'no structure in the .log file'}")
        if end is not None and numbers(new).min() < best_value:
            best, best_value = end, numbers(new).min()
        values += new
        n_searches += 1
        start = moved(first, move, random)
    if refine and best is not None:
        new, _, error = one_search(structure, best, "simplex", ["-d", "0.05", "--max-evals", str(refine)])
        values += new
        if error:
            print(f"{method}, start {seed}, refinement: {error}", file=sys.stderr)
    return {
        "method": method,
        "seed": seed,
        "step": step,
        "move": move,
        "limit": limit,
        "refine": refine,
        "searches": n_searches,
        "seconds": round(time.monotonic() - begin, 1),
        "values": values,
    }


def numbers(values: list[float | None]) -> np.ndarray:
    """The values with infinity for the structures which cannot be the result."""
    return np.array([np.inf if value is None else value for value in values])


def table(results: list[dict], tolerance: float) -> str:
    """How often each method comes close to the best value of all searches."""
    best = min(numbers(result["values"]).min() for result in results)
    lines = [f"best R factor + penalty: {best:.4f}", ""]
    lines.append(f"{'method':8} {'found':>10} {'median':>8} {'worst':>8} {'needed':>7} {'used':>6}")
    for method in dict.fromkeys(result["method"] for result in results):
        runs = [numbers(result["values"]) for result in results if result["method"] == method]
        lowest = [run.min() for run in runs]
        # structures until a search has found the minimum, only for the searches which have found it
        limit = best + tolerance
        needed = [next(i for i, value in enumerate(run, 1) if value <= limit) for run in runs if run.min() <= limit]
        found = f"{len(needed)} of {len(runs)}"
        structures = f"{np.median(needed):.0f}" if needed else "-"
        used = np.mean([len(run) for run in runs if np.isfinite(run.min())] or [0])  # not the failed searches
        lines.append(
            f"{method:8} {found:>10} {np.median(lowest):8.4f} {max(lowest):8.4f} {structures:>7} {used:6.0f}"
        )
    return "\n".join(lines)


def plot(results: list[dict], limit: int, path: Path) -> None:
    """The lowest value so far: each search (thin) and the median (thick)."""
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
                lowest = np.minimum.accumulate(numbers(result["values"]))
                runs.append(np.append(lowest, np.full(limit - len(lowest), lowest[-1])))
        for run, width, alpha in [(run, 0.7, 0.35) for run in runs] + [(np.median(runs, axis=0), 2, 1)]:
            better = np.append(np.flatnonzero(run < np.append(np.inf, run[:-1])), limit - 1)  # only the steps
            shown = np.maximum(run[better], 1e-4)  # the .log file has four decimals, and there is no 0 on this axis
            axis.step(better + 1, shown, where="post", color="#257de0", linewidth=width, alpha=alpha)
        refined = any(result.get("refine") for result in results if result["method"] == method)
        title = METHODS.get(method, method) + (" + simplex" if refined else "")
        axis.set_title(title, fontsize=9, loc="left", color="#191919")
        axis.set_xlim(0, limit)
        axis.xaxis.set_major_locator(MaxNLocator(3, integer=True))
        axis.set_yscale("log")
        axis.yaxis.set_major_locator(FixedLocator([0.01, 0.03, 0.1, 0.3, 1]))
        axis.yaxis.set_major_formatter("{x:g}")
        axis.yaxis.set_minor_locator(NullLocator())
        axis.grid(color="#e7e7e7", linewidth=0.7)
        axis.set_axisbelow(True)
        axis.spines[["top", "right", "left", "bottom"]].set_visible(False)
        axis.tick_params(length=0, colors="#666666")
    figure.supylabel("lowest R factor + penalty", fontsize=9, color="#666666")
    figure.supxlabel("structures", fontsize=9, color="#666666")
    figure.tight_layout()
    figure.savefig(path, metadata={"Date": None})
    plt.close(figure)


def main(arguments: list[str] | None = None) -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("structure", type=Path, help=".inp file, the .bul and .ctr files are in the same folder")
    parser.add_argument("--methods", default=",".join(METHODS), help="default: %(default)s")
    parser.add_argument("--starts", type=int, default=10, help="number of start structures, default %(default)s")
    parser.add_argument("--evaluations", type=int, default=150, help="most structures for each search, default %(default)s")
    parser.add_argument("--move", type=float, default=0.2, help="largest change of each height in Å, default %(default)s")
    parser.add_argument("--step", type=float, default=0.2, help="option -d of csearch in Å, default %(default)s")
    parser.add_argument("--refine", type=int, default=0, help="structures for the refinement, default %(default)s")
    parser.add_argument("--scan-points", type=int, default=200, help="rough structures of the scan, default %(default)s")
    parser.add_argument("--scan-cost", type=float, default=0.4, help="time of a rough structure, exact: 1, default %(default)s")
    parser.add_argument("--tolerance", type=float, default=0.01, help="'found' means so near to the best value")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2), help="searches at the same time")
    parser.add_argument("--output", type=Path, default=Path("searches"), help="files without ending, default %(default)s")
    args = parser.parse_args(arguments)
    if min(args.starts, args.evaluations, args.jobs, args.scan_points) < 1:
        parser.error("--starts, --evaluations, --jobs and --scan-points must be at least 1")
    if not 0 < args.scan_cost <= 1:
        parser.error("--scan-cost must be greater than 0 and not above 1")
    if not 0 <= args.refine < args.evaluations:
        parser.error("--refine must be at least 0 and less than --evaluations")

    unknown = set(args.methods.split(",")) - set(METHODS)
    if unknown:
        parser.error(f"unknown method: {', '.join(sorted(unknown))}. Known are {', '.join(METHODS)}")

    os.environ["CLEED_THREADS"] = "1"  # the searches run at the same time
    tasks = [(method, seed) for seed in range(1, args.starts + 1) for method in args.methods.split(",")]
    with ThreadPoolExecutor(args.jobs) as pool:
        futures = [
            pool.submit(
                search,
                args.structure,
                method,
                seed,
                args.evaluations,
                args.move,
                args.step,
                args.refine,
                (args.scan_points, args.scan_cost),
            )
            for method, seed in tasks
        ]
        results = []
        for (method, seed), future in zip(tasks, futures):
            try:
                results.append(future.result())
            except cleed.CleedError as error:  # the other searches can take hours, so they are not lost
                print(f"no result: {error}", file=sys.stderr)
                results.append({"method": method, "seed": seed, "error": str(error), "values": [None]})
    if all("error" in result for result in results):
        sys.exit("no search has a result")
    text = table(results, args.tolerance)
    print(text)
    Path(f"{args.output}.json").write_text(json.dumps(results, indent=1) + "\n")
    try:
        plot(results, args.evaluations, Path(f"{args.output}.svg"))
    except ImportError:
        print("no figure, matplotlib is not installed")


if __name__ == "__main__":
    main()
