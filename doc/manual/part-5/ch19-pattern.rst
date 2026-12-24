Chapter 19: Patt - LEED Pattern Simulation
===========================================

.. note::
   The printed manual contains only the title of this chapter. The text was written later and
   compared with the program ``patt`` of December 2026.

The program ``patt`` (in old versions ``pattern``) simulates LEED diffraction patterns for given surface
structures, allowing visualization of expected spot positions and symmetry
before performing full I-V calculations.

.. _ch19-overview:

19.1 Overview
-------------

LEED pattern simulation is an essential first step in surface structure analysis.
Before investing computational resources in I-V calculations, it is valuable to:

1. Verify that the proposed surface structure produces the observed
   diffraction pattern symmetry
2. Identify beam indices for experimental I-V curves
3. Understand the relationship between real-space and reciprocal-space
   lattice vectors

``patt`` calculates the spot positions in reciprocal space from the lattice vectors
of the surface and from the superstructure matrices of the domains. It draws them
with their indices into a PostScript or SVG file. It does not calculate intensities.

.. _ch19-theory:

19.2 Theoretical Background
---------------------------

LEED spots appear at positions where the Laue condition is satisfied:

.. math::

   \mathbf{k}_{\parallel,\text{out}} - \mathbf{k}_{\parallel,\text{in}} = \mathbf{G}_{hk}

where :math:`\mathbf{G}_{hk} = h\mathbf{a}^* + k\mathbf{b}^*` is a surface
reciprocal lattice vector.

For a reconstructed or overlayer structure with superstructure matrix :math:`M`:

.. math::

   \begin{pmatrix} \mathbf{a}_s \\ \mathbf{b}_s \end{pmatrix} = M 
   \begin{pmatrix} \mathbf{a}_b \\ \mathbf{b}_b \end{pmatrix}

the pattern shows both substrate spots and fractional-order spots from the
superstructure.

.. _ch19-usage:

19.3 Usage
----------

.. code-block:: bash

   patt -i <input_file> [<input_file> ...] [-o <output_file>] [OPTIONS]

The input file has its own format, it is not the input file of the LEED programs. This
one describes a (√3 × √3)R30° structure on a (111) surface
(``examples/patt/fcc111.r3.patt``):

.. code-block:: none

   # input file for pattern
   c (r3 x r3) R30
   1.0 -1.732     a1
   1.0  1.732     a2
   2.5         radius
   1            No of domains
     1   2  M1
    -2  -1  M1

Rotated and mirrored domains need one line each, for example ``R120`` or ``Sy``.
:ref:`patt` describes all options and the input file.

.. _ch19-output:

19.4 Output
-----------

The figure shows all spots inside of the circle with the radius of the input file. The
unit is the longest reciprocal lattice vector of the substrate. The figure does not
depend on the energy. On a real screen the spots move to the centre when the energy
increases, and new spots appear at the edge.

The large spots belong to the substrate. The small spots belong to the superstructure,
with another symbol and another colour for each domain. Their indices are fractions of
the substrate vectors, for example ``1/3, 1/3``.

.. _ch19-alternatives:

19.5 Modern Alternatives
------------------------

The graphical program :ref:`patt-gui <graphical_programs>` of CLEED reads the same input
files and shows the pattern in a window. The standalone program **LEEDpat** provides
enhanced functionality:

- Interactive graphical display
- Multiple domains and rotational symmetry
- Export to various image formats
- Available at: https://www.fhi.mpg.de/958975/LEEDpat4

.. seealso::

   - :doc:`../part-1/ch02-leed-pattern` for LEED pattern theory
   - :doc:`ch20-lesen` for extracting I-V curves from experimental data

