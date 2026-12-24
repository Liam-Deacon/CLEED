Manual Verification Tasks
=========================

.. _manual-figure-table:

Figures (placeholders)
----------------------

The printed manual refers to four figures, but it does not contain them: it prints "Figure ??", and its list of
figures is empty. So they cannot be taken from the PDF. New figures must be drawn. The table shows where the text refers
to them (pages of the PDF file). Replace the TODO references in the chapter files then.

+----------------------+----------------------+-----------------------------------------+
| PDF page             | Figure reference     | Notes                                   |
+======================+======================+=========================================+
| 9                    | Figure TODO (LEED    | "rear view" LEED optics schematic.      |
|                      | optics)              | Chapter 1 instrumentation section.      |
+----------------------+----------------------+-----------------------------------------+
| 10                   | Figure TODO (SPA-    | SPA-LEED Faraday cup arrangement.       |
|                      | LEED optics)         | Chapter 1 instrumentation section.      |
+----------------------+----------------------+-----------------------------------------+
| 13                   | Figure TODO          | Common surface unit cells + LEED        |
|                      | (unit cells)         | patterns. Chapter 2.1.                  |
+----------------------+----------------------+-----------------------------------------+
| 14                   | Figure TODO          | Superstructure matrix vs Wood notation. |
|                      | (superstructures)    | Chapter 2.1.                            |
+----------------------+----------------------+-----------------------------------------+

.. _manual-table-tasks:

Tables
------

These tables were compared with the PDF and with the programs in December 2026. The page numbers are those which are
printed on the pages.

+----------------------+----------------------+-----------------------------------------+
| Page                 | Table                | Notes                                   |
+======================+======================+=========================================+
| 18                   | Table 8.1            | Sample parameter input file. As printed |
|                      |                      | (one comment is corrected).             |
+----------------------+----------------------+-----------------------------------------+
| 21                   | Table 8.2            | Sample bulk input file. The two lines   |
|                      |                      | ``pb:`` are missing in the print.       |
+----------------------+----------------------+-----------------------------------------+
| 22                   | Table 8.3            | Sample overlayer input file. As printed |
|                      |                      | (one comment is corrected).             |
+----------------------+----------------------+-----------------------------------------+
| 22                   | Table 8.4            | Sample phase shifts input file.         |
|                      |                      | As printed, and as in ``Ru.phs``.       |
+----------------------+----------------------+-----------------------------------------+
| 25                   | Table 9.1            | Sample output file. New values: the     |
|                      |                      | printed ones are from 1998.             |
+----------------------+----------------------+-----------------------------------------+
| 33                   | Table 12.1           | Matrix structure. ``blk_type`` is new.  |
+----------------------+----------------------+-----------------------------------------+
| 35                   | Table 12.2           | Basic matrix functions. As printed.     |
+----------------------+----------------------+-----------------------------------------+
| 41                   | Table 14.1           | R factor control file. As printed.      |
+----------------------+----------------------+-----------------------------------------+
| 48                   | Table 17.1           | SEARCH parameter input file.            |
|                      |                      | As printed.                             |
+----------------------+----------------------+-----------------------------------------+

Equations
---------

The equations were compared with the PDF, and equations 10.3 to 10.5, 12.1, 12.2 and the integral of ``cg`` were
corrected, because the printed ones do not agree with the source code. The PNGs below are cropped from the PDF. They
show the printed version.

.. list-table:: Equation verification snapshots
   :header-rows: 1

   * - Page
     - Equation(s)
     - Verification PNG(s)
   * - 27
     - 10.1-10.3
     - - `doc/manual/verify/equations/eq-10-1.png`
       - `doc/manual/verify/equations/eq-10-2-3.png`
   * - 28
     - 10.4-10.7
     - - `doc/manual/verify/equations/eq-10-4.png`
       - `doc/manual/verify/equations/eq-10-5.png`
       - `doc/manual/verify/equations/eq-10-6.png`
       - `doc/manual/verify/equations/eq-10-7.png`
   * - 30-31
     - 11.2 (cg, blm, gaunt)
     - - `doc/manual/verify/equations/eq-11-cg.png`
       - `doc/manual/verify/equations/eq-11-cg-transform.png`
       - `doc/manual/verify/equations/eq-11-blm.png`
       - `doc/manual/verify/equations/eq-11-blm-transform.png`
       - `doc/manual/verify/equations/eq-11-gaunt.png`
       - `doc/manual/verify/equations/eq-11-memory.png`
