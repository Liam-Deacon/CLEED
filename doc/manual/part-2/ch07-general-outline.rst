Chapter 7: General Outline
==========================

This chapter provides an overview of running the CLEED programs, including
command-line syntax, environment configuration, and typical workflow. The printed manual
(``doc/CLEED_Manual.pdf``, pages 15-16) describes only the LEED program here.

.. _ch07-syntax:

7.1 Syntax
----------

The CLEED package consists of several executables that work together:

**Main LEED Calculation Programs**

.. code-block:: bash

   # Non-symmetrized calculation
   cleed_nsym -i <parameter_file> [-b <bulk_file>] [-o <results_file>]

   # Symmetry-adapted calculation (faster for symmetric surfaces)
   cleed_sym -i <parameter_file> [-b <bulk_file>] [-o <results_file>]
             [-r <storage_file>] [-w <storage_file>]

   # One of the two, selected from the symmetry in the input files
   cleed -i <parameter_file> [-b <bulk_file>] [-o <results_file>]

The first argument (``-i <parameter_file>``) specifying the parameter input file is the only
mandatory one. The file contains all the geometric and non-geometric parameters needed for the
LEED calculations. A sample file is shown in Table 8.1. Alternatively the input can be split into two
files, the parameter file and a bulk parameter file (Tables 8.2 and 8.3). The latter file
(``-b <bulk_file>``) contains all the parameters which are not varied during the optimisation.
Consequently, the search program has to produce only the parameter file containing the atom positions
of the overlayer in each iteration step of an automated search.

``-o <results_file>`` specifies the file name where the beam intensities will be written to. If this
argument is not used, the results will be written to the file ``leed.res``. Any existing file with the
same name as the results file will be overwritten.

``-r <storage_file>`` and ``-w <storage_file>`` specify files where the bulk reflection matrices can be
read from (``-r``) or written to (``-w``). Only ``cleed_sym`` has these options. This feature can be used in
order to save computer time. It is, however, only recommended for very time consuming bulk matrix
calculations, i.e. when the bulk unit cell contains more than one atom.

:ref:`cleed` describes all options.

**R-factor Calculation**

.. code-block:: bash

   crfac -c <control_file> -t <theoretical_file> [-r <rfactor_type>]

The control file contains the names of the files with the experimental curves, see
:doc:`../part-3/ch14-rfactor-io`. ``<rfactor_type>`` can be:

- ``rp`` - Pendry R-factor (default)
- ``r1`` - R1 factor (mean absolute difference)
- ``r2`` - R2 factor (mean-square difference)
- ``rb`` - Rb factor (correlation of the intensities)
- ``rs`` - Rs factor (modified Pendry R-factor of Imre et al.)

See :doc:`../part-1/ch04-r-factors` and :ref:`crfac`.

**Structural Search**

.. code-block:: bash

   csearch -i <project>.inp [-s <method>] [-d <step>] [-v <vertex_file>]

The search program iteratively calls the LEED and R-factor programs to
optimize structural parameters. It also needs the files ``<project>.bul`` and ``<project>.ctr`` in the
current directory. See :doc:`../part-4/ch16-search-general-outline` and :ref:`csearch`.

**Common Options**

These programs accept:

- ``-h, --help`` - Display usage information
- ``-V, --version`` - Display version information

There is no common option for more output. ``-v`` has a different meaning in ``crfac`` (optical potential)
and in ``csearch`` (vertex file). An unknown option is an error.

See :ref:`cleed`, :ref:`crfac` and :ref:`csearch` for all options.

.. _ch07-environment:

7.2 Environment Variables
-------------------------

CLEED uses environment variables to locate data files and executables.
These can be set manually or using the provided ``set_env.sh`` script.

:ref:`environment` describes all of them.

**Phase Shifts**

``CLEED_PHASE``
   Directory containing atomic phase shift files (``.phs``). Phase shifts
   are essential for scattering calculations and are element-specific. The variable is
   mandatory, except if all phase shift files are given with their full path.

   Example:

   .. code-block:: bash

      export CLEED_PHASE=/path/to/cleed/data/phase

**Installation**

``CLEED_HOME``
   Base directory for the CLEED installation. Only the scripts ``set_env``
   use it, to locate executables and default data paths. The programs do not need it.

**Search Program Variables**

``CSEARCH_LEED``
   Path to the LEED calculation executable called by ``csearch``,
   for example ``cleed_nsym``. Mandatory for a search.

``CSEARCH_RFAC``
   Path to the R-factor executable called by ``csearch``, usually
   ``crfac``. Mandatory for a search.

**Angle-of-Incidence Variables**

For angle-of-incidence (AOI) calculations:

``CAOI_LEED``
   LEED program which :ref:`caoi_leed` starts for each angle, for example ``cleed_nsym``.
   (``cleed_sym`` only calculates normal incidence.)

``CAOI_RFAC``
   R-factor program which :ref:`caoi_rfac` starts for each angle, usually ``crfac``.

**Setting Up the Environment**

The easiest way to configure the environment is using the provided script:

.. code-block:: bash

   source set_env.sh --check

This script:

1. Locates CLEED executables in PATH or CLEED_HOME (default: the folder
   of the installation to which the script belongs)
2. Sets all required environment variables
3. Optionally verifies that all paths are valid (with ``--check``)

For Windows users, ``set_env.cmd`` sets the same variables. It has no options.
See :ref:`set_env`.

.. _ch07-workflow:

7.3 Typical Workflow
--------------------

A standard LEED-IV analysis follows this workflow:

1. **Prepare Phase Shifts**

   Obtain or calculate atomic phase shift files for all elements in
   your surface structure. Place them in the ``CLEED_PHASE`` directory.

2. **Create Input Files**

   Write the bulk file (``surface.bul``) and the file with the trial structure
   (``surface.inp``), see :doc:`ch08-input-files`.

3. **Run LEED Calculation**

   .. code-block:: bash

      cleed_nsym -i surface.inp -b surface.bul -o surface.res > surface.out

   This generates theoretical I-V curves.

4. **Compare with Experiment**

   Write a control file ``surface.ctr``. It contains the names of the files with the experimental
   curves and the calculated beams which belong to them
   (see :doc:`../part-3/ch14-rfactor-io`):

   .. code-block:: bash

      crfac -c surface.ctr -t surface.res -r rp

   This calculates the R-factor between theory and experiment.

5. **Optimize Structure**

   Add the constraints of the search to ``surface.inp``, at least the line ``zr:`` (see
   :doc:`../part-4/ch17-search-input-files`), and run:

   .. code-block:: bash

      export CSEARCH_LEED=cleed_nsym
      export CSEARCH_RFAC=crfac
      csearch -i surface.inp

   ``csearch`` finds ``surface.bul`` and ``surface.ctr`` by the name.
   The search iteratively refines structural parameters to minimize
   the R-factor.

6. **Analyze Results**

   The optimized structure is in the file ``surface.pmin`` (see
   :doc:`../part-4/ch18-search-output-files`). Calculate error estimates from the R-factor variance.

:ref:`start_here` shows this workflow with a complete example.

.. seealso::

   - :doc:`ch08-input-files` for input file format
   - :doc:`../part-3/ch13-rfactor-general-outline` for R-factor details
   - :doc:`../part-4/ch15-search-program-description` for search algorithms

