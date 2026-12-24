.. _algorithm-de:

======================
Differential Evolution
======================

Differential Evolution (DE) is a population-based stochastic optimization
algorithm introduced by Storn and Price :cite:`Storn1997`. It is particularly
useful if there are several minima and the start structure is only roughly known.

.. contents:: On this page
   :local:
   :depth: 2

Introduction
============

DE is a global optimization algorithm that maintains a population of
candidate solutions and evolves them through mutation, crossover, and
selection operations. Unlike gradient-based methods, DE does not require
derivatives and can escape local minima through its stochastic nature.

**Advantages for LEED-IV:**

* No gradient information required
* Finds minima which are far from the start structure
* Only three settings

Mathematical Formulation
========================

Population Initialization
-------------------------

The initial population of :math:`NP` vectors is random. In CLEED the parameters are the changes of the start structure, and
each one starts between :math:`-s` and :math:`+s`:

.. math::

   x_{i,j}^{(0)} = (2 r_{i,j} - 1) \cdot s

where :math:`r_{i,j} \sim U(0,1)` is a uniform random number and :math:`s` is the setting ``--de-span``.

Mutation
--------

For each target vector :math:`\mathbf{x}_i`, a mutant vector :math:`\mathbf{v}_i`
is generated. CLEED uses the classic DE/rand/1 strategy:

.. math::

   \mathbf{v}_i = \mathbf{x}_{r1} + F \cdot (\mathbf{x}_{r2} - \mathbf{x}_{r3})

where :math:`r1, r2, r3` are distinct random indices different from :math:`i`,
and :math:`F \in [0, 2]` is the differential weight (mutation factor).

Other strategies from the literature, which CLEED does not have:

* **DE/best/1**: :math:`\mathbf{v}_i = \mathbf{x}_{best} + F \cdot (\mathbf{x}_{r1} - \mathbf{x}_{r2})`
* **DE/rand/2**: :math:`\mathbf{v}_i = \mathbf{x}_{r1} + F \cdot (\mathbf{x}_{r2} - \mathbf{x}_{r3}) + F \cdot (\mathbf{x}_{r4} - \mathbf{x}_{r5})`
* **DE/best/2**: :math:`\mathbf{v}_i = \mathbf{x}_{best} + F \cdot (\mathbf{x}_{r1} - \mathbf{x}_{r2}) + F \cdot (\mathbf{x}_{r3} - \mathbf{x}_{r4})`

Crossover
---------

The trial vector :math:`\mathbf{u}_i` is created by combining the target
and mutant vectors using binomial crossover:

.. math::

   u_{i,j} = \begin{cases}
   v_{i,j} & \text{if } r_j \leq CR \text{ or } j = j_{rand} \\
   x_{i,j} & \text{otherwise}
   \end{cases}

where :math:`CR \in [0, 1]` is the crossover probability, and :math:`j_{rand}`
ensures at least one component comes from the mutant vector.

Selection
---------

The trial vector replaces the target vector if it has equal or better fitness:

.. math::

   \mathbf{x}_i^{(g+1)} = \begin{cases}
   \mathbf{u}_i & \text{if } f(\mathbf{u}_i) \leq f(\mathbf{x}_i^{(g)}) \\
   \mathbf{x}_i^{(g)} & \text{otherwise}
   \end{cases}

Algorithm Pseudocode
====================

.. code-block:: text

   Algorithm: Differential Evolution
   Input: objective function f, span s, NP, F, CR, max_gen
   Output: best solution x*, best fitness f*

   1. Initialize population P = {x_1, ..., x_NP} randomly in [-s, s]
   2. Evaluate fitness f(x_i) for all i
   3. FOR g = 1 TO max_gen DO
   4.   FOR i = 1 TO NP DO
   5.     Select distinct random indices r1, r2, r3 != i
   6.     Generate mutant: v = x_r1 + F * (x_r2 - x_r3)
   7.     Generate trial u by crossover of x_i and v with rate CR
   8.     IF f(u) <= f(x_i) THEN
   9.       x_i = u, update best solution
   10.    END IF
   11.  END FOR
   12.  Stop if the lowest R factor is below 0.0005
   13. END FOR
   14. RETURN best x*, f*

In CLEED
========

Start this method with ``csearch -s de`` (see :ref:`csearch`).

.. list-table:: Settings
   :header-rows: 1
   :widths: 30 20 50

   * - Setting
     - Value
     - Meaning
   * - ``--de-pop`` (NP)
     - 10 for each parameter, at least 20
     - Number of structures in the population, at least 4. More structures find the lowest minimum more often, but each
       generation needs so many calculations.
   * - ``--de-weight`` (F)
     - 0.8
     - Size of the changes, up to 2.
   * - ``--de-cr`` (CR)
     - 0.9
     - Probability that a parameter comes from the mutant vector, from 0 to 1.
   * - ``--de-span`` (s)
     - value of ``-d`` (0.1 Å)
     - The first structures have changes from -s to +s. The start structure itself is not one of them.
   * - ``--max-iters``
     - 200
     - Largest number of generations.
   * - ``--max-evals``
     - 2000
     - Largest number of evaluations of the R factor.
   * - ``--seed``
     - fixed
     - Start value of the random numbers. The same value gives the same search.

- The search practically always runs until one of the two limits is reached. It only ends earlier if the R factor is below
  0.0005, which does not happen with measured curves. So choose the limits yourself.
- There are no hard limits for the parameters. The ranges in the input file (``zr:``) and too short distances (``rm:``) add a
  penalty to the R factor.
- The structures are calculated one after the other. To use several processors, let ``cleed_nsym`` calculate several
  energies at the same time (:envvar:`CLEED_THREADS`), or start several searches with different values of ``--seed`` in different folders.
- The end of the search is not exact. Continue with ``-s simplex`` from the best structure.

References
==========

.. bibliography::
   :filter: docname in docnames
