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
   :target: notebooks/1_first_surface.html
   :width: 420px

Draw the surface, calculate I(V) curves, compare them with the experiment, and move the atoms with a
slider. Start with this one.

:doc:`Open this notebook <notebooks/1_first_surface>`

2. How accurate is the position?
================================

.. image:: _static/figures/notebook_accuracy.png
   :alt: map of the R factor for two heights
   :target: notebooks/2_how_accurate.html
   :width: 420px

Error bars from Pendry's R factor, two parameters which depend on each other, and how to choose
``lm`` and ``ep``.

:doc:`Open this notebook <notebooks/2_how_accurate>`

3. Let the computer search
==========================

.. image:: _static/figures/tutorial_search.svg
   :alt: the R factor during a search
   :target: notebooks/3_search.html
   :width: 420px

Automatic search with several methods. A bad start leads to a wrong structure. This notebook shows how
to notice it, and what helps.

:doc:`Open this notebook <notebooks/3_search>`

How to run them
===============

Install the programs of CLEED (see :ref:`Installation <Installation>`). Then, in the folder of the source code:

.. code-block:: console

   $ pip install . jupyterlab matplotlib ipywidgets
   $ jupyter lab examples/notebooks

The notebooks find the programs in ``PATH`` and the phase shifts beside them. Set ``CLEED_BIN`` to the
folder of the programs if they are somewhere else.

.. toctree::
   :hidden:

   notebooks/1_first_surface
   notebooks/2_how_accurate
   notebooks/3_search
