.. _algorithm-sa:

===================
Simulated Annealing
===================

Simulated annealing :cite:`Kirkpatrick1983,Cerny1985` is a random search which sometimes also accepts a worse structure.
In this way it can leave a local minimum. How often this happens depends on a number which is called temperature, because
the method imitates a crystal which grows from a melt that cools slowly.

.. contents:: On this page
   :local:
   :depth: 2

When to use it
==============

* Use the simplex method first. It needs fewer calculated structures, and if both methods get the same small number
  of structures, it finds the best minimum more often. See `How good is it`_.
* If the start structure is uncertain, do several simplex searches from different start structures. In most of our
  tests this was as good as one annealing search with the same number of calculated structures, or better.
* Simulated annealing is an independent check of the result of another method. It can use a large number of structures from
  one start structure, while a simplex search ends in the first minimum which it finds.
* It needs many calculated structures. With 50 for each parameter it was worse than one simplex search, with more than about
  100 it was as good or better for 3 and 5 parameters.

No method can promise to find the best structure. Repeat the search with other values of ``--seed`` and from other start
structures, and compare the R factors.

Method
======

Rule for a step
---------------

Each step changes the present structure :math:`\mathbf{x}` and gives a new value :math:`f` (R factor plus penalty). With
:math:`\Delta f = f_{new} - f_{present}`, the new structure is accepted with the probability :cite:`Metropolis1953`

.. math::

   P = \begin{cases}
   1 & \text{if } \Delta f \leq 0 \\
   \exp(-\Delta f / T) & \text{if } \Delta f > 0
   \end{cases}

If it is not accepted, the search goes on from the present structure. The best structure of all is always kept. It is the
result, also if the search has left it later.

Temperature
-----------

The first temperature follows from the first :math:`\max(4, n)` changes of the value, for :math:`n` parameters. With their
median :math:`m`, without the sign, it is

.. math::

   T_1 = -\frac{m}{\ln 0.3},

so that a typical rise is accepted with the probability 0.3. It is never higher than 0.2. Before :math:`T_1` is known, and
for the first two steps of each parameter, only steps which are not worse are accepted.

There are 30 temperatures in equal ratios (geometric cooling), the last one is always 0.0001:

.. math::

   T_{k} = T_1 \left(\frac{0.0001}{T_1}\right)^{(k - 1)/29}, \quad k = 1 \ldots 30

The calculated structures are divided equally among the temperatures. After each temperature the search goes on from the
best structure :cite:`Corana1987`.

Steps
-----

* The first two steps along each parameter have exactly the length of ``-d``.
* Later the parameters are changed one after the other, by a random part (0 to 1) of the length for this parameter. If
  the value has become worse, the next step of this parameter goes to the other side :cite:`HookeJeeves1961`.
* Each parameter has its own length :cite:`Corana1987`. After four steps of a parameter its length becomes larger if more
  than 60 % of them were accepted (up to 3 times), and smaller if less than 40 % were accepted (down to 1/3). It stays
  between 0.001 and 5 times ``-d``.
* After every three steps of this kind (or :math:`n`, if there are fewer parameters) there is one step which changes all
  parameters. It has the direction between two of the last :math:`8 n` accepted structures :cite:`Gilks1994`, and up to
  twice their distance. No parameter changes by more than 5 times ``-d``. This helps if the parameters depend on each
  other, for example if two atoms have to move together. A search with one parameter has no such steps.

Pseudocode
==========

.. code-block:: text

   x = start structure, f(x) is calculated
   T = 0
   REPEAT until --max-evals structures are calculated
     IF it is one of the first 2 n steps THEN
       x' = x, next parameter changed by +d or -d
     ELSE IF it is the turn of a step for all parameters THEN
       x' = x + r (a - b)          r random from -2 to 2, a and b earlier accepted structures
     ELSE
       x' = x, next parameter changed by up to its present length
     END IF
     calculate f(x')
     accept x' if f(x') <= f(x), or if a random number is less than exp(-(f(x') - f(x)) / T)
     keep the best structure
     change the length of the steps, and the side
     IF T = 0 and enough differences are known THEN
       T = first temperature
     ELSE IF it is time for the next temperature THEN
       lower T, x = best structure
     END IF
   END REPEAT
   result: the best structure

In CLEED
========

``csearch -s sa`` (see :ref:`csearch`) has these settings:

.. list-table:: Settings
   :header-rows: 1
   :widths: 20 15 65

   * - Setting
     - Default
     - Meaning
   * - ``-d``
     - 0.1 Å
     - Length of the first steps, and the scale of all later ones. Take not more than the expected error of the
       start structure.
   * - ``--max-evals``
     - 2000
     - Number of calculated structures. All of them are always used, because the temperatures are spread over this number.
       Set it: 2000 structures are often a long time.
   * - ``--max-iters``
     - no limit
     - Largest number of calculated structures at each of the 30 temperatures. The search is shorter than ``--max-evals``
       with it.
   * - ``--seed``
     - 0
     - Start value of the random numbers. The same seed gives the same search, on the same computer.
   * - ``-v``
     - none
     - Start from the best vertex of a simplex search.

The numbers of the temperatures and of the steps in the sections above are fixed. The log file contains the first
temperature. If it is 0.2, the first steps have changed the R factor very much: ``-d`` is possibly too large.

There are no hard limits for the parameters. The ranges in the input file (``zr:``) and too short distances (``rm:``)
add a penalty to the R factor, like for the other methods.

The program does not stop earlier if it finds nothing better, it does not raise the temperature again, and it does not go
over to another method at the end. To refine the result, use the simplex method with a small ``-d`` from the new
structure.

How good is it
==============

The first table is from the example :file:`examples/models/nicu` with three parameters: 20 searches with each method, from
the same 20 start structures, which were changed at random by up to 0.2 Å. The searches had ``-d 0.2`` and up to 150
structures. "Found" means that the R factor is at most 0.01 above the best one of all searches (0.068).

.. list-table:: Example Ni(111) + Cu
   :header-rows: 1
   :widths: 30 20 25 25

   * - Method
     - Found
     - Median of the R factors
     - Calculated structures
   * - Simulated annealing
     - 8 of 20
     - 0.134
     - 150
   * - Simplex
     - 12 of 20
     - 0.069
     - 41 to 137, median 64

With 20 searches such a difference can also be chance, but the model functions show the same.

The second table is from model functions, 1000 searches each, with other positions of the minimum each time. "Small minima" is
a parabola with ripples. "Curves" is the R factor of simple calculated curves with several minima. It is not a real surface.
The last column is the simplex method again and again from random start structures in the same range, until it has used the
same number of values. These functions were not used to choose the fixed numbers of the method.

.. list-table:: Searches which have found the best minimum
   :header-rows: 1
   :widths: 34 14 16 18 18

   * - Function
     - Values
     - Annealing
     - One simplex search
     - Several simplex searches
   * - Small minima, 5 parameters, start within 0.3 Å
     - 1000
     - 100 %
     - 63 %
     - 99 %
   * - Curves, 3 parameters, start within 0.2 Å
     - 150
     - 41 %
     - 78 %
     - 85 %
   * - The same with ``-d 0.1`` instead of 0.2
     - 150
     - 56 %
     - 77 %
     - 84 %
   * - The same with ``-d 0.2`` and more values
     - 400
     - 78 %
     - 78 %
     - 96 %
   * - Curves, 3 parameters, start within 0.3 Å
     - 1000
     - 57 %
     - 45 %
     - 96 %
   * - Curves, 5 parameters, start within 0.2 Å
     - 1500
     - 59 %
     - 32 %
     - 87 %
   * - Curves, 10 parameters, start within 0.1 Å
     - 1000
     - 85 %
     - 96 %
     - 100 %

One simplex search stops by itself after 65 to 250 values here (mean). So annealing is better than one simplex search if the start
is far away and many structures can be calculated, but several simplex searches are the best choice for the curves.

References
==========

.. bibliography::
   :filter: docname in docnames
