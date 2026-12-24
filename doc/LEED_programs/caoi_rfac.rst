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
     - Result file of :ref:`caoi_leed`. The option must be there, but the name is not
       used: the files :file:`<project>ia_N.res` are read.
   * - ``-r``, ``--rfactor``
     - ``r1``, ``r2``, ``rb``, ``rp``, ``rs``
     - ``rp``
     - Type of the R factor, see :ref:`crfac_types`.
   * - ``-s``, ``--shift``
     - ``first[,last[,step]]`` in eV
     - ``-10,10,0.5``
     - Range of the energy shifts, as for :ref:`crfac`. But missing numbers are taken
       from the default: ``-s 0`` means 0 to 10 eV. For one shift only write
       ``-s 0,0``.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

The options ``-a``, ``-o``, ``-v`` and ``-w`` of ``crfac`` do not work here, although the help text
contains some of them. An option at the end without its value crashes the program. The optical potential of the R factor is always the default
of 4 eV. Use a script as :envvar:`CAOI_RFAC` to change it, see
:ref:`csearch_rfactor`.

Input
-----

- :file:`<project>.bul`: only the line ``sa:`` with the number of angles is read. If the
  line is missing, the result is ``nan``.
- :file:`<project>.ctr`: a line of the :ref:`control file <control_file>` with the
  beginning ``ia: N`` belongs to the angle *N*. There must be no blanks in the rest of the
  line. Lines without ``ia:`` are used for all angles.
- :file:`<project>ia_N.res`: written by :ref:`caoi_leed`.

The program writes :file:`<project>ia_N.ctr` and :file:`<project>ia_N.dum` (output of
``crfac``) for each angle.

Output
------

::

    0.195532 0.395575 0.000000 204.500000     #     Rp  RR  shift range

The numbers are

- the average of the R factors, with the lengths of the energy ranges as weights,
- the relative error :math:`RR = (\sum_N 1 / RR_N^2)^{-1/2}`,
- the mean value of the energy shifts in eV. Each angle has its own best shift.
- the sum of the energy ranges in eV.

The title is always ``Rp``, also for the other types. Before this line the program prints its arguments. The program does not check whether
``crfac`` was successful: with wrong options it prints a meaningless number and the exit
status is 0. Look at the files :file:`<project>ia_N.dum` if the result is strange.

Environment
-----------

:envvar:`CAOI_RFAC` is the R factor program, usually ``crfac``.

Example
-------

See :ref:`caoi_leed_example`. With another R factor and without a shift::

    caoi_rfac -c p.ctr -t p.res -r r2 -s 0,0
