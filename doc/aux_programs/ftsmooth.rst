.. _ftsmooth:

ftsmooth
========

:code:`ftsmooth` smooths experimental IV curves with a Fourier transform. It can also add an
offset, delete negative values and select a range of energies.

.. _ftsmooth_syntax:

Syntax
------

::

    ftsmooth -i <input_file> -o <output_file> -m s [ OPTIONS... ]

.. _ftsmooth_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 24 22 16 38

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-i``, ``--input``
     - file
     - standard input
     - Data with two columns: energy in eV, intensity. Lines with ``#`` are copied to
       the output.
   * - ``-o``, ``--output``
     - file
     - standard output
     - File for the result.
   * - ``-m``, ``--mode``
     - ``s``, ``n``
     - ``n``
     - ``s``: smooth the data. ``n``: do not smooth. **Without** ``-m s`` **the data are not
       smoothed.** Only the first letter counts, another one is an error.
   * - ``-c``, ``--cutoff``
     - number, > 0 to 1
     - 0.5
     - Part of the frequencies which is kept, relative to the largest one. A smaller value
       gives smoother curves. Values above 1 are set to 1. 0 and negative values are an
       error.
   * - ``-t``, ``--tailoff``
     - number > 0
     - 10
     - Steepness of the cut-off: a larger value gives a sharper limit. 0 and negative values
       are an error.
   * - ``-y``, ``--offset``
     - number, or nothing
     - no offset
     - Add this number to all intensities. Without a number, or with ``*`` or ``z``, the smallest
       value becomes 0.
   * - ``-d``, ``--delete``
     - none
     - off
     - Delete points with negative intensities.
   * - ``-r``, ``--range``
     - ``from:to``, in eV
     - all
     - Only write points in this range. Several ranges are separated by commas:
       ``60:80,100:200``. An empty limit, ``*`` or ``i`` means no limit: ``100:`` or
       ``*:200``. The colon is mandatory.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

The steps are made in this order: offset, smoothing, deletion, range. Smoothing needs at least
three points.

The help text of the program contains two errors: the option ``--yoffset`` does not exist (the
name is ``--offset``), and the example ``-r i 300`` does not work (write ``-r i:300``).
Unknown options are ignored.

.. _ftsmooth_examples:

Examples
--------

Smooth a curve, keep half of the frequencies::

    ftsmooth -i examples/models/nicu/nicu_10.fsm -o nicu_10.smo -m s

Smooth more, remove the background so that the minimum is 0, and use only 100 to 300 eV::

    ftsmooth -i examples/models/nicu/nicu_10.fsm -o nicu_10.smo -m s -c 0.2 -t 5 -y -r 100:300

The result can be used in a :ref:`control file <control_file>` (``ef=nicu_10.smo``).
