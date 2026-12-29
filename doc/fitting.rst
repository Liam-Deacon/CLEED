.. _fitting:

******************************
Fitting positions from Python
******************************

The experimental module ``cleed.fitting`` lets you vary atomic coordinates
and compare calculated intensities with reference curves. Supply a function
``calculate(surface)``. It receives a fresh ``cleed.InputFile`` for each
trial and returns ``cleed.Curves``. Rows correspond to energies in eV.
Each column belongs to one beam.

Recover a height
================

Here a peak moves by 10 eV for each angstrom of height. We make the
reference curve at 0.12 Å and start the search twice. This example uses
invented curves and needs only the Python package.

.. code-block:: python

   import json
   import numpy as np
   import cleed
   from cleed.fitting import Group, Objective, Parameter, fit

   energy = np.arange(40.0, 120.5, 0.5)

   def calculate(surface):
       """Return one beam on the grid in eV for a height in angstrom."""
       centre = 70 + 10 * surface.atoms[0].z
       intensity = 0.15 + 1 / (1 + ((energy - centre) / 5) ** 2)
       return cleed.Curves(energy, [(1, 0)], intensity[:, None])

   reference = calculate(cleed.InputFile("po: X 0 0 0.12"))
   height = Parameter("height", "angstrom", 0.0, (-0.4, 0.4), 0.04)
   move = Group("height", [(0, "z", 1.0)])
   objective = Objective(
       cleed.InputFile("po: X 0 0 0"), [height], [move], calculate, reference,
       solver="single-peak/1", inputs={}, factor="rs", vi=4.0, budget=200,
   )
   best = fit(objective, [(-0.10,), (0.20,)])
   print(best.factor, round(best.values[0], 3), best.total)
   assert abs(best.values[0] - 0.12) < 0.002
   saved = json.dumps(best.to_record(), allow_nan=False)

The height should round to 0.120 Å. A variable energy shift could mimic a
change in height for this single peak. The comparison above fixes the
shift at zero. For a single trial, call ``objective([0.10])``.

A parameter has a name, a unit, its value in the starting structure,
inclusive bounds and an initial simplex step. Atom numbers start at zero.
Each term adds the weight times the change in the parameter to the original
coordinate. The weight is in angstrom per parameter unit.
``Group("height", [(0, "z", 1), (1, "z", -0.5)])`` moves the second atom
half as far in the opposite direction. For equal changes of symmetry-related
heights use ``Group.height("height", cleed.find_symmetry(surface, bulk), 0)``.
Keep the atom order. A parameter with ``fixed=True`` must keep its initial
value in every start.

The simplex stops when the spread of each parameter is at most
``tolerance`` (default 0.00001 in the respective units). The best result
across starts may still be a local minimum. The budget covers all starts.
A failed calculation consumes a call and raises an exception.

Which factor when?
==================

.. list-table::
   :header-rows: 1
   :widths: 20 40 40

   * - Factor
     - Input and purpose
     - Processing
   * - ``rp`` (default)
     - Reproduce a Pendry comparison with ``crfac``. Supply a control file
       with its measured curves, or a ``Curves`` object.
     - Uses the program's smoothing and common shift search. The default
       range is −10 to 10 eV in steps of 0.5 eV.
   * - ``rs``
     - Examine the smooth factor of Imre et al. on two sets of curves
       with the same beams and uniform energy grid.
     - Uses the samples as supplied. No smoothing of intensities,
       interpolation or shift search. The separate command ``crfac -r rs``
       processes its inputs before comparison.

For a CLEED calculation the function can return
``cleed.calculate(surface, bulk, phase=phase)`` with the bulk input and
phase shift folder held fixed. For ``rp``, give ``shift=(first, last, step)``
in eV. The program adds the shift to the theoretical energies. The step
also sets the spacing of comparison points. The default ``vi`` is 4 eV.
Keep the potential, grid and processing the same when comparing fits.
Never add or rank totals from different factors.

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

The following numerical choices belong to this interface. For ``rs``
take centred differences over three samples and integrate by trapezoids
over the interior points. This needs at least four energies. Set the local
:math:`Y` to zero if both numerator and denominator vanish. Two flat curves
have no defined R and raise an error. Missing samples and unequal grids also
raise errors. Sum the numerators and denominators separately across beams
before division. For ``rp`` the total comes directly from ``crfac``. It weights
individual ratios by the control weight times the common energy span of
each beam.

What to save
============

The result gives the factor, total, shift in eV, individual beam scores,
point counts, warnings and number of calls. Each beam has its own
``value`` and its weighted ``contribution`` to the total. Individual
``crfac`` scores have five decimal places. Their weighted sum can differ
slightly from the total, which the program prints to six places. Both formulas are unchanged
by a constant positive intensity multiplier. The scale is therefore
``None`` (JSON ``null``). Save the JSON record with the versioned calculation
function and any files it needs. Identify the solver in ``solver`` and give
the contents or immutable identifiers of its other inputs in ``inputs``.
Include the bulk, phase shifts, options and any random seed. The record
contains the starting surface, moves, reference data, settings, starts
and result. Keep measured data with their licence notices.

Fractions and height
====================

Run ``python examples/fraction_profile.py`` from the source tree to see how
a change of height can hide a change of area. This example uses raw invented
intensities so that a common scale :math:`s` can be fitted. The model is
:math:`s[x I_A+(1-x) I_B+hD]`. Here :math:`D` is the common intensity
change per angstrom and :math:`h` is the height change in angstrom. At each
fraction the script fits the scale alone or the scale and its product with
height. It prints the residual norm divided by the data norm.

For domains with distinct shapes the example recovers 35 percent of A
and a scale of 1.7. Exchanging A and B reverses the profile. For proportional
curves a change of scale can absorb any change of fraction. When :math:`D`
is close to :math:`I_A-I_B` per angstrom, a change in height can compensate
for a change in fraction. The profile becomes flatter.

The Jacobian uses unit changes of fraction and scale and one angstrom of
height. Divide it by the data norm. The script reports “not determined”
for a condition number of at least a million or a profile span at most
:math:`10^{-8}`. These checks apply only to this noiseless example.
They give no error bars for a measured surface. The command ``cleed mix``
still uses fixed structures.

.. [SmoothFit] A. M. Imre, L. Hammer, U. Diebold, M. Riva and M. Schmid,
   “An improved reliability factor for quantitative low-energy electron diffraction”,
   *J. Phys. Condens. Matter* **38**, 105001 (2026).
   `DOI 10.1088/1361-648X/ae4af8 <https://doi.org/10.1088/1361-648X/ae4af8>`_
   (CC BY 4.0).
