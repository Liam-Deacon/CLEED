"""Search callbacks for invented curves, and smoke checks of the separate worked examples."""

import runpy
import sys
import warnings
from itertools import takewhile
from pathlib import Path
from textwrap import dedent

import numpy as np
import pytest

import cleed
from cleed.fitting import FitError, Objective, Parameter, fit

ROOT = Path(__file__).resolve().parents[2]
EXAMPLE = ROOT / "examples" / "search_methods.py"
HEIGHT = Parameter("height", "angstrom", 0.0, (-0.4, 0.4), 0.08)
FIXED = Parameter("fixed", "angstrom", 0.1, (0, 1), 0.05, fixed=True)


def _peak(height):
    energy = np.arange(40, 121, 0.5)
    intensity = 0.1 + 1 / (1 + ((energy - 70 - 10 * height) / 5)**2)
    return cleed.Curves(energy, [(1, 0)], intensity[:, None])


def _objective(seen, budget, parameters=(HEIGHT,), failure=None):
    def calculate(surface, values):
        seen.append(tuple(values.values()))
        if len(seen) == 2 and failure:
            raise failure
        return _peak(values.get("height", 0))

    return Objective(cleed.InputFile(""), parameters, [], calculate, _peak(0.12), solver="peak/1",
                     inputs={}, budget=budget, free=[p.name for p in parameters], shift=(0, 0, 0.5))


def _pair(evaluate, parameters, start, tolerance):
    evaluate(start)
    evaluate([start[0] + tolerance])
    return [tolerance]


def test_callable():
    """Use the returned extent in angstrom for bound warnings, not the last change in height."""
    def scan(evaluate, parameters, start, tolerance):
        assert parameters == (HEIGHT,) and start == (0.05,) and tolerance == 0.3
        assert evaluate(start).total > evaluate([0.12]).total
        return [0.3]

    with pytest.warns(cleed.CleedWarning, match="within one step"):
        result = fit(_objective([], 2), [[0.05]], tolerance=0.3, search=scan)
    assert result.values == (0.12,) and result.calls == 2
    assert result.driver == dict(method="custom", starts=[(0.05,)], tolerance=0.3, metadata={})


def test_driver():
    """Record settings before the first trial. Equal R values here are not simplex vertices."""
    def repeat(evaluate, parameters, start, tolerance):
        repeat.driver["settings"]["steps"].append(2)
        evaluate(start)
        evaluate(start)
        return [0]

    repeat.driver = dict(method="simplex", starts=[], tolerance=9, seed=4, settings={"steps": [1]})
    with warnings.catch_warnings():
        warnings.simplefilter("error", cleed.CleedWarning)
        result = fit(_objective([], 2), [[0]], search=repeat)
    metadata = dict(method="simplex", starts=[], tolerance=9, seed=4, settings={"steps": [1]})
    assert result.to_record()["driver"] == dict(method="custom", metadata=metadata, starts=[[0]], tolerance=1e-5)


def test_shared_budget():
    """Keep the lowest R even when it comes from the unfinished second start."""
    seen = []
    run = _objective(seen, 3)
    with pytest.raises(FitError, match="budget") as error:
        fit(run, [[0], [0.12], [0.2]], tolerance=0.01, search=_pair)
    assert run.calls == error.value.best.calls == 3 and seen == [(0,), (0.01,), (0.12,)]
    assert error.value.best.values == (0.12,) and error.value.best.total == 0
    assert [(end.calls, end.reason) for end in error.value.ends] == [(2, "tolerance"), (1, "budget"), (0, "budget")]


def test_failed_trial():
    """A solver failure counts once. Resume at the next start and keep the best earlier R."""
    seen = []
    run = _objective(seen, 4, failure=ValueError("solver stopped"))
    with pytest.warns(cleed.CleedWarning, match="solver stopped"):
        result = fit(run, [[0.12], [0.2]], search=_pair)
    first, second = result.ends
    assert first.calls == 2 and "solver stopped" in first.reason
    assert seen[2] == (0.2,) and second.reason == "tolerance"
    assert len(seen) == result.calls == first.calls + second.calls == 4
    assert result.values == first.values == (0.12,) and result.total == 0


def test_interrupted():
    """Keep the valid R and the interrupted call. Leave later starts untouched."""
    run = _objective([], 20, failure=KeyboardInterrupt())
    with pytest.raises(KeyboardInterrupt) as error:
        fit(run, [[0.12], [0.2]], search=_pair)
    first, second = error.value.ends
    assert first.reason == "interrupted" and first.calls == run.calls == error.value.best.calls == 2
    assert first.values == error.value.best.values == (0.12,) and second.calls == 0


def _retry(caught):
    def search(evaluate, parameters, start, tolerance):
        evaluate(start)
        for _ in range(2):
            try:
                evaluate([0.1])
            except (Exception, KeyboardInterrupt) as error:
                caught.append(error)
        return [0]

    return search


def test_caught_failure():
    """A library cannot retry a failed trial or hide it by returning a zero extent."""
    seen, caught = [], []
    failure = ValueError("solver stopped")
    run = _objective(seen, 6, failure=failure)
    with pytest.warns(cleed.CleedWarning, match="solver stopped"):
        result = fit(run, [[0.12], [0.2]], search=_retry(caught))
    assert caught == [failure, failure] and seen == [(0.12,), (0.1,), (0.2,), (0.1,), (0.1,)]
    assert [end.reason for end in result.ends] == ["ValueError: solver stopped", "tolerance"]
    assert result.values == (0.12,) and result.calls == 5


@pytest.mark.parametrize("reason", ["budget", "interrupted"])
def test_caught_stop(reason):
    """Keep the partial fit and skip later starts after a caught budget stop or Ctrl-C."""
    caught = []
    interrupt = reason == "interrupted"
    run = _objective([], 4 if interrupt else 1, failure=KeyboardInterrupt() if interrupt else None)
    with pytest.raises(KeyboardInterrupt if interrupt else FitError) as error:
        fit(run, [[0.12], [0.2]], search=_retry(caught))
    assert len(caught) == 2 and caught[0] is caught[1]
    if interrupt:
        assert error.value is caught[0]
    assert error.value.best.values == (0.12,)
    assert [(e.calls, e.reason) for e in error.value.ends] == [(2 if interrupt else 1, reason), (0, reason)]


def test_early_return():
    """An early stop can supply the best R but cannot count as a converged start."""
    def once(evaluate, parameters, start, tolerance):
        evaluate(start)
        return [0.03 if start[0] == 0.12 else tolerance, 0]

    with warnings.catch_warnings():
        warnings.simplefilter("error", cleed.CleedWarning)
        result = fit(_objective([], 2, (HEIGHT, FIXED)), [[0.12, 0.1], [0, 0.1]], tolerance=0.01, search=once)
    assert [e.reason for e in result.ends] == ["early", "tolerance"]
    assert result.values == (0.12, 0.1)
    with pytest.raises(FitError) as error:
        fit(_objective([], 1, (HEIGHT, FIXED)), [[0.12, 0.1]], search=once)
    assert error.value.ends[0].reason == "early" and error.value.best.values == result.values


def test_fixed_and_bounds():
    """Reject out-of-range and changed fixed heights before invoking the solver."""
    def single(evaluate, parameters, start, tolerance):
        evaluate(start)
        return [0] * len(parameters)

    seen = []
    with pytest.warns(cleed.CleedWarning, match="invalid value"):
        result = fit(_objective(seen, 3, (HEIGHT, FIXED)), [[0.5, 0.1], [0.2, 0], [0.2, 0.1]], search=single)
    fixed = fit(_objective([], 1, (FIXED,)), [[0.1]], search=single)
    assert fixed.ends[0].reason == "fixed"
    assert seen == [(0.2, 0.1)] and result.calls == 3
    assert [end.values for end in result.ends] == [None, None, (0.2, 0.1)]


def test_empty_search():
    """Returning an extent without an R must not count as convergence."""
    with pytest.warns(cleed.CleedWarning, match="at least one point"), pytest.raises(FitError) as error:
        fit(_objective([], 1), [[0]], search=lambda *args: [0])
    assert error.value.best is None and error.value.ends[0].calls == 0


@pytest.mark.parametrize("parameter,extent", [(HEIGHT, []), (HEIGHT, [float("nan")]), (HEIGHT, [-1]), (FIXED, [0.1])])
def test_invalid_extent(parameter, extent):
    """Require one finite non-negative extent in angstrom, zero for a fixed height."""
    def invalid(evaluate, parameters, start, tolerance):
        evaluate(start)
        return extent

    with pytest.warns(cleed.CleedWarning, match="extent"), pytest.raises(FitError) as error:
        fit(_objective([], 1, [parameter]), [[0.1]], search=invalid)
    assert error.value.best.values == (0.1,) and error.value.ends[0].calls == 1


def test_manual_example():
    """Run the documented height scan and simplex refinement in angstrom."""
    page = ROOT / "doc" / "search_methods.rst"
    block = page.read_text(encoding="utf-8").split(".. code-block:: python\n\n")[1]
    code = takewhile(lambda line: not line.strip() or line.startswith("   "), block.splitlines())
    example = {}
    exec(dedent("\n".join(code)), example)  # nosec B102: the example on our own page
    coarse, best = example["coarse"], example["best"]
    assert coarse.driver["method"] == "custom" and best.driver["method"] == "simplex"
    assert best.driver["starts"] == [coarse.values] and best.total < coarse.total
    assert abs(best.values[0] - 0.12) < 0.002 and best.calls <= example["run"].budget


def test_example_import(monkeypatch):
    """The example loads without either optional optimiser and explains how to install each."""
    for package in ("scipy", "cma"):
        monkeypatch.setitem(sys.modules, package, None)
    example = runpy.run_path(str(EXAMPLE))
    for name, package in (("differential_evolution", "scipy"), ("cma_es", "cma")):
        with pytest.raises(ImportError, match=f"pip install .*{package}"):
            example[name](seed=1)


@pytest.mark.parametrize("name,package", [("differential_evolution", "scipy"), ("cma_es", "cma")])
def test_example_search(name, package):
    """Run one short example with a fixed height in angstrom and a dimensionless seed."""
    pytest.importorskip(package, minversion="1.12" if package == "scipy" else None,
                        reason=f"{name} example needs {package}" + (" >=1.12" if package == "scipy" else ""))
    search = runpy.run_path(str(EXAMPLE))[name](seed=0)
    seen = []
    run = _objective(seen, 13, (HEIGHT, FIXED))
    with pytest.raises(FitError, match="budget") as error:
        fit(run, [[0.0, 0.1]], search=search)
    best = error.value.best
    assert len(seen) == run.calls == best.calls == 13 and seen[0] == (0.0, 0.1)
    assert all(-0.4 <= x <= 0.4 and y == 0.1 for x, y in seen)
    metadata = best.driver["metadata"]
    assert metadata["method"] == name and metadata["seed"] == 0
    assert metadata["package"] == package and metadata["version"] == sys.modules[package].__version__


def test_cma_initial_score(monkeypatch):
    """Pass the known R to the first CMA population, charging the starting height only once."""
    cma = pytest.importorskip("cma", reason="CMA-ES example needs cma")
    tell = cma.CMAEvolutionStrategy.tell
    first, seen = [], []

    def record(strategy, population, scores):
        if not first:
            first.append((population[0][0], scores[0], len(seen), len(population)))
        return tell(strategy, population, scores)

    monkeypatch.setattr(cma.CMAEvolutionStrategy, "tell", record)
    search = runpy.run_path(str(EXAMPLE))["cma_es"](seed=1)
    with pytest.raises(FitError, match="budget"):
        fit(_objective(seen, 8), [[0.12]], search=search)
    coordinate, score, calls, size = first[0]
    assert coordinate == 0 and score == 0 and calls == size
    assert seen.count((0.12,)) == 1
