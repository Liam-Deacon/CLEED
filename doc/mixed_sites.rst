.. _mixed_sites:

*********************************
Mixed sites: alloys and vacancies
*********************************

In an alloy such as CuNi all atoms sit on the sites of one lattice, but it is random which site has a copper atom and
which one a nickel atom. A surface can also have empty sites, called vacancies. No unit cell describes such a surface
exactly. CLEED can calculate it with one line in the input file, for any number of elements:

.. code-block:: none

   po: Cu_BVH*0.3+Ni_BVH*0.7  0. 0. 6.09  dr1 0.055/0.043

This is a site with copper in 30 % of the unit cells and nickel in the other 70 %, at random.

.. figure:: _static/figures/mixed_sites.svg
   :alt: Two surfaces from above, each with 30 percent copper atoms on the same lattice. Left, the copper atoms are on
         random sites. Right, all copper atoms are together in one area.
   :width: 100%
   :align: center

   Copper atoms are orange with a white line, nickel atoms are grey. Both surfaces have 30 % copper, but they
   need different calculations.

Which of the two do I need?
===========================

.. list-table::
   :header-rows: 1
   :widths: 24 38 38

   * -
     - Mixed sites (this page)
     - Several structures side by side
   * - The surface
     - Different atoms on the sites of **one** structure, at random
     - Areas with **different** structures, each much wider than 15 to 100 nm (:doc:`transfer width <manual/part-1/ch01-introduction>`)
   * - Examples
     - CuNi alloy, some platinum in the top layer of nickel, 20 % of the oxygen sites are empty
     - Islands beside bare metal, fcc and hcp areas, two terminations
   * - What is added
     - The scattering of the elements on a site, before the calculation of the layers
     - The intensities, after the calculation
   * - What you do
     - One calculation with the line above
     - One calculation for each structure, then add the intensities, each multiplied by its share of the area

Does the choice matter? For a top layer with 50 % of each element, the two calculations differ by less than 1 % for
copper and nickel, and by 25 to 127 % for platinum and nickel (at 100, 200 and 300 eV).

An ordered alloy is neither of them. Cu\ :sub:`3`\ Au below 390 °C has its own unit cell: write each atom in its own
line.

The line in the input file
==========================

* Write **each element with** ``*`` **and its concentration**, and ``+`` between them. There are no blanks in this
  part. The name is the one of the :ref:`phase shift file <phase_shift_file>`.
* **The sum of the concentrations must be 1.** Otherwise the program stops.
* ``vacancy`` **is an empty site**: ``O_TiO2*0.8+vacancy*0.2``.
* **Vibrations**: one number for all elements, or one for each element with ``/`` between them, in the same order. This
  works for ``dr1``, ``dr3``, ``nd3`` (only ``cleed_nsym``) and ``dmt``, for example ``dmt 343/450 63.5/58.7 300``. Write 0 for a vacancy.
* **Position**: one for all elements. For different positions see `Where it is wrong`_.
* It also works in ``pb:`` lines, so the whole crystal can be an alloy.

``cleed_nsym``, ``cleed_sym`` and :ref:`csearch` know these lines. In a search the concentrations stay the same, and the
coordinates are fitted. **Write the smallest allowed radius of each element**, as for ordinary atoms. The mixed site takes
the largest one:

.. code-block:: none

   rm: Cu_BVH 1.1
   rm: Ni_BVH 1.1

Without these lines the radius is 0, with a warning, and the search can move atoms into each other. For another radius,
write ``rm:`` with the name as in the ``po:`` line: ``rm: Cu_BVH*0.3+Ni_BVH*0.7 1.2``.

:ref:`latt` draws the first element and prints a
warning. ``cleed.to_slab`` in the :ref:`Python package <python_package>` needs to know which element it shall take.

.. note::

   The version of 27th December 2026 and older ones do not know mixed sites. We tried it: the version of
   27th December stops with "could not open file ... Cu_BVH*0.3+Ni_BVH*0.7.phs", or with "a number is missing or not
   complete" if there are vibrations with ``/``. It does not write a wrong result.

The equation
============

An atom scatters a spherical wave with the quantum number :math:`\ell` with the strength :math:`t_\ell`, the t matrix. It
comes from the phase shift. For a mixed site, CLEED takes the average:

.. math::

   t_\ell = \sum_{k=1}^{N} c_k \, t_\ell^{(k)}

   \sum_{k=1}^{N} c_k = 1, \qquad t_\ell^{\mathrm{(vacancy)}} = 0

:math:`c_k` is the concentration of the element :math:`k`, and :math:`t_\ell^{(k)}` already has the vibrations of this
element. This is the average t matrix approximation. [Imre2026]_ gives the same equations (1.48 to 1.50) and more
references. If a phase shift file has less :math:`\ell` than ``lm:``, the missing ones are 0, as for other atoms.

Why is this only an approximation? Think of a wave which goes from atom 1 to atom 2. All combinations of elements occur
on the two sites, and the average of the product is the product of the averages. This is exact. But a wave can also go
from atom 1 to atom 2 and back to atom 1. Atom 1 is the same element both times, and the average t matrix does not know
it. So the approximation is good if the elements scatter in a similar way, or if few waves come back.

Example: some copper in nickel
==============================

The folder :file:`examples/models/nicu` has Ni(111) with one layer of copper. We replace this layer by 30 % copper and
70 % nickel. For a short table we calculate only three energies. Run this in the folder of the example, with the
:ref:`Python package <python_package>`:

.. code-block:: python

   import re
   import cleed

   bulk = cleed.InputFile.read("Ni111_Cu.bul")
   bulk["ei"], bulk["ef"], bulk["es"] = 100, 300.1, 100
   bulk.write("alloy.bul")
   text = open("Ni111_Cu.inp").read()
   for atoms in "Ni_BVH", "Cu_BVH*0.3+Ni_BVH*0.7", "Cu_BVH":
       vibrations = {"Ni_BVH": "0.043", "Cu_BVH": "0.055"}.get(atoms, "0.055/0.043")
       line = f"po: {atoms} 0. 0. 6.09 dr1 {vibrations}\n"
       surface = cleed.InputFile(re.sub("po: Cu_BVH.*\n", line, text))
       if "*" in atoms:
           surface.write("alloy.inp")
       curves = cleed.calculate(surface, bulk)
       print(atoms, *[f"{1000 * value:.3f}" for value in (*curves[0, 0], *curves[-1, 0])])

It also writes the two input files for 30 % copper. So you can calculate this case in the terminal, too:

.. code-block:: console

   $ cleed_nsym -b alloy.bul -i alloy.inp -o alloy.res

The intensity of the spots (0,0) and (-1,0), in 1/1000 of the incident beam:

============= ========= ========= ========= ========= ========= =========
\             (0,0)                         (-1,0)
------------- ----------------------------- -----------------------------
Top layer     100 eV    200 eV    300 eV    100 eV    200 eV    300 eV
============= ========= ========= ========= ========= ========= =========
Ni            0.470     9.351     2.753     7.000     5.224     1.284
30 % Cu       0.261     8.715     2.649     6.371     4.785     1.198
Cu            0.037     7.405     2.425     5.032     3.911     1.022
============= ========= ========= ========= ========= ========= =========

.. _find_concentration:

How to find a concentration
===========================

Calculate a list of concentrations and compare each one with the measurement. Fit the height for each of them, because
another element often has another height. In Python:

.. code-block:: python

   import re
   import cleed

   text = open("Ni111_Cu.inp").read()
   for c in [0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1]:
       fits = []
       for z in 6.09, 6.14, 6.19:
           name = f"Cu_BVH*{c}+Ni_BVH*{round(1 - c, 6)}"
           line = f"po: {name} 0. 0. {z} dr1 0.055/0.043\n"
           surface = cleed.InputFile(re.sub("po: Cu_BVH.*\n", line, text))
           curves = cleed.calculate(surface, "Ni111_Cu.bul")
           result = cleed.r_factor("Ni111_Cu.ctr", curves)
           fits.append((result.value, z, result.rr))
       print(c, min(fits))

.. figure:: _static/figures/mixed_sites_loop.svg
   :alt: R factor against the concentration. For copper in nickel it falls slowly from 0.10 to 0.08. For platinum in
         nickel it has a deep minimum at 30 percent and rises to 0.6 at 100 percent.
   :width: 100%
   :align: center

   Orange: the measured curves of the example. Blue, broken line: curves which we made with 30 % platinum in the top
   layer and the noise of 100 counts. The points mark all concentrations inside the error bar.

The figure shows what decides if you can find a concentration, **the difference between the elements**:

* **Copper in nickel**: the lowest R factor is 0.083 at 100 % copper, which is right for this surface. But
  all concentrations from 30 to 100 % are inside the error bar: R is 0.093 at 30 %, and the limit is 0.095.
  The two elements are neighbours in the periodic table and scatter nearly in the same way.
* **Platinum in nickel**: the lowest R factor is 0.022 at 30 %, which is right. The points at 20 and 40 % are already outside
  of the error bar: R is 0.041 and 0.032, and the limit is 0.026.

The error bar has all concentrations with an R factor up to R + var(R), with var(R) = R · RR. Platinum is made-up data
without any systematic error, so real data give a wider bar. ``python3 doc/tools/mixed_site_figures.py folder`` repeats
both calculations.

How good is the approximation?
==============================

We compared it with a second method which does not use the average t matrix. We calculated Ni(111) with a (3×3) cell and
all 512 arrangements of two elements in the top layer, and took the average of the amplitudes, with the right weight for
each arrangement. The table has the sum of the differences of all spots, in percent of the sum of the intensities, for
50 % of each element. For comparison, the last column says how different the curves of the two pure top layers are.

=================== ========= ========= ========= ======================
Top layer           100 eV    200 eV    300 eV    The two pure layers
=================== ========= ========= ========= ======================
Cu and Ni           0.01 %    0.06 %    0.01 %    5 to 18 %
Pt and Ni           2.6 %     11.4 %    7.3 %     94 to 112 %
Vacancies and Ni    5.9 %     1.8 %     2.5 %     47 to 108 %
=================== ========= ========= ========= ======================

* **Copper and nickel: the error is small**, below 0.1 % in this model. This is one surface, with one mixed layer and
  three energies. We expect the same for other elements which scatter alike, but we did not calculate them.
* **A light and a heavy element: be careful.** Single strong spots of Pt and Ni are wrong by a third. A part of the
  difference comes from the (3×3) cell, because each arrangement repeats. With a (2×2) cell the differences are larger:
  4.1, 17.6 and 11.1 %.
* For weak scatterers the two methods must agree, because few waves come back. We multiplied all phase shifts by 0.1, 0.03
  and 0.01. At 100 eV the difference falls from 9.9 to 2.5 and 0.8 %, although the curves of the two pure layers then
  differ by 186 %.
* We did not compare it with measurements of an alloy whose composition is known from another method.

Where it is wrong
=================

* **The atoms are not random.** Often one element has the other one as its neighbour (short-range order), or the same
  elements come together in clusters. The average t matrix knows only the concentration. If the clusters are wider than
  15 to 100 nm, add intensities instead.
* **The elements have different positions.** A large atom usually sits higher than a small one. Here all elements have
  the same position, so the fit gives a value between them. Programs with tensor LEED can fit both positions, see
  :doc:`choosing_a_program`.
* **The background is missing.** In a random alloy a part of the electrons goes between the spots. The calculation
  does not have this part, so it is missing in the sum of all beams. No check in CLEED fails because of it. Subtract the background from the measured curves as usual.
* **Concentration and vibration can replace each other.** 10 % vacancies and a larger vibration both make a site weaker.
  Try several values of both.

.. rubric:: How it was checked

The tests of CLEED contain these checks. The concentrations 1 and 0, and a mixture of an element with itself, give the
result of the pure element. The order of the elements has no influence. ``cleed_nsym`` and ``cleed_sym`` agree. A single
layer with weak scattering agrees with the formula to 2 parts in 1 000 000.

Reference
=========

.. [Imre2026] A. M. Imre, *Computational Methods for Surface Structure Optimization in LEED I(V)*, doctoral thesis, TU
   Wien (2026), section 1.7.3. https://doi.org/10.34726/hss.2026.95861
