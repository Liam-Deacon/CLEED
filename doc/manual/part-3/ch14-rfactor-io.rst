Chapter 14: Input / output files (R factor program)
===================================================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 40-42), compared with the
   programs of December 2026. The complete description of the control file is in :ref:`control_file`.

14.1 Control file
-----------------

Table 14.1 shows an example R factor control file for a p(1 x 1) Er / Si(111) structure.
Each line defines the correlation of one pair of theoretical and experimental IV curves
using the following syntax:

.. code-block:: text

   ef=<expt. file>:ti=<index list>:id=<ID number>:wt=<weight>

``<expt. file>`` contains one experimental IV curve in the format:

.. code-block:: text

   energy 1 intensity 1
   energy 2 intensity 2

Lines beginning with a ``#`` and blank lines are ignored. The file must have at least two points.

``<index list>`` is a list of indices of beams to be averaged and compared with the
experimental IV curve. The two indices of each beam are in round brackets and can be
preceded by a weighting factor followed by ``*``. The factor can also be behind the beam, as in
``(1,0)*0.5``. Different beams are connected through ``+``, or through ``-`` if a beam shall be subtracted.
The general form is:

.. code-block:: text

   {<weight>*}(<index_1>,<index_2>) + {<weight>*}(<index_1>,<index_2>) + ...

The intensities are added with these factors, they are not divided by the number of beams. This makes no difference
for the R factor, because all types of R factors are independent of a common factor. The indices must be in the results
file of the LEED program. A beam which is not there is left out with the message "Could not find". If none
of the beams of a list is there, ``crfac`` stops with an error. For ``cleed_sym`` use the indices which this
program has selected for each group of equivalent beams.

``<ID number>`` is an integer number attached to this pair of IV curves. With the option ``-a all``, ``crfac``
also calculates partial R factors for all groups of IV curves sharing the same ID number. The average R factor does
not depend on these numbers.

``<weight>`` is a real number, 0 or larger, defining the weight of this pair of IV curves when
calculating the average R factor. This weight (default: 1) will be multiplied with the
energy range which the two curves have in common. A curve with the weight 0 is not used. A negative weight is an error.

Write no blanks before ``=`` and behind the name of the experimental file.

.. code-block:: text

   # Si(111)-Er (1x1)
   # (control file for R factor program CRFAC)
   #
   # Theor. indices are listed for 3-fold rot. symmetry output
   # and a calculation up to 250 eV. Delete if no experimental
   # data are available for certain spots.
   #
   # ef=<experimental input file>
   # ti=<corresponding indices in theoretical input file>
   # id=<group ID> (does not really matter)
   # wt=<weight>
   # : = separator
   #
   ef=Si111_Er_expt_01:ti=(0.00,1.00):id=01:wt=1.
   ef=Si111_Er_expt_02:ti=(1.00,0.00):id=02:wt=1.
   ef=Si111_Er_expt_03:ti=(1.00,1.00)+(2.00,-1.00):id=03:wt=1.
   ef=Si111_Er_expt_04:ti=(0.00,2.00):id=04:wt=1.
   ef=Si111_Er_expt_05:ti=(2.00,0.00):id=05:wt=1.
   ef=Si111_Er_expt_06:ti=(-1.00,3.00)+(1.00,2.00):id=06:wt=1.
   ef=Si111_Er_expt_07:ti=(3.00,-1.00)+(2.00,1.00):id=07:wt=1.
   ef=Si111_Er_expt_08:ti=(0.00,3.00):id=08:wt=1.
   ef=Si111_Er_expt_09:ti=(3.00,0.00):id=09:wt=1.
   ef=Si111_Er_expt_10:ti=(2.00,2.00)+(4.00,-2.00):id=10:wt=1.
   ef=Si111_Er_expt_11:ti=(-1.00,4.00)+(1.00,3.00):id=11:wt=1.
   ef=Si111_Er_expt_12:ti=(4.00,-1.00)+(3.00,1.00):id=12:wt=1.
   ef=Si111_Er_expt_13:ti=(0.00,4.00):id=13:wt=1.
   ef=Si111_Er_expt_14:ti=(4.00,0.00):id=14:wt=1.

Table 14.1: Sample control file for p(1 x 1) Er / Si(111).

The beams of this file need a calculation up to 250 eV. The bulk file of this example,
``examples/models/sier/Si111_Er.bul``, has the line ``ef: 100.1``. With this line ``crfac`` stops at the beam
(0,3), which is not in the results. Use the line ``ef: 250.1`` instead, which is there as a comment, or delete the
lines from number 08 on in the control file.

14.2 Output
-----------

A typical output line is shown below:

.. code-block:: text

   0.318127 0.185645 3.00 928.50 # Rp RR shift range

The first value is the actual R factor, followed by Pendry's RR factor defining the
statistical error (relative to the R factor, see section 4.6 in :doc:`../part-1/ch04-r-factors`). The third
number is the energy shift between the experimental and theoretical IV curves in eV, the last value is the
total overlap (in eV) between experimental and theoretical IV curves, without the weights ``wt``. These values are
followed by a comment specifying them. The shift is added to the energies of the theory. With ``-a all`` there is
one more line for each ID number with curves which can be compared at this shift, see :ref:`crfac_groups`. See also
:ref:`crfac_output`.

(The line above is from the printed manual. The measured curves for it are not available.)
