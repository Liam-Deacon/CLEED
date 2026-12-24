.. _python_package:

**************
Python package
**************

The package ``cleed`` runs the CLEED programs from Python, for scripts and for
Jupyter notebooks. It writes the input files, starts the installed programs, and
reads their output. All calculations are still done by the programs, so the results
are the same as on the command line.

Installation
============

:ref:`Install CLEED <Installation>` first. Then, in the folder of the source code:

.. code-block:: console

   $ python3 -m pip install .

The package searches the programs in ``PATH``. If they are not there, set the
environment variable ``CLEED_BIN`` to their folder (the folder of a build is possible
too). The phase shifts are taken from :envvar:`CLEED_PHASE` or, without this variable, from
the folder ``phase`` of the installation. This command shows which programs were found:

.. code-block:: console

   $ python3 -m cleed

First steps
===========

Start Python in the folder of an example, ``examples/models/nicu`` (one layer of copper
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

Plot the experiment and the theory:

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
   print(result.r_factors.min(), result.surface.atoms)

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

:func:`cleed.from_slab` finds the bulk unit, its lattice (1×1) and the superstructure matrix from the positions of the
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

    python3 -m cleed from-slab CONTCAR Ni111_O --name Ni=Ni_BVH --name O=O_CO_Pendry_cs

**Look at** ``a3`` **in the result.** It must be the vector from one bulk unit to the next one below, for example
3.52 Å / √3 = 2.03 Å high for Ni(111). Everything else depends on it.

- The surface is on the side of the third lattice vector. The lower side must be bulk, without adsorbates.
- The two lowest bulk units must be equal within 0.002 Å (``tolerance``). In most calculations the lowest layers are
  fixed, then this is the case. If only one unit is fixed, give its height, for example ``repeat=4.28`` for Ru(0001).
- The x axis is along the first lattice vector of the slab. Remember this for ``ip``, the azimuth of incidence.
- The potential and the displacements which are used without these arguments are rough values. Replace them by those of
  your material.
- The lattice constant of a DFT calculation often differs from the experiment by about one percent. This is visible
  in LEED: scale the slab to the measured lattice constant first.
- For :ref:`csearch` add the lines of the search to the overlayer file, at least ``zr:`` and ``rm:``, see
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

Reference
=========

.. automodule:: cleed
   :members: calculate, r_factor, compare, search, find_program, from_slab, to_slab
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
   :members: r_factors, surface, bulk, curves

.. autoexception:: cleed.CleedError

.. autoexception:: cleed.CleedWarning
