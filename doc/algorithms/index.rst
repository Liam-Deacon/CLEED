.. _algorithms-index:

=======================
Optimization Algorithms
=======================

This section provides detailed documentation of the optimization algorithms
implemented in CLEED for LEED-IV structural refinement, including mathematical
formulations, pseudocode, and parameter guidance.

.. contents:: On this page
   :local:
   :depth: 2

Introduction
============

LEED-IV structural analysis requires optimizing atomic positions to minimize
the discrepancy (R-factor) between experimental and calculated I(V) curves.
CLEED implements several optimization algorithms suitable for this multi-dimensional,
non-convex optimization problem.

Which method?
=============

1. **Start with the simplex method.** It needs the smallest number of calculated structures.
2. **Repeat it from other start structures.** One search ends in the first minimum which it finds, and this is often not
   the best one. Several searches from different places were at least as good as every other method in our tests, for the
   same number of calculated structures. If many of them end in the same structure with the lowest R factor, you can
   trust it more.
3. **Do one search with another method**, with 500 structures or more: simulated annealing or particle swarm. They do not
   stop in the first minimum, so they are an independent check. Simulated annealing is the best choice if the R factor
   has many small minima near to each other, see :ref:`algorithm-sa`.
4. **Refine the best structure** with the simplex method, a small first step (``-d 0.05``) and all energies.

No method can promise to find the best structure. Look also at the I(V) curves and at the distances between the atoms.

.. _algorithms-comparison:

Comparison
----------

We compared the methods with the example :file:`examples/models/nicu`: Cu on Ni(111), where the heights of three atoms are
searched. Each method started from the same 40 structures. Their heights were changed at random, by up to 0.2 or 0.4 Å.
"Found" means that the R factor is at most 0.01 above the best one of all searches (0.031).

.. list-table:: Searches which have found the minimum
   :header-rows: 1
   :widths: 31 23 23 23

   * - Start within
     - 0.2 Å
     - 0.4 Å
     - 0.4 Å
   * - First step (``-d``)
     - 0.2 Å
     - 0.2 Å
     - 0.4 Å
   * - Structures for each search
     - 150
     - 500
     - 500
   * - Simplex, one search
     - 28 of 40
     - 9 of 40
     - 17 of 40
   * - **Simplex, repeated**
     - **35 of 40**
     - **27 of 40**
     - **34 of 40**
   * - Powell
     - 20 of 40
     - 8 of 40
     - 10 of 40
   * - Simulated annealing
     - 17 of 40
     - 20 of 40
     - 21 of 40
   * - Particle swarm
     - 13 of 40
     - 23 of 40
     - 19 of 40
   * - Differential evolution
     - 6 of 40
     - 13 of 40
     - 7 of 40

One simplex search stopped by itself after 60 to 70 structures (mean). "Repeated" is the same search, and then others from
places near the same start, up to 0.2 or 0.4 Å away from it, until all structures are used.

.. figure:: /_static/figures/search_methods.svg
   :alt: Six diagrams of the lowest R factor against the number of calculated structures. The median of the repeated
         simplex searches reaches 0.03 after about 150 structures. The other methods need more or do not reach it.

   Last column of the table: the lowest R factor so far. Thin lines are the 40 searches, the thick line is their median.

What you can learn from it, and what not:

* The first step should be about as large as the error which you expect in the start structure. With 0.4 Å instead of
  0.2 Å the simplex method found the minimum more often from the distant starts.
* With 40 searches some differences are chance. In the middle column this is true for the repeated simplex searches, the
  particle swarm and simulated annealing. In the other columns the repeated simplex searches are clearly better.
* It is one structure with three parameters, and a short range of energies (50 to 170 eV). We have not measured
  structures with 10 or 20 parameters. A test with model functions is in :ref:`algorithm-sa`.

You can repeat this, or compare the methods for your own structure:

.. code-block:: console

   $ cp -r examples/models/nicu short
   $ sed -i.bak -e 's/^ef: .*/ef: 170./' -e 's/^es: .*/es: 5./' \
       -e 's/^lm: .*/lm: 6/' short/Ni111_Cu.bul
   $ python3 tools/compare_searches.py short/Ni111_Cu.inp \
       --starts 40 --move 0.4 --step 0.4 --evaluations 500

This calculates about 80 000 structures. It took 25 minutes with 8 searches at the same time.

Repeat the simplex method
-------------------------

With the :ref:`Python package <python_package>`. The files of each search stay in its folder ``search_<number>``:

.. code-block:: python

   import random
   import shutil

   import cleed

   results = []
   for number in range(10):
       folder = shutil.copytree("examples/models/nicu", f"search_{number}")
       start = cleed.InputFile.read(f"{folder}/Ni111_Cu.inp")
       if number > 0:  # the first search starts from the structure in the file
           changes = {}
           for index, atom in enumerate(start.atoms):
               # equivalent atoms (sr:) must stay at the same height
               change = changes.setdefault((atom.name, atom.z), random.uniform(-0.2, 0.2))
               start.move(index, atom.x, atom.y, atom.z + change)
           start.write(f"{folder}/Ni111_Cu.inp")
       result = cleed.search(f"{folder}/Ni111_Cu.inp", options=["-d", "0.2"])
       results.append((result.r_factor, folder, [atom.z for atom in result.surface.atoms]))
   for r_factor, folder, heights in sorted(results):
       print(f"{r_factor:.4f} {folder} {heights}")

It takes about ten minutes. In our test 7 of the 10 searches ended in the same structure, with an R factor of 0.069.

Algorithm Documentation
=======================

.. toctree::
   :maxdepth: 2

   differential_evolution
   particle_swarm
   simplex
   powell
   simulated_annealing


Common Concepts
===============

Objective Function
------------------

All algorithms minimize the R-factor, which quantifies the agreement between
experimental and theoretical LEED I(V) curves. The Pendry R-factor
:cite:`Pendry1980` is commonly used:

.. math::

   R_P = \frac{\int (Y_{exp} - Y_{th})^2 \, dE}{\int (Y_{exp}^2 + Y_{th}^2) \, dE}

with

.. math::

   Y = \frac{L^{-1}}{L^{-2} + V_i^2}, \qquad L = \frac{1}{I} \frac{dI}{dE}

:math:`L` is the logarithmic derivative of the intensity :math:`I`, and :math:`V_i` is the imaginary part of the inner
potential.

Parameter Bounds
----------------

There are no hard limits for the parameters. The ranges in the input file (``zr:``) and too short distances (``rm:``)
add a penalty to the R factor, for all methods. If the penalty is larger than 1, no intensities are calculated.
Only the first two structures of a search are always calculated.

Convergence Criteria
--------------------

Each method has its own rules, see the table of the methods in :ref:`csearch`. All of them stop after ``--max-evals``
evaluations. For simulated annealing there is only this limit and ``--max-iters``.


References
==========

.. bibliography::
   :filter: docname in docnames
