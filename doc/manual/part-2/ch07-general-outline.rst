Chapter 7: General Outline
==========================

This chapter provides an overview of running the CLEED programs, including
command-line syntax, environment configuration, and typical workflow.

.. _ch07-syntax:

7.1 Syntax
----------

The CLEED package consists of several executables that work together:

**Main LEED Calculation Programs**

.. code-block:: bash

   # Non-symmetrized calculation
   cleed_nsym -i <input_file> -b <bulk_file> -o <output_file>
   
   # Symmetry-adapted calculation (faster for symmetric surfaces)
   cleed_sym -i <input_file> -b <bulk_file> -o <output_file>

**R-factor Calculation**

.. code-block:: bash

   crfac -t <theoretical_file> -c <control_file> [-r <rfactor_type>]

Where ``<rfactor_type>`` can be:

- ``rp`` - Pendry R-factor (default)
- ``r1`` - R1 factor
- ``r2`` - R2 factor
- ``rb`` - Rb factor
- ``rs`` - R factor of Imre et al.

**Structural Search**

.. code-block:: bash

   csearch -i <input_file> [-s <method>]

The search program iteratively calls the LEED and R-factor programs to
optimize structural parameters.

**Common Options**

Most programs accept:

- ``-h, --help`` - Display usage information
- ``-V, --version`` - Display version information

See :ref:`cleed`, :ref:`crfac` and :ref:`csearch` for all options.

.. _ch07-environment:

7.2 Environment Variables
-------------------------

CLEED uses environment variables to locate data files and executables.
These can be set manually or using the provided ``set_env.sh`` script.

**Required Variables**

``CLEED_HOME``
   Base directory for the CLEED installation. Only the scripts ``set_env``
   use it, to locate executables and default data paths.

``CLEED_PHASE``
   Directory containing atomic phase shift files (``.phs``). Phase shifts
   are essential for scattering calculations and are element-specific.
   
   Example:
   
   .. code-block:: bash
   
      export CLEED_PHASE=/path/to/cleed/data/phase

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
   Path to AOI-capable LEED executable.

``CAOI_RFAC``
   Path to R-factor program for AOI analysis.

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
   (``surface.inp``, see :ref:`Chapter 8 <ch08-input-files>`).

3. **Run LEED Calculation**
   
   .. code-block:: bash
   
      cleed_nsym -i surface.inp -b surface.bul -o surface.res
   
   This generates theoretical I-V curves.

4. **Compare with Experiment**
   
   .. code-block:: bash
   
      crfac -t surface.res -c surface.ctr -r rp
   
   This calculates the R-factor between theory and experiment. The
   control file ``surface.ctr`` contains the names of the experimental
   curves and the calculated beams which belong to them
   (see :ref:`control_file`).

5. **Optimize Structure**
   
   Add the settings of the search to ``surface.inp``, at least the line
   ``zr:`` (see :ref:`inp_search`), and run:
   
   .. code-block:: bash
   
      csearch -i surface.inp

   ``csearch`` finds ``surface.bul`` and ``surface.ctr`` by the name.
   
   The search iteratively refines structural parameters to minimize
   the R-factor.

6. **Analyze Results**
   
   Extract the optimized structure from the search output and
   calculate error estimates from the R-factor variance.

.. seealso::

   - :doc:`ch08-input-files` for input file format
   - :doc:`../part-3/ch13-program-crfac` for R-factor details
   - :doc:`../part-4/ch15-program-csearch` for search algorithms

