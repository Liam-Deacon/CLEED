.. _csearch:

csearch
=======

csearch performs the LEED model structure optimisation. It uses standard
optimisation algorithms, which can be selected by the user in order to perform the
search for the best fit geometry in N-dimensional parameter space (coordinates and
angles of incidence, but not vibrational amplitudes):

- the downhill simplex method and Powell's method are strictly downhill-orientated,
  i.e. they will find only the nearest R factor minimum,
- simulated annealing, particle swarm optimisation and differential evolution
  should in principle provide a means of locating the global R factor minimum within
  the given constraints, at the expense of many more search steps,
- the :ref:`scan <algorithm-scan>` calculates many random structures roughly, and starts simplex searches from the best ones.

Within each search step a set of geometrical parameters is chosen by the algorithm
depending on the R factor values achieved previously and in accordance with
user-specified symmetry constraints. The parameters are written to a file
serving as input for the LEED program (:envvar:`CSEARCH_LEED`) whose output is then
fed into the R factor program (:envvar:`CSEARCH_RFAC`), usually :ref:`crfac`, in
order to calculate an R factor value for the current parameter set.

.. _csearch_pso:

Particle Swarm Optimisation (PSO)
---------------------------------

The PSO algorithm is a population-based stochastic optimizer inspired by
social behaviour of bird flocking. Each particle in the swarm represents a
candidate solution that moves through parameter space according to its own
experience and the swarm's collective knowledge.

**Algorithm (Kennedy & Eberhart, 1995)**

For each particle *i* with position :math:`\mathbf{x}_i` and velocity
:math:`\mathbf{v}_i`:

1. **Velocity update:**

   .. math::

      \mathbf{v}_i(t+1) = \omega \mathbf{v}_i(t)
                        + c_1 r_1 (\mathbf{p}_i - \mathbf{x}_i(t))
                        + c_2 r_2 (\mathbf{g} - \mathbf{x}_i(t))

   where :math:`\omega` is the inertia weight, :math:`c_1` and :math:`c_2`
   are cognitive and social coefficients, :math:`r_1` and :math:`r_2` are
   uniform random values in [0,1], :math:`\mathbf{p}_i` is the particle's
   personal best, and :math:`\mathbf{g}` is the global best.

2. **Position update:**

   .. math::

      \mathbf{x}_i(t+1) = \mathbf{x}_i(t) + \mathbf{v}_i(t+1)

3. **Velocity clamping:** :math:`|\mathbf{v}_i| \le v_{\max}` to prevent
   divergence.

The implementation uses the constriction coefficient variant with defaults
tuned for LEED optimisation: :math:`\omega = 0.729`, :math:`c_1 = c_2 = 1.494`.

**References:**

- Kennedy, J., & Eberhart, R. (1995). Particle swarm optimization.
  *Proceedings of ICNN'95*, 4, 1942–1948.
  `doi:10.1109/ICNN.1995.488968 <https://doi.org/10.1109/ICNN.1995.488968>`_

- Shi, Y., & Eberhart, R. (1998). A modified particle swarm optimizer.
  *Proceedings of IEEE CEC 1998*, 69–73.
  `doi:10.1109/ICEC.1998.699146 <https://doi.org/10.1109/ICEC.1998.699146>`_

.. _csearch_de:

Differential Evolution (DE)
---------------------------

Differential Evolution is a population-based stochastic optimizer that
evolves candidate solutions using vector differences. The implementation
uses the classic DE/rand/1/bin variant.

**Algorithm (Storn & Price, 1997)**

For each target vector :math:`\mathbf{x}_i` in the population:

1. **Mutation:** Generate a mutant vector by combining three randomly
   selected distinct individuals :math:`a`, :math:`b`, :math:`c`:

   .. math::

      \mathbf{v}_i = \mathbf{x}_a + F (\mathbf{x}_b - \mathbf{x}_c)

   where :math:`F \in (0, 2]` is the differential weight (scaling factor).

2. **Crossover:** Create a trial vector :math:`\mathbf{u}_i` using binomial
   crossover:

   .. math::

      u_{i,j} = \begin{cases}
        v_{i,j} & \text{if } r_j < CR \text{ or } j = j_{\text{rand}} \\
        x_{i,j} & \text{otherwise}
      \end{cases}

   where :math:`CR \in [0, 1]` is the crossover probability and
   :math:`j_{\text{rand}}` ensures at least one component comes from the
   mutant.

3. **Selection:** Replace the target if the trial is at least as good:

   .. math::

      \mathbf{x}_i^{(t+1)} = \begin{cases}
        \mathbf{u}_i & \text{if } f(\mathbf{u}_i) \le f(\mathbf{x}_i^{(t)}) \\
        \mathbf{x}_i^{(t)} & \text{otherwise}
      \end{cases}

The implementation uses defaults tuned for LEED optimisation:
:math:`F = 0.8`, :math:`CR = 0.9`, population size = 10×ndim (minimum 20).

**References:**

- Storn, R., & Price, K. (1997). Differential Evolution – A Simple and
  Efficient Heuristic for Global Optimization over Continuous Spaces.
  *Journal of Global Optimization*, 11, 341–359.
  `doi:10.1023/A:1008202821328 <https://doi.org/10.1023/A:1008202821328>`_

- Storn, R., & Price, K. (1995). Differential Evolution—A Simple and
  Efficient Adaptive Scheme for Global Optimization over Continuous
  Spaces. International Computer Science Institute, Berkeley, CA,
  Technical Report TR-95-012.

.. _csearch_syntax:

Syntax
------
::

    csearch -i <input_file> [ OPTIONS... ]

.. _csearch_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 22 22 18 38

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-i``
     - file
     - mandatory
     - :ref:`Input file <input_file>` (:file:`*.inp`) with the start geometry and the
       constraints. Its name up to the first dot, without the directory, is the
       name of the project.
   * - ``-s``
     - method, see below
     - ``simplex``
     - Search algorithm. An unknown name is an error.
   * - ``-d``
     - number in Å
     - 0.10
     - Size of the first step from the start geometry, for all parameters.
       Particle swarm and differential evolution start with values from -d to +d.
       The steps of the angles are 5 degrees (``it``) and 50 degrees (``ip``) for
       ``-d 1``, so 0.5 and 5 degrees with the default. The value must be larger than 0.
       For simulated annealing it is also the scale of all later steps, none is longer than 5 times this value.
   * - ``-v``
     - file
     - none
     - Vertex file (:file:`*.ver`) of a former simplex search. The simplex method continues this search and
       calculates the vertices again first. Simulated annealing starts from the best vertex, with steps
       of ``-d``. The file must have the same number of parameters. With other methods the
       option is an error. The scan writes the file for its best simplex search, continue it with the simplex method.
   * - ``--candidate-phases``
     - no value
     - off
     - Experimental: each structure gets its own phase shifts from the program ``phsh``, which is not released.
       See :ref:`csearch_candidate_phases`.
   * - ``--max-evals``
     - integer > 0
     - 2000, or no limit
     - Largest number of evaluations, this is of calls of the function which is minimised. The default is 2000, only
       Powell's method has no limit without this option. Simulated annealing uses exactly this number, or fewer with
       ``--max-iters``, because its temperatures are spread over it. The simplex method and Powell's method never do
       more than this number. For the scan it is the number of calculations with the settings of the bulk file, the rough
       ones are not included. The first swarm and the first population are always calculated completely. A structure with a
       penalty above 1, because it is outside of a range, is one evaluation too, but it costs no LEED calculation.
       Only the first two structures of a search are always calculated, except for ``theta`` of 89.995 degrees or more.
   * - ``--max-iters``
     - integer > 0
     - 100 or 200, or no limit
     - Largest number of iterations. For Powell's method (100), particle swarm (200) and differential evolution
       (200). For simulated annealing it is the largest number of evaluations at each of the 30 temperatures, after the
       first steps are done and the first temperature is known. It has no limit without this option, but ``--max-evals``
       is valid. For the scan it is the number of simplex searches (10).
   * - ``--seed``
     - unsigned 64-bit integer
     - 0
     - Start value of the random numbers for simulated annealing, particle swarm,
       differential evolution and the scan. The same seed gives the same search. 0 stands for the
       built-in value.
   * - ``--pso-swarm``
     - integer > 0
     - 10 × parameters
     - Particle swarm: number of particles. Recommended: 10 to 100.
   * - ``--pso-inertia``
     - number > 0
     - 0.729
     - Particle swarm: inertia weight. Recommended: 0.4 to 0.9.
   * - ``--pso-c1``
     - number > 0
     - 1.49445
     - Particle swarm: cognitive coefficient. Recommended: 1.0 to 2.5.
   * - ``--pso-c2``
     - number > 0
     - 1.49445
     - Particle swarm: social coefficient. Recommended: 1.0 to 2.5.
   * - ``--pso-vmax``
     - number > 0, in Å
     - value of ``-d``
     - Particle swarm: largest change of a parameter in one iteration. The first positions are also not further
       from the start geometry than this value.
   * - ``--de-pop``
     - integer ≥ 4
     - 10 × parameters, at least 20
     - Differential evolution: size of the population. Recommended: 20 to 200. Less
       than 4 is an error.
   * - ``--de-weight``
     - number > 0
     - 0.8
     - Differential evolution: weight *F*. Recommended: 0.4 to 1.0. Values above 2
       are set to 2.
   * - ``--de-cr``
     - number > 0
     - 0.9
     - Differential evolution: crossover probability *CR*. Recommended: 0.5 to 1.0.
       Values above 1 are set to 1.
   * - ``--de-span``
     - number > 0, in Å
     - value of ``-d``
     - Differential evolution: the first population has values from -span to +span.
   * - ``--repeat``
     - integer > 0
     - not used
     - Simplex: largest number of new simplex searches at the end. Each one starts at the best structure with a new
       simplex of the size ``-d``, with steps in the negative and in the positive direction by turns. The search ends
       when two of them, one after the other, change no parameter by more than 0.005 and the R factor by no more than
       5e-4. ``--max-evals`` is valid for all of them together. See :ref:`below <csearch_repeat>`. With other methods the option is an error.
   * - ``--scan-points``
     - integer > 0
     - 100 × parameters, at least 200
     - Scan: largest number of rough structures. Structures with a penalty above 1 do not count.
   * - ``--scan-span``
     - number > 0, in Å
     - 0.4
     - Scan: the rough structures have values from -span to +span.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

The names of the methods (capital letters are allowed):

.. list-table::
   :header-rows: 1
   :widths: 45 25 30

   * - ``-s``
     - Method
     - Stops if
   * - ``si``, ``sx``, ``simplex``
     - Downhill simplex
     - The best and the worst vertex agree to 5e-4, or ``--max-evals``. With ``--repeat`` only if the result stays.
   * - ``po``, ``powell``
     - Powell
     - The value changes less than about 2.5e-4 in one iteration, ``--max-evals`` or
       ``--max-iters``.
   * - ``sa``, ``anneal``, ``annealing``, ``simulated``, ``simulated-annealing``
     - :ref:`Simulated annealing <algorithm-sa>`
     - After ``--max-evals`` evaluations, or earlier with ``--max-iters``, when all 30 temperatures are done.
   * - ``ps``, ``pso``, ``swarm``
     - :ref:`Particle swarm <csearch_pso>`
     - The best R factor is less than 5e-4, ``--max-evals`` or ``--max-iters``.
   * - ``de``, ``differential``, ``differential-evolution``
     - :ref:`Differential evolution <csearch_de>`
     - The best R factor is less than 5e-4, ``--max-evals`` or ``--max-iters``.
   * - ``sc``, ``scan``
     - :ref:`Rough scan, then simplex searches <algorithm-scan>`
     - After 10 simplex searches (``--max-iters``), after ``--max-evals`` exact calculations, or if no start is left.
   * - ``ga``, ``genetic``, ``genetic-algorithm``
     - Genetic algorithm
     - Not implemented, the program stops with an error.

All methods minimise the R factor plus the penalty ``rg`` (see below). :ref:`algorithm-sa` shows how good simulated
annealing is, compared with the simplex method. Particle swarm and differential evolution
practically always run until one of the
limits is reached, because the R factor of real data is never less than 5e-4.

.. _csearch_repeat:

.. rubric:: Is it really the minimum? The option ``--repeat``

The simplex method stops when the R factors of all vertices are nearly equal. This is also true in a flat valley, where
the R factor changes little over a long way, for example if a small change of the angle of incidence is balanced by the
atoms. Then the result depends on the start. With ``--repeat 20`` the search starts again at its result with a new, large
simplex, until two of them, with steps in opposite directions, find nothing better.

An example with a known answer: curves of Cu(001) were calculated for an angle of incidence of 0.5 degrees at the azimuth
22.5 degrees, with slightly different vibrations, damping and phase shifts than in the model. The search with ``sa: 1`` had to find
the angle and two distances, from four start azimuths.

.. list-table::
   :header-rows: 1
   :widths: 16 14 14 14 14 14 14

   * - Start azimuth
     - Angle, without
     - Azimuth, without
     - Calculations
     - Angle, ``--repeat 20``
     - Azimuth, ``--repeat 20``
     - Calculations
   * - 0
     - 0.45
     - 5
     - 42
     - 0.49
     - 25
     - 206
   * - 90
     - **0.17**
     - **86**
     - 72
     - 0.45
     - 22
     - 216
   * - 180
     - 0.48
     - 9
     - 80
     - 0.50
     - 25
     - 253
   * - 270
     - **0.13**
     - **98**
     - 75
     - 0.50
     - 23
     - 278

Without the option the R factors at the end were 0.082 to 0.115, with it 0.0797 for all four starts. The two distances were nearly the same
in all eight searches (within 0.006 Å), so here only the angle was wrong.

**The option is not a proof.** A new simplex starts with the size ``-d`` at the result, so it can miss another valley. An
example is the film of TiTe\ :sub:`2` in :ref:`measured_minima`. One search ended with 1.31 Å for a deep distance and an R
factor of 0.1363. With ``--repeat 4`` it stayed there: 0.1362, and no distance changed by more than about 0.01 Å. But
searches from other starts found up to 2.28 Å with nearly the same R factor. So use several start structures or
:ref:`the scan <algorithm-scan>`. There is a warning if no two new simplices in a row
ended at the same structure: use a larger number. If this does not help, the curves perhaps do not depend on one of the
parameters.

If a limit has ended a simplex or Powell search, a swarm, a differential evolution or a scan, the end of the log file has the line
``=> The search has stopped at the largest number of calculations (--max-evals)`` (or ``iterations (--max-iters)``, but
not for a scan). Then
the result is perhaps not a minimum yet. The exit status is 0. A simplex search can be continued with ``-v`` if all
vertices of the first simplex were calculated, that is one more than the number of parameters. With a smaller
``--max-evals`` there is no file :file:`.ver`.

Other rules:

- An unknown option and an argument which does not start with ``-`` are errors. There are no options for the bulk file
  and the control file: they are found by their names.
- An option must be written exactly as in the table, and its value is a separate argument: ``-d 0.05``, not ``-d0.05``.
  Versions until December 2026 only looked at the first letters, so ``-invalid x`` was read as ``-i nvalid``.
- If no geometry with a penalty ``rg`` up to 1 was calculated (limits ``zr:`` and ``rm:``), there was
  no real search. The last line of the log file is then
  ``=> No useful result: no geometry inside the limits was found (zr, rm)``, and the program stops with an error
  and the exit status 1. The files of the search remain.
- If the R factor program gives no R factor for a structure (for example ``nan``), the search stops with an error. This
  is so for all methods.

.. _csearch_rfactor:

LEED program and R factor
^^^^^^^^^^^^^^^^^^^^^^^^^

For each geometry the program starts these two commands::

    "$CSEARCH_LEED" -b "p.bsr" -i "p.par" -o "p.res" > "p.out"
    "$CSEARCH_RFAC" -t "p.res" -c "p.ctr" -r "rp" -s -10.00,10.00,0.25 > "p.dum"

``p`` is the name of the project. The lines ``rft:`` and ``rfr:`` of the :ref:`input file <inp_search>` change the type
of the R factor and the range of the shifts. For example ``rft: r2`` and ``rfr: 7`` give
``-r "r2" -s -7.00,7.00,0.25``. The shifts are always multiples of 0.25 eV, and 0 is one of them, so the limits are
rounded: ``rfr: 7.1`` gives the same command. Versions until December 2026 ignored these two lines. With ``sa: 1`` the
second command also gets the option ``-l``, see :ref:`crfac_options`.

The optical potential of the R factor is the default of :ref:`crfac`, 4 eV. For another value write a small script
which adds options at the end, because ``crfac`` uses the last value of an option. The file :file:`myrfac`::

    #!/bin/sh
    exec crfac "$@" -v 5.0

Then::

    chmod +x myrfac
    export CSEARCH_RFAC=$PWD/myrfac

Geometries which violate ``zr:`` or ``rm:`` get an additional value ``rg`` which is
added to the R factor. If it is greater than 1, there is no LEED calculation for this
geometry, except for the first two.

.. _csearch_candidate_phases:

New phase shifts for each structure
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

**Status: experimental.** It needs the native Rust program ``phsh`` of the `phaseshifts
<https://github.com/Liam-Deacon/phaseshifts>`_ project, built from at least commit
`6e2b014 <https://github.com/Liam-Deacon/phaseshifts/commit/6e2b01491de7c40e8bde267c1ffd338521fb9ad1>`_
or a later release shown to contain this correction. No such release is available yet. The version check reads only
the banner and does not prove the correction is present. The corrected ``phsh`` reserves exit code 6 for forbidden
overlap and turns a LEED child process's exit code 6 into 4, which ends the search with an error.

``phsh.py`` of this project cannot be used here. This option requires a native build of CLEED. WebAssembly builds
refuse it before reading the input. Physical validation remains outstanding.

Normally all trial structures use the same files of phase shifts. With ``--candidate-phases``, ``phsh`` calculates the
phase shifts of each trial structure from its positions, and then starts the LEED program.

Recomputing phases follows the geometry of frozen atomic densities and can lower R without improving the true
structure, because it neither relaxes bonding charge nor measures the error of the potential model.

In our two invented cases the gain was small: 0.0003 in R where the structure changed R by 0.29, and at most 0.001 Å
in the best height. The cheap alternative is: fit, make the tables again, fit again.

**Setup.** ``phsh seal`` writes a plan from the files of the start structure and a file which names the element and
the radius of each atom. See the documentation of ``phsh`` for this file. Then::

    phsh seal --atoms atoms.json -b p.bul -i p.inp -o plan.json
    export CSEARCH_LEED=/path/to/phsh
    export CSEARCH_RFAC=crfac
    export PHSH_PLAN=$PWD/plan.json
    export PHASESHIFTS_LEED=cleed_nsym
    csearch -i p.inp --candidate-phases

Before the first calculation ``csearch`` starts ``"$CSEARCH_LEED" --version``. It stops with a message if the answer
is not the line of the Rust program, or if ``PHSH_PLAN`` or ``PHASESHIFTS_LEED`` is not set. Without this check a
search with fixed tables could look like one with new tables.

**What it costs.** Each evaluation calculates all phase shifts again before the LEED calculation. A forbidden overlap
is found by ``phsh``, so it starts ``phsh`` but no LEED calculation.

**Forbidden structures.** A structure is forbidden if its penalty ``rg`` is above 1 (``limits``), or if ``phsh`` ends
with the exit code 6, for example for atoms which overlap too much (``overlap``). No R factor is calculated, also not
for the first two structures. The value which the search method gets is 1000000 + ``rg``. The score does not depend on the structures before. A genuine R factor above this score can make the optimiser
prefer a forbidden step, but only calculated structures can update the files :file:`.pmin`, :file:`.rmin` and
:file:`.bmin`. The start structure must be allowed.

Any other exit code of ``phsh``, an empty or comment-only result, and an R factor program which finds no curves,
end the search with an error. Best files are not evidence of a completed search unless the run reports completion.

The log file has a line like this for a forbidden structure. It has no ``rf:``::

    #  3 par: -0.400 forbidden: overlap rg:0.0000 rt:1000000.0000  dt: ...

At the end it counts all evaluations and the forbidden ones::

    => Evaluations: 19, forbidden by limits: 0, forbidden by overlap: 1

Lists of values in the log file, such as the corners of the last simplex, can contain the value 1000000.

**Limits.** These are refused with a message:

- the methods ``scan``, ``pso`` and ``de``. The scan changes the bulk file, which ``phsh`` does not accept. The other
  two do not begin with the start structure.
- the option ``-v``,
- the angle search (``sa: 1``),
- ``cleed_sym`` as ``PHASESHIFTS_LEED``. Only ``cleed_nsym`` was tested.

.. _csearch_environment:

Environment
-----------

- :envvar:`CSEARCH_LEED` and :envvar:`CSEARCH_RFAC` are mandatory.
- :envvar:`CLEED_PHASE` and :envvar:`CLEED_THREADS` are used by the LEED program.
- :envvar:`CSEARCH_MAX_EVALS`, :envvar:`CSEARCH_MAX_ITERS`, :envvar:`CSEARCH_SEED`,
  :envvar:`CSEARCH_PSO_SWARM`, :envvar:`CSEARCH_PSO_INERTIA`,
  :envvar:`CSEARCH_PSO_C1`, :envvar:`CSEARCH_PSO_C2`, :envvar:`CSEARCH_PSO_VMAX`,
  :envvar:`CSEARCH_DE_POP`, :envvar:`CSEARCH_DE_WEIGHT`, :envvar:`CSEARCH_DE_CR`,
  :envvar:`CSEARCH_DE_SPAN`, :envvar:`CSEARCH_REPEAT`, :envvar:`CSEARCH_SCAN_POINTS` and :envvar:`CSEARCH_SCAN_SPAN` are the defaults of the options with the same name.

.. _csearch_examples:

Examples
--------

The files are in :file:`examples/models/nicu`. The search writes to the current
directory, so work in a copy::

    export CLEED_PHASE=$PWD/data/phase
    export CSEARCH_LEED=cleed_nsym
    export CSEARCH_RFAC=crfac
    cp -R examples/models/nicu test
    cd test

Simplex with a first step of 0.05 Å which stops early, after about 10 evaluations::

    csearch -i Ni111_Cu.inp -d 0.05 --max-evals 10

Continue this search from its last simplex::

    cp Ni111_Cu.ver start.ver
    csearch -i Ni111_Cu.inp -v start.ver

Differential evolution with 12 members and 20 generations. The first coordinates are up to
0.2 Å from the start geometry, later ones can be further away. This takes some minutes::

    csearch -i Ni111_Cu.inp -s de --de-pop 12 --max-iters 20 -d 0.2 --seed 7

A scan with 100 rough structures up to 0.3 Å from the start geometry, then simplex searches with up to 200 calculations::

    csearch -i Ni111_Cu.inp -s scan --scan-points 100 --scan-span 0.3 --max-evals 200

Follow the search in another window::

    tail -f Ni111_Cu.log

Check a saved simplex before restarting
---------------------------------------

In the search folder, set the same :envvar:`CLEED_PHASE` for ``cleed restart`` and ``csearch``.
Use the :ref:`Python package <python_package>` to record the inputs as soon as the search stops, before editing them::

    cp Ni111_Cu.ver first.ver
    cleed restart Ni111_Cu.inp -v first.ver --save

Keep :file:`first.ver.json` beside :file:`first.ver`. To continue only on a match (exit 0)::

    cleed restart Ni111_Cu.inp -v first.ver && csearch -i Ni111_Cu.inp -v first.ver

The check reads decimal numbers as ``csearch`` writes them. It compares vertices, ordered moves,
angles, phase shifts and fit inputs, including comments and spacing. If one of them is different, or
the record is damaged, the exit code is 1. A curve or phase file with the same name and content may be
in another folder. A missing record gives ``unverified`` (exit 3). The check cannot find a change made
between the search and ``--save``.
When ``csearch`` reads the vertices, it checks the number of parameters before any calculation.

Files
-----

.. _csearch_files:

Input files
^^^^^^^^^^^

:file:`<project>.inp`
  The parameter input for the surface model. See :ref:`input_file` section
  for more information.

:file:`<project>.bul`
  The bulk parameter file. See :ref:`bulk_file` for more information.

:file:`<project>.ctr`
  The control parameter file for R factor evaluation. See
  :ref:`control_file` for more information.

The bulk file and the control file must be in the current directory, also if the
input file is in another one.

Output files
^^^^^^^^^^^^

The search writes :file:`.log`, :file:`.par`, :file:`.bsr`, :file:`.res`,
:file:`.out`, :file:`.dum`, :file:`.pmin`, :file:`.bmin` and :file:`.rmin`, and for
simplex and the scan :file:`.ver` and :file:`.vbk`. See :ref:`search_files`.

Notes
-----
Typically, 50 to 100 eV of data is needed per geometry search parameter,
e.g. for 1 atom with 3 parameters would require 150-300eV of data.
This is because the precision (error bar) :math:`RR` depends on the energy
range with a larger range leading to greater precision. For complex
adsorbate structures or overlayer superstructures, more data is needed
because there are more parameters to fit. One solution would be to go
to higher experimental energies, however this leads to a loss of sensitivity,
difficulties in resolving the LEED pattern (i.e. the spots are too close together),
vastly increased CLEED calculation times due to more scattering, as
well as beam damage to the sample. As such an alternative route would
be to use different angles of incidence. For more information see
:ref:`caoi_leed` (the angle-of-incidence wrapper program).

:ref:`csearch` does not calculate error bars of the coordinates. After the search,
``cleed errors project.inp`` of the :ref:`Python package <python_package>` finds them from the
R factors of geometries near the minimum and from :math:`RR`, see :ref:`accuracy_errors`.
