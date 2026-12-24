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

Algorithm Selection Guide
=========================

.. list-table:: Algorithm Selection Criteria
   :header-rows: 1
   :widths: 20 20 20 40

   * - Scenario
     - Recommended
     - Alternative
     - Notes
   * - Initial exploration
     - DE, PSO
     - SA, or several simplex searches
     - Global methods explore parameter space
   * - Near-optimal refinement
     - Simplex
     - Powell
     - Local methods converge quickly
   * - Few parameters (<10)
     - Simplex
     - Powell, DE
     - Low dimensional problems
   * - Many parameters (>20)
     - DE, PSO
     - SA
     - Population methods scale better
   * - Noisy objective
     - DE, SA
     - PSO
     - Stochastic methods handle noise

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
calculated structures. For simulated annealing there is only this limit and ``--max-iters``.


References
==========

.. bibliography::
   :filter: docname in docnames
