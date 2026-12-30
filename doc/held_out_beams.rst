.. _held_out_beams:

Predict held-out beams
======================

Does a structure predict beams left out of its fit? Choose the groups,
the split and an absolute maximum for Pendry's R before comparing
structures. Fit each structure on the training beams alone. Keep its
energy shift fixed when scoring every held-out beam.

A small comparison
------------------

This example needs ``cleed_core``. Both fixed structures reproduce the
training peaks. Only A predicts the other two peaks. B also needs a shift of
−2 eV. The limit of 0.10 is for these invented curves.

.. code-block:: python

   import json
   import numpy as np
   import cleed
   from cleed.fitting import Objective
   from cleed.heldout import rank, score, split, training

   energy = np.arange(40., 141.)
   beams = [(1, 0), (0.5, 0), (2, 0), (1.5, 0)]

   def model(offset, error):
       """Shift all peaks by offset eV and the last two by a further error eV."""
       centres = np.array([70, 80, 90 + error, 100 + error]) + offset
       y = 0.2 + np.exp(-((energy[:, None] - centres) / 5)**2)
       return cleed.Curves(energy, beams, y)

   observed = model(0, 0)
   plan = split(observed, groups=[[b] for b in beams], held_out=beams[2:])
   reference = training(observed, plan)
   records = {}
   for name, offset, error in [("A", 0, 0), ("B", 2, 8)]:
       theory = model(offset, error)
       objective = Objective(
           cleed.InputFile(""), [], [], lambda surface, values: training(theory, plan),
           reference, solver="peaks/1", inputs={}, budget=1,
           vi=plan["vi"], shift=(-5, 5, 0.5),
       )
       records[name] = score(observed, theory, plan, objective([]))
   saved = json.dumps(records, allow_nan=False)
   result = rank(json.loads(saved), limit=0.10)
   assert result["outcome"] == "one" and result["inside"] == ["A"]
   assert records["B"]["training"]["shift_ev"] == -2
   assert result["range_ev"] == 180
   for row in records["B"]["held_out"]["beams"]:
       print(row["beam"], row["r"], row["range_ev"], row["points"])

The largest beam R comes first. The training fit keeps its own overlap.
For each held-out beam, ``score`` cuts the measured curve to the samples
covered by theory at **every shift on the grid**. It then uses only the
fitted shift. Here both structures cover 45 to 135 eV at every shift.
A beam opening at 60 eV would leave 65 to 135 eV. The comparison stops
if the measured grid is too sparse to preserve a gap.

For a search, pass the training reference to ``Objective``. The calculation
must return ``training(theory, plan)`` at each trial. This selects training
columns before checking their values. Call ``fit`` as in :doc:`fitting`.
After fitting, calculate **all beams** at the returned coordinates for
``score``. It repeats the training comparison. A missing or unusable
held-out beam prevents a complete score.

A consistent record is no proof of its origin. Keep the source curves
and the training result from ``result.to_record()`` (``cleed.fit/2``) to
repeat ``score``. The score includes the split. Use ``cleed.heldout/2``
records for ranking. Repeat ``score`` for older records because their
windows depended on the fitted shift.

Keep equivalent beams together
-------------------------------

Grouping keeps equivalent beams on the same side of the split. It does
not make them independent. If you measured them separately, average
their intensities before splitting. Enter the mean as one beam so its
energy range counts once. Counting it twice makes RR too small.

Give each observed index once, including singletons. To group by surface
symmetry instead, replace ``groups=...`` with
``symmetry=cleed.find_symmetry(surface, bulk)``. Use the measured incidence
angle in the bulk file. Use manual groups if domain averaging adds
equivalences. To draw roughly half the groups, replace ``held_out=...``
with ``seed=17``. Replay uses the saved lists. The seed records how
those lists were chosen.

.. list-table:: Conditions for a comparison
   :header-rows: 1

   * - Check
     - Requirement
   * - Data
     - At least two whole groups per side. Each beam needs at least
       20 eV measured and compared, excluding gaps.
   * - Orders
     - Include integer and fractional orders on both sides whenever
       each occurs in at least two groups. Integer indices are within
       :math:`10^{-6}` of whole numbers.
   * - Input
     - Use ``Curves`` or a control file with one unscaled beam per line,
       unit weights and a common energy grid. Both use the array calculation.
   * - Fit
     - Use Pendry R. Set ``vi`` in eV when splitting (default 4 eV)
       and use the same value in ``Objective``.
   * - Candidates
     - Keep the split, data, optical potential, shift grid and held-out
       windows identical. If windows differ, check the beam opening
       and recalculate over the indicated energy range.

Read the ranking
----------------

Both training and held-out R must be at most ``limit``. To set a separate
training maximum, supply ``training_limit`` before inspecting the results.
If nobody passes both limits, the outcome is ``none`` and there is no
Pendry limit.

Among those that pass, use the smallest held-out R and the summed
held-out range :math:`\Delta E` for Pendry's increment
(:ref:`accuracy_derivation`). Both :math:`V_i` and :math:`\Delta E` are in eV.
Average separately measured equivalent beams first so their range enters
:math:`\Delta E` only once. Even within one group, counting the same
information twice makes RR too small. The same rule applies to
`error bars <accuracy.html#limits>`__.

.. math::

   RR = \sqrt{8 V_i / \Delta E}, \qquad R_{\rm limit} = R_{\min}(1+RR).

Keep candidates that passed both absolute limits and whose held-out R
is at most :math:`R_{\rm limit}`. The outcome is ``one`` or ``several``.
The table shows both R values and gives a reason for each exclusion.

These minimum data rules are practical checks. RR assumes independent
peaks. Held-out beams of the same surface at the same angle are not
an independent experiment. Incorrect phase shifts can affect both
parts. Do not use these beams to tune the fit or choose the split
after seeing the scores. This procedure has been tested with invented
curves only.
