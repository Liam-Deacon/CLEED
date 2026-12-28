.. _symmetry:

*********************
Symmetry of a surface
*********************

``cleed symmetry`` reads the files of a structure and finds its axes and mirror lines. It tells you

- the lines which make ``cleed_sym`` and ``csearch`` faster,
- the atoms which are probably not at the right place,
- the beams which have the same intensity, for the control file.

.. figure:: _static/figures/symmetry_elements.svg
   :width: 420
   :alt: Top view of Ni(111)-p(2x2)-O with the cell. Three threefold axes, mirror lines through them in three
         directions, and glide lines between the mirror lines.

   The example of this page, Ni(111)-p(2×2)-O. No program of CLEED needs the glide lines, so they are not printed.

A first example
===============

Go to the folder ``examples/models/nio`` and type (:ref:`Python package <python_package>`)::

    cleed symmetry Ni111_2x2O.bul Ni111_2x2O.inp

.. code-block:: none
   :name: symmetry-output

   Plane group p3m1   (tolerance 0.01 A, largest deviation 0.0000 A)
     3-fold axis   (0.0000, 0.0000), (2.4900, -1.4376), (2.4900, 1.4376)
     mirror line   through (0.0000, 0.0000), along 30.0, 90.0, 150.0 degrees

   Bulk file, for cleed_sym: 6 equal beams are calculated as one
     sm: 0.866025 0.500000
     sm: 0.000000 1.000000
     sm: -0.866025 0.500000

   Overlayer file, for csearch: 7 of 27 parameters
     spn: 7, and 19 lines spp: which --write puts into a new file

   Control file, for one kind of domain, and a result of cleed_nsym:
     ti=(0.50,0.00)+(0.00,-0.50)+(-0.50,0.50)
     ti=(0.50,-0.50)+(0.00,0.50)+(-0.50,0.00)
     ti=(1.00,-0.50)+(0.50,0.50)+(0.50,-1.00)+(-0.50,1.00)+(-0.50,-0.50)+(-1.00,0.50)
     ti=(1.00,0.00)+(0.00,-1.00)+(-1.00,1.00)
     ti=(1.00,-1.00)+(0.00,1.00)+(-1.00,0.00)
     ti=(1.50,-0.50)+(1.00,0.50)+(0.50,-1.50)+(-0.50,-1.00)+(-1.00,1.50)+(-1.50,1.00)
     ... and 4 more up to (1,1)
     A result of cleed_sym does not have all beams. Use --result FILE.res to get the sums for it.

The first line is the plane group, one of the 17 which a surface can have. All atoms of both files count, and ``a3``.
The first layer of Ni(111) alone has sixfold axes, but the layers below leave only threefold ones.

An atom may be 0.01 Å away from the exact place, ``--tolerance`` changes this. A symmetry which is too high gives wrong
intensities, one which is too low only costs time. So in doubt the command reports the lower one.

To use the result, let the command write new files::

    cleed symmetry Ni111_2x2O.bul Ni111_2x2O.inp --write Ni111_sym

:file:`Ni111_sym.bul` and :file:`Ni111_sym.inp` have the axis at the origin and all lines for the programs. No atom
moves by more than the tolerance, apart from the new origin. Your comments stay. Old lines ``sr:``, ``sm:``, ``sz:``,
``spn:`` and ``spp:`` become comments, with a warning. Files which exist are never replaced.

Faster calculations and searches
================================

**cleed_sym** calculates equal beams only once. For the files of ``--write`` it gives the same intensities as
``cleed_nsym``:

.. list-table:: One calculation, processor time in seconds
   :header-rows: 1
   :widths: 40 20 20 20

   * - Structure in ``examples/models``
     - ``cleed_nsym``
     - ``cleed_sym``
     - Difference
   * - ``nio``: 3 mirror lines, 58 energies
     - 6.1
     - 3.7
     - 7 · 10\ :sup:`-6`
   * - ``rubenz``: threefold axis, 56 energies
     - 18.3
     - 8.3
     - 2 · 10\ :sup:`-5`

This was one run of each on an Apple M4 Max which was busy with other work. Other structures and computers give other
ratios. The difference is the largest one of a beam, divided by the maximum of this beam. If the positions in the files
are rounded to four decimals, very weak beams can differ by a few percent. ``--write`` avoids this.

``cleed_sym`` knows one axis (``sr:``) or mirror lines through the origin (``sm:``), see :ref:`bul_symmetry`. It cannot
use glide lines: only 2 of 4 equal beams for p2mg and p2gg, 4 of 8 for p4gm, and nothing for pg.

**csearch** changes only 7 numbers instead of 27 in the example, and the structure keeps its symmetry. Each line
``spp:`` has the number of an atom (from 0), a coordinate, and how much each parameter moves it (:ref:`input_file`).
Remove the lines of atoms which must not move.

A structure with less symmetry can fit better, but the search cannot find it with these lines. Compare the result with a
second search without them.

Atoms which are nearly right
============================

Suppose that x of the oxygen atom is typed as 0.05 instead of 0.00. No program complains, but the intensities of (1,0),
(0,-1) and (-1,1), which should be equal, are 0.00996, 0.01108 and 0.01056 at 70 eV. The command says:

.. code-block:: none

   NEARLY p3m1, with deviations up to 0.092 A. This atom is not at the right place for it. A typing error?
     po: atom 0 (O_CO_Pendry_cs, counted from 0) is 0.050 A away from (0.0000, 0.0000, 5.2000)

It searches up to ten times the tolerance, here 0.1 Å. If more than one atom can be the wrong one, it lists all of
them. It cannot know whether the surface is really distorted.

.. _symmetry_beams:

Sums for the control file
=========================

If a rotation or reflection :math:`R` with the shift :math:`\mathbf{t}` moves the surface to itself, then at normal
incidence the amplitudes :math:`A` of the beams :math:`\mathbf{g}` and :math:`R\mathbf{g}` differ only by a phase,
also with multiple scattering (`Holland and Woodruff 1973 <https://doi.org/10.1016/0039-6028(73)90397-X>`__):

.. math::
   :label: symmetry-amplitude

   A(R\mathbf{g}) = \mathrm{e}^{-\mathrm{i}\,(R\mathbf{g})\cdot\mathbf{t}}\, A(\mathbf{g})
   \qquad\Rightarrow\qquad I(R\mathbf{g}) = I(\mathbf{g})

So their intensities are equal. A reflection at a glide line does not change the beams along this line. For each second
one of them the phase is −1, so its intensity is always 0. The command marks such beams.

**Only an exact symmetry gives exactly equal beams.** An example: a (2×1) cell with two copper atoms on nickel has a
mirror line. One of the atoms is moved up by 0.009 Å. This is within the tolerance, so the command still reports the
mirror line. But at 200 eV the beams (0.5,0) and (−0.5,0) have the intensities 0.0033 and 0.0028. The command says how
far the atoms are away from the exact symmetry if this is more than 0.001 Å. Then calculate with the files of
``--write``, which are symmetric, or use a smaller ``--tolerance``.

**Domains.** The crystal often has more symmetry than the surface. Then the same structure exists in several
directions, and the electron beam sees all of them. If their areas are equal, the measured intensity is the average
over the :math:`N` kinds:

.. math::
   :label: symmetry-domains

   I_\mathrm{exp}(\mathbf{g}) = \frac{1}{N} \sum_{n=1}^{N} I(R_n^{-1}\mathbf{g})

The lists ``ti=`` are these sums. ``crfac`` ignores a constant factor. If the areas are not equal, the lists are wrong
for your sample.

**The lists depend on the program.** ``cleed_sym`` writes only one beam of each group, and ``crfac`` leaves out beams
which are not in the result file. Give the command your result file, then each beam gets the right factor::

    cleed symmetry Ni111_sym.bul Ni111_sym.inp --result Ni111_sym.res

It also compares the intensities in this file. If beams which should be equal differ by more than 1 % of their maximum,
it prints a warning with the largest difference. For large cells, the lists have as many decimals as ``crfac`` needs to
find the right beam.

**Check a control file.** This does not change the file::

    cleed symmetry Ni111_2x2O.bul Ni111_2x2O.inp --control Ni111_2x2O.ctr

- **One complete group**: right, if all kinds of domains have the same area.
- **2 complete groups**: right only if the measured curve is the sum of all these beams.
- **INCOMPLETE**: beams of other domains are missing. Right only if your sample does not have these domains.
- **MIXES** beams which are not equivalent: probably an error in the list.

**Oblique incidence.** Only a mirror or glide line in the plane of incidence is left. The angles ``it:`` and ``ip:``
are those of the bulk file, like in the LEED programs. The lists are for one kind of domain then.

From Python
===========

.. code-block:: python

   import cleed

   surface = cleed.InputFile.read("Ni111_2x2O.inp")
   bulk = cleed.InputFile.read("Ni111_2x2O.bul")
   symmetry = cleed.find_symmetry(surface, bulk, tolerance=0.01)
   print(symmetry.group, symmetry.axes[0], symmetry.parameters)
   # p3m1 Axis(order=3, x=0.0, y=0.0) 7

   surface, bulk = symmetry.files()  # with the new lines
   curves = cleed.calculate(surface, bulk, program="cleed_sym")
   print(symmetry.text(curves))

Limits and tests
================

- Atoms with different vibrations along x and y (``nd3``) are an error. ``cleed_sym`` cannot use any ``nd3``.
- An error which all equivalent atoms have does not change the symmetry.
- With more than 50 atoms and a typing error the command can need some seconds.

The plane group was compared with `spglib <https://doi.org/10.1080/27660400.2024.2384822>`__ 2.6.0 for 1084 random
surfaces of all 17 groups: no difference. For 489 surfaces with errors close to the tolerance, all operations were
checked again with an independent program: none was wrong. For two surfaces of each group, ``cleed_nsym`` gave the same
intensity for equal beams within 0.1 %, and ``cleed_sym`` the same as ``cleed_nsym``. The sums for six kinds of domains
agree with six calculations.
