.. _crfac:

crfac
=====

crfac performs a comparison between theoretical and experimental IV curves.
The agreement is quantified in terms of the reliability factor (or R factor),
which is 0 for a perfect fit. For Pendry's R factor :math:`R_p`, about 1 means that the curves are
uncorrelated, and values up to 2 are possible if maxima are at the positions of minima. For most applications
an acceptable :math:`R_p` is <0.1 for very simple models and <0.3 for complicated
structures. The other types have other scales, so do not compare values of different types. The program offers the choice between five different R-factors
that can be used when minimising a structural search. These are :math:`R_1`,
:math:`R_2`, :math:`R_p`, :math:`R_s` and :math:`R_B`. The output R-factor value is the
optimum achieved by shifting the energy axes of the experimental and theoretical I-V
curves with respect to each other. This shift acts as a correction for any non-optimum
value of the optical potential in the LEED calculations, which therefore need not be
optimised by the csearch program. In this way, one dimension is eliminated from the search
parameter space on which the search  program operates,  hence reducing the number of
LEED calculations to be performed. The shift is the same at all energies. Over a long range the potential changes by several eV,
see :ref:`bul_potential_energy`. The assignment of experimental and theoretical I-V
curves  (or average  of  curves) for comparison, and of the relative weight that a
particular I-V curve has in the overall R factor, is performed prior to the search.

.. _crfac_syntax:

Syntax
------

::

    crfac -c <control_file> -t <theoretical_file> [ OPTIONS... ]

.. _crfac_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 24 20 14 42

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-c``, ``--control``
     - file
     - mandatory
     - :ref:`Control file <control_file>` (:file:`*.ctr`). It says which beams belong
       to which experimental curve.
   * - ``-t``, ``--theory``
     - file
     - mandatory
     - :ref:`Result file <result_file>` (:file:`*.res`) of the LEED program.
   * - ``-r``, ``--rfactor``
     - ``r1``, ``r2``, ``rb``, ``rp``, ``rs``
     - ``rp``
     - Type of the R factor, see :ref:`crfac_types`. Capital letters are allowed.
       Only the first two characters are used. Another value is an error.
   * - ``-s``, ``--shift``
     - ``first[,last[,step]]`` in eV
     - ``-10,10,0.5``
     - Range of the energy shifts. The shift is added to the energies of the theory:
       E(experiment) = E(theory) + shift. One number means one shift only. With two
       numbers the step is 0.5. ``last`` must not be less than ``first`` and the
       step must be greater than 0. Write commas between the numbers. Anything else is
       an error. The curves are also compared at energies with this distance, so
       the R factor depends slightly on the step.
   * - ``-v``, ``--potential``
     - number in eV
     - 4.0
     - Imaginary part :math:`V_i` of the optical potential. It must be greater than 0. It is used to
       smooth the curves, for :math:`R_p` and :math:`R_s`, and for the relative
       error. It is not read from the bulk file. See :ref:`crfac_vi`.
   * - ``-w``, ``--write``
     - prefix
     - none
     - Write the compared curves to files: :file:`<prefix>.01e` (experiment) and
       :file:`<prefix>.01t` (theory) for the first line of the control file,
       :file:`<prefix>.02e` for the second, and so on. The curves are
       smoothed and normalised. Both have the same evenly spaced energies in the common range, on the scale of the
       experiment, and the theory is shown with the best shift. The program stops if one of these files is also a file
       which it reads, even if this curve would be left out.
   * - ``-a``, ``--print``
     - ``average``, ``all``
     - ``average``
     - ``all`` also prints the R factor of each group of curves, see :ref:`crfac_groups`.
       Only the first two characters are used. The R factors of the
       single curves are also in the files of ``-w``.
   * - ``-o``, ``--output``
     - file
     - standard output
     - File for the R factors. The standard output is then empty. An old file is
       replaced, but the name of an input file is an error. ``-`` and ``stdout`` mean the standard output.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

The value is always a separate argument: ``-r rp``, not ``-rrp`` or
``--rfactor=rp``. An unknown option or a missing value is an error (exit
status 1).

Versions until December 2026 ignored ``-a`` and ``-o``, and ended with the exit status 1 after ``-h``.

.. _crfac_vi:

Optical potential
^^^^^^^^^^^^^^^^^

:math:`2V_i` determines the smallest resolvable features in the IV curves. The
default of 4 eV is right in most cases. In situations where the interlayer
spacings are very small, such as for intermetallic compounds, :math:`V_i` may need
to be increased (but should remain < 5 eV).

Before the comparison, the theoretical and the experimental curves are smoothed with
a Lorentzian function whose width follows from :math:`V_i`. This is done for all
types of R factors, so ``-v`` also changes :math:`R_1`, :math:`R_2` and :math:`R_B`.
With values below 0.2 eV the curves are not smoothed, and there is a warning.

.. _crfac_output:

Output
^^^^^^

::

    0.248147 0.144857 -6.00 1525.00		#  Rp  RR  shift  range

The line contains four numbers: the best R factor, the relative error
:math:`RR`, the energy shift in eV which belongs to it, and the total length of the
compared energy ranges in eV.

If several curves are compared, the R factor is the mean value with the weights
:math:`w_i \Delta E_i`. :math:`w_i` is ``wt=`` in the control file, and
:math:`\Delta E_i` is the energy range which the two curves have in common. All curves
have the same shift.

:math:`RR = \sqrt{8 V_i / \sum \Delta E_i}`, where :math:`V_i` is the value of ``-v``. A curve with ``wt=0`` is not
used: it changes neither the R factor nor :math:`RR` and the range. All other weights do not enter :math:`RR`, so it is
only an estimate if the weights differ much.

.. _crfac_groups:

R factors of groups
^^^^^^^^^^^^^^^^^^^

Curves with the same number ``id=`` in the control file are a group, for example all integer beams and all beams of
the superstructure. With ``-a all`` there is one more line for each group::

    0.248147 0.144857 -6.00 1525.00		#  Rp  RR  shift  range
    0.145186 0.336861 -6.00 282.00		#  Rp of the group id=1
    0.261789 0.278019 -6.00 414.00		#  Rp of the group id=2
    ...

The four numbers have the same meaning as in the first line, but only the curves of the group are used. The shift is
always that of the first line. It is not the best shift of the group. If each curve has its own number, these are the
R factors of the single curves. If no curve of a group can be compared for this shift, its line is missing and
there is a warning.

.. _crfac_types:

Types of R factors
------------------

:math:`I_t` and :math:`I_e` are the smoothed intensities of theory and experiment.
The sums include all energies which the two curves have in common.

.. list-table::
   :header-rows: 1
   :widths: 10 90

   * - ``-r``
     - Definition
   * - ``r1``
     - :math:`R_1 = \sum |I_t - c I_e| \, / \sum |I_t - \langle I_t \rangle|` with
       :math:`c = \sum I_t / \sum I_e`
   * - ``r2``
     - :math:`R_2 = \sqrt{\sum (I_t - c I_e)^2 / \sum (I_t - \langle I_t \rangle)^2}`
       with :math:`c = \sqrt{\sum I_t^2 / \sum I_e^2}`
   * - ``rb``
     - :math:`R_{B1} = 3 \, (1 - C)` with
       :math:`C = \sum I_t I_e / \sqrt{\sum I_t^2 \sum I_e^2}`
   * - ``rp``
     - Pendry's R factor, see below.
   * - ``rs``
     - The R factor of Imre et al., see :ref:`crfac_rs`.

:math:`R_1` and :math:`R_2` are divided by the variation of the theoretical curve,
not by the sum of the intensities as in most publications. So the values are usually larger
than published ones.

Pendry's R factor
^^^^^^^^^^^^^^^^^

:math:`R_p` compares the shape of the curves, not the intensity. It uses the
logarithmic derivative :math:`L(E)`:

.. math::

   L(E) = \frac{I'(E)}{I(E)}

.. math::

   Y(E) = \frac{L}{1 + V_i^2 L^2} = \frac{I I'}{I^2 + V_i^2 (I')^2}

.. math::

   R_p = \frac{\int (Y_{\mathrm{exp}} - Y_{\mathrm{th}})^2 \, dE}
              {\int (Y_{\mathrm{exp}}^2 + Y_{\mathrm{th}}^2) \, dE}

The Pendry R factor is problematic with experimental noise as it is sensitive to
positions of peaks, not intensity, and therefore noisy data will result in extra
'peaks'. The workaround for this is to smooth or average the experimental data using
a tool such as :ref:`ftsmooth`.

.. _crfac_rs:

Improved :math:`R_s`
--------------------

The improved reliability factor :math:`R_s` uses the same ratio as Pendry's
:math:`R_p`, but replaces the :math:`Y` function with a smooth variant
:math:`Y_s` [Imre2025]_. Using :math:`I(E)` for the intensity and
:math:`V_i` for the optical potential, the definitions are:

.. math::

   y_1 = \frac{\alpha}{V_i^2}\left(\frac{I}{I''} - \frac{(I')^2}{2 (I'')^2}\right) + \beta

   y_2 = \frac{y_1}{\sqrt{1 + y_1^2}}

   Y_s = \begin{cases}
     \dfrac{I'}{\sqrt{I^2 + 4 V_i^2 (I')^2 + y_2^2 V_i^4 (I'')^2}}, & I'' > 0 \text{ and } y_1 > 0 \\
     \dfrac{I'}{\sqrt{I^2 + 4 V_i^2 (I')^2}}, & \text{otherwise}
   \end{cases}

   R_s = \frac{\int (Y_{\mathrm{exp}} - Y_{\mathrm{th}})^2 \, dE}
                {\int (Y_{\mathrm{exp}}^2 + Y_{\mathrm{th}}^2) \, dE}

with :math:`\alpha = 4` and :math:`\beta = 0.15`.

Environment
-----------

:envvar:`RF_HELP_FILE`: text file which ``crfac -h`` shows instead of the built-in help.

.. _crfac_examples:

Examples
--------

These examples work in :file:`examples/models/nicu` after the
:ref:`calculation <cleed_examples>` of :file:`nicu.res`.

Pendry's R factor with the default settings::

    crfac -c Ni111_Cu.ctr -t nicu.res

:math:`R_2`, shifts from -8 to 0 eV in steps of 0.25 eV, :math:`V_i` = 4.5 eV::

    crfac -c Ni111_Cu.ctr -t nicu.res -r r2 -s -8,0,0.25 -v 4.5

Without optimisation of the shift::

    crfac -c Ni111_Cu.ctr -t nicu.res -s 0

The R factor of each group of curves, in the file :file:`nicu.rf`::

    crfac -c Ni111_Cu.ctr -t nicu.res -a all -o nicu.rf

Write the curves of experiment and theory, to plot them::

    crfac -w iv -c Ni111_Cu.ctr -t nicu.res

This writes :file:`iv.01e`, :file:`iv.01t` to :file:`iv.05e`, :file:`iv.05t`. The
first lines contain the beam and its own R factor, then two columns follow: energy in
eV and intensity. The files can be plotted using a graphing package such as gnuplot,
qtiplot, veusz or xmgrace.

Several structures side by side on one surface: :ref:`mixtures`.

Error of the R factor
---------------------

The relative error is :math:`RR = \sqrt{8 V_i / \Delta E}`, where :math:`V_i` is the
imaginary component of the optical potential and :math:`\Delta E` is the energy range
of the data. The program prints it for all types, but it was derived for :math:`R_p` [Pendry1980]_. For :math:`R_p`
it provides the error bars: geometries with an R factor up to
:math:`(1 + RR) \, R_{\text{min}}` cannot be excluded, where :math:`R_{\text{min}}`
is the minimum R factor for the data. The command ``cleed errors`` finds these geometries, see :ref:`accuracy_errors`.

.. [Pendry1980] J. B. Pendry, "Reliability factors for LEED calculations", J. Phys. C: Solid State Phys. 13,
   937 (1980).

.. [Imre2025] Alexander M. Imre, Lutz Hammer, Ulrike Diebold, Michele Riva,
   Michael Schmid, "An improved reliability factor for quantitative low-energy
   electron diffraction", arXiv:2511.05448 (2025),
   https://arxiv.org/abs/2511.05448
