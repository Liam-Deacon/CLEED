.. _debye:

debye
=====

:code:`debye` calculates the vibrational displacement of an atom from the Debye temperature,
the mass and the temperature. The result is the number which belongs behind ``dr1`` in the
:ref:`input files <displacements>`.

.. _debye_syntax:

Syntax
------

::

    debye -D <Debye_temperature> -M <mass> -T <temperature> [ OPTIONS... ]

.. _debye_options:

Options
^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 20 22 18 40

   * - Option
     - Value
     - Default
     - Meaning
   * - ``-D``
     - number > 0, in K
     - is asked
     - Debye temperature.
   * - ``-M``
     - number > 0, in amu
     - is asked
     - Mass of the atom.
   * - ``--kg``
     - none
     - off
     - The mass is in kg.
   * - ``-T``
     - number ≥ 0, in K
     - 293
     - Temperature. The default is used if ``-D`` and ``-M`` are given, otherwise the
       value is asked.
   * - ``-o``
     - file
     - none
     - Also write the values and the result to a file.
   * - ``-v``, ``--verbose``
     - none
     - off
     - Print the values and the mean square displacement in m².
   * - ``-h``, ``--help``
     - none
     -
     - Print a help text and stop.

Missing values are asked on the standard input in the order mass, temperature, Debye
temperature. Values which are not possible are an error (exit status 1). Unknown options are
ignored.

Output
------

One number in Å, the radial root mean square displacement
:math:`\sqrt{\langle x^2 \rangle + \langle y^2 \rangle + \langle z^2 \rangle}`. It is
calculated with the Debye function, including the zero-point motion.

The token ``dmt`` in the input files does the same within the LEED program. It uses a formula
which approximates the Debye function, and its default temperature is 300 K instead of 293 K.
So the results differ slightly.

.. _debye_examples:

Examples
--------

Nickel at 300 K::

    debye -D 450 -M 58.7 -T 300

prints ``0.108130``. So these two lines describe nearly the same::

    pb: Ni_BVH 0.0 0.0 0.0 dr1 0.108
    pb: Ni_BVH 0.0 0.0 0.0 dmt 450 58.7 300
