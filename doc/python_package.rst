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
``cleed_core``, which is installed together with the programs, see :ref:`library`.

Command line
============

``python3 -m cleed <program> [options]`` runs one of the programs, for example
``python3 -m cleed crfac -h``. The options and the exit status are those of the program.

Reference
=========

.. automodule:: cleed
   :members: calculate, r_factor, compare, search, find_program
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

.. automodule:: cleed.core
   :members: r_factor, find_library, version
