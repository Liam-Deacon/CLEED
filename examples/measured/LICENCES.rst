Licences of the measured curves
*******************************

The curves are the work of others. We measured nothing. The files ``curves.csv`` and the structures (``*.inp`` and
``surface.bul``) with values from a data set keep the licence of their source. The programs, the phase shifts and the
texts have the licence of CLEED (GPL 3 or later).

What we changed: other names of the beams, empty lines removed, numbers with five digits. The curves of iron oxide end at
366 eV, and the 16 of its 38 beams which start above 350 eV are left out, because the calculation ends there. The published
structures were written in the format of CLEED. The authors have not checked or approved this work.

Checked on 28th December 2026: each number in ``curves.csv`` is that of the original file, rounded to five digits.

ag100 and ir100-o
=================

Files ``EXPBEAMS.csv`` in the examples of the ViPErLEED documentation,
https://www.viperleed.org/stable/content/calc/examples.html. The data were provided by Lutz Hammer, those of Ag(100) are
unpublished. They are in the folder ``doc`` of https://github.com/viperleed/viperleed (commit bc6fdcb), and the licence
of this folder is::

    ViPErLEED is a comprehensive set of tools for measuring, processing, and
    analyzing quantitative low-energy electron diffraction (LEED) data.

    Copyright (c) 2019–2024, ViPErLEED Developers.
    All rights reserved.


    The ViPErLEED documentation is released under the Creative Commons Attribution
    4.0 International (CC BY 4.0) license. To view a copy of this license, visit
    https://creativecommons.org/licenses/by/4.0/.


    The above copyright statement and this LICENSE file should be included in
    any distributed or derived version, according to the terms of the CC BY
    license.

SHA-256 of the original files::

    ag100    41d7896e9f7958565081340bdd70b48e3082742a0b04cd17caba13d47c021032
    ir100-o  edbcc71186eeaff61b47c88074740a6baf2c92c026921332765ace53a83cf1ed

The published structure of Ir(100)-O is from A. M. Imre, M. Riva, F. Kraushofer, M. Schmid,
https://doi.org/10.48436/xsptw-81983, CC BY 4.0.

tite2
=====

A. Raabgrund, T. Kißlinger, A. Wegerich, L. Hammer, M. A. Schneider, "Data set for Growth and crystallographic structure
of TiTe2 on Au(111)", version 1.0.0, https://doi.org/10.5281/zenodo.19706033, CC BY 4.0
(https://creativecommons.org/licenses/by/4.0/).

File ``tite2_au111_supplement_data.zip``, MD5 8fedab5e20d7f998cf941530b9697aed, folder ``tite2-multilayer``.

fe2o3
=====

F. Kraushofer, A. M. Imre, G. Franceschi, T. Kißlinger, E. Rheinfrank, M. Schmid, U. Diebold, L. Hammer, M. Riva,
"ViPErLEED Supporting Information - LEED-I(V) Fe2O3(1-102)-(1x1)", version 1.0.0,
https://doi.org/10.48436/hgg42-xss85, CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/).

The curves are also in the ViPErLEED documentation, ``EXPBEAMS.csv`` with the SHA-256
f8d2c47c18a1bba5e99dff1c6de87c5be0725d39b357fa7d3545885b6c5bcfd0.

ni111-o
=======

There are no curves in this folder. ``run.py`` reads those of ``examples/models/nio``, which are in CLEED since its first
public version. They do not say who measured them.
