.. _choosing_a_program:

******************
Choosing a program
******************

- **If you want one program for the whole analysis, take** `ViPErLEED`_. It finds the symmetry, makes the phase shifts,
  and
  runs the calculation and the search. For normal incidence `AQuaLEED`_ automates the analysis
  too.
- **If you want to test very many small changes of one structure, take a program with tensor LEED.** ViPErLEED does this
  for
  positions, vibrations and mixed occupations. For normal incidence there are also `SATLEED`_ and `AQuaLEED`_. CLEED has
  no
  tensor LEED and is :ref:`far slower here <choosing_speed>`.
- **If you want I(V) curves of a given structure in a web page, take CLEED.** In a Python script both are possible: the
  :ref:`Python package of CLEED <python_package>`, or the `interface of ViPErLEED for ASE
  <https://www.viperleed.org/stable/content/api/aseapi.html>`__.
- **If you want to compare structures which are far apart, take a program which calculates each one in full.** CLEED
  always
  does this, and :ref:`csearch` has search methods for a wide range. ViPErLEED needs a new full calculation for each.
- **If a result is important, calculate the final structure with a second program which was written
  independently.** CLEED itself
  shows why: it had :ref:`faults <corrections>` for many years.

We write CLEED, so read this page with that in mind. It compares features, terms and speed. It does not say which
program
has the more accurate results. All facts are from 27 December 2026. If one is wrong or old, please `open an issue
<https://github.com/Liam-Deacon/CLEED/issues>`_.

*Full calculation* means that all multiple scattering is calculated for the given structure. *Tensor LEED* makes one
full
calculation, and then estimates the change of the intensities for small changes of this structure. That is much faster,
but only right for small changes.

The programs
============

.. list-table::
   :header-rows: 1
   :widths: 16 23 25 18 18

   * - Program
     - What it can do
     - Limits and speed
     - Licence, language, systems
     - Maintained? Checked how?
   * - **CLEED** (this one)
     - Full calculation for any angle of incidence. Search for positions and angles with :ref:`six methods <csearch>`.
       :ref:`Data for several angles <caoi_leed>` in one fit. R factors. :ref:`I(V) curves from images <mkiv>`.
       :ref:`Python package <python_package>`, :ref:`C library <library>` for the R factor. Runs in
       :ref:`web pages <webassembly>`, but not the search.
     - No tensor LEED. You must know the symmetry yourself. The search does not fit vibrations. Phase shifts come from
       another program. The bulk needs a gap of 0.79 Å or more between two layers.

       No fixed number of atoms, elements or highest l. But 48 atoms :ref:`in one layer <close_layers>` with l up to 8
       took 1 minute for each energy.

       :ref:`Speed <choosing_speed>`: 0.4 to 3.3 s for a small structure.
     - GPL 3 or later. C.

       Linux, macOS, Windows, browsers.
     - Yes. No release yet, the package for PyPI is in preparation.

       Tests with each change. :ref:`Three surfaces <choosing_how>` against TensErLEED.
   * - `cleedpy`_
     - Its authors call it a Python port of CLEED. Full calculation. Search for the positions of the atoms in the
       overlayer. R factors. One input file in YAML.
     - Its documentation names no tensor LEED. Phase shifts come from another program. We found no statement about the
       number of atoms.

       :ref:`Speed <choosing_speed>`: 1.6 to 2.0 s for a small structure.
     - MIT. Python 3.10 or newer, and C.

       Ready to install on Linux (x86-64) and macOS (Apple silicon). Other systems compile it.
     - Version 0.1.6 of 20 January 2026. The authors call it "pre-alpha".

       Automatic tests, with stored curves of two examples.
   * - `ViPErLEED`_ with `TensErLEED`_
     - Full calculation and tensor LEED. Finds the symmetry and keeps it. Phase shifts with EEASiSSS. Fits positions,
       vibrations and occupations, and with full calculations the angle of incidence. Several domains. Also programs to
       measure I(V) curves from images.
     - Tensor LEED is `normally limited to shifts of 0.2 Å
       <https://www.viperleed.org/stable/content/background/tensor_leed.html>`__, then it needs a new full calculation.
       In one
       run of the search each atom moves along one path, which you choose before. `Highest l
       <https://www.viperleed.org/stable/content/calc/parameters/lmax.html>`__: 18. Needs a Fortran compiler.

       :ref:`Speed <choosing_speed>`: 1.4 to 2.0 s for a small structure, then 0.0001 s for each similar one.
     - ViPErLEED: GPL 3 or later. Parts of TensErLEED, and EEASiSSS, are not under this licence, and
       others may not pass them on.
       Python 3.7 or newer, and Fortran.

       Linux, macOS. For Windows its authors recommend WSL, and say that the direct use is
       experimental.
     - Yes. Version 0.15.0 of 23 December 2026.

       Automatic tests of both parts. `Article with an example <https://doi.org/10.1103/PhysRevResearch.7.013005>`__,
       Fe\ :sub:`2`\ O\ :sub:`3`\ (1-102).
   * - `SATLEED`_ of Barbieri and Van Hove
     - Full calculation and tensor LEED. Fits 30 or more coordinates automatically. R factors. The same page has
       variants for complex structures, for several angles (ATLMLEED), and for structures which exist side by side.
     - Normal incidence only. It cannot use glide planes of the surface. The page speaks of errors in positions, which
       very
       rarely exceed 0.1 Å and are repaired in AQuaLEED. Phase shifts come from another program on the same page.

       Speed not measured.
     - Free to use, but not to pass on. Fortran 77, to compile yourself.
     - Not developed further. The page of the authors recommends it as the most versatile of their packages.

       It says that SATLEED is tested more thoroughly than its variant for complex structures.
   * - `AQuaLEED`_ of J. Lachnitt
     - Runs the whole analysis with the phase shift programs of Barbieri and Van Hove and with a changed version of
       SATLEED.
       Handles the symmetry. Layer doubling for layers which are close together.
     - Normal incidence only. No domains of different structures side by side. Needs a Fortran compiler.

       Speed not measured.
     - Free for academic and non-commercial use, but not to pass on. Python 3 and Fortran 77.

       Linux, Windows.
     - Yes. Newest snapshot of 7 March 2026, which the author recommends for research. For
       learning, the author recommends the older release 2.0.3α, because its examples fit to its documentation.

       Three complete examples.

.. _ViPErLEED: https://www.viperleed.org
.. _TensErLEED: https://github.com/viperleed/viperleed-tensorleed
.. _cleedpy: https://github.com/empa-scientific-it/cleedpy
.. _SATLEED: https://www.icts.hkbu.edu.hk/VanHove_files/leed/leedpack.html
.. _AQuaLEED: https://jan.lachnitt.cz/aqualeed.en.html

Other programs
--------------

- `viperleed-jax <https://www.viperleed.org/projects/viperleed-jax/>`_ is a plugin for ViPErLEED, for tensor LEED with
  gradients and on graphics cards. For one structure of Fe\ :sub:`2`\ O\ :sub:`3` its
  authors `report <https://arxiv.org/abs/2512.09737>`__ less than 15 minutes on one graphics card. On 128 processor
  cores it
  took less than 5.5 hours, and ViPErLEED with TensErLEED about 8.5 hours.
- `LEED90 <https://doi.org/10.1016/j.cpc.2004.05.002>`_ (2004) is a full calculation in Fortran 90. It can use molecules
  as one scatterer, with `TMOL <https://doi.org/10.1016/j.cpc.2004.05.003>`_, and so can CLEED. The `source code
  <https://data.mendeley.com/datasets/8ks43djgyb/1>`__ is free for non-profit use.
- `CAVLEED <https://doi.org/10.1016/0010-4655(80)90005-3>`_ (1980) is a full calculation, too. The `source code
  <https://data.mendeley.com/datasets/rds5ssmd7x/1>`__ has the same terms.
- `DL_LEED <https://doi.org/10.1016/S0010-4655(01)00168-0>`_ (2001) is described in an article. We did not find a page
  to
  get it.
- `SPR-KKR <https://arxiv.org/abs/1504.08198>`_ calculates LEED for magnetic surfaces with the spin of the electron. It
  uses its own self-consistent potential.
- `EasyLEED <https://github.com/andim/easyleed>`_ only measures I(V) curves from images.

.. _choosing_how:

How we compared
===============

**Features, limits and terms.** We read the official pages, the documentation and the repositories of the programs in
the
table on 27 December 2026. For SATLEED we only read its page. The links are in the table.

**CLEED against TensErLEED.** The intensities for Cu(111), for Ag(100) at oblique incidence and for Ir(100)-2×1-O agree
within 0.06 %. This is about the version of CLEED from the end of December 2026. :ref:`This page <corrections>` has the
details
and what older versions did wrong.

.. _choosing_speed:

**Speed.** We measured on one computer (Apple M4 Max, December 2026), without the time to compile. Your structure and
your
computer give other numbers. For O on Ni(100) with 105 beams and 15 energies:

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
   * - cleedpy: calculation, and together with the start of Python
     - 1.6 s, 2.0 s
     - not measured

For a second structure of O on Ni(100), with 51 energies and one thread:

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

TensErLEED also needs some time before the search, about 0.1 s for each position of the three atoms which moved here. So
for
one structure like this both are about equally fast. For 3000 structures close to the first one, TensErLEED needs
seconds and CLEED an
hour. The simplex search of CLEED needs fewer structures than a search on a grid, but a full calculation for each of
them.

What we did not test
====================

- We calculated no intensities with SATLEED, AQuaLEED or any program under "Other programs". What we say about them is
  from
  their pages and articles.
- We measured no speed for large unit cells, on Linux or Windows, or for ViPErLEED with several threads. For these see
  the
  `article about ViPErLEED <https://doi.org/10.1103/PhysRevResearch.7.013005>`__: a full calculation for
  Fe\ :sub:`2`\ O\ :sub:`3`\ (1-102) took 63 minutes on one core and 2.5 minutes on 48.
- We did not analyse the same measured data with all programs. So this page cannot say which one finds the right
  structure
  more often, or how much work it is.
- We did not compare searches with sideways shifts, mixed occupations or several domains.
