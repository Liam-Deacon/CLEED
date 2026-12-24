.. _algorithm-de:

======================
Differential Evolution
======================

Differential Evolution (DE) is a population-based stochastic optimization
algorithm introduced by Storn and Price :cite:`Storn1997`. It is particularly
effective for continuous optimization problems and is well-suited for
LEED-IV structural refinement.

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
* Good global search capability
* Robust to noise in objective function
* Few control parameters

Mathematical Formulation
========================

Population Initialization
-------------------------

The initial population of :math:`NP` vectors is randomly generated around the start geometry
:math:`\mathbf{x} = 0`:

.. math::

   x_{i,j}^{(0)} = (2 r_{i,j} - 1) \cdot s

where :math:`r_{i,j} \sim U(0,1)` is a uniform random number and :math:`s` is the span of the first population.

Mutation
--------

For each target vector :math:`\mathbf{x}_i`, a mutant vector :math:`\mathbf{v}_i`
is generated. The classic DE/rand/1 strategy uses:

.. math::

   \mathbf{v}_i = \mathbf{x}_{r1} + F \cdot (\mathbf{x}_{r2} - \mathbf{x}_{r3})

where :math:`r1, r2, r3` are distinct random indices different from :math:`i`,
and :math:`F \in [0, 2]` is the differential weight (mutation factor).

:ref:`csearch` uses this strategy. Others in the literature are:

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
   Input: objective function f, span s, NP, F, CR, max_gen, max_eval
   Output: best solution x*, best fitness f*

   1. Initialize population P = {x_1, ..., x_NP} randomly between -s and s
   2. Evaluate fitness f(x_i) for all i
   3. FOR g = 1 TO max_gen DO
   4.   FOR i = 1 TO NP DO
   5.     Select distinct random indices r1, r2, r3 != i
   6.     Generate mutant: v = x_r1 + F * (x_r2 - x_r3)
   7.     Generate trial u by crossover of x_i and v with rate CR
   8.     IF f(u) <= f(x_i) THEN
   9.       x_i = u, and x* = u if it is the best one
   10.    END IF
   11.    IF max_eval evaluations are done THEN RETURN x*, f*
   12.  END FOR
   13.  IF f* <= 0.0005 THEN RETURN x*, f*
   14. END FOR
   15. RETURN best x*, f*

Parameter Configuration
=======================

The defaults of :ref:`csearch` and the options which change them:

.. list-table:: DE Parameters
   :header-rows: 1
   :widths: 20 20 20 40

   * - Parameter
     - Option
     - Default
     - Description
   * - Population size NP
     - ``--de-pop``
     - 10 × parameters, at least 20
     - Number of candidate solutions. Larger values improve exploration but increase computation.
   * - Differential weight F
     - ``--de-weight``
     - 0.8
     - Controls mutation step size. Range [0.4, 1.0] typically works well.
   * - Crossover rate CR
     - ``--de-cr``
     - 0.9
     - Probability of trial inheriting from mutant. Higher values increase exploration.
   * - Span s of the first population
     - ``--de-span``
     - value of ``-d`` (0.1)
     - Largest distance of the first structures from the start geometry, for each parameter.
   * - Generations max_gen
     - ``--max-iters``
     - 200
     - Largest number of generations.
   * - Evaluations max_eval
     - ``--max-evals``
     - 2000
     - Largest number of calculated structures.

**Recommended Settings for LEED-IV:**

* For initial exploration: NP=50, F=0.8, CR=0.9
* For fine-tuning: NP=20, F=0.5, CR=0.7
* For noisy objectives: Increase NP, decrease F

Implementation Notes
====================

1. **No bounds**: The parameters can have any value. The limits ``zr:`` and ``rm:`` of the
   :ref:`input file <inp_search>` only add a penalty to the R-factor.
2. **One structure after the other**: The members of the population are not calculated in parallel.
3. **Constant F and CR**: They do not change during the search, and there is no restart of the population.
4. **No local search at the end**: Use the simplex method to refine the best structure, see
   :ref:`algorithm-simplex`.

References
==========

.. bibliography::
   :filter: docname in docnames
