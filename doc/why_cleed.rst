Why CLEED?
==========

CLEED helps surface scientists test where atoms sit. It compares measured low-energy electron diffraction (LEED) curves with a full calculation for each trial structure. You can compare sites far apart.
The same free C code runs in a terminal, from Python and in web pages. :ref:`Try it in your browser <try_it>`, without
installing anything. Choose ViPErLEED for symmetry, domains and error analysis, or cleedpy for an overlayer in Python with YAML input.

Where does copper sit on nickel?
--------------------------------

On Ni(111), a copper atom can sit directly above a nickel atom or in a hollow between three atoms.
There are two kinds of hollow. In one, the copper lines up with a nickel atom in the third layer
(fcc). In the other, it lines up with one in the second layer (hcp).

In the :ref:`copper tutorial <start_here>`, CLEED fits the layer heights for each site.
The `Pendry R factor`_ measures how much the calculated curves differ from five measured curves.
Lower means closer agreement. **The fcc hollow gives the closest match** at **0.07**,
compared with **0.65** for the hcp hollow and **0.75** directly on top.

:ref:`choosing_a_program` compares features, limits, licences, speed and memory use.

.. figure:: _static/figures/why_cleed.svg
   :width: 500px
   :align: center
   :alt: CLEED and ViPErLEED extract curves from images. ViPErLEED and AQuaLEED find symmetry
         and calculate phase shifts. CLEED, ViPErLEED, SATLEED, AQuaLEED and cleedpy calculate
         full curves, compare them and fit a structure. The viperleed-jax plugin fits from
         a TensErLEED reference.

   Follow one diffraction spot as the electron energy changes. Its intensity gives one I(V) curve.
   Move the atoms and compare the curves again. CLEED and cleedpy repeat the full calculation.
   A tensor fit estimates the effect of small changes around a reference structure.

An electron can scatter from several atoms before leaving the crystal. CLEED recalculates
this multiple scattering at every trial position. You can move copper from one hollow to
another without assuming that the new position is close to the old one.

If you do not know where to start, :ref:`csearch` offers simulated annealing, particle swarm
optimisation and differential evolution. These :ref:`methods <algorithms-index>` seek the
global minimum. None guarantees it. Repeat the search from different starting positions.

.. _why_choose:

What to install
---------------

For the tutorial, :ref:`build CLEED with CMake <Installation>` to get the examples, phase shifts
and programs together. The :ref:`Python package <python_package>` includes the calculation and
search programs. For cleedpy use ``python3 -m pip install cleedpy``. For ViPErLEED follow its
`installation guide`_.

.. list-table::
   :header-rows: 1
   :widths: 48 52

   * - Your task
     - Take this
   * - Measure curves from TIFF images
     - CLEED's :ref:`mkiv` or ViPErLEED's ImageJ plugins
   * - Fit one structure to several angles of incidence
     - :ref:`caoi_leed` and :ref:`caoi_rfac` with :ref:`csearch` for full calculations,
       or :ref:`ATLMLEED <choose_sat>` for tensor LEED
   * - Fit domains together with the atoms, or vibrations
     - :ref:`ViPErLEED with TensErLEED <choose_viper>`
   * - Write "2.05 ± 0.02 Å" in a paper
     - ViPErLEED after a fit there, or :ref:`cleed errors <accuracy_errors>` after a search with CLEED
   * - Refine many coordinates on a GPU
     - :ref:`viperleed-jax <choose_jax>`
   * - Fit many coordinates with a normal-incidence tensor search
     - :ref:`SATLEED <choose_sat>`
   * - Automate a normal-incidence fit from INI files
     - :ref:`AQuaLEED <choose_aqua>`
   * - Fit an overlayer from YAML in Python
     - :ref:`cleedpy <why_cleedpy>`
   * - Find the symmetry of a surface before a fit
     - ViPErLEED, which also keeps it during the fit, or :ref:`cleed symmetry <symmetry>` for files of CLEED
   * - Find how much of a surface has which structure
     - :ref:`cleed mix <mixtures>`, for any number of structures side by side
   * - Calculate an alloy or empty sites, with the atoms at random places
     - ViPErLEED, which can also fit the concentrations, or :ref:`a mixed site <mixed_sites>` in CLEED with known ones
   * - Try LEED without installing anything
     - :ref:`The calculator in this documentation <try_it>`
   * - Build your own web page that calculates I(V) curves
     - :ref:`Compile CLEED for WebAssembly <webassembly>`
   * - Model spin-dependent diffraction from a magnetic surface
     - :ref:`SPR-KKR <other_solvers>`
   * - Reproduce a calculation from an older paper
     - :ref:`Original solver <other_solvers>`, e.g. LEED90, CAVLEED or DL_LEED

Sharing a calculation
---------------------

You can give students the same C programs you used to fit the copper layer. Or give them a link:
:ref:`on this page <try_it>` they move the copper layer, and their own browser calculates the curves and the R factor.
You can also :ref:`build such a page <webassembly>` for your own surface.

:ref:`CLEED's licence <license>` lets you pass on the programs with their source under the GPL.
You need the authors' :ref:`permission <choosing_a_program>` to redistribute TensErLEED,
SATLEED or AQuaLEED.

When to use two programs
------------------------

**ViPErLEED with TensErLEED** is the first choice for a full analysis. It finds symmetry and keeps it,
fits domains and estimates errors in individual parameters. CLEED offers no advantage for
those tasks. To teach the result, refine the structure in ViPErLEED and use CLEED to
:ref:`build a web demonstration <webassembly>` of the alternative sites, like :ref:`the one for copper <try_it>`.

**viperleed-jax** uses gradients to guide a ViPErLEED refinement and can run it on a graphics
processor. CLEED has no advantage for that search. It can calculate full curves without
reference tensors. Check the final geometry in CLEED against the same measured beams.

**SATLEED** of Barbieri and Van Hove uses symmetry to fit many coordinates at normal incidence,
where the beam strikes the surface head on. Its tensor search saves repeated full calculations.
For a tensor fit to several angles together, use **ATLMLEED**. Check the fitted structure
at each angle with a full calculation in :ref:`cleed_nsym`.

**AQuaLEED** automates the path from proposed models to a normal-incidence fit, including
the phase shifts that CLEED needs as input. CLEED can start earlier, with the camera images.
Extract the curves with :ref:`mkiv` and put them in AQuaLEED's input format for the fit.

.. _why_cleedpy:

Where cleedpy fits
------------------

**cleedpy** lets you describe an overlayer and the calculation in one YAML file,
then fit positions in Python. Its `copper example`_ keeps measured curves and phase shifts separate.
CLEED can fit several incidence angles together. To try that with the same model, transfer the
geometry and settings to :ref:`CLEED files <file_formats>` and match the beams for each angle.

Both projects work with the Atomic Simulation Environment (ASE). cleedpy's ``get_ase_structure()``
returns atoms, while :ref:`cleed.from_slab <python_package>` builds input from a slab with repeating
bulk layers. CLEED's Python package, ``cleed``, cannot read cleedpy YAML directly.
The :ref:`YAML mapping <yaml_format>` is a draft.

A Python tool such as cleedpy could translate its inputs and call the packaged CLEED programs.
We have not discussed this possibility with the cleedpy authors.

Checking an important result
----------------------------

Check an important result with an **independent program**. For CLEED, repeat the full
calculation with ViPErLEED and TensErLEED. cleedpy began as a `port of CLEED`_,
so it cannot give an independent check.

Match the geometry, beam indices, energy grid, potentials and phase shifts before comparing
intensities. The :ref:`comparison on three surfaces <choosing_how>` tests the implementations.
It cannot validate shared assumptions or prove that the fitted structure is unique.

Other experiments
-----------------

For a :ref:`specialised calculation <other_solvers>`, consider LEED90 with TMOL for a molecular
scatterer, MsSpec or EDAC for a cluster, or SPR-KKR when electron spin matters.
To reproduce a CAVLEED, DL_LEED or LEEDFIT result, first match the published model
in the original program if available.

What CLEED does not do
----------------------

As of 30th December 2026, CLEED does not calculate :ref:`phase shifts <phase_shift_file>`, and it has
no tensor search. :ref:`cleed symmetry <symmetry>` finds the symmetry of a structure. With ``--write NAME``
it writes new input files with the symmetry lines. :ref:`cleed mix <mixtures>` fits the fractions of several
structures, but not their atoms at the same time.

:ref:`cleed errors <accuracy_errors>` calculates error bars for the positions of the atoms in a search. It does not
do this for vibrations, angles or fractions, and it cannot see a second structure which fits as well.

The :ref:`cleed_core library <library>` compares curves in memory. For full I(V) curves, run
the programs directly or through :ref:`Python <python_package>`.

Results from older versions of CLEED
------------------------------------

If you used an older version of CLEED, check the :ref:`record of corrections <corrections>`.
It lists the affected inputs, how much the results changed and what to calculate again.

.. _installation guide: https://www.viperleed.org/stable/content/installation.html
.. _Pendry R factor: https://doi.org/10.1088/0022-3719/13/5/024
.. _copper example: https://github.com/empa-scientific-it/cleedpy/tree/v0.1.6/examples/ni111_cu_search
.. _port of CLEED: https://pypi.org/project/cleedpy/0.1.6/
