"""Worked example. These adapters are not part of the CLEED package interface.

Run python examples/search_methods.py with the CLEED library, SciPy >= 1.12
and cma. Add --full for the largest budget and --cleed to include a calculated
Cu/Ni(111) reference with cleed_nsym. No measured curves are used.
Both invented problems shift peaks away from 70 eV. The linear terms
vanish only at the target.

Each invented fit starts afresh at each budget. All searches use the same
sequence of starting points per seed. On convergence, spend the remaining
calls on another start. Keep the lowest R, even from an unfinished start.

For a benchmark, first select e.g. 20 independent surfaces with known structures,
multiple starts and noise replicates at measured noise levels. Freeze the beam
sets, bounds, R factor, hit limits, failure and stopping rules and budgets in full
calculations before fitting. Report all attempts and uncertainty across surfaces.
"""

from __future__ import annotations

import argparse
from hashlib import sha256
from pathlib import Path

import numpy as np

import cleed
from cleed.fitting import FitError, Group, Objective, Parameter, fit

ROOT = Path(__file__).resolve().parents[1]
SEEDS = range(1, 11)
MAX_DISTANCE = 0.02
MAX_R = 0.01


def _search(method, package, seed, settings, minimise):
    if type(seed) is not int or not 0 <= seed < 2**32:
        raise ValueError("give an integer seed from 0 to 2**32 - 1")

    def search(evaluate, parameters, start, tolerance):
        """Return the last population width in each parameter's unit, zero for fixed values."""
        initial = evaluate(start)
        active = [i for i, p in enumerate(parameters) if not p.fixed]
        steps = np.zeros(len(parameters))
        if not active:
            return steps
        origin = np.array(start)[active]
        scale = np.array([parameters[i].step for i in active])
        low, high = np.array([parameters[i].bounds for i in active]).T
        bounds = ((low - origin) / scale, (high - origin) / scale)

        def physical(x):
            # Rounding the conversion back to physical units can cross a bound.
            return np.clip(origin + scale * x, low, high)

        def score(x):
            point = np.array(start, dtype=float)
            point[active] = physical(x)
            return evaluate(point).total

        def converged(population):
            steps[active] = np.ptp(physical(np.asarray(population)), axis=0)
            return np.all(steps <= tolerance)

        minimise(score, bounds, initial.total, converged)
        return steps

    search.driver = dict(method=method, package=package.__name__, version=package.__version__,
                         seed=seed, settings=settings.copy())
    return search


def differential_evolution(*, seed: int):
    """Make a serial SciPy search. The seed is dimensionless. Each free coordinate uses its own step."""
    try:
        import scipy
        from scipy.optimize import differential_evolution as evolve
    except ImportError as error:
        raise ImportError("install differential evolution with python -m pip install 'scipy>=1.12'") from error
    if np.lib.NumpyVersion(scipy.__version__) < "1.12.0":
        raise ImportError("upgrade with python -m pip install 'scipy>=1.12'")

    settings = dict(strategy="best1bin", popsize=5, mutation=(0.5, 1.0), recombination=0.7,
                    init="latinhypercube", updating="immediate", polish=False, workers=1, tol=0, atol=0,
                    maxiter=1000)

    def minimise(score, bounds, initial, converged):
        first = True

        def trial(x):
            nonlocal first
            # SciPy replaces the first member with x0. We already evaluated the exact start.
            if first:
                first = False
                return initial
            try:
                return score(x)
            except (TypeError, ValueError, StopIteration) as error:
                # SciPy interprets these as map or iteration errors.
                raise RuntimeError(f"{type(error).__name__}: {error}") from error

        def stop(intermediate_result):
            return converged(intermediate_result.population)

        result = evolve(trial, list(zip(*bounds)), x0=np.zeros(len(bounds[0])), seed=seed,
                        callback=stop, **settings)
        if not converged(result.population):
            raise RuntimeError(f"population still wider than tolerance: {result.message}")

    return _search("differential_evolution", scipy, seed, settings, minimise)


def cma_es(*, seed: int):
    """Make a serial CMA-ES search. The seed is dimensionless. Initial sigma is one parameter step."""
    try:
        import cma
    except ImportError as error:
        raise ImportError("install CMA-ES with python -m pip install cma") from error

    settings = dict(sigma=1.0, maxstd="unlimited", randn="RandomState", verb_log=0, verbose=-10)

    def minimise(score, bounds, initial, converged):
        # Own the random stream, including for seed zero. Leave NumPy's global generator alone.
        options = dict(bounds=bounds, seed=np.nan, randn=np.random.RandomState(seed).randn,
                       maxstd=np.inf, verb_log=settings["verb_log"], verbose=settings["verbose"])
        strategy = cma.CMAEvolutionStrategy(np.zeros(len(bounds[0])), settings["sigma"], options)
        while True:
            population = strategy.ask()
            scores = [score(x) for x in population]
            if converged(population):
                return
            strategy.tell(population, scores)

    return _search("cma_es", cma, seed, settings, minimise)


def _invented(name):
    target = (0.12, -0.08)
    energy = np.arange(40, 120.5, 0.5)

    def calculate(surface, values):
        x, y = values["x"] - target[0], values["y"] - target[1]
        if name == "valley":
            shifts = np.array([2 * x, 24 * (y - 1.5 * x**2)])
        else:
            shifts = np.array([2 * x, 2 * y, 4 * np.sin(5 * np.pi * x), 4 * np.sin(5 * np.pi * y)])
        intensity = 0.15 + 1 / (1 + ((energy[:, None] - 70 - shifts) / 5)**2)
        return cleed.Curves(energy, [(i, 0) for i in range(len(shifts))], intensity)

    reference = calculate(None, dict(zip("xy", target)))
    return target, dict(surface=cleed.InputFile(""), groups=[], free=["x", "y"], calculate=calculate,
                        reference=reference, solver=name + "/1", inputs={})


def _copper():
    model = ROOT / "examples" / "models" / "nicu"
    surface = cleed.InputFile.read(model / "Ni111_Cu.inp")
    bulk = cleed.InputFile.read(model / "Ni111_Cu.bul")
    bulk["ef"], bulk["es"] = 110, 2
    target = (0.12,)

    def calculate(structure, values):
        curves = cleed.calculate(structure, bulk, phase=ROOT / "data" / "phase")
        index = curves.beams.index((0, 0))
        return cleed.Curves(curves.energy, [(0, 0)], curves.intensity[:, [index]])

    known = surface.copy()
    known.move(0, z=surface.atoms[0].z + target[0])
    solver = sha256(Path(cleed.find_program("cleed_nsym")).read_bytes()).hexdigest()
    return target, dict(surface=surface, groups=[Group("x", [(0, "z", 1)], relative=True)],
                        calculate=calculate, reference=calculate(known, {}), solver="cleed_nsym/" + solver,
                        inputs={"bulk": str(bulk), "phase": "data/phase"})


def _spend(run, factory, seed, *, restart):
    rng = np.random.default_rng(seed)
    starts = []
    best = None
    while run.calls < run.budget:
        # Keep the first draw away from the edges. Restarts use the full bounds.
        k = len(starts)
        width = 0.4 if k else 0.3
        start = tuple(rng.uniform(-width, width, len(run.parameters)))
        starts.append(start)
        search = factory(seed=seed + len(SEEDS) * k) if factory else None
        try:
            result = fit(run, [start], search=search, tolerance=1e-5 if restart else 1e-10)
        except FitError as error:
            if error.ends[0].reason != "budget" or error.best is None:
                raise
            result = error.best
        if best is None or result.total < best.total:
            best = result
        if not restart:
            break
    if run.calls != run.budget:
        raise ValueError(f"used {run.calls} of {run.budget} calls")
    return best, starts


def _compare(name, problem, budgets, seeds, *, restart):
    target, inputs = problem
    parameters = [Parameter(key, "angstrom", 0, (-0.4, 0.4), 0.08) for key in "xy"[:len(target)]]
    options = dict(parameters=parameters, shift=(0, 0, 0.5), **inputs)
    check = Objective(**options, budget=1)(target)
    if check.total > 1e-12:
        raise ValueError(f"{name}: reference mismatch at target, R={check.total}")
    print(f"\n{name}, target {target} angstrom, R there {check.total:.9g}")
    print("method                 seed calls starts       best R   distance (angstrom)  hit   first start (angstrom)")
    for budget in budgets:
        for factory in (None, differential_evolution, cma_es):
            method = factory.__name__ if factory else "simplex"
            hits = 0
            for seed in seeds:
                run = Objective(**options, budget=budget)
                best, starts = _spend(run, factory, seed, restart=restart)
                distance = np.linalg.norm(np.subtract(best.values, target))
                hit = distance <= MAX_DISTANCE and best.total <= MAX_R
                hits += int(hit)
                shown = ", ".join(f"{x:.9f}" for x in starts[0])
                print(f"{method:22} {seed:4} {run.calls:5} {len(starts):6} {best.total:12.6g} "
                      f"{distance:18.6g} {'yes' if hit else 'no':>5}   {shown}")
            print(f"{method} at {budget} calls found the target in {hits}/{len(seeds)} seeds")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Compare three searches with equal call budgets.")
    parser.add_argument("--full", action="store_true", help="include 540 calls per seed as well as 60 and 180")
    parser.add_argument("--cleed", action="store_true", help="also fit the Cu/Ni(111) example with cleed_nsym")
    args = parser.parse_args()
    budgets = (60, 180, 540) if args.full else (60, 180)
    print(f"Hit if Euclidean distance <= {MAX_DISTANCE} angstrom and Pendry R <= {MAX_R}.")
    print("Bounds ±0.4 angstrom, step 0.08 angstrom, fixed zero energy shift. Reference and check excluded.")
    print("Invented fits restart at tolerance 1e-5 angstrom.")
    for problem in ("valley", "several minima"):
        _compare(problem, _invented(problem), budgets, SEEDS, restart=True)
    if args.cleed:
        print("Cu/Ni uses one start at tolerance 1e-10 angstrom.")
        _compare("Cu/Ni(111)", _copper(), (12,), (1, 2, 3), restart=False)
