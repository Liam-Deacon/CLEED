.. _choosing_a_program:

******************
Choosing a program
******************

See :doc:`why_cleed` for :ref:`what to install for your task <why_choose>` and when to use two programs together.

We develop CLEED. We compare features, limits, terms, speed and memory use. We did not rank accuracy.
For an important result, :ref:`check the calculation with an independent program <choosing_how>`.
We checked the sources linked below on 27th and 28th December 2026. Please `report changes
<https://github.com/Liam-Deacon/CLEED/issues>`_.

A **full calculation** solves the multiple scattering problem for a given model.
**Tensor LEED** starts from a full reference calculation and estimates how the intensities change
for small changes to that model. This can make a search :ref:`much faster <choosing_speed>`.
For a large change, calculate a new reference.

The programs
============

.. list-table::
   :class: solver-comparison
   :header-rows: 1
   :widths: 34 40 26

   * - Program, installation and terms
     - Calculation and limits
     - Maintained?
   * - **CLEED**

       :ref:`GPL 3 or later <license>`. C on Linux, macOS and Windows. The C solver can run with
       just system libraries. BLAS is optional.
       :ref:`mkiv` needs libtiff. The :ref:`Python package <python_package>` includes the calculation and search programs.
       :ref:`cleed_core <library>` exposes R factors. :ref:`WebAssembly <webassembly>` runs the
       calculation in a browser, where the page must manage any search.
     - Full calculation at normal or oblique incidence. :ref:`Six search methods <csearch>` for positions
       and angles. :ref:`One fit for several angles <caoi_leed>`. :ref:`Images to curves <mkiv>`.
       :ref:`Error bars <accuracy_errors>` for fitted positions. :ref:`Fractions <mixtures>` of several structures.
       :ref:`Mixed sites <mixed_sites>` with known concentrations.

       Supply phase shifts. :ref:`cleed symmetry <symmetry>` finds the symmetry, you put it into the files.
       No tensor search or fitting of vibration amplitudes.

       The bulk needs a gap of at least 1.5 bohr (about 0.79 Å). No fixed cap on atoms, elements or
       angular momentum. With 48 atoms :ref:`in one layer <close_layers>` and l up to 8, one energy took
       a minute. :ref:`Small example <choosing_speed>`, 0.4 to 3.3 s.
     - Yes. Source tree, 28th December 2026. First PyPI release in preparation.

       Automated tests and :ref:`three comparisons with TensErLEED <choosing_how>`.
   * - .. _choose_viper:

       `ViPErLEED`_ with `TensErLEED`_

       Python 3.7 or newer, `ASE interface`_, Fortran compiler. Linux, macOS, WSL recommended on Windows.
       `Licence terms`_ give ViPErLEED GPL 3 or later. You need permission to pass on TensErLEED.
       EEASiSSS has separate terms.
     - `Full and tensor calculations`_. Finds and preserves symmetry. Phase shifts with EEASiSSS.
       Fits positions, vibrations, occupations and domain fractions. Full calculations for the beam angle.
       Error curves for individual parameters. ImageJ plugins extract experimental curves.

       `Tensor displacements`_ typically up to 0.2 Å, one path per atom per search. `Highest l`_ is 18.
       :ref:`Small example <choosing_speed>`, 1.4 to 2.0 s for the reference, then about 0.0001 s per trial.
     - Yes. `0.15.0 <https://pypi.org/project/viperleed/0.15.0/>`__, 23rd December 2026.

       Automated tests and the `ViPErLEED paper`_.
   * - .. _choose_jax:

       `viperleed-jax`_

       Plugin, `0.10.0 manual`_.

       `Installation instructions`_ specify Python 3.11 or newer, the ``viperleed-jax-plugin`` branch
       of ViPErLEED and a Fortran compiler for TensErLEED.

       GPL 3 or later for the plugin.
     - Calculates tensor intensities on demand. Uses R-factor gradients for optimisation on a CPU or GPU.
       TensErLEED supplies the full reference calculation.

       `Imre et al.`_ report under 15 min on one A100 GPU for three search stages on iron oxide.
       On 128 CPU cores, under 5.5 h with JAX and about 8.5 h with TensErLEED.
       These times exclude the full reference calculations.
     - Yes. `Code update`_ on 27th December 2026.

       `Published comparison`_ with the TensErLEED search.
   * - .. _choose_sat:

       `SATLEED`_

       Barbieri and Van Hove, 1992 to 1995.

       Fortran 77. Free to use. Download your own copy and acknowledge the package in publications.
       Permission is required to pass on copies.

       The `odatse-LEED`_ adapter lets ODAT-SE use SATLEED for optimisation.
     - Symmetrised full and tensor calculations. Fits 30 or more coordinates automatically. R factors.
       Normal incidence only. Glide planes cannot be used for symmetry reduction.
       Supply phase shifts separately.

       Barbieri's **ATLMLEED** fits several angles together with tensor LEED, including oblique incidence.
       Ketteler developed **MSATLEED** in 1999 to fit coexisting structures at normal incidence.
     - The authors plan no further development.
   * - .. _choose_aqua:

       `AQuaLEED`_

       J. Lachnitt recommends the latest snapshot for research and 2.0.3α for learning.

       Python 3 and Fortran 77 on Linux and Windows. Free for academia and non-commercial research.
       You need permission to pass on copies.
     - Automates model preparation, symmetry, phase shifts and the tensor fit with modified
       Barbieri and Van Hove programs. Supports layer doubling. Normal incidence only.
       Handles symmetry-equivalent domains automatically. No inequivalent domains side by side.
       See “Limitations” in :file:`doc/intro.html` in the `March snapshot (7z)`_.
     - Yes. Snapshot of 7th March 2026.

       Three worked examples.
   * - .. _choose_cleedpy:

       `cleedpy`_

       `MIT licence`_. Python 3.10 or newer and C. Wheels for Linux (x86-64) and macOS (Apple silicon).
       See the `build notes`_ for compilation.
     - Full calculation, R factors and overlayer position search. One YAML file for structure and settings.
       Separate phase shifts and measured curves. No documented tensor search.
       See :ref:`how the two Python packages fit together <why_cleedpy>`.

       :ref:`Small example <choosing_speed>`, 1.6 to 2.0 s.
     - `0.1.6 <https://pypi.org/project/cleedpy/0.1.6/>`__ released on 20th January 2026.

       The authors classify it as pre-alpha. Tests include stored curves.

.. _ViPErLEED: https://www.viperleed.org/stable/
.. _TensErLEED: https://github.com/viperleed/viperleed-tensorleed
.. _Full and tensor calculations: https://www.viperleed.org/stable/content/calc/work_segments.html
.. _Tensor displacements: https://www.viperleed.org/stable/content/background/tensor_leed.html
.. _Highest l: https://www.viperleed.org/stable/content/calc/parameters/lmax.html
.. _ASE interface: https://www.viperleed.org/stable/content/api/aseapi.html
.. _Licence terms: https://www.viperleed.org/stable/content/appendix/license.html
.. _ViPErLEED paper: https://doi.org/10.1103/PhysRevResearch.7.013005
.. _viperleed-jax: https://github.com/viperleed/viperleed-jax
.. _Code update: https://github.com/viperleed/viperleed-jax/commit/faba9834ba939a58f157e617dc5b5449b8fca5cb
.. _0.10.0 manual: https://www.viperleed.org/projects/viperleed-jax/latest/index.html
.. _Installation instructions: https://www.viperleed.org/projects/viperleed-jax/latest/content/installation.html
.. _Imre et al.: https://arxiv.org/abs/2512.09737
.. _Published comparison: https://doi.org/10.1038/s41524-026-02318-0
.. _SATLEED: https://www.icts.hkbu.edu.hk/VanHove_files/leed/leedpack.html
.. _odatse-LEED: https://2dmat.github.io/odatse-LEED/manual/main/en/introduction.html
.. _AQuaLEED: https://jan.lachnitt.cz/aqualeed.en.html
.. _March snapshot (7z): https://jan.lachnitt.cz/files/AQuaLEED_snapshot20260307.7z
.. _cleedpy: https://github.com/empa-scientific-it/cleedpy
.. _MIT licence: https://github.com/empa-scientific-it/cleedpy/blob/v0.1.6/LICENSE
.. _build notes: https://github.com/empa-scientific-it/cleedpy/wiki/For-Developers

.. _other_solvers:

Other programs
--------------

- `SPR-KKR <https://arxiv.org/abs/1504.08198>`_ treats spin-polarised LEED on magnetic surfaces.
  The authors calculated scattering from clean and oxygen-covered Fe(001).
- `MsSpec <https://ipr.univ-rennes.fr/departement-materiaux-nanosciences/msspec>`_ offers LEED among
  its `multiple scattering calculations <https://doi.org/10.1016/j.cpc.2011.07.012>`_ for atomic clusters.
  The `EDAC paper <https://doi.org/10.1103/PhysRevB.63.075404>`_ shows the calculated Si(111)-(7×7)
  LEED pattern in Fig. 8. Figure 9 compares it with measurements at 50 and 75 eV.
  The `online calculator <https://widgets.nanophotonics.es/edac/index.html>`_
  is for photoelectron diffraction.
- `LEEDFIT <https://doi.org/10.1088/2399-6528/ac2c31>`_ was used with EEASiSSS to refine surface
  structures and scattering potentials (2021, Appendix B).
- `LEED90 <https://doi.org/10.1016/j.cpc.2004.05.002>`_ (2004) is a full calculation in Fortran 90.
  With `TMOL <https://doi.org/10.1016/j.cpc.2004.05.003>`_ it can treat a molecule as one scatterer.
  Its `source code <https://data.mendeley.com/datasets/8ks43djgyb/1>`__ is free for non-profit use.
- `CAVLEED <https://doi.org/10.1016/0010-4655(80)90005-3>`_ (1980) calculates diffracted intensities
  in full. Its `source code <https://data.mendeley.com/datasets/rds5ssmd7x/1>`__ has the same terms.
- `DL_LEED <https://doi.org/10.1016/S0010-4655(01)00168-0>`_ (2001) is a modular package from Daresbury.
  It has a partial implementation of tensor LEED (`ViPErLEED paper`_, p. 013005-4, reference 39).
  We found the paper but no current download.
- `EasyLEED <https://github.com/andim/easyleed>`_ extracts measured I(V) curves from images.

.. _choosing_how:

How we compared
===============

**Scope.** We checked the project pages, manuals and papers linked above. We also searched GitHub,
PyPI and the literature for LEED I(V), tensor LEED and multiple scattering programs in use since
2016. We counted a program as a solver if it calculates intensities from an atomic model.
A published example does not establish that the software is still maintained.

**Where the code comes from.** `Georg Held's account`_ dates CLEED to Cambridge in 1994.
He describes writing it from scratch in C. The aim was to change the surface without recompiling.
The :doc:`original manual <manual/part-2/ch06-program-description>` credits Pendry for layer
doubling between layers and Van Hove and Tong for the combined-space method within a layer.

**Checking an important result.** Repeat the calculation with an independent program.
The `SATLEED`_ history traces its Fortran code through ATLEED to Van Hove and Tong.
The `ViPErLEED paper`_ describes the same tradition for the TensErLEED reference calculation.
TensErLEED gives a separate implementation check on CLEED. A common physical approximation
or an input used in both is outside that check.

**CLEED against TensErLEED.** In December 2026 the relative intensity difference was below 0.06 %
for Cu(111), Ag(100) at oblique incidence and Ir(100)-2×1-O. This comparison combines beams
and energies. It gives no bound for an individual beam or another surface.

.. _Georg Held's account: https://github.com/empa-scientific-it/cleedpy/blob/v0.1.6/docs/index.md#cleedpy-package

.. _choosing_speed:

Speed
-----

We timed the calculations on an Apple M4 Max in December 2026, excluding compilation.
These results are for O on Ni(100) with 105 beams and 15 energies.

.. list-table::
   :header-rows: 1
   :widths: 52 24 24

   * - Program
     - 1 thread
     - Several threads
   * - CLEED, normal build
     - 3.3 s
     - 1.1 s (4 threads)
   * - CLEED, built with :ref:`WITH_BLAS <settings>`
     - 1.3 s
     - 0.4 s (8 threads)
   * - cleedpy, calculation alone and including Python startup
     - 1.6 s, 2.0 s
     - not measured

For a second O on Ni(100) structure we used 51 energies and one thread.

.. list-table::
   :header-rows: 1
   :widths: 52 24 24

   * - Program
     - First structure
     - Each similar one
   * - CLEED, normal build
     - 1.2 s
     - 1.2 s
   * - TensErLEED
     - 1.4 s, or 2.0 s with the tensors for a search
     - about 0.0001 s

TensErLEED also needs some time before the search, about 0.1 s for each position of the three atoms which moved here.
For one structure like this both are about equally fast. For 3000 structures close to the first one, TensErLEED needs
seconds and CLEED an hour. CLEED’s simplex search can try fewer structures than a grid search.
It still needs a full calculation for each one.

Memory and installed size
-------------------------

We measured peak memory for each whole process on an Apple M4 Max on 28th December 2026.
The figures for loading modules and starting Node.js are separate measurements.

.. list-table::
   :class: solver-comparison
   :header-rows: 1
   :widths: 31 38 31

   * - Example
     - Program
     - Peak memory
   * - O on Ni(100), 51 energies
     - CLEED
     - 27 MB
   * -
     - CLEED as WebAssembly in Node.js
     - 74 MB (Node.js alone 39 MB)
   * -
     - TensErLEED reference calculation
     - 7 MB. ViPErLEED used 140 MB just to load its Python modules.
   * - O on Ni(111)-(2×2), 58 energies
     - CLEED
     - 53 MB
   * -
     - CLEED as WebAssembly in Node.js
     - 93 MB
   * -
     - cleedpy with Python
     - 169 MB (114 MB just to load it)

On disk, CLEED as WebAssembly took 0.23 MB (0.09 MB compressed).
The CLEED Python package took about 0.5 MB plus NumPy. With their Python dependencies,
cleedpy took 182 MB and ViPErLEED took 160 MB. ViPErLEED also needs TensErLEED and a Fortran
compiler.

For these small examples, much of the space goes to Python and libraries such as NumPy,
SciPy and ASE before the LEED calculation starts.

Earlier CLEED results
---------------------

For results from older CLEED versions, see :ref:`CLEED's correction record <corrections>`.
The :ref:`vibration correction <correction_displacements>` gives the details of the three
comparisons with TensErLEED.

What we did not test
====================

- We used the authors’ pages and papers for viperleed-jax, SATLEED, AQuaLEED and “Other programs”.
  We did not run those calculations.
- We measured no speed for large unit cells, on Linux or Windows, or for ViPErLEED with several threads.
  In the `ViPErLEED paper`_ (Table I, p. 013005-12), the full reference calculation for
  α-Fe\ :sub:`2`\ O\ :sub:`3`\ (1-102)-(1×1) took 63 minutes with ``N_CORES=1`` and 2.5 minutes
  with ``N_CORES=48``. This setting counts logical cores for parallel work at different energies.
  The authors allowed up to two LAPACK threads per calculation.
- We did not analyse the same measured data with all programs. So this page cannot say which one finds the right
  structure more often, or how much work it is.
- We did not compare searches with sideways shifts, mixed occupations or several domains. CLEED can calculate
  :ref:`mixed sites <mixed_sites>`, but its search does not vary the concentrations.
