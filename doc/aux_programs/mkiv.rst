.. _mkiv:

mkiv
====
:code:`mkiv` - extract LEED IV curves from experimental data

:code:`mkiv` is a program which extracts IV curves of all beams
(diffraction  spots) simultaneously from a series of LEED images
taken during the energy scan. The input is the series of images (TIFF), a mask, the
superstructure matrix, and the image positions and indices of
at least three spots at an arbitrary energy. Within the program the
spot positions at any given energy are then calculated from the
reciprocal lattice vectors and the position of the (0,0) beam
determined from the spot positions at the preceding energy.

.. _mkiv_background_information:

Background Information
----------------------
The real space surface unit mesh can be worked out from the geometry of
the LEED pattern, including any superstructure used by ordered
adsorbates. It is the spot intensities, however, that carry information
about the atomic positions in the unit cell. Therefore, for complete
LEED  analysis, intensity-energy (IV) curves are measured for each
diffraction beam.

The use of LEED as a structural tool requires  using  trial  and  error
geometries  for  the surface atoms, aided by a suitable search strategy
that optimises the agreement between theoretical  and  experimental  IV
curves, until a satisfactory fit between them is obtained. The process
is much like that used in X-ray crystallography,  however,  the  strong
multiple scattering present in LEED IV spectra is recognised as a
severe obstacle for direct methods.  To that effect, the agreement
between calculated and experimental data is quantified by a reliability
factor (R-factor), which is used to summarise the reliability of the
structural result in an absolute sense and to provide a basis for comparison
with other structural determinations of the same surface and
with results obtained for other surfaces.

It is important to note that there is no way to ensure that the correct
geometry has not been missed in the list of plausible geometries. Just
as with X-ray diffraction, one is never sure that the "best" structure
found cannot be improved upon by a completely different structure.

.. _mkiv_syntax:

Syntax
------
::

    mkiv -b <beam_current> [ OPTIONS... ]

At least one option is necessary. Without any argument the program prints an error.

The program asks for the indices and the positions of three or more spots in the reference
image, and then for the energy of this image:

1. the number of spots, or ``r`` to read the spots of the last run from the position file,
2. for each spot the two indices, then the horizontal and vertical position in pixels,
3. the energy of the reference image in eV.

The spots must not all be in one line, and three of them must have a distance of at least a
quarter of ``DISTANCE`` from each other. Otherwise the program stops with an error.

The answers can also come from a file: ``mkiv -b 5 < answers.txt``.

.. _mkiv_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 26 16 18 40

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-b``, ``--current``
     - number > 0
     - from ``SMOOTH``
     - Beam current. All intensities are divided by it. Without this option the value of
       ``SMOOTH`` is used if it is greater than 0, otherwise 100, with a warning.
   * - ``-i``, ``--input``
     - prefix
     - ``mkiv``
     - Read :file:`<prefix>.inp` and :file:`<prefix>.var`. The position file is
       :file:`<prefix>.pos`.
   * - ``-o``, ``--output``
     - file
     - :file:`mkiv.ivdat`
     - Name of the file for the IV curves. This is the full name, not a prefix.
   * - ``-p``, ``--param``
     - file
     - :file:`mkiv.param`
     - File for the list of the used parameters.
   * - ``-P``, ``--pos``
     - file
     - :file:`mkiv.pos`
     - The :ref:`position file <mkiv_position_file>`. This option is stronger than ``-i``.
   * - ``-m``, ``--mask``
     - file
     - none
     - Mask. This option is stronger than ``MASK_NAME`` in the input file.
   * - ``-M``, ``--make-mask``
     - none
     - off
     - Make a mask from ``H_CENTER``, ``V_CENTER``, ``ROUTER`` and ``RINNER``, use it, and
       write it to the file of ``-m`` or ``MASK_NAME``, otherwise to :file:`mask.byte`. An old
       mask is not read, its file is kept with another name.
   * - ``-B``, ``--beam``
     - prefix
     - ``beam``
     - Write the beam current to :file:`<prefix>.raw` and :file:`<prefix>.smo`.
   * - ``-s``, ``--save-images``
     - none
     - off
     - Write each image with the marked spots to :file:`<image name>.byte`, for example
       :file:`spot.100.byte`. Without this option all images are written to
       :file:`ima.byte`, and only the last one remains.
   * - ``-q``, ``--quiet``, ``--quick``
     - none
     - off
     - Print less. The spots are read from the position file without a question. The first line of
       the standard input is ignored, the energy of the reference image follows in the
       second line.
   * - ``-v``, ``--verbose``
     - none
     - off
     - Print more about each step.
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.
   * - ``-V``, ``--version``
     - none
     -
     - Print the version and stop.

Any other option is an error ("wrong argument"). The value is always a separate argument.

Wrong or incomplete input gives a message on the standard error output and the exit status 1.

.. _mkiv_files:

Files
-----

.. _mkiv_input_files:

Input files
^^^^^^^^^^^
:file:`mkiv.inp`
  The primary input file used for determination of the output. See
  :ref:`input file <mkiv_input_file>` section for more details.
:file:`mkiv.var`
  The variable input file used for fine tuning of the data extraction.
  See :ref:`variable file <mkiv_variable_file>` section for more details.
:file:`mkiv.pos`
  The position input file with a list of  the  spot  positions  in
  pixels from the reference image. See :ref:`position file <mkiv_position_file>`
  section for more details.
:file:`<mask_file>`
  A black and white image masking the areas that should be ignored
  in black. This file must be of the same dimensions (width :math:`\times`
  height) as the LEED image files (TIFF, 8 or 16 bit). Without a mask, a ring between
  ``RINNER`` and ``ROUTER`` is used.
:file:`<LEED_image_files>`
  The sequence of experimental images used for extracting the IV data.
  They must be grey TIFF images with 8 or 16 bit, all with the same size. Black may be zero or
  the highest value. Colour images are refused. The ending of the name is the energy in eV
  with at least as many digits as the ending of ``REF_NAME``, for example :file:`spot.090`
  and :file:`spot.100`. The program does not read an energy or a beam current from the image.

.. _mkiv_output_files:

Output files
^^^^^^^^^^^^
:file:`*.ivdat`
  The extracted I(V) output data. See :ref:`IV data file <mkiv_data_file>`
  section for more details.
:file:`*.param`
  The parameter file used as a log of the variables used for the data extraction.
:file:`beam.raw`, :file:`beam.smo`
  Energy, and the beam current which was used to normalise the intensities: the value of ``-b`` or
  ``SMOOTH``, or 100. The LEED images do not contain the current, so both files are the same.
:file:`ima.byte`
  The last image with the boundaries of the screen, the spots and the integration areas (TIFF).
  With ``-s`` one file :file:`<image name>.byte` for each image.
:file:`mkiv.pos`
  The spots which were typed in, for the next run.

Old files with I(V) data (also those of ``-o``), beam currents, spots, masks and the lists of parameters
are kept with the ending :file:`.bak_<date>_<time>`. Marked images are overwritten if this program has
written them. Another file with the same name is kept with this ending.

A file cannot have two purposes. The program stops with an error before it writes anything if an output
file has the name of an input file, of an image, of the mask or of another output file. An example is a
mask with the name :file:`ima.byte`.

.. _mkiv_input_file:

Input file (input)
^^^^^^^^^^^^^^^^^^
This file is the primary configuration file. Each line contains a name and its value, separated
by blanks. Text behind the value is ignored. Rules:

- Capital and small letters are the same. Only the first seven characters of a name are
  compared.
- Empty lines and lines which start with a punctuation mark (``#``, ``>``, ``*``, ...) are
  comments. Blanks in front of the mark are allowed. A line which starts with ``.`` ends the input.
- An unknown name, or a value which is not a number, stops the program with an error.

.. list-table::
   :header-rows: 1
   :widths: 18 20 12 50

   * - Name
     - Value
     - Default
     - Meaning
   * - ``REF_NAME``
     - file
     - mandatory
     - The name of the reference LEED image that is used to calculate the basis, for example
       :file:`spot.100`. The positions of the spots in this image are asked at the start or
       are read from the :ref:`position file <mkiv_position_file>`, its energy is asked at
       the start. The name without its ending also serves for the other LEED images: the
       ending is replaced by the number of the image. It must have an ending.
   * - ``MASK_NAME``
     - file
     - none
     - Part of the LEED image is covered by the electron gun and the support. This and the
       outer boundaries are excluded from the calculation by the mask, a TIFF image of the
       same size: the value 0 indicates covered areas, 255 the visible screen. The file might
       be produced by illuminating the LEED screen from the back and taking a picture like a
       regular LEED image. The mask can also be given with ``-m``. Without a mask the ring between
       ``RINNER`` and ``ROUTER`` is used. Then ``H_CENTER``, ``V_CENTER`` and ``ROUTER`` are
       mandatory.
   * - ``NSTART``
     - integer
     - 40
     - Number of the first LEED image. The number is also the energy in eV.
   * - ``NSTOP``
     - integer
     - 400
     - Number of the last LEED image. The program stops with an error if an image is
       missing.
   * - ``NSTEP``
     - integer
     - 1
     - Step from image to image. It may be negative when calculating from high to low energies. It is
       an error if it is 0 or has the wrong sign.
   * - ``H_CENTER``, ``V_CENTER``
     - number, pixels
     - 250, 250
     - Horizontal and vertical position of the centre of the LEED screen. It is rounded to a whole
       pixel.
   * - ``ROUTER``, ``RINNER``
     - number, pixels
     - 230, 0
     - Radius of the LEED screen and of the electron gun. Used if there is no mask, and to make a
       mask with ``-M``. With a mask they, and the centre, have no effect on the result.
   * - ``BACKGROUND``
     - 2 or 3
     - 2
     - 2: subtract the background. 3 or more: do not subtract it. 1 or less is an error.
   * - ``SMOOTH``
     - integer
     - -1
     - Beam current if there is no option ``-b``. Greater than 0: this value is used for all
       energies. 0 and -1: the value 100 is used, with a warning. (In former versions 0 stood for the
       current in the header of the image, and -1 for its average over ten images. TIFF images have no
       such header.)
   * - ``KP_LEN_10``
     - number, Å\ :sup:`-1`
     - 2.6771
     - The length of the reciprocal lattice vector (1,0), with the factor
       :math:`2\pi`.
   * - ``NDOM``
     - integer
     - 0
     - Number of superstructure domains, at most 20. The same number of lines with ``DOMAIN`` is
       necessary. If there are more, the last ones are ignored, with a warning.
   * - ``DOMAIN``
     - four numbers
     - none
     - Superstructure matrix in real space, ``m11 m12 m21 m22``. One line for each domain.
   * - ``NDESIRE``
     - integer
     - 0
     - Number of the spots in the output, at most 2048, followed by one line for each spot with its indices
       h and k. The letter ``r`` before the indices: the spot is used as a reference for the
       calculation of the basis. The letter ``i`` or ``e``: the spot is left out, its column
       contains -999. Text behind the indices is ignored. Between the spots, empty lines and lines
       with ``#`` are comments. It is an error if fewer or more spots than ``NDESIRE`` follow.

.. _mkiv_variable_file:

Variable file (input)
^^^^^^^^^^^^^^^^^^^^^
This file contains additional configuration parameters for fine tuning
the IV extraction process. It must exist, but it may be empty: then all values have their
default. The rules are the same as for the input file.

.. list-table:: Defaults
   :header-rows: 1
   :widths: 22 14 14 22 14 14

   * - Name
     - Default
     - Unit
     - Name
     - Default
     - Unit
   * - ``COS_MIN``
     - 0.6
     -
     - ``COS_MAX``
     - 0.9
     -
   * - ``VERH``
     - 1.5
     -
     - ``DISTANCE``
     - 120
     - pixels
   * - ``ACCI``
     - 0.9
     -
     - ``ACCB``
     - 0.7
     -
   * - ``UPDATE``
     - 10
     - images
     - ``STEP``
     - 2
     - pixels
   * - ``TRIP_MAX``
     - 599
     -
     - ``REF_MIN``
     - 10
     - spots
   * - ``SCALE_MIN``
     - 3
     - pixels
     - ``RANGE_MIN``
     - 3
     - pixels
   * - ``S2N_GOOD``
     - 0.9
     -
     - ``S2N_BAD``
     - 0.2
     -
   * - ``S2N_REF``
     - 1.2
     -
     - ``SEC_RANGE``
     - 3
     -
   * - ``REF_DEV``
     - 2.5
     - pixels
     - ``BAS_RAT``
     - 0.7
     -
   * - ``RANGE``
     - 0.045
     - (1,0) vector
     - ``RATIO``
     - 0.22
     -
   * - ``SCALE_A``
     - 0.055
     - (1,0) vector
     - ``SCALE_B``
     - 0.055
     - (1,0) vector
   * - ``ANGLE``
     - 0
     - degrees
     -
     -
     -

The meaning of the parameters is:

``COS_MIN``

``COS_MAX``
  Limits for the spots used for the recalculation of the basis: the cosine of the
  angle between the diffracted beam and the surface normal. Diffraction spots close to the
  boundaries may be excluded this way.

``VERH``
  The ratio of the axes of the underground-area to the integration-area.
  ``VERH`` = 1.4 indicates disks or elliptical areas with almost the same
  area of underground and signal. It must be greater than 1.

``ACCI``

``ACCB``
  The part of the integration area (``ACCI``) and of the background area (``ACCB``) which must be
  on the visible screen of the mask, so that the intensity is stored. Each area has its own limit,
  and both conditions must be true. Otherwise the intensity is -999. A value less than 1.0
  allows an overlap of the areas with the edge of the screen or with a hole of the mask, also if the
  hole is in the centre of the spot.

``DISTANCE``
  Minimum distance between two  spots  that  are  used  for  basis
  recalculation. Bigger values lead to more exact basis, too big
  values may cause too few reference spots thus preventing  sensible
  basis recalculation. The value must be scaled with the size
  of the LEED-images, like ``SCALE_MIN``, ``RANGE_MIN``,
  ``ROUTER``, ``RINNER`` and spot positions are given
  according to the resolution of the images.

``UPDATE``
  The output files are flushed only every UPDATE image (senseless
  if output is buffered).

``STEP``
  The routine :code:`fimax4` normally carries out the matrix-weighted
  summation for every pixel within range. This time-consuming habit
  isn't  always  sensible, therefore a step-size may be used. STEP
  has no effect on the second run for the spots with bad signal-to-noise
  ratios.

``TRIP_MAX``
  Gives the maximum of triples for basis recalculation. If there are more, the others are not used.

``SCALE_MIN``
  This is a minimum value for the energy-dependent integration
  area (in pixels). Prevents the area from becoming too small with
  high energies. If applied, different k-space is integrated  with
  different energies.

``RANGE_MIN``
  Same as ``SCALE_MIN``, but for search area. Value should be in pixels.

``S2N_REF``
  A minimum threshold for the reference reflections (spots) used
  for basis recalculation.

``S2N_GOOD``
  Spots with lower signal-to-noise ratio are treated in the second
  run with smaller range. Exception: a spot which was found nearer to its calculated position than
  ``RANGE`` / ``SEC_RANGE`` keeps the result of the first run, whatever its ratio is. See
  :ref:`mkiv_intensity` for the definition of the ratio.

``S2N_BAD``
  Spots with a lower ratio in the second run are called 'bad' in the output on the screen. This has no
  other consequences.

``REF_MIN``
  A minimum number of reference spots to be taken into account. If
  less reference spots are found, all spots with a signal-to-noise
  ratio greater than ``S2N_REF`` are taken instead. Reference spots
  are indicated by a 'r' preceding the indices in file :file:`mkiv.inp`.

``REF_DEV``
  If the origin or a basis vector changes by more than this value from one image to the next,
  the image is evaluated again (at most ten times).

``BAS_RAT``
  The new basis is ``BAS_RAT`` times the basis from the found spots plus (1 - ``BAS_RAT``) times
  the old basis.

``SEC_RANGE``
  Tells  the ratio between the axes of search-area of first run to
  second run. spots with bad S2N are therefore searched within an
  area determined by ``RANGE`` / ``SEC_RANGE``.

``RANGE``
  Indicates  the size of the searching area in units of the length
  of the (1,0) basis-vector. The basis-vectors in the image become shorter with
  increasing energy, with one over the square root of the energy, and so does the searching area.

``SCALE_A``

``SCALE_B``
  Determines the size of the integration area in units of the
  length of the (1,0) basis-vector. The integration area therefore
  scales like the basis-vectors with the square root of the energy.

``ANGLE``
  Indicates the angle between elliptical integration area axis and
  horizontal.

``RATIO``
  This  is  the ratio of LEED-screen radius to the distance of the
  camera to the LEED-screen and is used within a geometrical correction
  formula. The finite  distance  of  the camera and the
  spherical LEED-screen lead to this distortion. The formula is
  used when calculating the spot positions and in reverse when
  recalculating the basis with the found spot positions at the end
  of each energy loop.

The search area and the background area must not be larger than the image. Otherwise the program stops
with an error.

.. _mkiv_intensity:

Position and intensity of a spot
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
1. The position is calculated from the basis. A spot whose integration area is not on the visible screen
   gets the value -999, see ``ACCI`` and ``ACCB``.
2. The brightest place in the search area is found with a weighted sum of 7 x 7 pixels. Covered
   pixels are left out. At least half of the weight must be visible.
3. The centre of mass of a square around this place is the position of the spot. It is not a whole
   number of pixels. A pixel is left out if it, or the pixel opposite to it, is covered. The background is a part of the
   centre of mass. Therefore a high background moves the position towards the brightest pixel, and
   a sloping one moves it to the brighter side.
4. The integration area is the ellipse with the half axes ``SCALE_A`` and ``SCALE_B`` around the
   position. The background area is the ring between it and the ellipse which is ``VERH`` times
   larger. A pixel belongs to the area in which its centre is.

The intensity is

.. math::

   I = \frac{1}{i_0} \left( \sum_{\mathrm{spot}} p - n_{\mathrm{spot}} \,
   \overline{p}_{\mathrm{ring}} \right)

:math:`p` are the values of the visible pixels, all with the same weight.
:math:`n_{\mathrm{spot}}` is the number of the visible pixels in the integration area,
:math:`\overline{p}_{\mathrm{ring}}` the mean value of the visible pixels in the ring, and
:math:`i_0` the beam current. With ``BACKGROUND`` 3 the second term is left out.

- Nothing is added for covered pixels. A spot which is partly covered is therefore too weak.
- The ring gives the correct background if it is flat or has a constant slope. A curved background, or a slope and
  a ring which is covered on one side, give a systematic error.
- The intensity is negative if the ring is brighter than the spot.

Without ``-q`` the program prints one line for each spot in each run, for example::

   ( 1.00, 0.00)  299|199  i:126.789  su: 0.656  sn: 9.65  n: 284  snn:162.6  d: 0.8

The indices and the position (horizontal and vertical) are at the beginning. Then follow:

- ``i``: the intensity.
- ``su``: signal to background, the net sum divided by the background in the integration area.
- ``sn``: signal to noise. This is the difference of the mean values of spot and ring, divided by the standard
  deviation of the pixels in the ring. ``S2N_GOOD``, ``S2N_BAD`` and ``S2N_REF`` are compared
  with this ratio. If all pixels of the ring have the same value, it is 1000 for a spot and 0 if
  there is none.
- ``n``: number of the pixels in the ring.
- ``snn``: ``sn`` times the square root of ``n``. This is the difference in units of the error of the mean
  background.
- ``d``: distance of the found position from the calculated one in pixels.

A brighter neighbour in the search area is taken instead of the spot. The program does not notice this.
A large value of ``d``, or the same position for two spots, is a sign of it. The marked images show it
too. Use a smaller value of ``RANGE`` or ``RANGE_MIN`` then.

.. _mkiv_position_file:

Position file (input)
^^^^^^^^^^^^^^^^^^^^^
The positions of the reference spots in the reference image, which are used to calculate the
reciprocal lattice. The program writes this file when the spots are typed in, and reads it if the
answer is ``r`` or with ``-q``. The name is :file:`mkiv.pos` in the current directory, or that of
``-P`` or ``-i``. The format is:

- first line: number of spots, at least 3 (at most 100),
- then two lines for each spot: the indices h and k, and the horizontal and vertical position in
  pixels.

.. _mkiv_data_file:

IV data file (output)
^^^^^^^^^^^^^^^^^^^^^
This is a matrix of the energy (first column, in eV) and the intensity of each spot
stated in the list of Miller indices within the :file:`*.inp` file.
The first two rows provide h and k for that column, respectively. The third row contains only the
word ``nenergy``. Then follows one row for each image. Spots which could not be
measured have the value -999. One curve for :ref:`crfac` is made from the first column and
one of the others, for example with
``awk 'NR>3 && $2>-900 {print $1,$2}' mkiv.ivdat > spot1.dat``.

.. _mkiv_input_examples:

Input examples
^^^^^^^^^^^^^^
The names of files are relative to the current directory, or full paths. ``~`` is not replaced by the home directory.

- :file:`mkiv.inp`::

    # Contains necessary input data for evaluation of LEED images
    # Take care that the data is consistent;
    # e.g. number of desired spots and indices you specify.
    REF_NAME    Pt531_clean.100     > name of the reference image
    MASK_NAME   mask.tif      > name of mask image (visible screen)
    NSTART      50      > number of first LEED image (in eV)
    NSTOP       205     > number of last LEED image (in eV)
    NSTEP       1       > step size for LEED images (in eV)
    H_CENTER    360     > horizontal centre of LEED screen
    V_CENTER    285     > vertical centre of LEED screen
    ROUTER      225     > radius of screen in pixels
    RINNER      40      > electron gun shade radius
    BACKGROUND  2       > background subtraction YES|NO = 2|3
    SMOOTH     -1       > beam current if greater than 0
    KP_LEN_10   1.3000  > k_parallel(1,0) for Pt{531}
    NDOM        1       > number of domains
    DOMAIN      1 0 0 1 > overlayer matrix
    NDESIRE     13      > desired number of spots to process
    r -1.00  0.00    (d_par: 0.70     k_r: -0.54, -0.45,  0.00)
    r -1.00  1.00    (d_par: 0.70     k_r: -0.54,  0.45,  0.00)
    r  1.00 -1.00    (d_par: 0.70     k_r:  0.54, -0.45,  0.00)
    r  1.00  0.00    (d_par: 0.70     k_r:  0.54,  0.45,  0.00)
    r  0.00 -1.00    (d_par: 0.91     k_r:  0.00, -0.91,  0.00)
    r  0.00  1.00    (d_par: 0.91     k_r:  0.00,  0.91,  0.00)
    r -1.00 -1.00    (d_par: 1.46     k_r: -0.54, -1.36,  0.00)
    -2.00  1.00    (d_par: 1.07     k_r: -1.07,  0.00,  0.00)
     2.00 -1.00    (d_par: 1.07     k_r:  1.07, -0.00,  0.00)
    -2.00  0.00    (d_par: 1.40     k_r: -1.07, -0.91,  0.00)
     2.00  0.00    (d_par: 1.40     k_r:  1.07,  0.91,  0.00)
    -2.00  2.00    (d_par: 1.40     k_r: -1.07,  0.91,  0.00)
     2.00 -2.00    (d_par: 1.40     k_r:  1.07, -0.91,  0.00)

- :file:`mkiv.var`::

    # This file contains some additional input data for mkiv
    COS_MIN     0.60    > min cosine for basis-recalibration
    COS_MAX     0.90    > max cosine for basis-recalibration
    VERH        1.4     > ratio bg-ellipse/int-ellipse axis
    ACCI        0.95    > min ratio int-ellipse/whole ellipse
    ACCB        0.7     > min ratio bg-ellipse/whole ellipse
    DISTANCE    60      > min distance for spots in recalibration
    UPDATE      10      > files are flushed every UPDATE'th time
    STEP        3       > step-size for fimax
    TRIP_MAX    999     > max number of triples for recalibration
    SCALE_MIN   10.0    > min value for scale
    RANGE_MIN   10.0    > min value for range
    S2N_REF     1.2     > min s/n ratio for reference spots
    S2N_GOOD    0.5     > spots with better s/n are kept
    S2N_BAD     0.10    > spots with worse s/n are 'bad'
    REF_MIN     10      > min no. predef reference spots for recalib
    REF_DEV     3.0     > if new_base - base > ref_dev -> same frame
    BAS_RAT     0.6     > base = bas_rat*newbase + (1-bas_rat)*base
    SEC_RANGE   3.0     > range(2nd loop) = range(1st) / SEC_RANGE
    RANGE       0.200   > search area size in (1,0) basis units
    SCALE_A     0.150   > determines size of int. area in units of
    SCALE_B     0.150   > (1,0) basis vector & scales with sqrt(eV)
    ANGLE       0.0     > angle between int. area axis & horiz.
    RATIO       0.10    > LEED screen radius : camera distance

- :file:`mkiv.pos`::

    3
    2.0 0.0
    220.0 120.0
    -1.0 2.0
    160.0 320.0
    -1.0 -1.0
    470.0 340.0

  The first line is the number of spots, at least 3. Then follow the indices h and k of each spot and its position
  x and y in pixels. No other text is allowed in this file.

.. _mkiv_notes:

Notes
-----
Both :file:`*.inp` and :file:`*.var` input files contain the parameters
in arbitrary sequence. The values are preceded by the parameter names that
are mentioned above. If a parameter occurs more than one time, the last value
is taken. If it doesn't occur at all and a sensible value can be preset,
the program takes such values. Be careful with that option because
the program will not mention if you forget a value and it is preset by
its own value. The used parameter values are in :file:`mkiv.param`.

Changes of the results: in former versions the area of the background was not the whole ring
between the integration area and ``VERH`` times this area, but only four parts of it at the
corners of a square. If the background is not even, the intensities and the signal to noise
ratios are different now. The tails of a spot also reach into the background area, more in the corners
which were used than in the others. In a comparison with 13000 calculated spots the former intensities were
2.5 % too low on average and up to 19 % too low for single spots. Spots which are only some pixels away from the left or right edge of the
image also took pixels from the other edge.

The integration area is now around the position which was found, not around the next whole pixel to the
left of and above it. In a comparison with 13000 calculated spots (half axes from 3 to 8 pixels) the mean error of
the intensities was 2.6 % instead of 4.9 %, and the largest one 26 % instead of 50 %. Covered pixels
have no influence on the position any more. ``-q`` does not change the results: before, other
spots could be used for the new basis.

.. _mkiv_references:

References
^^^^^^^^^^
* S.Y.Tong, *Surface Science* **299/300** (1994) 358-374
* S.Y.Tong, H. Huang and X.Q.Guo, *Phys. Rev. Lett* **69** (1992) 3654
* M.A. Van Hove, W.H. Weinberg, C.M. Chan, *Low-Energy Electron Diffraction*,
  Springer Series in Surface Sciences 6, Springer Verlang 1986
* G.Held, S. Uremovic, C. Stellwag, D. Menzel, *Rev. Sci. Instrum.* **67**
  (1996) 378

.. _mkiv_caveats:

Caveats
-------
Until recently, :code:`mkiv` relied on an internal conversion to/from the archaic
xvimage (VIFF) format for the image matrix data. VIFF is a proprietary format and
is incompatible with the :ref:`open source <license>` philosophy of CLEED and
therefore efforts have been made to use the TIFF format instead (which currently
only supports 8 or 16 bit images) but undoubtedly there will be a number of bugs to address. As such, you can help
the development of :code:`mkiv` by
`reporting them <mailto:liam.deacon@diamond.ac.uk?Subject=mkiv%20bug>`_.

In light of the cumbersome nature of the command line version, work is currently
in progress to develop a modern GUI version using Python and Qt to allow easier use
and flexibility.
