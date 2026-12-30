.. _accuracy:

*********************************
Accuracy: settings and error bars
*********************************

After a search two questions are left. Is the *calculation* accurate enough, and how accurate are the fitted *heights*?
Two commands of the :ref:`Python package <python_package>` answer them. They never change your files.

.. list-table::
   :header-rows: 1
   :widths: 46 54

   * - I want to
     - Command
   * - know if ``lm`` and ``ep`` are good enough
     - ``cleed converge project.inp``, see :ref:`accuracy_settings`
   * - write "6.16 ± 0.02 Å" in a paper
     - ``cleed errors project.inp``, see :ref:`accuracy_errors`

If the terminal finds another ``cleed`` first, write ``python3 -m cleed converge`` and ``python3 -m cleed errors``.

The example on this page is one layer of copper on Ni(111), in the folder :file:`examples/models/nicu` of the
source code. Three heights are fitted to six measured beams.

.. _accuracy_settings:

Are the settings good enough?
=============================

``lm`` is the largest angular momentum of the partial waves. ``ep`` decides how many beams travel between the layers,
see :ref:`bul_accuracy`. Better values take longer. The command makes one calculation which is finer in both settings at
the same time, and compares all others with it. It raises ``lm`` of this finest calculation until ``lm`` one step and
two steps below are both good enough:

.. code-block:: console

   $ cleed converge Ni111_Cu.inp -p 2

.. code-block:: text

   6 beams of Ni111_Cu.ctr

   The finest calculation has lm: 9, ep: 1.e-5. All others are compared with it.
   R: Pendry's R factor to the finest calculation. step: to the line before.
   change: largest change of a strong beam, compared with its highest maximum

   lm      R        step     change    time      (ep: 1.e-5)
   4       0.2647   -        113.9 %    2.9 s
   5       0.1488   0.1625    48.1 %    3.5 s
   6       0.0328   0.1014    36.2 %    3.9 s
   7       0.0061   0.0243     9.0 %    4.4 s
   8       0.0005   0.0055     2.4 %    5.3 s
   9       0.0000   0.0005     0.0 %    6.1 s

   ep      R        step     change    time      (lm: 8)
   1.e-2   0.0006   -          2.4 %    3.0 s
   1.e-3   0.0005   0.0001     2.4 %    3.7 s
   1.e-4   0.0005   0.0000     2.4 %    3.7 s
   1.e-5   0.0005   0.0000     2.4 %    5.3 s

   Your bulk file (lm: 9, ep: 1.e-2) is good enough: R = 0.0001.
   But its lm is that of the finest calculation, so this is no test of lm.
   For R up to 0.005 these lines are enough (R = 0.0006):

   lm: 8
   ep: 1.e-2

   This is the change against the finest calculation which was done, and no proof.
   An error which both have is not seen.
   The phase shift files end at: Cu_BVH l = 8, Ni_BVH l = 9.
   ONLY ONE STEP: the phase shifts end at l = 9, so lm: 8 was not compared with a clearly
   finer calculation. Make files with a higher l for a real test.
   Above its last l there is nothing for Cu_BVH. This part was not tested.

Copy the two lines into the bulk file. For the first steps of a search a faster setting is enough.

This is only the change against the finest calculation which was done. It is **no proof**: an error which all of these
calculations have is not seen.

**Two numbers with the name R.** Do not mix them up:

.. list-table::
   :header-rows: 1
   :widths: 30 35 35

   * - Number
     - Compares
     - Question
   * - R of ``cleed converge``
     - Two calculations of the *same* structure
     - Are the settings good enough?
   * - R of the fit, and its limit in :ref:`the next section <accuracy_errors>`
     - A calculation with the *experiment*
     - Is this structure worse than the best one?

A change of the curves by R = 0.005 does not mean that R of the fit changes by 0.005. So 0.005 is only a practical
limit. The real question is how far the fitted heights move. For the example, the three heights were fitted again with
each ``lm``, from the same start and until R did not change by 0.00001:

.. list-table:: Change of the fitted heights with ``lm``, compared with ``lm: 9``
   :header-rows: 1
   :widths: 10 27 21 14 14 14

   * - ``lm``
     - R of the curves to ``lm: 9``, same structure
     - R of the fit
     - Cu (Å)
     - first Ni (Å)
     - second Ni (Å)
   * - 9
     - 0
     - 0.0683
     -
     -
     -
   * - 8
     - 0.0005
     - 0.0671
     - 0.001
     - 0.001
     - 0.001
   * - 7
     - 0.0061
     - 0.0652
     - 0.004
     - 0.002
     - 0.001

R of the fit is even smaller with the worse settings, so it cannot tell you if they are good. The changes of the heights are small compared with the error bars of 0.02 Å below. Test the final settings of your own structure in the same
way: search again from the best structure with one step more in ``lm``. Choose another limit than 0.005 with
``--accuracy``.

**What about the last energy** ``ef`` **?** With a fixed ``lm``, a larger ``ef`` does not change the curves at lower
energies, because CLEED chooses the beams for each energy from ``ep`` and from this energy alone. Without a line ``lm``
(or with ``lm: 0``) it is different: then CLEED takes ``lm`` from ``ef``, so another ``ef`` changes all energies. A
higher energy needs a larger ``lm``. Run the command with the same ``ef`` as your fit.

**If the phase shift files end too early**, the output says ``NOT CONVERGED``. A larger ``lm`` cannot help then, because
the missing phase shifts count as zero. Make files with more partial waves, or use a smaller ``ef``. ``ONLY ONE STEP``
means that the last step was small, but the files have no second one for a real test. This is the case in the example.

.. _accuracy_errors:

How large are the error bars?
=============================

The question is: how far can an atom move before the fit becomes clearly worse? "Clearly" needs a number. Pendry
:cite:p:`accuracy-Pendry1980` gave this one for his R factor. It comes from random errors, see :ref:`accuracy_derivation`:

.. math::
   :label: accuracy_variance

   \mathrm{var}(R) = R_\mathrm{min} \sqrt{\frac{8 \, V_{0i}}{\Delta E}}

.. list-table::
   :header-rows: 1
   :widths: 20 80

   * - Symbol
     - Meaning
   * - :math:`R_\mathrm{min}`
     - R factor of the best structure
   * - :math:`V_{0i}`
     - Imaginary part of the potential in eV, positive here. It must be the one **of the R factor in the fit**. ``csearch``
       uses 4 eV. Use ``-v`` for another value.
   * - :math:`\Delta E`
     - Sum of the energy ranges of all lines of the control file in eV, as far as both curves exist. Lines with ``wt=0`` do not
       count.

All structures with R up to :math:`R_\mathrm{min} + \mathrm{var}(R)` count as equally good. For the example with the
pocket calculator: :math:`\sqrt{8 \cdot 4 / 1553.75} = 0.1435`, times 0.0684 gives 0.0098, so the limit is 0.078. After the
search, the command finds the places where R reaches this limit:

.. code-block:: console

   $ csearch -i Ni111_Cu.inp
   $ cleed errors Ni111_Cu.inp -p 2

.. code-block:: text

   Structure: Ni111_Cu.pmin

   R_min = 0.0684, V_0i = 4 eV, dE = 1553.75 eV, shift -0.25 eV
   var(R) = R_min sqrt(8 V_0i / dE) = 0.0098, limit R_min + var(R) = 0.0783
   The given structure has R = 0.0685. The positions below are better.

                                   (1) others fixed  (2) others fitted again
   coordinate (angstrom)     best      -       +        -       +     check
   z of atom 0 (Cu_BVH)     6.161   0.011   0.010    0.023   0.023   1.01 0.97
   z of atom 1 (Ni_BVH)     4.078   0.008   0.008    0.019   0.019   0.98 0.97
   z of atom 2 (Ni_BVH)     2.030   0.014   0.014    0.018   0.018   0.95 1.09

   (2) is the error bar for a publication. (1) is too small if the coordinates
   depend on each other.
   check: (R - R_min) / var(R), calculated at the ends of (2). It should be near 1.
   This is only for the minimum which was found. Another structure can fit as well:
   repeat the search from other places.
   Not included: errors of phase shifts, vibrations, V_0i, angle of incidence, and of
   the model, for example missing atoms.
   125 structures were calculated. New files:
   Ni111_Cu_errors.csv, Ni111_Cu_errors_curves.csv, Ni111_Cu_errors.png, Ni111_Cu_errors.json

The command starts with the heights in the file :file:`Ni111_Cu.pmin`, which ``csearch`` has written. A search stops near
the minimum, not exactly in it. Here the command found a slightly better place, 0.003 Å away, and all numbers belong to
this one. The two CSV files contain the table with the covariance matrix and the calculated points.
The command also writes a JSON file and, if matplotlib is installed, this picture.

.. figure:: _static/figures/error_bars_nicu.png
   :alt: R factor for the three heights, with the limit
   :width: 100%

   Blue: R if only this height changes. Red: R if the two others are fitted again. The crosses are calculated, the red
   curve is only a parabola to each of them. The grey line is the limit.

**For a plot or a calculation**, use :file:`Ni111_Cu_errors.json` (schema ``cleed.errors/1``). It keeps the limit,
curves and covariance of one run together, without rounding for a table. For example, read the limit and the R factors
at the calculated heights of copper, with the other atoms fixed.

.. code-block:: python

   import json

   with open("Ni111_Cu_errors.json", encoding="utf-8") as file:
       result = json.load(file)
   copper = result["coordinates"][0]
   print(result["r_factor"]["limit"])
   for displacement, r in copper["curve"]:
       print(copper["best"] + displacement, r)

``ErrorBars.to_record()`` gives the same fields in Python. A missing value is ``null``. Read ``problem`` if an error bar
is missing.

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Field
     - Meaning and units
   * - ``schema``, ``version``, ``unit``
     - Format of the record, version of the Python package, and ``angstrom``, the unit of all lengths.
   * - ``r_factor.name``, ``given``, ``minimum``
     - ``Pendry`` or ``rs``, R of the structure in the input files, and R of the minimum to which the error bars belong.
       Another calculated point can be lower by up to 0.5 % of var(R). R is dimensionless.
   * - ``rr``, ``variance``, ``limit``
     - Relative error of R, var(R) = ``minimum`` times ``rr``, and ``minimum`` plus var(R). All are dimensionless. They
       come from the formula above. The picture and the printed table use the value of ``crfac``, which has six digits.
   * - ``shift``, ``energy_range``, ``vi``
     - Shift of the theory, sum of the compared energy ranges of all beams, and imaginary part of the potential, all in eV.
   * - ``atom``, ``axis``, ``best``
     - First atom in the group (counting from zero), its axis and its best coordinate in Å. Symmetry can rotate
       the motion of other atoms in the group.
   * - ``fixed``, ``refitted``
     - Two sides, towards lower then higher values, with the other coordinates fixed or fitted again. ``distance`` is
       positive, in Å. If ``limit`` is not empty, it says why the search stopped there, and the distance is only a lower
       bound.
   * - ``check``, ``curve``
     - ``check`` gives :math:`(R - R_\mathrm{min}) / \mathrm{var}(R)` at the two refitted ends, without units.
       Each curve pair gives the displacement from ``best`` in Å and R with all other coordinates fixed.
   * - ``covariance``
     - Matrix from the quadratic approximation in Å². Both dimensions follow the order of ``coordinates``.
   * - ``parameters``, ``others``
     - ``parameters`` gives error bars in ``spp`` order and parameter units. ``others`` gives the best values and
       error bars of dependent coordinates in Å.
   * - ``calculations``
     - Number of structures which were calculated.
   * - ``not_included``
     - Sources of uncertainty omitted from the error bars. Their physical effects can still enter the calculation.

The SHA-256 hashes in ``inputs`` describe the input, bulk, control and optional positions file (``.pmin``) at the
start of the run, excluding measured curves, phase shifts and ``.bmin``. They cannot show that files stayed unchanged
or that ``.pmin`` belongs to the current input.

If the command fails, the previous JSON stays in place, but the other files can be incomplete or from another run. Repeat
the command before you use any of them.

Which of the two is right?
--------------------------

.. figure:: _static/figures/error_bars_two_kinds.svg
   :alt: all pairs of the heights of copper and nickel with an R factor below the limit form a tilted ellipse
   :width: 75%

   All pairs of the heights of copper and of the upper nickel layer with R below the limit, from the quadratic form below.
   The third height is always fitted again.

If copper moves up alone, its distance to the nickel changes and R grows fast. This is number (1), the black line. If
the nickel follows, the distance stays the same and R grows slowly. This is number (2), the full width of the area. Nobody
knows the height of the nickel better than the fit does, so **(2) is the error bar for a publication**. (1) only shows how
sensitive the curves are.

The command finds (2) in three steps:

1. It fits a quadratic form to calculated R factors: on both sides of each coordinate, and on both diagonals of each pair.

   .. math::
      :label: accuracy_form

      \begin{gathered}
      R(\mathbf{p}) = R_\mathrm{min} + (\mathbf{p} - \mathbf{m})^T A \, (\mathbf{p} - \mathbf{m}) \\
      \Delta p_i = \sqrt{\mathrm{var}(R) \, (A^{-1})_{ii}}
      \end{gathered}

   :math:`\mathbf{p}` are the coordinates and :math:`\mathbf{m}` their best values. If a better structure appears on the way,
   everything starts again from there, at most three times. Differences in R below 0.5 % of var(R) are ignored.
2. It follows the directions in which R grows most slowly. If R stays below the limit there up to the end of the range, the
   coordinates concerned get no error bar. If there are signs of a second minimum, no coordinate gets one, because all of
   them were fitted together.
3. It goes to both ends of each error bar and fits all other coordinates again, with real calculations. Then it moves the end
   until R is at the limit. ``check`` is (R - :math:`R_\mathrm{min}`) / var(R) there. So the form only shows the way, and the
   numbers in the table are calculated. They can be different on both sides.

**The unit is always angstrom.** The table lists coordinates of atoms, also if the input file has its own parameters
(``spn``, ``spp``). A parameter with the factor 2 has half the error of the coordinate. It is printed in an extra line,
because it is no length.

**Distances are often known better than heights.** The covariance matrix :math:`\mathrm{var}(R) \, A^{-1}` gives the
error bar of each sum. It comes from the quadratic form alone, without a new test. Here is the distance of copper to the first nickel layer:

.. code-block:: python

   import cleed

   best = cleed.search("Ni111_Cu.inp").surface
   result = cleed.error_bars(best, "Ni111_Cu.bul", "Ni111_Cu.ctr", processes=2)
   print(result.of([1, -1, 0]))   # first minus second coordinate: 0.011

.. _accuracy_meaning:

What does the error bar mean?
-----------------------------

It is a common rule, so error bars from different papers can be compared. It is **not** a standard deviation: do not
read it as "68 % of all cases". The name var(R) does not mean a variance in the sense of statistics either
:cite:p:`accuracy-Imre2026`. For the ideal case of the :ref:`next section <accuracy_derivation>` its size is known. In a
least squares fit, one standard deviation of a coordinate raises :math:`S` by :math:`\sigma^2`, which is R by
:math:`R_\mathrm{min} / N`. The limit var(R) is :math:`\sqrt{2N}` times larger, so the error bar is :math:`\sqrt[4]{2N}`
standard deviations, 3.7 in the example. For random errors the rule is very careful. Real errors are mostly systematic,
and for these there is no such number.

**It belongs to one minimum.** If another structure fits as well, the error bars do not show it, and ``check`` is near 1
all the same. So first search from several other places, or with ``csearch -s sa``, see :ref:`csearch`. If you find a second
structure with R below the limit, give both.

**For a publication** write what the error bar contains and what not, for example:

   Searches from ten different start structures ended in the same minimum. The error bars were found with Pendry's var(R) (:math:`V_{0i}` = 4 eV, :math:`\Delta E` = 1553.75 eV). All other fitted
   coordinates were fitted again. The error bars do not contain errors of the phase shifts, of the vibrations and the
   damping, or of atoms which are missing in the model.

.. list-table::
   :header-rows: 1
   :widths: 50 50

   * - The error bar contains
     - It does not contain
   * - Random differences between the curves, as far as they are in R
     - Wrong phase shifts
   * - The dependence on all other *fitted* coordinates
     - Wrong vibrations or damping (:math:`V_{0i}`), wrong angles or energies of the experiment
   * - The energy shift, which is fitted again each time
     - A wrong model: missing atoms, another symmetry, several domains, coordinates which were not fitted

To see the size of the second column, repeat the search with other values and compare the heights.

.. _accuracy_derivation:

Where does the formula come from?
---------------------------------

The numerator of R is a sum of squares of the differences between two curves. Imagine that the structure is right and only
random errors are left. Cut all curves into :math:`N` pieces which are independent of each other:

.. math::

   S = \sum_{k=1}^{N} x_k^2 , \qquad
   \overline{S} = N \sigma^2 , \qquad
   \text{scatter of } S = \sqrt{2 N} \, \sigma^2

if the errors :math:`x_k` have a normal distribution with the width :math:`\sigma`. So the relative scatter of :math:`S`
is :math:`\sqrt{2/N}`. That of R is the same, because its denominator hardly changes. The curves cannot change faster than the damping allows. A maximum has the half-width
:math:`V_{0i}`. Pendry counts one independent piece for each :math:`4 V_{0i}`
(:cite:t:`accuracy-VanHove1993`, page 225), so

.. math::

   N = \frac{\Delta E}{4 V_{0i}} , \qquad
   \frac{\mathrm{var}(R)}{R_\mathrm{min}} = \sqrt{\frac{2}{N}} = \sqrt{\frac{8 \, V_{0i}}{\Delta E}}

In the example :math:`N` is 1553.75 / 16 = 97. The formula is only right if

- the errors are random, and those of different pieces do not depend on each other. Systematic errors are not like this.
- every counted energy really has information: both curves exist, they were measured, and no beam is counted twice.
- :math:`V_{0i}` is the half-width, not the full width of a maximum.

We took the formula from :cite:t:`accuracy-Imre2026` and :cite:t:`accuracy-VanHove1993`. Of Pendry's article we could
only read the abstract.

When there is no error bar
--------------------------

The command says it if the question has no answer:

.. list-table::
   :header-rows: 1
   :widths: 34 66

   * - Message
     - Meaning and remedy
   * - ``not a minimum``
     - R falls if an atom moves. The search was not finished, or the settings are different now. The better place is in the
       message. Start the search there again.
   * - ``AT LEAST``, and ``>`` in the table
     - A limit of the search (``zr`` or ``rm`` in the input file, or ``--range``) comes before R is too large. The error bar is
       larger than this number. If it is ``--range``, the data say almost nothing about this coordinate.
   * - ``NO ERROR BAR``
     - R does not behave like at a single minimum: a second one is near, or R stays small if several coordinates change
       together. The message says which coordinates. Fit fewer of them, use more data, or look at the curves in the new
       files.

Limits
======

- **Two lines with the same information count twice in** :math:`\Delta E`. If two beams are equal by symmetry, take
  their mean and one line in the control file. With two lines the error bars are too small by up to a factor of
  :math:`\sqrt[4]{2}` = 1.19.
- Equation :eq:`accuracy_variance` was derived for Pendry's R factor (``rp``). The authors of :math:`R_S` (``rs``) use
  it too :cite:p:`accuracy-Imre2026`. For the other R factors there is no such rule, and the command refuses them.
- Only the coordinates of the search have error bars. Angles from a search with ``sa: 1`` stay fixed.
- A second minimum is only found if one of the calculated structures is in it. It is often missed, even if it is near:
  in a test with 120 made-up functions of two to four coordinates with two minima, 47 had an error bar which did not include the
  second one.
- ``check`` and the search for flat directions are tests with a limited number of structures, no proof.
- ``cleed converge`` tests ``lm`` and ``ep``. It does not test the step ``es`` of the energy, the phase shifts, or the
  distance of the layers at the :ref:`border of the two files <close_layers>`.
- It needs many calculations: 125 for the three heights of the example. With nine coordinates expect several hundred, and
  perhaps no error bar at all: one strange direction is enough.

Common mistakes
===============

.. list-table::
   :header-rows: 1
   :widths: 34 33 33

   * - Symptom
     - Cause
     - Remedy
   * - The error bar is 0.01 Å in the paper and 0.02 Å here
     - Often (1) instead of (2)
     - Say which one you give
   * - ``not a minimum`` directly after a search
     - ``lm``, ``ep``, :math:`V_{0i}` or the control file were changed
     - Search again with the final settings
   * - Very small error bars with many beams
     - Equal beams on several lines
     - Take the mean of equal beams
   * - The curves change with ``lm`` although R to the experiment is good
     - R to the experiment hides it
     - Use ``cleed converge``

References
==========

.. bibliography::
   :filter: docname in docnames
   :keyprefix: accuracy-

The pictures were made with ``doc/tools/accuracy_figures.py``, which runs the same commands. How the error bars are found by
hand is shown step by step in the :ref:`second notebook <notebooks>`.
