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

1. **Start with the simplex method.** One search needs the smallest number of calculated structures, and you see soon if
   the input files are right.
2. **Do not trust one search.** It ends in the first minimum which it finds, and this is often not the best one. There are
   three good ways to go on. In the comparison below only these found the minimum in two thirds of the searches or more
   in each column:

   * **The scan** (``-s scan``), see :ref:`algorithm-scan`. It calculates some hundred structures roughly and starts simplex
     searches from the best places. This is one command, and no other method was better in any column. (We tried different
     numbers of rough structures, see :ref:`algorithm-scan`.) In a short test with 9 parameters, this method and the next one
     both came to the lowest value in only 3 of 16 searches.
   * **Repeat the simplex method** from other start structures, see :ref:`algorithms-repeat`.
   * **Differential evolution and then the simplex method** from its best structure, with a small first step
     (``-d 0.05``). With 500 structures or less, the evolution alone often stopped near the minimum, but not in it. With
     its default limit of 2000 structures it did not need the second search in our test.

3. **Compare the results.** If searches from different places or with different methods end in the same structure with the
   lowest sum of R factor and penalty (``rt``), this is a good sign, but no proof.
4. **Refine the best structure** with the simplex method, a small first step (``-d 0.05``) and all energies. Copy the
   positions of the atoms from the file :file:`.pmin` into the :file:`.inp` file. If you search the angles, use :file:`.bmin`
   as the new :file:`.bul` file, and remove ``it:`` and ``ip:`` from the :file:`.inp` file, because they replace the angles of
   the :file:`.bul` file.

No method can promise to find the best structure. Look also at the I(V) curves and at the distances between the atoms.

.. _algorithms-comparison:

Comparison
----------

We compared the methods with the example :file:`examples/models/nicu`: Cu on Ni(111), where the heights of three atoms are
searched. Each method started from the same 40 structures. Their heights were changed at random, by up to 0.2 or 0.4 Å.
"Found" means that the smallest sum of R factor and penalty is at most 0.01 above the best one of all searches (0.031).
A structure which :ref:`csearch` refuses without a calculation (penalty above 1) counts as used. For the evolution these
were up to 8 % of the structures in a column, for the other methods less than 2 %.

.. list-table:: Searches which have found the minimum, of 40
   :header-rows: 1
   :widths: 40 20 20 20

   * - Start within
     - 0.2 Å
     - 0.4 Å
     - 0.4 Å
   * - First step (``-d``)
     - 0.2 Å
     - 0.2 Å
     - 0.4 Å
   * - Structures for each search, at most
     - 150
     - 500
     - 500
   * - Simplex, one search
     - 28
     - 9
     - 17
   * - **Simplex, repeated**
     - **35**
     - **27**
     - **34**
   * - **Rough scan, then simplex**
     - **38**
     - **35**
     - **37**
   * - Powell, one search
     - 20
     - 8
     - 10
   * - Simulated annealing
     - 17
     - 20
     - 21
   * - Particle swarm
     - 13
     - 23
     - 19
   * - Differential evolution
     - 6
     - 13
     - 7
   * - Simulated annealing + simplex
     - 25
     - 20
     - 20
   * - Particle swarm + simplex
     - 38
     - 23
     - 24
   * - **Differential evolution + simplex**
     - **36**
     - **33**
     - **33**

One search with the simplex method or with Powell's method usually stops by itself. It used 60 to 85 structures (mean).
"Repeated" is the simplex method again and again from places near the same start, up to 0.2 or 0.4 Å away from it, until all
structures are used. "+ simplex" means that the last 60 structures were kept for a simplex search from the best structure,
with a first step of 0.05 Å. It often needed less.

The scan calculated 100 (first column) or 200 rough structures, up to 0.2 or 0.4 Å away from the start. Each of them counts as
0.77 structures, because we measured this part of the time for this short example. So all methods had about the same time. For
larger calculations a rough structure needs a smaller part, see :ref:`algorithm-scan`.

.. figure:: /_static/figures/search_methods.svg
   :alt: Six diagrams of the lowest R factor plus penalty against the number of structures. The medians of the repeated
         simplex searches and of the scan come down to 0.03 after about 200 structures. The line of the scan begins at 154. The
         median of the evolution is still above 0.05 after 440 structures and comes down to 0.03 in the simplex search at
         the end. The medians of one simplex search and of annealing stay above 0.04.

   Last column of the table: the lowest sum of R factor and penalty so far. Thin lines are the 40 searches, the thick line is
   their median. The line of the scan begins behind the time for its rough structures. The three methods below end with the
   simplex search.

What you can learn from it, and what not:

* With 40 searches many differences can be chance. This is true for the differences between the three methods in bold
  letters in each single column, although no method was better than the scan in any of them. From the distant starts, all three are
  clearly better than a single search with the simplex method. The particle swarm
  with a simplex search at the end was as good for the near starts, but not for the distant ones.
* With more structures the differences get smaller. For the last column with 2000 instead of 500 structures (20 searches
  each), the evolution alone and the repeated simplex method found the minimum in all 20 searches, the particle swarm alone
  in 16.
* The simplex method found the minimum more often with a first step of 0.4 Å than with 0.2 Å from the distant starts. This
  can be chance, too. For other structures, begin with a first step about as large as the error which you expect in the
  start structure, and try another one.
* The searches used only the energies from 70 to 170 eV, where two of the five measured curves have points, and few partial
  waves, to be fast. "Found" is not the final structure: the atoms can still be 0.1 Å away from the best places. This is why step 4 is important.
* It is one structure with three parameters. For another structure another method can be the best. For O on Ni(111) with
  9 parameters, the scan and the repeated simplex method both came to the lowest value in only 3 of 16 searches with the time
  of about 400 structures, and many searches were not finished. We have not measured structures with 10 or 20 parameters. With more parameters you need more structures
  and more searches.
* There are tests with model functions on the page about :ref:`algorithm-sa`. For a function with many minima close to each
  other, simulated annealing was much better than the repeated simplex method. For simple calculated curves the repeated
  simplex method was better. They have other start structures, so the numbers cannot be compared with this table.

You can repeat this, or compare the methods for your own structure:

.. code-block:: console

   $ export CLEED_BIN=$PWD/build CLEED_PHASE=$PWD/data/phase
   $ cp -r examples/models/nicu short
   $ sed -i.bak -e 's/^ef: .*/ef: 170./' -e 's/^es: .*/es: 5./' \
       -e 's/^lm: .*/lm: 6/' short/Ni111_Cu.bul
   $ python3 tools/compare_searches.py short/Ni111_Cu.inp \
       --starts 40 --move 0.4 --step 0.4 --evaluations 500 --jobs 8 \
       --scan-points 200 --scan-cost 0.77

These are about 108 000 structures (8000 of them rough), or more than one hour with 8 searches at the same time (Apple M4
Max, busy with other work). For your own structure, measure the time of a rough structure (``--scan-cost``) with one search
on a quiet computer.
With ``--methods sa,pso,de --refine 60 --output refined`` it makes the three rows with "+ simplex", with about 57 000
structures. Each run looks for the best value among its own searches. So compare these values before you compare the
tables of two runs. The figure has searches of both runs.

.. _algorithms-repeat:

Repeat the simplex method
-------------------------

With the :ref:`Python package <python_package>`. The files of each search stay in its folder ``search_<number>``:

.. code-block:: python

   import random
   import shutil

   import cleed

   results = []
   for number in range(10):
       folder = shutil.copytree("examples/models/nicu", f"search_{number}", dirs_exist_ok=True)
       start = cleed.InputFile.read(f"{folder}/Ni111_Cu.inp")
       if number > 0:  # the first search starts from the structure in the file
           changes = {}
           for index, atom in enumerate(start.atoms):
               # atoms with exactly the same height keep it, they can be equivalent (sr:)
               change = changes.setdefault((atom.name, atom.z), random.uniform(-0.2, 0.2))
               start.move(index, atom.x, atom.y, atom.z + change)
           start.write(f"{folder}/Ni111_Cu.inp")
       result = cleed.search(f"{folder}/Ni111_Cu.inp", options=["-d", "0.2"])
       # csearch adds a penalty for close atoms and for heights out of the range zr:
       total = result.r_factor + result.penalty
       results.append((total, result.r_factor, folder, [atom.z for atom in result.surface.atoms]))
   for total, r_factor, folder, heights in sorted(results):
       print(f"{total:.4f} {r_factor:.4f} {folder} {heights}")

It takes about ten minutes. In our test 7 of the 10 searches ended in the same structure, with an R factor of 0.069.

Algorithm Documentation
=======================

.. toctree::
   :maxdepth: 2

   differential_evolution
   particle_swarm
   simplex
   scan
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
add a penalty to the R factor, for all methods. If the penalty is larger than 1, no intensities are calculated, unless
the search has not yet calculated two structures. If the angles are searched, a polar angle of 89.995 degrees or more is never
calculated.

Convergence Criteria
--------------------

Each method has its own rules, see the table of the methods in :ref:`csearch`. All of them stop after ``--max-evals``
evaluations. For simulated annealing there is only this limit and ``--max-iters``.


References
==========

.. bibliography::
   :filter: docname in docnames
