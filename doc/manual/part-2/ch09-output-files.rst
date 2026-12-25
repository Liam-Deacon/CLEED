Chapter 9: Output files
=======================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 24-25), compared with the
   programs of December 2026. The complete description of the file is in :ref:`result_file`.

9.1 Results - IV curves
-----------------------

Table 9.1 shows a sample output file for a :math:`p(\sqrt{3} \times \sqrt{3})` H2O / Ru(0001)
overlayer structure. The header of the file consists of lines beginning with ``#``. They
contain information needed e.g. by the R factor program:

``pn``
  Program name (only written by ``cleed_sym``, as ``CLEED_SYM``).

``vn``
  Program version, with the name of the program. (Until December 2026 ``cleed_sym`` wrote ``CLEED_NSYM`` and
  ``cleed_nsym`` into these two lines.)

``rv``
  Commit of the source code from which the program was built.

``ts``
  Creation date and time.

``en``
  Number of energy points, first energy, upper limit of the energy (``ef:``), energy step. The last
  energy can be smaller than the limit.

``bn``
  Total number of beams in output files.

``bi``
  Beam counter, 1st beam index, 2nd beam index, beam set (for each beam).

The header is followed by lines containing the energy (in eV) and the relative beam
intensities in the same order as the beam list separated by blanks. Each energy has one line. It is
broken in Table 9.1 to fit the page. The intensity is 0 if the beam does not exist at this energy, or
if it is smaller than about :math:`10^{-10}`.

``cleed_sym`` writes only one beam of each group of equivalent beams, for the input file of Table 8.1
37 beams instead of 109.

.. code-block:: text

   # ####################################### #
   #            output from CLEED            #
   # ####################################### #
   #vn cleed_nsym (0.1.0 - )
   #rv 0123456789ab 2026-12-24
   #ts Thu Dec 24 20:54:05 2026
   #
   #en 58 32.000000 260.100000 4.000000
   #bn 109
   #bi 0 0.000000 0.000000 0
   #bi 1 -1.000000 0.000000 0
   #bi 2 -1.000000 1.000000 0
   #bi 3 0.000000 -1.000000 0
   #bi 4 0.000000 1.000000 0
   #bi 5 1.000000 -1.000000 0
   #bi 6 1.000000 0.000000 0
   #bi 7 -2.000000 1.000000 0
   #bi 8 -1.000000 -1.000000 0
   #bi 9 -1.000000 2.000000 0
   #bi 10 1.000000 -2.000000 0
   ...
   #bi 104 -3.333333 2.666667 2
   #bi 105 0.666667 -3.333333 2
   #bi 106 0.666667 2.666667 2
   #bi 107 2.666667 -3.333333 2
   #bi 108 2.666667 0.666667 2
   32.00 1.358178e-02 2.887457e-03 1.556297e-03 1.556331e-03 2.887459e-03
   2.887499e-03 1.556333e-03 0.000000e+00 0.000000e+00 0.000000e+00 0.000000e+00
   ... 0.000000e+00 0.000000e+00 0.000000e+00 0.000000e+00 0.000000e+00
   ...
   260.00 4.230729e-03 3.145877e-04 3.476514e-03 3.476852e-03 3.145888e-04
   3.145116e-04 3.476861e-03 5.802968e-04 5.972885e-04 5.972447e-04 5.803783e-04
   ... 5.026260e-05 5.026786e-05 6.797125e-05 6.797211e-05 5.026617e-05

Table 9.1: Sample output file for p(sqrt(3) x sqrt(3)) (H2)O / Ru(0001), calculated by ``cleed_nsym``
from the input file of Table 8.1. The printed manual shows the same beams, but other intensities. They were
calculated in 1998 with version 0.20, and today's programs do not reproduce them. See :ref:`corrections` for the
changes of the results.
