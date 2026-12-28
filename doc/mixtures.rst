.. _mixtures:

*********************************
Several structures on one surface
*********************************

A surface is often not the same everywhere. Islands leave a part of the metal bare. Atoms sit on fcc sites in one area
and on hcp sites in another one. A crystal ends with different layers on neighbouring terraces. The electron beam is
up to 1 mm wide, so it hits all of these areas, and the measured curves are a mixture.

``mix`` finds the percentage of each structure. You give it the measured curves and one calculated result file for
each structure, as many as you like. It also says how much each structure improves the fit.

.. figure:: _static/figures/mixture_domains.svg
   :alt: Side view of three areas of one surface: copper on fcc sites, copper on hcp sites, and bare nickel. An arrow
         above each area shows its contribution, fraction times intensity. The three contributions are added.
   :width: 100%
   :align: center

   Three structures side by side. The spot on the screen is the sum of the intensities of all areas.

The equation
============

.. math::

   I(E) = \sum_{i=1}^{N} f_i \, I_i(E)

   \sum_{i=1}^{N} f_i = 1, \qquad f_i \ge 0

:math:`I_i(E)` is the intensity of a spot for a surface which only has the structure :math:`i`, and :math:`f_i` is the
fraction of the area with this structure. The intensities are added, not the amplitudes. Two things must be true:

* **The areas are wide.** They must be wider than the transfer width, the distance over which the electrons of your
  instrument still interfere [Park1971]_. It depends on the instrument: about 15 nm for the usual LEED optics, up to
  100 nm for spot profile instruments, see :doc:`manual/part-1/ch01-introduction`. More about domains: [Moritz2022]_.
* **All structures are calculated for the same incident current.** CLEED does this: its intensities are relative to the
  incident beam. With other programs, compare the scale first. If the curves of structure 1 in the first example are
  multiplied by 2, the result is 54 % instead of 70 %, and the R factor does not change.

``mix`` looks for the fractions with the lowest R factor. The curves are compared in the same way as in :ref:`crfac`,
and the R factor in the result comes from ``crfac`` itself.

First example: made-up data
===========================

We take calculated curves of one layer of copper on Ni(111), 70 % with copper on fcc sites and 30 % with copper on hcp
sites. We move them by 4 eV and add the noise of a measurement with 100 counts per point on average. Does ``mix`` find
70 and 30 again?

.. code-block:: console

   $ python3 -m cleed mix -c made_up.ctr fcc.res hcp.res -o mixed.res
   structure            fraction %  R alone  shift curves  R without  error bar %
   1  fcc.res                 70.4   0.1661  -3.50      5     0.4990  61.9 to 78.6
   2  hcp.res                 29.6   0.4990  -3.50      5     0.1661  21.4 to 38.1

   Mixture: R = 0.0550, RR = 0.127, shift -4.00 eV, range 1992 eV

   ...
   Error bars: all fractions with R up to R + var(R) = 0.0550 + 0.0070 = 0.0619
   Without 1 fcc.res, R is 0.4440 higher, the limit is 0.0070.
     R improves by more than the limit. This is no proof: a wrong height or
     vibration in another structure can do the same.
   ...
   Written: mixed.res

* **fraction**: 70.4 and 29.6 %, so the true values come back.
* **error bar**: with these data, each value from 21 to 38 % is possible for copper on hcp sites.
* **R alone**: the R factor if the whole surface has this structure. **curves** says how many of the measured curves
  this structure can produce. If the numbers differ, do not compare the values of R alone.
* **R without**: the best R factor of all other structures together.

.. figure:: _static/figures/mixture_profile.svg
   :alt: R factor against the fraction of copper on hcp sites. It falls from 0.17 at 0 to 0.06 at 30 percent and rises to
         0.50 at 100 percent. The error bar is the range from 21 to 38 percent, where the curve is below the limit.
   :width: 100%
   :align: center

   The left out part of the output is this curve as a table: R if one fraction is fixed and the others are fitted
   again. The error bar ends where the curve crosses the limit R + var(R).

The file :file:`mixed.res` has the curves of the mixture. All programs can read it, for example
``crfac -c made_up.ctr -t mixed.res``, which gives the same R factor. The same in Python, see :func:`cleed.mix`:

.. code-block:: python

   result = cleed.mix("made_up.ctr", ["fcc.res", "hcp.res"])
   result.fractions      # 0.704, 0.296
   result.ranges         # error bars: [(0.619, 0.786)], [(0.214, 0.381)]
   result.r_factor       # R, RR, shift and range from crfac
   result.curves         # the curves of the mixture

``python3 doc/tools/mixture_figures.py folder`` writes all files of this page to a new folder.

Second example: measured curves
===============================

The folder :file:`examples/models/nicu` has five measured curves of Ni(111) with one layer of copper. Is a part of the
copper on hcp sites, or is a part of the nickel bare? First we fit the height of the copper layer with copper on fcc
sites only. The best height is 0.05 Å above the one in :file:`Ni111_Cu.inp`. Then we calculate the three structures:

.. code-block:: python

   for name, x, y in ("fcc_fitted", 0, 0), ("hcp_fitted", 1.2450, 0.7188), ("bare", 0, 0):
       surface = cleed.InputFile.read("Ni111_Cu.inp")
       surface.move(0, x, y, surface.atoms[0].z + 0.05)  # atom 0 is copper
       if name == "bare":
           surface.lines = [line for line in surface.lines if "Cu_BVH" not in line]
       cleed.calculate(surface, "Ni111_Cu.bul").write(name + ".res")

.. code-block:: console

   $ python3 -m cleed mix -c Ni111_Cu.ctr fcc_fitted.res hcp_fitted.res bare.res
   structure            fraction %  R alone  shift curves  R without  error bar %
   1  fcc_fitted.res          97.9   0.0825  -1.50      5     0.2497  79.4 to 100.0
   2  hcp_fitted.res           2.1   0.8720  -6.00      5     0.0813  0.0 to 7.9
   3  bare.res                 0.0   0.2497  -5.50      5     0.0801  0.0 to 20.6

   ...
   Without 2 hcp_fitted.res, R is 0.0011 higher, the limit is 0.0115.
     The data do not need this structure.
   Without 3 bare.res, R is 0.0000 higher, the limit is 0.0115.
     The data do not need this structure.

One structure is enough. The data cannot decide if there is a little more: up to 8 % copper on hcp sites or up to 20 %
bare nickel fit almost as well. "Do not need" does not mean that a structure is not there. A small area can be real and
still be too small to be seen.

.. _mixtures_trap:

The trap: a wrong model looks like a second structure
=====================================================

A second structure can repair an error of the first one. Take the height of copper from :file:`Ni111_Cu.inp`, and as
the second structure the same with copper 0.10 Å higher:

.. code-block:: console

   $ python3 -m cleed mix -c Ni111_Cu.ctr fcc.res fcc_high.res
   structure            fraction %  R alone  shift curves  R without  error bar %
   1  fcc.res                 35.8   0.2481  -6.00      5     0.2350  14.7 to 72.1
   2  fcc_high.res            64.2   0.2350   2.00      5     0.2481  27.9 to 85.3

R falls from 0.2350 to 0.1600, by more than three times the limit. This looks like two sorts of copper, but it is only a
wrong height: *one* structure in the middle, 0.05 Å higher, has R = 0.0825.

It also happens with structures which have nothing to do with the error. Here the made-up surface has copper *only* on
fcc sites, with a vibration of 0.032 Å. Each line is the average of 20 measurements with other noise. The last column
counts the fits in which R improves by more than the limit.

======================== ========= ======== ============ ========
Structure 1, fcc sites   Added     Fraction R better by  Above
======================== ========= ======== ============ ========
correct                  hcp sites 0.3 %    0.02 limits  0 of 20
correct                  bare Ni   5.6 %    0.03 limits  0 of 20
vibration 0.075 Å        hcp sites 7.1 %    2.2 limits   20 of 20
height 0.04 Å too low    bare Ni   88 %     20 limits    20 of 20
======================== ========= ======== ============ ========

So a structure which is not there passed this test in all 20 fits when the model of the other one was a little wrong.
Before you publish a second structure:

#. Fit the coordinates and the vibrations with the main structure only, for example with :ref:`csearch`.
#. Fit them again with both structures. ``mix`` does not change the structures, so repeat it with the changed files
   until nothing changes any more. Then compare the two *best* results.
#. Keep some of the measured curves back, and calculate their R factor with both results, at the shifts of the fits
   (``--fractions 70,30 -s -4 -4 1``). This is a hint, but it proves nothing. With the two wrong models of the table, the
   curve which was kept back became better in all of 30 fits, although the second structure was not there. With 3 %
   copper which really was on hcp sites, it became better in only 21 of 30 fits. With the correct model and no copper on
   hcp sites, it became better in 2 of 30 fits.
#. Look for other evidence, for example extra spots, a photoemission line, or a microscope.

What the error bars mean
========================

More structures always give a lower or equal R factor. So ``mix`` compares each improvement with the error of the R
factor [Pendry1980m]_:

.. math::

   \operatorname{var}(R) = R \, \sqrt{\frac{8 V_i}{\Delta E}}

:math:`V_i` is the imaginary part of the potential and :math:`\Delta E` is the sum of the energy ranges of all curves.
More measured beams give a smaller error. The error bar of a fraction has all values with an R factor of at most
:math:`R + \operatorname{var}(R)`, if the other fractions are fitted again. If these values are not one piece, all
pieces are printed, for example ``28.2 to 31.6, 68.4 to 71.8``. The ends are rounded to the inside, so the printed values
are still below the limit.

This is an estimate and not a confidence level like 68 or 95 %. Such a level is not known, least of all for error bars
which end at 0 or 100 %. Errors of the model, wrong phase shifts or a wrong angle of incidence are not included.

Where it is wrong
=================

* **Steps and small islands.** If the areas are narrower than the transfer width, the waves of neighbouring areas
  interfere, and the sum of intensities is wrong. Atoms beside a step or at the border of an island also have other
  places than in the middle.
* **Alloys.** Different atoms, mixed on the sites of *one* structure, are not a mixture of areas. See :ref:`mixed_sites`.
* **Areas with another inner potential or work function.** ``mix`` moves all curves by the same energy. If you know the
  difference, calculate this structure with another ``vr:``.
* **Many structures.** With each one, the error bars grow. The time grows too, from about 2 seconds for two structures to
  half a minute for five on a busy computer.

Names of beams, and beams which are missing
===========================================

All files must use the same names for the beams, those of the control file.

======================================================== ==================================================
Case                                                     What ``mix`` does
======================================================== ==================================================
The lattice does not have the beam, as (1/2, 0) of (1×1) The intensity is 0. The program lists these beams.
The lattice has the beam, but the file does not          An error. Calculate up to a higher energy.
No structure has the beam                                A warning, the beam is not used, as in ``crfac``.
One structure can replace others, or it is dark          An error. Their fractions cannot be known.
The files have different energies                        An error. Use the same ``ei:``, ``ef:``, ``es:``.
======================================================== ==================================================

A structure can replace another one if all its curves have the same shape. ``crfac`` gives each measured curve its own
scale, so a brighter structure of the same shape is no difference. A structure whose curves are a mixture of the others
is also an error.

Neighbouring terraces of an hcp crystal are the same structure, but rotated by 60°. Calculate it once and use the
file twice, with other names for the beams in the second one. This also finds a twin of the nickel crystal.
With ``fcc_fitted.res fcc_fitted.res --beams 2 "(0,1)" "(1,0)"``, the beam (1,0) of structure 2 is (0,1) of the file,
and (0,1) is (1,0). The measured curves of the example give at most 5 % for the twin.

Other names are only correct at normal incidence. Otherwise calculate the rotated structure too. If you know that all
rotated areas are equally large, you do not need ``mix``: write the average in the
:ref:`control file <control_file>`, for example ``ti=(1,0)*0.5+(0,1)*0.5``.

Options
=======

``-c`` is the control file of ``crfac`` with the measured curves, and ``-o`` a new file for the curves of the mixture.
``-r`` (kind of the R factor), ``-v`` (:math:`V_i`) and ``-s`` (shifts) are the options of :ref:`crfac`, but with
spaces: ``-s -10 10 0.5``. Only ``rp``, the default, has error bars. ``--fractions 50,30,20`` uses known fractions, there
is no fit. ``python3 -m cleed mix --help`` prints all options.
If the programs come from the Python package, ``cleed mix`` is a short form.

How it was checked
==================

* **R factor.** The fast calculation of the search was compared with ``crfac`` for random curves and mixtures, for all
  five kinds of R factor. The largest difference was 2 × 10\ :sup:`-14`. With one structure, the result is exactly that of ``crfac``.
* **The lowest minimum.** The R factor can have several minima, and it is not certain that the lowest one is found. For
  each energy shift, the search starts from equal fractions and from the best mixtures of a grid. The steps follow the
  brightness of the structures, down to 10\ :sup:`-6` of the intensity. The error bars use the best mixture of each shift
  which is below the limit. For 2, 3 and 4 structures, the result was compared with a much finer grid in 132 random
  cases, half of them with structures which are up to 1000 times brighter than others. No point of the grid had a lower
  R factor.
* **Any input.** In 400 random cases with 1 to 5 structures and few points, the best fractions were always inside their
  own error bars. ``crfac`` gave R factors below the limit for the printed ends with two structures. Data without noise
  and data which do not fit were included. 18 cases were refused because two structures had nearly the same curves.
* **Made-up data.** We mixed calculated curves of up to five variants of Cu/Ni(111) with random fractions, changed the
  scale of each beam, added random noise to each point, and fitted them:

========== ===== ==== ============== =========== ======= ===============
Structures Noise Fits Inside the bar Error in %  Bar ± % Above the limit
========== ===== ==== ============== =========== ======= ===============
2          0     40   80 of 80       2.5         6       78 of 80
2          10 %  40   80 of 80       1.9         12      76 of 80
2          30 %  40   80 of 80       3.9         25      68 of 80
3          10 %  25   75 of 75       5.0         15      58 of 75
5          10 %  6    30 of 30       10.9        18      12 of 30
========== ===== ==== ============== =========== ======= ===============

The noise is given in percent of the mean intensity of each curve. *Inside the bar* counts the true fractions inside
their error bars. *Error* is the largest error of the fractions in a fit, *bar* is half of the length of an error bar,
both as an average over the fits. *Above the limit* counts the structures without which R is higher by more than the
limit. In 80 more fits, the second structure was not on the surface: R never improved by more than the limit. In all
these tests the calculated structures were exactly right. With real data they are not, see :ref:`mixtures_trap`.

Reference
=========

.. autofunction:: cleed.mix

.. autoclass:: cleed.Mixture
   :members:
   :undoc-members:
   :member-order: bysource

.. autofunction:: cleed.combine

.. automethod:: cleed.Curves.renamed

.. [Park1971] R. L. Park, J. E. Houston, D. G. Schreiner, "The LEED Instrument Response Function", Rev. Sci. Instrum.
   42, 60 (1971), https://doi.org/10.1063/1.1684878

.. [Moritz2022] W. Moritz, M. A. Van Hove, "Surface Structure Determination by LEED and X-rays", Cambridge University
   Press (2022), https://doi.org/10.1017/9781108284578

.. [Pendry1980m] J. B. Pendry, "Reliability factors for LEED calculations", J. Phys. C: Solid State Phys. 13, 937
   (1980), https://doi.org/10.1088/0022-3719/13/5/024
