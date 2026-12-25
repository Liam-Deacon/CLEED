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

The programs are started like the native ones, and use the same environment variables. For example in
``examples/models/nicu``:

.. code-block:: console

   $ export CLEED_PHASE=../../../data/phase
   $ ../../../build-wasm/src/leed_nsym/cleed_nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o Ni111_Cu.res

They read and write the files of the computer, and ``csearch`` can start the other programs. ``cmake --install build-wasm``
copies them to ``build-wasm/install``, unless you choose another folder with ``--prefix``. On Windows, start them with
``node``.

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

- Each run needs a new program. Browsers keep the files in their cache, if the server allows it.
- A calculation blocks the page. Start it in a `web worker
  <https://developer.mozilla.org/docs/Web/API/Web_Workers_API>`_.
- If ``cleed_nsym.wasm`` is not in the folder of the page or worker, add ``locateFile: (name) => "folder/" + name`` to the
  options of ``createProgram``.
- ``csearch``, ``caoi_leed`` and ``caoi_rfac`` cannot start other programs in a web page. A page must do the search
  itself.

BLAS
====

``-DWITH_BLAS=ON`` uses a BLAS library for the products of large matrices, and outside of WebAssembly also for their
inverse. The library must have the C interface
(``cblas_dgemm``, sometimes in a library ``cblas`` of its own) and integers of 4 bytes. This also works in WebAssembly:

.. code-block:: console

   $ tools/build_openblas_wasm.sh openblas-wasm
   $ emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DWITH_BLAS=ON \
           -DBLAS_LIBRARIES=$PWD/openblas-wasm/lib/libopenblas.a -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF

It is slower there than without a library, when CLEED uses its own products. Seconds for one calculation with
``cleed_nsym`` and one thread, from start to end of the program, the best of three (Apple M4 Max, Node 22, December 2026):

.. list-table::
   :header-rows: 1
   :widths: 34 22 22 22

   * - Program
     - Ni111_Cu
     - Ni111_2x2O
     - r7hcp
   * - native
     - 0.7
     - 3.5
     - 10.7
   * - native, Accelerate
     - 0.3
     - 1.7
     - 3.8
   * - native, OpenBLAS 0.3
     - 0.6
     - 2.9
     - 8.0
   * - WebAssembly
     - 1.0
     - 4.5
     - 13.4
   * - WebAssembly, OpenBLAS 0.3.34
     - 2.2
     - 10.3
     - 33.1

The intensities in the result files are the same for all five programs.

What is different
=================

- A program can use up to 4 GB of memory.
- The times in the output of the programs have no meaning.
- A file with bulk matrices (``cleed_sym -w``) can only be read by the build which wrote it, because the last digits differ.
- One thread only, also with a larger number in ``CLEED_THREADS``.
- ``mkiv`` is not built, because it needs libtiff. ``-DBUILD_MKIV=ON`` tries it with a libtiff for WebAssembly.
- There are only static libraries.
- The browser must support SIMD instructions (all current browsers do).
