.. _control_file:

***************************
``*.ctr`` (control file)
***************************

Purpose
=======

``.ctr`` files map experimental I(V) curves to theoretical beam indices for
R-factor evaluation by :ref:`crfac`. Each non-comment line defines one curve
comparison.

Format
======

Each line is a set of ``key=value`` segments separated by ``:``, in any order::

    ef=<file>:ti=<beams>:id=<number>:wt=<weight>

.. list-table::
   :header-rows: 1
   :widths: 10 24 14 52

   * - Key
     - Value
     - Default
     - Meaning, wrong values
   * - ``ef``
     - file
     - mandatory
     - Experimental IV curve: two columns, energy in eV and intensity in arbitrary units, lines with ``#``
       are comments. The path is relative to the current directory. A missing file is an error.
       A file which was made with ``compress`` (``.Z``) is decompressed and compressed again, if these two programs are
       there. Since 28 December 2026 its name must not have one of the characters ``"``, ``$`` and :literal:`\``,
       or two backslashes behind each other. Rename such a file or decompress it. Names of other files can have them.
   * - ``ti``
     - beams
     - mandatory
     - Indices of the calculated beam, for example ``(1.00,0.00)``. Several beams are added with ``+`` or
       subtracted with ``-``: ``(1,0)+(0,1)``. A weight can be behind the beam or in front of it:
       ``(1,0)*0.2 + 0.8*(0,1)``. The indices must agree to 0.02 with a beam of the
       :ref:`result file <result_file>`. A beam which does not exist is **left out** with the message "Could not
       find". Only if none of the beams exists, the program stops with an error.
   * - ``wt``
     - number
     - 1
     - Weight of this curve in the average R factor. It is multiplied with the energy range of the
       curve. It only counts between curves for the same angle of incidence (``ia:``).
   * - ``id``
     - integer, not -9999
     - 1
     - Number of a group. ``crfac -a all`` prints the R factor of each group, see :ref:`crfac_groups`. It has no
       effect on the average R factor.
   * - ``e0``
     - number in eV
     - none
     - Energy at which the beam appears. It is read but has no effect at present.
   * - ``ia``
     - ``ia: N`` and a blank before ``ef``
     - none
     - Number of the angle of incidence, only for :ref:`caoi_rfac`.

Rules:

- Write no blanks around ``=`` and behind the name of the experimental file: they would belong to the name. In the list
  of beams blanks are allowed.
- A list of beams or a number which cannot be read completely is an error, for example ``wt=0,5`` or ``wt=5.d-1``. This
  is also checked in the experimental file and in the result file.
- Versions until December 2026 did not check this. Without a message, they ignored everything behind the first
  blank in the list of beams, a weight in front of a beam, and a ``-`` in front of the first beam. If a beam was in the
  list twice, only the last weight counted. If you have control files with ``ti=(1,0) + (0,1)``, ``ti=0.2*(1,0)`` or
  ``ti=-(1,0)``, calculate the R factors again.
- ``#`` begins a comment, except in the name of the experimental file. Empty lines are allowed.
- The energies of a curve can be in any order. Points with the same energy are joined to their average, with a warning.
- Two or more intensities of exactly 0 in a row at an end of an experimental curve mean "not measured". They are left out,
  with a warning. A single 0 at an end is a measured value. If the background was subtracted and negative values were set to
  0, a curve can have several real zeros at its end: write a very small number instead of 0 there. Nothing is compared in a
  gap of the curve, and what is a gap can depend on the option ``-v``. See :ref:`crfac_range`.
- ``ti=(1,0)*0.5+(0,1)*0.5`` is an average of calculated beams. It is right if the measured curve is the same average, or if
  the beams are equal by symmetry. At a tilted angle of incidence only those pairs stay equal which are mirror images in a mirror
  plane that contains the incident beam. ``crfac`` does not know the angle and gives no message. In a test with Cu(001)
  at 2 degrees, the average of four beams against one of them gave R = 0.20 for the same crystal. The command
  ``cleed symmetry --control`` checks a control file, also for the angle (:ref:`symmetry_beams`).
- An experimental file with less than two points is an error. A curve with less than two energies in the common
  range is left out with a warning. The common range depends on the shift.

Example (from ``examples/models/nicu/Ni111_Cu.ctr``)
====================================================

.. literalinclude:: ../../examples/models/nicu/Ni111_Cu.ctr
   :language: none
   :linenos:

Small complete example
======================

.. code-block:: none

   # two averaged beams, and one beam with half the weight
   ef=nicu_10.fsm:ti=(1.00,0.00)*0.5+(-1.00,1.00)*0.5:id=01:wt=1.
   ef=nicu_01.fsm:ti=(0.00,1.00):id=02:wt=0.5

Use it with the files of :file:`examples/models/nicu` and a result of ``cleed --nsym``::

    crfac -c small.ctr -t Ni111_Cu.res
