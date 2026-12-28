Chapter 17: Input files (SEARCH)
================================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 47-50), compared with the
   programs of December 2026. The complete description of the file is in :ref:`input_file`.

17.1 Parameter Input
--------------------

Table 17.1 shows an example input file for a p(1 x 1) Er / Si(111) overlayer structure.

Each parameter or set of parameters, respectively, is specified by two letters and a colon
at the beginning of a line. There can only be one parameter specifier per line. Comments are indicated by a
leading ``#``. (The LEED program also accepts ``c:``. The search program prints a warning for it and ignores the line.)

The meaning and the syntax of the parameter specifiers is (n: integer number, f: floating
point number, c: character):

``a1:``, ``a2: f f f``
  Lattice vectors of the two-dimensional (1 x 1) unit cell (x, y, z in Å). ``a1`` and ``a2`` have to
  be parallel to the surface plane.

``m1:``, ``m2: f f``
  Superstructure matrix defining the relationship between the superstructure lattice vectors ``b1`` and
  ``b2`` and the (1 x 1) lattice vectors ``a1`` and ``a2``, see :doc:`../part-2/ch08-input-files`.

  The lattice must be the same as in the bulk file ``<project>.bul``, because the LEED program only reads it
  there.

``po: <phasestring> f f f c c c f {f f}``
  Atom parameters in overlayer (superstructure unit cell): same syntax as for the LEED program, see
  :doc:`../part-2/ch08-input-files`. ``nd3`` needs ``cleed_nsym`` or ``cleed`` as the LEED program.
  Two atoms with the same name at the same place are an error.

``rm: <phasestring> f``
  Minimum radius of atoms specified by ``<phasestring>`` (the same name as in the ``po:`` lines) in Å. If the
  distance between two atoms is smaller than the
  sum of their minimum radii, an additional number is added to the actual R factor in
  order to repel the search from this un-physical geometry. Distances to the atoms of the bulk file are not
  checked.

``zr: f f``
  Z-range in Å: lowest and highest z coordinate of the atoms in the ``po:`` lines. If an atom
  exceeds this range, an additional number is added to the actual R factor in order to
  repel the search from this un-physical geometry. This line is mandatory: without it the program stops.

``sz: n``
  Variation of vertical parameters (1) or vertical and lateral parameters (0, default) in agreement
  with the specified symmetry.

``sr: n f f``
  Rotational symmetry: degree (n-fold axis, n = 2, 3, 4 or 6, or 1 for no axis), position of axis (x, y in Å). All
  equivalent atoms must be in the file, otherwise the program stops and prints the position of the missing atom. Give
  three or more decimals for the positions and the lattice vectors, see :ref:`inp_accuracy`. ``cleed_sym`` reads the symmetry from the
  bulk file, so give it there as well.

:ref:`inp_search` describes more specifiers, for example for the type of the R factor (``rft:``), the range of the
energy shifts (``rfr:``), the angles of incidence (``sa:``) and for parameters
which are chosen by hand (``spn:``, ``spp:``).

.. code-block:: text

   # input file for SEARCH
   # Si(111)-Er (1x1)
   # atomic positions according to Spence et al. Phys. Rev. B 61 (2000) 5707.
   #
   a1: 1.9162240 -3.3189974 0.0
   a2: 1.9162240 3.3189974 0.0
   #
   m1: 1. 0.
   m2: 0. 1.
   #
   # bulk: (see *.bul)
   # pb: Si 0.0 2.2126649 -0.7822951 dr3 0.05 0.05 0.05
   # pb: Si 0.0 0.0 0.0 dr3 0.05 0.05 0.05
   #
   # overlayer:
   po: Si 0.0 0.0 +2.353 dr3 0.05 0.05 0.05
   po: Si 0.0 -2.2126649 +3.153 dr3 0.05 0.05 0.05
   po: Ru 0.0 0.0 +5.453 dr3 0.05 0.05 0.05
   po: Si 0.0 +2.2126649 +7.233 dr3 0.05 0.05 0.05
   po: Si 0.0 -2.2126649 +8.053 dr3 0.05 0.05 0.05
   #
   # minimum radii:
   rm: Si 1.00
   rm: Ru 1.00
   # z range
   zr: 1.00 9.00
   # sz: 0 (xyz search), 1 (z only)
   sz: 1
   # sr: rotational axis
   sr: 3 0.0 0.0

Table 17.1: Sample parameter input file for p(1 x 1) Er / Si(111).

The atom ``Ru`` stands for erbium: phase shifts of erbium were not available, so those of ruthenium are used. The
files of this example, without the experimental curves, are in the folder ``examples/models/sier``. For all beams of
its control file, change ``ef:`` in the bulk file to 250.1, see Table 14.1 in :doc:`../part-3/ch14-rfactor-io`.

17.2 Bulk parameters
--------------------

``<project>.bul``. See :doc:`../part-2/ch08-input-files`.

17.3 R factor control file
--------------------------

``<project>.ctr``. See :doc:`../part-3/ch14-rfactor-io`.
