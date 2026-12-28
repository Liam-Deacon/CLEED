.. _result_file:

****************************
``*.res`` (calculated IV)
****************************

Purpose
=======

The result file is written by :ref:`cleed` (option ``-o``) and read by :ref:`crfac` (option ``-t``). It
contains the calculated intensities of all beams.

Format
======

Lines which start with ``#`` are the header, all other lines are data.

.. list-table::
   :header-rows: 1
   :widths: 14 34 52

   * - Line
     - Values
     - Meaning
   * - ``#pn``
     - text
     - Name of the program. Only ``cleed_sym`` writes this line, with ``CLEED_SYM``. In versions until December 2026
       the name was ``CLEED_NSYM``.
   * - ``#vn``
     - text
     - Program and version.
   * - ``#rv``
     - text
     - Commit of the source from which the program was built, and the date of this commit. ``+changes`` means that the
       source was changed, ``unknown`` that it is not known. Older files do not have this line, see
       :ref:`file_versions`.
   * - ``#ts``
     - text
     - Date and time of the start.
   * - ``#vr``
     - ``rundgren`` c0 c1 c2 c3
     - Only if the potential changes with the energy: the values of the line ``vr:`` of the bulk file, see
       :ref:`bul_potential_energy`. Without this line the potential was one number, or the file is from an older version.
   * - ``#en``
     - n ei ef es
     - Number of energies, first energy, upper limit (``ef``) and step in eV. The last energy can be less than the
       limit.
   * - ``#bn``
     - n
     - Number of beams.
   * - ``#bi``
     - i h k set
     - For each beam: its number from 0, the indices h and k with respect to the (1×1) cell, and the number of
       the beam set.

Each data line contains the energy in eV (in the vacuum) and then the intensities of all beams in the
sequence of the ``#bi`` lines. The intensity is relative to the intensity of the incident beam. It is 0 if the
beam does not exist at this energy, and also if it is smaller than about 1e-10.

There is one list of beams in a file, and each beam is there once. ``crfac`` stops with an error if there is a second line
``#bn``, for example in two results which were joined. Calculate all energies at once instead, or remove the second header
if its beams have the same order, and correct ``#en``.

With symmetry (``cleed_sym``) only one beam of each group of equivalent beams is in the file.

Example
=======

The start of a file of ``cleed_sym`` (the data lines are shortened)::

    #pn CLEED_SYM
    #vn cleed_sym - version 1.1 (0.1.0 - )
    #rv 0123456789ab 2026-12-27
    #ts Sun Dec 27 08:49:15 2026
    #
    #en 21 70.000000 150.000000 4.000000
    #bn 19
    #bi 0 0.000000 0.000000 0
    #bi 1 -1.000000 0.000000 0
    #bi 2 -1.000000 1.000000 0
    ...
    70.00 3.420171e-03 4.829312e-03 5.726545e-03 ...

One beam can be plotted with ``gnuplot``. The column is the number of the beam plus 2, so this is beam 1::

    plot "Ni111_Cu.res" using 1:3 with lines

:ref:`crfac` can write calculated and experimental curves together (option ``-w``).
