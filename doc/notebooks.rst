.. _notebooks:

*******************
Notebooks (Python)
*******************

These Jupyter notebooks use the :ref:`Python package <python_package>` with a real structure
determination, copper on the (111) surface of nickel. You can read the saved results here,
run a notebook on your computer or use a Binder button to run it in your browser.

The first start on Binder can take several minutes while it compiles CLEED. Its servers are small.
In our trial the four notebooks needed about 8, 7, 27 and 3 minutes to run completely.
Binder discards your files when the session ends. Download any changes you want to keep.
Binder is a public server. Do not upload measured data that you cannot share.

1. Your first surface
=====================

.. image:: _static/figures/tutorial_model.svg
   :alt: side view of the surface with copper atoms
   :target: generated_notebooks/1_first_surface.html
   :width: 420px

Draw the surface, calculate I(V) curves, compare them with the experiment, move the atoms with a
slider, and try other places of the copper atoms. Start with this one.

:doc:`Open this notebook <generated_notebooks/1_first_surface>`

.. image:: https://mybinder.org/badge_logo.svg
   :alt: Run “Your first surface” on Binder
   :target: https://mybinder.org/v2/gh/Liam-Deacon/CLEED/HEAD?labpath=examples%2Fnotebooks%2F1_first_surface.ipynb

2. How accurate is the position?
================================

.. image:: _static/figures/notebook_accuracy.png
   :alt: map of the R factor for two heights
   :target: generated_notebooks/2_how_accurate.html
   :width: 420px

Error bars from Pendry's R factor, two parameters which depend on each other, and how to choose
``lm`` and ``ep``.

:doc:`Open this notebook <generated_notebooks/2_how_accurate>`

.. image:: https://mybinder.org/badge_logo.svg
   :alt: Run “How accurate is the position?” on Binder
   :target: https://mybinder.org/v2/gh/Liam-Deacon/CLEED/HEAD?labpath=examples%2Fnotebooks%2F2_how_accurate.ipynb

3. Let the computer search
==========================

.. image:: _static/figures/tutorial_search.svg
   :alt: the R factor during a search
   :target: generated_notebooks/3_search.html
   :width: 420px

Automatic search from several starts and with several methods. Some searches end in a wrong
structure. This notebook shows how to notice it, and what helps.
On Binder this notebook needs about half an hour. Run one notebook at a time.

:doc:`Open this notebook <generated_notebooks/3_search>`

.. image:: https://mybinder.org/badge_logo.svg
   :alt: Run “Let the computer search” on Binder
   :target: https://mybinder.org/v2/gh/Liam-Deacon/CLEED/HEAD?labpath=examples%2Fnotebooks%2F3_search.ipynb

4. From an atom to a curve
==========================

.. image:: _static/figures/how_atom.svg
   :alt: Copper phase shifts and scattering as a function of angle
   :target: generated_notebooks/4_from_atom_to_curve.html
   :width: 360px

Follow :ref:`how_it_works` in Python. Read the Cu phase shifts, vary one setting
at a time and reconstruct Pendry's R factor from the five pairs of curves.

:doc:`Open this notebook <generated_notebooks/4_from_atom_to_curve>`

.. image:: https://mybinder.org/badge_logo.svg
   :alt: Run “From an atom to a curve” on Binder
   :target: https://mybinder.org/v2/gh/Liam-Deacon/CLEED/HEAD?labpath=examples%2Fnotebooks%2F4_from_atom_to_curve.ipynb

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
