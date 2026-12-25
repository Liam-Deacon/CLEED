Chapter 10: LEED-specific Functions
===================================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 26-29), compared with the
   source code of December 2026. Equations 10.4, 10.5 and 10.7 were tested with numbers from the
   functions.
   All functions are described in :ref:`api-leed-nsym`.

10.1 Introduction
-----------------

The multiple scattering within a single Bravais layer can be written in a compact matrix
notation (see Ref. [43]). The following sections list the relevant functions and the
expressions they implement.

10.2 Multiple scattering Matrix: Single Bravais layer
------------------------------------------------------

Function definitions:

.. code-block:: text

   (lmsbravl.c:)
   int leed_ms(mat *p_Tpp, mat *p_Rpm,
               leed_var_t *v_par, leed_layer_t *layer,
               leed_beam_t *beams)

   (lmsbravlsym.c:)
   int leed_ms_sym(mat *p_Tpp, mat *p_Rpm,
                   leed_var_t *v_par, leed_layer_t *layer,
                   leed_beam_t *beams)

   (lmsbravlnd.c:)
   int leed_ms_nd(mat *p_Tpp, mat *p_Tmm, mat *p_Rpm, mat *p_Rmp,
                  leed_var_t *v_par, leed_layer_t *layer,
                  leed_beam_t *beams)

   (lmslsumii.c:)
   mat leed_ms_lsum_ii(mat Llm, real k_r, real k_i, real *k_in, real *a,
                       int l_max, real epsilon)

   (lmstmatii.c:)
   mat leed_ms_tmat_ii(mat Tii, mat Llm, mat Tl, int l_max)

   (lmstmatndii.c:)
   mat leed_ms_tmat_nd_ii(mat Tii, mat Llm, mat Tlm_in, int l_max)

   (lmsymat.c:)
   mat leed_ms_ymat(mat Ymat, int l_max, leed_beam_t *beams, int n_beams)

   (lmsypy.c:)
   mat leed_ms_yp_yxp(mat Yxmat, mat Ymat)
   mat leed_ms_yp_yxm(mat Yxmat, mat Ymat)
   mat leed_ms_yp_ym(mat Ymmat, mat Ypmat)

(In the printed manual the names have no ``leed_`` at the beginning, and ``leed_ms``, ``leed_ms_nd`` and
``leed_ms_sym`` are called ``ms_bravl``, ``ms_bravl_nd`` and ``ms_bravl_sym``.)

The functions ``leed_ms``, ``leed_ms_sym`` and ``leed_ms_nd`` calculate the multiple scattering matrix for a
single Bravais layer of scatterers. ``cleed_nsym`` always uses ``leed_ms_nd``, ``cleed_sym`` uses
``leed_ms_sym``. ``leed_ms`` is the simplest version. It is not used by the programs any more.
According to Ref. [43], the matrix can be written in matrix notation as:

.. math::

   M = \frac{1}{\kappa \cdot A} Y^{\mathrm{out}\,\pm} \left\{(1 - \tau \cdot G)^{-1}\tau\right\}
   Y^{\mathrm{in}\,\pm}
   \tag{10.1}

:math:`A` is the area of the unit cell of the layer. For the transmission the unscattered wave (unit matrix) is
added.

The matrix :math:`Y^{\mathrm{in}}` performs the transformation from
plane-wave representation (used between the layers) into the spherical wave representation
(used inside the layers), and :math:`Y^{\mathrm{out}}` the transformation back into plane waves. They are defined as:

.. math::

   Y^{\mathrm{in}\,\pm}_{lm,\vec{k}} = Y^{\ast}_{lm}(\vec{k}^{\pm})
   \tag{10.2}

computed by the functions ``leed_ms_yp_yxp`` and ``leed_ms_yp_yxm``. The star only changes the sign of the azimuth
:math:`\varphi`, so :math:`Y^{\ast}_{lm} = (-1)^m Y_{l,-m}`. :math:`\cos\theta`, which is complex because of the damping,
is not conjugated. The other matrix is

.. math::

   Y^{\mathrm{out}\,\pm}_{\vec{k},lm} = \frac{8 \pi^2 i}{k_z} Y_{lm}(\vec{k}^{\pm})
   \tag{10.3}

computed by the functions ``leed_ms_ymat`` and ``leed_ms_yp_ym`` (without the factor
:math:`8 \pi^2 i / k_z`). In this factor :math:`k_z` is the same for both directions, with a positive real
part. In the printed manual the names of the functions are exchanged, and :math:`\pi^2` is missing.

The expression embraced by the :math:`Y` matrices describes the multiple scattering
process inside the layer. :math:`G` is the propagator matrix:

.. math::

   G_{l_1m_1,l_2m_2} = i \sum_{l_3m_3} i^{l_2 - l_1} (-1)^{(l_2-l_1-l_3)/2 - m_1}
   \, C_{l_1m_1,l_3m_3,l_2m_2} \cdot L_{l_3m_3}
   \tag{10.4}

with :math:`C_{l_1m_1,l_3m_3,l_2m_2}` being a Clebsch-Gordan coefficient (the function ``cg`` in
:doc:`ch11-quantum-mechanical-functions`) and :math:`L_{l_3m_3}` the lattice sum:

.. math::

   L_{l_3m_3} = (-1)^{m_3} 4\pi \cdot Y_{l_3m_3}\left(\cos \frac{\pi}{2}, 0\right)
   \cdot \sum_{\vec{R}_j \ne 0} \exp\left[i\vec{k}_{\mathrm{in}}\vec{R}_j - i m_3 \varphi(\vec{R}_j)\right]
   \cdot h^{(1)}_{l_3}(\kappa \cdot |\vec{R}_j|)
   \tag{10.5}

computed in the function ``leed_ms_lsum_ii``. :math:`\vec{R}_j` is the position of the jth atom
inside the layer, seen from the atom at the origin (all lattice vectors of the layer apart from 0), and
:math:`\varphi(\vec{R}_j)` its azimuth; :math:`h^{(1)}_{l_3}` the Hankel function of the
first kind, and :math:`\kappa = \sqrt{2E}` the length of the wave vector (:math:`E` is the complex energy
inside the crystal, in atomic units). The sum ends at the distance where :math:`\exp(-\kappa_i |\vec{R}_j|)` is
less than ``ep:``.

In the printed manual the factor :math:`i` in (10.4) and :math:`m_3` in the exponent of (10.5) are missing, and
(10.4) has :math:`i^{l_1 - l_2}`. The equations above agree with the functions to 14 digits, if the coefficients
:math:`C` are taken from ``cg``.

:math:`\tau` is the atomic scattering matrix :math:`t` times :math:`-\kappa`. The functions
``leed_ms`` and ``leed_ms_sym`` assume isotropic scatterers with a diagonal scattering
matrix which only depends on :math:`l` and not on the :math:`m` quantum numbers.

.. math::

   \tau_{l_1m_1,l_2m_2} = -\kappa \cdot t_{l_1m_1,l_2m_2} = e^{i\delta_{l_1}}\sin(\delta_{l_1})
   \, \delta_{l_1l_2}\,\delta_{m_1m_2}
   \tag{10.6}

These are the values for an atom which does not move. With isotropic vibrations the matrix is still diagonal, but
the function ``leed_par_temp_tl`` replaces the elements by temperature dependent ones, see section 3.6 in
:doc:`../part-1/ch03-theory-iv-curves`.

The diagonality of :math:`\tau` is explicitly used in the function ``leed_ms_tmat_ii`` called by
the three functions (by ``leed_ms_nd`` for isotropic atoms) which computes the transposed matrix of the
expression:

.. math::

   (1 - \tau \cdot G)^{-1}\tau
   \tag{10.7}

The function ``leed_ms_tmat_nd_ii`` and the calling function ``leed_ms_nd`` treat the more
general case of anisotropic scatterers (e.g. anisotropic thermal vibrations, ``nd3`` in the input file) with
non-diagonal scattering matrices which can also depend on *m*.

Before performing any calculations, the function checks whether some quantities needed in
the calculation can be reused from its last call. In the next steps the
function calculates the lattice sum (if needed) by calling ``leed_ms_lsum_ii``,
:math:`(1 - \tau \cdot G)^{-1}\tau` by calling ``leed_ms_tmat_ii``, and the transformation matrices
:math:`Y^{\pm}` by calling ``leed_ms_ymat`` first and then ``leed_ms_yp_yxp`` and ``leed_ms_yp_yxm``,
respectively. After multiplying the outgoing wavefunctions (:math:`Y^{+}`) with
:math:`i 8\pi^2/(\kappa A k'_{\perp})`, the reflection and transmission are put together.

10.3 Multiple scattering: combined space method
-----------------------------------------------

The printed manual has no text here. Layers with several atoms per unit cell (composite layers) are
calculated by the functions ``leed_ms_compl_nd`` (``cleed_nsym``) and ``leed_ms_compl_sym``
(``cleed_sym``), see :ref:`api-leed-nsym`. :ref:`close_layers` describes which atoms form a composite layer.

10.4 Layer Doubling
-------------------

The printed manual has no text here. Section 3.5 in :doc:`../part-1/ch03-theory-iv-curves` explains the
method, and :ref:`api-leed-nsym` describes the functions ``leed_ld_2n`` (stack of bulk layers) and
``leed_ld_2lay`` (two different layers).
