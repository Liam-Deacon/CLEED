Chapter 6: Program description
==============================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 13-14), compared with the
   programs of December 2026. :ref:`cleed` describes the programs and their options.

In our LEED code fully dynamical scattering theory has been implemented along the lines
of the algorithms described by Pendry (layer doubling for multiple scattering between
successive layers of atoms [43]) and Van Hove/Tong (combined space method for layers
with more than one atom per unit cell [44]). The extensive use of dynamical memory
allocation - an intrinsic feature of the C programming language - allows the memory
requirements, even for large surface unit cells, to be kept small. It also allows a very
flexible input format which does not impose any restrictions on the number of bulk layers
and overlayers nor on the number of atoms therein (other than the physically available
memory). The input from the optimization program to the LEED program is simply a set of
atomic coordinates from which the program creates its own set of Bravais and/or
composite layers. For these layers scattering matrices are calculated and used to
evaluate the amplitudes for multiple scattering between the layers.

While the main emphasis in the first development stage of the code had been put on
reducing the time needed for the giant matrix inversion which is part of the combined
space method, in the second stage the symmetries among beams were exploited in order to
gain additional reductions in computing times. The scattering part of our implementation
follows the algorithms developed by Van Hove and Tong [44]. A completely new development
is the automated setup of the symmetry-reduced list of beams according to the symmetry
of the surface. The symmetry is given by one rotation axis (``sr:``) or by one, two, three, four or six mirror
planes (``sm:``), see :ref:`bul_symmetry`.

It does not include any linear approximations such as tensor LEED [55, 56] which are in
general incompatible with global search strategies such as simulated annealing or the
genetic algorithm, and can lead to errors even in down-hill oriented optimizations when
the search path enters regimes of the parameter space where the approximation is
inaccurate. The printed manual announced it as an option for locally confined searches in a
future version, but it has not been implemented.

The input information required from the user is kept as little as possible; the program
creates most of its parameters from the geometry input provided in the input files. The
distribution of atoms over different layers is performed by the program based on the atom
coordinates: atoms whose heights differ by less than 1.5 Å are put into one composite
layer, see :ref:`close_layers`. The list of beams (length of vectors in plane wave
representation) is created on the basis of the final energy, the minimum distance between the
layers and the accuracy ``ep:``.

There exist two versions of cleed. The program :code:`cleed` starts one of them, see
:ref:`cleed_mode`:

- The symmetrised version :code:`cleed_sym` makes use of mirror and rotational symmetries
  in the plane wave field and works thus with a reduced set of beams which can speed up
  the calculations significantly (up to a factor of 5 with respect to the non-symmetrised
  version). There are however some restrictions, the most important being that only the
  case of normal incidence and isotropic vibrations can be treated by the current version.
- The non-symmetrised version :code:`cleed_nsym` does not have this restriction. It is
  more flexible and can treat most cases of surface geometries.

Both versions need at least one bulk inter-layer distance greater than 0.79 Å.

Both program versions can use the same input files, whereby :code:`cleed_sym` needs some
additional information which is ignored by :code:`cleed_nsym`. In any case it is strongly
recommended to test the same input file with both programs in order to check the
consistency. The intensities of equivalent beams, relative to the incident beam, should be
identical down to about :math:`10^{-6}`. In the example of Table 8.1 in :doc:`ch08-input-files`
the largest relative difference between the two programs is 0.24 %, for a very weak beam. The difference
becomes smaller with more digits of the coordinates and a smaller ``ep:``.
