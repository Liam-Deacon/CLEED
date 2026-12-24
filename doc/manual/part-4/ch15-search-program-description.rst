Chapter 15: Program description (SEARCH)
========================================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, page 44), compared with the
   programs of December 2026. :ref:`csearch` describes the program completely.

The search program performs the structure optimisation. It uses standard optimisation
algorithms such as the downhill simplex method [48, 49], Powell's method [48, 50],
simulated annealing [48], particle swarm optimisation (:ref:`csearch_pso`) and differential evolution
(:ref:`csearch_de`) which can be selected by the
user in order to perform the search for the best fit geometry. While the first two
algorithms are strictly downhill oriented, i.e. will find only a local R factor
minimum (often, but not always, the nearest one), the other algorithms should in principle provide a means of
locating the global R factor minimum within the given constraints, at the expense of many more search
steps. (The printed manual also names the genetic algorithm [51, 52]. It is not implemented.
Particle swarm optimisation and differential evolution are newer than the printed manual.)

Within each search step a set of geometrical parameters is chosen by the algorithm
depending on the R factor values achieved before and in accordance with user-specified
symmetry constraints. The parameters are written to a file serving as input for the LEED
program whose output is then fed into the R factor program in order to calculate an R
factor value for this parameter set. The search program uses Pendry's R factor with energy shifts from -10
to 10 eV in steps of 0.25 eV. The lines ``rft:`` and ``rfr:`` of the input file change the type of the R factor and the
range of the shifts, see :ref:`csearch_rfactor`.

:doc:`../part-1/ch05-optimisation` describes the algorithms and says which one to use.
