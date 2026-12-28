.. _notebooks:

*******************
Notebooks (Python)
*******************

These Jupyter notebooks use the :ref:`Python package <python_package>` with a real structure
determination, copper on the (111) surface of nickel. You can read them here with all results. To
change something and to see what happens, run them on your computer.

1. Your first surface
=====================

.. image:: _static/figures/tutorial_model.svg
   :alt: side view of the surface with copper atoms
   :target: generated_notebooks/1_first_surface.html
   :width: 420px

Draw the surface, calculate I(V) curves, compare them with the experiment, move the atoms with a
slider, and try other places of the copper atoms. Start with this one.

:doc:`Open this notebook <generated_notebooks/1_first_surface>`

2. How accurate is the position?
================================

.. image:: _static/figures/notebook_accuracy.png
   :alt: map of the R factor for two heights
   :target: generated_notebooks/2_how_accurate.html
   :width: 420px

Error bars from Pendry's R factor, two parameters which depend on each other, and how to choose
``lm`` and ``ep``.

:doc:`Open this notebook <generated_notebooks/2_how_accurate>`

3. Let the computer search
==========================

.. image:: _static/figures/tutorial_search.svg
   :alt: the R factor during a search
   :target: generated_notebooks/3_search.html
   :width: 420px

Automatic search from several starts and with several methods. Some searches end in a wrong
structure. This notebook shows how to notice it, and what helps.

:doc:`Open this notebook <generated_notebooks/3_search>`

4. From an atom to a curve
==========================

.. image:: _static/figures/how_atom.svg
   :alt: Copper phase shifts and scattering as a function of angle
   :target: generated_notebooks/4_from_atom_to_curve.html
   :width: 360px

Follow :ref:`how_it_works` in Python. Read the Cu phase shifts, vary one setting
at a time and reconstruct Pendry's R factor from the five pairs of curves.

:doc:`Open this notebook <generated_notebooks/4_from_atom_to_curve>`

How to run them
===============

In the folder of the source code:

.. code-block:: console

   $ pip install . jupyterlab matplotlib ipywidgets
   $ export CLEED_PHASE="$PWD/data/phase"
   $ jupyter lab examples/notebooks

The first command also compiles the programs, see :ref:`Python package <python_package>`. To use other programs, set
``CLEED_BIN`` to their folder.

.. toctree::
   :hidden:

   generated_notebooks/1_first_surface
   generated_notebooks/2_how_accurate
   generated_notebooks/3_search
   generated_notebooks/4_from_atom_to_curve
