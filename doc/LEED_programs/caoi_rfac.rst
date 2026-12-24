.. _caoi_rfac:

caoi_rfac
=========

:code:`caoi_rfac` calculates the R factor for data with several angles of incidence. It
starts :ref:`crfac` once for each angle and prints the average.

.. _caoi_rfac_syntax:

Syntax
------

::

    caoi_rfac -c <control_file> -t <theoretical_file> [ OPTIONS... ]

.. _caoi_rfac_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 24 20 14 42

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-c``, ``--control``
     - file
     - mandatory
     - Control file with ``ia:`` lines, see below. The name without its ending is the
       name of the project.
   * - ``-t``, ``--theory``
     - file
     - mandatory
     - Result file of :ref:`caoi_leed`, for example :file:`p.res`, or the file
       :file:`p.rmin` with the best structure of a search. It has one part for each angle.
   * - ``-r``, ``--rfactor``
     - ``r1``, ``r2``, ``rb``, ``rp``, ``rs``
     - ``rp``
     - Type of the R factor, see :ref:`crfac_types`.
   * - ``-s``, ``--shift``
     - ``first[,last[,step]]`` in eV
     - ``-10,10,0.5``
     - Range of the energy shifts, as for :ref:`crfac`: one number is one shift.
   * - ``-v``, ``--potential``
     - eV
     - as :ref:`crfac` (4.0)
     - Imaginary part of the optical potential for the smoothing and for the R factors
       ``rp`` and ``rs``.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

Other options are refused.

Input
-----

- :file:`<control>.bul`, the bulk file with the name of the control file: only the line
  ``sa:`` with the number of angles is read.
- :file:`<control>.ctr`: a line of the :ref:`control file <control_file>` with the
  beginning ``ia: N`` belongs to the angle *N*. Lines without ``ia:`` are used for all
  angles. Each angle needs at least one curve. Lines of angles above ``sa`` are not used,
  with a warning.

For each angle the program writes the files :file:`<control>ia_N.ctr`,
:file:`<control>ia_N.the` (its part of the theory) and :file:`<control>ia_N.dum` (output of
``crfac``).

Output
------

::

    # angle 1: 0.211467 0.500000 -4.500000 128.000000
    # angle 2: 0.242452 0.644658 5.000000 77.000000
    0.223105 0.395092 0.250000 205.000000     #     Rp  RR  shift range

First the output of ``crfac`` for each angle, then the result. Its numbers are

- the average of the R factors, with the lengths of the energy ranges as weights. The
  weights ``wt`` in the control file only count between the curves of one angle.
- the relative error :math:`RR = (\sum_N 1 / RR_N^2)^{-1/2}`,
- the mean value of the energy shifts in eV. Each angle has its own best shift.
- the sum of the energy ranges in eV.

If anything is wrong, the program stops with a message and the exit status 1, and there is no
result.

Environment
-----------

:envvar:`CAOI_RFAC` is the R factor program, usually ``crfac``.

Example
-------

See :ref:`caoi_leed_example`. With another R factor and without a shift::

    caoi_rfac -c p.ctr -t p.res -r r2 -s 0,0
