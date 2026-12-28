Chapter 4: R factors: Comparing Experiment and Theory
======================================================

.. note::
   The printed manual contains only the title of this chapter. The text was written later. It
   follows Pendry [23]_, and the formulas were compared with the source code of :ref:`crfac`.

4.1 Introduction
----------------

The comparison between experimental and theoretical I-V curves is quantified using
reliability factors (R-factors). A good agreement between experiment and theory is
indicated by a low R-factor value. The R-factor serves as the objective function
for structural optimization, guiding the search for the best-fit surface geometry.

Various R-factors have been proposed, each with different sensitivities to particular
features of the I-V curves. The program :ref:`crfac` implements five of them, with
Pendry's R-factor (:math:`R_P`) being the most widely used and the default.
:ref:`crfac_types` lists all definitions.

Before the comparison, ``crfac`` smooths the experimental and the theoretical curves with a Lorentzian
function. Its full width at half maximum is :math:`V_i`, the value of the option ``-v``, see :ref:`crfac_vi`.
This is done for all types of R factors. The curves are not smoothed if this value is below 0.2 eV, and the program gives
a warning then.

4.2 Pendry's R-Factor
---------------------

Pendry's R-factor [23]_ is specifically designed for LEED I-V analysis and is
relatively insensitive to experimental uncertainties in absolute intensities.
It is based on a logarithmic derivative, the L-function:

.. math::

   L(E) = \frac{I'(E)}{I(E)} = \frac{d \ln I(E)}{dE}
   \tag{4.1}

where :math:`I(E)` is the intensity and :math:`I'(E)` its energy derivative.

To avoid numerical instabilities at intensity minima, Pendry introduced the Y-function:

.. math::

   Y(E) = \frac{L(E)}{1 + V_i^2 L(E)^2}
   \tag{4.2}

where :math:`V_i` is the imaginary part of the optical potential (typically 4-5 eV). It is the value of
the option ``-v`` of ``crfac`` (default 4 eV), not the one in the bulk file.

Pendry's R-factor is then defined as:

.. math::

   R_P = \frac{\int (Y_{\text{exp}} - Y_{\text{th}})^2 \, dE}
              {\int (Y_{\text{exp}}^2 + Y_{\text{th}}^2) \, dE}
   \tag{4.3}

In the discrete sum, ``crfrp.c`` uses the slope between consecutive points and
their mean intensity. See :eq:`how-y` and :eq:`how-pendry` for the formula at
a minimum and an example with measured intensities.

The range of :math:`R_P` is from 0 (perfect agreement) to approximately 2 (anti-correlation).
Curves which have nothing to do with each other give about 1.
Typical values for good structural determinations are:

- :math:`R_P < 0.2`: Excellent agreement
- :math:`R_P \approx 0.2-0.3`: Good agreement
- :math:`R_P > 0.4`: Significant disagreement

4.3 Other R-Factors
-------------------

CLEED also supports alternative R-factors. The sums include all energies at which the two curves are compared, all
with the same weight. :math:`\langle I_{\text{th}} \rangle` is the mean value of the theoretical curve.

**R1 (mean absolute difference, option** ``-r r1`` **):**

.. math::

   R_1 = \frac{\sum |I_{\text{th}} - c \cdot I_{\text{exp}}|}
              {\sum |I_{\text{th}} - \langle I_{\text{th}} \rangle|},
   \quad c = \frac{\sum I_{\text{th}}}{\sum I_{\text{exp}}}
   \tag{4.4}

**R2 (mean-square difference, option** ``-r r2`` **):**

.. math::

   R_2 = \sqrt{\frac{\sum (I_{\text{th}} - c \cdot I_{\text{exp}})^2}
                    {\sum (I_{\text{th}} - \langle I_{\text{th}} \rangle)^2}},
   \quad c = \sqrt{\frac{\sum I_{\text{th}}^2}{\sum I_{\text{exp}}^2}}
   \tag{4.5}

These are the formulas of the program. In most publications there are integrals, the differences are divided by
:math:`\int I_{\text{exp}} \, dE` and :math:`\int I_{\text{exp}}^2 \, dE` instead, and :math:`R_2` often has no
square root. Therefore the values of ``crfac`` are usually larger than published ones.

**Rb (correlation of the intensities, option** ``-r rb`` **):**

.. math::

   R_B = 3 \, (1 - C), \quad
   C = \frac{\sum I_{\text{th}} I_{\text{exp}}}
            {\sqrt{\sum I_{\text{th}}^2 \, \sum I_{\text{exp}}^2}}

**Rs:** A modification of :math:`R_P` with a smooth Y-function, see :ref:`crfac_rs`.

All these R factors have different scales. Do not compare the values of different types.

4.4 Energy Shift Optimization
-----------------------------

The optimal inner potential is determined by shifting the energy
scales of experimental and theoretical I-V curves relative to each other to
minimize the R-factor. The shift :math:`s` is added to the energies of the theory. All curves have the
same shift:

.. math::

   E_{\text{exp}} = E_{\text{th}} + s, \quad
   R = \min_s \, R(s)
   \tag{4.6}

This energy shift eliminates one dimension from the parameter space, as the
optimal value can be determined independently for each trial geometry. If the energies of the experiment
are correct, the value ``vr:`` of the calculation plus the shift :math:`s` is an estimate of the inner
potential. For the final result put it into the bulk file and calculate again.

``crfac`` tries all shifts from -10 to 10 eV in steps of 0.5 eV, or those of the option ``-s``.
:ref:`csearch` always uses steps of 0.25 eV. Its range is also -10 to 10 eV, or that of the line ``rfr:`` in the
input file. A shift at the end of the range is a sign that the geometry or the inner potential is far from the right
value.

4.5 Averaging and Weighting
---------------------------

When multiple I-V curves are available, the total R-factor is typically a weighted
average:

.. math::

   R_{\text{total}} = \frac{\sum_i w_i \Delta E_i R_i}{\sum_i w_i \Delta E_i}
   \tag{4.7}

where :math:`w_i` is the user-defined weight (``wt=`` in the :ref:`control file <control_file>`) and
:math:`\Delta E_i` is the energy range which experiment and theory have in common for the i-th beam. ``crfac -a all``
also prints this average for each group of curves with the same ``id=``, see :ref:`crfac_groups`.

4.6 Error Estimation
--------------------

Pendry [23]_ called this quantity a “variance”. It measures uncertainty
on the same scale as the R factor, so “variation” is a better description.
The resulting interval gives a rough indication of confidence in the fitted
coordinate :cite:p:`ch4-Imre2026`.

.. math::

   \Delta R_P \approx R_{P,\min} \sqrt{\frac{8 V_i}{\Delta E_{\text{total}}}}
   \tag{4.8}

Here :math:`\Delta E_{\text{total}}` is the sum of the compared energy ranges
in eV, without curves with ``wt=0``. The estimate assumes independent data.
``crfac`` prints the square root as ``RR`` for all types, although the estimate
applies only to Pendry's R. Structures with
:math:`R_P < R_{P,\min} + \Delta R_P` count as equally good.

For a coordinate :math:`z`, find the two crossings of
:math:`R_{P,\min}+\Delta R_P` around the minimum. Their distances from the
best value estimate the lower and upper errors. Refit correlated coordinates
as :math:`z` varies. The estimate omits systematic errors such as an incorrect
choice of phase shifts. See :ref:`how-search` for measured curves and a height scan.

The `earlier manual <https://github.com/Liam-Deacon/CLEED/blob/8fc88922a7860340522fedc0254754d91d2b5f27/doc/manual/part-1/ch04-r-factors.rst?plain=1#L161-L164>`_
gives typical errors of ±0.02 to 0.05 Å vertically and ±0.05 to 0.10 Å
laterally. Treat these as guides only. For CO on Ni(111), Held reports
0.03 Å vertically and 0.09 Å laterally for nickel. The lighter adsorbates
have lateral errors up to 0.20 Å :cite:p:`ch4-Held2010`.

.. seealso::

   - :doc:`../part-3/ch13-rfactor-general-outline` for CLEED's R-factor program usage
   - :doc:`../part-3/ch14-rfactor-io` for input/output file formats

References
----------

.. [23] \J. B. Pendry, J. Phys. C 13 (1980) 937.

.. bibliography::
   :filter: docname in docnames
   :keyprefix: ch4-
