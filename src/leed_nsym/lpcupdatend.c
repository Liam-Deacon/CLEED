/*********************************************************************
  GH/20.09.95 
  file contains function:

  leed_par_update_nd(leed_var_t *v_par, leed_phs_t *phs_shifts,
            real energy)

 Update all parameters, that change during the energy loop.

Changes:
 
GH/20.01.95 - include function leed_par_mktl (structure var_str has changed)
GH/20.09.95 - optional variable vi (structure var_str has changed).
            - use leed_par_mktl_nd

*********************************************************************/
/**
 * @file lpcupdatend.c
 * @brief Parameters: update for a new energy.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <strings.h>

#include "leed.h"

#ifndef VI_START            /* should be defined in "leed_def.h" */
#define VI_START (100./HART)
#endif



/**
 * @brief Update all parameters which change during the energy loop.
 *
 * <b>Energy:</b> the real part inside the crystal is
 *
 * @f[ E_r = E_{vac} - V_r @f]
 *
 * (@f$ V_r < 0 @f$, constant or from leed_vr()). The imaginary part is that of the optical potential:
 *
 * @f[ E_i = V_i \quad (E_r < E_0), \qquad
 *     E_i = V_i \left( \frac{E_r}{E_0} \right)^{x} \quad (E_r \ge E_0) @f]
 *
 * with @f$ V_i @f$ = v_par->vi_pre, x = v_par->vi_exp and
 * @f$ E_0 @f$ = VI_START (100 eV).
 *
 * <b>Incoming beam:</b> the parallel component is the same inside and outside the
 * crystal. It is calculated from the energy in vacuum:
 *
 * @f[ k_{in} = \sin \theta \sqrt{2 E_{vac}}, \quad
 *     k_{in,x} = k_{in} \cos \phi, \quad k_{in,y} = k_{in} \sin \phi @f]
 *
 * <b>Atomic scattering matrices:</b> v_par->p_tl is updated with
 * leed_par_mktl_nd().
 *
 * @param[in,out] v_par   Parameters which change during the energy loop. The
 *                        structure must exist and contain valid values, see
 *                        leed_inp_leed_read_par(). Changed: @c vr, @c eng_v, @c eng_r,
 *                        @c eng_i, @c k_in[0] to @c k_in[2] and @c p_tl.
 * @param[in] phs_shifts  List of phase shifts.
 * @param[in] energy      New energy in vacuum (Hartree).
 *
 * @return Always 1.
 *
 * @ingroup leed_fn_param
 */
int leed_par_update_nd(leed_var_t *v_par, 
              leed_phs_t *phs_shifts, real energy)
{
real faux_r;

/*********************************************************
  Set new energy
*********************************************************/

 v_par->eng_v = energy;
 v_par->vr = leed_vr(&v_par->vr_energy, v_par->vr, energy);
 v_par->eng_r = energy - v_par->vr;

 if (v_par->eng_r < VI_START)
   v_par->eng_i = v_par->vi_pre;
 else
 {
   faux_r = R_log(v_par->eng_r / VI_START) * v_par->vi_exp;
   v_par->eng_i = v_par->vi_pre * R_exp(faux_r);
 }

/*********************************************************
  Determine k_in,
*********************************************************/

 faux_r = R_sin(v_par->theta) * R_sqrt(2*v_par->eng_v);
 v_par->k_in[0] = faux_r;
 v_par->k_in[1] = faux_r * R_cos(v_par->phi);
 v_par->k_in[2] = faux_r * R_sin(v_par->phi);



#ifdef CONTROL
 fprintf(STDCTR,
  "(leed_par_update): new energy: Evac = %.2f; (Er, Ei) = (%.2f, %.2f) eV\n", 
  v_par->eng_v*HART, v_par->eng_r*HART, v_par->eng_i*HART);
 fprintf(STDCTR,
  "             k_in = (%.3f, %.3f) A-1\n", 
  v_par->k_in[1]/BOHR, v_par->k_in[2]/BOHR);
#endif
#ifdef CONTROL_X
 fprintf(STDCTR,"(leed_par_update): k_in = \t(%.2f, %.2f)\n", 
                  v_par->k_in[1], v_par->k_in[2]);
#endif

/*********************************************************
  Update phase shifts (leed_par_mktl_nd)
*********************************************************/

 v_par->p_tl = leed_par_mktl_nd(v_par->p_tl, phs_shifts, v_par->l_max, v_par->eng_r);

 return(1);
}  /* end of function leed_par_update */
