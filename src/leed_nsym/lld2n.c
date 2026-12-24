/*********************************************************************
  GH/21.01.95 
  file contains functions:

  leed_ld_2n            (18.01.95)
     Calculate the layer scattering matrices for a periodic stack layers
     by Pendry's layer doubling scheme

 Changes:
 GH/21.01.95 - change WARNING to CONTROL; CONTROL to CONTROL_X
 WB/16.04.98 - CONTROL vec_aa
*********************************************************************/
/**
 * @file lld2n.c
 * @brief Layer doubling: reflection matrix of a periodic stack of layers (bulk).
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"

#ifndef LD_TOLERANCE
#define LD_TOLERANCE 0.001
#endif

/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the reflection matrix of an infinite periodic stack of layers
 * of the same type "a" by layer doubling.
 *
 * The function calculates the transmission and reflection matrices for 2, 4, 8,
 * ... identical layers with leed_ld_2lay(), following Pendry's layer doubling
 * scheme:
 *
 * @f[ T_{n+1}^{++} = T_n^{++} P^+
 *     \left( I - R_n^{+-} P^- R_n^{-+} P^+ \right)^{-1} T_n^{++} @f]
 * @f[ R_{n+1}^{-+} = R_n^{-+} + T_n^{--} P^- R_n^{-+} P^+
 *     \left( I - R_n^{+-} P^- R_n^{-+} P^+ \right)^{-1} T_n^{++} @f]
 * @f[ T_{n+1}^{--} = T_n^{--} P^-
 *     \left( I - R_n^{-+} P^+ R_n^{+-} P^- \right)^{-1} T_n^{--} @f]
 * @f[ R_{n+1}^{+-} = R_n^{+-} + T_n^{++} P^+ R_n^{+-} P^-
 *     \left( I - R_n^{-+} P^+ R_n^{+-} P^- \right)^{-1} T_n^{--} @f]
 *
 * It stops when the mean modulus of the elements of @f$ T_n^{++} @f$ is not
 * greater than LD_TOLERANCE (1.e-4, file leed_def.h). The square of it is about
 * the contribution of electrons which are scattered back from the last layer. Only
 * before the first doubling, the SUM of the moduli of all elements of
 * @f$ T_a^{++} @f$ is compared with LD_TOLERANCE.
 *
 * @param[in,out] Rpm  Result, see below. It can be NULL or the same as
 *                     @p Rpm_a; the old contents are lost.
 * @param[in] Tpp_a    Transmission matrix (++) of the layer "a".
 * @param[in] Tmm_a    Transmission matrix (`--`) of the layer "a".
 * @param[in] Rpm_a    Reflection matrix (+-) of the layer "a".
 * @param[in] Rmp_a    Reflection matrix (-+) of the layer "a".
 * @param[in] beams    Beams of the matrices, in the same order. Only @c k_r and
 *                     @c k_i are used (in 1/Bohr).
 * @param[in] vec_aa   Vector from the origin of one layer "a" to the origin of
 *                     the next layer "a" in Bohr; x = 1, y = 2, z = 3.
 *
 * @return Reflection matrix (+-) of the periodic stack. It is not necessarily
 *         equal to the first argument: use the returned value.
 *
 * @ingroup leed_fn_doubling
 */
mat leed_ld_2n (   mat Rpm,
              mat Tpp_a,  mat Tmm_a,  mat Rpm_a,  mat Rmp_a, 
              leed_beam_t *beams, real *vec_aa )
{
int i_layer;

real abs_new;

mat Tpp, Tmm, Rmp;

 Tpp = Tmm = Rmp = NULL;

/*************************************************************************
  Check arguments and copy to internal variables:
*************************************************************************/

 Tpp = matcop(Tpp,Tpp_a);
 Tmm = matcop(Tmm,Tmm_a);
 Rpm = matcop(Rpm,Rpm_a);
 Rmp = matcop(Rmp,Rmp_a);


 abs_new = matabs(Tpp);

#ifdef CONTROL_X
 fprintf(STDCTR,"(leed_ld_2n):vec between periodic stacks(%.3f %.3f %.3f)\n",
         vec_aa[1] * BOHR,vec_aa[2] * BOHR,vec_aa[3] * BOHR);
#endif

 for (i_layer = 1; abs_new >  LD_TOLERANCE; i_layer *= 2)
     /*
       Tpp^2 (= abs_new^2) is approx. contribution to reflection matrix
       of electrons backscattered from the last layer.
     */
 {
   leed_ld_2lay( &Tpp, &Tmm, &Rpm, &Rmp, 
            Tpp, Tmm, Rpm, Rmp, Tpp, Tmm, Rpm, Rmp,
            beams, vec_aa);

   abs_new = matabs(Tpp)/(Tpp->cols*Tpp->rows); 
   
#ifdef CONTROL_X
   fprintf(STDCTR,
     "(leed_ld_2n): No. of layers (i_layer) = %3d, abs_new = %.1e, tol = %.1e\n",
     i_layer, abs_new, LD_TOLERANCE);
#endif
 }

#ifdef CONTROL
   fprintf(STDCTR,
           "\n(leed_ld_2n): No. of layers included in final iteration: %d;\n",
           i_layer);
   fprintf(STDCTR,"         modulus of transmission matrix: %.0e (tol: %.0e)\n",
           abs_new, LD_TOLERANCE);
#endif

/*
 matshowabs(Rpm);
*/

 matfree(Tpp);
 matfree(Tmm);
 matfree(Rmp);
 
 return(Rpm);
}
 
/*======================================================================*/
/*======================================================================*/
