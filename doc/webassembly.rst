.. _webassembly:

***********
WebAssembly
***********

CLEED can be compiled for WebAssembly with `Emscripten <https://emscripten.org>`_. The programs then
run in a web page or in Node, without an installation. They print the same intensities as the native
programs.

Programs for Node
=================

.. code-block:: console

   $ emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF
   $ cmake --build build-wasm --parallel
   $ ctest --test-dir build-wasm

The programs are started like the native ones, for example
``build-wasm/src/leed_nsym/cleed_nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o Ni111_Cu.res``. They read and
write the files of the computer, and ``csearch`` can start the other programs.

Programs for a web page
=======================

.. code-block:: console

   $ emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release -DWASM_FOR_WEB=ON \
           -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF -DBUILD_TESTING=OFF
   $ cmake --build build-web --parallel

Copy ``cleed_nsym.js`` and ``cleed_nsym.wasm`` (about 220 kB together) from ``build-web/src/leed_nsym`` to
your web page. The function ``createProgram`` in ``cleed_nsym.js`` makes a new program with its own files in memory.
This is ``examples/webassembly/calculate.js``:

.. literalinclude:: ../examples/webassembly/calculate.js
   :language: javascript

- Each run needs a new program. The browser loads the files only once.
- A calculation blocks the page. Start it in a `web worker
  <https://developer.mozilla.org/docs/Web/API/Web_Workers_API>`_.
- ``csearch`` cannot start other programs in a web page. A page must do the search itself.

BLAS
====

``-DWITH_BLAS=ON`` uses a BLAS library for the products of large matrices. The library must have the C interface
(``cblas_dgemm``) and integers of 4 bytes. This also works in WebAssembly:

.. code-block:: console

   $ tools/build_openblas_wasm.sh openblas-wasm
   $ emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DWITH_BLAS=ON \
           -DBLAS_LIBRARIES=$PWD/openblas-wasm/lib/libopenblas.a -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF

It is not faster there, because OpenBLAS has no optimised code for WebAssembly. Without a library, CLEED uses its own
products. Seconds for one calculation with ``cleed_nsym`` and one thread (Apple M4 Max, December 2026):

.. list-table::
   :header-rows: 1
   :widths: 34 22 22 22

   * - Program
     - Ni111_Cu
     - Ni111_2x2O
     - r7hcp
   * - native
     - 0.7
     - 3.4
     - 9.7
   * - native, Accelerate
     - 0.4
     - 1.7
     - 4.2
   * - native, OpenBLAS 0.3
     - 0.6
     - 2.9
     - 7.6
   * - WebAssembly
     - 1.0
     - 4.3
     - 12.3
   * - WebAssembly, OpenBLAS 0.3.34
     - 2.2
     - 10.3
     - 30.1

The intensities in the result files are the same for all five programs.

What is different
=================

- One thread only. ``CLEED_THREADS`` has no effect.
- ``mkiv`` is not built, because it needs libtiff. ``-DBUILD_MKIV=ON`` tries it with a libtiff for WebAssembly.
- There are only static libraries.
- The browser must support SIMD instructions (all current browsers do).
