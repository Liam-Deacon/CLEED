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

They need `Qt <https://www.qt.io>`_ and are left out unless you ask for them:

.. code-block:: sh

   # Debian, Ubuntu
   sudo apt-get install qt6-base-dev libqt6svg6-dev
   # macOS
   brew install qt

   cmake -S . -B build -DWITH_QT=ON
   cmake --build build
   build/src/patt-gui/patt-gui

CMake looks for Qt 6 first, then Qt 5, then Qt 4. The build with Qt 6 is tested on Linux for every
change. If no Qt is found, CMake prints a warning and builds everything else.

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

Further lines describe rotated (``R90``) or mirrored (``Sy``) domains. *Edit, Save* writes the visible part as ``bmp``, ``jpg``, ``pdf``, ``png``, ``svg`` or ``tif``, chosen by the ending of the
name. *Edit, Copy* puts it on the clipboard.

The slider with *Radius* and *eV* below the drawing has no effect yet. A superstructure with a large
cell has very many spots, and opening it can take a minute.

Lattice: ``latt-gui``
=====================

.. figure:: ../_static/figures/latt_gui.png
   :width: 40%
   :alt: Window of latt-gui with Miller indices, lattice constants and the crystal structure.

   The atoms of a (111) surface of nickel.

Enter the Miller indices of the surface, the lattice constants in Å and the crystal structure, or
select *Use input file* and choose a ``.bul`` file. *Generate* writes the atoms as an ``.xyz`` file, which
programs such as Jmol, VESTA and Ovito open. If :ref:`latt <latt>` reports an error, the window shows
it.

``latt-gui`` looks for ``latt`` in its own folder and then on the search path (``PATH``), and
otherwise asks. The button beside *Model* selects another one.

Older programs in Python
========================

``src/cleed-gui`` and ``src/mkiv-gui`` were written for Python 2 and PyQt4, which are no longer
maintained. They are kept for reference, and are neither built nor tested. Whether they are moved to
Qt 6 or replaced is discussed in `issue 9 <https://github.com/Liam-Deacon/CLEED/issues/9>`_.
