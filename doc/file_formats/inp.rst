.. _input_file:

****************************
``*.inp`` (search input)
****************************

Purpose
=======

``.inp`` files contain the start geometry of the overlayer and the settings of the search for
:ref:`csearch`. :ref:`cleed` can read the same file with the option ``-i``: it only uses the atoms
(``po``) and ignores the other lines, some of them with the warning "could not interpret line". The program
:ref:`latt` can write the positions of the atoms, but it needs all three lattice vectors ``a1``, ``a2`` and ``a3`` in the
same file.

The rules for the lines are in :ref:`keyword_rules`. :ref:`csearch` first reads the lattice and the angles from the
:file:`*.bul` file, then this file. Values in this file have priority for the search, but
the LEED program takes the lattice from the :file:`*.bul` file. So leave out the lattice here, or write the same one:
there is a warning if the two lattices are different. The angles ``it`` and ``ip`` of this file are also used
for the LEED calculation. The settings ``rm``, ``zr``, ``sz``, ``sa``, ``spn``, ``spp``, ``rft`` and ``rfr`` have no
effect in the :file:`*.bul` file, there is a warning for each.

Lattice and atoms
=================

.. list-table::
   :header-rows: 1
   :widths: 14 26 16 44

   * - Key
     - Values
     - Default
     - Meaning, wrong values
   * - ``a1:``, ``a2:``
     - x y [z], in Å
     - ``.bul`` file
     - Lattice vectors of the (1×1) surface unit cell.
   * - ``m1:``, ``m2:``
     - two numbers each
     - ``.bul`` file, or ``1 0`` and ``0 1``
     - Superstructure matrix, see :ref:`file_format_conventions`. Without these lines in both files the cell is (1×1),
       as in the LEED program. The LEED program only reads them from the :file:`*.bul` file.
   * - ``b1:``, ``b2:``
     - x y, in Å
     - from ``m1``, ``m2``
     - Lattice vectors of the superstructure.
   * - ``po:``
     - name x y z [displacement]
     - mandatory, at least one
     - Atom of the superstructure cell: name of the :ref:`phase shift file <phase_shift_file>`, start position
       in Å, and optionally ``dr1``, ``dr3``, ``nd3`` or ``dmt`` with their values, see
       :ref:`displacements`. ``dr3`` and ``dmt`` are converted to ``dr1``. Another word is an error, and a comment directly
       behind the position must begin with ``#``. The search does not vary the
       displacements. If the phase shift file does not exist, the LEED program stops, and so does the
       search. The name can have at most 255 characters. Several elements on one site, for example
       ``Cu_BVH*0.3+Ni_BVH*0.7``: see :ref:`mixed_sites`.

The lowest atom should be at least 1.5 Å above the highest atom of the :file:`*.bul` file, see :ref:`close_layers`.

.. _inp_search:

Settings of the search
======================

.. list-table::
   :header-rows: 1
   :widths: 14 26 16 44

   * - Key
     - Values
     - Default
     - Meaning, wrong values
   * - ``zr:``
     - z_min z_max, in Å
     - none
     - Range of z for the atoms in ``po``. The line is **mandatory**, without it the program stops. An atom out of the
       range increases the R factor by :math:`(10\, d / z_\mathrm{limit})^2 / N`, where *d* is the distance to the
       limit and *N* the number of atoms in ``po``. For limits below 0.01 Å, for example 0, 1 Å is used instead of
       :math:`z_\mathrm{limit}`. The start positions must be in the
       range or near to it. If the search finds no geometry with a penalty up to 1, the program stops with an error,
       see :ref:`search_files`. The result can be a little outside of the range, see ``rg`` in the log file.
   * - ``rm:``
     - name r, in Å
     - 0
     - Minimum radius of all atoms with this name in ``po``. If the distance of two atoms is less than the sum of
       their radii, also between different unit cells, a penalty is added to the R factor. Distances to the atoms of
       the bulk file, and of an atom to its own images in the next cells, are not checked. If the line is missing for a name, the radius is 0,
       with a warning. One line for each name. The name and a number are necessary.
   * - ``sz:``
     - 0 or 1
     - 0
     - 0: vary x, y and z. 1: vary z only. A line without a number means 1.
   * - ``sr:``
     - n x y
     - ``1 0 0``
     - Rotation axis: *n* is 1 (no axis), 2, 3, 4 or 6, x and y are its position in Å. Atoms which are equivalent by
       this axis are moved together. The superstructure lattice must have this axis, too. Atoms on an axis are only
       moved along z. This is also true for the other axes of
       the cell, for example the twofold axis in the middle between two fourfold axes. All equivalent
       atoms must be in the file, otherwise the program stops: "number of atoms does not match with symmetry". The
       message contains the number of the atom and the position where its partner is missing. See
       :ref:`inp_accuracy` for the number of decimals.
   * - ``sm:``
     - four numbers
     - none
     - Mirror plane. It is read but has **no effect** in the search.
   * - ``sa:``
     - 0 or 1
     - 0
     - 1: also vary the polar and the azimuthal angle of incidence. A line without a number means 1. The :file:`*.bul`
       file must contain the lines ``it:`` and ``ip:``, because the new angles are written into these lines. Without
       them the program stops. Geometries with an angle ``it`` of 90 degrees or more are not calculated, they only get a
       penalty. If a measured beam does not exist with an angle, this angle is wrong. The search goes on, and the R factor
       of this geometry gets 10 for each such beam, or a part of 10 if the beam only exists at a part of the measured
       energies, see :ref:`crfac_lost`. The program in :envvar:`CSEARCH_RFAC` must have the option ``-l`` of
       :ref:`crfac` for this. ``caoi_rfac`` does not have it, because it does not use these angles.
   * - ``it:``, ``ip:``
     - degrees
     - ``.bul`` file, 0
     - Angles of incidence for the LEED calculation. They replace those of the :file:`*.bul` file, also without
       ``sa: 1``. With ``sa: 1`` they are the start values. ``it`` must be between -89.995 and 89.995,
       and ``ip`` between -3600 and 3600. See :ref:`inp_angles` for the lines of the :file:`*.bul` file.
   * - ``spn:``
     - integer
     - none
     - Number of parameters which are chosen by hand with ``spp:``, at most 1000. Then ``sr``, ``sm`` and ``sz`` are
       ignored. It must be before the first ``spp:`` line. 0 is the same as no line, but then ``spp:`` is an error.
   * - ``spp:``
     - atom x|y|z c1 c2 ...
     - 0
     - Coefficients of the parameters for one coordinate of one atom:
       :math:`z = z_0 + c_1 p_1 + c_2 p_2 + \ldots`. The atoms are counted from 0 in the sequence of the
       ``po:`` lines, and ``-`` means the last ``po:`` line before. The ``po:`` line of the atom must be before.
       Coordinates without a line are fixed, and coefficients which are not given are 0. More coefficients than ``spn``
       have no effect. Other text behind the numbers is an error, except a comment with ``#``, ``!`` or ``;``.
   * - ``rft:``
     - ``r1``, ``r2``, ``rb``, ``rp`` or ``rs``
     - ``rp``
     - Type of the R factor, see :ref:`crfac_types`. Capital letters are allowed, and only the first two characters are
       used, as for ``crfac -r``: ``rpe`` means ``rp``. Another text is an error.
   * - ``rfr:``
     - number, in eV
     - 10
     - Largest energy shift between the curves in both directions. ``rfr: 7`` means shifts from -7 to 7 eV. The step is
       always 0.25 eV, and the shifts are multiples of it: ``rfr: 7.1`` also means -7 to 7 eV. With a value below 0.25
       the curves are only compared without a shift.

Other keys (for example ``a3``, ``c``, ``vr``) are ignored with a warning. The keys ``il``, ``nl`` and
``uc`` are for :ref:`latt`.

The step of the first simplex, the method and the number of evaluations are not in this file but in
the :ref:`options <csearch_options>`.

.. _inp_accuracy:

Accuracy of the positions
-------------------------

With ``sr:`` the program checks all rotations of all atoms. At the place where a rotation puts an atom there must be an
atom with the same name and the same z (to 0.001 Å). It may be 0.03 Å away from the exact position. If a rotation moves
an atom by 0.03 Å or less, the atom is on an axis. The rotation must also put the lattice of the superstructure on
itself. Here 1 % of the length of the vectors is allowed.

**Write at least three decimals** for ``a1``, ``a2``, the positions and the axis. The superstructure matrix multiplies the
rounding errors of ``a1`` and ``a2``. In a test with random structures, 180 for each number of decimals, the symmetry of all
was accepted with three and with six decimals. With two decimals, 19 of 60 structures with small matrices and 48 of 60 (5×5)
structures were refused.

The search moves equivalent atoms by exactly equivalent steps. It does not correct the start positions, so better values
in the file are also better for the result.

Two atoms with the same name which are less than 0.09 Å apart, also in the next cell, are an error, with or without
``sr:``. Usually an atom was written twice.

.. _inp_angles:

Lines of the bulk file for the angles
-------------------------------------

The search writes the angles into the lines ``it:`` and ``ip:`` of the :file:`*.bul` file. A line which does not exist there
cannot be changed, so the program stops if a necessary line is missing:

.. list-table::
   :header-rows: 1
   :widths: 70 30

   * - Angles in the :file:`*.inp` file (or in the :file:`*.bul` file)
     - Necessary line in :file:`*.bul`
   * - Both are 0
     - none
   * - ``it`` is not 0
     - ``it:``
   * - ``ip`` is not 0
     - ``ip:``
   * - ``it`` is negative. The search writes the positive angle and adds 180 degrees to ``ip``.
     - ``it:`` and ``ip:``
   * - ``sa: 1``
     - ``it:`` and ``ip:``

Examples
========

Small search
------------

Copy :file:`examples/models/nicu` to a new directory, save this as :file:`demo.inp`, and copy
:file:`Ni111_Cu.bul` to :file:`demo.bul` and :file:`Ni111_Cu.ctr` to :file:`demo.ctr`. The search
has two parameters, z of Cu and z of Ni, because each atom is on a threefold axis (the axis through the origin is
repeated by the lattice):

.. code-block:: none

   # Cu layer on Ni(111), one variable layer of Ni
   # lattice, the same as in demo.bul
   a1:  1.2450 -2.1564  0.0000
   a2:  1.2450  2.1564  0.0000
   m1:  1. 0.
   m2:  0. 1.
   # start geometry
   po: Cu_BVH  0.0000  0.0000  4.0660  dr3 0.025 0.025 0.025
   po: Ni_BVH  1.2450  0.7188  2.0330  dr3 0.025 0.025 0.025
   # minimum radii and range of z
   rm: Cu_BVH  0.90
   rm: Ni_BVH  0.90
   zr: 1.50  5.00
   # all coordinates, threefold axis
   sz: 0
   sr: 3  0.0  0.0

Start it with (see :ref:`csearch_examples` for the environment)::

    csearch -i demo.inp -d 0.03 --max-evals 50

Parameters chosen by hand
-------------------------

The first parameter shifts both layers, the second one only the Cu atom:

.. code-block:: none

   # Cu layer on Ni(111), parameters chosen by hand
   a1:  1.2450 -2.1564  0.0000
   a2:  1.2450  2.1564  0.0000
   po: Cu_BVH  0.0000  0.0000  4.0660  dr1 0.0433
   po: Ni_BVH  1.2450  0.7188  2.0330  dr1 0.0433
   rm: Cu_BVH  0.90
   rm: Ni_BVH  0.90
   zr: 1.50  5.00
   # parameter 1: common shift of both layers, parameter 2: distance Cu-Ni
   spn: 2
   spp: 0 z  1. 1.
   spp: 1 z  1. 0.

Surface and overlayer overview (schematic)
==========================================

.. figure:: /_static/figures/ni111_surface_slab.svg
   :alt: Schematic Ni(111) slab used by the Ni111_2x2O example.
   :width: 70%

   Side-view schematic of the Ni(111) slab referenced by
   :ref:`inp_example_nio` and paired with the bulk input in
   :ref:`bul_example_nicu`. See `Nickel`_ and `Miller index`_ for context.

.. figure:: /_static/figures/ni111_2x2o_overlayer.svg
   :alt: Schematic 2x2 oxygen overlayer for Ni111_2x2O.
   :width: 70%

   Top-view schematic of a 2x2 O overlayer on Ni(111), matching the notation
   used in :ref:`inp_example_nio`. See `Oxygen`_ and `Adsorption`_ for
   background on surface ordering.

.. _inp_example_nio:

Example (from ``examples/models/nio/Ni111_2x2O.inp``)
=====================================================

.. literalinclude:: ../../examples/models/nio/Ni111_2x2O.inp
   :language: none
   :linenos:

.. _Nickel: https://en.wikipedia.org/wiki/Nickel
.. _Oxygen: https://en.wikipedia.org/wiki/Oxygen
.. _Miller index: https://en.wikipedia.org/wiki/Miller_index
.. _Adsorption: https://en.wikipedia.org/wiki/Adsorption
