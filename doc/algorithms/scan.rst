.. _algorithm-scan:

=====================================
Rough Scan and Simplex Searches
=====================================

.. contents:: On this page
   :local:
   :depth: 2

What it does
============

A simplex search ends in the first minimum which it finds. So the start decides about the result. The scan
(``csearch -s scan``) looks for good starts first:

1. **Scan.** It calculates many structures at random places around the start geometry, with rough settings. This needs only
   a part of the time. The start geometry is tried first. A structure with a penalty above 1 (``zr:``, ``rm:``) is not
   calculated and does not count, another one is taken instead.
2. **Choice.** The structure with the smallest sum of R factor and penalty is the first start. The next start is the best
   one of all structures which differ from the earlier starts by more than a quarter of the span in at least one parameter,
   and so on.
3. **Simplex searches.** From each start there is a :ref:`simplex search <algorithm-simplex>` with the settings of your
   :file:`.bul` file. The next search begins when this one is finished, until ``--max-evals`` calculations are used, or 10
   searches are done.

**The rough numbers only decide where a search starts.** The R factors and the structure of the result come from
calculations with your settings, as with all other methods. The rough structures are never copied to :file:`.pmin`,
:file:`.bmin` and :file:`.rmin`.

.. code-block:: text

   Input: start geometry, span s, number of rough structures N, first step d

   1. FOR i = 1 TO N DO
   2.   x_i = random place between -s and +s for each parameter (x_1 = 0)
   3.   IF the penalty of x_i is above 1 THEN take another place
   4.   q_i = rough R factor + penalty
   5. END FOR
   6. WHILE structures, calculations and searches (10) are left DO
   7.   x = structure with the smallest q
   8.   Remove x and all structures with |x_i - x| <= s/4 for each parameter
   9.   Simplex search from x with the first step d and exact calculations
   10. END WHILE
   11. RETURN the best structure of all exact calculations

The rough settings
==================

They are lines at the end of the file :file:`.bsr`, which the search writes for each structure. A smaller ``lm:`` or a
larger ``ep:`` in your :file:`.bul` file stays. If the line is missing, the value of the table is used. All energies are
calculated.

.. list-table::
   :header-rows: 1
   :widths: 15 40 45

   * - Line
     - Value in the scan
     - Why
   * - ``lm:``
     - 4
     - Fewer partial waves make all matrices smaller.
   * - ``ep:``
     - 0.1
     - Fewer beams between the layers.

The LEED program can warn that phase shifts above ``l_max = 4`` are not used. This is only for the rough structures.

RESULTS_PLACEHOLDER

Options
=======

.. list-table::
   :header-rows: 1
   :widths: 22 28 50

   * - Option
     - Default
     - Meaning
   * - ``--scan-points``
     - 100 for each parameter, at least 200
     - Largest number of rough structures. There are fewer if nearly all places are outside of the limits, because the scan tries
       at most 20 times this number.
   * - ``--scan-span``
     - 0.4
     - Largest change of each parameter in the scan, in Å. For the angles of incidence 0.4 is 2 degrees (``it``) and
       20 degrees (``ip``), as for ``-d``. Take about the largest error which you expect in the start geometry.
   * - ``-d``
     - 0.1
     - First step of the simplex searches, in Å.
   * - ``--max-evals``
     - 2000
     - Largest number of calculations with your settings. The rough structures are not included. A new search only starts if
       it can calculate its first simplex and one more structure.
   * - ``--max-iters``
     - 10
     - Largest number of simplex searches.
   * - ``--seed``
     - 0
     - Another number gives other places in the scan.

The log file
============

.. code-block:: text

   => SCAN: up to 200 rough structures (lm: 4, ep: 0.1), span 0.400, then up to 10 simplex searches with 300 calculations

   scan 1: 0.000 0.000 0.000 rough:0.1550 sh: -6.75 rg:0.0000 sum:0.1550
   scan 2: 0.132 -0.301 0.214 rough:0.8315 sh: 3.25 rg:0.0000 sum:0.8315
   ...
   #  1 par: -0.032 -0.152 -0.355 rf:0.1879 sh: 3.50 rg:0.0000 rt:0.1879  dt: ...
   ...
   => Simplex search 1 from structure 90 of the scan: rough 0.1141, exact 0.1879, at the end 0.0315, 83 calculations until now

The lines of the rough structures begin with ``scan``. The lines with ``par:`` and ``rf:`` are the exact calculations, as for
the other methods. The last lines are a summary for each search. If several searches end with the same value and the same
positions, this is a good sign, but no proof.

At the end of the scan, the file :file:`.ver` contains the simplex of the best search. You can continue it with
``-s simplex -v``. If you stop the program before, it is the simplex of the last search. The best structure is always in
:file:`.pmin`.

Limits
======

* The scan can miss a deep and narrow minimum, because it never puts a structure near it. More parameters need more
  structures. With the default settings and one smooth valley, the best place of the scan is still about 0.04 Å away from
  the minimum in each parameter for 3 parameters, 0.12 Å for 10 and 0.16 Å for 20 (mean of 200 tests with a model function).
  If your start geometry is already as good as this, the scan does not help. With many parameters first search the few ones
  which you know least.
* The rough order is not the exact order. If the best structure depends on details, for example for heavy atoms with
  strong scattering in partial waves above 4, look at the values "rough" and "exact" in the summary lines.
* Several searches can end in the same minimum, because two different places often belong to one valley. The later searches
  only get the calculations which the earlier ones have left.
* If no structure of the scan is inside the limits ``zr:`` and ``rm:``, there is one simplex search from the start geometry.
* The structures are calculated one after the other.
