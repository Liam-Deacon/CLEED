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

The program sorts the atoms by height. It puts an atom into the same layer as the atom before it if the difference
in height is less than 1.5 Å. So a chain of atoms with small distances is one layer, also if it is thick. A layer with
more than one atom is a *composite layer*.

- **Between two layers** the electron wave is described by a limited number of plane waves (layer doubling). This is
  fast, but inaccurate for a small distance.
- **Inside a composite layer** spherical waves are used, without this approximation. The computing time and the memory
  grow quickly with the number of atoms in the layer.

How large is the error of layer doubling? These are relative errors of the intensities for one small distance in a
simple hexagonal model crystal, for ``ep: 1.e-4`` and ``lm: 6``. They depend on the structure, the angle of incidence
and the phase shifts, so only the order of magnitude is meaningful:

.. list-table::
   :header-rows: 1
   :widths: 25 15 15 15 15 15

   * - Distance
     - 0.82 Å
     - 0.95 Å
     - 1.1 Å
     - 1.25 Å
     - 1.7 Å
   * - Si
     - 10 to 200 %
     - 4 to 10 %
     - 1 %
     - 0.4 %
     - 0.1 %
   * - Ni
     - 5 to 30 %
     - 5 to 20 %
     - 1 to 2 %
     - 0.3 to 0.7 %
     - 0.1 %
   * - Pt
     - 30 %
     - 70 %
     - 30 %
     - 12 %
     - 4 %
   * - Re
     - 50 to 70 %
     - 110 to 140 %
     - 13 to 20 %
     - 4 %
     - 0.5 %

With one composite layer for this distance, the error was 0.02 % for Si and Ni, and 0.1 to 0.2 % for Re.

Rules for the input files
-------------------------

**The border between bulk and overlayer.** The atoms of the two files are never in the same layer. Choose the border so
that the lowest atom of the overlayer file is at least 1.5 Å above the highest atom of the bulk file. If an adsorbate is
closer to the surface, *copy* the upper layer of the crystal to the overlayer file, and *continue* the bulk below it: add
``a3`` to the atoms of this layer in the bulk file. The bulk file always describes the complete unit of the bulk. If a
line is only moved from one file to the other, an atom of the crystal is missing, and the result is wrong. If the
overlayer has a superstructure, it needs one copy of the atom for each unit cell of the bulk.

For example oxygen 0.77 Å above Ni(100):

.. code-block:: none
   :caption: inaccurate: the distance at the border is only 0.77 Å (error 3 %)

   # bulk file
   a3:  1.2445  1.2445 -1.76
   pb: Ni_BVH  0.     0.      0.    dr1 0.07
   # overlayer file
   po: O_atm   1.2445 1.2445  0.77  dr1 0.07

.. code-block:: none
   :caption: accurate: the highest nickel layer is in the overlayer file, the bulk continues below it (error 0.1 %)

   # bulk file
   a3:  1.2445  1.2445 -1.76
   pb: Ni_BVH  1.2445 1.2445 -1.76  dr1 0.07
   # overlayer file
   po: Ni_BVH  0.     0.      0.    dr1 0.07
   po: O_atm   1.2445 1.2445  0.77  dr1 0.07

The program gives a warning: "the lowest overlayer atom is only ... A above the highest bulk atom".

**A bulk without a large distance.** If no distance in the bulk is larger than 1.5 Å, for example for fcc(110), the bulk
is split at its largest distances (those of at least 90 % of the largest one). The error is smaller with more layers of
the crystal in the overlayer file, because they are one composite layer:

.. list-table::
   :header-rows: 1
   :widths: 40 12 12 12 12 12

   * - Layers of the crystal in the overlayer file
     - 1
     - 2
     - 4
     - 6
     - 8
   * - Ni(110), distances of 1.24 Å
     - 0.40 %
     - 0.31 %
     - 0.14 %
     - 0.06 %
     - 0.02 %
   * - Cu(110), 1.28 Å
     - 1.0 %
     - 0.8 %
     - 0.3 %
     - 0.12 %
     - 0.04 %
   * - Pt(110), 1.39 Å
     - 2.7 %
     - 1.8 %
     - 0.7 %
     - 0.25 %
     - 0.13 %
   * - Time relative to one layer
     - 1
     - 2
     - 6 to 11
     - 12 to 30
     - 25 to 65

These are errors of the intensities for clean surfaces, from 50 to 300 eV with normal incidence, ``ep: 1.e-3`` and
``lm: 8``. With ``ep: 1.e-4`` they are 2 to 3 times smaller.

Below about 1.1 Å the errors are large, and a smaller ``ep`` can even increase them, for example for Pt(210) or W(111). The
program gives a warning: "the largest distance between the bulk layers is only ... A". Then 8 or more layers of the
crystal in the overlayer file are needed. Test whether the intensities still change with one more layer. If all
distances are smaller than 0.79 Å, the program stops: "bulk atoms are too close".

**Time and memory.** A composite layer of *N* atoms needs a matrix with *N* (``lm`` + 1)\ :sup:`2` rows. Calculations
with superstructures of fcc(110) or Si(100) take 2 to 5 times longer than with older versions. For 48 atoms and ``lm: 8``
about 1 minute for each energy and 1.2 GB for each thread (``CLEED_THREADS``) were needed.

Versions until December 2026
----------------------------

- They used layer doubling for all distances above 0.79 Å, and gave no warning. For real surfaces with ``ep: 1.e-3`` and
  ``lm: 8`` the intensities of Re(10-10) (distances 0.80 and 1.59 Å) were wrong by 11 %, those of Cu(110) by 1 % and
  those of Pt(110) by 3 %.
- In composite layers they left out the partial waves with a scattering factor below ``ep``. The error was 0.1 to 0.3 %
  for ``ep: 1.e-3``, and up to a few percent for ``ep: 1.e-2`` or strongly scattering atoms which are close together.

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

``cleed converge project.inp`` of the :ref:`Python package <python_package>` tests if both are good enough for a structure,
see :ref:`accuracy_settings`.

.. _bul_symmetry:

Symmetry
========

These lines are used by ``cleed_sym`` only. They must be in the bulk file, not in the overlayer file.
Give either one rotation axis or mirror planes. The command ``cleed symmetry`` finds the right lines, see :ref:`symmetry`.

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
       ``cleed_nsym``, ``cleed_sym`` stops with an error message. It takes several times longer than ``dr1``.
   * - ``dmt``
     - Debye temperature in K, mass in amu, [temperature in K]
     - The radial displacement is calculated from these values. If the temperature is missing, the last
       temperature of a line before is used, or 300 K. A temperature below 0 or a Debye temperature or mass
       of 0 is an error.

An unknown token gives a displacement of 0, with a warning if a number follows. For ``po:`` in a search it is an error. A token without its numbers is an
error. ``dmt`` uses the Debye model with the zero-point motion. With the mass *m*
in amu and the displacement in bohr² it is

.. math::

   \langle r^2 \rangle = \frac{1559.04}{m \, \Theta_D}
   \left[ \frac{1}{4} + \left( \frac{T}{\Theta_D} \right)^2
   \int_0^{\Theta_D / T} \frac{x}{e^x - 1} \, dx \right]

:ref:`debye` calculates the same.

In a search the displacements of ``po:`` are written to the :file:`*.par` file as ``dr1``, or as ``nd3`` with the values
of the input. They are not varied.

At a :ref:`mixed site <mixed_sites>` each element can have its own values, with ``/`` between them: ``dr1 0.055/0.043``.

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
