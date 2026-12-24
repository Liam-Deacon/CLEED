.. _caoi_leed:

caoi_leed
=========

:code:`caoi_leed` calculates the IV curves for several angles of incidence. It starts
the LEED program once for each angle and joins the results in one file. Together with
:ref:`caoi_rfac` it can be used in a search, so that one geometry is fitted to the data of
all angles.

.. _caoi_leed_syntax:

Syntax
------

::

    caoi_leed -i <parameter_file> [ -b <bulk_file> ] [ -o <result_file> ]

.. _caoi_leed_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 20 14 20 46

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-i``
     - file
     - mandatory
     - Parameter file with the atoms of the overlayer (``po:``), for example
       :file:`p.par`.
   * - ``-b``
     - file
     - name of ``-i`` with the ending :file:`.bsr`
     - Bulk file with the angles, see below.
   * - ``-o``
     - file
     - name of ``-i`` with the ending :file:`.res`
     - The results of all angles. Without its ending it is also the beginning of the
       names of the files for each angle. The endings ``.res``, ``.par``, ``.inp``,
       ``.bsr``, ``.bul`` and ``.ctr`` are cut, others are a part of the name.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

Other options are refused.

.. _caoi_leed_input:

Input
-----

The angles are in the bulk file.

.. list-table::
   :header-rows: 1
   :widths: 16 34 50

   * - Key
     - Values
     - Meaning
   * - ``sa:``
     - integer
     - Number of angles, 1 or more.
   * - ``ipt:``
     - number of the angle, azimuth, polar angle
     - One line for each angle: the number (1, 2, ...), then ``ip`` and ``it`` in
       degrees. Note the sequence: the azimuth is first.

There must be exactly one ``ipt:`` line for each of the angles 1 to ``sa``. Lines with higher
numbers are not used, with a warning. Lines ``it:`` and ``ip:`` in the bulk file are not used
either, so :ref:`csearch` cannot vary the angles (``sa: 1`` in its input file) together with
``caoi_leed``. All other lines are those of a normal
:ref:`bulk file <bulk_file>`.

For each angle *N* the program writes :file:`<result>ia_N.bsr`, a bulk file with only this
angle, and starts, here with the result file :file:`p.res`::

    "$CAOI_LEED" -b "pia_N.bsr" -i "p.par" -o "pia_N.res" > "pia_N.out"

Then it joins the files :file:`pia_N.res` in :file:`p.res`. There is a line ``Copy of ...``
before each part, so :ref:`crfac` cannot read :file:`p.res`, but :ref:`caoi_rfac` can.

If anything is wrong or a calculation fails, the program stops with a message and the exit
status 1. The old files :file:`p.res` and :file:`pia_N.res` are deleted before the first
calculation, and :file:`p.res` is only written when all calculations were successful.

Environment
-----------

:envvar:`CAOI_LEED` is the LEED program. Use ``cleed_nsym``, because ``cleed_sym`` is only
right for normal incidence.

.. _caoi_leed_example:

Example
-------

A search with two angles: normal incidence, and 5 degrees in the direction of the azimuth
90 degrees. Take :file:`p.bul`, :file:`p.inp` from :file:`examples/models/nicu`, remove the
lines ``it:``, ``ip:`` and ``sr:`` from the bulk file and add::

    sa: 2
    ipt: 1  0. 0.
    ipt: 2 90. 5.

The control file :file:`p.ctr` says which curve belongs to which angle::

    ia: 1 ef=nicu_10.fsm:ti=(1.00,0.00)
    ia: 1 ef=nicu_01.fsm:ti=(0.00,1.00)
    ia: 2 ef=nicu_10.fsm:ti=(1.00,0.00)

(In a real case the curves for the second angle are of course other files.) Then start
the search::

    export CAOI_LEED=cleed_nsym
    export CAOI_RFAC=crfac
    export CSEARCH_LEED=caoi_leed
    export CSEARCH_RFAC=caoi_rfac
    csearch -i p.inp

To start the program without a search, copy the files to the expected names::

    cp p.bul p.bsr
    cp p.inp p.par
    caoi_leed -i p.par -b p.bsr
    caoi_rfac -c p.ctr -t p.res
