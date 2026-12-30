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
training peaks. Only A predicts the other two peaks. The limit of 0.10
is for these invented curves.

.. code-block:: python

   import json
   import numpy as np
   import cleed
   from cleed.fitting import Objective
   from cleed.heldout import rank, score, split, training

   energy = np.arange(40., 141.)
   beams = [(1, 0), (0.5, 0), (2, 0), (1.5, 0)]

   def model(error):
       """Move the last two peaks by error eV."""
       centres = np.array([70, 80, 90 + error, 100 + error])
       y = 0.2 + np.exp(-((energy[:, None] - centres) / 5)**2)
       return cleed.Curves(energy, beams, y)

   observed = model(0)
   plan = split(observed, groups=[[b] for b in beams], held_out=beams[2:])
   reference = training(observed, plan)
   records = {}
   for name, error in [("A", 0), ("B", 8)]:
       theory = model(error)
       trial = training(theory, plan)
       objective = Objective(cleed.InputFile(""), [], [], lambda surface, values: trial,
                             reference, solver="peaks/1", inputs={}, budget=1,
                             vi=plan["vi"], shift=(-5, 5, 0.5))
       records[name] = score(observed, theory, plan, objective([]))
   saved = json.dumps(records, allow_nan=False)
   result = rank(json.loads(saved), limit=0.10)
   assert result["outcome"] == "one" and result["inside"] == ["A"]
   for row in records["B"]["held_out"]["beams"]:
       print(row["beam"], row["r"], row["range_ev"], row["points"])

The largest beam R comes first. Each row also lists the compared
intervals in eV. For a search, pass only the training reference to
``Objective``. Call ``fit`` as in :doc:`fitting`. Calculate all beams at
the returned coordinates and pass those curves and the fit result to
``score``. It checks the training data and repeats the training comparison.
Save the fit record alongside the score. The score includes the split.
To repeat the check later, ``score`` also accepts the dictionary from
``result.to_record()`` for a training fit.

Keep equivalent beams together
-------------------------------

Give each observed index once, including singletons. To group by surface
symmetry instead, replace ``groups=...`` with
``symmetry=cleed.find_symmetry(surface, bulk)``. Use the measured incidence
angle in the bulk file. Use manual groups if domain averaging adds
equivalences. To draw roughly half the groups, replace ``held_out=...``
with ``seed=17``. The split records the seed and both lists.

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
     - Keep the split, measured data, optical potential, shift grid
       and compared intervals per beam identical. Pad the calculated
       energy range if different shifts move the ends of the overlap.

Read the ranking
----------------

For the smallest held-out R and the sum :math:`\Delta E` of the held-out
beam ranges, use Pendry's increment (:ref:`accuracy_derivation`). Both
:math:`V_i` and :math:`\Delta E` are in eV.

.. math::

   RR = \sqrt{8 V_i / \Delta E}, \qquad R_{\rm limit} = R_{\min}(1+RR).

Count candidates whose held-out R is at or below both this value and
your absolute maximum. The outcome is ``one``, ``several`` or ``none``.
The ranking lists training and held-out R for every structure.

These minimum data rules are practical checks. RR assumes independent
peaks. Held-out beams of the same surface at the same angle are not
an independent experiment. Incorrect phase shifts can affect both
parts. Do not use these beams to tune the fit or choose the split
after seeing the scores. This procedure has been tested with invented
curves only.
