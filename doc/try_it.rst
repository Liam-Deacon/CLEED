.. _try_it:

***********
Try it here
***********

Your browser calculates the diffraction of slow electrons from a real surface, one layer of copper on nickel (111).
Move the atoms until the calculated curves (lines) agree with the measured ones (points). There is nothing to install,
and nothing leaves your computer. The example runs when you open the page and again when you change a setting.
Choose *Stop* to interrupt it. A stopped scan keeps its completed rows without choosing a best height.

Heights are in angstroms (Å) and energies in electron volts (eV). The labels *fcc* and *hcp* mean face-centred
cubic and hexagonal close-packed sites.

The electrons come back from the crystal in a few directions only. Each direction is a **beam**, with a name such as
(1,0), and makes one spot on a screen. The curves show how bright each beam is at each energy of the electrons. The **R
factor** is one number for all differences between lines and points. **Smaller is better**: 0 means that the curves are
equal, about 1 that they have no relation.

.. raw:: html

   <link rel="stylesheet" href="_static/try_it/try_it.css">
   <div id="cleed-try">
   <noscript><p class="cleed-try-note">The calculation needs JavaScript. You see a fixed picture.</p></noscript>

.. figure:: _static/figures/try_it.svg
   :alt: Measured and calculated curves of four beams agree for copper at 2.08 Å. Below, the R factor of 15 heights
         has a sharp minimum there.
   :width: 360px
   :align: center

   Fixed picture: the best of 15 heights, calculated with the same programs.

.. raw:: html

   </div>
   <script src="_static/try_it/pool.js"></script>
   <script src="_static/try_it/try_it.js"></script>

What to try
===========

Each point starts where the one before ended.

.. list-table::
   :header-rows: 1
   :widths: 38 24 38

   * - Do this
     - You get
     - It shows
   * - Press *Find the best height*.
     - 2.08 Å, R factor 0.08
     - 2.07 and 2.09 Å fit well too (0.09). At 2.04 and 2.12 Å the R factor is more than twice as large.
   * - Choose the place *hcp*, press the button again. The same for *top*.
     - 0.66 at 1.84 Å, 0.78 at 2.12 Å
     - No height fits well there. *fcc* fits best of these three places.
   * - Back to *fcc* and 2.08 Å. Set the distance of the nickel layers to 2.05 Å.
     - R factor 0.07
     - Deeper layers count too, but less.
   * - Set the inner potential to 16 eV.
     - R factor 0.07, shift 7.5 eV
     - The energy shift replaces it, see below.
   * - Back to 8 eV. Set the damping to 1 eV.
     - R factor 0.25
     - Electrons go deeper, and the maxima are too narrow for this experiment.
   * - Back to 4 eV. Set the vibration to 0.1 Å.
     - R factor 0.28
     - Copper scatters less, most of all at high energies.

This is how a surface structure is found: calculate, compare, move the atoms, and do it again. ``csearch`` does the same
for many atoms at once, see :ref:`start_here`. A good fit does not prove a structure: a place which nobody has tried could
fit better.

What you see
============

.. list-table::
   :header-rows: 1
   :widths: 30 26 44

   * - On the page
     - In the files
     - Meaning
   * - Height of copper
     - ``po: Cu_BVH`` in ``*.inp``
     - From the first nickel layer to the copper atoms
   * - First to second nickel layer
     - ``po: Ni_BVH``, first line
     - 2.03 Å inside of the crystal
   * - Inner potential
     - ``vr:`` in ``*.bul``, negative
     - An electron gains this energy when it enters the crystal
   * - Damping
     - ``vi:`` in ``*.bul``
     - Electrons are lost on their way, so deep layers count less. It changes the curves only: ``crfac`` always uses
       its own 4 eV for the R factor (option ``-v``)
   * - Vibration of copper
     - ``dr3`` in ``*.inp``
     - Root mean square displacement in each direction
   * - R factor
     - ``crfac``, first number
     - For the definition see :ref:`crfac`
   * - Energy shift
     - ``crfac``, third number
     - The lines are drawn moved by this energy

- Points and lines are the curves which ``crfac`` compares. Both are smoothed, and each has the same height, because the R
  factor of Pendry does not use the brightness of a beam :cite:p:`try-Pendry1980`. One point stands for 5 eV.
- The picture has four beams. The R factor uses all five measured curves. Open *Beam values* to see each pair of curves.
- The start is the example ``examples/models/nicu`` of CLEED without a change.
  The five measured curves came with the first public CLEED release and
  `name neither the experimenter nor a licence <https://github.com/Liam-Deacon/CLEED/blob/master/examples/measured/DATA_SETS.rst#already-in-cleed>`__.

**Why does the inner potential hardly matter?** It moves all curves together:

   measured energy = calculated energy + shift

``crfac`` tries each shift from -10 to 10 eV and takes the best one. For the best structure and 0, 8 and 16 eV it
finds -8.5, -0.5 and 7.5 eV, and the R factor stays at 0.07. With 20 eV the shift would be more than 10 eV, so the R factor becomes worse.

.. raw:: html

   <details class="cleed-try-check"><summary><strong>Check yourself.</strong> The curve for <em>hcp</em> has a minimum too. Is this a second possible structure?</summary>
   <p>Not a good one. Each scan has a lowest point, also for a wrong model. Look at the value: 0.66 means that the
   curves do not agree, and 0.08 that they agree well. The R factor only gives an order. A model with an R factor eight times
   smaller is not eight times better or more probable. A search which only tries one place never shows this mistake.</p></details>

Repeat it on your computer
==========================

*Download results, inputs and receipt* saves one ZIP archive. It includes the curves, the comparison in
``rfactor`` and a record of the settings and files in ``receipt.json``. A scan adds ``scan.csv`` with one row for each height which was calculated.
Unpack it, open a terminal in its folder (Git Bash on Windows), and use the :ref:`installed programs <Installation>`:

.. code-block:: console

   $ export CLEED_PHASE="$PWD"
   $ cleed_nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o mine.res
   $ crfac -c Ni111_Cu.ctr -t mine.res
   0.082474 0.143800 -1.50 1547.50		#  Rp  RR  shift  range

This is the result for 2.08 Å after the first step above. ``README.txt`` has the line for your structure, and ``browser.res`` the
intensities of your browser. Compare these numbers with your own result. The page shows the version below the buttons.

Limits
======

- Only this surface for now.
- The button changes one number and keeps the others. A real search changes all of them together, and tries more models.
- The calculation is as accurate as the example: one energy every 4 eV, and partial waves up to
  *l* = 9 (copper 8). For a publication use more of both and see if the result changes.
- The browser needs WebAssembly with instructions that process several numbers at once.
  It uses up to three processor cores and can reuse the programs after loading.
  If your browser blocks a restart after *Stop*, reload the page.
- Larger surfaces and your own data need the installed programs, or a page of your own: :ref:`webassembly`.

.. bibliography::
   :filter: docname in docnames
   :keyprefix: try-
