.. _fit_model:

Vibrations, symmetry partners and domains
*****************************************

Use :ref:`fitting` to vary a vibration or an in-plane displacement
together with the area of a domain. These fits were tested with invented
curves. A small R alone does not show that a parameter is well determined.

Fit two mirror domains
======================

Here the original surface has two different peaks. Its mirror image
exchanges them. Recover the fraction of the mirror image and the
isotropic vibration amplitude from the two curves. The dependence of
peak position on vibration is invented for this example.

.. code-block:: python

   import numpy as np
   import cleed
   from cleed.domains import domains
   from cleed.fitting import Group, Objective, Parameter, fit

   energy = np.arange(40.0, 120.5, 0.5)
   operations = [((1, 0), (0, 1)), ((0, 1), (1, 0))]

   def calculate(surface, values):
       """Return intensities on the grid in eV for dr1 in angstrom."""
       u = float(surface["po"].split()[-1])
       centres = np.array([59 + 45 * u, 88 - 15 * u])
       peaks = 0.15 + 1 / (1 + ((energy[:, None] - centres) / 5) ** 2)
       single = cleed.Curves(energy, [(1, 0), (0, 1)], peaks)
       f = values["mirror"]
       return domains(single, operations, [1 - f, f])

   target = cleed.InputFile("po: X 1 2 3 dr1 0.137")
   reference = calculate(target, {"mirror": 0.37})
   surface = cleed.InputFile("po: X 1 2 3 dr1 0.08")
   u = Parameter("u", "angstrom", 0.08, (0, 0.25), 0.02)
   f = Parameter("mirror", "fraction", 0.6, (0, 1), 0.08)
   run = Objective(surface, [u, f], [Group("u", [(0, "dr1", 1)])],
                   calculate, reference, free=["mirror"], budget=300,
                   solver="peaks/1", inputs={"operations": str(operations)},
                   shift=(0, 0, 0.5))
   best = fit(run, [[0.08, 0.6]])
   print(best.values)
   np.testing.assert_allclose(best.values, [0.137, 0.37], atol=0.0005, rtol=0)

For a real calculation use ``single = cleed.calculate(surface, bulk)``
with your bulk file and phase shifts. Keep the two beams separate.
To hold the mirror fraction at 0.6, set ``fixed=True`` on its parameter.
Keep its name in ``free`` because the callback uses it.

For domains wider than the coherence length the intensities add without
interference. For row indices :math:`g=(h,k)` and area fractions :math:`f_i`,

.. math::

   I(g,E) = \sum_i f_i I_0(g M_i,E), \qquad f_i \geq 0,\quad \sum_i f_i = 1.

This applies the area rule in :ref:`mixtures` to the inverse rotations
and reflections in :eq:`symmetry-domains`.
The rows of each matrix give the input beams needed for (1,0) and (0,1),
as in ``Curves.renamed``. For example, the second matrix above needs
(k,h) for every (h,k). ``domains`` checks all beams before adding the
weighted intensities. For random occupations within one coherence length see
:ref:`mixed_sites`. There the scattering is averaged before the layers
are calculated.

Tie overlayer atoms
===================

As in :ref:`debye`, ``dr1`` is the radial root mean square displacement
:math:`\sqrt{\langle x^2\rangle + \langle y^2\rangle + \langle z^2\rangle}`
in Å. For an isotropic vibration the root mean square displacement
along any one axis is :math:`\mathrm{dr1}/\sqrt{3}`.

``Group("u", [(0, "dr1", 1), (1, "dr1", 1)])`` adds the same change
to both amplitudes. Start at the first amplitude. Equal values stay
equal. A difference of 0.03 Å stays 0.03 Å. Choose bounds that keep
both values nonnegative.

For a sideways move, set ``s = cleed.find_symmetry(surface, bulk)``.
``Group.directions(s, 0)`` gives Cartesian unit vectors for atom zero.
There are two at a general site, one along a mirror and none on a
rotation axis. Use ``Group.in_plane("d", s, 0, direction=0)`` for
the first vector and start ``d`` at zero angstrom. The partners follow
by rotation or reflection. Use a second parameter for direction 1 if
present. These moves leave any initial error in the positions in place.
For a symmetric start, get ``surface, bulk = s.files()`` and run
``find_symmetry`` again before making the groups. See :ref:`symmetry`.

Limits
======

.. list-table::
   :header-rows: 1

   * - Input
     - Limit
   * - Vibrations
     - Give one ``dr1`` per fitted ``po:`` line. The fit rounds a changed
       sum once to 12 decimal places in Å before rejecting negative values.
       ``dr3``, ``nd3``, ``dmt`` and separate values per element are refused.
   * - Domains
     - Use normal incidence and operations of your substrate. The curves
       contain no incidence angle or lattice to check these choices.
   * - Beams
     - Every operation must permute the full list, even at zero weight.
       The sum of absolute index differences may be at most :math:`10^{-5}`.
   * - Fractions
     - The sum must be one within :math:`10^{-12}`. Identical domain
       intensities give a warning. Only the combined area enters the fit.
       Do not infer separate fractions from equal curves.
