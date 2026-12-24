.. _start_here:

****************************************
Start here: your first surface with LEED
****************************************

This page is for people who are new to LEED or to CLEED. You calculate the
diffraction from one layer of copper on nickel, compare it with a real
experiment, and let the computer find the positions of the atoms. It takes
about 15 minutes. You need a terminal, but no knowledge of the theory.

What is LEED?
=============

.. figure:: _static/figures/leed_principle.svg
   :alt: An electron beam hits a crystal. Several diffracted beams leave the
         surface and make spots on a screen.
   :width: 90%

   The principle of low energy electron diffraction.

Slow electrons (about 50 to 500 eV) hit the surface of a crystal. They only see
the first few layers of atoms. The electrons which come back form a pattern of
spots on a screen.

- The **positions** of the spots give the size and shape of the surface unit cell.
- The **intensities** of the spots depend on where the atoms are *inside* the
  cell. They change with the energy of the electrons. A plot of the intensity
  against the energy is an **I(V) curve**.

It is not possible to calculate the positions of the atoms directly from the I(V)
curves. Therefore CLEED goes the other way: it assumes a structure, calculates its
curves, compares them with the experiment, and improves the structure.

.. mermaid::

   flowchart LR
       A["Trial structure<br/>(.inp and .bul files)"] --> B["cleed_nsym<br/>calculates I(V) curves"]
       B --> C["crfac<br/>compares with experiment"]
       C --> D{"Good<br/>enough?"}
       D -- "no: move the atoms" --> A
       D -- yes --> E["Best structure"]

``csearch`` runs this loop for you. The number which says how well the curves
agree is called the **R factor**. This page uses the one of Pendry
:cite:p:`start-Pendry1980`, :math:`R_P`:

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - :math:`R_P`
     - Meaning
   * - 0
     - The curves are identical.
   * - below about 0.2
     - Usually a good agreement. The structure is probably right.
   * - about 0.3 to 0.5
     - Something is right, but not everything.
   * - 1
     - No relation between the curves.

These limits are a rule of thumb. They depend on the quality of the data and on
how many beams and how large an energy range are compared.

Before you start
================

:ref:`Install CLEED <Installation>`. Then tell the terminal where the programs and
the phase shifts are. This is for an installation in ``~/cleed``:

.. code-block:: console

   $ export PATH="$HOME/cleed/bin:$PATH"
   $ export CLEED_PHASE="$HOME/cleed/phase"

**Phase shifts** describe how one atom of an element scatters electrons. CLEED
includes files for this example. For other elements see :ref:`phsh`.

Copy the example, so that you can change it:

.. code-block:: console

   $ cp -R ~/cleed/examples/models/nicu my-first-surface
   $ cd my-first-surface

1. Look at the structure
========================

.. figure:: _static/figures/tutorial_model.svg
   :alt: Side view of the crystal with one layer of copper atoms on top of
         layers of nickel atoms.
   :width: 80%

   One layer of copper on the (111) surface of nickel.

Two files describe this structure. ``Ni111_Cu.bul`` contains the crystal below
the surface, and the settings of the calculation (:ref:`bulk_file`).
``Ni111_Cu.inp`` contains the atoms at the surface which can move
(:ref:`input_file`). These are its most important lines:

.. code-block:: none

   po: Cu_BVH  0.0000 -0.0000  6.0900 dr3  0.032  0.032  0.032
   po: Ni_BVH  1.2450 -0.7188  4.0600 dr3  0.025  0.025  0.025
   po: Ni_BVH  1.2450  0.7188  2.0300 dr3  0.025  0.025  0.025

Each line is one atom: the name of the phase shift file, the position *x*, *y*,
*z* in Å, and the thermal vibration. *z* points out of the surface, so the copper
atom is on top. At the start, it is at the place where the next nickel atom would
be: 2.03 Å above the layer below.

2. Calculate the I(V) curves
============================

.. code-block:: console

   $ cleed_nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o Ni111_Cu.res

This takes a few seconds. The program prints a lot. The last lines should contain
``CORRECT TERMINATION``. The result is in ``Ni111_Cu.res``: a list of all beams,
and then one line for each energy with the intensities of the beams
(``Ni111_Cu.res`` is a text file, look into it).

3. Compare with the experiment
==============================

The files ``nicu_*`` contain measured curves of five beams. ``Ni111_Cu.ctr`` says
which measured curve belongs to which calculated beam (:ref:`control_file`).

.. code-block:: console

   $ crfac -c Ni111_Cu.ctr -t Ni111_Cu.res
   0.248147 0.144857 -6.00 1525.00		#  Rp  RR  shift  range

The numbers are:

- ``Rp``: the R factor, 0.25. Not bad for a first guess, but it can be better.
- ``RR``: its reliability. A smaller number means that more data was compared.
- ``shift``: the energy shift in eV which gives the best agreement. The inner
  potential of the crystal is not known exactly, so the program tries different
  values. A large shift such as -6 eV is a hint that something is wrong.
- ``range``: the sum of the compared energy ranges in eV.

4. Move an atom
===============

Is copper really at 6.09 Å? Change its height to 6.19 Å and calculate again:

.. code-block:: console

   $ sed 's/6.0900/6.1900/' Ni111_Cu.inp > higher.inp
   $ cleed_nsym -i higher.inp -b Ni111_Cu.bul -o higher.res
   $ crfac -c Ni111_Cu.ctr -t higher.res
   0.235027 0.142994 2.00 1565.00		#  Rp  RR  shift  range

A little better. Do the same with 5.99 Å: :math:`R_P` becomes 0.89. A tenth of an
Å makes a large difference. This is why LEED can measure positions so precisely.

Move the slider to try other heights here. The curves were calculated with the
same programs. The two nickel layers are at their best positions, therefore the R
factors differ a little from those above. The movement of the copper atoms is drawn three
times larger than it is.

.. raw:: html

   <link rel="stylesheet" href="_static/interactive/surface.css">
   <div id="cleed-interactive"><noscript>This figure needs JavaScript. The page works without it.</noscript></div>
   <script src="_static/interactive/nicu_data.js"></script>
   <script src="_static/interactive/surface.js"></script>

Can you find the best height? And do you see the second minimum near 5.84 Å? A search which
starts there ends in the wrong structure. Its R factor of more than 0.5 shows that
something is wrong.

5. Let the computer search
==========================

``csearch`` changes the positions, and starts the other two programs for each
trial structure. It needs to know where they are:

.. code-block:: console

   $ export CSEARCH_LEED="$HOME/cleed/bin/cleed_nsym"
   $ export CSEARCH_RFAC="$HOME/cleed/bin/crfac"
   $ csearch -i Ni111_Cu.inp

This takes one or two minutes. ``Ni111_Cu.log`` has one line for each trial
structure. In another terminal, ``tail -f Ni111_Cu.log`` shows the progress.

.. figure:: _static/figures/tutorial_search.svg
   :alt: R factor of each trial structure. The best value falls quickly at the
         beginning and stays at 0.07 from the 15th structure.
   :width: 80%

   The R factor of each trial structure (points) and the best one so far (line).

At the end, ``Ni111_Cu.pmin`` contains the best structure:

.. code-block:: none

   po: Cu_BVH 0.000000 -0.000000 6.157515 dr1 0.055426
   po: Ni_BVH 1.245000 -0.718800 4.076178 dr1 0.043301
   po: Ni_BVH 1.245000 0.718800 2.030643 dr1 0.043301

The curves of this structure are in ``Ni111_Cu.rmin``:

.. code-block:: console

   $ crfac -c Ni111_Cu.ctr -t Ni111_Cu.rmin
   0.068435 0.143569 -0.50 1552.50		#  Rp  RR  shift  range

.. figure:: _static/figures/tutorial_iv_curves.svg
   :alt: Measured and calculated curves of five beams, before and after the
         search. After the search nearly all maxima are at the same energy.

   Measured (black) and calculated (blue) curves before and after the search.

:math:`R_P` is now 0.07, and the energy shift is close to zero. The distance
between copper and the first nickel layer is 6.16 - 4.08 = 2.08 Å. This is more
than the 2.03 Å between two nickel layers, which makes sense: copper atoms are
larger than nickel atoms.

Can I trust the result?
=======================

A small R factor does not prove that the structure is right. Before you publish a
result, check at least these points:

- **Start from other positions.** The search can stop in a local minimum. Other
  starting points and other methods (``-s``, see :ref:`csearch`) should give the
  same structure.
- **Try other models**, for example copper above other positions of the surface.
- **Increase the accuracy** of the calculation (``lm:`` and ``ep:`` in the bulk
  file). The result should not change.
- **Compare enough data.** The more parameters you change, the more beams and
  energies you need.

Something does not work?
========================

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Problem
     - Solution
   * - ``command not found``
     - ``PATH`` is not set in this terminal. Repeat the two ``export`` lines.
   * - A phase shift file cannot be opened
     - Check that ``$CLEED_PHASE`` contains ``Cu_BVH.phs`` and ``Ni_BVH.phs``.
   * - ``csearch`` stops immediately
     - ``CSEARCH_LEED`` and ``CSEARCH_RFAC`` need complete paths of the programs.

There is more in :ref:`troubleshooting`.

How to continue
===============

- Your own surface: copy the example, and read about the :ref:`file_formats`.
- All options of the programs: :ref:`LEED_programs`.
- How to get I(V) curves from the images of a camera: :ref:`mkiv`, and how to
  smooth them: :ref:`ftsmooth`.
- The theory: :ref:`background`, and the book of Van Hove and Tong
  :cite:p:`start-VanHoveTong1979`.

.. bibliography::
   :filter: docname in docnames
   :keyprefix: start-

The figures on this page were made with ``doc/tools/tutorial_figures.py``, which
runs the same commands.
