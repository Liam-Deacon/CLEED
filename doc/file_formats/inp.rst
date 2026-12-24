.. _input_file:

****************************
``*.inp`` (search input)
****************************

Purpose
=======

``.inp`` files contain the start geometry of the overlayer and the settings of the search for
:ref:`csearch`. :ref:`cleed` can read the same file with the option ``-i``: it only uses the atoms
(``po``) and ignores the other lines with the warning "could not interpret line". The program
:ref:`latt` can write the positions of the atoms, but it needs all three lattice vectors ``a1``, ``a2`` and ``a3`` in the
same file.

The rules for the lines are in :ref:`keyword_rules`. :ref:`csearch` first reads the lattice and the angles from the
:file:`*.bul` file, then this file. Values in this file have priority for the search, but
the LEED program takes the lattice from the :file:`*.bul` file. The angles ``it`` and ``ip`` of this file are also used
for the LEED calculation.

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
     - ``.bul`` file
     - Superstructure matrix, see :ref:`file_format_conventions`. One of the two files must contain ``m1`` and ``m2`` (or
       ``b1`` and ``b2``) if ``sr`` is used, also for (1×1). Otherwise the program stops: "number of atoms does not match
       with symmetry".
   * - ``b1:``, ``b2:``
     - x y, in Å
     - from ``m1``, ``m2``
     - Lattice vectors of the superstructure.
   * - ``po:``
     - name x y z [displacement]
     - mandatory, at least one
     - Atom of the superstructure cell: name of the :ref:`phase shift file <phase_shift_file>`, start position
       in Å, and optionally ``dr1``, ``dr3`` or ``dmt`` with their values, see
       :ref:`displacements`. ``dr3`` and ``dmt`` are converted to ``dr1``. The search does not vary the
       displacements. If the phase shift file does not exist, the LEED program stops, and so does the
       search.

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
     - Range of z for the atoms in ``po``. **Always give it.** Without this line the penalty for the
       geometry is infinite and the search has no useful result. An atom out of the range increases the
       R factor.
   * - ``rm:``
     - name r, in Å
     - 0
     - Minimum radius of all atoms with this name in ``po``. Distances to the atoms of the bulk file are not
       checked. If the distance of two atoms is less than the sum of
       their radii, a penalty is added to the R factor. If the line is missing for a name, the radius is 0,
       with a warning. One line for each name.
   * - ``sz:``
     - 0 or 1
     - 0
     - 0: vary x, y and z. 1: vary z only. A line without a number means 1.
   * - ``sr:``
     - n x y
     - ``1 0 0``
     - Rotation axis: *n* is 2, 3 or 4, x and y are its position in Å. Atoms which are equivalent by
       this axis are moved together. Atoms on the axis are only moved along z. All equivalent
       atoms must be in the file, otherwise the program stops: "number of atoms does not match with symmetry".
       ``n = 6`` stops with the same message if there are six equivalent atoms.
   * - ``sm:``
     - four numbers
     - none
     - Mirror plane. It is read but has **no effect** in the search.
   * - ``sa:``
     - 0 or 1
     - 0
     - 1: also vary the polar and the azimuthal angle of incidence. A line without a number means 1. The :file:`*.bul`
       file must contain the lines ``it:`` and ``ip:``, because the new angles are written into these lines. Without
       them the angles have no effect, without a message.
   * - ``it:``, ``ip:``
     - degrees
     - ``.bul`` file, 0
     - Angles of incidence for the LEED calculation. They replace those of the :file:`*.bul` file if it has lines
       ``it:`` and ``ip:``, also without ``sa: 1``, and are rounded to 0.01. With ``sa: 1`` they are the start values.
   * - ``spn:``
     - integer
     - none
     - Number of parameters which are chosen by hand with ``spp:``. Then ``sr``, ``sm`` and ``sz`` are
       ignored. It must be before the first ``spp:`` line.
   * - ``spp:``
     - atom x|y|z c1 c2 ...
     - 0
     - Coefficients of the parameters for one coordinate of one atom:
       :math:`z = z_0 + c_1 p_1 + c_2 p_2 + \ldots`. The atoms are counted from 0 in the sequence of the
       ``po:`` lines, and ``-`` means the last ``po:`` line before. Coordinates without a line are fixed. The
       number of the atom is not checked.
   * - ``rft:``, ``rfr:``
     - text, number
     - none
     - Type and range for the R factor. They are read but have **no effect**. See
       :ref:`csearch_rfactor` for the way which works.

Other keys (for example ``a3``, ``c``, ``vr``) are ignored with a warning. The keys ``il``, ``nl`` and
``uc`` are for :ref:`latt`.

The step of the first simplex, the method and the number of evaluations are not in this file but in
the :ref:`options <csearch_options>`.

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
