.. _corrections:

*****************************************
Corrections: are older results concerned?
*****************************************

In December 2026 the programs were compared with independent calculations and reviewed line by line. This
showed faults which had changed results without any message. This page lists every correction which can change a
result. For each one it says which input is concerned, how large the effect is, since when the fault exists, and what
to calculate again.

Most of these faults are already in the first version of this repository (15 September 2014). That version was made
from older programs, so results from before 2014 can be concerned too. This page only says "2014", because older
versions are not available here. If a note in the source gives an earlier date, the entry names it.

The short answer for a published structure:

- **R factors** of :ref:`crfac` have changed for all data. Old and new values cannot be compared.
- **Vibrations** which were fitted with ``dr1`` or ``dr3`` were too small, by a factor of about :math:`\sqrt{2}`.
- **Positions** of atoms are less sensitive. The only system measured so far is Cu on Ni(111)
  (``examples/models/nicu``): the height of Cu at the smallest R factor changed by 0.006 Å. This is one example and
  not a rule.
- With :ref:`cleed_sym`, three kinds of input gave the intensities of a wrong structure, see the
  table.

Am I concerned?
===============

Look for the features which you have used.

.. list-table::
   :header-rows: 1
   :widths: 46 30 24

   * - Used
     - Concerned
     - Entry
   * - ``crfac``, or a search with ``csearch``
     - always
     - :ref:`correction_rfactor`
   * - ``dr1`` or ``dr3`` with a value above 0
     - always, often more than 10 %
     - :ref:`correction_displacements`
   * - Atoms whose heights differ by 0.79 to 1.5 Å, for example (110) surfaces, oxides, or light atoms near the surface
     - often, up to more than 10 %
     - :ref:`correction_close_layers`
   * - Several atoms in one layer
     - 0.1 to 3 %, depends on ``ep:``
     - :ref:`correction_partial_waves`
   * - ``nd3``
     - always, no usable result
     - :ref:`correction_nd3`
   * - ``cleed_sym``, and ``a3:`` with x or y different from 0
     - always, can be large
     - :ref:`correction_stacking`
   * - ``cleed_sym`` with ``sm:``
     - often, can be large
     - :ref:`correction_mirror`
   * - ``cleed_sym`` or ``cleed --auto`` with ``it:`` above 0
     - always, wrong result
     - :ref:`correction_oblique`
   * - Numbers like ``1.d-4`` or ``0,1`` in an input file
     - always
     - :ref:`correction_numbers`
   * - A phase shift file with energies in Rydberg (``Ry`` in its first line)
     - always
     - :ref:`correction_rydberg`
   * - A superstructure on a bulk with several atoms in one layer
     - some percent
     - :ref:`correction_beams`
   * - ``it:`` above 0, or an oblique superstructure
     - beams can be missing
     - :ref:`correction_beams`
   * - ``a1`` and ``a2`` perpendicular, but not along x and y
     - names of the beams
     - :ref:`correction_names`
   * - ``ti=`` with blanks, weights or a minus
     - always
     - :ref:`correction_lists`
   * - Several angles of incidence (``sa: 2`` or more)
     - only if a calculation failed
     - :ref:`correction_angles`
   * - The structure in a :file:`.pmin` file
     - if it has a penalty
     - :ref:`correction_search`
   * - ``csearch -s powell``
     - versions from December 2025 on
     - :ref:`correction_search`
   * - ``mkiv``
     - always, a few percent for single spots
     - :ref:`correction_tools`
   * - ``ftsmooth``, ``latt``, ``debye``, ``patt-gui``
     - some options
     - :ref:`correction_tools`
   * - None of these, only intensities without vibrations or with ``dmt``
     - about 1 %
     - :ref:`correction_small`

Wrong intensities
=================

The sizes are relative differences between the old and the corrected intensities, as root mean square (rms) weighted
by the intensity, if nothing else is said.

.. _correction_displacements:

Vibrations with ``dr1`` and ``dr3``
-----------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``
   * - Input
     - ``dr1`` or ``dr3`` behind an atom, with a value above 0. Not ``dmt``: a second fault cancelled this one there,
       and the change is about 1 %.
   * - Effect
     - The mean square displacement was counted twice. The beams were damped too strongly, more so at high
       energies. A fit finds displacements which are too small, by a factor of about :math:`\sqrt{2}`.
   * - Size
     - 14 % for ``Ni111_2x2O`` (70 to 300 eV, up to 57 % for one beam) and 11 % for ``Ni111_Cu`` (60 to 120 eV).
       Three models which were also calculated with TensErLEED differed by 24 to 37 %, and by less than 0.06 % after
       the correction. In a scan of ``dr3`` for Cu on Ni(111), the smallest R factor was at 0.033 Å before and is at
       0.043 Å now. The height of Cu changed by 0.001 Å.
   * - Since
     - 19 September 2000, from a note in the source, and in the version of 2014. The same notes say that the
       meaning of the input changed in that month. For older results, look at how the publication defines its values.
   * - In your files
     - ``dr1`` or ``dr3`` in :file:`*.bul`, :file:`*.inp` or :file:`*.par`.
   * - What to do
     - Calculate again. Fit the displacements again, and start with :math:`\sqrt{2}` times the old values.
       Displacements which were measured or taken from the literature stay as they are. See :ref:`displacements`.
   * - Corrected
     - 24 December 2026, pull request `#93`_

.. _correction_close_layers:

Atoms in close layers
---------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``
   * - Input
     - Two layers with a distance between 0.79 Å and 1.5 Å, in the bulk, in the overlayer or between them.
   * - Effect
     - The two layers were calculated separately and combined with plane waves (layer doubling). This is not accurate for
       small distances, and a smaller ``ep`` does not always help. Such atoms are now in one composite layer.
   * - Size
     - For 50 to 300 eV, ``ep: 1.e-3`` and ``lm: 8``: 0.4 % for Ni(110), 1 % for Cu(110), 3 % for Pt(110), 11 % for
       Re(10-10) with distances of 0.80 and 1.59 Å, and 3 % for oxygen 0.77 Å above Ni(100). Single beams differ more.
   * - Since
     - 2014 (``MIN_DIST`` in ``leed_def.h``). The manual says 1.1 Å. Before 28 March 2014 the files had their own value, which
       is not known for certain.
   * - In your files
     - The heights of the atoms in :file:`*.bul` and :file:`*.inp`.
   * - What to do
     - Calculate again. The program does not combine atoms of the bulk file with atoms of the overlayer file. It gives a
       warning if they are too close. Follow :ref:`close_layers`: for (110) surfaces, copy some layers of the crystal to the
       overlayer file.
   * - Corrected
     - DATE108, pull request `#108`_

.. _correction_partial_waves:

Weak partial waves in layers with several atoms
-----------------------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``. Not for atoms with ``nd3``.
   * - Input
     - Several atoms in one layer (composite layers).
   * - Effect
     - Partial waves with a scattering factor below ``ep:`` were left out in these layers. ``ep:`` was meant for the lattice
       sums.
   * - Size
     - ``ep: 1.e-3``, ``lm: 8``: 0.1 % for Ni, Cu and O on Ni, 0.2 % for Pt, 3 % for Re with short distances.
       ``ep: 1.e-2``: about 1 %, Re 6 %.
   * - Since
     - 2014. A note in the source for this part of the program is from 7 August 1995.
   * - In your files
     - ``ep:`` in :file:`*.bul`. The output of the program lists the layers and their atoms.
   * - What to do
     - Calculate again if you used ``ep: 1.e-2``, or strongly scattering atoms like Re.
   * - Corrected
     - DATE108, pull request `#108`_

.. _correction_stacking:

``cleed_sym`` and bulk cells with a sideways shift
--------------------------------------------------

.. list-table::
   :widths: 18 82

   * - Program
     - ``cleed_sym``
   * - Input
     - ``a3:`` with a first or second number different from 0, for example a small cell of an fcc or diamond crystal.
   * - Effect
     - The program ignored the sideways shift. It calculated a crystal whose unit cells are exactly below each other.
   * - Size
     - Depends on how much the upper layers hide the bulk: 32 % for Si(111) with two Si atoms on top, where the
       (0,0) beam at 100 eV was 19 times too strong, and 5 % for ``Si111_Er_r1`` below five layers of a silicide.
   * - Since
     - 2014
   * - In your files
     - ``a3:`` in :file:`*.bul`. The result file does not show which program was used: ``cleed_sym`` also writes
       ``CLEED_NSYM``, but it lists only one beam of each group of equivalent beams.
   * - What to do
     - Calculate again. ``cleed_nsym`` did not have this fault.
   * - Corrected
     - 23 December 2026, pull request `#87`_

Both programs also reverse an ``a3`` which points out of the crystal. They changed only the sign of z, which gives the
mirrored stacking if ``a3`` has a sideways part. Since `#87`_ the whole vector is reversed.

.. _correction_mirror:

``cleed_sym`` and mirror planes
-------------------------------

.. list-table::
   :widths: 18 82

   * - Program
     - ``cleed_sym``
   * - Input
     - ``sm:``, together with several atoms in one layer, a direction with few digits
       (``sm: 1.245 -0.7188``), or three mirror planes. ``sr:`` alone is not concerned.
   * - Effect
     - The sum over equivalent beams was in the wrong place, and beams on a mirror plane were missing.
   * - Size
     - Ni(111)-p(2×2)-O with one mirror plane: 15 %, 74 % for one half order beam, and 31 of 35 beams in the
       file. Other models: 2 to 3 %, up to 40 % for one beam.
   * - Since
     - 2014
   * - In your files
     - ``sm:`` in :file:`*.bul` or :file:`*.inp`.
   * - What to do
     - Calculate again.
   * - Corrected
     - 24 December 2026, pull request `#93`_

``cleed_sym`` also accepted symmetries which the structure does not have: rotation axes and mirror planes in layers with
several atoms (`#88`_), a stacking of the bulk without the symmetry (`#87`_), and incomplete lists of mirror planes, for
example only 0 and 45 degrees (`#93`_). The result belongs to another structure. This cannot be seen in the files.
Start the same input again: the program now stops if the symmetry is wrong.

.. _correction_oblique:

``cleed_sym`` at oblique incidence
----------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, and ``cleed --auto`` if ``sr:`` or ``sm:`` is in the input
   * - Input
     - ``it:`` above 0
   * - Effect
     - The method of ``cleed_sym`` is only valid for normal incidence. It calculated without a message.
   * - Size
     - The result cannot be used: more than 200 % for Ni(111)-p(2×2)-O at 10 degrees, with 22 of 67 beams.
   * - Since
     - ``cleed_sym``: 2014. ``cleed --auto``: 7 January 2026 (`#72`_).
   * - In your files
     - ``it:`` in :file:`*.bul` or :file:`*.inp`.
   * - What to do
     - Calculate again with ``cleed_nsym``. ``cleed_sym`` now stops with a message.
   * - Corrected
     - 24 December 2026, pull request `#93`_

.. _correction_nd3:

Anisotropic vibrations with ``nd3``
-----------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_nsym``. ``cleed_sym`` accepted ``nd3``, which it cannot calculate.
   * - Effect
     - The atoms were left out, with an error message in the output. If all atoms had ``nd3``, all intensities were 0.
       Behind this fault, a factor of 1/2 was missing and the directions were exchanged.
   * - Since
     - 2014
   * - What to do
     - Calculate again.
   * - Corrected
     - 24 December 2026, pull request `#93`_

.. _correction_numbers:

Numbers which the programs did not understand
---------------------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``, ``csearch``, ``crfac``
   * - Input
     - Exponents from Fortran (``1.d-4``), a decimal comma (``0,1``), lines with missing numbers, ``ep:`` of 1 or more.
   * - Effect
     - The first part of the number was used, 1 for ``1.d-4`` and 0 for ``0,1``. A missing number kept an old value.
   * - Size
     - ``ep: 1.d-4`` for ``Ni111_Cu``: 60 %.
   * - Since
     - 2014
   * - In your files
     - A ``d`` or a comma in a number.
   * - What to do
     - Correct the number and calculate again. The programs now stop and show the line, see
       :ref:`file_format_conventions`.
   * - Corrected
     - 24 December 2026, pull request `#101`_

.. _correction_rydberg:

Phase shifts in Rydberg
-----------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``
   * - Input
     - A phase shift file with ``Ry`` in its first line. In ``data/phase`` this is only :file:`S_TiS2.phs`.
   * - Effect
     - The energies were multiplied by 2 (``cleed_nsym``) or by 0.07 (``cleed_sym``) instead of 0.5, so the phase
       shifts of other energies were used. The size was not measured.
   * - Since
     - Version of 2014. A note in the source gives 15 July 2003 for the factor in ``cleed_nsym``.
   * - What to do
     - Calculate again.
   * - Corrected
     - 23 December 2026, pull request `#87`_

.. _correction_beams:

Superstructures and missing beams
---------------------------------

All entries of this table are in the version of 2014 and concern both LEED programs. They were corrected on
24 December 2026 (`#93`_).

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Input
     - Effect
   * - Superstructure on a bulk with several atoms in one layer (hcp crystals, compounds)
     - Wrong wave vector for the fractional order beams in the bulk layer, 3 % in the example.
   * - ``it:`` above 0
     - Beams missing in the calculation and in the file (3 of 9 in one example), others listed which do not exist.
   * - Oblique lattice vectors or superstructures, for example ``m1: 1 6``, ``m2: 0 2``
     - Beams missing, in this example all of fractional order.
   * - Superstructure given by ``b1:`` and ``b2:`` with few digits
     - Fractional order beams inaccurate or missing.

Compare the lines ``#bn`` and ``#bi`` of the old result file with those of a new one (:ref:`result_file`). If beams
were missing, calculate again.

.. _correction_names:

Names of the beams
------------------

If ``a1`` and ``a2`` are perpendicular but not along x and y, the last digit in the file decided whether a beam was
called (h,k) or (k,-h). In a test 36 of 72 cells had other names than now. The intensities are right, but
``crfac`` compared the wrong beams if the control file was written for the other names. This is in the version of 2014
for both LEED programs, and was corrected on 24 December 2026 (`#102`_). Compare the list of beams in a new result
file with your control file.

.. _correction_small:

Small changes in every calculation
----------------------------------

The lattice sums used some wrong points, in layers with an offset (`#87`_; a note in the source gives 18 September
2002) and at the edge of the radius (`#93`_). One factor used the real instead of the complex wave number (`#93`_).
``dmt`` now uses the Debye integral instead of an approximation (`#93`_). All of this is in the version of 2014.

.. list-table::
   :header-rows: 1
   :widths: 50 50

   * - Model
     - Change
   * - ``Ni111_Cu`` without vibrations
     - 0.7 %
   * - ``Ni111_2x2O`` without vibrations
     - 0.5 %
   * - Si(111), without vibrations
     - 2 %
   * - ``Ni111_Cu`` with ``dmt``
     - 1.0 %

Calculate again if weak beams matter.

Rare cases
----------

All entries are in the version of 2014. Their size was not measured.

.. list-table::
   :header-rows: 1
   :widths: 42 40 18

   * - Input
     - Effect
     - Corrected
   * - An atom without ``dr1``, ``dr3``, ``nd3`` or ``dmt``
     - The kind of vibration was read from memory which was never set. By chance the atom could be treated like one
       with ``nd3`` and left out.
     - `#101`_
   * - ``cleed_nsym`` with energies which are nearly equal
     - The lattice sum of the energy before was used.
     - `#90`_
   * - Energies below about 1 eV, without ``lm:``
     - No partial wave except l = 0, and arrays which were too small.
     - `#90`_

.. _correction_rfactor:

Wrong R factors
===============

Smoothing and common range
--------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``crfac``, and ``csearch``, which starts it
   * - Input
     - All
   * - Effect
     - 1. The smoothing (option ``-v``, 4 eV by default) added wrong points to one half of the measured curve. Calculated
          curves with uneven energy steps were not smoothed.
       2. The common energy range was moved in the wrong direction for a shift different from 0. Extrapolated values
          were compared, and measured points were left out.
   * - Size
     - See the next table. Two equal curves had an R factor of 0.29. For Cu on Ni(111) the height at the smallest
       R factor changed by 0.005 Å.
   * - Since
     - Version of 2014. The last notes in the two source files are from August 1995.
   * - In your files
     - The range, the fourth number in the output of ``crfac``, is another one: 1565 eV before and 1525 eV
       now for ``Ni111_Cu``.
   * - What to do
     - Calculate the R factors again. Do not compare an old value with a new one. If you compare structures or publish an
       error bar, repeat the fit.
   * - Corrected
     - 23 December 2026, pull request `#89`_

Pendry R factor and energy shift with the same calculated curves:

.. list-table::
   :header-rows: 1
   :widths: 34 33 33

   * - Example
     - Before
     - Now
   * - ``Ni111_Cu``
     - 0.305 at -7 eV
     - 0.244 at -6 eV
   * - ``Ni111_2x2O``
     - 0.640 at 2.5 eV
     - 0.654 at 3.5 eV
   * - ``r7hcp``
     - 0.407 at 3.5 eV
     - 0.355 at 4.5 eV

R1, R2 and Rb change by similar amounts.

.. _correction_lists:

Beams and curves which were left out
------------------------------------

All entries are in the version of 2014.

.. list-table::
   :header-rows: 1
   :widths: 42 40 18

   * - Input
     - Effect
     - Corrected
   * - ``ti=`` with blanks, ``ti=(1,0) + (0,1)``
     - Everything behind the first blank was ignored.
     - `#101`_
   * - ``ti=`` with a weight in front of a beam, ``ti=0.2*(1,0)``, or with a minus in front, ``ti=-(1,0)``
     - Weight and minus were ignored.
     - `#101`_
   * - The same beam twice in ``ti=``
     - Only the last weight counted.
     - `#101`_
   * - Control file without an empty line at the end
     - The last curve was ignored. The range in the output is too small then.
     - `#87`_
   * - Every result file
     - The last calculated energy was replaced by 0. ``Ni111_Cu``: 0.3049 instead of 0.3047.
     - `#87`_
   * - Result files from other programs, with more than 15 characters for a number
     - The exponents were lost.
     - `#87`_
   * - A curve which is constant or 0
     - An error code entered the average. R1, R2 and Rb could be ``inf``.
     - `#84`_, `#89`_
   * - Superstructures with beams which are closer than 0.02
     - The first beam within 0.02 was used instead of the nearest.
     - `#93`_

If your control file has one of these forms, calculate the R factors again. See :ref:`control_file`.

.. _correction_angles:

Several angles of incidence
---------------------------

``caoi_leed`` and ``caoi_rfac`` are started by ``csearch`` if the bulk file has ``sa:`` with two or more angles. If a
program or a file was missing, or if one calculation failed, they still printed an R factor. It came from old
files or from numbers which were never set. ``-t`` of ``caoi_rfac`` was ignored, and the angles were rounded to 0.01
degrees. The version of 2014 has these faults (its files are from March 2008). They were corrected on 24 December 2026
(`#103`_). Compare the last R factor in the :file:`.log` file with a new run of ``caoi_rfac``.

.. _correction_search:

Searches
========

A search uses the intensities and R factors above. If they are concerned, the search is concerned too. These faults
come in addition:

.. list-table::
   :header-rows: 1
   :widths: 26 44 30

   * - Input
     - Effect
     - Since, corrected
   * - Any search with ``csearch``
     - "Best structure" (:file:`.pmin`, :file:`.rmin`, :file:`.bmin`) meant the smallest R factor alone, also if atoms
       were too close or out of the range ``zr:``. Look for the smallest ``rf`` in the :file:`.log` file. If its
       ``rg`` is above 0, use the line with the smallest ``rt``.
     - 2014 to 24 December 2026, `#101`_
   * - Any search
     - The three files of the best structure were not written under their names. Use the :file:`.log` file.
     - Only sources from 30 April 2014 to 17 December 2025, `#31`_
   * - ``-v``
     - A continued search could lose the best structure of the first one. Compare the :file:`.log` files.
     - 2014 to 24 December 2026, `#101`_
   * - Any search
     - The search went on if the R factor was not a number (``nan`` in the :file:`.log` file).
     - 2014 to 24 December 2026, `#101`_
   * - ``-s powell``
     - A minimum closer to the start than one step was missed, and the last structure was not always the best one.
       Search again.
     - 17 December 2025 (`#31`_) to 24 December 2026, `#104`_. The method of 2014 was another one.

.. _correction_tools:

Evaluation of images, and other programs
========================================

All entries are in the version of 2014.

.. list-table::
   :header-rows: 1
   :widths: 14 58 28

   * - Program
     - Fault
     - Corrected
   * - :ref:`mkiv`
     - The energy of the reference image was read as 0 eV. The beam current of ``-b`` was ignored.
     - `#87`_
   * - :ref:`mkiv`
     - Background subtraction (``BACKGROUND`` 2, the default) with ``VERH`` above 1: only four parts of the ring around the spot were
       used. For 13,140 calculated spots and ``VERH`` 1.5 the intensities were 2.5 % too low on average, single spots
       between 19 % too low and 8 % too high.
     - `#107`_
   * - :ref:`mkiv`
     - The areas were centred on whole pixels. The mean error of calculated spots was 4.9 % and
       is 2.6 % now, the largest one was 50 % and is 26 %.
     - `#107`_
   * - :ref:`mkiv`
     - Without a beam current (``-b``) the program always used 100, without a message, so the intensities were not
       divided by the current.
     - `#107`_
   * - :ref:`mkiv`
     - A mask with the name :file:`ima.byte` was replaced by the image with the marked spots, and the next run was wrong.
       The line behind the list of ``NDESIRE`` was skipped, and ``-P`` had no effect.
     - `#107`_
   * - :ref:`latt`
     - ``-i <file>`` was ignored if ``-t`` came behind it. A line like ``pb: O 0 0,5 1`` was dropped, so an atom was missing.
       The order of the atoms in the file could change the top layer of the surface.
     - `#107`_
   * - :ref:`ftsmooth`
     - ``-y`` moved the energies instead of the intensities, ``-d`` did not remove negative points, the ranges of
       ``-r`` were wrong, and ``-i`` and ``-o`` had no effect.
     - `#87`_
   * - :ref:`latt`
     - Tilted surfaces: the atoms of the cell were rotated, but not the lattice. Cells of surfaces like fcc(411) were
       not primitive and left out atoms.
     - `#87`_
   * - :ref:`debye`
     - Wrong formula, ``-T`` and ``--kg`` ignored. This does not concern ``dmt``.
     - `#93`_
   * - ``patt-gui``
     - Domains missing for large cells, some labels with the wrong sign.
     - `#63`_

Evaluate images again if you used the background subtraction of ``mkiv``. For the others, repeat the evaluation if you have
used one of these options. Sizes which are not in the table were not measured.

Faults which could not give a wrong result
==========================================

These ended with a message, a crash or an empty file. They are listed here to explain old notes and failed runs.

.. list-table::
   :header-rows: 1
   :widths: 24 54 22

   * - Program
     - Fault
     - Corrected
   * - ``cleed_nsym``
     - No intensities for rising energies: the file has a list of beams but no numbers, and the exit status is 0. No
       version of this repository before 23 December 2026 gives results with ``cleed_nsym`` for normal input.
     - `#87`_
   * - ``cleed_sym``, ``cleed_nsym``
     - Crash for some lengths of comments, for a bulk layer across the border of the unit cell, for short rows of phase
       shifts and without an overlayer. "Singular matrix" for small vibrations with many angular momenta.
     - `#87`_, `#93`_
   * - ``cleed_sym``
     - Every file written with ``-w`` crashed the program with ``-r``. Some correct symmetries were refused.
     - `#88`_, `#93`_
   * - ``cleed_sym``
     - ``sr: 6`` had no effect, so the calculation was only slower.
     - `#93`_
   * - ``latt``
     - Crash or wrong memory with an input file (basis atoms), nothing written with ``-o``.
     - `#22`_, `#87`_
   * - ``csearch``
     - Writing outside of an array for the types of the atoms.
     - `#31`_
   * - ``crfac``
     - A step of 0 in ``-s`` did not end.
     - `#89`_
   * - C functions
     - ``matcol``, ``matrow``, ``matscal`` and ``leed_ld_potstep`` were wrong for some arguments. The programs do not use
       them in this way.
     - `#106`_

.. _file_versions:

Which version made my file?
===========================

Look at the lines ``#vn`` and ``#rv`` at the start of the result file (:file:`*.res`, :file:`*.rmin`):

.. list-table::
   :header-rows: 1
   :widths: 46 54

   * - Line
     - Version
   * - ``#vn 0.20 (version GH/30.08.97)``, or another date
     - Older programs, before this repository
   * - ``#vn cleed_nsym (2014.07.04 - )``
     - This repository, before 10 January 2026
   * - ``#vn cleed_nsym (0.1.0 - )`` without a line ``#rv``
     - 10 January 2026 or later. The version is the same before and after the corrections. Look at the date in
       ``#ts``: a result from before 23 December 2026 has no correction of December 2026.
   * - ``#rv 5852308d64fe 2026-12-24``
     - The commit of the source, and its date. All corrections up to this commit are included.

The line ``#rv`` exists since the version which has this page. ``+changes`` behind the commit means that the source
files were changed. ``unknown`` means that the program was built from files without git. For a commit with git::

    git merge-base --is-ancestor c45c22b 5852308d64fe && echo "corrected vibrations (#93)"

.. list-table:: Commits of the most important corrections
   :header-rows: 1
   :widths: 24 24 52

   * - Pull request
     - Commit
     - Subject
   * - `#87`_
     - ``45a5b22``
     - Stacking in ``cleed_sym``, lattice sum, Rydberg, last curve
   * - `#89`_
     - ``4e0e4fa``
     - Smoothing and common range of the R factor
   * - `#93`_
     - ``c45c22b``
     - Vibrations, mirror planes, lists of beams
   * - `#101`_
     - ``32ea80a``
     - Numbers, lists of beams in control files, best structure
   * - `#102`_
     - ``262c390``
     - Names of the beams

``csearch`` writes its revision at the start of the :file:`.log` file. This is only the revision of
``csearch``. The one of the LEED program is in the :file:`.rmin` file. ``cleed_nsym``, ``cleed_sym``, ``crfac``,
``csearch`` and ``mkiv`` print their revision with ``-V``.

To test installed programs, run the first example of :ref:`start_here`. Corrected programs give
``0.248`` at ``-6.00``. About 0.30 at -7 eV means an uncorrected R factor, and 0.244 at -6 eV uncorrected
vibrations.

This repository has no release yet. All its programs were built from the source.

.. _corrections_notes:

Older programs
==============

The source files contain notes of the authors about corrections from before 2014. These versions are not
available here, so nothing was measured. The notes help to judge results from that time:

.. list-table::
   :header-rows: 1
   :widths: 24 24 52

   * - Date in the source
     - File
     - Note
   * - 14 September 1995
     - ``linpbullayer.c``
     - Distance between the last layers of the bulk
   * - 30 August 1997
     - ``linprdovl*.c``
     - Smallest distance between layers
   * - 27 February 1998
     - ``lbmgen*.c``
     - Largest wave vector of the list of beams uses the inner potential
   * - 15 June and 14 August 1998
     - ``leed_sym``
     - Equivalent beams, also in layers with several atoms
   * - 13 January 1999
     - ``linpbullaysym.c``
     - Sign of the origin of the bulk layers
   * - October 1999
     - ``lbmgensym.c``
     - Equivalent beams with more than two mirror planes
   * - 4 May 2000
     - ``lpctemtl.c``
     - Sum for the vibrations
   * - 19 and 27 September 2000
     - ``lpctemtl.c``, ``INFO``
     - Vibrations are given as mean square displacements instead of amplitudes. The fault in
       :ref:`correction_displacements` came with this change. ``dmt`` corrected.
   * - 12 October 2000
     - ``crfrdcleed.c``
     - Number of energies in ``crfac``
   * - 27 November 2001
     - ``srevalrf.c``
     - Range of shifts in ``csearch`` independent of the shift of the calculation before
   * - 16 and 17 July 2002
     - ``leed_nsym``
     - Vibrations with ``nd3`` (not usable until `#93`_)
   * - 18 September 2002
     - ``lmslsumij.c``
     - Limits of the lattice sum. The fault in :ref:`correction_small` probably came with this change.
   * - 15 July 2003
     - ``linpphasend.c``
     - Phase shifts in Rydberg. The new factor is wrong, see :ref:`correction_rydberg`.

Known faults which are not corrected
====================================

Corrections for these are being prepared. They get an entry above when they are included:

- ``csearch -s sa`` (simulated annealing) rarely finds the minimum. Use the simplex method.
- ``csearch``: atoms on a second rotation axis of the cell leave this axis during the search. The lines ``rft:`` and
  ``rfr:`` have no effect.

Others:

- **Phase shifts with jumps** of about π from one energy to the next: values between these energies are wrong.
  Look at the file and add or subtract π.
- ``crfac``: leading zeros are removed from the calculated curve, but not from the measured curve.
- ``crfac``: R1, R2 and Rb do not follow the definitions in the literature exactly. For example, R1 is divided by the
  sum of the differences from the mean value. Rp was compared with an independent program.
- A search for the angle of incidence stops if a beam disappears.
- Powell's method can stop too early in a narrow valley, see :ref:`algorithm-powell`.
- ``ftsmooth -m s`` averages values which are already smoothed.
- ``mkiv`` does not read the energy and the beam current from the header of an image.
- Above 19 keV the Bessel functions overflow. LEED does not use such energies.

Limits of this page
===================

- The faults were found by reviews and tests in December 2026. This is not a proof that no other fault is left.
- Intensities were compared with TensErLEED for Cu(111), Ag(100) at oblique incidence and Ir(100)-2×1-O, and with a
  small separate program for ten models with few atoms, with and without vibrations. They agree to 0.06 % and to
  0.0005 %. Close layers, large unit cells and other elements were not compared in this way.
- ``cleed_sym`` was compared with ``cleed_nsym`` for 14,000 random structures of all plane groups. The two programs share
  most of their code.
- The Pendry R factor was compared with a separate program for 452 pairs of curves.
- The sizes are measured for the examples which are named. Your structure can have larger or smaller changes.
- For the sizes on this page, the programs were built from the source of September 2014 (with a small correction,
  because it does not compile as it is), of January 2026 and of December 2026.

If you find a wrong result, please open an issue: https://github.com/Liam-Deacon/CLEED/issues

.. _#22: https://github.com/Liam-Deacon/CLEED/pull/22
.. _#31: https://github.com/Liam-Deacon/CLEED/pull/31
.. _#63: https://github.com/Liam-Deacon/CLEED/pull/63
.. _#72: https://github.com/Liam-Deacon/CLEED/pull/72
.. _#84: https://github.com/Liam-Deacon/CLEED/pull/84
.. _#87: https://github.com/Liam-Deacon/CLEED/pull/87
.. _#88: https://github.com/Liam-Deacon/CLEED/pull/88
.. _#89: https://github.com/Liam-Deacon/CLEED/pull/89
.. _#90: https://github.com/Liam-Deacon/CLEED/pull/90
.. _#93: https://github.com/Liam-Deacon/CLEED/pull/93
.. _#101: https://github.com/Liam-Deacon/CLEED/pull/101
.. _#102: https://github.com/Liam-Deacon/CLEED/pull/102
.. _#103: https://github.com/Liam-Deacon/CLEED/pull/103
.. _#104: https://github.com/Liam-Deacon/CLEED/pull/104
.. _#106: https://github.com/Liam-Deacon/CLEED/pull/106
.. _#107: https://github.com/Liam-Deacon/CLEED/pull/107
.. _#108: https://github.com/Liam-Deacon/CLEED/pull/108
