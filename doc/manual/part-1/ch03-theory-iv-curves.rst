Chapter 3: Theory: Calculating I-V curves
=========================================

.. note::
   The printed manual contains only the title of this chapter. The text was written later. It
   follows Pendry [4]_ and Van Hove and Tong [5]_, and was compared with the source code.

For a numerical example from the gun to one spot, see :ref:`how_it_works`.

3.1 Introduction to Multiple Scattering Theory
----------------------------------------------

The calculation of LEED I-V curves requires a full dynamical scattering theory that
accounts for the strong interaction between low-energy electrons and the crystal
potential. Unlike X-ray diffraction, where kinematic (single-scattering) theory is
often adequate, LEED analysis must include multiple scattering effects due to the
large electron-atom scattering cross-sections at low energies.

The theoretical framework implemented in CLEED follows the approach developed by
Pendry [4]_ using layer-by-layer scattering combined with Van Hove and Tong's
combined space method [5]_ for treating layers with multiple atoms per unit cell.

3.2 The Scattering Problem
--------------------------

The electron wavefunction inside the crystal satisfies the Schrödinger equation:

.. math::

   \left[-\frac{\hbar^2}{2m}\nabla^2 + V(\vec{r})\right]\psi(\vec{r}) = E\psi(\vec{r})
   \tag{3.1}

where :math:`V(\vec{r})` is the crystal potential. For LEED calculations, the potential
is typically approximated using the muffin-tin model, where:

- Inside non-overlapping spheres around each atom, the potential is spherically symmetric
- Between the spheres (the interstitial region), the potential is constant

The optical potential includes both real and imaginary parts:

.. math::

   V = V_r - iV_i
   \tag{3.2}

where:

- :math:`V_r` (real part) accounts for the inner potential, typically -5 to -15 eV
- :math:`V_i > 0` (imaginary part) accounts for inelastic scattering losses, typically 3-5 eV

These are the values of the keywords ``vr:`` (negative) and ``vi:`` (positive), see
:ref:`bul_potential`. For electrons with the energy :math:`E` in the vacuum, CLEED calculates
with the complex energy :math:`E - V_r + iV_i` inside the crystal. Its positive imaginary part
damps the waves on their way through the crystal. With the keyword ``ve:``, :math:`V_i` also depends on the energy.
:math:`V_r` becomes weaker for faster electrons, see :ref:`bul_potential_energy`.

3.3 Atomic Scattering: Phase Shifts
-----------------------------------

Within the muffin-tin sphere around each atom, scattering is characterized by
energy-dependent phase shifts :math:`\delta_l(E)` for each angular momentum channel
:math:`l`. The atomic t-matrix elements are:

.. math::

   t_l = -\frac{e^{i\delta_l}\sin\delta_l}{\kappa}
   \tag{3.3}

where :math:`\kappa = \sqrt{2m(E - V_r + iV_i)}/\hbar` is the electron wave vector magnitude
inside the crystal. The matrices of the program contain :math:`-\kappa t_l =
e^{i\delta_l}\sin\delta_l`, see equation (10.6) in :doc:`../part-2/ch10-leed-specific-functions`. These are the
values for an atom which does not move. Section 3.6 describes the effect of vibrations.

The phase shifts encode all information about the atomic scattering potential and
are pre-calculated using self-consistent atomic potential programs, for example with
:ref:`phsh`. CLEED reads these from ``.phs`` files (see :ref:`phase_shift_file`).

3.4 Layer Scattering Matrices
-----------------------------

For one site per cell, the dimensionless atomic matrix :math:`\tau=-\kappa t` and the
return field :math:`G` give the layer response :math:`X` in spherical waves
:cite:p:`ch3-McRae1966`. For a site at the origin the lattice sum is

.. _ch3-lattice:

.. math::
   :nowrap:

   \begin{equation*}
   \begin{aligned}
   L_{lm} &= 4\pi(-1)^m Y_{lm}(\pi/2,0)\sum_{\mathbf R\ne0}
         h_l^{(1)}(\kappa |\mathbf R|)\,
         e^{i(\mathbf k_\parallel\cdot\mathbf R-m\phi_{\mathbf R})},\\
   (1-\tau G)X &= \tau .
   \end{aligned}
   \tag{3.3a}
   \end{equation*}

Here :math:`\mathbf R` is a translation within the layer, :math:`\phi_{\mathbf R}` its
azimuth and :math:`\mathbf k_\parallel` the incident parallel wave vector.
:math:`h_l^{(1)}` is the outgoing spherical Hankel function. The first argument
of the spherical harmonic here is the polar angle. The routine takes its cosine.
For the construction of :math:`G` from :math:`L` see
:doc:`../part-2/ch10-leed-specific-functions`. For several sites, the combined-space
method couples these responses before converting back to plane waves :cite:p:`ch3-Tong1977`.

For a layer of atoms, the scattering is described by reflection and transmission
matrices :math:`R` and :math:`T` that relate incoming and outgoing plane wave amplitudes.
For a wave incident from above (+) or below (-):

.. math::
   :nowrap:

   \begin{equation*}
   \begin{pmatrix} A^+_{out} \\ A^-_{out} \end{pmatrix} =
   \begin{pmatrix} R^{++} & T^{+-} \\ T^{-+} & R^{--} \end{pmatrix}
   \begin{pmatrix} A^+_{in} \\ A^-_{in} \end{pmatrix}
   \tag{3.4}
   \end{equation*}

In this chapter the signs are the two sides of the layer. In the names of the source code they
are the directions of the waves (p: out of the crystal, m: into the crystal), first the outgoing
and then the incoming wave. So ``Rpm`` is :math:`R^{++}`, ``Rmp`` is :math:`R^{--}`, ``Tmm`` is
:math:`T^{-+}` and ``Tpp`` is :math:`T^{+-}`.

3.5 Layer Doubling Algorithm
----------------------------

The layer doubling algorithm efficiently combines the scattering matrices of
successive layers to build up the semi-infinite crystal. Each step combines two stacks.

Let :math:`(\mathbf s,d)` point from layer 2 to layer 1 above it, with :math:`d>0`.
The diagonal propagators for beam :math:`g` are :math:`P^+` going up and :math:`P^-`
going down. Both use :math:`q_g=\sqrt{\kappa^2-|\mathbf k_{\parallel,g}|^2}`
with positive imaginary part. Including the gap, the reflection from above is
:cite:p:`ch3-Adams1983`

.. _ch3-propagator:

.. math::
   :nowrap:

   \begin{equation*}
   \begin{aligned}
   P_g^\pm &= \exp[i(q_gd\pm\mathbf k_{\parallel,g}\cdot\mathbf s)],\\
   U &= P^+R_2^{++}P^-,\\
   R_{12}^{++} &= R_1^{++}+T_1^{+-}U(1-R_1^{--}U)^{-1}T_1^{-+}.
   \end{aligned}
   \tag{3.5}
   \end{equation*}

Here the superscripts on :math:`R,T` name sides as in (3.4).
The factor :math:`R_1^{--}` reflects from the underside of layer 1.
For a worked example see :ref:`how-stack`.

The geometric series for the inverse accounts for all multiple scattering between layers.
The algorithm is :math:`O(\log N)` in the number of layers, making it highly
efficient for deep bulk penetration. For the bulk, the program doubles the number of layers until the
mean modulus of the elements of the transmission matrix is not larger than :math:`10^{-4}`. Only before the first
doubling it takes the sum of the moduli instead of the mean. The layers of the overlayer are then added one by one.

Layer doubling needs plane waves between the layers. It is inaccurate for small distances. Atoms of the overlayer
whose heights differ by less than 1.5 Å are therefore treated as one layer, and so are those of the bulk, unless all
distances in the bulk are smaller. The bulk and the overlayer are always separate layers, see :ref:`close_layers`.

3.6 Thermal Effects: Debye-Waller Factor
----------------------------------------

Thermal vibrations of surface atoms reduce diffraction intensities through the
Debye-Waller factor. For isotropic vibrations, the amplitude for scattering from the
direction :math:`\mathbf{k}` to :math:`\mathbf{k}'` becomes:

.. math::

   f_T(\mathbf{k}', \mathbf{k}) = f_0(\mathbf{k}', \mathbf{k})
   \exp\left(-\frac{1}{6}|\mathbf{k}' - \mathbf{k}|^2\langle r^2 \rangle\right)
   \tag{3.6}

where :math:`\langle r^2 \rangle = \langle x^2 \rangle + \langle y^2 \rangle +
\langle z^2 \rangle` is the mean square displacement. The length of both wave vectors in this factor is
:math:`\sqrt{2 m (E - V_r)}/\hbar`, without the imaginary part of the potential. The factor depends on the
scattering angle, so each temperature dependent matrix element :math:`t_l` contains contributions of
several angular momenta. See :cite:p:`ch3-Moritz1995` for directional vibrations. The displacement is related to the Debye temperature
:math:`\Theta_D` and sample temperature :math:`T` by:

.. math::

   \langle r^2 \rangle = \frac{9\hbar^2}{m k_B \Theta_D}
   \left[\frac{1}{4} + \left(\frac{T}{\Theta_D}\right)^2
   \int_0^{\Theta_D/T} \frac{x}{e^x - 1}\, dx \right]
   \approx \frac{9\hbar^2 T}{m k_B \Theta_D^2} \quad (T \gg \Theta_D)
   \tag{3.7}

CLEED supports input of thermal vibrations via Debye temperatures or direct
specification of RMS displacements (see the ``dr1``, ``dr3``, ``nd3`` and ``dmt`` keywords in
:ref:`displacements`).

3.7 Convergence Considerations
------------------------------

Key convergence parameters in LEED calculations include:

- **Angular momentum cutoff** (:math:`l_{\max}`): Higher energies and larger atoms
  require larger :math:`l_{\max}`. Typical values range from 6-12.
- **Number of beams**: Set automatically based on the energy, the lattice parameters, the smallest
  distance between the layers and epsilon.
- **Epsilon** (convergence criterion, keyword ``ep:``): Controls the number of beams and the precision of the
  lattice sums, typically :math:`10^{-4}` (the default) to :math:`10^{-3}`.

See :ref:`bul_accuracy` for the keywords ``lm:`` and ``ep:``.

.. seealso::

   - :doc:`../part-2/ch10-leed-specific-functions` for implementation details
   - :doc:`../part-2/ch11-quantum-mechanical-functions` for the mathematical functions used

References
----------

.. [4] \J. B. Pendry, "Low Energy Electron Diffraction", Academic Press, London, 1974.
.. [5] \M. A. Van Hove and S. Y. Tong, "Surface Crystallography by LEED", Springer, Berlin, 1979.

.. bibliography::
   :filter: docname in docnames
   :keyprefix: ch3-
