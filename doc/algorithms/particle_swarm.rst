.. _algorithm-pso:

===========================
Particle Swarm Optimization
===========================

Particle Swarm Optimization (PSO) is a population-based stochastic optimization
algorithm inspired by social behavior of bird flocking or fish schooling,
introduced by Kennedy and Eberhart :cite:`Kennedy1995`.

.. contents:: On this page
   :local:
   :depth: 2

Introduction
============

PSO maintains a swarm of particles, each representing a candidate solution.
Particles move through the search space guided by their own best-known position
and the swarm's best-known position.

**Advantages for LEED-IV:**

* No derivatives required
* Can find a minimum which is not the nearest one
* The usual values of the settings work for most problems

Mathematical Formulation
========================

Velocity Update
---------------

Each particle's velocity is updated based on cognitive and social components:

.. math::

   v_i^{(t+1)} = w \cdot v_i^{(t)}
                 + c_1 \cdot r_1 \cdot (p_i - x_i^{(t)})
                 + c_2 \cdot r_2 \cdot (g - x_i^{(t)})

where:

* :math:`w` is the inertia weight
* :math:`c_1` is the cognitive coefficient (personal best attraction)
* :math:`c_2` is the social coefficient (global best attraction)
* :math:`r_1, r_2 \sim U(0,1)` are random numbers
* :math:`p_i` is particle :math:`i`'s personal best position
* :math:`g` is the swarm's global best position

Position Update
---------------

Particle positions are updated using their velocities:

.. math::

   x_i^{(t+1)} = x_i^{(t)} + v_i^{(t+1)}

Velocity Clamping
-----------------

To prevent particles from moving too fast, velocities are clamped:

.. math::

   v_{i,j} = \min(\max(v_{i,j}, -v_{max,j}), v_{max,j})

In CLEED :math:`v_{max}` is the same for all parameters (setting ``--pso-vmax``).

Inertia Weight Strategies
-------------------------

**Constant inertia**: :math:`w = 0.729`. CLEED uses this one.

**Linear decrease**: :math:`w^{(t)} = w_{max} - \frac{t}{t_{max}}(w_{max} - w_{min})`, for example from 0.9 to 0.4. CLEED does
not have this.

Algorithm Pseudocode
====================

.. code-block:: text

   Algorithm: Particle Swarm Optimization
   Input: objective function f, v_max, swarm_size, w, c1, c2, max_iter
   Output: best solution g, best fitness f(g)

   1. Initialize particle positions x_i randomly in [-v_max, v_max]
   2. Initialize velocities v_i randomly in [-v_max, v_max]
   3. Evaluate fitness f(x_i) for all particles
   4. Set personal bests p_i = x_i
   5. Set global best g = argmin_i f(p_i)
   6. FOR t = 1 TO max_iter DO
   7.   FOR each particle i DO
   8.     Update velocity:
            v_i = w*v_i + c1*r1*(p_i - x_i) + c2*r2*(g - x_i)
   9.     Clamp velocity to [-v_max, v_max]
   10.    Update position: x_i = x_i + v_i
   11.    Evaluate f(x_i)
   12.    IF f(x_i) < f(p_i) THEN
   13.      p_i = x_i
   14.      IF f(x_i) < f(g) THEN g = x_i
   15.    END IF
   16.  END FOR
   17.  Stop if the lowest R factor is below 0.0005
   18. END FOR
   19. RETURN g, f(g)

In CLEED
========

Start this method with ``csearch -s pso`` (see :ref:`csearch`). The parameters are the changes of the start structure, so the
start structure is the point 0.

.. list-table:: Settings
   :header-rows: 1
   :widths: 30 20 50

   * - Setting
     - Value
     - Meaning
   * - ``--pso-swarm``
     - 10 for each parameter
     - Number of particles. Each iteration needs so many calculations.
   * - ``--pso-inertia`` (w)
     - 0.729
     - How much a particle keeps its direction. Smaller values end the search faster.
   * - ``--pso-c1``
     - 1.49445
     - Attraction by the best place of the particle itself.
   * - ``--pso-c2``
     - 1.49445
     - Attraction by the best place of the whole swarm.
   * - ``--pso-vmax``
     - value of ``-d`` (0.1 Å)
     - Largest change of a parameter in one iteration. The first positions are also between -v_max and +v_max. The start
       structure itself is not one of them.
   * - ``--max-iters``
     - 200
     - Largest number of iterations.
   * - ``--max-evals``
     - 2000
     - Largest number of evaluations of the R factor.
   * - ``--seed``
     - fixed
     - Start value of the random numbers. The same value gives the same search.

The values of w, c1 and c2 come from the constriction factor of Clerc and Kennedy: with :math:`\phi = 4.1`

.. math::

   \chi = \frac{2}{\left|2 - \phi - \sqrt{\phi^2 - 4\phi}\right|} = 0.7298,
   \qquad w = \chi, \quad c_1 = c_2 = \chi \, \phi / 2 .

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
