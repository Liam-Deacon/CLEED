.. _patt:

patt
====

:code:`patt` draws the LEED pattern of a surface with one or several superstructure domains.

.. warning::

   **The program does not compile at present.** The main program (:file:`src/patt/patt.c`)
   is unfinished after a change of the structure. The CMake option ``BUILD_PATT`` is
   ``OFF`` by default, and with ``-DBUILD_PATT=ON`` the build stops with errors. The options
   below are those of the source file :file:`patt_args.c`. They could not be tested.

.. _patt_syntax:

Syntax
------

::

    patt -i <input_file> [<input_file> ...] -o <output_file> [ OPTIONS... ]

.. _patt_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 32 24 44

   * - Option
     - Value
     - Meaning
   * - ``-i``, ``--input``
     - files
     - One to six input files, drawn in the same figure.
   * - ``-o``, ``--output``
     - file
     - Output file.
   * - ``-f``, ``--format``
     - ``ps``, ``png``, ``pdf``, ``svg``
     - Format of the output. Planned: the program does not read the value yet.
   * - ``-t``, ``--title``
     - text [x y]
     - Title and its position.
   * - ``-fn``, ``--footer``, ``--header``
     - text [x y]
     - Text at the bottom (or top) and its position.
   * - ``-e``, ``--energy``
     - text [x y]
     - Energy in eV which is written into the figure, and its position.
   * - ``-c``, ``--clip``
     - none
     - Draw no spots outside of the screen.
   * - ``-s``, ``--screen``
     - none
     - Draw the LEED screen.
   * - ``-g``, ``--gun``
     - [angle radius]
     - Draw the electron gun. The help text of the program has the reverse sequence.
   * - ``--vectors``
     - lists
     - Draw the basis vectors for the given files (substrate, then superstructure).
   * - ``-ni``
     - none
     - Write no indices.
   * - ``-gi``, ``--index-gs``
     - none
     - Write only the indices of the substrate spots.
   * - ``-si``, ``--index-ss``
     - none
     - Write only the indices of the superstructure spots.
   * - ``--index``
     - lists
     - Write the indices for the given files.
   * - ``-ns``
     - none
     - Use the same symbol for all domains.
   * - ``-rg``, ``-rs``
     - number
     - Radius of the substrate spots and of the superstructure spots.
   * - ``--no-fill``, ``--gs-fill``, ``--ss-fill``, ``--screen-fill``
     - none
     - Do not fill anything; fill the substrate spots, the superstructure spots, the
       screen.
   * - ``--overlap``
     - none
     - Draw the superstructure spots over the substrate spots.
   * - ``--rgb``, ``--greyscale``, ``--grayscale``, ``--black``
     - none
     - Colours of the domains.
   * - ``-h``, ``--help``
     - none
     - Print a help text.
   * - ``-V``, ``--version``
     - none
     - Print the version.

The names ``--no-index``, ``--no-symbols``, ``--radius``, ``--radius-gs``, ``--radius-ss`` and
``--legend`` are in the help text, but not in the parser.

.. _patt_input:

Input file
----------

The sequence of the lines is fixed. Lines with ``#`` are comments, text behind the values is
ignored.

1. ``c`` and a title. Several lines are possible.
2. ``a1``: two numbers x and y.
3. ``a2``: two numbers x and y. The unit of length is arbitrary, only the shape of the pattern
   depends on it.
4. Radius of the pattern, in units of the longest reciprocal lattice vector.
5. Number of domains.
6. For each domain one of

   - two lines with the superstructure matrix: ``m11 m12`` and ``m21 m22``,
   - ``R<angle>``: the last matrix, rotated by this angle in degrees,
   - ``Sx`` or ``Sy``: the last matrix, mirrored at the x or y axis.

Example (:file:`examples/patt`)::

    # 3 domains of (4 1 / 1 2) on fcc(111)
    c 3 domains of (4 1 / 1 2)
    1.0 -1.732       a1
    1.0  1.732       a2
    1.1              radius
    3                number of domains
      4   1
      1   2
    R120
    R120
