.. _latt:

latt
====

:code:`latt` generates the atoms of a surface of a crystal. The input is either a simple
lattice (fcc, bcc, hcp, diamond) with the Miller indices of the surface, or a file with
lattice vectors and atoms. The output is a list of atoms which can be shown with programs
for molecules. The lattice vectors of the surface, which are needed for the
:ref:`bulk file <bulk_file>`, are in the control output.

.. _latt_syntax:

Syntax
------

::

    latt -h <h> -k <k> -l <l> [ OPTIONS... ]
    latt -i <input_file> [ OPTIONS... ]
    latt < <input_file>

.. _latt_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 26 20 14 40

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-t``, ``--lattice``
     - ``fcc``, ``bcc``, ``hcp``, ``dia``
     - ``fcc``
     - Type of the lattice. Another value is an error.
   * - ``-a``
     - number in Å
     - 1.0
     - Lattice constant a.
   * - ``-c``
     - number in Å
     - 0
     - Lattice constant c, only for ``hcp``. 0: 1.59 times a.
   * - ``-h``, ``-k``, ``-l``
     - integer
     - 0, 0, 1
     - Miller indices of the surface.
   * - ``-n``, ``--atom``
     - text
     - ``C``
     - Name of the atoms. It must start with a letter.
   * - ``-i``, ``--input``
     - file
     - none
     - Read the lattice from a file, see :ref:`latt_input`. ``-a``, ``-c`` and ``-n`` are not used then. The Miller
       indices refer to ``a1``, ``a2`` and ``a3`` of the file. ``-t`` is ignored with a warning, before and behind
       ``-i``.
   * - ``--max-layers``
     - integer
     - 20
     - Number of layers of unit cells. 0: chosen by the program.
   * - ``--max-cells``
     - integer
     - 5
     - Number of unit cells in each lateral direction. 0: fill the image. The length of the image, ``il:``, always limits
       the sample (30 Å).
   * - ``--max-atoms``
     - integer
     - 0
     - The program stops with an error if there are more atoms. 0: no limit.
   * - ``-d``, ``--max-displacement``
     - number
     - 10
     - Length of the longest lattice vector which is tried, in units of the shortest
       vector. Values less than 10 have no effect. Use a larger value after the error
       "no unit cell found".
   * - ``-s``, ``--script``
     - text
     - none
     - Text for the comment line of the output, for example a script for Jmol: ``-s "jmolscript: spacefill 50%"``.
       The end of a line is replaced by a blank.
   * - ``-o``, ``--output``
     - file
     - standard output
     - File for the list of atoms. The control output is then also written to
       :file:`<file>.inf`.
   * - ``--help``
     - none
     -
     - Print a help text and stop. ``-h`` as the last argument does the same.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

Without any argument the program reads the lattice from the standard input. The values of ``nl:`` and
``uc:`` in the input file have priority over ``--max-layers`` and ``--max-cells``.

The names of the options must be complete. An unknown option, or a value which is not a valid number, is an
error with the exit status 1. This includes ``-b``: none of the four types has a second constant b, use an input
file.

.. _latt_input:

Input file
----------

The program can read :file:`*.bul`, :file:`*.inp` and :file:`*.pmin` files of CLEED and
own files, usually :file:`*.latt`. The file must contain ``a1``, ``a2`` and ``a3``. Most :file:`*.inp` files have no
``a3`` and :file:`*.pmin` files have no lattice at all: add the lines. The keys must be at the start of the line, without a
blank before them, in small letters. All other lines are ignored without a message, except lines which start with ``q``.
If the values behind a key are missing or not numbers, the program stops with an error.

.. list-table::
   :header-rows: 1
   :widths: 14 30 14 42

   * - Key
     - Values
     - Default
     - Meaning
   * - ``a1:``, ``a2:``, ``a3:``
     - three numbers in Å
     - mandatory
     - Lattice vectors. All three numbers must be there.
   * - ``m1:``, ``m2:``
     - two numbers
     - unit matrix
     - Superstructure matrix. It is applied to ``a1`` and ``a2``.
   * - ``pb:``, ``po:``
     - name x y z, in Å
     - at least one
     - Position of an atom. Text behind z is ignored. The two keys have the same meaning
       here. More than 256 atoms are an error.
   * - ``nl:``
     - integer
     - 20
     - Number of layers, as ``--max-layers``.
   * - ``uc:``
     - integer
     - 5
     - Number of unit cells, as ``--max-cells``.
   * - ``il:``
     - number in Å
     - 30
     - Length of the image, greater than 0. Atoms outside are left out, for all values of ``uc``.
   * - ``q``
     - none
     -
     - End of the input. Each line which starts with this letter ends it.

All atoms of the file together are the content of one unit cell. The cell is repeated with
``b1``, ``b2`` (from ``a1``, ``a2``, ``m1``, ``m2``) and, for more than one layer, with ``a3``.
This is also true for the overlayer atoms ``po:``. So use ``nl: 1`` for an overlayer, and give
all atoms of the larger cell.

A complete example, a p(2×2) layer of oxygen on one layer of Ni(111)::

    # Ni(111) + p(2x2)-O
    a1: 2.489  0.000   0.000
    a2: 1.2445 2.1555  0.000
    a3: 0.000  0.000 -10.000
    m1: 2 0
    m2: 0 2
    pb: Ni 0.0000 0.0000 0.000
    pb: Ni 2.4890 0.0000 0.000
    pb: Ni 1.2445 2.1555 0.000
    pb: Ni 3.7335 2.1555 0.000
    po: O  1.2445 0.7185 1.200
    nl: 1
    uc: 1

Output
------

The first line of the file of ``-o`` is the number of atoms, the second line is a comment, and each
other line an atom: element, x, y, z in Å. This is the XYZ format, which has exactly one line of comment::

    10
    #jmolscript: spacefill 50% # (1;1;1)
    Ni   0.000   0.000   0.000
    ...

The comment contains the text of ``-s``, if there is one, and the Miller indices. The element is the name of the
atom up to the first character which is not a letter, for example ``Ni`` for ``Ni_BVH``, because other programs do not
know the names of the phase shift files. The full names are in the control output. Without ``-o`` the control output is
mixed with the atoms.

The control output contains the vectors of the unit cell of the surface: ``b1`` and ``b2`` are the shortest vectors
parallel to the surface, ``b1`` is parallel to x, and the angle between them is 90 degrees or more. A right angle may be
up to 0.057 degrees (0.001 radian) smaller, because the numbers in the files are rounded. The other programs of
CLEED use the same limit, see :ref:`file_format_conventions`.

.. note::

   Versions before January 2027 wrote the text of ``-s`` into an additional line, which other programs did not accept. They
   also used a limit in Å\ :sup:`2` for the angle. For large cells whose right angle was rounded, ``b2`` was then
   the vector with an angle of 135 degrees or similar.

.. _latt_examples:

Examples
--------

Three layers of Ni(111) with 2 × 2 cells. Atoms with negative x or y are left out, so there are 10 atoms::

    latt -t fcc -a 3.52 -n Ni -h 1 -k 1 -l 1 --max-layers 3 --max-cells 2 -o ni111.xyz

Co(0001)::

    latt -t hcp -a 2.507 -c 4.069 -n Co -o co0001.xyz

The bulk of an existing model::

    latt -i examples/models/nicu/Ni111_Cu.bul -o ni.xyz

More input files are in :file:`examples/latt`.
