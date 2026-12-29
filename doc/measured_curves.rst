.. _measured_curves:

**************************
Compared with measurements
**************************

We calculated curves for the published structures of five surfaces and compared them with measured curves. Pendry's R
factor is 0.09 to 0.15 for four surfaces and 0.29 for the fifth, nickel, where one height was our assumption. A structure
which is wrong on purpose has 0.57 or more. Five distances of the ideal surfaces were clearly different from the
published ones, and the searches moved them to the published values, within the error bars. A sixth one, on nickel,
agrees only if its source is read as we did (:ref:`measured_height`). In our fit, three distances deep inside of a film
are not fixed: searches from other starts give other values with nearly the same R factor.

**This is no independent proof of the structures.** All curves were measured by others and are used again here. For three
of the five surfaces the published structure was fitted to the same curves with another program. There a small R factor
only shows that this structure fits to these curves with CLEED too. It does not show that the structure is right.
:ref:`measured_origin` says for each surface what was fitted.

.. _measured_r:

R factors
=========

.. list-table::
   :header-rows: 1
   :widths: 34 22 22 22

   * - Surface
     - Published
     - Ideal
     - Wrong
   * - Ag(100)
     - 0.092
     - the same
     - 0.566
   * - TiTe\ :sub:`2`
     - 0.152
     - 0.320
     - 0.781
   * - Ni(111)-O
     - 0.293
     - 0.629
     - 0.763
   * - Ir(100)-O
     - 0.093
     - 0.547
     - 0.700
   * - Fe\ :sub:`2`\ O\ :sub:`3`
     - 0.110
     - 0.645
     - not made

*Pendry's R factor from* :ref:`crfac` *for the published structure, the ideal surface and a structure which is wrong on
purpose.* The "published" structure of nickel is put together from a summary, see :ref:`measured_height`. Small is good. We had written before the first calculation: up to 0.20 is good, up to 0.30 is usable, and
more is a failure.

The surfaces in full: a film of about 4.5 layers of TiTe\ :sub:`2` on Au(111), Ni(111)-(2×2)-O, Ir(100)-(2×1)-O and Fe\ :sub:`2`\ O\
:sub:`3`\ (1-102), the last one up to 350 eV.

.. figure:: _static/figures/measured_curves.svg
   :alt: Measured and calculated curves of four beams of silver. The peaks are at the same energies, some heights differ.
   :width: 520px

   Four of the ten beams of Ag(100). Grey: measured by L. Hammer. Blue: calculated with CLEED for the structure which the
   search found. Each curve is divided by its mean, so the heights of two beams cannot be compared. Nothing is smoothed.
   One shift of the energy, the same for all beams, was fitted.

.. _measured_origin:

What was fitted to the same curves?
===================================

.. list-table::
   :header-rows: 1
   :widths: 20 40 40

   * - Surface
     - Fitted by the authors to these curves
     - From another source
   * - Ag(100)
     - Nothing
     - Structure: another measurement :cite:`measured-Li1991`, equal to the bulk. Vibrations: Debye temperature. The
       files have no :math:`V_i`, so we took 4.5 eV
   * - TiTe\ :sub:`2`
     - Nine heights, vibrations, lattice constant, :math:`V_i`, share of the domains :cite:`measured-Raabgrund2026`
     - Positions in the plane: symmetry
   * - Ni(111)-O
     - Not known for the vibrations and :math:`V_i`
     - Structure: another measurement :cite:`measured-VuGrimsby1990`
   * - Ir(100)-O
     - Positions, vibrations of O and of the first iridium layer, :math:`V_i` :cite:`measured-Imre2025`
     - Vibrations of deeper atoms: Debye temperature
   * - Fe\ :sub:`2`\ O\ :sub:`3`
     - Positions, vibrations of the first layer, angle, :math:`V_i` :cite:`measured-Kraushofer2025,measured-Imre2025`
     - Vibrations of deeper atoms: Debye temperature

*Two surfaces are a test with a structure from elsewhere*, silver and nickel. The silver surface is nearly that of the
bulk, so this test is easy. For silver the authors of the curves also made a fit, with R 0.084. We did not use its
result.

**The curves of nickel** are those of an older example, :file:`examples/models/nio`, which is in CLEED since its first
public version. The files say that they were recorded in April 2001, averaged and smoothed. They do not say who
measured them, and we do not know it. An article about this surface :cite:`measured-Braun2005` exists, but we could not
read it.

.. _measured_height:

The height of the first nickel layer
------------------------------------

Here our "published" structure has an **assumption**. We took the numbers from the summary of a `thesis
<https://doi.org/10.14288/1.0061777>`__ of the first author. It does not say how far the first nickel layer is from the
second one, so we used the distance of the bulk for the three atoms below O. The summary of the article
:cite:`measured-VuGrimsby1990` does give a height, and we had missed it:

.. list-table::
   :header-rows: 1
   :widths: 46 27 27

   * - Structure
     - Ni without O above layer 2
     - R
   * - Our assumption, used in the tables
     - 1.913 Å
     - 0.293
   * - O and the first nickel layer 0.037 Å higher
     - 1.950 Å
     - 0.216
   * - Result of the search
     - 1.983 Å
     - 0.078

The height is that above the mean height of layer 2.

**The raised structure has a lower R than our first one in this calculation.** Nothing else was changed, only the shift
of the energy was fitted again, as always. It is still put together from rounded numbers, and *not the exact published
structure*. The other tables keep 0.293, because that is the comparison which we had planned. The raised structure came
later, when we knew the results. The search does not depend on it, because it started from the ideal surface.

**A second number can be read in two ways.** The summary of the thesis says that the nickel atoms below O move 0.12 Å
towards O, and that the others move towards the bulk. It does not say from where the 0.12 Å are counted:

- *From the nickel atoms without O.* Then the atoms below O are 0.12 Å higher than the others. This is what our files
  have. The search found 0.094 ± 0.020 Å, which agrees.
- *From the height which they would have in the bulk.* With 1.95 Å for the atoms without O, those below O are then about
  0.20 Å higher than the others, and the result of the search does **not** agree.

We do not know which one is meant.

.. _measured_changes:

What we changed after the first results
=======================================

.. list-table::
   :header-rows: 1
   :widths: 46 24 15 15

   * - Change
     - Surface
     - R before
     - R after
   * - Vibrations were too large by :math:`\sqrt{3}`
     - TiTe\ :sub:`2`
     - 0.247
     - 0.152
   * - The same
     - Ir(100)-O
     - 0.147
     - 0.093
   * - Vibrations were too small by :math:`\sqrt{2}`
     - Ni(111)-O
     - 0.305
     - 0.293
   * - Angle 0.89° and not 0°
     - Fe\ :sub:`2`\ O\ :sub:`3`
     - 0.205
     - 0.110
   * - Sideways shift compared without its sign
     - Ni(111)-O, search
     - 0.078
     - 0.078
   * - Nine searches and not one
     - TiTe\ :sub:`2`, search
     - 0.138
     - 0.136
   * - Seven searches and not one
     - Ir(100)-O, search
     - 0.096
     - 0.094
   * - Highest l is 12
     - Ag, TiTe\ :sub:`2`, Ir
     - none
     -

**Most of these changes made R smaller**, so look at their reasons:

- *Factor* :math:`\sqrt{3}`: the authors give the amplitude in three dimensions, we had taken it for that along one
  axis. We found it because our curves differed from the curves which the authors calculated.
- *Factor* :math:`\sqrt{2}`: the input file is from 2001, and such values must be changed, see
  :ref:`correction_displacements`.
- *Angle*: the authors write that the crystal was tilted, and fitted 0.89°.
- *Sign*: the measured curves are the mean of two mirror domains, so both signs are the same structure. With the sign
  the difference from the published value would be 0.094 Å and not 0.046 Å, outside the error bars.
- *More searches*: the first ones had stopped too early, see :ref:`measured_minima`.
- *Highest l*: ``phaseshifts`` 1.0.1 ends at 12. This was decided before the first R factor. With the phase shifts of
  the authors for iridium, l up to 12 gives 0.119 and l up to 14 gives 0.122 (not smoothed).

All rules and changes are in :file:`examples/measured/PROTOCOL.rst`.

.. _measured_positions:

Does a search find the published positions?
===========================================

:ref:`csearch` started from the ideal surface. It fitted 2 coordinates of silver, 9 of TiTe\ :sub:`2`, 7 of oxygen on
nickel and 6 of oxygen on iridium, and for each surface one shift of the energy. All of them are in the table, in Å.
For TiTe\ :sub:`2` and iridium we made more than one search, see :ref:`measured_minima`, and the table has the
structure with the lowest *R*.

.. list-table::
   :header-rows: 1
   :widths: 31 17 26 26

   * - Distance
     - Start
     - CLEED
     - Published
   * - **Ag(100)**
     -
     -
     -
   * - layers 1 to 2
     - 2.036
     - 2.010 ± 0.009
     - 2.036 ± 0.030
   * - layers 2 to 3
     - 2.036
     - 2.048 ± 0.008
     - 2.036 ± 0.030
   * - **TiTe2**
     -
     -
     -
   * - Te to Ti
     - 1.708
     - 1.667 ± 0.019 ✓
     - 1.664 ± 0.024
   * - Ti to Te
     - 1.708
     - 1.705 ± 0.022
     - 1.708 ± 0.024
   * - first gap
     - 3.082
     - 3.031 ± 0.022 ✓
     - 3.042 ± 0.016
   * - Te to Ti, second layer
     - 1.708
     - 1.675 ± 0.031
     - 1.696 ± 0.034
   * - Ti to Te, second layer
     - 1.708
     - 1.693 ± 0.043
     - 1.656 ± 0.059
   * - second gap
     - 3.082
     - 2.995 ± 0.056
     - 3.040 ± 0.038
   * - Te to Ti, third layer
     - 1.708
     - 1.71 to 2.03, not fixed
     - 1.692 ± 0.110
   * - Ti to Te, third layer
     - 1.708
     - 1.31 to 2.28, not fixed
     - 1.658 ± 0.120
   * - third gap
     - 3.082
     - 2.70 to 3.38, not fixed
     - 3.059 ± 0.068
   * - **Ni(111)-O**
     -
     -
     -
   * - O above Ni
     - 1.100
     - 1.113 ± 0.033
     - 1.130 \*
   * - Ni upwards
     - 0.000
     - 0.094 ± 0.020 (✓)
     - 0.120 \*, if read as we did
   * - Ni sideways
     - 0.000
     - 0.024 ± 0.074
     - 0.070 \*
   * - Ni to the axis of O
     - 1.438
     - 1.458 ± 0.020
     - not known
   * - layers 1 to 2
     - 2.033
     - 2.053 ± 0.016
     - not known
   * - heights in layer 2
     - 0.000
     - 0.050 ± 0.015
     - not known
   * - layers 2 to 3
     - 2.033
     - 2.036 ± 0.020
     - not known
   * - **Ir(100)-O**
     -
     -
     -
   * - O above Ir
     - 1.150
     - 1.285 ± 0.020 ✓
     - 1.281 \*
   * - layers 1 to 2
     - 1.917
     - 1.901 ± 0.010
     - 1.900 \*
   * - heights in layer 2
     - 0.000
     - 0.034 ± 0.010 ✓
     - 0.037 \*
   * - two Ir below O
     - 2.712
     - 2.855 ± 0.026 ✓
     - 2.850 \*
   * - layers 2 to 3
     - 1.917
     - 1.920 ± 0.010
     - 1.926 \*
   * - layers 3 to 4
     - 1.917
     - 1.907 ± 0.011
     - 1.919 \*

✓ was clearly different from the published value at the start, and agrees after the search. (✓) depends on how the source
is read, see :ref:`measured_height`. *Not fixed*: other searches
found other values with nearly the same *R*, see :ref:`measured_minima`. \* The data set gives no error: 0.03 Å is
**our assumption**. *Not known*: we have no number. For layers 1 to 2 see :ref:`measured_height`.

*Upwards* and *sideways* are the shifts of the three nickel atoms below the oxygen atom. *Heights* is the difference of
the heights of the two kinds of atoms in the second layer.

**Five distances were clearly different from the published values at the start, and agree after the searches.** This is
the result which counts. A sixth one, *Ni upwards*, agrees only if its source is read as we did, see
:ref:`measured_height`.

**Three distances of TiTe**\ :sub:`2` **are not fixed in our fit.** They are in the third layer and below it.

**The other 11 cannot show anything**, because they agreed already at the start. For one of them, the sideways shift of
nickel, all values from 0 to 0.072 Å are possible.

**Silver has a second check**: another program found 2.008 and 2.051 Å with the same curves :cite:`measured-Tang2026`
(calculated from the coordinates in table 1 of that article). CLEED finds 2.010 and 2.048 Å.

**Oxygen on nickel has a second check for one distance.** X-ray absorption gives 1.85 ± 0.05 Å from O to Ni
:cite:`measured-Pedio1990`, and CLEED finds 1.835 Å. This error is too large to check the small movements of the nickel
atoms. The summary of that article also says that the nickel surface is moved outwards by about 0.15 Å. It does not say
from where this is measured, so we cannot compare it with our distances.

.. _measured_minima:

Several structures with nearly the same R
-----------------------------------------

One search finds one minimum of *R*, and there can be others. So we started the search of TiTe\ :sub:`2` nine times,
with other values for the last distance of Ti to Te and for the gap below it. These atoms are about 15 Å below the
surface.

.. list-table::
   :header-rows: 1
   :widths: 26 20 18 18 18

   * - Start: Ti to Te / gap
     - Found: Ti to Te
     - Found: gap
     - R
     - R, not smoothed
   * - 1.71 / 3.08
     - 1.94
     - 2.99
     - 0.1363
     - 0.1890
   * - 1.41 / 3.08
     - 1.31
     - 3.04
     - 0.1363
     - 0.1905
   * - 2.01 / 3.08
     - 2.28
     - 2.97
     - 0.1372
     - 0.1913
   * - 1.71 / 2.78
     - 1.63
     - 2.70
     - 0.1368
     - 0.1928
   * - 1.71 / 3.38
     - 1.94
     - 3.29
     - 0.1360
     - 0.1874
   * - 1.51 / 2.88
     - 1.61
     - 2.93
     - 0.1380
     - 0.1937
   * - 1.51 / 3.28
     - 1.61
     - 3.32
     - 0.1363
     - 0.1874
   * - 1.91 / 2.88
     - 1.95
     - 2.98
     - 0.1364
     - 0.1897
   * - 1.91 / 3.28
     - 1.95
     - 3.38
     - 0.1362
     - 0.1915

All nine are below the limit :math:`R\,(1 + RR)`, which is 0.152, and 0.209 for the values which are not smoothed (see
:ref:`measured_rule`). This limit is a rule for one distance. It does not say how probable a structure is. **With our
settings and this rule, these curves cannot say which one is right.** You can calculate the table again with ``python
examples/measured/run.py --searches tite2``. The published distance is 1.658 ± 0.120 Å. The lowest *R*, 0.1360, belongs
to 1.94 Å, which is 0.29 Å more. But 1.61 Å has 0.1363. The six distances above are the same in all nine, within 0.01
Å.

**What this depends on.** It is true for our calculation: nine heights and one shift of the energy were fitted from
these nine starts, with our phase shifts up to l = 12, a constant real potential, these 16 beams from 40 to 510 eV, and
the smoothing of ``crfac``. Other settings can fix these distances better.

It does not say that the published structure or its error bars are wrong. The authors also fitted the vibrations,
:math:`V_i` and the share of the domains, with another program. We kept them fixed.

**The published error bars answer another question.** The authors made two kinds of scans
:cite:`measured-Raabgrund2026`. In one, the height of a single atom changed, and all other parameters kept their best
values. In the other, one gap changed, and all other distances between the atoms stayed the same. Our searches moved all
nine heights. So our range from 2.70 to 3.38 Å is no error bar, and the authors have no number for the same question. It is
also another gap than the two which they scanned:

.. list-table::
   :header-rows: 1
   :widths: 22 39 39

   * -
     - Error bars of the authors
     - Our nine searches
   * - Question
     - How far can one value change before *R* reaches the limit?
     - Which structures below the limit are found from other starts?
   * - What moves
     - One gap, or the height of one atom. Full dynamical calculation
     - Nine heights at the same time
   * - Gap 1, lower Te of layer 1 to upper Te of layer 2
     - −0.016, +0.014 Å (``vdw01``)
     - The nine results differ by 0.003 Å
   * - Gap 2, lower Te of layer 2 to upper Te of layer 3
     - −0.038, +0.032 Å (``vdw02``)
     - The nine results differ by 0.007 Å
   * - Gap 3, lower Te of layer 3 to upper Te of layer 4, which is fixed
     - Not scanned as a gap. The height of the lower Te of layer 3 alone, which changes this gap and the distance above
       it: −0.068, +0.058 Å
     - **2.70 to 3.38 Å**
   * - Curves
     - 3520 eV together
     - The same measured curves, 3522 eV together after the shift
   * - Two mirrored domains
     - 82 : 18, fitted
     - 82 : 18, fixed
   * - :math:`V_i`
     - 5.8 eV, fitted
     - 5.8 eV, fixed
   * - Angle of incidence
     - 0.54°, effective angle, fitted
     - 0°
   * - Fitted at the best structure
     - 19 parameters
     - Nine heights and the shift of the energy

*A layer is Te-Ti-Te, counted from the surface.* The film has nominally 4.5 layers. The authors calculated four, and the
lowest one was fixed. We fitted three layers on a bulk crystal. The numbers of the authors are from their plots, page 1 and 2 of
``error_full-dynamic_multilayer_tite2.pdf`` in :cite:`measured-RaabgrundData2026`, also at `arXiv
<https://arxiv.org/src/2602.16647v1/anc/tite2-multilayer/error_full-dynamic_multilayer_tite2.pdf#page=2>`__. The phase
shifts and the programs are different too.

**Each search was started once more from its own result.** For TiTe\ :sub:`2` this lowered *R* by up to 0.004, so one
run of :ref:`csearch` stopped too early. For silver and nickel *R* stayed the same. For iridium *R* fell by 0.003 (up
to 350 eV), so we made six more starts there. Five of the seven searches end in the same structure, within 0.01 Å. The
other two started with the oxygen atom 0.2 or 0.3 Å lower and ended with *R* 0.37, which is far too large.

.. _measured_rule:

How the numbers are made
========================

Pendry's R factor :cite:`measured-Pendry1980` compares the curves by the function *Y*, which depends on the slope of
the intensity *I* and not on its height:

.. math::
   :label: measured_pendry

   \begin{gathered}
   R_P = \frac{\sum \int (Y_e - Y_t)^2 \, dE}{\sum \int (Y_e^2 + Y_t^2) \, dE} \\
   Y = \frac{L}{1 + V_i^2 L^2}, \qquad L = \frac{1}{I} \frac{dI}{dE}
   \end{gathered}

The sum is over all beams, *e* is the experiment and *t* the theory. :math:`V_i` is the imaginary part of the potential
in eV, ``vi:`` in the bulk file. *R* is 0 for equal curves, and about 1 for curves which have nothing in common.

:ref:`crfac` smooths both curves before it compares them. For a good fit its values are usually lower than those of a
program which does not smooth. For a bad fit they can be higher: the ideal nickel surface has 0.629 with and 0.595
without smoothing. For a comparison with articles we wrote a separate program from the equation,
:file:`examples/measured/pendry.py`. "Not smoothed" on this page means that we did not smooth. The curves of nickel were
smoothed before they came into CLEED. The published structure of nickel is put together from a summary
(:ref:`measured_height`).

.. list-table::
   :header-rows: 1
   :widths: 36 32 32

   * - Published structure
     - CLEED
     - The authors
   * - Ag(100)
     - 0.188
     - 0.173
   * - TiTe\ :sub:`2`
     - 0.204
     - 0.120
   * - Ni(111)-O
     - 0.317
     - not known
   * - Ir(100)-O
     - 0.162
     - 0.090
   * - Fe\ :sub:`2`\ O\ :sub:`3`
     - 0.181
     - 0.161

*R factors of the published structure without smoothing.* The value of the authors for iron oxide is for the same
energies as ours, from their calculated curves. For all energies they give 0.154.

The R factors of the authors are lower in all four cases. Their articles and files say this:

- *Silver*: 0.173 is for the same structure, and nothing was fitted. In their program the real part of the potential
  depends on the energy :cite:`measured-Kraushofer2025`. CLEED can do this too, see :ref:`bul_potential_energy`, but
  here it is constant.
- *TiTe*\ :sub:`2`: they fitted 19 parameters to these curves :cite:`measured-Raabgrund2026`. One is an effective
  angle of incidence of 0.54°. We did not use it.
- *Iridium and iron oxide*: they fitted the structure with their own program, and CLEED used it as it is.

How much each point changes R is not known.

.. _measured_errors:

Error bars
----------

We changed one distance by 0.03 Å to both sides and drew a parabola through the three values of *R*. The error bar is
the change which increases *R* to :math:`R\,(1 + RR)`, with :math:`RR = \sqrt{8 V_i / \Delta E}` and the energy range
:math:`\Delta E` of all beams together :cite:`measured-Pendry1980`. All other distances stay fixed. For two distances
of TiTe\ :sub:`2` we also searched for the real limit:

.. list-table::
   :header-rows: 1
   :widths: 40 30 30

   * - Distance
     - Parabola
     - Real limit
   * - Te to Ti, first layer
     - ± 0.019 Å
     - −0.018, +0.019 Å
   * - Ti to Te, third layer
     - ± 0.088 Å
     - −0.100, +0.123 Å

**These error bars are only valid around one minimum.** For the last distance of TiTe\ :sub:`2` they are about 0.1 Å,
but :ref:`other structures <measured_minima>` between 1.31 and 2.28 Å are below the same limit. Only searches from
other starts show this.

.. raw:: html

   <details><summary><strong>Check yourself:</strong> your R factor from crfac is 0.15, and an article about the same surface has 0.19.
   Is your structure better?</summary>

You cannot say this. crfac smooths the curves, most other programs do not, and this alone can make the difference.
Compare numbers which were made by the same program with the same :math:`V_i`, the same beams and the same energies.

.. raw:: html

   </details><p></p>

Settings
--------

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Setting
     - Rule
   * - Phase shifts
     - ``phaseshifts`` 1.0.1 with its normal settings, own ones for each kind of place
   * - Highest l (``lm``)
     - Phase shifts of the next l below 0.01 rad, but at most 12
   * - :math:`V_i`, vibrations, domains
     - The values of the data set, see :ref:`measured_origin`
   * - Real potential
     - Constant (``vr: -10``), and one shift of the energy is fitted
   * - Steps of the energy
     - 3 eV, or 4 eV if the curves end at 350 eV or below
   * - Angle
     - Normal incidence, 0.89° for iron oxide

.. _measured_again:

Calculate it again
==================

In the folder of the source code, with the Python package:

.. code-block:: console

   $ pip install .
   $ python examples/measured/run.py
   case     structure   R crfac     RR  R plain  to 350 eV  shift  range     s
   ag100    published     0.092  0.093    0.188      0.174   7.75   4198    24
   ag100    fitted        0.056  0.093    0.119      0.105   7.00   4199    21
   ag100    wrong         0.566  0.093    0.647      0.494   1.50   4203     7
   tite2    published     0.152  0.115    0.204      0.183   7.75   3520    23
   tite2    start         0.320  0.115    0.440      0.387  14.25   3508    24
   tite2    fitted        0.136  0.115    0.187      0.186   6.75   3522    28
   tite2    wrong         0.781  0.115    0.795      0.700   9.00   3518    14
   ni111-o  published     0.293  0.139    0.317      0.317   0.75   1645    36
   ni111-o  raised        0.216  0.139    0.223      0.223   2.25   1647    11
   ni111-o  start         0.629  0.139    0.595      0.595   2.50   1646    47
   ni111-o  fitted        0.078  0.139    0.117      0.117   3.00   1646    51
   ni111-o  wrong         0.763  0.139    0.774      0.774   2.25   1647    36
   ...
   ag100                    start  fitted     +-  published     +-  difference
     d12                    2.036   2.010      -      2.036  0.030      -0.026
     d23                    2.036   2.048      -      2.036  0.030       0.011

The first set takes about 6 minutes on a busy computer. ``--all`` adds the two slow surfaces, ``--errors`` calculates
the error bars, and ``--fit`` searches once from the ideal surface (not for iron oxide, and not on Windows). For your
own surface, copy one of the folders and read :ref:`file_formats`.

What this does not show
=======================

- *That a structure with a small R factor is right.* It is only better than the others which were tried.
- *How exact CLEED is for other experiments.* All curves are for a beam which is perpendicular to the surface, or
  nearly. There is no molecule and no magnetic order.
- *Anything about energies above 350 eV with heavy atoms and all partial waves.* ``phaseshifts`` 1.0.1 ends at l = 12,
  and tellurium, silver and iridium need more there.

Common mistakes
===============

.. list-table::
   :header-rows: 1
   :widths: 34 33 33

   * - What you see
     - Reason
     - What helps
   * - All curves are too weak at high energies, and R is too large
     - Vibrations of another program with another meaning
     - ``dr1`` is the amplitude in three dimensions, :math:`\sqrt{3}` times that along one axis: :ref:`displacements`
   * - R is good up to 300 eV and bad above
     - ``lm`` is too small, or the phase shifts end at a low l
     - Look at the last column of the phase shifts at the highest energy
   * - Beams which should be equal are different in the experiment
     - The beam was not perpendicular to the surface
     - Fit the angle first, ``sa: 1`` in :ref:`csearch`
   * - Half-order beams fit badly, the others well
     - Domains with other weights
     - Change the weights in the control file, :ref:`crfac`
   * - A search gives a strange distance for a deep layer
     - The curves hardly see this layer, or the search stopped too early
     - Start again from other heights and from the result. If different heights have nearly the same R, the curves do not
       fix them

.. _measured_sources:

Sources
=======

.. list-table::
   :header-rows: 1
   :widths: 24 38 38

   * - Surface
     - Measured curves
     - Structure
   * - Ag(100)
     - L. Hammer, unpublished, `documentation of ViPErLEED
       <https://www.viperleed.org/stable/content/calc/examples.html>`__, CC BY 4.0
     - Other measurement :cite:`measured-Li1991`. The same curves :cite:`measured-Tang2026`
   * - TiTe\ :sub:`2`/Au(111), about 4.5 layers
     - :cite:`measured-RaabgrundData2026`, CC BY 4.0
     - :cite:`measured-Raabgrund2026`
   * - Ni(111)-(2×2)-O
     - Older example of CLEED, not known who measured them. Article about this surface, which we could not read
       :cite:`measured-Braun2005`
     - Other measurement :cite:`measured-VuGrimsby1990`
   * - Ir(100)-(2×1)-O
     - Documentation of ViPErLEED, CC BY 4.0
     - :cite:`measured-Imre2025`, article about this surface :cite:`measured-Ferstl2016`
   * - Fe\ :sub:`2`\ O\ :sub:`3`\ (1-102)-(1×1)
     - :cite:`measured-KraushoferData2024`, CC BY 4.0
     - :cite:`measured-Kraushofer2025`

Please cite the authors if you use their curves. :file:`examples/measured/LICENCES.rst` has the notices of the licences
and what we changed, and :file:`examples/measured/DATA_SETS.rst` other measured curves which we found.

References
==========

.. bibliography::
   :filter: docname in docnames
   :keyprefix: measured-
