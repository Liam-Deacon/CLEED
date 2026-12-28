.. _webassembly:

***********
WebAssembly
***********

CLEED can be compiled for WebAssembly with `Emscripten <https://emscripten.org>`_. The programs then
run in a web page or in Node, without an installation. They print the same intensities as the native
programs. The page :ref:`try_it` uses them.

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

- ``runProgram`` starts any other program in the same way, for example :ref:`crfac` with ``crfac.js`` and ``crfac.wasm``
  from ``build-web/src/rfac``. See ``doc/_static/try_it/worker.js``.
- Each run needs a new program. Browsers keep the files in their cache, if the server allows it.
- The memory of a run stays occupied for a while. If a worker calculates often, give all its runs the same
  ``WebAssembly.Memory``, see ``calculate.js``. With this, :ref:`try_it` needs up to 550 MB instead of 730 MB (three
  workers, the highest value during six scans in Chromium).
- A calculation blocks the page. Start it in a web worker, see :ref:`web_workers`.
- If ``cleed_nsym.wasm`` is not in the folder of the page or worker, add ``locateFile: (name) => "folder/" + name`` to the
  options of ``createProgram``.
- ``csearch``, ``caoi_leed`` and ``caoi_rfac`` cannot start other programs in a web page. A page must do the search
  itself.

.. _web_workers:

Several processor cores in a web page
=====================================

One program uses one processor core, but a page can start several programs in `web workers
<https://developer.mozilla.org/docs/Web/API/Web_Workers_API>`_. The page stays usable during the calculation. Copy
``worker.js`` and ``pool.js`` from ``examples/webassembly`` to the folder with ``calculate.js``, ``cleed_nsym.js`` and
``cleed_nsym.wasm``. Then, in the page:

.. code-block:: html

   <script src="pool.js"></script>
   <script>
     async function example(structures) {
       const pool = makePool("worker.js", navigator.hardwareConcurrency);
       try {
         // many structures: each worker takes the next one
         const results = await Promise.all(structures.map((files) => pool.calculate(files)));

         // one structure: each worker calculates a part of the energies
         const result = await pool.calculateTogether(structures[0]);
       } finally {
         pool.close();
       }
     }
   </script>

``files`` and the results are the same as in ``calculate.js``, and the intensities do not depend on the number of
workers. Which function is better depends on the task:

- ``calculate`` for structures which do not depend on each other: a scan of a coordinate, several start structures, or
  several angles of incidence.
- ``calculateTogether`` for a search which needs the result of one structure before it can choose the next one. It uses
  the option ``-p`` of ``cleed_nsym``. The start of the calculation is repeated by each worker, so it is a little slower
  for many structures.

Seconds on an Apple M4 Max (12 fast and 4 slow cores, December 2026), without the start of the workers. The
intensities are, digit for digit, those of the native program:

.. list-table::
   :header-rows: 1
   :widths: 40 20 20 20

   * - Calculation
     - Chromium 159
     - WebKit 27.2
     - Firefox 159
   * - ``Ni111_Cu``, each of many structures, 1 worker
     - 0.9
     - 0.8
     - 0.9
   * - the same, 8 workers
     - 0.2
     - 0.3
     - 0.3
   * - ``Ni111_2x2O``, one structure, 1 worker
     - 4.6
     - 4.2
     - 5.4
   * - the same, 8 workers
     - 1.1
     - 1.6
     - 1.6

Each worker needs its own memory. Use fewer workers for large structures and on phones. A calculation which
fails only rejects its own promise. A worker which cannot be started, for example because ``worker.js`` is missing, is not
replaced. The page does not need special
HTTP headers, because the workers do not share memory.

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
     - 10.6
   * - native, Accelerate
     - 0.3
     - 1.7
     - 3.7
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
- One thread only, also with a larger number in ``CLEED_THREADS``. A web page can use web workers instead, see
  :ref:`web_workers`.
- ``mkiv`` is not built, because it needs libtiff. ``-DBUILD_MKIV=ON`` tries it with a libtiff for WebAssembly.
- There are only static libraries.
- The browser must support SIMD instructions (all current browsers do).
