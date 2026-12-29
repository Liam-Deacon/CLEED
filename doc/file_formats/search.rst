.. _search_files:

****************************
Output files of a search
****************************

Purpose
=======

:ref:`csearch` writes these files to the current directory. ``<project>`` is the name of the input file
up to its first dot. Files of an earlier search with the same name are overwritten.

.. list-table::
   :header-rows: 1
   :widths: 24 30 46

   * - File
     - Written
     - Content
   * - :file:`<project>.log`
     - one line per calculation
     - Protocol of the search, see below.
   * - :file:`<project>.par`
     - each calculation
     - Atoms of the present geometry as ``po:`` lines, with the displacements as ``dr1`` or ``nd3``. It is the overlayer
       file for the LEED program.
   * - :file:`<project>.bsr`
     - each calculation
     - Copy of the :file:`.bul` file with the present angles ``it`` and ``ip``. For the rough structures of a
       :ref:`scan <algorithm-scan>` there are other settings at the end.
   * - :file:`<project>.res`
     - each calculation
     - Calculated intensities, see :ref:`result_file`.
   * - :file:`<project>.out`
     - each calculation
     - Standard output of the LEED program, for the rough structures of a scan also its warnings and errors.
   * - :file:`<project>.dum`
     - each calculation
     - Standard output of the R factor program: R factor, RR, shift in eV, energy range in eV.
   * - :file:`<project>.pmin`
     - each new best geometry
     - Copy of the :file:`.par` file.
   * - :file:`<project>.bmin`
     - each new best geometry
     - Copy of the :file:`.bsr` file.
   * - :file:`<project>.rmin`
     - each new best geometry
     - Copy of the :file:`.res` file.
   * - :file:`<project>.ver`
     - first simplex and each step, only simplex. For a scan each step, and the best simplex at the end
     - The present simplex, see below.
   * - :file:`<project>.vbk`
     - each step, only simplex and scan
     - The simplex of the step before.

There are no files with the endings :file:`.vtx` and :file:`.bak`.

The result of the search is in :file:`.pmin`. "Best" means the smallest sum ``rt`` of the R factor ``rf`` and the
penalty ``rg`` for distances and ranges, which is the value that the search minimises. But a geometry with ``rg`` above 1
is only in this file if no other one was calculated. A geometry with ``rg`` between 0 and 1 is a little outside of the limits. Versions until December 2026
used ``rf`` alone. If the line with the smallest ``rf`` in the protocol of such a search has a penalty, the structure
in :file:`.pmin` has atoms which are too close, or out of the range ``zr``.

The first line of :file:`.pmin` has the number of the structure: ``SEARCH No``. It counts only the structures which were
calculated, these are the lines with ``rf`` in the :file:`.log` file. The numbers in the :file:`.log` file also count the
refused ones (lines with ``**rfmax``), so they can be larger.

Calculate the best structure again with::

    cleed -i <project>.pmin -b <project>.bmin -o best.res > best.out

Protocol
========

The :file:`.log` file starts with the atoms, their coefficients for each parameter (``x_par``, ``y_par``,
``z_par``) and the settings of the method. Then each calculation has one line::

    #  7 par: -0.090 0.112 rf:0.3484 sh: 4.75 rg:0.0000 rt:0.3484  dt: Thu Dec 24 08:49:15 2026

.. list-table::
   :header-rows: 1
   :widths: 16 84

   * - Name
     - Meaning
   * - ``par``
     - Parameters: the displacements from the start geometry in Å. With ``sa: 1``, ``theta:`` and ``phi:`` follow, the
       changes of the angles in degrees.
   * - ``rf``
     - R factor. With ``sa: 1``, 10 is added for each measured beam which does not exist with this angle, and a part of 10
       if it does not exist at a part of the measured energies. So 10.45 can mean that one beam is missing, and that 0.45 is
       the R factor of the others. If the best structure has such a beam, there is a warning at the end with the number
       which was added.
   * - ``sh``
     - Energy shift in eV. If it is at the limit of the range (``rfr``, 10 or -10 by default), the geometry is still far away
       or the inner potential is wrong.
   * - ``rg``
     - Penalty for atoms which are too close (``rm``) or out of the range ``zr``.
   * - ``rt``
     - Sum of ``rf`` and ``rg``. The search minimises this value.
   * - ``dt``
     - Date and time.

A line with ``**rfmax: ..**`` is a geometry which was rejected before the LEED calculation. Its value is only an
estimate: the largest R factor of the calculations before, plus ``rg``. The end of the file
contains the final result of the method. Before the result there is the line
``=> The search has stopped at the largest number of ...`` if one of the :ref:`limits <csearch_options>` has ended the
search (not for simulated annealing, and not if a scan has done its largest number of simplex searches). With the line ``=> No useful result: no structure was calculated, theta was too large``
the files of the best structure are from an earlier search, if there are any. The line ``=> No useful result: no geometry inside the limits was found (zr, rm)``
at the end means that no geometry with ``rg`` up to 1 was calculated, see ``zr`` and ``rm``. The exit status
is then 1. The files remain, but they do not contain a result. Check these lines and the start positions in the
:ref:`input file <input_file>`.

The :ref:`scan <algorithm-scan>` first writes other lines, for example ``scan 2: -0.135 0.126 -0.008 rough:1.1680
sh: -10.00 rg:0.0000 sum:1.1680``. These structures were calculated with rough settings, so ``rough`` and ``sum`` are no R factors
of the result. They have their own numbers and are never in :file:`.pmin`.

The last line of a search with a result begins with ``=> Result, the best structure inside the limits:``. It gives the
smallest sum of R factor and penalty among the calculated geometries with ``rg`` up to 1, which are in the files
:file:`.pmin`, :file:`.bmin` and :file:`.rmin`. The simplex method also prints its last vertices before this line. If one
of them has a smaller value, it is outside of the limits. Look for its line above: with ``rf`` it was calculated, with
``rfmax`` its value is only the estimate described above.

Simplex file
============

.. code-block:: none

   2 3 demo
   3.484110e-01 -9.000000e-02 1.125000e-01
   3.464250e-01 -1.012500e-01 1.050000e-01
   3.468340e-01 -1.200000e-01 1.125000e-01
   Thu Dec 24 08:49:16 2026

The first line contains the number of parameters, the number of vertices and the name of the project. Each
other line is one vertex: the sum ``rt`` of R factor and penalty, and the parameters. The file can be used to continue a search, with the
option ``-v`` of :ref:`csearch`. Copy it to another name before, because it is overwritten. The search calculates all
vertices again, so that the best geometry is also in the new files if nothing better is found. Simulated annealing only
takes the best vertex as its start and calculates this one again.
