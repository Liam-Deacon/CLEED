.. _python_package:

**************
Python package
**************

The package ``cleed`` runs the CLEED programs from Python, for scripts and for
Jupyter notebooks. It writes the input files, starts the programs, and reads their
output. All calculations are still done by the programs, so the results are the same as
on the command line. The programs come with the package.

Installation
============

.. code-block:: console

   $ python3 -m pip install cleed

.. note::

   The first version on PyPI is in preparation. Until then use
   ``python3 -m pip install git+https://github.com/Liam-Deacon/CLEED.git``. This compiles the programs, see below.

This installs the programs too, on Linux, macOS (11 or newer) and Windows (64 bit). There is nothing to compile and to
configure, and nothing is downloaded later. On other computers, pip compiles the programs. This needs a C and a C++
compiler, but neither CMake nor libtiff: pip fetches CMake itself. In the folder of the source code,
``python3 -m pip install .`` does the same.

The programs are commands in the terminal: :ref:`cleed <cleed>`, ``cleed_nsym``, ``cleed_sym``, :ref:`csearch`,
:ref:`crfac`, :ref:`caoi_leed`, :ref:`caoi_rfac`, :ref:`latt`, :ref:`patt`, :ref:`ftsmooth` and :ref:`debye`.
:envvar:`CSEARCH_LEED` and :envvar:`CSEARCH_RFAC` are not needed: ``csearch`` starts ``cleed_nsym`` and ``crfac`` of the
package.

.. warning::

   Use a virtual environment (``python3 -m venv``) if there is already another CLEED in the same folder as Python, for
   example as root in the Docker image, where both are in ``/usr/local``. ``pip`` replaces programs with the same names
   there without a question, and ``pip uninstall cleed`` removes them.

These parts are not in the package. :ref:`Install CLEED with CMake <Installation>` if you need them:

* most phase shifts. The package only has ``Cu_BVH`` and ``Ni_BVH`` for the example, and ``Null``. All others are in the
  folder ``data/phase`` of the `source code <https://github.com/Liam-Deacon/CLEED>`_, but not all of them are checked,
  see :ref:`phase_shift_file`. Set :envvar:`CLEED_PHASE` to this folder, or to your own one.
* the examples. They are in the folder ``examples`` of the source code.
* :ref:`mkiv`, which needs libtiff.

This is enough for the examples on this page. :envvar:`CLEED_PHASE` is only needed for the last one, with oxygen:

.. code-block:: console

   $ git clone --depth 1 https://github.com/Liam-Deacon/CLEED.git
   $ export CLEED_PHASE="$PWD/CLEED/data/phase"
   $ cd CLEED/examples/models/nicu
   $ cleed_nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o Ni111_Cu.res
   $ crfac -c Ni111_Cu.ctr -t Ni111_Cu.res

.. _python_which_programs:

Which programs are used
-----------------------

``import cleed`` uses the first of these:

1. the programs in the folder ``CLEED_BIN``, if this environment variable is set. The folder of a build is possible too.
2. the programs of the package.
3. the programs in ``PATH``. This is only possible for a program which is not in the package, such as ``mkiv``. There is
   a warning, because it can belong to another version of CLEED.

The commands in the terminal are always those of the package, if the terminal finds them. If there is another CLEED in
``PATH``, the first folder counts. This command shows the version and which programs Python uses:

.. code-block:: console

   $ python3 -m cleed

A command of the package never starts a program of another CLEED only because its name was found in ``PATH``. This is
also true for ``CSEARCH_LEED=cleed_sym``, a name without a folder. With a full path or the name of another program,
``csearch`` uses the given program, and prints a message if it is not that of the package.

The phase shifts are taken from :envvar:`CLEED_PHASE` or, without this variable, from the folder ``phase`` beside the
LEED program. If you have used an older version of this package without :envvar:`CLEED_PHASE`: these were the files beside the
programs in ``PATH``, now they are the three files of the package. The message for a missing file names the folder.

On Windows, the programs can only open files whose names and folders have characters of the language which is set for
the system (its code page).

First steps
===========

Start Python in the folder of the example, ``examples/models/nicu`` (one layer of copper
on the (111) surface of nickel):

.. code-block:: python

   import cleed

   surface = cleed.InputFile.read("Ni111_Cu.inp")
   print(surface.atoms[0])              # Atom(name='Cu_BVH', x=0.0, y=-0.0, z=6.09)

   curves = cleed.calculate(surface, "Ni111_Cu.bul")
   print(curves.energy)                 # 70, 74, ... 498 eV
   print(curves[1, 0])                  # intensities of the beam (1,0)

   print(cleed.r_factor("Ni111_Cu.ctr", curves))

Move the copper atom, and compare again:

.. code-block:: python

   surface.move(0, z=6.19)
   curves = cleed.calculate(surface, "Ni111_Cu.bul")
   print(cleed.r_factor("Ni111_Cu.ctr", curves).value)

Plot the experiment and the theory (with ``python3 -m pip install matplotlib``):

.. code-block:: python

   import matplotlib.pyplot as plt

   for beam in cleed.compare("Ni111_Cu.ctr", curves):
       plt.figure()
       plt.plot(beam.energy, beam.experiment, label="experiment")
       plt.plot(beam.energy, beam.theory, label="theory")
       plt.legend()

Find the best structure (this takes a minute, and writes files in the folder):

.. code-block:: python

   result = cleed.search("Ni111_Cu.inp")
   print(result.r_factor, result.surface.atoms)

Several calculations can run at the same time in threads, because each one is a program
of its own:

.. code-block:: python

   from concurrent.futures import ThreadPoolExecutor

   def value(z):
       moved = surface.copy()
       moved.move(0, z=z)
       return cleed.r_factor("Ni111_Cu.ctr", cleed.calculate(moved, "Ni111_Cu.bul")).value

   heights = [6.00, 6.05, 6.10, 6.15, 6.20, 6.25]
   with ThreadPoolExecutor(4) as pool:
       print(list(pool.map(value, heights)))

.. _python_core:

R factor of arrays
==================

``cleed.core.r_factor`` compares arrays in memory, without files and without starting a program. This is useful if you
calculate the R factor many times, for example for a fit or to see how sure its value is:

.. code-block:: python

   import numpy as np
   from cleed import core

   experiment = np.loadtxt("nicu_10.fsm", usecols=(0, 1)).T    # energies, intensities
   theory = curves.energy, curves[1, 0]
   print(core.r_factor([(experiment, theory)]))

Give one pair for each beam. The result is the same as that of ``cleed.r_factor``. It needs the library
``cleed_core``, which comes with the programs, see :ref:`library`.

.. _slabs:

Structures from VASP, ASE and other programs
============================================

Programs such as VASP calculate a **slab**: a few layers of the crystal with vacuum above them. CLEED calculates with
an endless crystal below the surface. It needs the lattice vectors and the atoms of one bulk unit (:file:`*.bul`), and
separately the atoms which differ from the bulk (:file:`*.inp`).

.. figure:: _static/figures/slab_to_cleed.svg
   :width: 90%
   :alt: Side view of a slab with six layers of nickel and one oxygen atom on the left. On the right the same atoms for
         CLEED: one bulk atom with the vector a3 which repeats it downwards, and two moved layers with the oxygen atom
         above it as the overlayer.

   A slab (left) and the same surface for CLEED (right). Layers which only repeat the bulk are not needed any more.

``cleed.from_slab`` finds the bulk unit, its lattice (1×1) and the superstructure matrix from the positions of the
atoms. It needs the package `ASE <https://ase-lib.org>`_ (``python3 -m pip install ase``), which reads the files of many
programs:

.. code-block:: python

   import cleed
   from ase.io import read

   surface, bulk = cleed.from_slab(
       read("CONTCAR"),
       names={"Ni": "Ni_BVH", "O": "O_CO_Pendry_cs"},          # phase shift files
       vibrations={"Ni": "dmt 450 58.7 300", "O": "dr1 0.1"},  # see "Vibrations of the atoms"
       parameters={"vr": -8, "vi": 4, "ei": 50, "ef": 300},
   )
   print(bulk)
   curves = cleed.calculate(surface, bulk)
   surface.write("Ni111_O.inp")
   bulk.write("Ni111_O.bul")

The same on the command line::

    python3 -m cleed from-slab CONTCAR O_Ni111 --name Ni=Ni_BVH --name O=O_CO_Pendry_cs

For a potential which changes with the energy give ``"vr": "rundgren -12.03 -0.09 -83.94 16.48"``, see
:ref:`bul_potential_energy`.

On the command line you only give the structure and the names of the phase shift files. The displacements and the
parameters are then the rough values mentioned below, change them in the new files.

**Look at** ``a3`` **in the result.** It must be the vector from one bulk unit to the next one below, for example
3.52 Å / √3 = 2.03 Å high for Ni(111). Everything else depends on it. The slab does not always show it: SiC-6H has a period
of six double layers (15.1 Å), but three fixed ones look like SiC-3C with a period of one (2.5 Å). Then ``from_slab``
cannot warn you. Use a slab with more layers, or give ``repeat`` (see below).

.. list-table:: What the slab must look like
   :header-rows: 1
   :widths: 30 70

   * - Part of the slab
     - Condition
   * - Upper side
     - The surface is on the side of the third lattice vector.
   * - Lower side
     - Bulk, without adsorbates and vacancies.
   * - The two lowest units
     - Equal within 0.002 Å (``tolerance``). In most calculations the lowest layers are fixed, then this is the case.
   * - The layer above them
     - Continues the crystal, but may be moved by up to 0.6 Å.
   * - Distance of the layers
     - At least one gap of 0.79 Å in each bulk unit. CLEED cannot calculate surfaces without it, for example Cu(211),
       Ni(210) and others with many steps. The border between the two files is put into a gap of more than 1.5 Å,
       or into one of the widest gaps, see :ref:`close_layers`. If the crystal has no gap of more than 1.5 Å, for example
       fcc(110), the calculation is more accurate with more layers of the crystal above the border: fix only the lowest
       layers of the slab, or move the border yourself as described there.

**If only one unit is fixed**, give the vector from this unit to the next one, in the coordinates of the slab. A unit of
Ru(0001) has two layers and is 4.28 Å high: ``repeat=(0, 0, 4.28)``, or ``--repeat 0 0 4.28`` on the command line. The
height alone (``repeat=4.28``) is enough if the layers above are not moved parallel to the surface.

**Read the warnings.** ``from_slab`` warns if the slab does not show clearly how the crystal continues: only the lowest two
units are equal, or only the lowest layers fit to ``a3``. The result is right for a slab with fixed lower layers, but
wrong if the lower side was relaxed, too, or if the crystal has a longer period than the fixed layers (for example
SiC-4H, or graphite with a layer of lithium after every fourth layer).

- **Axes.** The x axis is along the first lattice vector of the slab, and z points out of the surface. The result is
  never a mirror image. Remember the direction of x for ``ip``, the azimuth of incidence.
- **Names of the beams.** The indices belong to ``a1`` and ``a2`` of the new bulk file. These are the shortest vectors
  with an angle of 90° to 180°, and not always those of the slab. Compare them with the vectors of your experiment
  before you write the pairs of beams for the R factor.
- **Displacements.** If ``vibrations`` is a dictionary, it must have all elements. An empty text (``"O": ""``) means that
  the atom does not move.
- **Rough values.** The potential and the displacements which are used without these arguments are only a start. Replace
  them by those of your material.
- **Lattice constant.** The one of a DFT calculation often differs from the experiment by about one percent. This is visible
  in LEED: scale the slab to the measured lattice constant first.
- **Search.** For :ref:`csearch` add the lines of the search to the overlayer file, at least ``zr:`` and ``rm:``, see
  :ref:`input_file`.

The other direction gives a slab for other programs, or for a picture:

.. code-block:: python

   slab = cleed.to_slab(cleed.InputFile.read("Ni111_O.inp"), cleed.InputFile.read("Ni111_O.bul"), units=4)
   slab.write("POSCAR")

::

    python3 -m cleed to-slab Ni111_O.inp Ni111_O.bul surface.vasp --units 4

Command line
============

``python3 -m cleed <program> [options]`` runs one of the programs, for example
``python3 -m cleed crfac -h``. The options and the exit status are those of the program.

These commands are not programs, but parts of the package. ``cleed converge`` without ``python3 -m`` works too, if the terminal
finds the ``cleed`` of the package:

* ``converge`` tests the settings ``lm`` and ``ep``, and ``errors`` gives the error bars of a search, see :ref:`accuracy`.
* ``symmetry`` finds the symmetry of a surface, see :ref:`symmetry`.
* ``mix`` fits the fractions of several structures which are side by side on the surface, see :ref:`mixtures`.
* ``from-slab`` and ``to-slab`` convert structures, see above.

Reference
=========

.. automodule:: cleed
   :members: calculate, r_factor, compare, search, converge, error_bars, find_program, from_slab, to_slab
   :noindex:

.. autoclass:: cleed.InputFile
   :members: read, write, copy, atoms, move, __getitem__, __setitem__

.. autoclass:: cleed.Atom

.. autoclass:: cleed.Curves
   :members: read, write, __getitem__

.. autoclass:: cleed.RFactor
   :members: value, rr, shift, range

.. autoclass:: cleed.Comparison
   :members: beams, file, energy, experiment, theory

.. autoclass:: cleed.SearchResult
   :members: r_factors, surface, bulk, curves, r_factor, penalty

.. autofunction:: cleed.find_symmetry

.. autoclass:: cleed.Symmetry
   :members: files, replaced, equivalent_beams, check_control, text

.. autoclass:: cleed.Convergence
   :members: steps, settings, r_factor, finest, present, r_present, converged, highest_l, beams

.. autoclass:: cleed.convergence.Step
   :members: setting, value, change, r_factor, largest, seconds

.. autoclass:: cleed.ErrorBars
   :members: given, r_factor, vi, coordinates, covariance, others, parameters, calculations, variance, of

.. autoclass:: cleed.ErrorBar
   :members: name, best, fixed, refitted, check, problem, curve

.. autoclass:: cleed.errors.Side
   :members: distance, limit

.. autoexception:: cleed.CleedError

.. autoexception:: cleed.NoMinimumError

.. autoexception:: cleed.CleedWarning

.. automodule:: cleed.core
   :members: r_factor, find_library, version
