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

- **R factors** of :ref:`crfac` have changed for nearly all data. Do not compare old values with new ones.
- **Vibrations** which were fitted with ``dr1`` or ``dr3`` were too small, by a factor of about :math:`\sqrt{2}`.
- **Positions** of atoms are less sensitive. The only system measured so far is Cu on Ni(111)
  (``examples/models/nicu``): the height of Cu at the smallest R factor changed by 0.006 Å. This is one example and
  not a rule.
- With :ref:`cleed_sym`, some kinds of input gave the intensities of a wrong structure, see the table.

This page does not say that a published structure is wrong. That can only be known after a new calculation with the
same input.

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
     - nearly always
     - :ref:`correction_rfactor`
   * - Measured curves with two or more zeros at the beginning or at the end, or with a gap
     - always, R and the error bars, can be large
     - :ref:`correction_zeros`
   * - R1 or R2: ``-r r1``, ``-r r2``, ``rft: r1`` or ``rft: r2``
     - always, the numbers are not those of the literature
     - :ref:`correction_r1r2`
   * - ``dr1`` or ``dr3`` with a value above 0
     - always, often more than 10 %
     - :ref:`correction_displacements`
   * - ``dr1`` from the program ``debye``, or from the :file:`.par` or :file:`.pmin` file of a search with ``dmt``
     - always, the value is wrong
     - :ref:`correction_displacements`
   * - Atoms whose heights differ by 0.79 to 1.5 Å, for example (110) surfaces, oxides, or light atoms near the surface
     - often, up to more than 10 %
     - :ref:`correction_close_layers`
   * - Several atoms in one layer
     - 0.02 to 3 %, depends on ``ep:``
     - :ref:`correction_partial_waves`
   * - ``nd3``
     - always, no usable result
     - :ref:`correction_nd3`
   * - ``cleed_sym``, and ``a3:`` with a sideways part
     - can be large
     - :ref:`correction_stacking`
   * - ``cleed_sym``, and less than 0.79 Å in height between the last bulk atom and the next cell
     - crash, or wrong result
     - :ref:`correction_border`
   * - ``cleed_sym`` with ``sm:``, or with a symmetry which the structure does not have
     - often, can be large
     - :ref:`correction_mirror`
   * - ``cleed_sym`` or ``cleed --auto`` with ``it:`` different from 0
     - always, wrong result
     - :ref:`correction_oblique`
   * - Numbers like ``1.d-4`` or ``0,1``, also in phase shift files
     - always
     - :ref:`correction_numbers`
   * - ``IT:``, ``IP:``, ``LM:``, ``VE:``, ``EI:``, ``EF:``, ``ES:`` or ``EP:`` in capital letters, a tab in front of a
       keyword, or a wrong keyword
     - always, can be large
     - :ref:`correction_keywords`
   * - A phase shift file with energies in Rydberg (``Ry`` in its first line)
     - always
     - :ref:`correction_rydberg`
   * - A superstructure on a bulk with several atoms in one layer
     - some percent
     - :ref:`correction_beams`
   * - ``it:`` different from 0, or an oblique superstructure
     - missing beams, wrong intensities
     - :ref:`correction_beams`
   * - ``a1`` and ``a2`` nearly perpendicular, but not along x and y
     - names of the beams
     - :ref:`correction_names`
   * - ``ti=`` with blanks, a weight in front of a beam, or a minus at the start
     - always
     - :ref:`correction_lists`
   * - ``wt=0`` in the control file
     - if this curve has energies in common with the calculation, and you used :math:`RR` of ``crfac`` (the error bars
       are too small) or several angles of incidence (also the fit)
     - :ref:`correction_lists`
   * - Result files (:file:`*.res`) which were joined or changed by hand
     - if the list of beams is there twice, or a beam
     - :ref:`correction_lists`
   * - Phase shift files whose values jump by about π, in ``data/phase`` :file:`Pt_nrel.phs` and :file:`S_TiS2.phs`
     - at energies near a jump
     - :ref:`correction_jumps`
   * - Phase shift files with a line of more than 254 bytes, for example with many digits
     - results may change, and the effect can be large
     - :ref:`correction_long_lines`
   * - A read error while reading a phase shift file
     - the program could use a shortened table
     - :ref:`correction_phase_read_error`
   * - Phase shift files made with a program ``phsh`` which was built together with CLEED
     - with relativity, its default
     - :ref:`correction_phsh`
   * - Several angles of incidence (``sa: 2`` or more)
     - some options, or if a calculation failed
     - :ref:`correction_angles`
   * - Search of the angle of incidence with ``sa: 1``
     - if a measured beam does not exist with all angles
     - :ref:`correction_lost_beams`
   * - The structure in a :file:`.pmin` file
     - if it has a penalty
     - :ref:`correction_search`
   * - ``csearch -s powell``
     - versions from December 2025 on
     - :ref:`correction_search`
   * - ``csearch -s sa``
     - versions from December 2025 on, nearly all searches
     - :ref:`correction_search`
   * - ``csearch`` with ``sr: 4``, and atoms on the twofold axes of the cell
     - atoms at wrong places, except with ``sz: 1``
     - :ref:`correction_search_input`
   * - ``csearch`` with ``rft:`` or ``rfr:``
     - always, if they are not ``rp`` and 10
     - :ref:`correction_search_input`
   * - ``csearch`` with ``nd3``, or with another word than ``dr1``, ``dr3`` or ``dmt`` behind the position of an atom
     - always, these atoms did not vibrate
     - :ref:`correction_search_input`
   * - ``csearch`` without ``zr:``
     - always, there was no search
     - :ref:`correction_search_input`
   * - A search for the angle of incidence (``sa: 1``) without ``it:`` and ``ip:`` in the bulk file
     - always, the angles mean nothing
     - :ref:`correction_search_input`
   * - ``ftsmooth``
     - always, no usable result
     - :ref:`correction_tools`
   * - ``mkiv``
     - always, a few percent for single spots
     - :ref:`correction_tools`
   * - ``latt``, ``patt-gui``
     - some kinds of input
     - :ref:`correction_tools`
   * - Your own C program with the function ``matdiff`` or ``leed_inp_mat_lm``
     - matrices which are not square, incomplete lines
     - :ref:`correction_library`
   * - None of these, only intensities without vibrations or with ``dmt``
     - 0.5 to 2 %
     - :ref:`correction_small`

Wrong intensities
=================

If nothing else is said, the sizes are relative differences between the old and the corrected intensities:

.. math::

   \sqrt{\frac{\sum (I_\text{old} - I_\text{new})^2}{\sum I_\text{new}^2}}

The sums go over all energies and over all beams which are in both files. Strong beams count most, so a weak beam
can differ much more. The sizes also depend on the energy range. If an entry gives no other advice, calculate again.

``cleed_nsym`` of this repository gave no intensities before 23 December 2026, see
:ref:`correction_messages`. Its entries concern the older programs from which this repository was made.

.. _correction_displacements:

Vibrations with ``dr1`` and ``dr3``
-----------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``. The values which ``debye`` and ``csearch`` write.
   * - Input
     - ``dr1`` or ``dr3`` behind an atom, with a value above 0. Not ``dmt``: a second fault cancelled this one there.
   * - Effect
     - The mean square displacement was counted twice, so the beams were damped too strongly, more so at high
       energies. For the vibrations alone, an old calculation with ``dr1`` is one with :math:`\sqrt{2}` times this value.
       The small changes of the same pull request come on top.
   * - Size
     - 14 % for ``Ni111_2x2O`` (70 to 300 eV, up to 60 % for one beam). ``Ni111_Cu``: 11 % for 60 to 120 eV, 21 % up to
       498 eV. Three models which were also calculated with TensErLEED differed by 24 to 37 %, and by less than 0.06 %
       after the correction. This is the case with vibrations. The complete comparison, also without them, is in
       :ref:`corrections_limits`. In a scan of ``dr3`` for Cu on Ni(111), the smallest R factor was at 0.033 Å before and
       is at 0.043 Å now. The height of Cu changed by 0.001 Å.
   * - Since
     - 19 September 2000, from a note in the source, and in the version of 2014. The same notes say that the
       meaning of the input changed in that month. For older results, look at how the publication defines its values.
   * - In your files
     - ``dr1`` or ``dr3`` in :file:`*.bul`, :file:`*.inp`, :file:`*.par` or :file:`*.pmin`. ``csearch`` writes ``dr1``
       into the last two also if the input has ``dmt``.
   * - What to do
     - *Fitted displacements*: calculate and fit again. Start with :math:`\sqrt{2}` times the old values. They give
       nearly the old intensities (0.5 % and 1.3 % in two examples), so this fault alone hardly changes the positions.
       *Displacements from measurements or the literature*: do not change the values. The intensities change, so repeat
       the fit of the structure. See :ref:`displacements`.
   * - ``debye``
     - Calculate ``dr1`` again. The formula was wrong and ``-T`` was ignored: for Ni (440 K, 58.69 u) it printed 0.061 Å
       for each temperature, now 0.110 Å for 300 K and 0.075 Å for 100 K.
   * - ``dmt`` in a search
     - Do not use ``dr1`` from an old :file:`.par` or :file:`.pmin` file in the new programs: the intensities were 21 %
       wrong in a test. Write ``dmt`` again, or multiply the value by :math:`\sqrt{2}`.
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
     - Two layers of the bulk or of the overlayer with a distance between 0.79 Å and 1.5 Å, or an overlayer less than
       1.5 Å above the highest atom of the bulk file.
   * - Effect
     - The two layers were calculated separately and combined with plane waves (layer doubling). This is not accurate
       for small distances, and a smaller ``ep`` does not always help. Close atoms of one file are now in one composite
       layer.
   * - Size
     - Error of the old intensities for 50 to 300 eV, ``ep: 1.e-3`` and ``lm: 8``: 0.4 % for Ni(110), 1 % for Cu(110),
       3 % for Pt(110), 11 % for Re(10-10) with distances of 0.80 and 1.59 Å, and 3 % for oxygen 0.77 Å above Ni(100).
   * - Since
     - 2014 (``MIN_DIST`` in ``leed_def.h``). The printed manual says 1.1 Å. Before 28 March 2014 ``linpbullayer.c`` had
       its own value, which is not known for certain.
   * - In your files
     - The heights of the atoms in :file:`*.bul` and :file:`*.inp`.
   * - What to do
     - Calculate again, but the new program alone is not always enough. Two cases need other input files, see
       :ref:`close_layers`:

       1. The overlayer is close to the bulk. The program gives a warning.
       2. The bulk has no distance above 1.5 Å, for example (110) surfaces of fcc crystals. Copy some layers of the
          crystal to the overlayer file. With one layer the result is the same as before, and there is no warning for
          distances above 1.1 Å.
   * - Corrected
     - 24 December 2026, pull request `#108`_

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
     - Partial waves with a scattering factor below ``ep:`` were left out in these layers. ``ep:`` was meant for the
       lattice sums.
   * - Size
     - ``ep: 1.e-3``: 0.02 to 0.4 % for Si, Ni, Cu, Pt and Re(10-10), 3 % for a model with Re atoms at short distances.
       ``ep: 1.e-2``: 0.5 to 2 %, and 6 % for this model. All with ``lm: 8``.
   * - Since
     - Version of 2014. A note in the source for this part of the program is from 7 August 1995.
   * - In your files
     - ``ep:`` in :file:`*.bul`. The output of the program lists the layers and their atoms.
   * - What to do
     - Calculate again if you used ``ep: 1.e-2``, or strongly scattering atoms like Re.
   * - Corrected
     - 24 December 2026, pull request `#108`_

.. _correction_stacking:

``cleed_sym`` and bulk cells with a sideways shift
--------------------------------------------------

.. list-table::
   :widths: 18 82

   * - Input
     - ``a3:`` with a first or second number different from 0, for example a small cell of an fcc or diamond crystal. It
       makes no difference if this sideways part is a lattice vector of the surface (``a1``, ``a2`` and their sums).
   * - Effect
     - The program ignored the sideways shift. It calculated a crystal whose unit cells are exactly below each other.
   * - Size
     - Depends on how much the upper layers hide the bulk: 30 to 40 % for Si(111) with two Si atoms on top, where the
       (0,0) beam at 100 eV was 18 times too strong, and 5 to 8 % for ``Si111_Er_r1`` below five layers of a silicide.
   * - Since
     - 2014
   * - In your files
     - ``a3:`` in :file:`*.bul`. Only the result files of ``cleed_sym`` have a line ``#pn``.
   * - Corrected
     - 23 December 2026, pull request `#87`_

Both programs also reverse an ``a3`` which points out of the crystal. They changed only the sign of z, which gives the
mirrored stacking if ``a3`` has a sideways part. So this kind of input is concerned for ``cleed_nsym``, too. Since
`#87`_ the whole vector is reversed.

.. _correction_border:

``cleed_sym`` and a bulk layer across the border of the cell
------------------------------------------------------------

.. list-table::
   :widths: 18 82

   * - Input
     - A bulk with several layers, where the deepest atom is less than 0.79 Å above the highest atom of the next cell.
       For example Si(111) with six atoms if the border of the cell is inside of a double layer.
   * - Effect
     - These atoms belong to one layer. The distance to the next layer was wrong, and the program wrote outside of its
       memory. It often crashed, but sometimes it ended normally.
   * - Size
     - Differs from run to run. 5 of 20 runs for Si(111) ended normally, with intensities which were wrong by 46 to
       168 %. 3 of 20 runs for a Cu cell were wrong by 26 %. There was no difference for distances of 0.80 Å and more.
   * - Since
     - 2014
   * - In your files
     - The z of ``a3:`` and of the ``pb:`` lines in :file:`*.bul`.
   * - Corrected
     - 23 December 2026, pull request `#87`_

.. _correction_mirror:

``cleed_sym`` and mirror planes
-------------------------------

.. list-table::
   :widths: 18 82

   * - Input
     - ``sm:``, together with several atoms in one layer, a direction with few digits
       (``sm: 1.245 -0.7188``), or three mirror planes. A correct ``sr:`` alone is not concerned.
   * - Effect
     - The sum over equivalent beams was in the wrong place, and beams on a mirror plane were missing.
   * - Size
     - Ni(111)-p(2×2)-O with ``sm: 1.245 -0.7188``: 11 to 17 %, more than 60 % for one half order beam, and only 31 of
       35 beams in the file. With ``sm: 0. 1.`` 1 %, and up to 15 % for one beam.
   * - Since
     - 2014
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
     - ``it:`` different from 0
   * - Effect
     - The method of ``cleed_sym`` is only valid for normal incidence. It calculated without a message.
   * - Size
     - The result cannot be used: more than 150 % for Ni(111)-p(2×2)-O at 10 degrees, with 22 of 67 beams.
   * - Since
     - ``cleed_sym``: 2014. ``cleed --auto``: 7 January 2026 (`#72`_).
   * - What to do
     - Calculate again with ``cleed_nsym``. ``cleed_sym`` now stops with a message.
   * - Corrected
     - 24 December 2026, pull request `#93`_

.. _correction_nd3:

Anisotropic vibrations with ``nd3``
-----------------------------------

.. list-table::
   :widths: 18 82

   * - ``cleed_nsym``
     - The atoms were left out, with an error message in the output. If all atoms had ``nd3``, all intensities were 0.
       Behind this fault, a factor of 1/2 was missing and the directions were exchanged. If a layer also had atoms with
       another keyword for the vibrations, an atom could get the kind of vibration of another atom.
   * - ``cleed_sym``
     - ``nd3`` was ignored with a warning, so the atoms did not vibrate. This program cannot calculate ``nd3`` and now
       stops.
   * - Since
     - 2014
   * - What to do
     - Calculate again with ``cleed_nsym``.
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
       In phase shift files each number with an exponent, also ``1.2E-03``, and rows with missing numbers.
   * - Effect
     - The first part of the number was used, 1 for ``1.d-4`` and 0 for ``0,1``. A missing number kept an old value. A
       phase shift ``1.2E-03`` was read as two numbers, 1.2 and -3.
   * - Size
     - ``ep: 1.d-4``: 60 % for ``Ni111_Cu`` and 72 % for ``Ni111_2x2O``. Phase shifts of Cu which were written with
       exponents: more than 300 %. Short rows gave the right result in a test, but the program read numbers which were
       never set.
   * - Since
     - 2014
   * - In your files
     - A ``d`` or a comma in a number, in phase shift files also an ``e``. No file in the folder ``data/phase`` itself
       has such numbers.
   * - What to do
     - Calculate again. The programs now read exponents in phase shift files. In the other files they stop and show the
       line, see :ref:`file_format_conventions`.
   * - Corrected
     - Phase shift files: 23 December 2026 (`#87`_). Others: 24 December 2026 (`#101`_)

For the options of ``crfac`` see :ref:`correction_crfac_options`, for ``rm:`` in searches :ref:`correction_search_input`.

.. _correction_keywords:

Lines which the programs did not use
------------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``
   * - Input
     - 1. The keywords ``EI``, ``EF``, ``ES``, ``EP``, ``IT``, ``IP``, ``LM`` and ``VE`` in capital letters. ``Ei``
          and the other keywords were right.
       2. A tab in front of a keyword.
       3. Keywords with a typing error, for example ``pp:`` for ``po:``.
       4. ``ei``, ``ef``, ``es``, ``ep``, ``lm`` or ``ve`` in the file of ``-i``, if there is also a file of ``-b``.
   * - Effect
     - The line was not used: an atom was missing, or a parameter had its default value, for example normal incidence.
       For capital letters there was no message, except for ``LM`` ("l_max = 0"), and none for a line in the wrong file.
       For a tab and for some wrong keywords there was the warning "could not interpret line", which is also normal for
       lines of other programs.
   * - Size
     - ``Ni111_Cu`` with ``cleed_nsym``: 103 % for ``IT: 10`` (the result is the one for normal incidence), 29 % for
       ``VE: 0.25``, 27 % for ``LM: 5``, and 22 % for a bulk atom behind a tab.
   * - Since
     - 2014
   * - In your files
     - Capital letters, tabs and unknown words in front of the colon in :file:`*.bul` and :file:`*.inp`. The result file
       shows only the energies which were used (``#en``), not the angles.
   * - What to do
     - Start the same input again. Capital letters and tabs are read now, and there is a warning for the other lines
       ("unknown keyword" or "is not used"). If the result changes, use the new one.
   * - Corrected
     - 25 December 2026, pull request `#113`_. ``vi:`` and ``vr:`` in the overlayer file give a warning since `#116`_.

Three inputs are an error since `#113`_:

- A keyword of two letters in the last line, without a number and without a line end. It took the number of the line
  before.
- A keyword without a colon behind it, for example ``ef 78``. The LEED programs used such a line, but ``csearch``
  ignored it.
- A line with more than 255 characters, without blanks and comments at the end. It was read as two lines. This was also
  true for long comments: a word like ``ei:`` behind the 255th character could be used as a keyword. Now the whole
  comment is ignored.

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
   * - Corrected
     - 23 December 2026, pull request `#87`_

.. _correction_jumps:

Phase shifts which jump by π
----------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``
   * - Input
     - A phase shift file with values which jump by about π from one energy to the next, for example from -1.56 to 1.56.
       Many programs write values between -π/2 and π/2. In ``data/phase`` these are :file:`Pt_nrel.phs` with six jumps,
       :file:`S_TiS2.phs` with four, and :file:`H_H2O.phs` below 13.6 eV.
   * - Effect
     - Between the two energies of a jump, the programs used values from the whole range between them. A partial wave which
       hardly scatters became a strong one, and the other way round. The values at the energies of the table were correct.
   * - Size
     - For ``Ni111_Cu`` with the phase shifts of Ni and Cu written between -π/2 and π/2, single intensities changed by up to
       41 % of the maximum of the beam. The Pendry R factor was 0.263 instead of 0.248. The smallest one for all heights of
       Cu was 0.097 instead of 0.083, the height changed by less than 0.001 Å. The three examples in ``examples/models``
       have no jumps.
   * - Since
     - Version of 2014
   * - In your files
     - Look for a phase shift which changes its sign from about -1.5 to 1.5, or back. The corrected programs print a warning
       if there is a jump.
   * - What to do
     - If there is a jump in the range of your energies, calculate the intensities again. Repeat the search. If there is a
       warning about a rise, calculate the phase shifts with smaller energy steps there.
   * - Corrected
     - 29 December 2026, pull request `#133`_. A fall of more than 3π/4 is a jump, and a rise of more than 3π/4 if the phase
       shift falls around it.
       Otherwise a rise can be a resonance: then the values do not change, and there is a warning. See
       :ref:`phase_shift_file`. Files without a jump give the same numbers as before.

.. _correction_long_lines:

Long lines in phase shift files
-------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``
   * - Input
     - A phase shift file with a line of more than 254 bytes, for example 13 phase shifts with many digits. The files
       in ``data/phase`` have no such line.
   * - Effect
     - The programs read at most 255 bytes at a time, including any newline. They could read the rest as another line, take
       numbers of one line as energy or phase shifts of another one, or cut a number. A long line does not always change
       the result.
   * - Size
     - A table for nickel with 24 energies and l = 0 to 12, written once with 8 and once with 17 digits (lines of 145 and
       301 characters), ``cleed_nsym -b bulk -i overlayer -o result`` with ``lm: 12``, 74 to 150 eV: intensities differed
       by up to 99 % of the maximum of the beam. The program warned "200 phase shifts missing" and ended without an error.
       There can be no warning at all. With the same table, only the last line longer, and its last value cut from
       0.00000106 to 0, three energies changed by up to 0.002 % of the maximum of the beam, without a message.
   * - Since
     - Version of 2014
   * - In your files
     - Check every phase shift file actually referenced by the calculation, including files in other folders or with other
       names. For each file, run ``LC_ALL=C awk 'length > 254 {print FNR, length}' path/to/file`` to find lines longer
       than 254 bytes. In old output look for the warning "phase shifts missing in file". A read can be wrong without
       any warning.
   * - What to do
     - If a file has such a line, calculate the intensities again with the corrected programs. Repeat the search.
   * - Corrected
     - In versions with the correction of pull request `#154`_, lines up to 1,048,576 physical bytes including a newline
       are read in full, with both bytes of CRLF counted. Longer lines and NUL or Ctrl-Z bytes encountered while reading
       stop with an error naming the file. Valid shorter lines give the same numbers as before. Versions without this
       correction have the fault.

.. _correction_phase_read_error:

Read errors in phase shift files
--------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``cleed_sym``, ``cleed_nsym``
   * - Input
     - A phase shift file which cannot be read completely because of an I/O error.
   * - Effect
     - The program could treat the error as the end of the file, use the complete energies read so far and extrapolate
       beyond them. It could finish successfully with a warning about a shortened table instead of reporting the read error.
   * - Size
     - In a synthetic two-energy table with phase shifts 0.25 and 0.5 radians, an injected read error before the second
       energy left only the first. At 2 Hartree, the imaginary part of the scattering term was 0.061208719 rather than
       0.229848845, a difference of 0.168640126. The effect on calculated intensities depends on the input.
   * - Since
     - Version of 2014, whose reader also treated an I/O error as end of file.
   * - In your files
     - Check old output for a warning that the phase shift table ended early. Such a warning does not distinguish a read
       error from an incomplete file.
   * - What to do
     - If a read error may have occurred, check the file and storage, then calculate the intensities again and repeat the
       search. The corrected programs stop and name the file when a read error occurs.
   * - Corrected
     - In versions with the correction of pull request `#154`_, read errors stop the program with the file name. Versions
       without this correction have the fault.

.. _correction_phsh:

Phase shifts from the program ``phsh`` which CLEED built
--------------------------------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``phsh``, which CMake could build and install together with CLEED, from a download of phaseshifts 0.1.3-dev
   * - Input
     - Phase shift files made with this program with relativity, which is its default
   * - Effect
     - phaseshifts 0.1.2-dev to 0.1.9 give wrong phases with relativity, so the intensities calculated from them are
       wrong too.
   * - Size
     - Not measured here
   * - Since
     - 2014 (15 September) to 31 December 2026
   * - In your files
     - A program ``phsh`` in the ``bin`` folder of your CLEED installation, or in ``src`` of the build folder. The date of
       the file says when it was built. CMake built it only without ``-DWITH_PHASESHIFTS=OFF``, and only if it found a
       Fortran compiler, F2PY, Cython and the Python libraries.
   * - What to do
     - Delete ``phsh``, the library ``libphsh`` and the build folder. Install phaseshifts 1.0.1 or newer (see :ref:`phsh`),
       make the phase shift files again, calculate the intensities again and repeat the search. Do the same for phase
       shifts from a phaseshifts 0.1.9 or older which you installed yourself.
   * - Corrected
     - 31 December 2026. CLEED no longer downloads or builds phaseshifts. A build folder of an older version stops with
       a message: configure it once with ``-DWITH_PHASESHIFTS=OFF``.

.. _correction_beams:

Superstructures and missing beams
---------------------------------

These faults are in the version of 2014 and concern both LEED programs. They were corrected on
24 December 2026 (`#93`_).

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Input
     - Effect
   * - Superstructure on a bulk with several atoms in one layer (hcp crystals, compounds)
     - Wrong wave vector for the fractional order beams in the bulk layer, 3 % in the example. The list of beams is
       right.
   * - ``it:`` different from 0
     - Beams missing in the calculation and in the file (3 of 9 in one example), others listed which do not exist.
   * - Oblique lattice vectors or superstructures, for example ``m1: 1 6``, ``m2: 0 2``
     - Beams missing, in this example all of fractional order.
   * - Superstructure given by ``b1:`` and ``b2:`` with few digits
     - Fractional order beams inaccurate or missing.

Calculate again. The lines ``#bn`` and ``#bi`` of the result file (:ref:`result_file`) show missing beams, but the
intensities of the other beams can be wrong, too.

.. _correction_names:

Names of the beams
------------------

If ``a1`` and ``a2`` are perpendicular (or up to 0.06 degrees less) but not along x and y, the last digit in the file
decided whether a beam was called (h,k) or (k,-h). In a test 36 of 72 cells had other names than now. The intensities
are right, but ``crfac`` compared the wrong beams if the control file was written for the other names. This is in the
version of 2014 for both LEED programs, and was corrected on 24 December 2026 (`#102`_). Compare the list of beams in a
new result file with your control file.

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
     - 0.8 to 1.3 %, depends on the energies
   * - ``Ni111_2x2O`` without vibrations
     - 0.5 %
   * - Ni(100) with Cu, Si(111), without vibrations
     - 1.6 %, 2 %
   * - ``Ni111_Cu`` with ``dmt``
     - 1.4 %

Calculate again if weak beams matter.

Rare cases
----------

All entries are in the version of 2014, except the last one.

.. list-table::
   :header-rows: 1
   :widths: 38 47 15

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
   * - An unknown line ``le:`` behind ``ve:`` in the bulk file
     - Its number replaced the exponent of the imaginary part of the potential: 50 % for ``Ni111_Cu`` with ``ve: 0.5``
       and ``le: 1.25``. No example file has such a line.
     - `#110`_
   * - A matrix which is nearly singular
     - A pivot below 2e-16 was replaced by 1e-20. 30 calculations, also with very small vibrations, gave the same digits
       before and after the correction.
     - `#96`_
   * - A copy of Table 8.1 from the web page of the :doc:`manual <manual/part-2/ch08-input-files>`, made between
       10 January 2026 and the end of December 2026
     - The second bulk atom was at (0, -2.14, 0) instead of (0, 0, -2.14). The programs were right, but they calculated
       this other crystal without a message: 0.0066 instead of 0.0136 for the (0,0) beam at 32 eV. The table in the PDF
       was always right.
     - web page only, `#114`_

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
     - All, except for equal curves without smoothing and shift
   * - Effect
     - 1. The smoothing (option ``-v``, 4 eV by default) added wrong points to one half of the measured curve.
          Calculated curves with uneven energy steps were not smoothed.
       2. The common energy range was moved in the wrong direction for a shift different from 0. Extrapolated values
          were compared, and measured points were left out.
       3. With decimal steps in ``-s``, for example ``0,0.7,0.1``, the last shift or the last energy could be left out.
       4. R1 used negative values of the interpolated curve, so it could be above 0 for two equal curves.
   * - Size
     - See the next table. For Cu on Ni(111) the height at the smallest R factor changed by 0.005 Å. Two equal curves
       with a shift should have an R factor of 0. Pendry's R factor was 0.04 to 0.06 for curves of ``Ni111_Cu``, and R2
       was 0.29 for a test curve with sharp peaks.
   * - Since
     - Version of 2014. The last notes in the two source files are from August 1995.
   * - In your files
     - The range, the fourth number in the output of ``crfac``, is another one: 1565 eV before and 1525 eV
       now for ``Ni111_Cu``.
   * - What to do
     - Calculate the R factors again. Do not compare an old value with a new one. If you compare structures or publish
       an error bar, repeat the fit.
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
     - 0.399 at 3.5 eV, without the last curve
     - 0.355 at 4.5 eV

R1, R2 and Rb change by similar amounts.

.. _correction_zeros:

Zeros and gaps in measured curves
---------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``crfac``, ``caoi_rfac``, ``csearch``, the library ``cleed_core`` and the Python functions, for all types of R factors
   * - Input
     - 1. A measured curve which begins or ends with two or more intensities of exactly 0. This happens if all beams are in
          one table, or if a program writes 0 for energies which were not measured.
       2. A measured or calculated curve with a gap: a step of more than :math:`2 V_i` (8 eV by default) and of more than
          three times the usual step.
   * - Effect
     - Energies without a measurement were compared, and they counted in the range. The zeros were compared with the
       calculated curve, although the zeros before a calculated beam appears were always left out. In a gap the program
       compared a smooth curve which it had made up.
   * - Size
     - Curves of ``Ni111_Cu``, which have neither zeros nor gaps, were changed for this test:

       - With zeros from 50 eV to the first measured energy, Rp was 0.451 and is 0.248, as without the zeros. The range was
         1992 eV and is 1525 eV. The smallest Rp for all heights of Cu was 0.322 and is 0.083. Its error bar was ±0.028 Å
         and is ±0.013 Å. The height itself changed by 0.001 Å.
       - Without the points between 200 and 240 eV, Rp was 0.265 and is 0.246. With three gaps of 20 eV it was 0.277 and is
         0.245. The range was 1522.5 eV and is 1322.5 eV, so :math:`RR` was too small, 0.145 instead of 0.156. The height
         changed by 0.001 to 0.002 Å.
   * - Since
     - Version of 2014
   * - In your files
     - Look at the first and the last lines of the measured curves, and for missing energies. A curve without two zeros in a
       row at its ends and without gaps gives the same numbers as before. The corrected ``crfac`` prints a warning with the
       name of the file and the energies which it leaves out.
   * - What to do
     - Calculate the R factors and the error bars again. If the curves have many such energies, repeat the search.
   * - Corrected
     - 29 December 2026, pull request `#133`_. ``cleed errors`` refused curves with gaps for a few days before, now it accepts
       them. Rp of a curve
       with only zeros was 1. Now it is not used, with a warning. A single zero at an end is still compared, because it can be
       a real minimum. **Zeros which are real:** if a background was subtracted and negative values were set to 0, a weak beam
       can end with several zeros which were measured. They are left out now. To leave out zeros and gaps is a convention of
       CLEED. It was not compared with another program. Write a very small number instead of 0 if you
       want to compare them, see :ref:`crfac_range`.

.. _correction_r1r2:

Definitions of R1 and R2
------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``crfac`` and ``caoi_rfac`` with ``-r r1`` or ``-r r2``, ``csearch`` with ``rft: r1`` or ``rft: r2``, the library
       ``cleed_core`` and the Python functions with ``kind="r1"`` or ``kind="r2"``. Rp, Rs and Rb have not changed.
   * - Input
     - All
   * - Effect
     - The names are those of the literature, but the formulas were others. R1 was
       :math:`\sum |I_t - c I_e| / \sum |I_t - \langle I_t \rangle|`, so it was divided by the contrast of the calculated
       curve, which is another number for each model. R2 was the square root of
       :math:`\sum (I_t - c I_e)^2 / \sum (I_t - \langle I_t \rangle)^2` with
       :math:`c = \sqrt{\sum I_t^2 / \sum I_e^2}`. Now both are those of Van Hove et al., Surf. Sci. Rep. 19 (1993) 191,
       page 219, see :ref:`crfac_types`. The sums over the points were replaced by integrals over the energy. A calculated
       curve without structure was left out. Now it counts.
   * - Size
     - See the next table. For 45 heights of Cu on Ni(111), the smallest R1 is at 6.136 Å instead of 6.133 Å, and the
       smallest R2 at 6.137 Å instead of 6.134 Å. The smallest Rp is at 6.141 Å.
   * - Since
     - Version of 2014. The notes in the source say 26 October 1992, and 1 March 1993 for the factor :math:`c` of R2.
   * - What to do
     - A published R1 or R2 of CLEED is not the R1 or R2 of other programs. It cannot be converted without the curves.
       Calculate the values again. Repeat a comparison of models or a fit with R1 or R2.
   * - Corrected
     - 29 December 2026, pull request `#133`_

R1, R2 and the energy shift with the same calculated curves:

.. list-table::
   :header-rows: 1
   :widths: 20 20 20 20 20

   * - Example
     - R1 before
     - R1 now
     - R2 before
     - R2 now
   * - ``Ni111_Cu``
     - 0.376 at -6.5 eV
     - 0.276 at -6.5 eV
     - 0.399 at -5.5 eV
     - 0.078 at -5.5 eV
   * - ``Ni111_2x2O``
     - 0.875 at 5 eV
     - 0.673 at 3.5 eV
     - 0.954 at 4 eV
     - 0.828 at 5 eV
   * - ``r7hcp``
     - 0.853 at 5 eV
     - 0.427 at 4 eV
     - 0.691 at 3.5 eV
     - 0.170 at 3 eV

.. _correction_lists:

Beams and curves which were left out
------------------------------------

All entries are in the version of 2014.

.. list-table::
   :header-rows: 1
   :widths: 40 45 15

   * - Input
     - Effect
     - Corrected
   * - ``ti=`` with blanks, ``ti=(1,0) + (0,1)``
     - Everything behind the first blank was ignored.
     - `#101`_
   * - ``ti=`` with a weight in front of a beam, ``ti=0.2*(1,0)``, or with a minus at the start, ``ti=-(1,0)``
     - Weight and minus were ignored. A weight behind the beam, ``(1,0)*0.2``, and a minus between two beams were right.
     - `#101`_
   * - The same beam twice in ``ti=``
     - Only the last weight counted.
     - `#101`_
   * - Control file without an empty line at the end
     - The last curve was ignored. The range in the output is too small then.
     - `#87`_
   * - Control file with many curves
     - The list of curves was one element too short, and other numbers in the memory were overwritten. On one computer,
       the last calculated energy was lost for 4 and more curves (``Ni111_Cu``: 0.3049 instead of 0.3047).
     - `#87`_
   * - Result file with only 1 or 2 beams
     - The lines were cut, and the rest was read as another energy: wrong R factor or crash.
     - `#87`_
   * - Result files from other programs, with more than 15 characters for a number
     - The exponents were lost.
     - `#87`_
   * - A curve which is 0 or nearly constant
     - An error code entered the average. R1, R2 and Rb could be ``inf``, and a value above 100 was printed as 100.
     - `#84`_, `#89`_
   * - Superstructures with beams which are closer than 0.02
     - The first beam within 0.02 was used instead of the nearest.
     - `#93`_
   * - Measured or calculated curve with the same energy twice, for example two sweeps in one file
     - Until `#89`_, such a curve was not smoothed if its first two energies were equal (message "e_step is too small").
       For ``Ni111_Cu`` with each first point twice, the R factor was 0.299 at -5.5 eV instead of 0.304 at -7 eV. With a
       second sweep of 1.2 times the intensity it was 0.72. Since `#89`_ such points only had a wrong weight in the
       smoothing and in the interpolation: 0.250 instead of 0.248. Now there is a warning, and the average of such points
       counts.
     - `#116`_
   * - ``wt=0``, a curve which should not be used
     - The R factor and the shift of ``crfac`` were right. But the energy range which this curve has in common with
       the calculation was counted, so the range in the output was too large, and :math:`RR` and each error bar from it were
       too small. ``Ni111_Cu`` with only the first curve, and ``wt=0`` for the other four: :math:`RR` was 0.145 (1525 eV),
       and is 0.337 (282 eV).

       **One angle of incidence:** the fit does not change. Calculate :math:`RR` again for the best structure, which is in
       the :file:`.rmin` file (:file:`.res` is only the last one which was tried), for example
       ``crfac -t name.rmin -c name.ctr -r rp -s -10,10,0.25``. Take the R factor and the range of the shift of your search,
       ``csearch`` uses steps of 0.25 eV. Then calculate the error bars again.

       **Several angles** (``sa: 2`` or more): the R factor of each angle is weighted with its range, so the total R
       factor was wrong, and another structure could be the best one. Repeat the search.
     - `#127`_
   * - Result file which was joined by hand from several calculations, with the number of all energies in the line
       ``#en``
     - Only the first list of beams was used, also for the energies of the other calculations. If these had their beams
       in another order, the R factor was wrong: Rp was 0.10 instead of 0.82 in a test. Files which were only joined with
       ``cat`` were an error, because ``#en`` was the number of the first part.
     - `#125`_
   * - Result file which was changed by hand, with a second line ``#bn`` between the beams, with a beam twice, or with a
       line ``#bi`` without indices
     - Another beam was lost, or only one of the two curves was used. In a test with a second ``#bn``, Rp was 1.92 instead
       of 0.76.
     - `#125`_

A negative weight was accepted, and the R factor had no meaning then. It is an error now.

If your control file or your result file has one of these forms, calculate the R factors again. See :ref:`control_file`.
The programs of CLEED do not write result files like in the last two entries, also not for several angles of incidence.
Now such files are an error, which names the line.

.. _correction_crfac_options:

Options of ``crfac``
--------------------

These faults are in the version of 2014 and were corrected on 24 December 2026 (`#112`_). Look at your command lines.

- ``-v 5,5`` was read as 5, ``-v 5.d-1`` too, and ``-s -8:8`` as the single shift -8 eV. The rest was ignored without a
  message, now this is an error. For ``Ni111_Cu``, Rp is 0.222 with ``-v 5`` and 0.212 with ``-v 5.5``. It is 0.284 at
  -8 eV and 0.248 at the best shift. The third number in the output is the shift.
- ``-a all`` did not print the R factor of each group ``id=``, and ``-o`` wrote no file. The average on the screen was
  right.
- With ``-v`` below 0.2 eV, measured curves were not sorted. If the energies in the file do not always increase, for
  example after a second sweep, the R factor was wrong: 1.657 instead of 1.461 in a test.

``-w`` could write over a measured curve, until 25 December 2026 (`#116`_): ``-w iv`` makes the files :file:`iv.01e`,
:file:`iv.01t`, :file:`iv.02e` and so on. If one of your measured files has such a name, look at its first lines. The
comments "expt. data" and "rel. energy range" mean that it is now the smoothed curve of a comparison.

.. _correction_angles:

Several angles of incidence
---------------------------

``caoi_leed`` and ``caoi_rfac`` are started by ``csearch`` if the bulk file has ``sa:`` with two or more angles. The
version of 2014 has these faults (its files are from March 2008). They were corrected on 24 December 2026 (`#103`_).

- If a program or a file was missing, or if one calculation failed, they still printed an R factor. It came from old
  files or from numbers which were never set. Compare the last R factor in the :file:`.log` file with a new run of
  ``caoi_rfac``.
- Angles were rounded to 0.01 degrees.
- ``-t`` of ``caoi_rfac`` was ignored: it always read the result files with the name of the control file.
- ``-s`` of ``caoi_rfac`` with one number still used the range and the step of the default values.
- With ``wt=0`` in the control file the angles had wrong weights in the total R factor, see :ref:`correction_lists`. This
  was corrected on 28 December 2026.

.. _correction_lost_beams:

Beams which disappear in a search of the angle
----------------------------------------------

.. list-table::
   :widths: 18 82

   * - Programs
     - ``csearch``
   * - Input
     - ``sa: 1`` in the :file:`.inp` file, and a measured beam which only exists with some of the angles. These are the
       beams which emerge near the end of the energy range.
   * - Effect
     - 1. If the beam was not in the list of the LEED program with an angle, ``crfac`` stopped, and so the whole search
          stopped.
       2. If the beam was in the list, but its intensities were all 0, it was left out with a warning. The R factor was the
          one of the other beams. So an angle could be the best one because a beam was missing.
   * - Size
     - A search with calculated curves of Cu on Ni(111) instead of measured ones, for 12° and with a start at 7°, stopped at
       the fifth structure. Now it finds 12°. In a scan of the angle with a height of Cu which is wrong by 0.29 Å, the best
       angle was 24°, where two of the six beams are missing. Now it is 10°, the correct one. With the correct height the
       best angle was correct before, too.
   * - Since
     - The stop: 23 December 2026 (`#87`_). Before that, ``crfac`` did not refuse beams which are not in the list. The
       second fault: version of 2014. For that version this was only read in the source, not tested.
   * - In your files
     - Look for warnings ``curve is ignored`` or ``No overlap`` in the output of ``csearch``. Calculate the best structure
       with ``crfac -l``. If the output ends with ``with lost beams:``, a measured beam is missing, or a part of it.
   * - What to do
     - If a beam is missing in the best structure, or a large part of it, repeat the search.
   * - Corrected
     - 29 December 2026, pull request `#133`_. The search goes on. Each missing beam adds 10 to the R factor, and a part of 10 if the beam does not
       exist at a part of the measured energies, see :ref:`crfac_lost`. Searches without ``sa: 1`` are not concerned.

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
       ``rg`` is above 0, use the line with the smallest ``rt`` of those with ``rf`` and with ``rg`` up to 1.
     - 2014 to 24 December 2026, `#101`_
   * - Any search
     - The three files of the best structure were not written under their names. Use the :file:`.log` file.
     - Only sources from 30 April 2014 to 17 December 2025, `#30`_ (with the GNU Scientific Library: `#31`_, one day
       later)
   * - ``-v``
     - A continued search could lose the best structure of the first one. Compare the :file:`.log` files.
     - 2014 to 24 December 2026, `#101`_
   * - Any search
     - The search went on if the R factor was not a number (``nan`` in the :file:`.log` file).
     - 2014 to 24 December 2026, `#101`_
   * - ``-s powell``
     - A minimum closer to the start than one step was missed, and the last structure was not always the best one. The
       first step was always 1 Å, whatever ``-d`` said. Search again.
     - 17 December 2025 (`#31`_) to 24 December 2026, `#104`_. The method of 2014 was another one.
   * - Another LEED program in ``CSEARCH_LEED``
     - If this program ended without an error and without new curves, the new structure got the R factor of the one before.
       The programs ``cleed_nsym`` and ``cleed_sym`` end with an error in this case. Look into the :file:`.log` file for the
       same R factor in lines with different parameters.
     - 2014 to 25 December 2026, `#118`_
   * - ``-s sa`` (simulated annealing)
     - The search nearly never found a minimum. The simplex was only reflected and never became smaller, and the
       temperature started at 3.5, which is far too high for R factors below 1. In 19 of 20 searches with 150 structures
       the best one was one of the first four, which are only the start and the first step of each parameter. The minimum
       was found in 1 of 20 searches, now in 9 of 20, with the simplex method in 14 of 20 (Cu on Ni(111), three heights).
       The structure in :file:`.pmin` has the R factor of the :file:`.log` file, but it is nearly never a minimum. Search
       again from it with the simplex method. See :ref:`algorithm-sa` before you use the new annealing.
     - 17 December 2025 (`#31`_) to 25 December 2026, `#115`_. The method of 2014 was another one and was not tested. It
       also started at 3.5.
   * - ``it:`` and ``ip:`` with more than two decimals
     - ``csearch`` rounded the angles of the LEED calculation to 0.01 degrees.
     - 2014 to 25 December 2026, `#113`_
   * - A tab before ``it:`` or ``ip:`` in the :file:`.bul` file
     - The LEED program ignored this line, so the angle was 0 for all structures. Without ``it:`` this is normal
       incidence.
     - 2014 to 25 December 2026, `#113`_
   * - ``--max-evals`` with ``powell`` or ``sa``
     - Had no effect, so the search was longer than wanted.
     - 9 January to 24 December 2026, `#104`_
   * - ``--max-evals`` with the simplex method, or 2000 structures without this option
     - The search was not finished, but the :file:`.log` file did not say so. The message was "simplex minimiser failed",
       with the exit status 0. The first simplex was not counted, so there were more calculations than allowed: 6 with
       ``--max-evals 1`` and three parameters. The best structure so far was right. Continue the search with ``-v``.
     - 9 January (`#65`_) to 24 December 2026, `#112`_
   * - ``rm:`` with an oblique superstructure cell, or with radii which are larger than half of a lattice vector
     - Some images of an atom in other cells were not compared, so the penalty ``rg`` was too small. In a test with the
       vectors (4, 0) and (8, 4) it was 0.93 or 1.03, for the same structure written in two ways. Look at the distances
       between the atoms in :file:`.pmin`, also between different cells.
     - 2014 to 25 December 2026, `#116`_
   * - The energy shift ``sh`` in the :file:`.log` file
     - It had one decimal, but the step is 0.25 eV: 0.25 was written as 0.2, and 4.75 as 4.8. If you have corrected
       ``vr:`` with this number, take the third number of :file:`.dum` or of ``crfac``.
     - 2014 to 25 December 2026, `#116`_
   * - ``--max-iters`` with ``sa``
     - The structures were not divided equally among the temperatures. With ``--max-iters 1`` and three or more parameters
       the search ended before the last temperatures, with 30 parameters before the first one. The structure in
       :file:`.pmin` was the best one so far.
     - 25 December 2026 (`#115`_, `#116`_)
   * - Geometries outside of the limits (``zr:``, ``rm:``) during the search
     - The result at the end of the :file:`.log` file could be a geometry with a penalty ``rg`` above 1. Most of them were
       not calculated, and their value is only an estimate. There was no message. Use the best structure as described in the
       first line of this table. Now the last line gives the sum of R factor and penalty of the structure in :file:`.pmin`,
       and all methods but the simplex method, which prints its last vertices, also print its parameters. If no geometry
       inside the limits was found, the last line says so.
     - 2014 to 25 December 2026, `#116`_ (``sa``: `#115`_)
   * - Python package: another search from ``result.surface`` and ``result.bulk``, with ``it:`` or ``ip:`` in the
       :file:`.inp` file
     - ``result.surface`` still had the angles of the start. ``csearch`` prefers them to the angles in the bulk file, so
       the next search did not start with the best angles, without a message.
     - 24 to 25 December 2026 (`#61`_, `#68`_)

.. _correction_search_input:

Lines of the search file
------------------------

``csearch`` read these lines of the :file:`.inp` file, but did something else than they say, or nothing. All entries are
in the version of 2014. If nothing else is said, they were corrected on 24 December 2026 (`#112`_).

.. list-table::
   :header-rows: 1
   :widths: 24 40 36

   * - Input
     - Effect
     - How to recognise it, and what to do
   * - ``sr: 4``, and atoms on the twofold axes between the fourfold axes. Not with ``sz: 1``.
     - Two such atoms are equivalent. The first one stayed on its axis, but the second one followed parameters of other
       atoms. So the structure lost its symmetry. In a test with atoms at (2, 0) and (0, 2) in a cell of 4 Å, the second
       one ended at (0.88, 2.18).
     - Look at "Atoms in search" at the start of the :file:`.log` file. Find an atom *n* with ``nref: 0``. If another atom
       with ``ref:`` *n* has numbers different from 0 behind ``x_par`` or ``y_par``, repeat the search. Nearly all its
       structures are wrong, not only the best one.
   * - ``sr:`` with an axis which the lattice does not have, for example ``sr: 4`` in a cell of 4 × 6 Å
     - Accepted if the atoms in the file alone had this axis. They were only moved in this symmetry, and atoms on the axis
       only along z. The surface does not have this symmetry, so the search had too few parameters.
     - Compare the superstructure vectors with ``sr:``. Correct one of them and search again.
   * - Lattice vectors in the :file:`.inp` file which are not those of the :file:`.bul` file
     - The LEED program only reads the :file:`.bul` file. So the symmetry and the distances were checked for another
       lattice than the one of the curves. There is a warning since `#116`_ (25 December 2026).
     - Compare ``a1``, ``a2``, ``m1``, ``m2``, ``b1`` and ``b2`` of both files. Search again if the lattices are different.
   * - ``sr:``, and the same atom twice in the file
     - The copy could count as an equivalent atom which was missing. Then the structure did not have the symmetry of
       ``sr:``.
     - Look for two ``po:`` lines with the same name and the same place, also in the next cell. Remove one, add the
       missing atom, and search again.
   * - ``rft:`` (type of the R factor) and ``rfr:`` (range of the shifts)
     - Not used. Each search used the Pendry R factor and shifts from -10 to 10 eV. For ``Ni111_Cu`` the height of Cu is
       6.157 Å with ``rp``, 6.158 Å with ``r1``, and 6.154 to 6.155 Å with ``r2``, ``rb`` and ``rs`` (with the old
       definitions of R1 and R2, see :ref:`correction_r1r2`).
     - ``rft:`` or ``rfr:`` in :file:`*.inp`. The text behind the numbers in the :file:`.dum` file names the type which was
       used (``Rp``). The numbers ``rf`` in the :file:`.log` file are Pendry R factors. Search again if you need the other
       type or range.
   * - ``nd3`` behind the position of an atom (``po:``), or an unknown word, for example ``DR1 0.05``
     - The atom did not vibrate in any calculation of the search. There was only the warning "Could not interpret input", and
       the search went on with ``dr1 0``. All versions until 28 December 2026 (pull request `#130`_). For Cu on
       Ni(111) with ``nd3 0.03 0.03 0.06``, R of the start structure is 0.292 with these vibrations and was 0.245 without.
     - ``dr1 0.000000`` behind this atom in the :file:`.par` or :file:`.pmin` file. Search again. ``csearch`` now gives
       ``nd3`` to the LEED program without a change. An unknown word is an error.
   * - No ``zr:``, or a start far outside of ``zr:`` or ``rm:``
     - No search. The penalty was infinite or very large, and such structures are not calculated. The exit status was 0, and
       :file:`.pmin` contains the start or another structure without meaning.
     - ``rg:inf`` in the :file:`.log` file, or ``**rfmax:`` in all lines except the first two. Correct ``zr:`` and ``rm:``
       and search again. The program now ends with an error if it has calculated no structure with ``rg`` up to 1.
   * - ``zr:`` with 0 as one of the limits
     - Each atom outside of this limit gave an infinite penalty, also at 0.001 Å. Such structures were not calculated, and
       the search could turn back too early.
     - ``rg:inf`` in the :file:`.log` file. The other structures are right, but search again if the best one is near to
       this limit.
   * - ``sa: 1``, or ``it:`` and ``ip:`` in the :file:`.inp` file, without ``it:`` and ``ip:`` in the bulk file
     - All structures were calculated for normal incidence. The angles in the results mean nothing.
     - No line ``it:`` in :file:`*.bul`. In the :file:`.log` file, ``rf`` is the same for different ``theta`` and ``phi``.
       Add the lines to the bulk file and search again.
   * - ``sa: 1`` with a start near 90 degrees
     - Trial angles above 90 degrees were calculated.
     - ``it:`` in :file:`.bmin`. If it is 90 or more, the result means nothing.
   * - ``spp:`` without ``spn:`` in front of it
     - A warning only. The parameters came from ``sr:`` and ``sz:``.
     - Count the numbers behind ``par:`` in the :file:`.log` file. Add ``spn:`` and search again.
   * - ``spp:`` with an atom which does not exist (the first atom is 0)
     - The program wrote outside of its memory. It crashed, or one parameter had no effect.
     - Compare the numbers in ``spp:`` with the list of atoms in the :file:`.log` file.
   * - ``rm: O 1,9`` with a decimal comma. Missing or incomplete numbers in ``zr:``, ``sz:``, ``sa:``, ``spn:``, ``spp:``
     - ``1,9`` was read as 1 Å, so atoms could come closer than wanted. A missing number kept an old value.
     - ``r_min`` in the list of atoms in the :file:`.log` file. If two atoms of :file:`.pmin` are too close, search again.
   * - ``rm:``, and atoms which are written more than one cell away from each other, or superstructure vectors with a very
       small angle between them
     - The penalty did not include such pairs. In a test, two atoms with 0.3 Å between them had no penalty.
     - Calculate the distances in :file:`.pmin`, also to the images in other cells. If they are too small, search again.
   * - No ``m1:`` and ``m2:`` in both files
     - The penalty of ``rm:`` did not include the atoms of the next cells. In a test two atoms ended 1.2 Å from each other
       instead of 2.8 Å. The LEED program used the (1×1) cell, so the intensities were right.
     - Calculate the distances in :file:`.pmin`, also to the next cells. If they are too small, search again.
   * - Options which do not exist, for example ``-bother.bul``
     - Ignored. The bulk file always has the name of the :file:`.inp` file, but the help text named ``-b`` and ``-c``.
       A wrong option which begins with ``-d``, ``-i``, ``-s`` or ``-v`` was taken for this one.
     - Look at your command lines.

The template :file:`data/templates/new.inp` had the range of z in a line ``sz: 1.00 9.00`` instead of ``zr: 1.00 9.00``.
So there was no range, and only z was a parameter. The template :file:`new.bul` had no ``m1:`` and ``m2:``. If you began
with these files, check these lines.

.. _correction_tools:

Evaluation of images, and other programs
========================================

All entries are in the version of 2014. Sizes which are not in the table were not measured.

.. list-table::
   :header-rows: 1
   :widths: 14 71 15

   * - Program
     - Fault
     - Corrected
   * - :ref:`ftsmooth`
     - The program lost its data. For normal input it wrote energies or 0 instead of the intensities, with the exit
       status 0. This can depend on the computer. In addition, ``-y``, ``-d``, ``-r``, ``-i`` and ``-o`` did something
       else than described or nothing, and ``-m s`` wrote the first point twice. Smooth your curves again.
     - `#87`_
   * -
     - The last step of ``-m s``, an average over five points, used values which were already averaged. So a peak was not
       symmetric any more. The curves of ``Ni111_Cu`` changed by up to 0.8 % of their maximum. With these curves the
       smallest Rp for all heights of Cu changed from 0.0899 to 0.0887, the height by less than 0.001 Å. The fault is in
       the version of 2014 too, but only programs since 23 December 2026 gave usable results. Smooth your curves again if
       you need them exactly.
     - `#133`_
   * - :ref:`mkiv`
     - The energy of the reference image was read as 0 eV. The beam current of ``-b`` was ignored.
     - `#87`_
   * -
     - Background subtraction (``BACKGROUND`` 2, the default) with ``VERH`` above 1 used only four parts of the ring
       around the spot. For 13,140 calculated spots and ``VERH`` 1.5 the intensities were 2.5 % too low on average,
       single spots between 19 % too low and 8 % too high.
     - `#107`_
   * -
     - The areas were centred on whole pixels. The mean error of calculated spots was 4.9 % and
       is 2.6 % now, the largest one was 50 % and is 26 %.
     - `#107`_
   * -
     - Without a beam current (``-b`` or ``SMOOTH``) the intensities were divided by 100 without a message. ``-P`` and
       the line behind the list of ``NDESIRE`` had no effect. A mask with the name :file:`ima.byte` was replaced by
       another image, so the next run was wrong. Evaluate images again if you used the background subtraction or such a
       mask.
     - `#107`_
   * - :ref:`latt`
     - Tilted surfaces: the atoms of the cell were rotated, but not the lattice. Cells of surfaces like fcc(411) were
       not primitive and left out atoms.
     - `#87`_
   * -
     - ``-i <file>`` was ignored if ``-t`` came behind it. A line like ``pb: O 0 0,5 1`` was dropped, so an atom was
       missing. The order of the atoms in the file could change the top layer of the surface.
     - `#107`_
   * - :ref:`debye`
     - Wrong formula, and ``-T`` was ignored, see :ref:`correction_displacements`. ``--kg`` skipped the option behind
       it, or crashed.
     - `#93`_
   * - ``patt-gui``
     - Domains missing for large cells, some labels with the wrong sign.
     - `#63`_

.. _correction_library:

Functions of the library
========================

These are functions of the library, no program of CLEED uses them. The entries are only for your own programs in C.

.. list-table::
   :header-rows: 1
   :widths: 18 60 22

   * - Function
     - Fault
     - Since, corrected
   * - ``matdiff``
     - If your own program compares matrices which are not square with it: it compared only cols x cols elements. With more
       rows than columns, a difference in the other elements was not seen: two real matrices with 3 rows and 2 columns
       gave 0, although one element was different by 7. With more columns than rows it also read numbers behind the end
       of the matrices. Square matrices were right.
     - 2014 (15 September) to 28 December 2026, pull request `#125`_
   * - ``leed_inp_mat_lm``
     - In a file with the matrix of an atom, a line with too few numbers got the missing ones from the line before. Now
       such a line is an error.
     - 2014 (15 September) to 28 December 2026, pull request `#125`_

.. _correction_messages:

Faults which could not give a wrong result
==========================================

These ended with a message, a crash or an empty file. They are listed here to explain old notes and failed runs.

.. list-table::
   :header-rows: 1
   :widths: 24 61 15

   * - Program
     - Fault
     - Corrected
   * - ``cleed_nsym``
     - No intensities: the file has a list of beams but no numbers, and the exit status is 0. This concerns all versions
       of this repository before 23 December 2026.
     - `#87`_
   * - ``cleed_sym``, ``cleed_nsym``
     - Crash for some lengths of comments, for some short rows of phase shifts and without an overlayer. "Singular
       matrix" for small vibrations with many angular momenta.
     - `#87`_, `#93`_
   * - ``cleed_sym``
     - Crash of versions which were built with OpenCL (the default in January 2026) on macOS.
     - `#87`_
   * - ``cleed_sym``
     - Every file written with ``-w`` crashed the program with ``-r``. Some correct symmetries were refused. ``sr: 6``
       had no effect, so the calculation was only slower.
     - `#88`_, `#93`_
   * - ``latt``
     - Crash or wrong memory with an input file (basis atoms), nothing written with ``-o``.
     - `#22`_, `#87`_
   * - ``csearch``
     - Writing outside of an array for the types of the atoms.
     - `#31`_
   * - ``csearch``
     - "Number of atoms does not match with symmetry" for each ``sr: 6`` with an atom outside of the axis, for about
       half of the structures with ``sr: 3`` and only two decimals, and for some superstructure vectors with a very small
       angle between them. Now each atom may be 0.03 Å away from the place where a rotation puts another one. Two
       decimals are still not enough for most superstructures, see :ref:`inp_accuracy`.
     - `#112`_
   * - ``csearch``
     - Crash for names with 256 characters or more in ``po:``. ``ip: 1e20`` did not end.
     - `#112`_
   * - ``csearch``
     - "Number of atoms does not match with symmetry" for ``sr: 3`` or ``sr: 6`` with an atom which is written many cells
       away from the others. Between `#112`_ and `#116`_ a comment behind ``!`` in ``spp:`` was an error too.
     - `#116`_
   * - ``csearch -v`` with an empty vertex file
     - The program read memory without a value. In our test it stopped with "invalid header". Now the message says that
       the file is empty.
     - `#115`_
   * - ``csearch`` built with ``CMAKE_BUILD_TYPE=MinSizeRel`` (GCC, Clang)
     - ``-d nan`` was not refused, because this build type removes the checks for numbers.
     - `#115`_
   * - ``cleed_sym``, ``cleed_nsym``
     - Unknown options and ``cleed_sym -e`` were ignored. An old file behind ``-o`` or ``-w`` was emptied also if another
       option was wrong, and ``cleed_sym -w m -r m`` with the same name deleted the matrices.
     - `#112`_
   * - ``crfac``
     - A step of 0 in ``-s`` did not end.
     - `#89`_
   * - ``crfac``
     - Crash of ``-w`` if the files could not be written, for example into a folder which does not exist. On a
       full disk, ``-w`` ended without an error, and the files were empty or not complete.
     - `#116`_
   * - ``csearch``
     - On a full disk, :file:`.pmin`, :file:`.bmin` or :file:`.rmin` could be empty or not complete, without an error.
     - `#116`_
   * - ``csearch -v``
     - A vertex file with many parameters could not be read, also if ``csearch`` had written it. A line could only have
       255 characters, which is enough for about 17 parameters.
     - `#118`_
   * - C functions
     - ``matcol``, ``matrow``, ``matscal`` and ``leed_ld_potstep`` were wrong for some arguments. The programs do not
       use them in this way.
     - `#106`_
   * - All programs
     - Most of them crashed if there was not enough memory. In our test, which lets each request for memory fail once,
       ``cleed_nsym``, ``cleed_sym``, ``latt`` and ``ftsmooth`` also went on in 9 of 225 cases and ended without an
       error. Now each program ends with a message.
     - `#125`_
   * - ``csearch``
     - Crash if :file:`.par`, :file:`.bsr` or :file:`.log` could not be written. On a full disk these files could be
       incomplete without a message. In our test the search then stopped, because the LEED program refuses a file
       without atoms. We did not test a file of more than 4 kB, which can end in the middle of the atoms.
     - `#125`_
   * - ``csearch``
     - If a part of the :file:`.log` file or of the :file:`.ver` file was missing, for example because the disk was full,
       the search ended without an error. :file:`.pmin`, :file:`.bmin` and :file:`.rmin` were right. Now the last line is
       an error with the name of the file, and the exit status is 1.
     - `#125`_
   * - ``crfac``
     - A curve name such as ``$(command)`` in a control file was given to the shell, which ran the command. Do not use
       control files of other people with older versions. Now a compressed curve (``.Z``) with such a character in its name
       is an error, see :ref:`control_file`.
     - `#125`_
   * - ``ftsmooth``, ``debye``
     - The output could be incomplete on a full disk, without an error.
     - `#125`_
   * - ``cleed_sym``, ``cleed_nsym``
     - "Singular matrix or allocation error" for vibrations which are too large for the Bessel functions, for example more
       than 4 Å at 500 eV. This happens if ``dr1`` is not in Å. This page said that the limit is an energy of 19 keV,
       but that is only so for a vibration of 0.65 Å. With 0.1 Å it is above 700 keV. Now the message gives the vibration
       and the limit.
     - `#133`_
   * - C functions
     - ``basis_get_normal`` read outside of the unit cell. No program uses it.
     - `#125`_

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
   * - ``#vn cleed_sym - version 1.1 (0.1.0 - )``
     - ``cleed_sym`` since `#112`_ (24 December 2026)
   * - ``#rv 0123456789ab 2026-12-27``
     - The commit of the source, and its date. All corrections up to this commit are included.

The line ``#rv`` exists since the version which has this page (the number above is only an example). ``+changes`` behind
the commit means that source files were changed in a git checkout. Changes in an unpacked archive cannot be seen.
``unknown`` means that the program was built from files without git. For a commit with git::

    git merge-base --is-ancestor 5a13d2a <commit> && echo "corrected vibrations (#93)"

On 25 December 2026 the history of the repository was cleaned: old versions of some files held code from a book which
must not be distributed. Since then nearly every commit has a new number. The files of the present version and the dates are
the same as before. If you have an older copy of the repository, clone it again, and do not push from the old copy.

If git answers "Not a valid object name" for the number in ``#rv``, it can be an old number. The program was then built from a
source of 24 or 25 December 2026 (second value in ``#rv``). It has all corrections of the table
"Commits of the most important corrections" below, because the line ``#rv`` is newer than they are. These are the
old numbers of the versions since then:

.. list-table:: Old and new numbers
   :header-rows: 1
   :widths: 24 24 24

   * - Pull request
     - Old number
     - New number
   * - `#111`_
     - ``c9d4c44``
     - ``04cc1ba``
   * - `#112`_
     - ``044dab1``
     - ``c15e480``
   * - `#113`_
     - ``07d45b1``
     - ``34b5b6c``
   * - `#114`_
     - ``178ba1a``
     - ``1b6efcb``
   * - `#115`_
     - ``0c32606``
     - ``77ee908``
   * - `#116`_
     - ``d020849``
     - ``7992e39``
   * - `#68`_
     - ``689a65d``
     - ``416f489``
   * - `#117`_
     - ``a9b48e0``
     - ``fad641d``
   * - `#118`_
     - ``b110c5a``
     - ``b068180``

The program is ``cleed_sym`` if the file has a line ``#pn``. Files of ``cleed_nsym`` have the title "output from CLEED"
and no line ``#pn``. Before `#112`_, ``cleed_sym`` wrote the name ``CLEED_NSYM`` into this line and into the title, and
the line ``#vn`` was the same for both.

.. list-table:: Commits of the most important corrections
   :header-rows: 1
   :widths: 24 24 52

   * - Pull request
     - Commit
     - Subject
   * - `#87`_
     - ``59b2c90``
     - Stacking in ``cleed_sym``, lattice sum, Rydberg, last curve
   * - `#89`_
     - ``076040c``
     - Smoothing and common range of the R factor
   * - `#93`_
     - ``5a13d2a``
     - Vibrations, mirror planes, lists of beams
   * - `#101`_
     - ``27a7745``
     - Numbers, lists of beams in control files, best structure
   * - `#102`_
     - ``ced44dc``
     - Names of the beams
   * - `#108`_
     - ``07f5ab1``
     - Close layers, weak partial waves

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

Experimental candidate phase shifts
===================================

The opt-in search with ``--candidate-phases`` recalculates phase shifts for each trial structure.
An earlier unreleased experimental implementation mistook a finite R factor at or above 1000000
for forbidden geometry, and could accept a result containing only comments. The synthetic regression
uses an R factor of 1000000 and checks missing, comment-only and failed partial output. Besides violations of geometric limits, only an explicit
overlap status counts as forbidden geometry; calculation failures stop the search. This correction
concerns the unreleased experimental mode only. Repeat searches made with that earlier implementation.
The magnitude of any change to fitted structures is unknown. The finite forbidden-geometry penalty may
still rank below an exceptionally large valid objective. No measured structure has been validated with
this experimental feature.

Known faults which are not corrected
====================================

- Powell's method can stop too early in a narrow valley, see :ref:`algorithm-powell`.

.. _corrections_limits:

Limits of this page
===================

- The faults were found by reviews and tests in December 2026. This is not a proof that no other fault is left.
- Intensities were compared with TensErLEED for Cu(111), Ag(100) at oblique incidence and Ir(100)-2×1-O, at three
  energies for each and with the same phase shifts. The RMS difference was at most 0.06 % with vibrations (one beam
  1.04 %), and 0.41 % without them and with a larger ``ep`` (one beam 5.5 %). Large unit cells and other elements were not
  compared with TensErLEED.
- A small separate program for ten models with few atoms agrees to 0.0005 %, with and without vibrations.
- ``cleed_sym`` was compared with ``cleed_nsym`` for 14,000 random structures of all plane groups. 13,826 agreed, and
  ``cleed_sym`` refused 174. The two programs share most of their code.
- The Pendry R factor was compared with a separate program for 452 pairs of curves. The formulas of R1 and R2 were
  compared with three later articles. The first articles (1977) and the source of Rb could not be read.
- The sizes are measured for the examples which are named. Your structure can have larger or smaller changes.
- For the sizes on this page, the programs were built from the source of September 2014 (with a small correction,
  because it does not compile as it is), of January 2026 and of December 2026.

If you find a wrong result, please open an issue: https://github.com/Liam-Deacon/CLEED/issues

.. _#22: https://github.com/Liam-Deacon/CLEED/pull/22
.. _#30: https://github.com/Liam-Deacon/CLEED/pull/30
.. _#31: https://github.com/Liam-Deacon/CLEED/pull/31
.. _#61: https://github.com/Liam-Deacon/CLEED/pull/61
.. _#63: https://github.com/Liam-Deacon/CLEED/pull/63
.. _#65: https://github.com/Liam-Deacon/CLEED/pull/65
.. _#68: https://github.com/Liam-Deacon/CLEED/pull/68
.. _#72: https://github.com/Liam-Deacon/CLEED/pull/72
.. _#84: https://github.com/Liam-Deacon/CLEED/pull/84
.. _#87: https://github.com/Liam-Deacon/CLEED/pull/87
.. _#88: https://github.com/Liam-Deacon/CLEED/pull/88
.. _#89: https://github.com/Liam-Deacon/CLEED/pull/89
.. _#90: https://github.com/Liam-Deacon/CLEED/pull/90
.. _#93: https://github.com/Liam-Deacon/CLEED/pull/93
.. _#96: https://github.com/Liam-Deacon/CLEED/pull/96
.. _#101: https://github.com/Liam-Deacon/CLEED/pull/101
.. _#102: https://github.com/Liam-Deacon/CLEED/pull/102
.. _#103: https://github.com/Liam-Deacon/CLEED/pull/103
.. _#104: https://github.com/Liam-Deacon/CLEED/pull/104
.. _#106: https://github.com/Liam-Deacon/CLEED/pull/106
.. _#107: https://github.com/Liam-Deacon/CLEED/pull/107
.. _#108: https://github.com/Liam-Deacon/CLEED/pull/108
.. _#110: https://github.com/Liam-Deacon/CLEED/pull/110
.. _#111: https://github.com/Liam-Deacon/CLEED/pull/111
.. _#112: https://github.com/Liam-Deacon/CLEED/pull/112
.. _#113: https://github.com/Liam-Deacon/CLEED/pull/113
.. _#114: https://github.com/Liam-Deacon/CLEED/pull/114
.. _#115: https://github.com/Liam-Deacon/CLEED/pull/115
.. _#116: https://github.com/Liam-Deacon/CLEED/pull/116
.. _#117: https://github.com/Liam-Deacon/CLEED/pull/117
.. _#118: https://github.com/Liam-Deacon/CLEED/pull/118
.. _#125: https://github.com/Liam-Deacon/CLEED/pull/125
.. _#127: https://github.com/Liam-Deacon/CLEED/pull/127
.. _#130: https://github.com/Liam-Deacon/CLEED/pull/130
.. _#133: https://github.com/Liam-Deacon/CLEED/pull/133
.. _#154: https://github.com/Liam-Deacon/CLEED/pull/154
