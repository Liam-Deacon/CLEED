.. _fitting:

******************************
Fitting positions from Python
******************************

.. important::

   Tested for heights on a fixed energy grid. Not tested for angles or for fractions of real surfaces.

For a CLEED search with a control file use ``csearch``. A simplex can
stop too early in a flat valley. With ``csearch --repeat 5`` you can
repeat the search from its result.

Use the experimental module ``cleed.fitting`` for another solver or your
own Python function. For each trial ``calculate(surface, values)``
receives a fresh ``cleed.InputFile`` and a dictionary of parameter
values by name. Give the function exactly two required positional
arguments, even if it uses only one. The interface checks this before
the first trial. Return ``cleed.Curves`` with one row per energy in eV
and one column per beam.

Recover a height
================

Here a peak moves by 10 eV for each angstrom of height. We make the
reference curve at 0.12 Å and start the search twice. This example uses
invented curves and the CLEED library supplied with the Python package.

.. code-block:: python

   import json
   import numpy as np
   import cleed
   from cleed.fitting import Group, Objective, Parameter, fit

   energy = np.arange(40.0, 120.5, 0.5)

   def calculate(surface, values):
       """Return one beam on the grid in eV for a height in angstrom."""
       centre = 70 + 10 * surface.atoms[0].z
       intensity = 0.15 + 1 / (1 + ((energy - centre) / 5) ** 2)
       return cleed.Curves(energy, [(1, 0)], intensity[:, None])

   reference = calculate(cleed.InputFile("po: X 0 0 0.12"), {"height": 0.12})
   height = Parameter("height", "angstrom", 0.0, (-0.4, 0.4), 0.04)
   move = Group("height", [(0, "z", 1.0)])
   objective = Objective(
       cleed.InputFile("po: X 0 0 0"), [height], [move], calculate, reference,
       solver="single-peak/1", inputs={}, factor="rs", vi=4.0, budget=200,
       shift=(0, 0, 0.5),
   )
   best = fit(objective, [(-0.10,), (0.20,)])
   print(best.factor, round(best.values[0], 3), best.total)
   assert abs(best.values[0] - 0.12) < 0.002
   saved = json.dumps(best.to_record(), allow_nan=False)

The height should round to 0.120 Å. A variable energy shift could mimic a
change in height for this single peak. The comparison above fixes the
shift at zero. For a single trial, call ``objective([0.10])``.

A parameter has a name, unit, starting value, inclusive bounds and initial
simplex step. Set ``fixed=True`` to keep its value in every start.
Number atoms from zero. A group adds the change in its parameter times
each weight to the original coordinates. Weights are in angstrom per
parameter unit. Contributions from different groups add.

By default the starting value must equal the first coordinate and its
weight must be one. For a displacement from the input structure use
``Group("dz", [(0, "z", 1), (1, "z", -0.5)], relative=True)`` and
start ``dz`` at zero. Atom 1 moves half as far in the opposite direction.
For equal changes in the heights of symmetry partners use
``Group.height("height", cleed.find_symmetry(surface, bulk), 0)``.
Keep the atom order. This helper covers heights only.
For vibrations, in-plane displacements and domain weights see :ref:`fit_model`.

List each parameter that moves no atom in ``free``, for example
``free=["fraction"]``. A missing or misspelled name raises an error.
The solver can read the fraction from ``values["fraction"]``.
The potential used to compare curves is set separately by ``vi``.
A CLEED callback can return ``cleed.calculate(surface, bulk, phase=phase)``
with fixed bulk and phase shifts.

Reading the ends of a search
============================

By default each start runs one bounded simplex. See :doc:`search_methods`
for another search. The simplex stops when all vertices differ
from the best by at most ``tolerance`` in each parameter (default
0.00001 in its own unit). Try several starts. Even a small final simplex
can be far from the minimum.

The budget counts every attempt. A failed trial ends its start and
the next start can run. Read ``best.ends`` in start order for the best
values, R, number of compared points, calls and reason for stopping.
An untried start has zero calls. A start without a valid trial has zero
points and ``None`` for values and R.

At least one start must finish at ``tolerance`` or have only ``fixed``
parameters. Otherwise ``fit`` raises ``FitError``. It also raises
``FitError`` when the budget runs out. The exception keeps ``ends``
and ``best``. The latter is the best valid trial across all starts,
including interrupted starts, or ``None`` if none succeeded. Ctrl-C
raises ``KeyboardInterrupt`` with the same two attributes.

Warnings give R and the number of points for the result. If Python treats
a warning as an error, its ``result`` attribute holds the completed
evaluation or fit. Check that the solver reads the structure if the
initial vertices or the first points of different starts all give the
same R. The interface cannot detect curves returned one trial late.

For each parameter, compare the spread of the converged starts
(``tolerance`` or ``fixed``) with the larger of ``tolerance`` and one
tenth of the initial step. Starts which ended ``early`` do not count. A larger
spread triggers a warning. This check ignores small differences in the
last steps. It gives no error bar. Check also for a shift at the edge
of the scan or a parameter within its last step of a bound. This step
is the final simplex extent from the best point along that coordinate,
the extent returned by a custom search, or the last change between valid
trials if interrupted.

Which factor when?
==================

.. list-table::
   :header-rows: 1
   :widths: 20 40 40

   * - Factor
     - Input and purpose
     - Processing
   * - ``rp`` (default)
     - Use Pendry's factor for a comparison with a Pendry search.
     - CLEED smoothing, interpolation and one shift for all beams.
   * - ``rs``
     - Examine the smooth factor of Imre et al. [SmoothFit]_.
     - The same preparation and shift search. Both factors accept
       different energy steps, irregular grids and gaps.

For either factor, supply a control file with measured curves to use
``crfac``, or a ``Curves`` object to use ``cleed.core.r_factor``.
The default ``vi`` is 4 eV. Set ``shift=(first, last, step)`` in eV.
CLEED adds the shift to theoretical energies. The default scan runs
from −10 to 10 eV by 0.5 eV. The step also sets the maximum spacing of
comparison points. Keep the potential, grid and processing the same
when comparing fits. Never combine totals from different factors.
In a control file a colon ends the path of a data file. On Windows use
a relative path, without a drive such as ``C:``.

The first successful trial fixes the theoretical grid and usable samples
of each compared beam or sum. Later energy values may differ by up to
:math:`10^{-6}` eV from the first grid. Columns can change order and
unused beams can appear or disappear. Every term of a compared ``ti=``
sum must be present. Changes to the reference data raise an error.

A calculated beam starts when its intensity first exceeds
:math:`10^{-10}`. **Angle fits are unsupported when a compared beam
opens or closes inside the energy range.** If its opening moves, the
trial stops and the message names the beam.

Measured intensities can be negative after background subtraction.
Fewer than two usable points give a warning and prevent a score.
Check the point count if the first calculation covers a shorter energy
range than the reference. This gives a warning but the fit can still
use that shorter range. A different winning shift can change the
overlap and point count on otherwise fixed grids. CLEED uses the
common interval at that shift and leaves out gaps.

What is compared?
=================

Let :math:`V=|V_{0i}|` in eV. Primes denote derivatives of intensity
:math:`I` with respect to energy. For each beam the definitions follow
[SmoothFit]_ (page 2, equations 3 to 5, and pages 8 and 9, equations 9 to 12).

.. math::

   R = \frac{\int (Y_{\rm exp}-Y_{\rm th})^2\,dE}
            {\int (Y_{\rm exp}^2+Y_{\rm th}^2)\,dE},
   \qquad Y_{\rm P}=\frac{I I'}{I^2+V^2(I')^2}.

For the smooth factor, where :math:`I''>0`, form

.. math::

   y_1 = \frac{4}{V^2}\left(\frac{I}{I''}-\frac{(I')^2}{2(I'')^2}\right)+0.15,
   \qquad y_2 = \frac{y_1}{\sqrt{1+y_1^2}}.

Use the extra term only near a minimum.

.. math::

   Y_{\rm S} = \frac{I'}{\sqrt{I^2+4V^2(I')^2+C}},\qquad
   C = \begin{cases}
     y_2^2 V^4 (I'')^2 & I''>0\ \text{and}\ y_1>0,\\
     0 & \text{otherwise}.
   \end{cases}

For :math:`R_s` CLEED averages neighbouring :math:`Y` values before
squaring. It forms the ratio for each beam, then takes the weighted
mean of these ratios. The weight is the common energy span times the
control weight (one for arrays). The same beam weighting applies to
:math:`R_p`. Do not compare values for noisy, unsmoothed curves
between programs.

Imre et al. [SmoothFit]_ recommend a step of 0.5 eV or less and describe
the choice of :math:`\alpha=4` and :math:`\beta=0.15` as partly
arbitrary (page 9, including note 13). They advise smoothing first
and note that :math:`R_s` may be slightly more sensitive than
:math:`R_p` to strong noise (page 11, section 4.3 and note 15). Their range of 0.6 to 1.3
times :math:`|V_{0i}|` refers to the smoothing parameter of their I(V)
Curve Editor. Keep the physical potential for ``vi``.

What to save
============

The result gives the factor, total, shift in eV, individual beam scores,
point counts, warnings and number of calls. Each beam has its own
``value`` and its weighted ``contribution`` to the total. Individual
``crfac`` scores have five decimal places. Their weighted sum can differ
slightly from the total, which the program prints to six places. Both
formulas are unchanged by a constant positive intensity multiplier.
The scale is therefore ``None`` (JSON ``null``). Save the JSON record with the versioned calculation
function and any files it needs. Identify the solver in ``solver`` and give
the contents or immutable identifiers of its other inputs in ``inputs``.
Include the bulk, phase shifts, options and any random seed. The record
uses schema ``cleed.fit/2``. It contains the starting surface, moves,
reference data, settings, starts, ends and result. Keep measured data
with their licence notices.

Fractions and height
====================

Run ``python examples/fraction_profile.py`` from the source tree to see how
a change of height can hide a change of area. First ``Objective`` and
``fit`` recover the fraction at fixed height using ``rs``. A separate
profile uses the raw invented intensities so that a common scale
:math:`s` can be fitted. The model is
:math:`s[x I_A+(1-x) I_B+hD]`. Here :math:`D` is the common intensity
change per angstrom and :math:`h` is the height change in angstrom. At each
fraction the script fits the scale alone or the scale and its product with
height. It prints the residual norm divided by the data norm.

For domains with distinct shapes the example recovers 35 percent of A
and a scale of 1.7. Exchanging A and B reverses the profile. For proportional
curves a change of scale can absorb any change of fraction. When :math:`D`
is close to :math:`I_A-I_B` per angstrom, a change in height can compensate
for a change in fraction. The profile becomes flatter.

Supply one column per beam for both the data and the height derivative.
The profile uses all energies and beams together. Assume independent
noise with a standard deviation of 1 percent of the root mean square
intensity. If the minimum relative residual is larger than the stated
relative noise, use that residual instead. This protects against
understated noise. **This check cannot detect a systematic model error
that mimics a change in fraction.**

The Jacobian uses steps of 0.01 in fraction,
1 percent of the fitted scale and 0.01 Å (1 pm) in height. Divide by the
data norm and scale each column to unit length for the condition number.
For the predicted scatter of the fraction, undo those scalings in the
linear least squares response to noise.

The script reports “not determined” if the columns are dependent or the
predicted standard deviation of the fraction reaches 0.05. It rises from
about 0.002 at fixed height to 0.67 with height free. These noise and
resolution choices illustrate the example only. They give no error bars
for a measured surface. The command ``cleed mix`` still uses fixed
structures.

.. [SmoothFit] A. M. Imre, L. Hammer, U. Diebold, M. Riva and M. Schmid,
   “An improved reliability factor for quantitative low-energy electron diffraction”,
   *J. Phys. Condens. Matter* **38**, 105001 (2026).
   `DOI 10.1088/1361-648X/ae4af8 <https://doi.org/10.1088/1361-648X/ae4af8>`_
   (CC BY 4.0).
