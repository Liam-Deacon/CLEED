Chapter 13: General outline (R factor program)
==============================================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 38-39), compared with the
   programs of December 2026. :ref:`crfac` describes all options and formulas.

13.1 Program description
------------------------

The R factor program performs the comparison of calculated and experimental IV curves.
The agreement is quantified in terms of the R (reliability) factor. It offers the choice
between five different R factors: R1, R2, Rb [54], Rp [53], and Rs, see
:doc:`../part-1/ch04-r-factors`. (Rs is not in the printed manual.) The search program uses Rp, or another one if
its input file has the line ``rft:``, see :ref:`csearch_rfactor`.
The output R factor value is the optimum achieved by shifting the energy axes of
experimental and theoretical I-V curves with respect to each other. This shift acts as
a correction for any non-optimum value of the real part of the optical potential (``vr:``) in the LEED
calculations, which need therefore not be optimized by the search program. In this way,
one dimension is eliminated from the search parameter space on which the search program
operates, hence reducing the number of LEED calculations to be performed. The assignment
of experimental and theoretical I-V curves (or average of curves) for comparison, and of
the relative weight that a particular I-V curve has in the overall R factor, is performed
by the user prior to the search.

13.2 Syntax
-----------

The general calling syntax of the R factor program is:

.. code-block:: text

   crfac -a <ID flag> -c <control file> -h -o <output file> \
         -r <R factor> -s <shift1,shift2,shift3> -t <theoretical file> \
         -v <optical potential> -w <IV output file>

The options ``-c <control file>`` and ``-t <theoretical file>`` are mandatory for normal
use of the program.

Argument details:

- ``-a <ID flag>`` defines whether only the average R factor is calculated (argument
  ``average``, default) or partial R factors for each subset of IV curves sharing a common
  ID number (argument ``all``). Only the first two characters of the argument are
  significant. The partial R factors are in additional lines below the average. They belong to the energy shift
  of the average, not to their own best shift, see :ref:`crfac_groups`. If no curve of a subset can be compared at this
  shift, there is a warning instead of its line.
- ``-c <control file>`` specifies the control file which defines the correlation between
  experimental and theoretical IV curves. A sample control file is shown in Table 14.1.
- ``-h`` causes the program to show a short list of arguments.
- ``-o <output file>`` specifies the output file where the R factor values are written to
  (default: standard output). An old file with this name is replaced, but never one of the input files.
- ``-r <R factor>`` specifies the R factor to be calculated. Valid arguments are: ``r1``
  (R1), ``r2`` (R2), ``rb`` (Rb1), ``rs`` (Rs), and ``rp`` (Rp, default). In the printed manual ``rb`` gives two
  values, Rb1 and Rb2. The program only calculates Rb1.
- ``-s <shift1,shift2,shift3>`` defines the range (arguments shift1 and shift2) and
  stepwidth (shift3) of energy shifts between experimental and theoretical IV curves in eV
  (default: ``-10,10,0.5``). There must be commas between the numbers, otherwise the program stops with an error.
  With one number there is only this shift, for example ``-s 0``. With two numbers the step stays 0.5 eV.
- ``-t <theoretical file>`` specifies the file containing the theoretical IV curves, i.e.
  the results file from the LEED program.
- ``-v <optical potential>`` specifies the value of the imaginary part of the optical potential used in the
  evaluation of Pendry's R factor (default: 4 eV). It is also used to smooth the curves for all types of
  R factors, see :ref:`crfac_vi`.
- ``-w <IV output file>`` causes the program to write all normalised IV curves as
  energy/intensity pairs to separate files so that they can be plotted. ``<IV output file>``
  specifies the body of the file names to which the number of the pair of curves and the letter ``e``
  (experimental) or ``t`` (theoretical) is added, for example ``<IV output file>.01e``.

Versions until December 2026 ignored the options ``-a`` and ``-o``.

13.3 UNIX-Environment
---------------------

The program has been developed in a UNIX environment and uses a few UNIX specific
features. The most important is the use of environment variables:

``RF_HELP_FILE``
  File to be shown when the ``-h`` option is chosen. This variable can be set using the
  ``export`` or ``setenv`` UNIX commands, respectively, before the program is called. It is
  optional today: without it the program shows its own help text.
