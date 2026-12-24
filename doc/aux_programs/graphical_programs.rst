.. _graphical_programs:

==================
Graphical programs
==================

CLEED has two small programs with windows. Neither is needed for a calculation: they draw a
diffraction pattern and write a lattice.

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Program
     - Purpose
   * - ``patt-gui``
     - Draws the positions of the diffraction spots of a surface with a superstructure.
   * - ``latt-gui``
     - Calls :ref:`latt <latt>` to write the atoms of a crystal cut along a chosen plane.

Building them
=============

They need `Qt <https://www.qt.io>`_ 6 or 5 and are left out unless you ask for them:

.. code-block:: sh

   # Debian, Ubuntu
   sudo apt-get install qt6-base-dev libqt6svg6-dev    # in newer releases qt6-svg-dev
   # macOS
   brew install qt

   cmake -S . -B build -DWITH_QT=ON
   cmake --build build
   build/src/patt-gui/patt-gui

The build with Qt 6 is tested on Linux for every change, the one with Qt 5 is not. If no Qt is found,
CMake prints a warning and builds everything else.

Diffraction pattern: ``patt-gui``
=================================

.. figure:: ../_static/figures/patt_gui.png
   :width: 80%
   :alt: Window of patt-gui with the spots of a surface with a (√3 × √3)R30° superstructure.

   The file ``examples/patt/fcc111.r3.patt``. Large labels are the spots of the clean surface, small
   labels with fractions the additional spots of the superstructure.

*File, Open* reads a description of the pattern, for example one of the files in ``examples/patt``.
Lines which start with ``#`` or ``c`` are comments:

.. code-block:: none

   # input file for pattern
   c (r3 x r3) R30
   1.0 -1.732     a1               first lattice vector of the clean surface
   1.0  1.732     a2               second lattice vector
   2.5         radius              used by patt only
   1            No of domains
     1   2  M1                     superstructure matrix, first row
    -2  -1  M1                     second row

With more domains, each one is either a further matrix, or one line for a rotation or mirror line of the domain
*before* it: ``R120`` rotates by 120°, ``Sx`` and ``Sy`` mirror at the x and y axis. This describes the three domains of
a (2 × 1) structure on a (0001) surface (``examples/patt/hcp001.2x1.patt``):

.. code-block:: none

   3         No of domains
     2  0  M1
     0  1  M1
   R120
   R120

*Edit, Save* writes the visible part as ``bmp``, ``jpg``, ``pdf``, ``png`` or ``svg``. The ending of the name selects the
format. ``tif`` needs the package with further image formats of Qt (``qt6-image-formats-plugins`` in Debian and Ubuntu).
*Edit, Copy* puts the picture on the clipboard.

- A superstructure is incommensurate if its matrix has fractions. Then the spots of multiple scattering are added around
  each spot of the clean surface.
- The spots are drawn in a circle around the specular spot. With a large unit cell the circle of the superstructure is
  smaller, because at most 10,000 spots of all domains are drawn.
- With 0 domains only the spots of the clean surface are drawn.
- *Export* and the slider with *Radius* and *eV* have no effect yet.

Lattice: ``latt-gui``
=====================

.. figure:: ../_static/figures/latt_gui.png
   :width: 40%
   :alt: Window of latt-gui with Miller indices, lattice constants and the crystal structure.

   The atoms of a (111) surface of nickel.

1. *Model* is the name of the element, for example ``Ni``. Without a name the atoms are called ``C``.
2. Enter the Miller indices of the surface, the lattice constants in Å and the crystal structure. Or select *Input
   file* and choose a ``.bul`` file, which describes the crystal completely.
3. *Limit (d)* is only needed for some surfaces with high indices, such as (7 7 2), if ``latt`` asks for a larger
   displacement. Try 40. It is the length of the longest lattice vector which ``latt`` tries for the unit cell of the
   surface, in units of the shortest one, and has no effect below 10.
4. Choose the *Output* file and press *Generate*.

The result is an ``.xyz`` file, which programs such as Jmol, VESTA and Ovito open, and a second file with the ending
``.xyz.inf`` with the distances of the layers. If :ref:`latt <latt>` reports an error, the window shows it, and
existing files stay as they are. *Jmol script* adds commands for Jmol to the file. This makes a second comment line,
which other programs may not understand.

``latt-gui`` uses the program ``latt`` which you chose with the button beside *Model*. Without a choice it looks in its own
folder, then on the search path (``PATH``), and otherwise asks.

Older programs in Python
========================

``src/cleed-gui`` and ``src/mkiv-gui`` were written for Python 2 and PyQt4, which are no longer
maintained. They are kept for reference, and are neither built nor tested. Whether they are moved to
Qt 6 or replaced is discussed in `issue 9 <https://github.com/Liam-Deacon/CLEED/issues/9>`_.
