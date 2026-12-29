.. _environment:

*********************
Environment Variables
*********************

This page lists all environment variables which are read by the programs of CLEED.
Set them before the program is started::

    export CLEED_PHASE=$HOME/cleed/phase        # sh, bash, zsh
    setenv CLEED_PHASE $HOME/cleed/phase        # csh, tcsh
    set CLEED_PHASE=C:\cleed\phase              # Windows, this window only

:ref:`set_env` describes scripts which set the variables of an installation:
``source <folder of CLEED>/bin/set_env.sh``.

.. list-table:: Overview
   :header-rows: 1
   :widths: 26 26 24 24

   * - Variable
     - Read by
     - Default
     - Option with priority
   * - :envvar:`CLEED_PHASE`
     - ``cleed``, ``cleed_sym``, ``cleed_nsym``
     - none, mandatory except for names with a full path
     - none
   * - :envvar:`CLEED_THREADS`
     - ``cleed``, ``cleed_sym``, ``cleed_nsym``
     - 1
     - none
   * - :envvar:`CLEED_SYM`
     - ``cleed``
     - ``auto``
     - ``--auto``, ``--sym``, ``--nsym``
   * - :envvar:`CSEARCH_LEED`
     - ``csearch``
     - none, mandatory
     - none
   * - :envvar:`CSEARCH_RFAC`
     - ``csearch``
     - none, mandatory
     - none
   * - ``CSEARCH_MAX_...``, ``CSEARCH_SEED``, ``CSEARCH_PSO_...``,
       ``CSEARCH_DE_...``
     - ``csearch``
     - see :ref:`below <environment_search>`
     - option of the same name
   * - :envvar:`CAOI_LEED`
     - ``caoi_leed``
     - none, mandatory
     - none
   * - :envvar:`CAOI_RFAC`
     - ``caoi_rfac``
     - none, mandatory
     - none
   * - :envvar:`RF_HELP_FILE`
     - ``crfac``
     - built-in help
     - none
   * - :envvar:`CLEED_HOME`
     - :ref:`set_env` scripts
     - set by the scripts
     - none

The commands of the :ref:`Python package <python_package>` have a default for three of them: its own folder of phase
shifts, and its own programs ``cleed_nsym`` and ``crfac``.

``csearch``, ``caoi_leed`` and ``caoi_rfac`` give all variables on to the programs
which they start. So :envvar:`CLEED_THREADS` and :envvar:`CLEED_PHASE` also work
within a search.

LEED calculation
================

.. envvar:: CLEED_PHASE

   Directory of the :ref:`phase shift files <phase_shift_file>`. The atom name
   ``Ni_BVH`` in an input file stands for the file
   :file:`$CLEED_PHASE/Ni_BVH.phs`. The variable is not needed if all names in the
   input files are full paths (they start with ``/``). Otherwise the program stops:
   "environment variable CLEED_PHASE not defined".

   The files of CLEED are in :file:`data/phase` of the source. Some of them are not checked, see
   :ref:`phase_shift_file`.

.. envvar:: CLEED_THREADS

   Number of energies which are calculated at the same time, an integer from 1 to
   256. The default is 1. Other values are an error. The results do not depend on
   the number of threads.

   More threads are not always faster. On an Apple M4 Max with 12 fast cores, a
   calculation with 105 beams and 15 energies was fastest with 4 to 8 threads. Try
   a few values with your own structure.

   Each thread needs its own memory. ``cleed_sym`` uses one thread only if the
   bulk matrices are read or written (``-r`` or ``-w``).

   The library for matrices (BLAS) may start threads of its own. CLEED limits it to
   one thread if this is possible. If not, there is a warning. In this case also
   set ``OPENBLAS_NUM_THREADS=1``, ``OMP_NUM_THREADS=1`` or
   ``VECLIB_MAXIMUM_THREADS=1``, depending on the library.

.. envvar:: CLEED_SYM

   Mode of :ref:`cleed`. The values are ``auto`` (default), ``yes``, ``true`` or
   ``1`` for the symmetrised program, and ``no``, ``false`` or ``0`` for the
   program without symmetry. Capital letters are allowed. Another value is an error.

   The options ``--auto``, ``--sym`` and ``--nsym`` have priority over this
   variable. ``cleed_sym`` and ``cleed_nsym`` do not read it.

.. _environment_search:

Search
======

.. envvar:: CSEARCH_LEED

   The program for the LEED calculations in :ref:`csearch`: ``cleed``,
   ``cleed_nsym``, ``cleed_sym`` or ``caoi_leed``. The name is enough if the
   program is found in :envvar:`PATH`. Otherwise give the full path. (For the commands of the Python package, a name is
   the program of the package.)

   Options are not possible here: ``CSEARCH_LEED="cleed --nsym"`` fails with
   "command not found". Use the program ``cleed_nsym`` or the variable
   :envvar:`CLEED_SYM` instead.

.. envvar:: CSEARCH_RFAC

   The program for the R factor in :ref:`csearch`: ``crfac`` or ``caoi_rfac``. The
   same rules as for :envvar:`CSEARCH_LEED` are valid. :ref:`csearch_rfactor` shows
   how to change the R factor.

The following variables set the default of an option of :ref:`csearch`. The option
has priority. A variable with a text or a number out of the range is ignored without a message, whereas
this is an error for an option. Text behind the number of a variable is not noticed: ``5abc`` is read as 5.

.. envvar:: CSEARCH_MAX_EVALS

   Same as ``--max-evals``. Integer greater than 0. Default: 2000 for simplex (with the first simplex), simulated
   annealing, particle swarm, differential evolution and the exact structures of a scan, no limit for Powell.

.. envvar:: CSEARCH_MAX_ITERS

   Same as ``--max-iters``. Integer greater than 0. Default: 100 for Powell, 200 for
   particle swarm and differential evolution. For simulated annealing it is the largest
   number of evaluations at each of the 30 temperatures, default: no limit. For a scan it is the largest number of
   simplex searches, default: 10. Not used by simplex.

.. envvar:: CSEARCH_SEED

   Same as ``--seed``. Unsigned 64-bit integer. The value 0 stands for the built-in
   seed, which is also the default. The same seed gives the same search. Not used by simplex and Powell.

.. envvar:: CSEARCH_PSO_SWARM

   Same as ``--pso-swarm``. Integer greater than 0. Default: 10 times the number of
   parameters.

.. envvar:: CSEARCH_PSO_INERTIA

   Same as ``--pso-inertia``. Greater than 0, default 0.729.

.. envvar:: CSEARCH_PSO_C1

   Same as ``--pso-c1``. Greater than 0, default 1.49445.

.. envvar:: CSEARCH_PSO_C2

   Same as ``--pso-c2``. Greater than 0, default 1.49445.

.. envvar:: CSEARCH_PSO_VMAX

   Same as ``--pso-vmax``. Greater than 0, in Å. Default: the value of ``-d``.

.. envvar:: CSEARCH_DE_POP

   Same as ``--de-pop``. Integer, at least 4, with less the program stops. Default: 10 times the number of
   parameters, at least 20.

.. envvar:: CSEARCH_DE_WEIGHT

   Same as ``--de-weight``. Greater than 0, default 0.8. Values above 2 are set to 2.

.. envvar:: CSEARCH_DE_CR

   Same as ``--de-cr``. Greater than 0, default 0.9. Values above 1 are set to 1.

.. envvar:: CSEARCH_DE_SPAN

   Same as ``--de-span``. Greater than 0, in Å. Default: the value of ``-d``.

.. envvar:: CSEARCH_REPEAT

   Same as ``--repeat``. Integer greater than 0. Default: no new simplex. Other methods than the simplex method ignore it.

.. envvar:: CSEARCH_SCAN_POINTS

   Same as ``--scan-points``. Integer greater than 0. Default: 100 times the number of parameters, at least 200.

.. envvar:: CSEARCH_SCAN_SPAN

   Same as ``--scan-span``. Greater than 0, in Å. Default: 0.4.

Several angles of incidence
===========================

.. envvar:: CAOI_LEED

   The program which is started by :ref:`caoi_leed` for each angle, for example
   ``cleed_nsym``. If it is not set, ``caoi_leed`` stops with a message.

.. envvar:: CAOI_RFAC

   The program which is started by :ref:`caoi_rfac` for each angle, usually
   ``crfac``. If it is not set, ``caoi_rfac`` stops with a message.

Other variables
===============

.. envvar:: RF_HELP_FILE

   Path of a text file which ``crfac -h`` shows instead of the built-in help. If the
   file cannot be read or is empty, the built-in help is shown.

.. envvar:: CLEED_HOME

   Parent directory of the CLEED distribution. It is used by the :ref:`set_env`
   scripts only. The compiled programs do not read it.

.. envvar:: PATH

   Search path of the system for programs.

.. envvar:: PHASESHIFTS_LEED

   Path of the LEED program which is started by the ``phsh.py`` script, see
   :ref:`phsh`. It belongs to the separate package ``phaseshifts``; no program of CLEED
   reads it. Old documents contain the wrong spellings ``PHASESHIFT_LEED`` and ``PHASHSHIFTS_LEED``.

Example
=======

A search with four threads, without symmetry::

    export CLEED_PHASE=$PWD/data/phase
    export CLEED_THREADS=4
    export CSEARCH_LEED=cleed_nsym
    export CSEARCH_RFAC=crfac
    cd examples/models/nicu
    csearch -i Ni111_Cu.inp -d 0.05
