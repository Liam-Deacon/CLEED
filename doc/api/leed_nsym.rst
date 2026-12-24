.. _api-leed-nsym:

======================
LEED Calculation (C)
======================

This page describes the C functions in ``src/leed_nsym``. They calculate the
intensities of the LEED beams for a given structure without the use of symmetry
(program :ref:`cleed_nsym <cleed_nsym>`). The functions for matrices, complex
numbers, spherical harmonics, lattice sums and layer doubling are also used by
``cleed_sym``. That program has its own functions for the phase shifts and for
the parts which use the symmetry (``src/leed_sym``).

.. contents:: On this page
   :local:
   :depth: 1

From the Input to the Intensities
=================================

.. mermaid::

   flowchart TB
       INPUT["Input files<br/>bulk, overlayer, phase shifts"] --> BEAMS["List of beams"]
       BEAMS --> LOOP["Next energy"]
       LOOP --> ATOM["Energy in the crystal, incoming beam,<br/>scattering by one atom"]
       ATOM --> SELECT["Beams for this energy"]
       SELECT --> BULK["Bulk, for each beam set:<br/>matrices of the layers,<br/>then infinite stack of layers"]
       BULK --> OVER["Overlayer:<br/>matrices of one layer after the other,<br/>each is added to the stack"]
       OVER --> SURF["Surface<br/>amplitudes in vacuum"]
       SURF --> INT["Intensities"]
       INT --> LOOP

The table shows which function does what. The first three steps are done once, the
others for each energy. The steps "one plane of atoms" to "one layer" belong to the
steps "bulk" and "overlayer": they are done for each layer there.

.. list-table::
   :header-rows: 1
   :widths: 25 40 35

   * - Step
     - What is calculated
     - Functions
   * - Start
     - Options of the command line, energy loop with one or more threads
     - :cpp:func:`cleed_nsym_main`, :cpp:func:`leed_energies_run`
   * - Input
     - Unit cells, atoms and their distribution over the layers, phase shifts,
       energies and angles
     - :cpp:func:`leed_inp_read_bul_nd`, :cpp:func:`leed_inp_leed_read_par`,
       :cpp:func:`leed_read_overlayer_nd`
   * - List of beams
     - All beams for the energy loop, and the list in the results file
     - :cpp:func:`leed_beam_gen`, :cpp:func:`leed_output_beam_list`
   * - Energy
     - Energy inside the crystal and incoming beam; this function also calculates
       the next step
     - :cpp:func:`leed_par_update_nd`
   * - One atom
     - Scattering matrix from the phase shifts, for isotropic or anisotropic
       vibrations
     - :cpp:func:`leed_par_mktl_nd`, :cpp:func:`leed_par_temp_tl`,
       :cpp:func:`leed_par_cumulative_tl`
   * - Beams for this energy
     - Beams which are needed at this energy
     - :cpp:func:`leed_beam_get_selection`
   * - One plane of atoms
     - Waves from all other atoms of the plane (lattice sum), and the scattering
       matrix of the plane for spherical waves
     - :cpp:func:`leed_ms_lsum_ii`, :cpp:func:`leed_ms_tmat_ii`,
       :cpp:func:`leed_ms_tmat_nd_ii`
   * - Several planes in one layer
     - Waves from one plane to the other, and the inversion of the matrix for all
       atoms
     - :cpp:func:`leed_ms_lsum_ij`, :cpp:func:`leed_ms_tmat_ij`,
       :cpp:func:`ms_partinv`
   * - One layer
     - Transmission and reflection matrices for plane waves, for a layer with one
       atom or with several atoms per unit cell
     - :cpp:func:`leed_ms_nd`, :cpp:func:`leed_ms_compl_nd`
   * - Bulk
     - Reflection matrix of the infinite crystal, separately for each beam set:
       the layers of one period, the infinite stack of periods, and a topmost
       layer if it does not belong to the period
     - :cpp:func:`leed_beam_set`, :cpp:func:`leed_ld_2lay`,
       :cpp:func:`leed_ld_2n`, :cpp:func:`leed_ld_2lay_rpm`
   * - Overlayer
     - Reflection matrix with one more layer
     - :cpp:func:`leed_ld_2lay_rpm`
   * - Surface
     - Amplitudes of the beams in vacuum
     - :cpp:func:`leed_ld_potstep0`
   * - Intensities
     - Squares of the amplitudes, one line in the results file
     - :cpp:func:`leed_output_int`

Conventions
===========

* **Units.** The functions use atomic units: energies in Hartree, lengths in Bohr,
  wave vectors in 1/Bohr and angles in radian. Only the input files, the results
  file and the messages have eV, angstrom and degrees.
* **Directions.** The z axis points out of the crystal. In the names of matrices, "p"
  or "+" is a wave in the direction of +z and "m" or "-" a wave in the direction of
  -z. The first sign belongs to the outgoing beam: ``Rpm`` is the reflection of a wave
  which goes into the crystal.
* **Matrices** (:cpp:type:`mat`). The first row, the first column and the first
  element have the number 1. In the matrices of a layer, rows belong to the outgoing
  and columns to the incoming beams.
* **Memory.** Most functions with a matrix as result take an old matrix as first
  argument, or ``NULL`` for a new one. They return the result, which is not
  necessarily at the old address: always use the returned value. The caller frees
  matrices with :cpp:func:`matfree`.
* **Quantum numbers.** The "natural order" of (l,m) is (0,0), (1,-1), (1,0), (1,1),
  (2,-2), ... with the index l(l+1) + m + 1.
* **Errors.** Most functions print a message and end the program after an error,
  because ``EXIT_ON_ERROR`` is defined in ``gh_stddef.h``. Return values with the note
  "only if EXIT_ON_ERROR is not defined" are only used without this definition. Some
  functions do not end the program: they return ``NULL``, 0 or -1, for example
  :cpp:func:`matinv` for a matrix of the wrong type, or continue after the message, for
  example :cpp:func:`leed_ms_tmat_nd_ii`. See the description of each function.

The formulas are those of J. B. Pendry, *Low Energy Electron Diffraction*, and of
M. A. Van Hove and S. Y. Tong, *Surface Crystallography by LEED*, see
:doc:`/references`.

Program and Energy Loop
=======================

.. doxygengroup:: leed_fn_program
   :project: CLEED
   :content-only:

Reading the Input
=================

.. doxygengroup:: leed_fn_input
   :project: CLEED
   :content-only:

Selection of Beams
==================

.. doxygengroup:: leed_fn_beams
   :project: CLEED
   :content-only:

Parameters and Atomic Scattering
================================

.. doxygengroup:: leed_fn_param
   :project: CLEED
   :content-only:

Multiple Scattering in a Layer
==============================

.. doxygengroup:: leed_fn_scatter
   :project: CLEED
   :content-only:

Layer Doubling
==============

.. doxygengroup:: leed_fn_doubling
   :project: CLEED
   :content-only:

Output
======

.. doxygengroup:: leed_fn_output
   :project: CLEED
   :content-only:

Special Functions
=================

.. doxygengroup:: leed_fn_qm
   :project: CLEED
   :content-only:

Complex Numbers
===============

.. doxygengroup:: leed_fn_complex
   :project: CLEED
   :content-only:

Matrices
========

Allocate, Copy and Take Apart
-----------------------------

.. doxygengroup:: matrix_fn_basic
   :project: CLEED
   :content-only:

Matrix Arithmetic
-----------------

.. doxygengroup:: matrix_fn_arith
   :project: CLEED
   :content-only:

Print, Write and Read
---------------------

.. doxygengroup:: matrix_fn_io
   :project: CLEED
   :content-only:

Data Structures
===============

.. doxygengroup:: matrix_struct
   :project: CLEED
   :content-only:

.. doxygengroup:: leed_crystal
   :project: CLEED
   :content-only:

.. doxygengroup:: leed_scattering
   :project: CLEED
   :content-only:

.. doxygengroup:: leed_beams
   :project: CLEED
   :content-only:

.. doxygengroup:: leed_energy
   :project: CLEED
   :content-only:

Constants and Tolerances
========================

.. doxygengroup:: leed_constants
   :project: CLEED
   :content-only:

.. doxygengroup:: leed_tolerances
   :project: CLEED
   :content-only:
