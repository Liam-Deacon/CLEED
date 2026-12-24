.. _bulk_file:

**************************
``*.bul`` (bulk input)
**************************

Purpose
=======

``.bul`` files define bulk geometry and non-geometric parameters that remain
fixed during a search. They also carry LEED calculation parameters such as
energy ranges and optical potentials.

The file is read by :ref:`cleed` (option ``-b``). :ref:`csearch` makes a copy of it for each step
(:file:`*.bsr`), in which only the angles of incidence are changed (to those of the :file:`*.inp` file, if it has
any). The rules for the lines are in
:ref:`keyword_rules`.

.. _bul_geometry:

Lattice and atoms
=================

.. list-table::
   :header-rows: 1
   :widths: 16 24 16 44

   * - Key
     - Values
     - Default
     - Meaning, wrong values
   * - ``a1:``, ``a2:``
     - x y [z], in Å
     - mandatory
     - Lattice vectors of the (1×1) surface unit cell. z must be 0, otherwise the program stops.
       It also stops if the vectors are missing or parallel.
   * - ``a3:``
     - x y z, in Å
     - mandatory
     - Third lattice vector of the bulk, from one bulk unit to the next one below. It may have
       components x and y.
   * - ``m1:``, ``m2:``
     - two numbers each
     - unit matrix
     - Superstructure matrix: ``b1 = m11 a1 + m12 a2``, ``b2 = m21 a1 + m22 a2``. A matrix with the
       determinant 0 is an error.
   * - ``b1:``, ``b2:``
     - x y, in Å
     - from ``m1``, ``m2``
     - Lattice vectors of the superstructure. Give both. They have priority over ``m1`` and ``m2``. They must
       be combinations of ``a1`` and ``a2`` with whole numbers (to 0.001), otherwise the program stops.
   * - ``pb:``
     - name x y z [displacement]
     - mandatory, at least one
     - Atom of the bulk unit cell: name of the :ref:`phase shift file <phase_shift_file>`, position
       in Å, and optionally the :ref:`displacement <displacements>`. Atoms which are deeper than
       the z component of ``a3`` below the highest one are left out with a warning.
   * - ``c:``
     - text
     - none
     - Comment. It is not written to the result file.

.. _close_layers:

Layers which are close together
===============================

The program sorts the atoms by height and puts atoms into one composite layer if their heights differ by less than
1.5 Å. Between two layers it describes the electron wave by a limited number of plane waves (layer doubling). This is
fast, but inaccurate for a small distance. Inside a composite layer there is no such approximation, but the
computing time grows quickly with the number of its atoms.

The relative error of the intensities with layer doubling between two layers, for ``ep: 1.e-4`` and ``lm: 6``:

.. list-table::
   :header-rows: 1
   :widths: 30 14 14 14 14 14

   * - Distance
     - 0.82 Å
     - 0.95 Å
     - 1.1 Å
     - 1.25 Å
     - 1.7 Å
   * - Si, O on Ni
     - 2 to 20 %
     - 0.5 to 4 %
     - 0.5 %
     - 0.1 to 0.3 %
     - 0.05 %
   * - Ni
     - 30 %
     - 20 %
     - 1 %
     - 0.5 %
     - 0.1 %
   * - Re
     - 70 %
     - 100 %
     - 20 %
     - 4 %
     - 0.5 %
   * - ZnO
     - 100 %
     - 60 %
     - 20 %
     - 10 %
     - 0.9 %

As one composite layer the error is 0.02 % or less in all these cases.

- **Bulk.** At least one distance between two layers of the bulk must be larger than 0.79 Å, otherwise the program
  stops: "bulk atoms are too close". If no distance is larger than 1.5 Å, for example for fcc(110), the bulk is split
  at its largest distances. A smaller ``ep`` reduces the error.
- **Border between bulk and overlayer.** The atoms of the bulk file and those of the overlayer file are never in the
  same layer. Choose the border so that the lowest atom of the overlayer file is at least 1.5 Å above the highest atom
  of the bulk file. If an adsorbate is closer to the surface, put the upper layers of the substrate into the overlayer
  file too. The program gives a warning: "the lowest overlayer atom is only ... A above the bulk".

Versions until December 2026 used layer doubling for all distances above 0.79 Å, and did not give the warning.
Repeat calculations for surfaces with distances between 0.79 and 1.5 Å.

.. _bul_potential:

Optical potential
=================

.. list-table::
   :header-rows: 1
   :widths: 10 14 16 60

   * - Key
     - Value
     - Default
     - Meaning, wrong values
   * - ``vr:``
     - eV
     - 0
     - Real part of the optical potential (inner potential) :math:`V_r`. It is **negative**, for example
       -8.0. A positive value is used with a negative sign, with the warning "Vr must be negative".
       The energy inside the crystal is :math:`E - V_r`.
   * - ``vi:``
     - eV
     - mandatory
     - Imaginary part :math:`V_i` (damping). It is **positive**, for example 4.0. A negative value is used
       with a positive sign, with the warning "Vi must be positive". Values below 0.001 or a missing
       line are an error.
   * - ``ve:``
     - number
     - 0
     - Exponent for an energy dependent :math:`V_i`: for energies :math:`E - V_r` above 100 eV,
       :math:`V_i(E) = V_i \, ((E - V_r) / 100\,\mathrm{eV})^{v_e}`. With 0, :math:`V_i` is
       constant.

In a search ``vr`` need not be exact, because the shift of the R factor program corrects a small
error. The optical potential of :ref:`crfac` (option ``-v``) is not taken from this file.

.. _bul_energies:

Energies and angles
===================

.. list-table::
   :header-rows: 1
   :widths: 10 14 16 60

   * - Key
     - Value
     - Default
     - Meaning, wrong values
   * - ``ei:``
     - eV
     - mandatory
     - First energy, measured in the vacuum. A missing value, 0 or a negative value is an error: "no
       initial energy available".
   * - ``ef:``
     - eV
     - ``ei``
     - Upper limit of the energies. The last energy is ``ei`` plus a whole number of steps: 70 to 79 eV with a step
       of 4 eV gives 70, 74 and 78. If it is missing or less than ``ei``, only the first energy is calculated, with
       a warning.
   * - ``es:``
     - eV
     - 4.0
     - Energy step. With 0 or a negative value only the first and the last energy are calculated, with a
       warning.
   * - ``it:``
     - degrees
     - 0
     - Polar angle of incidence, measured from the surface normal. The range is not checked.
       ``it: -10`` is the same as ``it: 10`` with ``ip`` increased by 180. ``cleed_sym`` only
       calculates 0.
   * - ``ip:``
     - degrees
     - 0
     - Azimuth of incidence, measured from the x axis towards the y axis. It is the direction of the
       component of the incident wave vector which is parallel to the surface.
   * - ``sa:``, ``ipt:``
     -
     - none
     - Several angles, only for :ref:`caoi_leed`.

.. _bul_accuracy:

Accuracy
========

.. list-table::
   :header-rows: 1
   :widths: 10 14 16 60

   * - Key
     - Value
     - Default
     - Meaning, wrong values
   * - ``ep:``
     - number between 0 and 1
     - 1e-4
     - Smallest amplitude which is taken into account when a wave travels to the next layer. It
       determines the number of beams and the end of the lattice sums. A smaller value is more
       accurate and slower. The largest parallel wave vector is given by
       :math:`k_{max}^2 = (\ln \epsilon / d)^2 + 2 (E - V_r)` in atomic units, where *d* is the smallest distance
       between layers. The value must be between 0 and 1. Values near 1 are too large for a useful result, use 1.e-3
       or less. Versions until December 2026 accepted larger values, and gave wrong results.
   * - ``lm:``
     - integer > 0
     - from ``ef``
     - Largest angular momentum *l*. If it is missing, 0 or negative, the program takes
       :math:`l_{max} = 2.0 \sqrt{2 E_f}`, rounded (atomic units, muffin-tin radius of 2.0 bohr), for example 9
       for 260 eV, with a warning. Phase shifts with larger *l* in the files are not used. The computing
       time increases quickly with ``lm``.

.. _bul_symmetry:

Symmetry
========

These lines are used by ``cleed_sym`` only. They must be in the bulk file, not in the overlayer file.
Give either one rotation axis or mirror planes.

.. list-table::
   :header-rows: 1
   :widths: 10 24 16 50

   * - Key
     - Values
     - Default
     - Meaning, wrong values
   * - ``sr:``
     - n x y
     - ``1 0 0``
     - Rotation axis: *n* is 2, 3, 4 or 6 (1: no symmetry), x and y are the position of the axis in Å. All
       three values are necessary. If the surface does not have this symmetry, the program prints "WARNING
       NO ROTATIONSYMMETRIE" and calculates without symmetry. Other values of *n* are an error.
   * - ``sm:``
     - x y
     - none
     - Direction of a mirror plane in the surface. The plane goes through the origin. One line for each
       plane. Other numbers in the line are ignored. If the lattice does not have this mirror plane, the
       program stops.

- Give all mirror planes of the structure (or of the part of its symmetry which you want to use): one, two,
  three, four or six lines. The angle between them is 180 degrees divided by their number, for example 45
  degrees for a square structure with 4mm symmetry.
- The program takes the exact direction of a mirror plane from the lattice. ``sm: 1.245 -0.7188`` is
  sufficient for an angle of -30 degrees.
- A rotation axis together with mirror planes is an error.
- ``cleed_sym`` stops with an error message if ``it`` is not equal to 0.

.. warning::

   Versions before December 2026 gave wrong intensities for many structures with ``sm:``, without a message:
   for composite layers, for directions with few digits, and for some planes on hexagonal surfaces. Repeat such
   calculations.

- ``cleed_nsym`` ignores these lines with the warning "could not interpret line".

.. _displacements:

Vibrations of the atoms
=======================

Behind the position of an atom (``pb:`` and ``po:``) one of these specifications can follow. Without it the
atom does not vibrate.

.. list-table::
   :header-rows: 1
   :widths: 12 30 58

   * - Token
     - Values
     - Meaning
   * - ``dr1``
     - one number in Å
     - Radial root mean square displacement
       :math:`\sqrt{\langle x^2 \rangle + \langle y^2 \rangle + \langle z^2 \rangle}`. It is an amplitude, not
       a mean square, and it is :math:`\sqrt{3}` times the displacement in each direction.
   * - ``dr3``
     - three numbers in Å
     - Root mean square displacements in x, y and z. **The programs only use the radial value**
       :math:`\sqrt{dx^2 + dy^2 + dz^2}`, so the vibration is isotropic: ``dr3 0.025 0.025 0.025`` is the same
       as ``dr1 0.0433`` and as ``dr3 0.0433 0 0``. Less than three numbers
       are an error.
   * - ``nd3``
     - three numbers in Å
     - Root mean square displacements in x, y and z, for an anisotropic vibration (non-diagonal t-matrix). Only for
       ``cleed_nsym``, ``cleed_sym`` stops with an error message. :ref:`csearch` does not know it.
   * - ``dmt``
     - Debye temperature in K, mass in amu, [temperature in K]
     - The radial displacement is calculated from these values. If the temperature is missing, the last
       temperature of a line before is used, or 300 K. A temperature below 0 or a Debye temperature or mass
       of 0 is an error.

An unknown token gives a displacement of 0, with a warning if a number follows. A token without its numbers is an
error. ``dmt`` uses the Debye model with the zero-point motion. With the mass *m*
in amu and the displacement in bohr² it is

.. math::

   \langle r^2 \rangle = \frac{1559.04}{m \, \Theta_D}
   \left[ \frac{1}{4} + \left( \frac{T}{\Theta_D} \right)^2
   \int_0^{\Theta_D / T} \frac{x}{e^x - 1} \, dx \right]

:ref:`debye` calculates the same.

In a search all displacements of ``po:`` are written as ``dr1`` to the :file:`*.par` file. They are not varied.

.. note::

   Until December 2026 ``dr1`` and ``dr3`` reduced the intensities as much as
   displacements which are larger by a factor of :math:`\sqrt{2}`. Displacements
   which were fitted with these versions should be fitted again; multiplied by
   :math:`\sqrt{2}` they are a good start. Measured displacements and ``dmt`` do not
   need a change. Files with bulk matrices (``cleed_sym -w``) must be written again.

Structure overview (schematic)
==============================

.. figure:: /_static/figures/ni111_unit_cell.svg
   :alt: Schematic fcc unit cell for the Ni111_Cu bulk example.
   :width: 70%

   Schematic fcc unit cell aligned with the Ni111_Cu bulk lattice in
   :ref:`bul_example_nicu`. See `Nickel`_, `Copper`_, `FCC lattice`_, and
   `Miller index`_ for background on the (111) stacking.

.. _bul_example_nicu:

Example (from ``examples/models/nicu/Ni111_Cu.bul``)
====================================================

.. literalinclude:: ../../examples/models/nicu/Ni111_Cu.bul
   :language: none
   :linenos:

Complete example in one file
============================

This file contains bulk and overlayer. It can be used without ``-b``::

    cleed --nsym -i ni111.inp -o ni111.res > ni111.out

.. code-block:: none

   c: Ni(111), clean surface
   # lattice, bulk unit of three layers
   a1:  1.2450  -2.1564   0.0000
   a2:  1.2450   2.1564   0.0000
   a3:  0.0000   0.0000  -6.0990
   # bulk atoms: Debye temperature 450 K, 58.7 amu, 300 K
   pb: Ni_BVH  0.0000   0.0000   0.0000  dmt 450. 58.7 300.
   pb: Ni_BVH  1.2450  -0.7188  -2.0330  dmt 450. 58.7 300.
   pb: Ni_BVH  1.2450   0.7188  -4.0660  dmt 450. 58.7 300.
   # top layer: displacement in Angstrom
   po: Ni_BVH  1.2450   0.7188   2.0100  dr1 0.12
   # potential in eV
   vr: -8.0
   vi: 4.0
   # energies in eV
   ei: 70.
   ef: 150.
   es: 4.
   # angles of incidence in degrees
   it: 0.
   ip: 0.
   # accuracy
   ep: 1.e-3
   lm: 7
   # symmetry (used by cleed_sym)
   sr: 3 0. 0.

.. _Nickel: https://en.wikipedia.org/wiki/Nickel
.. _Copper: https://en.wikipedia.org/wiki/Copper
.. _FCC lattice: https://en.wikipedia.org/wiki/Face-centered_cubic
.. _Miller index: https://en.wikipedia.org/wiki/Miller_index
