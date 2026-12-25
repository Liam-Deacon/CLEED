.. _algorithm-sa:

===================
Simulated Annealing
===================

Simulated annealing :cite:`Kirkpatrick1983,Cerny1985` is a random search which sometimes also accepts a worse structure.
In this way it can leave a local minimum. How often this happens depends on a number which is called temperature,
because the method imitates a crystal which grows from a melt that cools slowly.

.. contents:: On this page
   :local:
   :depth: 2

When to use it
==============

* Use the simplex method first. It needs fewer calculated structures. For the calculated curves of our tests one simplex
  search found the best minimum more often than annealing with 150 structures for 3 parameters, 250 for 5 or 1000 for
  10, see `How good is it`_.
* If the start structure is uncertain, do several simplex searches from different start structures. For the calculated
  curves this was better than one annealing search with the same number of structures in all tests (150 to 1500).
* This is not true for all functions. If there are many small minima near to each other, a simplex search ends in one of
  them. For such a function simulated annealing was the best method in all tests: 150 structures for 3 parameters, 250
  and 1000 for 5, and 500 for 10.
* Nobody knows before how many minima the R factor of a structure has. So simulated annealing is an independent check of
  the result of another method. It can use a large number of structures from one start structure, while a simplex search
  ends in the first minimum which it finds.
* Give it many structures. For the calculated curves with 3 parameters there was no difference to one simplex search
  with 400 structures, and annealing was better with 1000. For 5 parameters it was better with 1500. Several simplex
  searches with these numbers of structures were better than both.

No method can promise to find the best structure. Repeat the search with other values of ``--seed`` and from other start
structures, and compare the R factors.

Method
======

The method is a heuristic: it is made to find a good structure with few calculations. It uses the rule of Metropolis,
but it does not give a thermal distribution. After a step to a better structure the next step of this parameter goes to
the same side, so a step and the step back are not equally probable (there is no detailed balance).

Rule for a step
---------------

Each step changes the present structure :math:`\mathbf{x}` and gives a new value :math:`f` (R factor plus penalty). With
:math:`\Delta f = f_{new} - f_{present}`, the new structure is accepted with the probability :cite:`Metropolis1953`

.. math::

   P = \begin{cases}
   1 & \text{if } \Delta f \leq 0 \\
   \exp(-\Delta f / T) & \text{if } \Delta f > 0
   \end{cases}

If it is not accepted, the search goes on from the present structure. The best structure of all is always kept. It is
the result, also if the search has left it later.

Temperature
-----------

The first temperature follows from the first :math:`\max(4, n)` changes of the value, for :math:`n` parameters. With
their median :math:`m`, without the sign, it is

.. math::

   T_1 = -\frac{m}{\ln 0.3},

so that a typical rise is accepted with the probability 0.3. It is never higher than 0.2 and never lower than 0.0001.
Both limits have the unit of the R factor. So the method is made for values between about 0.01 and 2, and not for
functions with other scales. Before :math:`T_1` is known, no worse structure is accepted.

There are 30 temperatures in equal ratios (geometric cooling), from :math:`T_1` to 0.0001:

.. math::

   T_{k} = T_1 \left(\frac{0.0001}{T_1}\right)^{(k - 1)/29}, \quad k = 1 \ldots 30

The other structures are divided almost equally among the temperatures. After each temperature the search goes on from the
best structure :cite:`Corana1987`. The cooling does not begin before the first :math:`2 n` steps (see below) are done,
because they do not use the temperature. The last ones of them can count for :math:`T_1`, so there are fewer structures
at :math:`T_1` than at the other temperatures.

A short search skips some of the 30 temperatures, also the last one, because there is not one structure for each. This
happens if ``--max-evals`` is below :math:`2 n + 31` (below 35 for one parameter).

Steps
-----

* The first two steps along each parameter have exactly the length of ``-d``. They are only accepted if the value has
  become better.
* Later the parameters are changed one after the other, by a random part (0 to 1) of the length for this parameter.
* If the value has not become better, the next step of this parameter goes to the other side. So the search also looks
  at both sides of the start if all values there are equal. This is inspired by the method of Hooke and Jeeves
  :cite:`HookeJeeves1961`.
* Each parameter has its own length :cite:`Corana1987`. After every four of these later steps of a parameter its length becomes larger if
  more than 60 % of them were accepted (up to 3 times), and smaller if less than 40 % were accepted (down to 1/3). It
  stays between 0.001 and 5 times ``-d``.
* After every three steps of this kind (or :math:`n`, if there are fewer parameters) there is one step which changes all
  parameters. It has the direction between two of the last :math:`8 n` accepted structures, and up to twice their
  distance. No parameter changes by more than 5 times ``-d``: if one would, the whole step is shorter. This helps if the
  parameters depend on each other, for
  example if two atoms have to move together. There are no such steps with one parameter, and none before three
  structures were accepted. The idea is from adaptive
  direction sampling :cite:`Gilks1994`, but the length has another rule here.

Pseudocode
==========

.. code-block:: text

   x = start structure, f(x) is calculated
   T = 0
   REPEAT until --max-evals structures are calculated
     IF it is one of the first 2 n steps THEN
       x' = x, next parameter changed by +d or -d
     ELSE IF it is the turn of a step for all parameters THEN
       x' = x + r (a - b)          r random from -2 to 2, a and b earlier accepted structures,
                                   shorter if a parameter would change by more than 5 d
     ELSE
       x' = x, next parameter changed by up to its present length
     END IF
     calculate f(x')
     is_better = f(x') < f(x)
     IF it is one of the first 2 n steps THEN
       accept x' if is_better
     ELSE
       accept x' if f(x') <= f(x), or if T > 0 and a random number is less than exp(-(f(x') - f(x)) / T)
       change the length of the steps for this parameter, if only one was changed
     END IF
     next time to the other side, if only one parameter was changed and not is_better
     keep the best structure
     IF T = 0 and enough differences are known THEN
       T = first temperature
     ELSE IF the first 2 n steps are done and it is time for the next temperature THEN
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
     - Number of structures. Without ``--max-iters`` all of them are used, because the temperatures are spread over this
       number. A structure with a penalty above 1 counts too, but it costs no LEED calculation. Only the first two
       structures are always calculated. Set this number: 2000 structures are often a long time.
   * - ``--max-iters``
     - no limit
     - Largest number of structures at each of the 30 temperatures. The start, the first :math:`2 n` steps and those
       before :math:`T_1` is known come in addition. The search is shorter than ``--max-evals`` with it.
   * - ``--seed``
     - 0
     - Start value of the random numbers. The same seed gives the same search, on the same computer.
   * - ``-v``
     - none
     - Start from the best vertex of a simplex search.

The numbers of the temperatures and of the steps in the sections above are fixed. The log file contains the first
temperature. If it is 0.2, the first steps have changed the R factor very much: ``-d`` is possibly too large.

There are no hard limits for the parameters. The ranges in the input file (``zr:``) and too short distances (``rm:``)
add a penalty to the R factor, like for the other methods. The best structure in the log file is the one in
:file:`.pmin` and :file:`.rmin`: it was really calculated. It has the smallest sum of R factor and penalty of all
structures with a penalty up to 1. So it can be a little outside of the limits, look at ``rg`` in the log file.

A structure without an R factor (``nan``) ends ``csearch`` with an error. The function ``sr_sa_optimize`` can also be
used in other programs. There a point without a value is only worse than all others.

The program does not stop earlier if it finds nothing better, it does not raise the temperature again, and it does not
go over to another method at the end. To refine the result, use the simplex method with a small ``-d`` from the new
structure.

How good is it
==============

The first table is from the example :file:`examples/models/nicu` with three parameters: 20 searches with each method,
from the same 20 start structures, which were changed at random by up to 0.2 Å. The searches had ``-d 0.2`` and up to
150 structures. "Found" means that the R factor is at most 0.01 above the best one of all searches (0.068). Structures
which only got a penalty are not counted in the last column.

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
     - 145 to 150, median 150
   * - Simplex
     - 12 of 20
     - 0.069
     - 41 to 137, median 64

With 20 searches such a difference can also be chance.

The second table is from two model functions with 1000 searches in each row. The minimum is at another place each time,
up to the given distance from the start for each parameter. The last column is the simplex method again and again from
random start structures in the same range, until it has used the same number of values.

"Small minima" is a parabola with ripples: the minima have a distance of 0.15 Å. "Curves" is the R factor of simple
calculated curves without multiple scattering. It also has several minima, but the next one along each parameter is more
than 0.2 Å away. Neither is a real surface.

.. list-table:: Searches which have found the best minimum
   :header-rows: 1
   :widths: 28 12 12 12 12 12 12

   * - Function
     - Start within
     - ``-d``
     - Values
     - Annealing
     - One simplex search
     - Several simplex searches
   * - Small minima, 3 parameters
     - 0.3 Å
     - 0.1
     - 150
     - 70 %
     - 28 %
     - 56 %
   * - Small minima, 5 parameters
     - 0.3 Å
     - 0.1
     - 250
     - 54 %
     - 9 %
     - 15 %
   * - Small minima, 5 parameters
     - 0.3 Å
     - 0.1
     - 1000
     - 90 %
     - 9 %
     - 52 %
   * - Small minima, 10 parameters
     - 0.3 Å
     - 0.1
     - 500
     - 29 %
     - 0.5 %
     - 0.5 %
   * - Curves, 3 parameters
     - 0.2 Å
     - 0.2
     - 150
     - 44 %
     - 78 %
     - 86 %
   * - Curves, 3 parameters
     - 0.2 Å
     - 0.1
     - 150
     - 56 %
     - 78 %
     - 84 %
   * - Curves, 3 parameters
     - 0.2 Å
     - 0.2
     - 400
     - 80 %
     - 78 %
     - 97 %
   * - Curves, 3 parameters
     - 0.3 Å
     - 0.2
     - 1000
     - 61 %
     - 46 %
     - 95 %
   * - Curves, 5 parameters
     - 0.2 Å
     - 0.2
     - 250
     - 17 %
     - 34 %
     - 41 %
   * - Curves, 5 parameters
     - 0.2 Å
     - 0.2
     - 1500
     - 62 %
     - 34 %
     - 87 %
   * - Curves, 10 parameters
     - 0.1 Å
     - 0.1
     - 1000
     - 79 %
     - 86 %
     - 97 %

The searches in a row have the same functions and starts. For curves with 3 parameters and 400 values, 80 % and 78 % is
no difference: the 95 % interval is from -1.0 to +5.4 percentage points. The other differences between annealing and the
simplex method are larger than chance. One simplex search stops by itself after 55 to 330 values here (mean). The
program :file:`tests/compare_search_methods.c` makes this table. It is built together with the tests of CLEED, and takes
some minutes.

References
==========

.. bibliography::
   :filter: docname in docnames
