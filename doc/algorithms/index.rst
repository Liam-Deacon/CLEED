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

@@GUIDE@@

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

with the function

.. math::

   Y = \frac{L^{-1}}{L^{-2} + V_{0i}^2}, \qquad L = \frac{1}{I} \frac{dI}{dE}

where :math:`V_{0i}` is the imaginary part of the inner potential. :ref:`crfac` calculates this and other R factors.
``csearch`` adds a penalty to it, see below.

Parameter Bounds
----------------

No method has hard limits for the parameters. Instead, the R factor gets a penalty if an atom leaves its range in the
input file (``zr:``), or if two atoms are nearer than the sum of their radii (``rm:``). Structures with a large penalty are
not calculated. See :ref:`csearch`.

End of the Search
-----------------

- The simplex method and Powell's method end if the R factor does not change any more (tolerance 0.0005).
- Particle swarm and differential evolution run until a limit is reached (``--max-iters``, ``--max-evals``).
- No method knows if there is a deeper minimum elsewhere. Start several searches from different structures.


References
==========

.. bibliography::
   :filter: docname in docnames
