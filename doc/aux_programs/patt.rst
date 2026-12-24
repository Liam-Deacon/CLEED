.. _patt:

patt
====

:code:`patt` draws the LEED pattern of a surface with one or several superstructure domains. It reads
the lattice vectors of the surface and the superstructure matrices from a small text file. It writes a
PostScript or SVG file with the spots and their indices.

.. figure:: ../_static/figures/patt_r7.svg
   :width: 70%
   :alt: LEED pattern with large black spots of the substrate and small red and blue spots of two domains.

   Two domains of a (√7 × √7)R19° structure on a (111) surface, drawn with
   ``patt -i r7.patt -o r7.svg --vectors 0 0 -fn ""``. The input file is :ref:`below <patt_input>`.

.. _patt_syntax:

Syntax
------

::

    patt -i <input_file> [<input_file> ...] -o <output_file> [ OPTIONS... ]

For example::

    patt -i examples/patt/fcc111.r3.patt -o r3.ps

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
     - One to six input files, drawn in the same figure. The option can be repeated. Without this option
       the program reads the standard input.
   * - ``-o``, ``--output``
     - file
     - Output file. Without this option the figure goes to the standard output. The output file cannot
       be one of the input files. Its name cannot begin with ``-``.
   * - ``-f``, ``--format``
     - ``ps``, ``eps``, ``svg``
     - Format of the output. ``ps`` and ``eps`` are the same. Default: ``svg`` if the name of the output
       file ends with ``.svg``, otherwise ``ps``. Endings of other picture formats, for example ``.png``,
       are refused.
   * - ``-t``, ``--title``
     - text [x y [size]]
     - Title, additional to the titles of the input files. Default position: -200 350, size 26. It is
       higher if the input files have more than four titles together.
   * - ``--header``
     - text [x y [size]]
     - Small text at the top. Default position: -200 400, size 10. It is also higher if there are many
       titles.
   * - ``-fn``, ``--footer``
     - text [x y [size]]
     - Text at the bottom. Default: name and version of the program at -200 -250, size 10.
       ``-fn ""`` removes it.
   * - ``-e``, ``--energy``
     - text [x y [size]]
     - Energy which is written into the figure. ``eV`` is added to a number. The value does not change
       the pattern. Default position: 141 -170, size 20.
   * - ``-c``, ``--clip``
     - none
     - Cut off the spots and indices at the edge of the screen. Vectors, electron gun and texts are not
       cut off.
   * - ``-s``, ``--screen``
     - none
     - Draw the LEED screen.
   * - ``-g``, ``--gun``
     - [angle [radius]]
     - Draw the electron gun and its holder. The angle of the holder is in degrees, counterclockwise from
       the x axis. Default: 297 and 30.
   * - ``--vectors``
     - [files [domains ...]]
     - Draw the reciprocal lattice vectors. The first list has the files whose substrate vectors are
       drawn. Each further list has the domains of one file: the second list belongs to file 0, the third
       to file 1. Default: the substrate vectors of file 0.
   * - ``-ni``, ``--no-index``
     - none
     - Write no indices.
   * - ``-gi``, ``--index-gs``
     - none
     - Write only the indices of the substrate spots.
   * - ``-si``, ``--index-ss``
     - none
     - Write only the indices of the superstructure spots.
   * - ``--index``
     - files [files]
     - Write the indices of the substrate spots for the files of the first list, and those of the
       superstructure spots for the files of the second list. Of the options for indices only the last
       one is used.
   * - ``-rg``, ``--radius-gs``
     - number
     - Radius of the substrate spots. Default: 10 divided by the radius in the input file. The size of
       the indices is two times this value.
   * - ``-rs``, ``--radius-ss``
     - number
     - The same for the superstructure spots. Default: 5 divided by the radius in the input file.
   * - ``-ns``, ``--no-symbols``
     - none
     - Draw circles for all domains. If several domains have a spot at the same place, the circles of the
       later domains are smaller, so that all of them can be seen. Only spots of multiple scattering can
       still cover each other.
   * - ``--rgb``
     - none
     - Colours. This is the default.
   * - ``--greyscale``, ``--grayscale``
     - none
     - Shades of grey.
   * - ``--black``
     - none
     - Everything is black.
   * - ``--no-fill``
     - none
     - Do not fill the spots and the screen.
   * - ``--gs-fill``, ``--ss-fill``, ``--screen-fill``
     - none
     - Together with ``--no-fill``: fill the substrate spots, the superstructure spots, the screen.
   * - ``--overlap``
     - none
     - Draw the superstructure spots over the substrate spots.
   * - ``-h``, ``--help``
     - none
     - Print a help text.
   * - ``-V``, ``--version``
     - none
     - Print the version.

Positions, sizes and radii are in points (1/72 inch). Positions begin at the centre of the pattern, y
points up. The circle with the radius of the input file has 200 points in the figure.

Files and domains have numbers which begin with 0. A list has numbers and ranges with commas and without
spaces: ``0,2``, ``1-3``, or ``'1*'`` (with quotes for the shell) for all from number 1.

A wrong option or a wrong input file gives a message on the standard error output and the exit status 1.

.. _patt_input:

Input file
----------

The sequence of the lines is fixed. Text behind the values is ignored, but the program gives a warning if it
begins with another number, for example for ``1 5`` instead of ``1.5``. Empty lines and lines with ``#`` at the
beginning are comments.

1. ``c`` and a title. Several lines are possible, or none.
2. ``a1``: two numbers x and y.
3. ``a2``: two numbers x and y. The unit of length is arbitrary, only the shape of the pattern
   depends on it. The two vectors can be right-handed or left-handed.
4. Radius of the pattern, in units of the longest reciprocal lattice vector of the substrate, at least
   0.01. Spots inside of this circle are drawn, and those which are up to 0.1 % of the radius outside of it.
   Therefore a spot on the circle is not lost if ``1.732`` stands for √3.
5. Number of domains. 0 gives the pattern of the clean surface.
6. For each domain one of

   - two lines with the superstructure matrix: ``m11 m12`` and ``m21 m22``,
   - ``R<angle>``: the domain before, rotated by this angle in degrees, for example ``R120``,
   - ``Sx`` or ``Sy``: the domain before, mirrored at the x or y axis.

The first domain needs a matrix. Lines after the last domain are not used, and the program gives a warning
for them. A pattern cannot have more than 200000 spots.

Example, two domains of a (√7 × √7) structure on fcc(111)::

    # comment
    c 2 domains of (3 2 / -2 1)
    1.0 -1.732       a1
    1.0  1.732       a2
    1.2              radius
    2                number of domains
      3   2
     -2   1
    Sy

The folder :file:`examples/patt` has about 100 files.

.. _patt_spots:

Spots and indices
-----------------

The superstructure matrix gives the lattice vectors of the superstructure from those of the substrate:

.. math::

   \mathbf{b}_1 = m_{11} \mathbf{a}_1 + m_{12} \mathbf{a}_2 \qquad
   \mathbf{b}_2 = m_{21} \mathbf{a}_1 + m_{22} \mathbf{a}_2

- **Substrate spots** are large. Their indices are whole numbers h,k.
- **Commensurate superstructure**: all four numbers of the matrix are whole numbers (within 0.01). They are
  rounded then, and the rounded matrix is used for the spots, the indices and the vectors. The indices are
  fractions. They always belong to the vectors :math:`\mathbf{a}_1^*` and :math:`\mathbf{a}_2^*` of the
  substrate, also for rotated and mirrored domains.
- **Incommensurate superstructure**: any other matrix. The indices are decimal numbers. The program also
  draws the spots of multiple scattering: each substrate beam in the figure is scattered again by the
  superstructure. These spots are the sums of the substrate beam and any reciprocal lattice vector of the
  superstructure, if the sum is in the circle. They have no indices.

For a rotated or mirrored domain the program calculates the new matrix and looks at its numbers. There is a
warning if the domain before is commensurate and the new one is not. This is correct if the substrate does not
have this symmetry. Otherwise the vectors ``a1`` and ``a2`` need more digits, for example ``1.732`` instead of
``1.7``, and ``1.73205`` for a large matrix.

A superstructure spot at the position of a substrate spot has no indices of its own. An index which several
domains share is written once, in the colour of the first of them. With several input files the index 0,0 is
written once. Spots of several input files at the same place cover each other, those of the last file are in
front.

With one input file, each domain has its own colour. With several files, each file has its own colour. The
first six domains have different symbols, then the symbols are repeated.

.. _patt_texts:

Special characters
------------------

Titles and the other texts can be in UTF-8 or Latin-1. There are names for some characters, for example
``${SQRT}3`` or ``90${DEGREES}``:

``SQRT`` √, ``DEGREES`` °, ``MUL`` ×, ``PLUSMINUS`` ±, ``PROPORTIONAL`` ∝, ``NOTEQ`` ≠, ``APPROXEQ`` ≈,
``ALPHA`` α, ``BETA`` β, ``GAMMA`` γ, ``ALT-GAMMA`` Γ, ``DELTA`` Δ, ``ALT-DELTA`` δ, ``THETA`` θ,
``ALT-THETA`` ϑ, ``PHI`` φ, ``ALT-PHI`` ϕ, ``LAMBDA`` λ, ``KAPPA`` κ, ``OMEGA`` Ω, ``ALT-OMEGA`` ω,
``MU`` μ, ``NU`` ν, ``PI`` π, ``PSI`` Ψ, ``ALT-PSI`` ψ.

In a shell, ``$`` needs single quotes: ``-t '(${SQRT}3 x ${SQRT}3)R30${DEGREES}'``.

.. _patt_formats:

PDF and PNG
-----------

:code:`patt` does not write these formats. Ghostscript converts the PostScript file::

    ps2pdf -dEPSCrop pattern.ps pattern.pdf
    gs -q -dSAFER -dEPSCrop -r300 -sDEVICE=png16m -o pattern.png pattern.ps

The PostScript file is an EPS file with one page and can be put into LaTeX documents.

Differences to version 1.4
--------------------------

The program draws the same spots as version 1.4, apart from the tolerance and the edge of the circle (see below).
These things are different:

- Version 1.4 printed the reciprocal vectors, the matrices and their determinants on the standard output. Now
  the matrix of each domain is a comment in the figure file, with the word commensurate or incommensurate.
- Without input files, version 1.4 asked for each value. Now the input file is read from the standard input
  without questions.
- With ``-e``, version 1.4 calculated the radius of the pattern from the energy. The formula had wrong units.
  Now the energy is only a text, and the radius always comes from the input file.
- Version 1.4 took a number of the matrix for a whole number if it was up to 0.1 smaller or 0.05 larger. The
  limit is 0.01 now.
- Spots on the edge of the circle are drawn, also if they are up to 0.1 % outside. Version 1.4 also lost some
  spots near the edge if the reciprocal vectors of a domain had a very small or a very large angle.
- For left-handed vectors ``a1`` and ``a2`` the indices had the wrong sign.
