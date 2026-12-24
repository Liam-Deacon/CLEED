.. _library:

=================================
R factor as a library (C and C++)
=================================

The programs of CLEED read and write files. If you have the curves in the memory of your own program, for example in a
fit, a graphical program or a script, you can also calculate the R factor with the library ``cleed_core``:

- The result for the same curves and options is that of :ref:`crfac`, because the library contains the same functions.
- The functions print nothing, do not stop your program, and have no global data. Several threads can use them at the
  same time, if they do not change the same curve.
- There are no other dependencies.

The library contains the R factor and not (yet) the calculation of the curves, which needs :ref:`cleed_nsym`. For Python
there is :py:mod:`cleed.core`, see :ref:`python_core`.

First program
=============

The installation of CLEED puts the library into the folder :file:`lib` and the header files into :file:`include`. This
is :file:`examples/library/compare.c`. It compares two files with two columns, energy in eV and intensity:

.. literalinclude:: ../examples/library/compare.c
   :language: c

On macOS and Linux, in an empty folder. ``CLEED`` is the folder of the installation:

.. code-block:: console

   $ CLEED=$HOME/cleed
   $ cp "$CLEED"/examples/models/nicu/nicu_11.* .
   $ cc "$CLEED/examples/library/compare.c" -I"$CLEED/include" -L"$CLEED/lib" -Wl,-rpath,"$CLEED/lib" -lcleed_core -lm -o compare
   $ ./compare nicu_11.smo2 nicu_11.fsm
   Rp = 0.0028, shift 0.0 eV, range 290 eV

The two files are the same measured curve, once smoothed, so the R factor is almost 0. The option ``-Wl,-rpath`` tells the
program where the library is when it starts.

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

and call it with ``cmake -DCMAKE_PREFIX_PATH="$CLEED" ...``. On Windows, link without ``m`` if you use Visual Studio, and
add the folder :file:`bin` of CLEED to ``PATH`` before you start the program, because the DLL is there.

.. list-table:: Installed files
   :header-rows: 1
   :widths: 26 42 32

   * - System
     - Shared library
     - Static library
   * - Linux
     - :file:`lib/libcleed_core.so`
     - :file:`lib/libcleed_core.a`
   * - macOS
     - :file:`lib/libcleed_core.dylib`
     - :file:`lib/libcleed_core.a`
   * - Windows, MinGW
     - :file:`bin/libcleed_core.dll`, :file:`lib/libcleed_core.dll.a`
     - :file:`lib/libcleed_coreStatic.a`
   * - Windows, Visual Studio
     - :file:`bin/cleed_core.dll`, :file:`lib/cleed_core.lib`
     - :file:`lib/cleed_coreStatic.lib`
   * - WebAssembly
     - none
     - :file:`lib/libcleed_core.a`

There is no shared library if CLEED was built with ``-DBUILD_SHARED_LIBS=OFF``. The Python module needs the shared one.

The library also works in WebAssembly, as :file:`libcleed_core.a` of an :ref:`Emscripten build <webassembly>`. C++ programs
need the option ``-fexceptions`` of ``em++`` there, otherwise an error stops the program.

Several beams
=============

Give one pair for each beam. The R factor is the average with the lengths of the common energy ranges and the weights,
as described for :ref:`crfac`. Pairs without common energies are left out, so check that ``result.curves`` is the number
of your pairs. If symmetrically equivalent beams were measured together, add up their calculated intensities first.

What the curves must look like
==============================

For ``cleed_rfactor``, each curve needs

- two or more points, with increasing energies from 0 to 1,000,000 eV,
- finite intensities up to 1e30. Measured curves can have any unit.

The steps of the energies need not be equal, and the two curves can have different energies.

Theoretical intensities below 1e-10 at the beginning of a curve are left out, as in ``crfac``, because a beam has no
intensity before it appears. Use the intensities as :ref:`cleed_nsym` writes them, relative to the incident beam.

``cleed_curve_read`` sorts the points by their energy. It also accepts a file with a single point or with equal energies,
which ``cleed_rfactor`` then refuses. Otherwise the functions return an error. A title in the file needs a ``#`` at the
beginning of its line.

If your program uses the language of the user for numbers, with a decimal comma, files with a decimal point cannot be
read: ``cleed_curve_read`` returns ``CLEED_ERROR_FILE``. Many graphical programs do this when they start. Call
``setlocale(LC_NUMERIC, "C")`` before you read the file.

Who frees the memory
====================

Each curve from ``cleed_curve_read``, ``cleed_curve_alloc`` or ``cleed_curve_copy`` needs one ``cleed_curve_free``, also
before you use the same variable for another file. ``b = a`` copies only the pointers, so use ``cleed_curve_copy`` for a
second curve. If your program has the arrays already, no copy is necessary:

.. code-block:: c

   double energy[] = {50, 52, 54}, intensity[] = {0.1, 0.4, 0.2};
   cleed_curve curve = {3, energy, intensity};      /* do not call cleed_curve_free for this one */

Older and newer versions
========================

``CLEED_CORE_ABI`` in the header is the number of the interface, and ``cleed_core_abi()`` gives the number of the library
which your program really uses. If both are equal, a newer library works with your program without compiling it again. New
functions do not change the number. Shared libraries for Linux and macOS have the number in their file name too.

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
