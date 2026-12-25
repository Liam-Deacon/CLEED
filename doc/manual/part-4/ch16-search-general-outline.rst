Chapter 16: General outline (SEARCH)
====================================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 45-46), compared with the
   programs of December 2026. All options, also those of the newer algorithms, are in
   :ref:`csearch_options`.

16.1 Syntax
-----------

The general calling syntax of the search program is:

.. code-block:: text

   csearch -i <parameter file> -d <initial displacement> \
           -s <search type> -v <vertex file>

``-i <parameter file>`` specifying the parameter input file is the only mandatory option.
The file contains the start geometry of the overlayer and the constraints of the search.
A sample file is shown in Table 17.1. The parameter file name without extension (up to the first dot) is used
as "project name" by the program in order to create names for output files. The bulk file ``<project>.bul`` with the
non-geometric parameters and the control file ``<project>.ctr`` of the R factor program must be in the current
directory.

``-d <initial displacement>`` specifies the initial displacements from the start geometry
for all parameters (default: 0.1). It must be greater than 0. For coordinates this is the length in Å. If the angles
of incidence are varied (``sa: 1``), 0.1 is a step of 0.5° for the polar angle and of 5° for the azimuth.

``-s <search type>`` specifies the search algorithm to be used for the structure
optimisation. Possible arguments are: ``po`` (Powell's method), ``sa`` (simulated annealing), ``ps`` (particle
swarm), ``de`` (differential evolution), ``sc`` (:ref:`rough scan and simplex searches <algorithm-scan>`), and ``si``, ``sx`` (both simplex algorithm, default). Longer
names such as ``simplex`` are also possible. ``ga`` (genetic algorithm) is not implemented: the program stops with
an error.

``-v <vertex file>`` allows to restart the search with the current simplex, if the simplex
algorithm is used. The argument ``<vertex file>`` is the ``*.ver`` file produced by the
program. Copy this file to another name before, because the new search overwrites it. Simulated annealing begins a new
search at the best vertex of this file, and does not change the file. The other methods do not have this option.

Write the options exactly like this, with a blank before the value. An unknown option is an error.

16.2 UNIX-Environment
---------------------

The program has been developed in a UNIX environment and uses a few UNIX specific
features. The most important is the use of environment variables:

``CSEARCH_LEED``
  Name of the program used for the LEED calculations.

``CSEARCH_RFAC``
  Name of the program used for the R factor evaluation.

Both variables are mandatory. They have to be set using the ``export`` or ``setenv`` UNIX commands,
respectively, before the program is called for the first time. The LEED program also needs ``CLEED_PHASE``, see
:doc:`../part-2/ch07-general-outline`. :ref:`environment_search` describes further variables.
