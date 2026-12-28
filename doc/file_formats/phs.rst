.. _phase_shift_file:

****************************
``*.phs`` (phase shifts)
****************************

Purpose
=======

A phase shift file contains the scattering phase shifts of one kind of atom. The files are read by the LEED
programs. Examples are in :file:`data/phase`. New files can be made with :ref:`phsh`.

The file :file:`data/phase/ORIGINS.txt` says what is known about the origin of the examples.

.. warning::

   29 files for zinc oxide, with "calculated by liam" in the first line (:file:`Zn.phs`, most of :file:`ZnO0001_*.phs`
   and others, see the list in :file:`ORIGINS.txt`), were calculated by Liam Deacon in 2012 and are not checked. Do not
   use them for a structure.

Name
====

The name in a ``pb:`` or ``po:`` line is:

- the name of the file without the ending: ``Ni_BVH`` means :file:`$CLEED_PHASE/Ni_BVH.phs`. The variable
  :envvar:`CLEED_PHASE` must be set then,
- or a full path which starts with ``/``, with the ending if the file has one.

At a :ref:`mixed site <mixed_sites>` the name has several elements with their concentrations,
``Cu_BVH*0.3+Ni_BVH*0.7``. So the name of a file cannot contain ``*``, and the name ``vacancy`` before ``*`` means an
empty site.

Capital and small letters are different. If the file does not exist, the program stops with an error.

Format
======

1. Lines with ``#`` at the start of the file are comments. Between the energies they are an error.
2. The first line contains the number of energies, the largest angular momentum *l*, and the unit of the
   energies: ``eV``, ``Ry`` (13.6 eV), or anything else for Hartree (27.2 eV). Text behind it is ignored.
3. For each energy one line with the energy, and one line with the phase shifts for l = 0 to the
   largest *l*, in radians.

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Case
     - What happens
   * - Energies
     - They must increase. They are measured from the inner potential (:math:`E - V_r`), not from the vacuum.
   * - A calculated energy is below the first energy of the file
     - The program stops with an error.
   * - A calculated energy is above the last one
     - The values are extrapolated, with a warning.
   * - The file has more *l* than ``lm`` in the bulk file
     - Only the phase shifts up to ``lm`` are used, with a warning.
   * - Values are missing in a line
     - They are set to 0, with a warning.
   * - A line without numbers, or the end of the file, before the last energy
     - The table ends there, with a warning. It is an error if there is no energy at all.

The number of energies and the values must fit: write one number for each *l*, separated by blanks. Numbers
without a blank between them, such as ``0.1000-0.2000``, are also read.

Example
=======

A complete small file with three energies and l = 0 to 4. It can only be used for energies near 50 to 200 eV:

.. code-block:: none

   # copper, only to show the format
   3 4 eV
     54.42
    -1.0000 -0.3000  2.8500  0.0300  0.0010
    108.85
    -1.3000 -0.5000  2.8000  0.1000  0.0100
    217.69
    -1.7000 -0.8000  2.7500  0.2000  0.0500
