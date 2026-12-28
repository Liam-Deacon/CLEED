.. _background:

**********
Background
**********

What the experiment tells us
============================

In 1927 Davisson and Germer observed electron diffraction from a nickel
crystal :cite:p:`bg-Davisson1927`. As the gun energy rises from 20 to
500 eV, the vacuum wavelength falls from 2.74 to 0.55 Å, comparable to
atomic spacings. The :doc:`instrument <manual/part-1/ch01-introduction>`
selects electrons that return with nearly their original energy.

The inelastic mean free path is only a few atomic spacings. Its value
depends on material and energy :cite:p:`bg-Held2010`. For example, in
the :ref:`Cu/Ni model <how-beams>` the intensity of a normally incident
beam falls to 37% after about 5 to 10 Å of travel at 100 to 400 eV.
The electron still has to get back to the surface.

The :doc:`pattern of spots <manual/part-1/ch02-leed-pattern>` tells you how
the surface repeats. Two arrangements with different heights can have the same
pattern. Measuring how each spot brightens and fades as the gun voltage changes
gives a second clue to the positions within the cell.

Which program does what?
========================

- ``cleed_nsym`` calculates a curve for each beam. ``cleed_sym`` groups equivalent
  beams when the surface and incidence allow it.
- ``crfac`` aligns the curves with the measurements and scores their agreement.
- ``csearch`` changes the structure and repeats the calculation to improve the fit.

Where to start
==============

- :ref:`start_here` runs a first comparison with measured data.
- :ref:`how_it_works` follows one spot from the gun to an uncertainty in a height.
- :doc:`choosing_a_program` compares ways to calculate and refine a structure.
- :doc:`manual/index` and the :download:`original manual <CLEED_Manual.pdf>`
  describe the programs and their file formats.

For published structures, see the Fritz Haber Institute's
`Open Surface Structure Database (oSSD) <https://www.fhi.mpg.de/1017073/oSSD/>`_.
For a short introduction to LEED crystallography, read Held :cite:p:`bg-Held2010`.
Soares and colleagues review potentials and search methods :cite:p:`bg-Soares2011`.
Van Hove compares surface structure techniques :cite:p:`bg-VanHove1999`.

What to record and cite
=======================

Record the program revision, input files, beam assignments, energy ranges and
fit settings. Identify the origin and energy reference of the
:ref:`phase shifts <phase_shift_file>`. CLEED reads a table of phases for
each scatterer. See :ref:`phsh` and :file:`data/phase/ORIGINS.txt` for the
tools and examples.

Cite the version of the `CLEED source <https://github.com/Liam-Deacon/CLEED>`_
you used, the experimental data and the methods relevant to your calculation.
For instance, a combined-space calculation with Pendry's R factor uses
:cite:p:`bg-Tong1977,bg-Pendry1980`. See :doc:`authors` for contributors
and :ref:`corrections` before comparing results across versions.

.. bibliography::
   :filter: docname in docnames
   :keyprefix: bg-
