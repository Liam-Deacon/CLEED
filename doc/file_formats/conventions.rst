.. _file_format_conventions:

******************
Common Conventions
******************

This page describes conventions shared across ``.inp``, ``.bul``, and ``.ctr``
files in this repository.

File naming
===========

CLEED expects matching filename prefixes for the surface, bulk, and control
files. For example:

- ``Ni111_2x2O.inp``
- ``Ni111_2x2O.bul``
- ``Ni111_2x2O.ctr``

This is mandatory for :ref:`csearch`. The program :ref:`cleed` itself accepts any names.

.. _keyword_rules:

Keywords in ``.bul`` and ``.inp`` files
=======================================

Each line contains one keyword with a colon and its values, separated by blanks::

    ei: 70.0
    pb: Ni_BVH  0.0000  0.0000  0.0000  dr1 0.0433

- Blanks and tabs before the keyword are allowed. The colon must follow directly: ``ei : 70`` and ``ei 70`` are errors.
  For the settings of the search with other rules (``rm``, ``sz``, ``sa``, ``spn``, ``spp``, ``rft``, ``rfr``) a
  missing colon gives the warning "unknown keyword", and the line has no effect.
  Versions until December 2026 of the LEED programs also used lines without a colon.
- Capital letters are allowed (``EI:``). Only ``latt`` needs small letters, and no blanks before the keyword.
- Versions until December 2026 of the LEED programs ignored ``EI``, ``EF``, ``ES``, ``EP``, ``IT``, ``IP``, ``LM`` and
  ``VE`` in capital letters without a message, and all lines beginning with a tab.
- Lines beginning with ``#`` or ``c:`` are comments. The LEED programs print the comments with ``c:`` on the screen, but
  not into the result file. Text behind the values is ignored. For ``spp:``, and directly behind the position of
  an atom in a search, it must begin with ``#``, ``!`` or ``;``. Otherwise it can be a wrong number or a wrong keyword.
  For ``vr:`` a further number is an error, and a word is ignored: ``vr: -8.0 eV`` is correct.
- The sequence of the lines is arbitrary, with two exceptions: ``spn:`` must be before ``spp:``, and ``dmt`` without a
  temperature takes the one of the line before. If a keyword occurs several times, the last one is
  used. For ``vr:`` a warning names this line. Atoms (``pb:``, ``po:``), mirror planes (``sm:``), radii (``rm:``) and
  ``spp:`` are lists: all lines are used.
- A line has at most 255 characters. Blanks at both ends and comments do not count, and ``spp:`` can have 1023
  characters.
- If a program does not use a line, it can give the warning "could not interpret line". This is normal, because the
  same file is read by several programs.
- A line without a known keyword, for example ``lx: 8`` instead of ``lm: 8``, has no effect. The
  LEED programs and :ref:`csearch` give the warning "unknown keyword", see :ref:`unknown_keyword`. They also give a
  warning for lines in the wrong file: ``pb:``, ``ei:``, ``ef:``, ``es:``, ``ep:``, ``lm:``, ``ve:``, ``vi:`` or ``vr:``
  in the file of ``-i``, and ``po:`` in the one of ``-b``. This is not checked if the file is a pipe or the standard input.
- Write numbers as ``0.0001`` or ``1.e-4``. A number which is missing or not complete is an error, for example ``1.d-4``
  from a Fortran program or ``0,1`` with a comma. Versions until December 2026 used the part which they could read,
  here 1 and 0, without a message.

Control files (``.ctr``) have other rules, see :ref:`control_file`.

.. _keyword_files:

Which program reads which keyword?
==================================

"Bulk file" means the file of ``-b``. If :ref:`cleed` is started without ``-b``, the file of ``-i``
contains everything.

.. list-table::
   :header-rows: 1
   :widths: 34 22 22 22

   * - Keywords
     - ``cleed_nsym``
     - ``cleed_sym``
     - ``csearch``
   * - ``a1`` ``a2`` ``b1`` ``b2`` ``m1`` ``m2``
     - bulk file
     - bulk file
     - ``.bul``, then ``.inp`` (has priority)
   * - ``a3`` ``pb`` ``vr`` ``vi``
     - bulk file
     - bulk file
     - not read
   * - ``ei`` ``ef`` ``es`` ``ep`` ``lm`` ``ve``
     - bulk file
     - bulk file
     - not read
   * - ``it`` ``ip``
     - bulk file
     - bulk file
     - ``.bul``, then ``.inp`` (also used for the LEED calculation)
   * - ``po``
     - file of ``-i``
     - file of ``-i``
     - ``.inp``
   * - ``sr`` ``sm``
     - ignored
     - bulk file
     - ``.inp`` (``sm`` without effect)
   * - ``rm`` ``zr`` ``sz`` ``sa`` ``spn`` ``spp``
     - ignored
     - ignored
     - ``.inp``
   * - ``rft`` ``rfr``
     - ignored
     - ignored
     - ``.inp``
   * - ``sa`` ``ipt``
     - ignored
     - ignored
     - not read; for :ref:`caoi_leed` in the bulk file
   * - ``il`` ``nl`` ``uc``
     - ignored
     - ignored
     - ignored; for :ref:`latt`

The lattice and the superstructure in the :file:`*.inp` file are only used by the search itself. The LEED
program takes them from the :file:`*.bul` file. Write the same values in both files.

Units and coordinate frame
==========================

- Lengths are in Angstrom (Å).
- Energies and potentials are in eV.
- Angles are in degrees.
- Temperatures are in K, masses in atomic mass units (amu).
- x and y are parallel to the surface, z is perpendicular to it. Positive z points out of the
  crystal, so overlayer atoms have larger z than bulk atoms.

Lattice vectors
===============

``a1`` and ``a2`` define the in-plane surface lattice vectors. ``a3`` is the
out-of-plane vector, expected to point into the crystal (negative z) for bulk inputs. If it
points outwards, its direction is reversed. The programs also exchange ``a1`` and ``a2`` or change
their signs if needed, so that they are a right-handed system with an angle of 90 to 180 degrees.
The indices of the beams in the result belong to these new vectors.

A right angle may be up to 0.057 degrees (0.001 radian) smaller, because the numbers in the files are
rounded. Write the vectors with at least three decimals, better with six.

.. note::

   Versions before January 2027 had no such tolerance. If ``a1`` and ``a2`` are perpendicular, but not along x
   and y, the last digit decided about the names of the beams, and (h,k) could be the beam which is now
   called (k,-h). Compare the list of the beams in a new :file:`*.res` file with your control file
   (:file:`*.ctr`) if you use such vectors.

Superstructure matrix
=====================

The superstructure matrix ``m1`` and ``m2`` maps the surface cell (``a1``, ``a2``)
into a supercell. The transform is:

- ``b1 = m11 * a1 + m12 * a2``
- ``b2 = m21 * a1 + m22 * a2``

Atomic positions
================

Atomic position lines begin with ``pb:`` (bulk atoms) or ``po:`` (overlayer or
variable atoms). The common prefix is:

``<element_or_phase_label> x y z``

The label is the name of the :ref:`phase shift file <phase_shift_file>`, or several names with their concentrations for a
:ref:`mixed site <mixed_sites>`. Optional displacement
specifications can follow on the same line, see :ref:`displacements`.

