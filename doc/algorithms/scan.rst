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
   :file:`.bul` file. The next search begins when this one is finished, until ``--max-evals`` calculations are used, or
   ``--max-iters`` searches are done (10 without this option).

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
   6. WHILE structures, calculations and searches are left DO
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

The warnings of the LEED program for the rough structures are in the file :file:`.out`, not on the screen: it says for each
energy that only the phase shifts up to ``l_max = 4`` are used. If a rough calculation fails, look into this file.

.. _algorithm-scan-measured:

What it costs and what it brings
================================

The time of a rough structure depends on how much there is to save. Your own number is easy to find: run the LEED program
once with your :file:`.bul` file and once with ``lm: 4`` and ``ep: 0.1``. These are the examples of the source code, on an
Apple M4 Max. "Place in the rough order" says where the three best ones of all random structures were in the rough list. In
an ideal case this is 1, 2, 3.

.. list-table::
   :header-rows: 1
   :widths: 34 12 22 32

   * - Example
     - ``lm:``
     - Time of a rough structure, part of an exact one
     - Place in the rough order
   * - Cu on Ni(111), short: 70 to 170 eV, used for the comparison of the methods
     - 6
     - 0.77
     - 1, 5, 6 of 300
   * - Cu on Ni(111), complete
     - 9
     - 0.47
     - 2, 1, 3 of 200
   * - Ni(111)-p(2x2)-O
     - 7
     - 0.23
     - 2, 1, 3 of 200
   * - C6D6 on Ru(001), (√7 x √7)
     - 7
     - 0.22
     - 4, 1, 21 of 100

The best structure was always among the first five of the rough list. So the rough order is good enough to choose the starts,
although the rough R factors differ from the exact ones. This does not mean that one of the starts is near the best structure.

How often does it find the best structure? The page :ref:`algorithms-comparison` compares all methods with the short example. With the
complete example (40 searches each, 3 parameters, starts up to 0.4 Å away, first step 0.2 Å, time of 300 exact structures) it
was:

- **25 of 40** searches with 200 rough structures and then simplex searches,
- **15 of 40** searches which repeated the simplex method from random places.

A difference of this size comes by chance in about 1 of 30 cases. The number of rough structures was not chosen blindly: in the
short example we tried 50, 100 and 200, and all of them found the minimum in 34 to 38 of 40 searches.

**In an example with 9 parameters we found no clear advantage.** For O on Ni(111) (16 searches each, the heights of the O atom
and of two Ni layers changed by up to 0.3 Å, first step 0.1 Å, time of about 400 exact structures, 400 rough structures) both methods
came to the lowest value in only **3 of 16** searches. The middle R factor + penalty was 0.33 with the scan and 0.36 without
it, and the scan was better from 10 of the 16 starts. Such a difference can easily come by chance. This was a short test: a third
of the searches were still improving at the end, and 400 rough structures are less than the default for 9 parameters (900).
In all starts the sideways positions were those of the input file, and only the scan changed them before its first search. So
the task was not exactly the same. For your own structure, start several searches from different places with both methods, and
compare the results.

The command for such a comparison with your own files is in :ref:`algorithms-comparison`.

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
     - Largest number of calculations with your settings. The rough structures are not included. A second or later
       search only starts if it can calculate its first simplex and one more structure.
   * - ``--max-iters``
     - 10
     - Largest number of simplex searches.
   * - ``--seed``
     - 0
     - Another number gives other places in the scan.

The log file
============

.. code-block:: text

   => SCAN: up to 200 rough structures, span 0.400, then up to 10 simplex searches with 300 calculations

   scan 1: 0.000 0.000 0.000 rough:0.2166 sh: -6.50 rg:0.0000 sum:0.2166
   scan 2: -0.135 0.126 -0.008 rough:1.1680 sh: -10.00 rg:0.0000 sum:1.1680
   ...
   #  1 par: 0.194 0.117 0.049 rf:0.0467 sh: 0.25 rg:0.0000 rt:0.0467  dt: ...
   ...
   => Simplex search 1 from structure 189 of the scan: rough 0.0431, exact 0.0467, at the end 0.0314, 71 calculations until now
   ...
   => Simplex search 2 from structure 191 of the scan: rough 0.0762, exact 0.0754, at the end 0.0742, 98 calculations until now

The lines of the rough structures begin with ``scan``. The lines with ``par:`` and ``rf:`` are the exact calculations, as for
the other methods. The last lines are a summary for each search. If several searches end with the same value and the same
positions, this is a good sign, but no proof.

At the end of the scan, the file :file:`.ver` contains the simplex of the best search, if all its corners were calculated.
You can continue it with ``-s simplex -v``. If you stop the program before, it is the simplex of the last search. The best
structure is always in :file:`.pmin`.

Limits
======

* The scan can miss a deep and narrow minimum, because it never puts a structure near it. More parameters need more
  structures: with 10 or 20 parameters, the best one of some thousand random places can still be farther away from the
  minimum than a good start geometry. First search the few parameters which you know least.
* The rough order is not the exact order. If the best structure depends on details, for example for heavy atoms with
  strong scattering in partial waves above 4, look at the values "rough" and "exact" in the summary lines.
* Several searches can end in the same minimum, because two different places often belong to one valley. The later searches
  only get the calculations which the earlier ones have left.
* If no structure of the scan is inside the limits ``zr:`` and ``rm:``, there is one simplex search from the start geometry.
* The structures are calculated one after the other.
