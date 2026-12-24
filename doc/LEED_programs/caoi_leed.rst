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

    caoi_leed -i <parameter_file> -b <bulk_file>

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
       :file:`p.par`. The name without the last four characters is the name of the
       project, here ``p``.
   * - ``-b``
     - file
     - file of ``-i``
     - Bulk file. Always give it: the overlayer file has no bulk atoms. It must be
       :file:`<project>.bsr`, here :file:`p.bsr`.
   * - ``-o``
     - file
     - :file:`<project>.res`
     - Accepted, but has no effect. The result is always :file:`<project>.res`.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

The option ``-e`` in the help text is ignored. An option at the end without its value
crashes the program.

.. _caoi_leed_input:

Input
-----

The angles are in the bulk file. The number of angles is read from a file with the fixed
name :file:`<project>.bsr`, and the calculations also look for files with the name of the
project. With another name for ``-b`` all calculations fail. (:ref:`csearch` writes the file with the right name.)

.. list-table::
   :header-rows: 1
   :widths: 16 34 50

   * - Key
     - Values
     - Meaning
   * - ``sa:``
     - integer
     - Number of angles. If it is missing, the program stops with exit status 1 and
       without a message.
   * - ``ipt:``
     - number of the angle, azimuth, polar angle
     - One line for each angle: the number (1, 2, ...), then ``ip`` and ``it`` in
       degrees, rounded to 0.01. Note the sequence: the azimuth is first.

The bulk file must not contain ``it:`` and ``ip:`` lines of its own. All other lines are
those of a normal :ref:`bulk file <bulk_file>`. The LEED programs print a harmless warning
for the line ``sa:``.

For each angle *N* the program writes :file:`<project>ia_N.bsr`, starts ::

    "$CAOI_LEED" -b "pia_N.bsr" -i "p.par" -o "pia_N.res" > "pia_N.out"

and joins the files :file:`pia_N.res` in :file:`p.res`. They are joined with a line ``Copy of ...`` between them, so
:ref:`crfac` cannot read :file:`p.res`. :ref:`caoi_rfac` reads the single files.

.. warning::

   If a calculation fails there is a message, but the exit status can be 0, and an old file :file:`pia_N.res` is joined
   as if it were new. Delete old ``*ia_N.res`` files before you start, and look at the messages.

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
