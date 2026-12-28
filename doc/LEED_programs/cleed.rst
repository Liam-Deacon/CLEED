.. _cleed:

cleed
=====

.. _cleed_description:

Description
------------

In this **LEED** code, fully dynamical scattering theory has been implemented along
the lines of algorithms described by Pendry (layer doubling between successive
layers of atoms [43]) and Van Hove/Tong (combined space method for layers with
more than one atom per unit cell [44]). The extensive use of dynamical memory
allocation - an intrinsic feature of the C programming language - allows the
memory requirements, even for large surface unit cells, to be kept small. It
also allows a very flexible input format which does not impose any restrictions
on the number of bulk layers and overlayers, nor on the number of atoms therein
(other than the physically available memory). The input from the optimisation
program to the LEED program is simply a set of atomic coordinates from which
the program creates its own set of Bravais and/or composite layers. Scattering
matrices are calculated for these layers and used to evaluate the amplitudes for
multiple scattering between the layers.

While the main emphasis in the first development stage of the code had been
put on reducing the time needed for the giant matrix inversion, which is
part of the combined space method, in the second stage the symmetries among
beams were exploited in order to gain additional reductions in computing
times.

The scattering part of our implementation follows the algorithms developed by
Van Hove and Tong [44]. A completely new development is the automated set up
of the symmetry reduced list of beams according to the symmetry of the
surface. The symmetry is given by one rotation axis (``sr:``) or by one, two,
three, four or six mirror planes (``sm:``), see :ref:`bul_symmetry`. The command
``cleed symmetry`` finds these lines for a structure, see :ref:`symmetry`.

It does not include any linear approximations, such as tensor LEED [55][56],
which are, in general, incompatible with global search strategies such as
simulated annealing or the genetic algorithm, and can lead to errors even
in downhill-orientated optimisations when the search path enters regimes of
the parameter space where the approximation is inaccurate.

The input information required from the user is kept to a minimum; the
program creates most of its parameters from the geometry input provided in
the input files (:code:`*.bul` & :code:`*.inp`). The distribution of atoms
over different layers is performed by the program based on the atom
coordinates: atoms whose heights differ by less than 1.5 Å are put into
one composite layer, see :ref:`close_layers`. The list of beams (length of
vectors in plane wave representation) is created on the basis of the final
energy and the minimum distance between the layers.

There are three programs. :code:`cleed_sym` uses the symmetry of the surface,
:code:`cleed_nsym` does not. :code:`cleed` starts one of these two calculations,
see :ref:`cleed_mode`.

.. _cleed_sym:

cleed_sym
^^^^^^^^^

The symmetrised version :code:`cleed_sym` makes use of mirror and rotational
symmetries in the plane wave field and works thus with a reduced set of
beams which can speed up the calculations significantly (up to a factor
of 5 with respect to the non-symmetrised version). This mode is also available via
:code:`cleed --sym`. The symmetry is given by ``sr:`` or ``sm:`` in the bulk file,
see :ref:`bul_symmetry`. There are some restrictions:

- Only normal incidence, ``it: 0``. The program stops with an error message for other angles.
- Only isotropic vibrations. The program stops with an error message for ``nd3``.
- A rotation axis and mirror planes cannot be combined.
- The lattice vectors are made exactly symmetric. If they have only three or four digits,
  the intensities can differ slightly from those of :code:`cleed_nsym` (up to about 1 % for
  three digits).
- The result file contains only one beam of each group of equivalent beams. The
  :ref:`control file <control_file>` must use the indices which are in the result
  file.

.. _cleed_nsym:

cleed_nsym
^^^^^^^^^^

The non-symmetrised version :code:`cleed_nsym` does not have these restrictions.
It is more flexible and can treat most cases of surface geometries, provided
there is at least one bulk inter-layer distance greater than 0.79 Å (:code:`MIN_DIST`
in :file:`leed_def.h`). This mode is also available via :code:`cleed --nsym`.

Both programs can use the same input files. :code:`cleed_sym` needs the additional
lines ``sr:`` or ``sm:``, for which :code:`cleed_nsym` prints a warning ("could not
interpret line") and continues. It is strongly recommended to test the same input
file with both programs in order to check the consistency. The intensities of the
same beam agree to about 0.1 % or better; the difference becomes smaller with a
smaller ``ep``.

.. _cleed_syntax:

Syntax
------

::

    cleed [--auto|--sym|--nsym] -i <parameter_file> [-b <bulk_file>]
          [-o <result_file>] [-e] [-r <matrix_file> | -w <matrix_file>]

    cleed_nsym -i <parameter_file> [-b <bulk_file>] [-o <result_file>] [-e]

    cleed_sym  -i <parameter_file> [-b <bulk_file>] [-o <result_file>] [-e]
               [-r <matrix_file> | -w <matrix_file>]

The input can be one file, or it can be split into two files. The bulk file
(:code:`-b`) contains all the parameters which are not varied during the
optimisation: lattice, bulk atoms, energies, angles, potential, accuracy and
symmetry. The parameter file (:code:`-i`) then only contains the atoms of the
overlayer (``po:``). The calculation ignores all other lines in it, but ``it:``, ``nd3``, ``sr:`` and ``sm:`` also count
for the :ref:`selection of the mode <cleed_mode>`, and ``vr:`` changes the value which is printed in the protocol. Do not
write them into this file. Consequently, the search
program has to produce only this file in each iteration step of an automated
search. Without :code:`-b` all lines are read from the parameter file. The formats
are described in :ref:`bulk_file` and :ref:`input_file`.

.. _cleed_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 22 20 14 44

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-i``
     - file
     - mandatory
     - Parameter file with the atoms of the overlayer (:file:`*.inp`, or
       :file:`*.par` from a search). Without ``-b`` also the bulk file.
   * - ``-b``
     - file
     - file of ``-i``
     - Bulk file (:file:`*.bul`, or :file:`*.bsr` from a search).
   * - ``-o``
     - file
     - :file:`leed.res`
     - :ref:`Result file <result_file>` with the intensities. An old file is
       overwritten at the start of the program, but only if all options are right.
   * - ``-w``
     - file
     - none
     - ``cleed_sym`` only: write the reflection matrices of the bulk. An old file is overwritten when the input files
       were read without an error. Not with ``-e``: there are no matrices then, this is an error.
   * - ``-r``
     - file
     - none
     - ``cleed_sym`` only: read the reflection matrices of the bulk. ``-r`` and ``-w`` together are an error, also with
       the same file.
   * - ``-e``
     - none
     - off
     - Stop after the input was read. The result file is empty.
       Useful to check the input files.
   * - ``--auto``, ``--sym``, ``--nsym``
     - none
     - ``--auto``
     - ``cleed`` only, see :ref:`cleed_mode`.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

Rules for all three programs:

- The value is always a separate argument: ``-i file``, not ``-ifile``. It must
  have less than 256 characters.
- An unknown option, a missing value, a missing ``-i``, and an argument which does not start with
  ``-`` are errors (exit status 1). ``-r`` and ``-w`` are unknown for ``cleed_nsym``, also if it is started by
  ``cleed``.
- The result goes to the file of ``-o``. The standard output contains a protocol of
  the calculation, the standard error output warnings and times.

Bulk matrices
^^^^^^^^^^^^^

If several overlayers are calculated for the same bulk, the symmetrised program
can save the reflection matrices of the bulk with :code:`-w <storage_file>` and
use them again with :code:`-r <storage_file>`. With :code:`-r`, all parameters
must be given as usual. The program compares each energy with the next saved one, and stops with an error if the bulk, the
energy or the beams differ. The calculation can end earlier than the saved one, but it must have the same first energy and
step. The list of beams
also depends on the smallest distance between layers, including the overlayer.
With one of these options only one thread is used.

.. _cleed_mode:

Mode selection
^^^^^^^^^^^^^^

:code:`--auto`

  Detect symmetry markers (``sr``/``sm``) in the input files and select the
  appropriate mode (default). Auto-detection checks the bulk file first
  (``-b``), then the parameter file (``-i``). If no symmetry markers are
  found or the files are not readable, the calculation falls back to the
  non-symmetrised mode. This is also used for oblique incidence (``it`` is not
  0) and for ``nd3``, which are not possible in the symmetrised mode.

  The detection does not look at the values of ``sr`` and ``sm``. ``sr: 1`` or a marker in the
  parameter file only (which :file:`*.inp` files of a search often have) also
  selects the symmetrised mode.

:code:`--sym`

  Force the symmetrised implementation (equivalent to :code:`cleed_sym`).

:code:`--nsym`

  Force the non-symmetrised implementation (equivalent to :code:`cleed_nsym`).

Parts of a calculation
^^^^^^^^^^^^^^^^^^^^^^

:code:`-p <k>/<n>`

  Calculate only the energies number *k*, *k* + *n*, *k* + 2 *n*, and so on. The numbers of the parts ``1/n`` to ``n/n``
  together are, digit for digit, those of the complete calculation. Do not change ``ef:`` for this purpose: it also
  determines the number of beams.

  This is useful to divide one calculation between several computers, or between the web workers of a web page
  (:ref:`web_workers`). On one computer :envvar:`CLEED_THREADS` is simpler.

  The line ``#en`` of the result file contains the number of all energies. Therefore :ref:`crfac` does not accept a
  part. The option cannot be used with ``-r`` or ``-w``. For example, two parts and the complete result::

      cleed -i Ni111_Cu.inp -b Ni111_Cu.bul -o part1.res -p 1/2 > part1.out
      cleed -i Ni111_Cu.inp -b Ni111_Cu.bul -o part2.res -p 2/2 > part2.out
      grep -v '^#' part1.res > part1.txt
      grep -v '^#' part2.res > part2.txt
      (grep '^#' part1.res; paste -d '\n' part1.txt part2.txt | grep .) > nicu.res

  The energies must alternate as in the parts. Do not sort them: the printed energies can be equal if ``es:`` is very
  small.

Mode precedence
^^^^^^^^^^^^^^^

1. Command-line flags (``--auto``, ``--sym``, ``--nsym``)
2. :envvar:`CLEED_SYM` (if set)
3. Auto-detection (default)

Two different flags, for example ``--sym --nsym``, are an error.

.. _cleed_environment:

Environment
-----------

- :envvar:`CLEED_PHASE`: directory of the phase shifts. Mandatory, except if all
  atom names in the input files are full paths.
- :envvar:`CLEED_THREADS`: number of threads, default 1.
- :envvar:`CLEED_SYM`: mode of ``cleed`` if there is no flag.

.. _cleed_examples:

Examples
--------

The files of these examples are in :file:`examples/models/nicu`. Start in the directory of the source code and work in a
copy::

    export CLEED_PHASE=$PWD/data/phase
    cp -R examples/models/nicu test
    cd test
    cleed -i Ni111_Cu.inp -b Ni111_Cu.bul -o nicu.res > nicu.out

The bulk file contains ``sr: 3 0.0 0.0``, so the symmetrised mode is selected. The
calculation of 108 energies takes about a second. :file:`nicu.res` contains 19
beams. The same without symmetry, with four threads and 55 beams::

    CLEED_THREADS=4 cleed --nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o nicu.res > nicu.out

Compare the result with the experiment::

    crfac -c Ni111_Cu.ctr -t nicu.res

Save the matrices of the bulk, then use them for another overlayer (here the same)::

    cleed_sym -i Ni111_Cu.inp -b Ni111_Cu.bul -o a.res -w bulk.mat > a.out
    cleed_sym -i Ni111_Cu.inp -b Ni111_Cu.bul -o b.res -r bulk.mat > b.out

Check the input files only::

    cleed_nsym -e -i Ni111_Cu.inp -b Ni111_Cu.bul -o check.res

.. _cleed_notes:

Notes
-----

- The sequence of the parameters in the input files is arbitrary. If a parameter
  occurs more than one time, the last value is taken. If it is missing and has a
  default, the default is taken, often without a message. The used values are in the
  protocol on the standard output.
- Warnings like "could not interpret line" for ``rm:``, ``zr:``, ``sz:`` and
  ``sr:`` are harmless. These lines are for :ref:`csearch`.
- The warning "100 phase shifts missing in file ... (lmax = 9): set to 0." means
  that some lines of the phase shift file have less than ``lmax + 1`` values. This
  is normal for :file:`Cu_BVH.phs`.
- :ref:`crfac` compares the result with experimental curves, :ref:`csearch` finds
  the best geometry.
