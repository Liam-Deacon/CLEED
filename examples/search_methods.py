"""Worked example. These adapters are not part of the CLEED package interface.

Run python examples/search_methods.py with the CLEED library, SciPy >= 1.12
and cma. Add --full for the largest budget. No measured curves are used.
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

import numpy as np

import cleed
from cleed.fitting import FitError, Objective, Parameter, fit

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
            return score(x)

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
        # Inject the start in internal coordinates, including near a transformed bound.
        strategy.inject([strategy.mean], force=True)
        while True:
            population = strategy.ask()
            if strategy.countiter == 0:
                if not np.allclose(population[0], 0, atol=1e-12):
                    raise RuntimeError("CMA-ES did not return the starting point first")
                scores = [initial] + [score(x) for x in population[1:]]
            else:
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


def _spend(run, factory, seed):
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
            result = fit(run, [start], search=search)
        except FitError as error:
            if error.ends[0].reason != "budget" or error.best is None:
                raise
            result = error.best
        if best is None or result.total < best.total:
            best = result
    if run.calls != run.budget:
        raise ValueError(f"used {run.calls} of {run.budget} calls")
    return best, starts


def _compare(name, budgets):
    target, inputs = _invented(name)
    parameters = [Parameter(key, "angstrom", 0, (-0.4, 0.4), 0.08) for key in "xy"]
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
            for seed in SEEDS:
                run = Objective(**options, budget=budget)
                best, starts = _spend(run, factory, seed)
                distance = np.linalg.norm(np.subtract(best.values, target))
                hit = distance <= MAX_DISTANCE and best.total <= MAX_R
                hits += int(hit)
                shown = ", ".join(f"{x:.9f}" for x in starts[0])
                print(f"{method:22} {seed:4} {run.calls:5} {len(starts):6} {best.total:12.6g} "
                      f"{distance:18.6g} {'yes' if hit else 'no':>5}   {shown}")
            print(f"{method} at {budget} calls found the target in {hits}/{len(SEEDS)} seeds")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Compare three searches with equal call budgets.")
    parser.add_argument("--full", action="store_true", help="include 540 calls per seed as well as 60 and 180")
    args = parser.parse_args()
    budgets = (60, 180, 540) if args.full else (60, 180)
    print(f"Hit if Euclidean distance <= {MAX_DISTANCE} angstrom and Pendry R <= {MAX_R}.")
    print("Bounds ±0.4 angstrom, step 0.08 angstrom, fixed zero energy shift. Reference and check excluded.")
    print("Invented fits restart at tolerance 1e-5 angstrom.")
    for problem in ("valley", "several minima"):
        _compare(problem, budgets)
