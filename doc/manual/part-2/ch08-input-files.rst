Chapter 8: Input files
======================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 17-22), compared with the
   programs of December 2026. The complete descriptions with all defaults and error messages are in
   :ref:`bulk_file`, :ref:`input_file` and :ref:`phase_shift_file`.

8.1 Parameter Input
-------------------

Both program versions can use the same input files, whereby :code:`cleed_sym` needs some
additional information which is ignored by :code:`cleed_nsym`. Table 8.1 shows an example
for a single parameter input file for a :math:`p(\sqrt{3} \times \sqrt{3})` H2O / Ru(0001)
overlayer structure.

Each parameter or set of parameters, respectively, is specified by two letters and a colon
at the beginning of a line. There can only be one parameter specifier per line. Comments
can either be indicated by a leading ``#`` or by ``c:``. Both are ignored by the LEED
program. (In the printed manual, comments with ``c:`` are written to the output file. This is not
the case any more.)

A specifier without its colon is an error. A line with an unknown specifier is not used, and the program
gives a warning. See :ref:`keyword_rules` for all rules.

The meaning and the syntax of the parameter specifiers is (n: integer number, f: floating
point number, c: character):

``a1:``, ``a2:``, ``a3: f f f``
  Lattice vectors of the three-dimensional bulk unit cell (x, y, z in Å). ``a1`` and
  ``a2`` are parallel to the surface plane, i.e. they define the two-dimensional (1 x 1)
  unit cell. ``a3`` must contain a component perpendicular to the surface. It points from one bulk
  unit cell to the next one below, so its z component is negative. (If it is positive, the
  program uses the opposite vector.) It can also have parallel components,
  for example for the primitive cell of an fcc lattice. (For older versions of the
  symmetrised program ``a3`` must not have any parallel components.)

``m1:``, ``m2: f f``
  Superstructure matrix defining the relationship between the superstructure lattice
  vectors ``b1`` and ``b2`` and the (1 x 1) lattice vectors ``a1`` and ``a2``:

  .. math::

     \vec{b}_1 = m_1(1) \cdot \vec{a}_1 + m_1(2) \cdot \vec{a}_2

  .. math::

     \vec{b}_2 = m_2(1) \cdot \vec{a}_1 + m_2(2) \cdot \vec{a}_2

.. code-block:: text

   # Sample input file for
   c: Ru(0001) + p(r3xr3)-20
   # bulk unit cell parameters
   a1: 1.3525 -2.3426 0.0000
   a2: 1.3525 2.3426 0.0000
   a3: 0.0000 0.0000 -4.2800
   # superstructure matrix
   m1: 2. 1.
   m2: -1. 1.
   # symmetry
   sr: 3 0.0 0.0
   # Overlayers:
   # O atoms on top of Ru atoms
   po: O_H2O 2.7050 0.0000 4.3100 dr3 0.05 0.05 0.05
   po: O_H2O 1.3525 2.3426 4.1900 dr3 0.05 0.05 0.05
   # Ru atoms of the first layer
   po: /home/CLEED/PHASE/Ru.phs 0.0000 0.0000 2.0400 dr1 0.0707
   po: /home/CLEED/PHASE/Ru.phs 2.7050 0.0000 2.0500 dr1 0.0707
   po: /home/CLEED/PHASE/Ru.phs 1.3525 2.3426 2.1100 dr1 0.0707
   # bulk layers:
   pb: /home/CLEED/PHASE/Ru.phs 0.0000 -1.5617 0.0000 dmt 400. 101. 200.
   pb: /home/CLEED/PHASE/Ru.phs 0.0000 0.0000 -2.1400 dmt 400. 101. 200.
   # NON-GEOMETRIC PARAMETERS:
   # optical potentials
   vr: -13.00
   vi: 4.50
   # energies
   ei: 32.
   ef: 260.1
   es: 4.
   # angles of incidence
   it: 0.
   ip: 0.
   # epsilon, lmax
   ep: 1.e-4
   lm: 8

Table 8.1: Sample parameter input file for p(sqrt(3) x sqrt(3)) (H2)O / Ru(0001).

The files ``O_H2O.phs`` and ``Ru.phs`` are in the folder ``data/phase`` of CLEED. Replace
``/home/CLEED/PHASE`` by the path of this folder on your computer, or write only ``Ru``.

``sr: n f f``
  Rotational symmetry: degree (n-fold axis, n = 2, 3, 4 or 6), position of axis (x, y in Å).
  (Ignored by the non-symmetrised program version.)

``sm: f f``
  Mirror plane: direction of the plane in the surface (x, y), one line for each plane. Mirror planes
  cannot be combined with ``sr:``, see :ref:`bul_symmetry`. (Ignored by the non-symmetrised program
  version.)

``vr: f``
  Real part of optical potential (in eV). It is negative. It can also change with the energy, see
  :ref:`bul_potential_energy`.

``vi: f``
  Imaginary part of optical potential (in eV). It is positive.

``po: <phasestring> f f f c c c f {f f}``
  Atom parameters in overlayer (super structure unit cell):

  ``<phasestring>``: Name of phase shift file. It can either be specified by the full
  path (starting with a leading slash ``/``) or by the file name body (no leading ``/``)
  which will then be expanded into ``CLEED_PHASE/<phasestring>.phs`` by using the
  environment variable ``CLEED_PHASE``.

  If ``CLEED_PHASE = /home/CLEED/PHASE`` in the current example, the input of ``O_H2O``
  is equivalent to ``/home/CLEED/PHASE/O_H2O.phs``.

  Several elements on one site: ``Cu_BVH*0.3+Ni_BVH*0.7``, see :ref:`mixed_sites`. (Not in the printed manual.)

  ``f f f``: atom position x, y, z (in Å).

  ``c c c f {f f}``: three character specifier for input of vibrational displacements. Without it
  the atom does not vibrate. See also :ref:`displacements`.

  ``dmt f f {f}``: input of Debye temperature (:math:`\Theta_D` in K), mass (in amu),
  temperature (T in K). Without the temperature the last one before is used, also that of an atom which
  the program does not need, or 300 K. Write the temperature for each atom, then nothing can go wrong. (The printed manual calls
  this input ``dtm`` and gives the wrong sequence temperature, mass. The programs do not know ``dtm``: the atom does
  not vibrate, and there is a warning.) From these values the isotropic radial root mean square displacement

  .. math::

     \sqrt{\langle \Delta r^2 \rangle} = \sqrt{\frac{9 \hbar^2}{m k_B \Theta_D}
     \left[ \frac{1}{4} + \left( \frac{T}{\Theta_D} \right)^2
     \int_0^{\Theta_D / T} \frac{x}{e^x - 1} \, dx \right]}

  will be calculated and used inside the program. For high temperatures this is

  .. math::

     \sqrt{\langle \Delta r^2 \rangle} \approx \sqrt{\frac{9 \hbar^2 T}{m k_B \Theta_D^2}}\, .

  ``dr1 f``: input of radial root mean square displacement in Å.

  .. math::

     \sqrt{\langle \Delta r^2 \rangle} = \sqrt{\langle \Delta x^2 \rangle +
     \langle \Delta y^2 \rangle + \langle \Delta z^2 \rangle}

  ``dr3 f f f``: separate input of root mean square displacements along the coordinates
  :math:`\sqrt{\langle \Delta x^2 \rangle}`, :math:`\sqrt{\langle \Delta y^2 \rangle}`, and
  :math:`\sqrt{\langle \Delta z^2 \rangle}` in Å. From these values the average radial
  root mean square displacement :math:`\sqrt{\langle \Delta r^2 \rangle}` (see above) will
  be calculated and used as isotropic displacement inside the program, thus the inputs
  ``dr1 0.0866`` and ``dr3 0.05 0.05 0.05`` are equivalent.

  ``nd3 f f f``: separate input of root mean square displacements along the coordinates
  :math:`\sqrt{\langle \Delta x^2 \rangle}`, :math:`\sqrt{\langle \Delta y^2 \rangle}`, and
  :math:`\sqrt{\langle \Delta z^2 \rangle}` in Å (only non-symmetric version). The
  displacements are used in order to set up a non-diagonal atomic t-matrix which is used
  in the program.

``pb: <phasestring> f f f c c c f {f f}``
  Atom parameters in bulk layers ((1 x 1) unit cell); for syntax see ``po``.

``ei: f``
  First energy in energy loop for which intensities are calculated (in eV).

``ef: f``
  Upper limit of the energies in the loop (in eV). In Table 8.1 the last energy is 260 eV.

``es: f``
  Energy step in loop (in eV).

``it: f``
  Polar angle of incidence with respect to surface normal (:math:`0^\circ \le \theta < 90^\circ`). The
  symmetrised program version only accepts 0.

``ip: f``
  Azimuthal angle of incidence with respect to x-axis (:math:`0^\circ \le \varphi < 360^\circ`).

``ep: f``
  Epsilon: criterion for convergence of the lattice sums. It also determines the number of beams
  between the layers, see :ref:`bul_accuracy`. (Layer doubling has its own fixed limit.)

``lm: n``
  Maximum angular momentum quantum number (:math:`l_{\max}`).

The number of overlayer atoms specified by ``po:`` must be exactly the same as the number of
atoms within one two-dimensional overlayer unit cell given by the overlayer matrix. However, they can
lie in different unit cells. The bulk atoms specified by ``pb:`` must be exactly those within the topmost
three-dimensional bulk unit cell specified by ``a1``, ``a2``, and ``a3``. All overlayer atoms must have
larger z coordinates than the top-most bulk atom. The vertical distance between the top-most bulk atom and
the bottom-most overlayer atom should be at least 1.5 Å. The results are inaccurate for shorter
distances, and the program prints a warning. :ref:`close_layers` shows how to avoid this.

8.2 Separate bulk and overlayer parameter input
------------------------------------------------

If the parameter input is split into two files, all parameters except for the overlayer atom
parameters are read from the bulk parameter input file specified by the ``-b`` option. The
overlayer atom parameters (``po:``) are read from the parameter input file (``-i``). The
two files corresponding to the above example of :math:`p(\sqrt{3} \times \sqrt{3})` H2O / Ru(0001)
are shown in Tables 8.2 and 8.3.

This way of input is used within the automated search where only the optimised ``po:``
parameters are supplied by the search program whereas the unchanged parameters are read
from a separate bulk file provided by the user. (The search program makes a copy of the bulk file for each step. If
it varies the angles of incidence, ``it:`` and ``ip:`` are different in the copy.)

.. code-block:: text

   # sample bulk geometry input file
   c: Ru(0001) + p(r3xr3)
   # bulk unit cell parameters
   a1: 1.3525 -2.3426 0.0000
   a2: 1.3525 2.3426 0.0000
   a3: 0.0000 0.0000 -4.2800
   # superstructure matrix
   m1: 2. 1.
   m2: -1. 1.
   # symmetry
   sr: 3 0.0 0.0
   # bulk layers:
   pb: /home/CLEED/PHASE/Ru.phs 0.0000 -1.5617 0.0000 dmt 400. 101. 200.
   pb: /home/CLEED/PHASE/Ru.phs 0.0000 0.0000 -2.1400 dmt 400. 101. 200.
   # NON-GEOMETRIC PARAMETERS:
   # optical potentials
   vr: -13.00
   vi: 4.50
   # energies
   ei: 32.
   ef: 260.1
   es: 4.
   # angles of incidence
   it: 0.
   ip: 0.
   # epsilon, lmax
   ep: 1.e-4
   lm: 8

Table 8.2: Sample bulk input file for any p(sqrt(3) x sqrt(3)) Ru(0001). The printed manual does not
show the two ``pb:`` lines, but the bulk atoms are only read from this file.

.. code-block:: text

   # sample overlayer geometry input file
   c: Ru(0001) + p(r3xr3)-20
   # Overlayers:
   # O atoms on top of Ru atoms
   po: O_H2O 2.7050 0.0000 4.3100 dr3 0.05 0.05 0.05
   po: O_H2O 1.3525 2.3426 4.1900 dr3 0.05 0.05 0.05
   # Ru atoms of the first layer
   po: /home/CLEED/PHASE/Ru.phs 0.0000 0.0000 2.0400 dr1 0.0707
   po: /home/CLEED/PHASE/Ru.phs 2.7050 0.0000 2.0500 dr1 0.0707
   po: /home/CLEED/PHASE/Ru.phs 1.3525 2.3426 2.1100 dr1 0.0707

Table 8.3: Sample overlayer input file for p(sqrt(3) x sqrt(3)) (H2)O / Ru(0001).

8.3 Phase shifts input
----------------------

The energy dependent atomic phase shifts :math:`\delta_l(E)` are read from the files
specified in the atom parameter sets (``po:`` and ``pb:``). These files have the format as
shown in Table 8.4.

.. code-block:: text

   40 9 neng, lmax (Ru, m= 101)
   0.5000
   2.2748 -0.3054 -0.5527 0.0180 0.0007 0.0000 0.0000 0.0000 0.0000 0.0000
   1.0000
   1.8705 -0.5465 -0.6358 0.1689 0.0115 0.0009 0.0001 0.0000 0.0000 0.0000
   1.5000
   1.5527 -0.7538 -0.7190 0.5972 0.0497 0.0056 0.0005 0.0000 0.0000 0.0000
   2.0000
   1.2909 -0.9420 -0.7769 1.1747 0.1270 0.0190 0.0024 0.0003 0.0000 0.0000
   ...
   19.0000
   -1.2839 -3.0896 -1.8887 2.6390 1.6041 1.0384 0.6948 0.4697 0.3216 0.2165
   19.5000
   -1.3173 -3.1180 -1.9057 2.6399 1.6129 1.0490 0.7059 0.4795 0.3300 0.2243
   20.0000
   -1.3499 -3.1458 -1.9223 2.6407 1.6212 1.0593 0.7166 0.4891 0.3382 0.2319

Table 8.4: Sample phase shifts input file for Ru.

The first line specifies the number of energy values and the maximum angular momentum
quantum number :math:`l_{\max}` for which phase shifts are stored in the file. The third word can be the unit of the
energies, ``eV`` or ``Ry``. The rest of the first line is treated as comment and ignored by the program. The rest of the
file consists of pairs of lines containing the energy value (in Hartree, 27.2 eV, if there is no unit) in the first and
the phase shifts :math:`\delta_l` in radians (in the order :math:`l = 0, 1, 2, \ldots, l_{\max}`) for this energy in the
second line. The energies are measured from the inner potential. The phase shifts are either separated by
blanks or by ``-`` which is interpreted as sign of the following number.

Inside the program the phase shifts are interpolated for each energy of the I-V curve or
extrapolated, respectively, when the I-V curve surpasses the energy range of the input
file. It is, however, not extrapolated to energies below the lowest energy value in the input
list: the program stops with an error. See :ref:`phase_shift_file`.
