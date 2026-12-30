Measured I(V) curves which can be used
**************************************

Searched on 28th December 2026 at Zenodo, DataCite, Figshare, Materials Cloud, NOMAD, TU Wien, Jülich DATA, the data
centre of Oak Ridge, arXiv, and in the examples of other LEED programs. T is the temperature of the measurement, and
"normal" is normal incidence. All DOIs were checked at Crossref or DataCite. Curves which are only printed in articles
were not digitised.

May be passed on
================

.. list-table::
   :header-rows: 1
   :widths: 15 27 21 21 16

   * - Surface
     - Curves
     - Where, format
     - Licence, exact words
     - Published structure
   * - Ag(100)-(1x1), **used here**
     - 10 beams, 48 to 694 eV, 4203 eV together, normal, T 100 K
     - `Documentation of ViPErLEED <https://www.viperleed.org/stable/content/calc/examples.html>`__, zip with
       ``EXPBEAMS.csv``. Unpublished data of L. Hammer
     - "The ViPErLEED documentation is released under the Creative Commons Attribution 4.0 International (CC BY 4.0)
       license."
     - R 0.084 in the documentation. Other measurement: `Li et al. 1991 <https://doi.org/10.1103/PhysRevB.43.7305>`__,
       no relaxation, ± 0.03 Å
   * - Ir(100)-(2x1)-O, **used here**
     - 27 beams, 16 to 692 eV, 9694 eV together, normal, two domains, T 100 K
     - The same documentation, and with the results `10.48436/xsptw-81983 <https://doi.org/10.48436/xsptw-81983>`__, CSV
     - As above, and "Creative Commons Attribution 4.0 International"
     - R 0.089. Article: `Ferstl et al. 2016 <https://doi.org/10.1103/PhysRevB.93.235406>`__
   * - TiTe\ :sub:`2`/Au(111), film of about 4.5 layers, **used here**
     - 16 beams, 40 to 510 eV, 3530 eV together, normal, two domains 82:18, T 100 K
     - `10.5281/zenodo.19706033 <https://doi.org/10.5281/zenodo.19706033>`__, CSV and POSCAR
     - "Creative Commons Attribution 4.0 International", "Copyright (C) The Authors"
     - R 0.120, error bars for all atoms: `Raabgrund et al. 2026 <https://doi.org/10.1103/xydg-j877>`__
   * - The same article: TiTe\ :sub:`2` single layer, and Au(111)-(5x√3)-Te
     - Two more sets
     - The same record
     - The same
     - R 0.134, and 0.106 to 0.109
   * - Fe\ :sub:`2`\ O\ :sub:`3`\ (1-102)-(1x1), **used here** up to 366 eV
     - 38 beams, 30 to 750 eV, 11088 eV together, room temperature, 0.9° from normal
     - `10.48436/hgg42-xss85 <https://doi.org/10.48436/hgg42-xss85>`__, CSV
     - "Creative Commons Attribution 4.0 International"
     - R 0.154, error bars: `Kraushofer et al. 2025 <https://doi.org/10.1103/PhysRevResearch.7.013005>`__
   * - Cu(111)-(5x√3)rect-Te
     - 79 beams, 18.5 to 497 eV, about 17500 eV together, normal
     - Documentation of ViPErLEED, CSV
     - As for Ag(100)
     - R 0.174: `Kißlinger et al. 2021 <https://doi.org/10.1103/PhysRevB.104.155426>`__
   * - Pt\ :sub:`25`\ Rh\ :sub:`75`\ (100)-(3x1)-O, Pt(111)-(10x10)-Te
     - Two more sets, large cells
     - `10.48436/xsptw-81983 <https://doi.org/10.48436/xsptw-81983>`__, CSV
     - "Creative Commons Attribution 4.0 International"
     - In the record. Method: `arXiv 2512.09737 <https://doi.org/10.48550/arXiv.2512.09737>`__
   * - Ni(111)-(3x3)-B
     - 9 beams from 60 eV, steps of 1 eV
     - `10.5281/zenodo.18403320 <https://doi.org/10.5281/zenodo.18403320>`__
     - "Creative Commons Attribution 4.0 International", "Copyright(C) by Xiaobin Chen, Isamu Yamamoto, Kazutoshi
       Takahashi, and Takeshi Nakagawa"
     - Probably `10.1021/acsami.6c08634 <https://doi.org/10.1021/acsami.6c08634>`__, the record has no link to it

Already in CLEED
================

These curves are in CLEED since its first public version. The files do not say who measured them, and they have no licence
of their own. We only read them where they are and made no copy.

.. list-table::
   :header-rows: 1
   :widths: 22 30 48

   * - Surface
     - Curves
     - Sources for the structure
   * - Ni(111)-(2x2)-O, **used here**
     - ``examples/models/nio``, text, 10 beams, 72 to 299 eV, 1647 eV together, normal, two mirror domains
     - `Braun and Held 2005 <https://doi.org/10.1016/j.susc.2005.07.024>`__ is about this surface. We could not read it,
       so we do not know if it has these curves. Other measurement:
       `Vu Grimsby et al. 1990 <https://doi.org/10.1016/0039-6028(90)90586-W>`__. For our two reconstructions
       see ``README.rst``.
   * - Ni(111)-Cu, Ru(0001)-benzene
     - ``examples/models/nicu`` and ``rubenz``, text, integer beams, normal
     - `Held 2003 <https://doi.org/10.1007/s00339-002-2005-4>`__, `Held et al. 2001
       <https://doi.org/10.1103/PhysRevLett.87.216102>`__

You may fetch them, but we do not pass them on
==============================================

.. list-table::
   :header-rows: 1
   :widths: 22 30 48

   * - Surface
     - Where
     - Why
   * - LaSrMnO\ :sub:`3` films
     - `10.13139/ornlnccs/1761204 <https://doi.org/10.13139/ornlnccs/1761204>`__, 724 files, 91 MB, with Globus
     - No licence in the record
   * - PTCDA/Ag(100)
     - `10.26165/juelich-data/v2xq53 <https://doi.org/10.26165/juelich-data/v2xq53>`__
     - No licence in the record. The server did not give us the files
   * - Rh(110), Rh(111), Pt(111)-(2x2)-O, Cu-Al(111) and others
     - Examples of `AQuaLEED <https://jan.lachnitt.cz/aqualeed.en.html>`__
     - Free for "Universities and public research institutions" and "non-commercial research purposes"
   * - Examples of the programs of Barbieri and Van Hove
     - `Page of the authors <https://www.icts.hkbu.edu.hk/VanHove_files/leed/leedpack.html>`__
     - "may be freely used, but not distributed"
   * - Tests of viperleed-jax
     - Its repository
     - GPL 3, so this would be allowed. The curves of 10.48436/xsptw-81983 have better notes

Not usable
==========

- V\ :sub:`2`\ O\ :sub:`3`\ (0001) (`10.1021/acs.jpcc.5b06943 <https://doi.org/10.1021/acs.jpcc.5b06943>`__), iron
  silicate on Ru(0001) (`10.1021/acs.jpcc.4c05601 <https://doi.org/10.1021/acs.jpcc.4c05601>`__) and the supplement of
  the article about boron: PDF files, licence CC BY-NC 4.0.
- O/Rh(100) (arXiv 2610.23585) and TaS\ :sub:`2` (arXiv 2008.11472): no files beside the article.
- NOMAD and Materials Cloud: no I(V) curves found. The NIST Surface Structure Database has structures, we did not look
  into it for curves.
- Theses at UBC and TU Wien: printed curves only.
