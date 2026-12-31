.. _settings:

************************
All settings at a glance
************************

This page says where each setting of CLEED is made. If you are new to CLEED, read
:ref:`start_here` first. The settings are of three kinds:

- **Options** on the command line. They choose files, the R factor, the search
  method and its limits.
- **Keywords** in the input files. They describe the surface, the energies, the
  angles and the accuracy of the LEED calculation.
- **Environment variables**. They choose directories, the number of threads, and
  the programs which are called by other programs.

If an option and an environment variable exist for the same setting, the option
has priority. See :ref:`environment` for the details.

Some settings gave wrong results in older versions, see :ref:`corrections`.

Where do I set ...?
===================

"Bulk file" is the file which is given with ``-b`` (:file:`*.bul`). Without
``-b`` it is the file which is given with ``-i``.

.. list-table::
   :header-rows: 1
   :widths: 5 27 44 24

   * - No.
     - Question
     - Answer
     - Details
   * - 1
     - Energies of the calculation
     - ``ei:``, ``ef:``, ``es:`` in the bulk file: first energy, last energy and
       step in eV.
     - :ref:`bul_energies`
   * - 2
     - Temperature, vibrations of the atoms
     - Behind the position of each atom, in ``pb:`` and ``po:`` lines:
       ``dmt <Debye temperature K> <mass amu> <temperature K>``, or a displacement
       in Å with ``dr1``, ``dr3`` or ``nd3``. There is no global temperature.
     - :ref:`displacements`
   * - 3
     - Number of threads
     - :envvar:`CLEED_THREADS`, 1 to 256, default 1.
     - :ref:`environment`
   * - 4
     - Directory of the phase shifts
     - :envvar:`CLEED_PHASE`. An atom name which starts with ``/`` is the full
       path of a file.
     - :ref:`phase_shift_file`
   * - 5
     - Angle of incidence
     - ``it:`` (polar) and ``ip:`` (azimuth) in the bulk file, in degrees.
       ``cleed_sym`` only calculates ``it: 0``.
     - :ref:`bul_energies`
   * - 6
     - Several angles of incidence in one fit
     - ``sa:`` and ``ipt:`` in the bulk file, ``ia:`` in the control file, and the
       programs :ref:`caoi_leed` and :ref:`caoi_rfac`.
     - :ref:`caoi_leed`
   * - 7
     - Symmetry of the LEED calculation
     - ``sr:`` or ``sm:`` in the bulk file, and ``cleed --sym``, ``--nsym`` or
       ``--auto``. :envvar:`CLEED_SYM` changes the default.
     - :ref:`bul_symmetry`, :ref:`cleed_mode`
   * - 8
     - Symmetry of the search
     - ``sr:`` in the :file:`*.inp` file.
     - :ref:`inp_search`
   * - 9
     - Type of the R factor
     - ``crfac -r r1|r2|rb|rp|rs``, default ``rp``. For a search: ``rft:`` in the :file:`*.inp` file.
     - :ref:`crfac_options`, :ref:`csearch_rfactor`
   * - 10
     - Energy shift between experiment and theory
     - ``crfac -s <first>,<last>,<step>`` in eV, default ``-10,10,0.5``.
       For a search: ``rfr: <last>`` in the :file:`*.inp` file, default 10, always with the step 0.25. It is rounded
       to a multiple of the step.
     - :ref:`crfac_options`, :ref:`csearch_rfactor`
   * - 11
     - Optical potential
     - For LEED: ``vr:`` (negative) and ``vi:`` (positive) in the bulk file, in eV. For curves over a long range,
       ``vr: rundgren c0 c1 c2 c3`` changes with the energy.
       For the R factor: ``crfac -v``, in eV, default 4.0. The two values are
       independent.
     - :ref:`bul_potential`, :ref:`bul_potential_energy`, :ref:`crfac_options`
   * - 12
     - Accuracy
     - ``ep:`` (a smaller value gives more beams) and ``lm:`` (largest angular
       momentum) in the bulk file. The border between bulk and overlayer file
       should be in a gap of more than 1.5 Å.
     - :ref:`bul_accuracy`, :ref:`close_layers`, test with :ref:`cleed converge <accuracy_settings>`
   * - 13
     - Search method
     - ``csearch -s simplex|powell|annealing|pso|de|scan``, default ``simplex``.
     - :ref:`csearch_options`
   * - 14
     - First step and length of a search
     - ``csearch -d <step in Å>``, default 0.1; ``--max-evals`` and
       ``--max-iters``.
     - :ref:`csearch_options`
   * - 15
     - Which coordinates are varied, and within which limits
     - ``sz:``, ``sr:``, ``sa:``, ``spn:`` and ``spp:``, ``zr:``, ``rm:`` in the
       :file:`*.inp` file.
     - :ref:`inp_search`
   * - 16
     - Which beams belong to which experimental curve, weights
     - ``ti=`` and ``wt=`` in the :file:`*.ctr` file.
     - :ref:`control_file`
   * - 17
     - Which programs a search calls
     - :envvar:`CSEARCH_LEED` and :envvar:`CSEARCH_RFAC`.
     - :ref:`environment`
   * - 18
     - Names of the output files
     - ``cleed -o``. The files of :ref:`csearch` have the name of the input file
       with another ending.
     - :ref:`search_files`

All tables
==========

.. list-table::
   :header-rows: 1
   :widths: 20 40 40

   * - Program
     - Options
     - Input files
   * - ``cleed``, ``cleed_sym``, ``cleed_nsym``
     - :ref:`cleed_options`
     - :ref:`bulk_file`, :ref:`input_file`, :ref:`phase_shift_file`
   * - ``crfac``
     - :ref:`crfac_options`
     - :ref:`control_file`, :ref:`result_file`
   * - ``csearch``
     - :ref:`csearch_options`
     - :ref:`input_file`, :ref:`bulk_file`, :ref:`control_file`,
       :ref:`search_files`
   * - ``caoi_leed``
     - :ref:`caoi_leed_options`
     - :ref:`bulk_file` with ``sa:`` and ``ipt:``
   * - ``caoi_rfac``
     - :ref:`caoi_rfac_options`
     - :ref:`control_file` with ``ia:``
   * - ``latt``
     - :ref:`latt_options`
     - :ref:`latt_input`
   * - ``patt``
     - :ref:`patt_options`
     - :ref:`patt_input`
   * - ``mkiv``
     - :ref:`mkiv_options`
     - :ref:`mkiv_input_file`, :ref:`mkiv_variable_file`,
       :ref:`mkiv_position_file`
   * - ``ftsmooth``
     - :ref:`ftsmooth_options`
     - two columns: energy, intensity
   * - ``debye``
     - :ref:`debye_options`
     - none
   * - ``set_env.sh``, ``set_env.py``
     - :ref:`set_env_options`
     - :file:`cleed.ini`

Settings of the build
=====================

These options belong to the command ``cmake -S . -B build``, for example ``-DWITH_BLAS=ON``.

.. list-table::
   :header-rows: 1
   :widths: 30 14 56

   * - Option
     - Default
     - Meaning
   * - ``CMAKE_BUILD_TYPE``
     - ``Release``
     - ``Debug`` and ``RelWithDebInfo`` keep the symbols for a debugger. With them, some programs print more. Visual Studio and Xcode choose the type with ``--config`` instead.
   * - ``CMAKE_INSTALL_PREFIX``
     - of CMake
     - Folder of the installation. The default is :file:`/usr/local` on Linux and macOS. ``cmake --install build --prefix <folder>`` has priority.
   * - ``USE_OPENMP``
     - ``ON``
     - Compile the library ``leed`` with the flags for OpenMP, if the compiler has it. CLEED does not use OpenMP at present, and the threads of :envvar:`CLEED_THREADS` do not need it.
   * - ``WITH_BLAS``
     - ``OFF``
     - Use a BLAS library (for example Accelerate or OpenBLAS) for products and inverses of large matrices. The last digits of the intensities can change. Recommended for large structures: with Accelerate, ``cleed_nsym`` needed 1.3 s instead of 3.3 s for 105 beams and 15 energies, and 0.37 s instead of 0.55 s for 49 beams (one thread, Apple M4 Max, December 2026). The intensities were the same. ``BLA_VENDOR`` or ``BLAS_LIBRARIES`` choose the library.
   * - ``CMAKE_INTERPROCEDURAL_OPTIMIZATION``
     - ``OFF``
     - Optimisation across the source files when the programs are linked. An option of CMake. With it ``cleed_nsym`` needed 4 to 13 % less time, together with Accelerate 9 to 27 % less (three examples, Apple M4 Max, December 2026). The printed intensities were the same.
   * - ``WASM_FOR_WEB``
     - ``OFF``
     - Only for :ref:`WebAssembly <webassembly>`: ``ON`` makes programs for a web page, ``OFF`` programs which run in Node.
   * - ``BUILD_MKIV``
     - ``ON``
     - Build ``mkiv``, which needs libtiff. ``OFF`` is the default for WebAssembly.
   * - ``WITH_GSL``
     - ``OFF``
     - Use the GNU Scientific Library in ``csearch``. This is not complete and does not compile.
   * - ``BUILD_TESTING``
     - ``ON``
     - Build the tests for ``ctest``.
   * - ``INSTALL_DOC``
     - ``ON``
     - Build and install this documentation.
   * - ``WITH_PHASESHIFTS``
     - ``OFF``
     - No longer used: CLEED does not build the Python package :ref:`phaseshifts <phsh>`. ``ON`` stops with a message. A build folder of an older version has ``ON`` stored, so configure it once with ``OFF``.
   * - ``WITH_QT``
     - ``OFF``
     - Build the :ref:`graphical programs <graphical_programs>`. Needs Qt.
   * - ``BUILD_PATT``
     - ``ON``
     - Build :ref:`patt`.
   * - ``BUILD_SET_ENV``
     - ``OFF``
     - Build the old program ``set_env``. It needs Python 2 and does not compile with Python 3. Use the scripts :ref:`set_env` instead.
   * - ``PACK_SOURCE``
     - ``OFF``
     - Put the source code into the package of ``cpack``.
   * - ``BUILD_SHARED_LIBS``
     - ``ON``
     - Build shared libraries (:file:`lib*.so`, :file:`*.dylib`, :file:`*.dll`), too. With ``OFF``, all libraries of CLEED are static, and the programs do not need the folder :file:`lib`. Most of them are then there twice with the same content, for example :file:`libleed.a` and :file:`libleedStatic.a`. The option is only for the libraries of CLEED: ``mkiv`` may still use a shared libtiff. The Python module :ref:`cleed.core <python_core>` needs ``ON``.
   * - ``CLEED_CORE_SHARED``, ``CLEED_CORE_STATIC``
     - ``OFF``, ``ON``
     - For the library :ref:`cleed_core <library>` only: build the shared library also with ``BUILD_SHARED_LIBS=OFF``, and install the static library.
   * - ``CLEED_DATA_DIR``, ``CLEED_CORE_LIBDIR``
     - ``.``, ``lib``
     - For packages which are installed into :file:`/usr`: the folder for examples, phase shifts and :ref:`set_env`, for example ``share/cleed``, and the folder for the library ``cleed_core``, for example ``lib64``.

``ON``, ``YES``, ``TRUE`` and ``1`` mean the same, and also ``OFF``, ``NO``, ``FALSE`` and ``0``. The commands for an installation are in :ref:`Installation`.

.. _settings_no_effect:

Settings without effect
=======================

These settings are read or are shown in a help text, but the present programs do
not use them.

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Setting
     - What happens
   * - ``sm:`` in the :file:`*.inp` file
     - Read by :ref:`csearch`, but mirror planes do not reduce the number of
       parameters.
   * - ``vr:`` in the :file:`*.inp` file
     - Not used if there is a bulk file (``-b``), with a warning. ``vr:`` belongs to the bulk file.
   * - ``e0=`` in the control file
     - Read, not used.
   * - :envvar:`CLEED_HOME`
     - Not read by the compiled programs.

:ref:`ftsmooth` and :ref:`debye` also ignore unknown options without a message. Check the spelling if an option seems
to have no effect.
