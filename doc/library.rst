.. _library:

=================================
R factor as a library (C and C++)
=================================

The programs of CLEED read and write files. If you have the curves in the memory of your own program, for example in a
fit, a graphical program or a script, you can also calculate the R factor with the library ``cleed_core``:

- The result is the same as that of :ref:`crfac`, because the library contains the same functions.
- The functions print nothing, do not stop your program, and have no global data. Several threads can use them at the
  same time.
- There are no other dependencies.

The library contains the R factor and not (yet) the calculation of the curves, which needs :ref:`cleed_nsym`. For Python
there is :py:mod:`cleed.core`, see :ref:`python_core`.

First program
=============

The installation of CLEED puts the library into the folder :file:`lib` and the header files into :file:`include`. This
is :file:`examples/library/compare.c`. It compares two files with two columns, energy in eV and intensity:

.. literalinclude:: ../examples/library/compare.c
   :language: c

.. code-block:: console

   $ cc compare.c -I$CLEED/include -L$CLEED/lib -lcleed_core -lm -o compare
   $ cp $CLEED/examples/models/nicu/nicu_1?.* .
   $ ./compare nicu_11.smo2 nicu_11.fsm
   Rp = 0.0028, shift 0.0 eV, range 290 eV

The two files are the same measured curve, once smoothed, so the R factor is almost 0. ``$CLEED`` is the folder of the
installation. If there is a message that the library is not found when the program starts, add ``-Wl,-rpath,$CLEED/lib`` to the first command.

The same in C++, with :file:`cleed_core.hpp`. It needs C++11, and frees the memory by itself:

.. literalinclude:: ../examples/library/compare.cpp
   :language: cpp

With CMake:

.. code-block:: cmake

   find_library(CLEED_CORE cleed_core)
   find_path(CLEED_INCLUDE cleed_core.h)
   add_executable(compare compare.c)
   target_include_directories(compare PRIVATE ${CLEED_INCLUDE})
   target_link_libraries(compare PRIVATE ${CLEED_CORE} m)

and call it with ``cmake -DCMAKE_PREFIX_PATH=$CLEED ...``. On Windows, link without ``m`` if you use Visual Studio.

The library also works in WebAssembly, as :file:`libcleed_core.a` of an :ref:`Emscripten build <webassembly>`. C++ programs
need the option ``-fexceptions`` of ``em++`` there, otherwise an error stops the program.

Several beams
=============

Give one pair for each beam. The R factor is the average with the lengths of the common energy ranges and the weights,
as described for :ref:`crfac`. Pairs without common energies are left out, so check that ``result.curves`` is the number
of your pairs. If symmetrically equivalent beams were measured together, add up their calculated intensities first.

What the curves must look like
==============================

- Two or more points, with increasing energies in eV (0 to 1,000,000). ``cleed_curve_read`` sorts them, the other
  functions do not.
- The intensities can have any unit, and all numbers must be finite.
- The steps of the energies need not be equal, and the two curves can have different energies.

Otherwise the functions return an error.

.. list-table:: Return values
   :header-rows: 1
   :widths: 40 10 50

   * - Name
     - Value
     - Meaning
   * - ``CLEED_OK``
     - 0
     - No error
   * - ``CLEED_ERROR_ARGUMENT``
     - -1
     - A missing pointer, or an option or weight out of its range
   * - ``CLEED_ERROR_CURVE``
     - -2
     - Less than two points, energies which do not increase, or a number which is not finite
   * - ``CLEED_ERROR_OVERLAP``
     - -3
     - Nothing to compare: the curves have no common energies, or no structure
   * - ``CLEED_ERROR_MEMORY``
     - -4
     - Not enough memory
   * - ``CLEED_ERROR_FILE``
     - -5
     - The file cannot be read, or a line does not have two numbers

``cleed_error_text`` gives a text for each of them. In C++ there is an exception ``cleed::Error`` instead, and in Python
:py:exc:`cleed.CleedError`.

Reference
=========

.. doxygenfile:: cleed_core.h
   :project: CLEED
   :sections: briefdescription detaileddescription enum func innerclass public-attrib

C++
---

.. doxygenfile:: cleed_core.hpp
   :project: CLEED
   :sections: briefdescription detaileddescription func innernamespace innerclass public-func public-static-func public-attrib
