.. _algorithm-simplex:

========================
Simplex (Nelder-Mead)
========================

The Nelder-Mead simplex algorithm :cite:`NelderMead1965` is a derivative-free
local optimization method that uses a geometric simplex to explore the
parameter space.

.. contents:: On this page
   :local:
   :depth: 2

Introduction
============

The simplex method maintains a simplex of :math:`n+1` vertices in
:math:`n`-dimensional space. The simplex adapts its shape through
reflection, expansion, contraction, and shrinkage operations to
move toward the optimum.

**Advantages for LEED-IV:**

* No derivatives required
* Very efficient for final refinement
* Simple and robust
* Low computational overhead

**Limitations:**

* Local optimizer (may get stuck in local minima)
* It needs many more calculations if there are many parameters

Mathematical Formulation
========================

Simplex Operations
------------------

Let the simplex vertices be ordered by function value:
:math:`f(\mathbf{x}_1) \leq f(\mathbf{x}_2) \leq \cdots \leq f(\mathbf{x}_{n+1})`

The centroid of the best :math:`n` vertices is:

.. math::

   \bar{\mathbf{x}} = \frac{1}{n} \sum_{i=1}^{n} \mathbf{x}_i

**Reflection**: Reflect the worst vertex through the centroid:

.. math::

   \mathbf{x}_r = \bar{\mathbf{x}} + \alpha (\bar{\mathbf{x}} - \mathbf{x}_{n+1})

where :math:`\alpha = 1` is the reflection coefficient.

**Expansion**: If reflection is the best point, try expansion:

.. math::

   \mathbf{x}_e = \bar{\mathbf{x}} + \gamma (\mathbf{x}_r - \bar{\mathbf{x}})

where :math:`\gamma = 2` is the expansion coefficient.

**Contraction**: If reflection is poor, contract toward the centroid:

.. math::

   \mathbf{x}_c = \bar{\mathbf{x}} + \rho (\mathbf{x}_{n+1} - \bar{\mathbf{x}})

If the reflected point is better than the worst one, it takes the place of :math:`\mathbf{x}_{n+1}` in this formula.

where :math:`\rho = 0.5` is the contraction coefficient.

**Shrinkage**: If contraction fails, shrink toward the best vertex:

.. math::

   \mathbf{x}_i = \mathbf{x}_1 + \sigma (\mathbf{x}_i - \mathbf{x}_1), \quad i = 2, \ldots, n+1

where :math:`\sigma = 0.5` is the shrinkage coefficient.

Algorithm Pseudocode
====================

.. code-block:: text

   Algorithm: Nelder-Mead Simplex
   Input: objective function f, initial point x0, step sizes
   Output: best solution x*, best fitness f*

   1. Initialize simplex with n+1 vertices around x0
   2. Evaluate f at all vertices
   3. REPEAT
   4.   Order vertices: f(x_1) <= f(x_2) <= ... <= f(x_{n+1})
   5.   Compute centroid of best n vertices
   6.   Reflect worst vertex through centroid -> x_r
   7.   IF f(x_r) < f(x_1) THEN
   8.     Try expansion -> x_e
   9.     Replace x_{n+1} with better of x_r, x_e
   10.  ELSE IF f(x_r) < f(x_n) THEN
   11.    Replace x_{n+1} with x_r
   12.  ELSE
   13.    Contract the better of x_r and x_{n+1} toward the centroid -> x_c
   14.    IF f(x_c) < f(x_{n+1}) THEN
   15.      Replace x_{n+1} with x_c
   16.    ELSE
   17.      Shrink simplex toward x_1
   18.    END IF
   19.  END IF
   20. UNTIL convergence criteria met
   21. RETURN x_1, f(x_1)

.. mermaid::

   flowchart TD
       A["Order vertices by R factor"] --> C["Centroid of all but the worst"]
       C --> D["Reflect the worst vertex"]
       D --> E{"Better than the best?"}
       E -->|Yes| F["Try expansion"]
       F --> G{"Expansion better?"}
       G -->|Yes| H["Accept expansion"]
       G -->|No| I["Accept reflection"]
       E -->|No| J{"Better than the second worst?"}
       J -->|Yes| I
       J -->|No| K["Contract"]
       K --> L{"Better than the worst?"}
       L -->|Yes| M["Accept contraction"]
       L -->|No| N["Shrink the simplex toward the best"]
       H --> O["Next iteration"]
       I --> O
       M --> O
       N --> O

In CLEED
========

``csearch`` uses this method if no other is chosen (``-s simplex``, see :ref:`csearch`). The parameters are the changes of
the start structure in Å (and of the angles in degrees), so the start structure is the point 0.

.. list-table:: Settings
   :header-rows: 1
   :widths: 30 20 50

   * - Setting
     - Value
     - Meaning
   * - ``-d``
     - 0.1 Å
     - Size of the first simplex: the start structure, and for each parameter one structure in which this parameter is
       larger by ``-d``.
   * - ``-v``
     - none
     - Continues a search from the simplex in a :file:`.ver` file. The program writes this file after each step.
   * - :math:`\alpha, \gamma, \rho, \sigma`
     - 1, 2, 0.5, 0.5
     - Factors for reflection, expansion, contraction and shrinkage. They are fixed.
   * - Tolerance of the R factor
     - 0.0005
     - The search ends if the R factors of the best and of the worst structure of the simplex differ by less than this. The
       size of the simplex is not checked.
   * - ``--max-evals``
     - 2000
     - Largest number of evaluations of the R factor. The program looks at it after each step, so there can be some more.

There are no hard limits for the parameters. The ranges in the input file (``zr:``) and too short distances (``rm:``)
add a penalty to the R factor. The program does not start again by itself after the end.

.. tip::
   Start the search a second time from the result with a new simplex (without ``-v``). If the simplex became flat before it
   reached the minimum, the second search goes on. If the result does not change, it is a minimum in the neighbourhood.

References
==========

.. bibliography::
   :filter: docname in docnames
