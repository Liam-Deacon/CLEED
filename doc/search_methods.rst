Writing a search for a Python fit
=================================

Start with the simplex and try several starts. Neither example search
found the target more often on the two invented problems below.

Pass your function to :doc:`fitting` with ``fit(run, starts, search=scan)``.
For each start, ``fit`` calls ``scan(evaluate, parameters, start, tolerance)``.
Call ``evaluate(point)`` once per trial. Supply all coordinates in parameter
order, within bounds, including unchanged fixed values. Minimise the
returned ``Result.total``, the dimensionless R. On reaching the tolerance,
return the final extent in each parameter's unit. Each extent must be
finite and non-negative, with zero for fixed parameters.

Let exceptions propagate. Each attempt counts against one shared budget.
A failed trial ends its start. On exhaustion or if all starts fail,
``FitError`` carries ``best`` and ``ends``. Ctrl-C raises ``KeyboardInterrupt``
with the same attributes. The best trial can come from an unfinished
start. If no trial succeeded, ``best`` is ``None``. An optional dictionary
on the function, ``scan.driver``, can record JSON settings and the seed.

Scan one height and refine it
-----------------------------

Here a peak moves by 10 eV per angstrom. Fix the energy shift at zero.
Scan the bounds at intervals of at most 0.05 Å, then spend the remaining
budget on a simplex starting at the best point found.

.. code-block:: python

   import numpy as np
   from cleed import Curves, InputFile
   from cleed.fitting import Objective, Parameter, fit

   def scan(evaluate, parameters, start, tolerance):
       """Scan one height and return the grid spacing in angstrom."""
       z, = parameters
       evaluate(start)
       if z.fixed:
           return [0.0]
       low, high = z.bounds
       n = int(np.ceil((high - low) / tolerance))
       for height in np.linspace(low, high, n + 1):
           evaluate([height])
       return [(high - low) / n]

   def calculate(surface, values):
       """Return one invented beam on an energy grid in eV."""
       energy = np.arange(40, 120.5, 0.5)
       centre = 70 + 10 * values["z"]
       intensity = 0.15 + 1 / (1 + ((energy - centre) / 5)**2)
       return Curves(energy, [(1, 0)], intensity[:, None])

   z = Parameter("z", "angstrom", 0, (-0.4, 0.4), 0.08)
   run = Objective(InputFile(""), [z], [], calculate, calculate(None, {"z": 0.12}),
                   free=["z"], solver="peak/1", inputs={}, budget=100, shift=(0, 0, 0.5))
   coarse = fit(run, [(-0.13,)], search=scan, tolerance=0.05)
   best = fit(run, [coarse.values])
   assert abs(best.values[0] - 0.12) < 0.002
   print(best.values, best.total, run.calls)

The height should refine to 0.12 Å. Save both records to repeat both stages.

Hits at equal budgets
---------------------

The SciPy and cma adapters are worked examples in
:file:`examples/search_methods.py`. Run ``python examples/search_methods.py``
with SciPy 1.12 or later, cma and the CLEED library. The default took
21.8 s in one run. Add ``--full`` for 540 calls (50.5 s including the
smaller budgets) and ``--cleed`` for a calculated Cu/Ni beam using ``cleed_nsym``.
These counts used NumPy 2.4.3, SciPy 1.17.1 and cma 4.6.0.

Each seed gives all methods the same sequence of starts. Each invented
fit restarts after convergence while calls remain. Cu/Ni uses one start.
A hit requires both Pendry R ≤ 0.01 and distance ≤ 0.02 Å from the known
answer at the lowest R.

==================  =====  =======  ======================  ======
Problem             Calls  Simplex  Differential evolution  CMA-ES
==================  =====  =======  ======================  ======
Narrow valley          60     9/10                    1/10    1/10
Narrow valley         180    10/10                   10/10    7/10
Narrow valley         540    10/10                   10/10   10/10
Several minima         60     1/10                    0/10    0/10
Several minima        180     3/10                    2/10    2/10
Several minima        540     7/10                    4/10    2/10
Cu/Ni(111)             12      2/3                     0/3     0/3
==================  =====  =======  ======================  ======

With ten seeds on two invented problems, differences of a few hits can
arise by chance and cannot rank methods for real surfaces.
At 540 calls with several minima, the
`two-sided Fisher exact test <https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.fisher_exact.html#notes>`_
gives :math:`p=1553/4199` (0.36985) for 7 against 4 and
:math:`p=293/4199` (0.06978) for 7 against 2. These are descriptive
comparisons because the test ignores the pairing by seed.
