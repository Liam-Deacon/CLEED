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

.. _library_packages:

In your own project
===================

**CMake.** This is :file:`examples/library/CMakeLists.txt`, a complete project with the two programs from above:

.. literalinclude:: ../examples/library/CMakeLists.txt
   :language: cmake

.. code-block:: console

   $ cmake -S "$CLEED/examples/library" -B build -DCMAKE_PREFIX_PATH="$CLEED"
   $ cmake --build build

``cleed::cleed_core`` is the shared library, or the static one if the installation has no shared library.
``cleed::cleed_core_static`` is always the static library. It does not exist in an installation with only the shared
library (``-DCLEED_CORE_STATIC=OFF``, or a package of Conan or vcpkg with shared libraries). On Windows, add the folder :file:`bin` of CLEED to ``PATH``
before you start a program with the shared library, because the DLL is there.

**pkg-config**, for example in a Makefile:

.. code-block:: console

   $ export PKG_CONFIG_PATH="$CLEED/lib/pkgconfig"
   $ eval "cc compare.c $(pkg-config --cflags --libs cleed_core)" '-Wl,-rpath,"$CLEED/lib" -o compare'

``eval`` is for a folder with a blank in its name: ``pkg-config`` writes ``\\`` in front of the blank, and only ``eval``
reads this. In a Makefile it is not necessary.

You can move the folder of CLEED, both ways find the files again.

A pre-release, for example 0.3.0-rc.1, is older than 0.3.0. ``find_package(cleed 0.3.0 CONFIG)`` and
``pkg-config --atleast-version=0.3.0 cleed_core`` do not accept it, ``find_package(cleed CONFIG)`` does.

The old ``pkg-config`` 0.29 (Ubuntu 22.04) has two limits. It does not work if the name of a folder has a blank, and
it takes a pre-release for the release. Its successor ``pkgconf`` (Ubuntu 24.04, Homebrew) has neither.

**Conan 2 and vcpkg.** CLEED is not in their public collections. Both need a copy of the source of CLEED, and make a
package with ``cleed_core`` and the programs, but without :ref:`mkiv`, which needs libtiff:

.. code-block:: console

   $ conan create . --build=missing                          # static, for the shared library add -o "&:shared=True"
   $ vcpkg install cleed --classic --overlay-ports=packaging/vcpkg

Then ``find_package(cleed CONFIG REQUIRED)`` and ``cleed::cleed_core`` are the same as above. With Conan, require
``cleed/`` and the version from the file :file:`VERSION`, with the generators ``CMakeDeps`` and ``CMakeToolchain``.

The licence of CLEED is the GNU General Public License, version 3 or later. It also applies to the library: if you give
others a program which contains it, the program needs a compatible licence.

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

There is no shared library if CLEED was built with ``-DBUILD_SHARED_LIBS=OFF``, unless you add ``-DCLEED_CORE_SHARED=ON``.
The Python module needs the shared one.

.. _library_old_headers:

Programs which use ``leed.h``
-----------------------------

The header files of the programs, for example :file:`leed.h` and :file:`crfac.h`, are in the folder
:file:`include/cleed` since 28 December 2026. Before, they were in :file:`include`, where another program could have a
file with the same name. If your own program does not find them any more, do one of these:

- write ``#include <cleed/leed.h>`` instead of ``#include <leed.h>``, the same for the other files,
- or change nothing in your program, and add ``-I"$CLEED/include/cleed"`` to the options of the compiler. With CMake:
  ``target_include_directories(program PRIVATE "${CLEED}/include/cleed")``.

They are not made for other projects and can change with each version. :file:`cleed_core.h` and :file:`cleed_core.hpp`
stay in :file:`include`.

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
