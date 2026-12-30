:orphan:

Which coordinates still differ between starts?
==============================================

Start a fit from two places. If both ends have nearly the same R factor but different coordinates, there are
two explanations. Both ends can be the same surface, for example turned by its symmetry. If they are not,
your curves do not tell you which of the two is right. ``examples/start_spread.py`` lists the coordinates
for which this happens.

It reads one fit which you have already saved. It calculates no new curves.

Try it
------

Here is an invented surface with one atom. Its height ``z`` moves the peak, but ``x`` only makes the whole
curve stronger. Pendry's R factor ignores the strength, so this fit can find ``z`` and cannot find ``x``.
Save this as :file:`two_starts.py` in an empty folder and run it. :doc:`fitting` explains each part.

.. code-block:: python

   import json
   import numpy as np
   import cleed
   from cleed.fitting import Group, Objective, Parameter, fit

   energy = np.arange(40.0, 120.5, 0.5)

   def calculate(surface, values):
       """Invented: z moves the peak, x only makes the whole curve stronger."""
       atom = surface.atoms[0]
       peak = 1 / (1 + ((energy - 70 - 10 * atom.z) / 5) ** 2)
       return cleed.Curves(energy, [(1, 0)], ((0.15 + peak) * (1 + atom.x))[:, None])

   reference = calculate(cleed.InputFile("po: X 0 0 0.12"), {})
   reference.intensity[:, 0] += 0.05 * np.sin(energy / 3)
   moves = [Parameter(name, "angstrom", 0.0, (-0.4, 0.4), 0.04) for name in ("side", "height")]
   groups = [Group("side", [(0, "x", 1.0)]), Group("height", [(0, "z", 1.0)])]
   objective = Objective(cleed.InputFile("po: X 0 0 0"), moves, groups, calculate, reference,
                         solver="invented/1", inputs={}, factor="rp", vi=4.0, budget=400, shift=(0, 0, 0.5))
   both = fit(objective, [(-0.10, -0.10), (0.20, 0.20)])
   with open("fit.json", "w") as file:
       json.dump(both.to_record(), file)

The fit itself warns that the starts ended at different values. Now ask which ones. ``CLEED_SRC`` is the
folder with the source of CLEED::

   $ python "$CLEED_SRC/examples/start_spread.py" --span 80 fit.json
   Solver invented/1 | No alignment | Best #1 R=0.1284, limit=0.2096 (vi=4 eV, span=80 eV)
   inside #2 R=0.1284
   Atom        Axis   Largest difference (Å)   Start
   0 X         x      0.448                    #2
   The difference is below 0.02 Å in 2 of 3 coordinates.

Both starts found the same height. In ``x`` they are 0.45 Å apart with the same R factor. Your number
for ``x`` can be another one, because nothing in this curve holds the atom there.

``--span`` is the sum of the energy ranges of all beams in eV. ``cleed errors`` prints it as ``dE``.

What the answer means
---------------------

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - You see
     - It means
   * - ``inside``
     - This end is as good as the best one, within the limit below. Only these ends are compared.
   * - ``outside``
     - This end is worse. Its coordinates are not in the table.
   * - A row in the table
     - The largest distance of an ``inside`` end from the best end, if it is 0.02 Å or more.
   * - ``#2: height is at its limit``
     - The best point of this start has the largest or smallest value that you allowed. If the limit has no
       physical reason, widen it and fit again.
   * - ``insufficient``
     - Fewer than two ends are left, so there is nothing to compare. Use more starts.

An end is ``inside`` if its R factor is at most one Pendry rise above the best one,

.. math::

   R_{\min} + \mathrm{var}(R), \qquad \mathrm{var}(R) = R_{\min}\sqrt{\frac{8\,V_{0i}}{\Delta E}},

with the damping :math:`V_{0i}` (``vi``) and the span :math:`\Delta E`, both in eV
(J. B. Pendry, J. Phys. C 13 (1980) 937).

Before you draw a conclusion
----------------------------

* **The same surface can look different.** A rotation or mirror of the surface, or a shift by one cell, can
  turn one end into the other. The program does not know the symmetry of your surface, but you can give it,
  as shown below.
* **Each start has its own energy shift.** Two ends can therefore be compared with different parts of the
  measured curves. The wider the shift range of your fit, the more these parts can differ. The saved fit
  keeps only the shift of its best result, so the program cannot check this.
* **No difference is no proof.** All starts may have missed a better structure.
* **This is no error bar.** Use ``cleed errors`` for that.

It needs a finished fit with ``factor="rp"``, moves in Å and fixed solver settings. Give all starts to one
``fit(...)``. Two separate fits cannot be compared, because the file does not say which energies each used.

Give a symmetry of the surface
------------------------------

An operation has three parts, a 2×2 matrix for x and y, a shift in Å, and the new order of the atoms, counted
from 0. For each end the program uses the image which is nearest to the best end. This mirror changes the
sign of x. It shows only how to write an operation, so use those of your own surface.

.. code-block:: python

   import os
   import sys

   sys.path.append(os.path.join(os.environ["CLEED_SRC"], "examples"))
   from start_spread import spread

   mirror = [[-1, 0], [0, 1]]
   spread("fit.json", 80, [(mirror, [0, 0], [0])])
