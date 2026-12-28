.. _how_it_works:

How CLEED calculates
********************

The electron gun sets the energy, and the repeating pattern of atoms sets the directions of the spots.
CLEED adds the waves that reach a spot by different paths, then squares their combined amplitude to find its brightness.
A search moves the atoms to improve the match between calculated and measured intensity curves.

.. raw:: html

   <link rel="stylesheet" href="_static/interactive/how_it_works.css">

.. raw:: html
   :file: _static/figures/how_route.svg

.. list-table::
   :class: how-table
   :header-rows: 1

   * - I want to …
     - Go to …
   * - Run the commands
     - :ref:`Start here <start_here>`
   * - Understand a missing spot
     - :ref:`Beams <how-beams>`
   * - Follow one number
     - :ref:`Atom <how-atom>`, :ref:`layer <how-layer>`, :ref:`stack <how-stack>`, :ref:`spot <how-spot>`
   * - Judge a fit
     - :ref:`Pendry's R <how-fit>` and :ref:`height error <how-search>`
   * - Test the assumptions
     - :ref:`Settings <how-tests>` and :doc:`notebook 4 <generated_notebooks/4_from_atom_to_curve>`

**Follow one spot.** Use :file:`examples/models/nicu/Ni111_Cu` with the endings
``.bul`` (crystal and settings), ``.inp`` (surface) and ``.ctr`` (which curves to compare).
Aim the gun straight down at copper on Ni(111) and follow the outgoing (1,0) beam at 150 eV.
Keep Cu at 6.09 Å above the top bulk plane until the search.

A single energy gives one point, so we repeat the calculation
from 70 to 498 eV in 4 eV steps to get the I(V) curve. We call the score for its
agreement with experiment the **R factor**. Smaller is better.

**Conventions.** Heights increase outwards. Lengths are in Å, wave numbers in inverse Å,
energies in eV and phases in radians. The outgoing wave varies as :math:`e^{+i\kappa r}`.
With potential :math:`V_r-iV_i`, enter negative ``vr:`` and positive ``vi:``.
We use :math:`C=\hbar^2/(2m_e)=3.809984` eV Å², from CLEED's 27.2113962 eV per Hartree
and 0.529177249 Å per Bohr. The dimensionless atomic matrix here is :math:`\tau=-\kappa t`
in :doc:`chapter 3 <manual/part-1/ch03-theory-iv-curves>`.

.. list-table:: Symbols that recur
   :class: how-table
   :header-rows: 1

   * - Symbol
     - Meaning
     - Units
   * - :math:`\mathbf K_g,\mathbf G_g`
     - Parallel wave vector and its change
     - Å⁻¹
   * - :math:`p_g,q_g`
     - Normal wave numbers outside and inside
     - Å⁻¹
   * - p wave
     - Atomic partial wave with :math:`\ell=1`
     - None
   * - :math:`P_\ell`
     - Legendre polynomial of order :math:`\ell`
     - None
   * - :math:`\kappa`
     - Wave number in the crystal
     - Å⁻¹
   * - :math:`\mathbf R`
     - Translation between sites
     - Å
   * - :math:`G,X`
     - Return field and layer response
     - None
   * - :math:`P^\pm`
     - Propagation across a gap
     - None
   * - :math:`R,T`
     - Reflection and transmission matrices
     - None
   * - :math:`R_P,R_{\min}`
     - Pendry's score and its minimum
     - None
   * - :math:`RR`
     - Relative variation of the score
     - None

.. _how-beams:

Which beams reach the screen?
=============================

Why can a beam matter in the crystal yet leave no spot outside?

.. figure:: _static/figures/how_beams.svg
   :width: 510px
   :alt: At 126 eV the (1,0) beam escapes, (2,0) travels only inside and (2,1) decays even inside.

   Only the open beam carries current to the screen. Shorter bars show a field
   dying away with distance. The sketch leaves out absorption.

Waves from neighbouring cells reinforce each other when their phase difference is a whole
number of turns. Thus the parallel wave vector changes by a reciprocal lattice vector
:math:`\mathbf G_g=h\mathbf a_1^*+k\mathbf a_2^*`. The integers count steps along the
two :doc:`reciprocal axes <manual/part-1/ch02-leed-pattern>` of the surface. The step in potential changes only the perpendicular part
:cite:p:`how-VanHoveTong1979,how-Duke1969`.

.. math::
   :label: how-wave

   \begin{aligned}
   \mathbf K_g &= \mathbf K_0+\mathbf G_g,\\
   p_g &= \sqrt{E/C-|\mathbf K_g|^2},\\
   \kappa &= \sqrt{(E-V_r+iV_i)/C},\\
   q_g &= \sqrt{\kappa^2-|\mathbf K_g|^2},\\
   |\mathbf K_g|^2 &\leq \left(\frac{\ln\epsilon}{d_{\min}}\right)^2
                      +\frac{E-V_r}{C}.
   \end{aligned}

Here :math:`E` is the gun energy, :math:`g=(h,k)` the beam, and subscript 0 means (0,0).
Use roots with non-negative real and imaginary parts. A positive real :math:`p_g`
means an open beam. At threshold the normal current is zero. An imaginary :math:`p_g`
means the field decays in vacuum and there is no spot.

Inside, :math:`q_g` decides how the wave travels. At 126 eV, (2,0) has
:math:`|\mathbf K_g|^2=33.96` Å⁻². That exceeds :math:`126/C=33.07` outside
but falls below :math:`134/C=35.17` inside. This **trapped beam** can reach
another atom in the crystal while its intensity in ``.res`` is zero.
It opens at :math:`C|\mathbf K_g|^2=129.38` eV.

Above both limits a beam is **evanescent** even inside. It can still couple
nearby layers. The last line of :eq:`how-wave` is the selection rule in
``lbmselect.c``. It keeps beams whose estimated amplitude across the narrowest
gap :math:`d_{\min}` reaches the cutoff :math:`\epsilon`.

Back at 150 eV, the gap is 2.03 Å. With ``ep: 1.e-2`` the limit is
:math:`5.15+41.47=46.62` Å⁻². The central beam and three rings of six
fit inside it, giving **19 beams**. This example uses an amplitude cutoff
100 times larger than the default ``1.e-4`` to save time.

**Why do we see only the surface?** The
:doc:`instrument <manual/part-1/ch01-introduction>` selects electrons that keep
their energy. Inside, :math:`V_i` represents loss from that signal.
It makes :math:`q_g` complex even for an open beam.

.. raw:: html

   <div class="how-controls" hidden>
     <label for="how-vi">Damping vi</label>
     <output id="how-loss" for="how-vi" aria-live="polite"></output>
     <input type="range" id="how-vi" min="1" max="8" value="4" step="0.5" aria-label="Damping vi in eV">
   </div>

.. raw:: html
   :file: _static/figures/how_depth.svg

*Down in (0,0) and back in (1,0).* The slider changes only propagation loss.
A full calculation also changes the scattering. A path to depth :math:`d` and back
retains this fraction of its intensity through propagation alone :cite:p:`how-Duke1969`.

.. math::
   :label: how-depth-loss

   D_g(d)=\exp[-2d\,\mathrm{Im}(q_0+q_g)].

At normal incidence :math:`\mathbf K_0=0`. From ``a1:`` and ``a2:`` in ``.bul``,
:math:`\mathbf G_{10}=(\pi/1.245,-\pi/2.1564)`, or (2.52337, −1.45687).
Its length is 2.91374. The crystal energy is :math:`150-(-8)+4i=158+4i`.

.. list-table:: Perpendicular wave numbers at 150 eV from :eq:`how-wave` and ``lbmselect.c``
   :class: how-table
   :header-rows: 1

   * - Beam
     - :math:`p` outside
     - :math:`q` inside
   * - (0,0)
     - 6.27457
     - 6.44024 + 0.08151i
   * - (1,0)
     - 5.55701
     - 5.74356 + 0.09140i

The two imaginary parts add to 0.17291.
One spacing down, :math:`D=\exp[-2(2.03)(0.17291)]` gives 0.496.
Three spacings down, only 12% survives. This double journey makes LEED sensitive
to the surface. The depth depends on energy, direction and material.
The example uses constant damping (``ve: 0``). See :ref:`bul_potential` for the
energy dependence above 100 eV inside the crystal.

.. raw:: html

   <details class="how-check"><summary>Check yourself. Does (3,0) make a spot here?</summary>
   <p>No. Its parallel wave number is 8.74, larger than 6.27 in vacuum.
   Increasing the energy can open it.</p></details>

.. _how-atom:

How does a copper atom redirect a wave?
=======================================

What does a row of numbers in :file:`Cu_BVH.phs` tell us?

.. figure:: _static/figures/how_atom.svg
   :width: 510px
   :alt: Three copper phase shifts against energy and the magnitude of the angular amplitude at 150 eV.

   The dots mark the energy used below. Dropping waves above d changes the angular
   pattern of a stationary Cu atom. Zero degrees means straight ahead.

Inside each atomic sphere the muffin-tin model potential depends only on radius.
Outside, the potential is constant. Expand the incoming wave in angular patterns
called partial waves. Each angular momentum :math:`\ell` acquires a phase shift
:math:`\delta_\ell` at the sphere :cite:p:`how-VanHoveTong1979`.

.. math::
   :label: how-atomic

   \begin{aligned}
   \tau_\ell &= e^{i\delta_\ell}\sin\delta_\ell,\\
   f(\chi) &= \frac{1}{\kappa}\sum_{\ell=0}^{\ell_{\max}}
       (2\ell+1)\tau_\ell P_\ell(\cos\chi).
   \end{aligned}

:math:`f` is an amplitude in Å, :math:`\chi` the deflection angle and :math:`P_\ell`
a Legendre polynomial. The first three orders, 0, 1 and 2, are called s, p and d.
``lm: 9`` stops the sum at 9. The Cu file ends at 8 despite
its header. CLEED fills the missing column with zeros and warns.

``lpcmktlnd.c`` interpolates phases at the **real internal energy**.
Here 158/27.2113962 = 5.80639 Hartree, 3.195% of the way from 5.8 to 6.0.
For the s wave, interpolate from −2.1675 to −2.2000. This gives −2.16854 rad,
so :math:`\tau_0=0.46520+0.68328i`. At 180° the Legendre polynomials alternate
in sign. The sum is :math:`-0.86843-4.79044i` and :math:`|f|=0.75589` Å.

**Why vibrations mix partial waves.** Displacing an atom changes the phase most
for backscattering. Averaging over isotropic Gaussian motion multiplies the amplitude by
a different number at each angle :cite:p:`how-VanHoveTong1979,how-Moritz1995`.

.. math::
   :label: how-motion

   \begin{aligned}
   b &= \frac{u^2(E-V_r)}{3C},\\
   f_T(\chi)&=f(\chi)e^{-b(1-\cos\chi)}.
   \end{aligned}

:math:`u^2` is the sum of the three mean square displacements in Å².
For Cu, ``dr3 0.032 0.032 0.032`` gives :math:`u^2=0.003072` and :math:`b=0.042465`.
Backscattering gets the factor :math:`e^{-2(0.042465)}=0.91858`, forward scattering 1.
Project the product back onto the angular patterns. Even a constant s wave now has
angle dependence, so it contributes to other orders. The matrix stays diagonal
for isotropic motion. ``lpctemtl.c`` gives :math:`\tau_0(T)=0.42764+0.68449i`.

.. raw:: html

   <details class="how-check"><summary>Check yourself. Is dr1 0.032 the same vibration?</summary>
   <p>No. dr1 takes the radial root mean square displacement, here √3 × 0.032 = 0.05543 Å.
   Even unequal dr3 components give an isotropic average. Use nd3 for directional motion.</p></details>

.. _how-layer:

Why solve a whole layer at once?
================================

What field reaches the central atom after its neighbours have scattered?

.. figure:: _static/figures/how_layer.svg
   :width: 510px
   :alt: Six neighbours send waves towards one site. A longer path returns through two neighbours.

   Each circle represents an atomic sphere. The same paths repeat around every site.

Every neighbour sees both the incident field and the field from all the others.
The **lattice sum** collects waves arriving from translated copies of a site.
For the simplest term at normal incidence, each copy at distance :math:`r` contributes an
outgoing spherical wave :cite:p:`how-McRae1966,how-VanHoveTong1979`.

.. math::
   :label: how-lattice

   L_{00}=\sqrt{4\pi}\sum_{\mathbf R\ne0}
      \frac{e^{i\kappa r}}{i\kappa r},\qquad r=|\mathbf R|.

:math:`\mathbf R` runs over integer combinations of the two lattice vectors.
``lmslsumii.c`` stops at :math:`-\ln(0.01)/0.08151=56.50` Å for ``ep: 1.e-2``.
The 1,878 neighbours give :math:`L_{00}=-0.28916+1.06609i`.

Combine the sums for all angular patterns into a matrix :math:`G` that carries
waves between sites. Let :math:`X` be the layer response and :math:`\tau` the vibrating atom.
The incident wave scatters once, then the returning field scatters again.
Solving for the unknown response includes all those returns :cite:p:`how-McRae1966`.

.. math::
   :label: how-solve

   X=\tau+\tau G X,\qquad (1-\tau G)X=\tau.

For Cu the s-to-s entry changes from :math:`0.42764+0.68449i` to
:math:`0.50614+0.49770i`. All entries contribute to the solution.
:doc:`Chapter 10 <manual/part-2/ch10-leed-specific-functions>` gives the angular factors
and the conversion back to plane waves. ``lmsbravlnd.c`` transposes the result of
``leed_ms_tmat_ii`` for that conversion.

With :math:`N` atoms per cell in a **composite layer**, CLEED first solves each
repeating set of identical sites. It then couples those sets with spherical waves
:cite:p:`how-Tong1977`. Each :math:`\ell` has :math:`2\ell+1` orientations.
This gives :math:`N(\ell_{\max}+1)^2` rows, here 100 per site. Doubling the number
of sites quadruples storage and can multiply dense inversion work by eight.
``lmscomplnd.c`` exploits blocks of coplanar atoms to save work.

**From the 100 rows to the reflection of Cu alone.**

For the one-site Cu layer, take the incoming column :math:`v` and outgoing row
:math:`w` of spherical harmonics for the two directions. As in equations (10.2)
and (10.3) of :doc:`chapter 10 <manual/part-2/ch10-leed-specific-functions>`,
keep the complex polar cosine when conjugating the incoming azimuthal factor.
Here we put the outgoing prefactor outside :math:`w` :cite:p:`how-VanHoveTong1979`.

.. math::
   :label: how-project

   R_{t,g0}=\frac{2\pi i}{A q_g}\,\frac{4\pi}{\kappa}wXv.

The cell area :math:`A` is 5.369436 Å². For (1,0), :math:`wXv=0.007297-0.259141i`.
Multiply :math:`0.007838-0.505742i` Å by :math:`0.003241+0.203685i` per Å.
The result :math:`0.10304-0.00004i` agrees with ``leed_ms_nd`` in the next table.

.. raw:: html

   <details class="how-check"><summary>Check yourself. Can I divide the two s entries to solve the layer?</summary>
   <p>No. A wave can leave in one angular pattern and return in another.
   The s entry of the inverse depends on other rows and columns.</p></details>

.. _how-stack:

How do the layers reflect together?
===================================

What happens to a wave that passes through copper and comes back from nickel?

.. figure:: _static/figures/how_stack.svg
   :width: 510px
   :alt: Direct reflection at copper and paths making one and two round trips to nickel.

   Each return can change beam. The bottom reflector can itself be a whole crystal.

Between layers a plane wave keeps its direction. Its **propagator** gives the change
in phase and amplitude. From the lower origin to the upper one, let the sideways
offset be :math:`\mathbf s` and the rise :math:`d>0`. Use the upper sign going up
and the lower going down :cite:p:`how-Adams1983`.

.. math::
   :label: how-propagate

   P_g^\pm=\exp[i(q_gd\pm\mathbf K_g\cdot\mathbf s)].

For the last gap :math:`d=2.03` and :math:`\mathbf s=(0,-1.4376)` Å, up to a lattice
translation. Going down gives :math:`P_0^-=0.74076+0.41174i`.
Coming up, the sideways phase is +2.09440 rad and :math:`P_{10}^+=0.31069+0.77037i`.

Let :math:`R_b` reflect from the lower stack. The top layer reflects from above
(:math:`R_t`) or below (:math:`R'_t`) and transmits up or down (:math:`T^\pm`).
Each transmission matrix includes the wave passing straight through without
scattering. In ``leed_ms_nd`` this adds 1 to each diagonal entry of :math:`T^+`
and :math:`T^-`.

All are dimensionless matrices. A return through the gap is :math:`U`.
The inverse sums repeated round trips :cite:p:`how-Adams1983`.

.. math::
   :label: how-return

   \begin{aligned}
   U &= P^+R_bP^-,\\
   R &= R_t + T^+U(1-R'_tU)^{-1}T^-.
   \end{aligned}

``lld2n.c`` joins two identical bulk periods, then two pairs, and so on until
transmission is negligible. After each doubling the mean modulus of the upward
transmission elements must fall to at most 0.0001 for the loop to stop. ``lld2layrpm.c`` adds the surface layers one at a time.

.. list-table:: Reflected (1,0) amplitude for incident (0,0), 19 beams inside
   :class: how-table how-stack-values
   :header-rows: 1

   * - Top of stack
     - Real part
     - Imaginary part
   * - One three-plane Ni period
     - 0.09363
     - 0.07538
   * - Doubled to convergence
     - 0.10571
     - 0.07383
   * - Add Ni at 2.03 Å
     - 0.10841
     - 0.07429
   * - Add Ni at 4.06 Å
     - 0.10794
     - 0.07435
   * - Return :math:`U` across last gap
     - −0.06134
     - 0.06893
   * - Cu alone :math:`R_t`
     - 0.10304
     - −0.00004
   * - Complete :math:`R`
     - 0.09296
     - 0.07536

**Close layers need special care.** Short-lived waves can cross a narrow gap.
A finite list of plane waves can then miss important paths. CLEED normally groups
successive heights less than 1.5 Å apart in one composite layer.
It never groups across the two input files. See :ref:`close_layers` for this boundary
and for a bulk with no wide gap.

.. raw:: html

   <details class="how-check"><summary>Check yourself. Should the return grow on the way up?</summary>
   <p>No. Reversing the direction also reverses the displacement. Both propagators decay.</p></details>

.. _how-spot:

How bright is the spot?
=======================

What changes if we allow just one encounter with an atom?

.. figure:: _static/figures/how_paths.svg
   :width: 510px
   :alt: Single scattering gives a taller peak near 130 eV and a weaker shoulder at 150 eV.

   Both curves use the same Cu/Ni(111) structure and flux scale. At 150 eV the dashed
   curve gives 0.215% of the incident current. The full calculation gives 0.823%.

The **kinematic** curve adds one scattered wave from each site, including every
repeat of the bulk. The **dynamical** curve includes visits to several atoms
:cite:p:`how-McRae1966`. Both use the same phase shifts, vibrations and damping.
The dashed curve comes from ``single`` in :file:`doc/tools/how_it_works.py`.

The screen records the returning electron current as light. At the same wave amplitude a grazing beam carries
less current through a plane parallel to the surface. CLEED propagates to a
potential step :math:`h=1.25` Å above the top layer and neglects reflection there.
For an open beam :cite:p:`how-VanHoveTong1979`,

.. math::
   :label: how-flux

   \begin{aligned}
   A_g &= \sqrt{p_g/p_0}\;e^{i(q_g+q_0)h}R_{g0},\\
   I_g &= |A_g|^2 .
   \end{aligned}

The **vacuum** ratio is 5.55701/6.27457 = 0.88564. The propagation factor is
:math:`-0.71525+0.37075i`. ``lldpotstep0.c`` gives :math:`A_{10}=-0.08887-0.01829i`.
``loutint.c`` writes 0.008231653 in ``.res``, or zero for closed beams and intensities
at or below :math:`10^{-10}`.

.. raw:: html

   <details class="how-check"><summary>Check yourself. Must I multiply .res by the cosine ratio?</summary>
   <p>No. The amplitude already includes its square root. Check the last step with the code below.</p></details>

**Repeat the last step.** Run this from the repository root with the
:ref:`Python package <python_package>` and NumPy.

.. code-block:: python

   import cleed, numpy as np
   base = "examples/models/nicu/Ni111_Cu"
   iv = cleed.calculate(base+".inp", base+".bul", phase="data/phase")
   c, g2 = 3.8099840584, 8.489851756
   p = np.sqrt(150/c - np.array([0, g2]))
   q = np.sqrt((158+4j)/c - np.array([0, g2]))
   r = 0.092962349 + 0.075355894j  # last row of the stack table
   amp = np.sqrt(p[1]/p[0]) * np.exp(1.25j*q.sum()) * r
   print(abs(amp)**2, iv[1, 0][iv.energy == 150])
   print(cleed.r_factor(base+".ctr", iv))

When can symmetry save time?
----------------------------

At normal incidence the threefold rotation ``sr: 3 0 0`` maps the crystal and
incoming wave onto themselves. ``cleed_sym`` combines equivalent beams before
stacking :cite:p:`how-Moritz1985`. For this energy series the output shrinks from
55 columns of intensities to 19. At 150 eV (1,0) gives 0.008231706 versus
0.008231653. Rounded lattice vectors can produce small differences.

Supply a valid rotation **or** a complete set of mirror planes (``sm:``) in
``.bul`` and use the representative indices in ``.ctr``. Check the stacking,
atom types and vibrations too. For ``nd3`` or oblique incidence use ``cleed_nsym``.
At tilt :math:`\theta` (``it:``) and azimuth :math:`\phi` (``ip:``), both entered in degrees,
use :math:`\mathbf K_0=\sqrt{E/C}\sin\theta\,(\cos\phi,\sin\phi)` in :eq:`how-wave`.
For example, a tilt of 12° towards azimuth 37° gives (1.042, 0.785) in inverse Å.
The flux formula still holds. See :ref:`bul_symmetry` before switching programs.

.. raw:: html

   <details class="how-check"><summary>Check yourself. Are all six nearest spots equivalent?</summary>
   <p>A threefold rotation relates triples. The two triples can have different intensities.
   Here (0,1) gives 0.00652 at 150 eV.</p></details>

.. _how-fit:

How well does the curve match the experiment?
=============================================

If the camera gain doubles, should the structure change?

.. raw:: html

   <div class="how-controls" hidden>
     <label for="how-shift">Add to the theory energies</label>
     <select id="how-shift">
       <option value="-6">−6 eV</option><option value="0">0 eV</option><option value="6">+6 eV</option>
     </select>
     <output class="how-scores" id="how-score" for="how-shift" aria-live="polite"></output>
   </div>

.. raw:: html
   :file: _static/figures/how_pendry.svg

*Recorded with* ``crfac -w``. *Top, the measured* :file:`nicu_10.fsm` *and the calculated
curve on a common relative scale. Below, their Y functions.* Only part of the overlap is drawn.
The scores use the entire overlap for each shift.

Pendry's :math:`Y` measures the local slope relative to brightness. Multiplying a whole
curve by a positive constant cancels out. A background offset can still distort a deep
minimum :cite:p:`how-Pendry1980,how-Imre2026`.

Pendry uses the logarithmic slope :math:`L=I'/I` and
:math:`Y=L/(1+W^2L^2)` :cite:p:`how-Pendry1980`. See
:doc:`chapter 4 <manual/part-1/ch04-r-factors>` for the continuous formula.

``crfac`` smooths both curves, shifts theory and interpolates onto a shared grid.
For neighbours :math:`I_1,I_2` separated by :math:`\Delta` eV, CLEED estimates
:math:`L=S/M` at their midpoint. Here :math:`S` is the slope and :math:`M` the
mean intensity. To avoid dividing by a small mean, ``crfrp.c`` uses this equivalent form.

.. math::
   :label: how-y

   \begin{aligned}
   M&=(I_1+I_2)/2,\\
   S&=(I_2-I_1)/\Delta,\\
   Y&=\frac{MS}{M^2+(WS)^2}.
   \end{aligned}

:math:`W` is ``crfac -v`` (default 4 eV), independent of ``vi:``.
:math:`Y` has units of inverse eV. CLEED sets it to zero when both mean and slope vanish.
At the best shift of −6 eV, the 150 eV theory point lines up with 144 eV in the experiment.

.. list-table:: From 144 to 144.5 eV after smoothing
   :header-rows: 1
   :class: how-table

   * - Quantity
     - Experiment
     - Theory
   * - :math:`I_1`
     - 0.00701061
     - 0.00829468
   * - :math:`I_2`
     - 0.00663517
     - 0.00797854
   * - :math:`M`
     - 0.00682289
     - 0.00813661
   * - :math:`S`
     - −0.000751
     - −0.000632
   * - :math:`Y`
     - −0.0922
     - −0.0709

Sum over intervals for **one curve**. Subscripts e and t mean experiment and theory
:cite:p:`how-Pendry1980`.

.. math::
   :label: how-pendry

   R_P=\frac{\sum (Y_e-Y_t)^2\Delta}
              {\sum (Y_e^2+Y_t^2)\Delta}.

Zero means matching Y functions, about one suggests unrelated curves, and two means
opposite Y functions. Two flat curves give no score. For (1,0), 1.06206/4.05694
gives 0.26179. ``crfac -a all`` prints 0.261789 for group 2.

``crfrmin.c`` averages the five scores with weights ``wt=`` times overlap in eV.
Here all ``wt=`` values are one. The overlaps total 1,525 eV and the weighted mean
is 0.248147. By default ``crfac`` tries −10 to +10 eV in 0.5 eV steps.
Without a shift the score is 0.567555.

.. raw:: html

   <details class="how-extra"><summary>Reproduce the five-curve average</summary>

The first measured curve combines two calculated beams. Add their intensities
before forming Y. The other files each use one beam.

.. list-table:: At the common shift of −6 eV
   :class: how-table
   :header-rows: 1

   * - Beams
     - Range (eV)
     - Score
   * - (1,1) + (2,−1)
     - 282
     - 0.145186
   * - (1,0)
     - 414
     - 0.261789
   * - (0,1)
     - 407
     - 0.252276
   * - (0,2)
     - 211
     - 0.188648
   * - (2,0)
     - 211
     - 0.410526

Multiply each score by the middle column, add the products and divide by
1,525. Use unrounded values to match the last digit.

.. raw:: html

   </details>

.. raw:: html

   <details class="how-check"><summary>Check yourself. May I align each beam independently?</summary>
   <p>No. The gun energy and the assumed inner potential are common to all beams.
   Five independent shifts would make the agreement look better.</p></details>

.. _how-search:

Where is copper, and how precisely do we know?
==============================================

How far can Cu move before the fit gets appreciably worse?

.. figure:: _static/figures/how_search.svg
   :width: 510px
   :alt: A height scan crosses the error level at about 6.148 and 6.169 angstrom.

   One cut through the minimum. Each dot is a fresh calculation with the two Ni
   heights fixed at 4.076 and 2.031 Å. Lines join samples. The dashed line marks
   the estimated error level.

``csearch`` repeats the calculation with trial coordinates in ``.par`` and bulk
settings in ``.bsr``. It minimises the R factor plus a penalty for implausible
distances and heights. The default :ref:`simplex <algorithm-simplex>` replaces a
poor trial by testing moves towards and beyond the better ones :cite:p:`how-NelderMead1965`.

``.log`` records the trials. :ref:`Start here <start_here>` finds 6.1575 Å for Cu in
``.pmin``. Comparing the saved ``.rmin`` curves again with default ``crfac`` gives 0.068435.
The search itself uses a finer 0.25 eV shift step. Try several starts and compare
:ref:`search methods <algorithms-index>` to detect local minima.

To estimate a confidence interval, raise the minimum by Pendry's
variation :math:`\Delta R` and find the two crossings :cite:p:`how-Pendry1980,how-Imre2026`.

.. math::
   :label: how-error

   RR=\sqrt{\frac{8W}{\Delta E_{\rm total}}},\qquad
   \Delta R=R_{\min}\,RR.

Use the sum of independent energy ranges in eV. On this **fixed Ni grid** the lowest
sample is 0.069582 at 6.16 Å. ``crfac`` prints :math:`RR=\sqrt{32/1552.5}=0.143569`.
Add 0.00999 to get 0.07957. Linear interpolation gives roughly 6.148 to 6.169 Å,
about ±0.01 Å **with both nickel heights fixed**.

:doc:`Notebook 2 <generated_notebooks/2_how_accurate>` lets the first nickel
layer move too. Fitting a curved surface to the two-height grid gives
**6.161 ± 0.022 Å** for copper. The heights are strongly correlated (0.84).
Moving both together preserves their spacing, so a wider range of copper
heights fits the data.

The interval is approximate. Its width depends on the grid, the shape of the
minimum and which coordinates can move. It misses systematic errors such as
an unsuitable choice of phase shifts.

.. raw:: html

   <details class="how-check"><summary>Check yourself. Is RR the error in Å?</summary>
   <p>No. It is a dimensionless relative variation of the minimum R factor.
   The scan converts that change into a distance.</p></details>

What changed between the input and the fit?
-------------------------------------------

Can adjusting the energy scale alone explain the improvement?

.. raw:: html

   <div class="how-controls" hidden>
     <label for="how-offset">Shift added to theory (eV)</label>
     <input id="how-offset" type="range" min="-10" max="10" step="0.5" value="-0.5">
     <output id="how-results" for="how-offset" aria-live="polite"></output>
   </div>

.. raw:: html
   :file: _static/figures/how_shift.svg

.. raw:: html

   <script src="_static/interactive/how_it_works.js"></script>

*Two structures, each tested at all 41 shifts of the default* ``crfac`` *grid.*
Move the line to −6 eV, then to −0.5 eV. The square marks the input and the
circle the fit. Each score comes from a separate run.

The shift compensates for an offset in the energy scale, for example from
the real inner potential. It slides existing curves without recalculating
the scattering. Even at its best shift, the input with Cu at 6.09 Å gives
0.248. After refining Cu to 6.16 Å and moving both Ni layers, the best
score is 0.068, much lower than any shift alone achieved.

.. _how-tests:

What should I test before trusting a fit?
=========================================

.. list-table::
   :class: how-table
   :header-rows: 1

   * - Assumption and stage
     - Control
     - Test
   * - Periodic surface
     - ``a1:``, ``a2:``, ``m1:``, ``m2:``
     - Predict the observed spots.
   * - Constant potential between spheres
     - ``vr:`` and ``.phs``
     - Try consistent alternative phases and refit.
   * - Loss in the crystal
     - ``vi:``, ``ve:``
     - Change damping. Check peak widths.
   * - Isotropic atomic motion
     - ``dr1``, ``dr3``, ``dmt``
     - Try unequal ``nd3`` components in ``cleed_nsym``.
   * - Truncated angular sum
     - ``lm:``
     - Raise it within the file range.
   * - Finite lattice and beam sums
     - ``ep:``
     - Reduce tenfold and compare weak beams.
   * - Plane waves across gaps
     - ``pb:``, ``po:``
     - Group :ref:`close layers <close_layers>` together.
   * - Repeating bulk
     - ``a3:``, ``pb:``
     - Free another surface plane and refit.
   * - No reflection at the step
     - Fixed
     - Repeat without the lowest energies.
   * - Equivalent beams
     - ``sr:`` or ``sm:``
     - Check individual spots with ``cleed_nsym``.
   * - Energy sampling
     - ``es:``
     - Halve the step and compare minima.
   * - Smoothing and alignment
     - ``-v``, ``-s``
     - Inspect ``-w`` curves and vary the grid.
   * - Local minimum
     - ``csearch -d``, ``-s``
     - Change starts, step and method.

Common mistakes and next steps
------------------------------

.. list-table::
   :class: how-table
   :header-rows: 1

   * - Symptom
     - Possible cause
     - Remedy
   * - A beam disappears
     - Closed channel or symmetry
     - Check :eq:`how-wave` and ``#bi`` in ``.res``.
   * - More partial waves do nothing
     - Missing phases
     - Check each row of the :ref:`phase file <phase_shift_file>`.
   * - Best shift at the limit
     - Wrong geometry or energy reference
     - Check ``vr:`` and calibration. Retry other sites.
   * - Old results differ
     - Program version
     - Check :ref:`corrections` before reusing a fit.

Try :doc:`notebook 4 <generated_notebooks/4_from_atom_to_curve>` to change one setting at a
time. For implementation details see :ref:`api-leed-nsym` and :ref:`crfac`.
Run :file:`doc/tools/how_it_works.py` from the repository root to regenerate the
curves and the height scan.

References
==========

.. bibliography::
   :filter: docname in docnames
   :keyprefix: how-
