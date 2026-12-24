/*********************************************************************
  GH/26.01.95 
  file contains functions:

  leed_ld_2lay_rpm        (26.01.95)
     Calculate the reflection matrix R+- for a stack of two (super)layers
     by layer doubling

Changes:
 GH/26.01.95 - Creation: copied from leed_ld_2lay and modified

*********************************************************************/
/**
 * @file lld2layrpm.c
 * @brief Layer doubling: only the reflection matrix of a stack of two layers.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"

/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate only the reflection matrix (+-) of a stack of two layers "a"
 * and "b" by layer doubling.
 *
 * Layer "a" can be the complete bulk. It lies below layer "b", z(a) < z(b).
 * Therefore @p vec_ab[3] must be greater than 0, otherwise there is no
 * convergence.
 *
 * @f[ R_{ab}^{+-} = R_b^{+-} + T_b^{++} P^+ R_a^{+-} P^-
 *     \left( I - R_b^{-+} P^+ R_a^{+-} P^- \right)^{-1} T_b^{--} @f]
 *
 * This is all which is needed to add a layer on top of the crystal, because no
 * wave comes from below. For the signs, the propagators @f$ P^\pm @f$ and the
 * order of the matrix elements see leed_ld_2lay().
 *
 * @param[out] Rpm_ab  Reflection matrix (+-) of the stack "ab". It can be NULL
 *                     or the same as one of the input matrices.
 * @param[in]  Rpm_a   Reflection matrix (+-) of the lower layer "a".
 * @param[in]  Tpp_b   Transmission matrix (++) of the upper layer "b".
 * @param[in]  Tmm_b   Transmission matrix (`--`) of the upper layer "b".
 * @param[in]  Rpm_b   Reflection matrix (+-) of the upper layer "b".
 * @param[in]  Rmp_b   Reflection matrix (-+) of the upper layer "b".
 * @param[in]  beams   Beams of the matrices, in the same order. Only @c k_r and
 *                     @c k_i are used (in 1/Bohr).
 * @param[in]  vec_ab  Vector from the origin of layer "a" to the origin of layer
 *                     "b" in Bohr; x = 1, y = 2, z = 3.
 *
 * @return Reflection matrix (+-) of the stack "ab". It is not necessarily equal
 *         to the first argument: use the returned value.
 *
 * @ingroup leed_fn_doubling
 */
mat leed_ld_2lay_rpm ( mat Rpm_ab,
                mat Rpm_a,
                mat Tpp_b,  mat Tmm_b,  mat Rpm_b,  mat Rmp_b,
                leed_beam_t *beams, real *vec_ab )
{
int k;
int n_beams, nn_beams;             /* total number of beams */

real faux_r, faux_i;
real *ptr_r, *ptr_i, *ptr_end;

mat Pp, Pm, Maux_a, Maux_b;        /* temp. storage space */
mat Res;                           /* result will be copied to Rpm_ab */


 Res = Pp = Pm = Maux_a = Maux_b = NULL;

/*************************************************************************
  Check arguments:
*************************************************************************/

/*************************************************************************
  Allocate memory and set up propagators Pp and Pm. 

  Pp = exp[ i *( k_x*v_ab_x + k_y*v_ab_y + k_z*v_ab_z) ]
  Pm = exp[-i *( k_x*v_ab_x + k_y*v_ab_y - k_z*v_ab_z) ]
     = exp[ i *(-k_x*v_ab_x - k_y*v_ab_y + k_z*v_ab_z) ]
*************************************************************************/
 n_beams = Rpm_a->cols;
 nn_beams = n_beams * n_beams;

 Pp = matalloc(NULL, n_beams, 1, NUM_COMPLEX );
 Pm = matalloc(NULL, n_beams, 1, NUM_COMPLEX );

#ifdef CONTROL_X
   fprintf(STDCTR,"(leed_ld_2lay_rpm):vec_ab(%.2f %.2f %.2f)\n"
                              ,vec_ab[1],vec_ab[2],vec_ab[3]);
#endif

 for( k = 0; k < n_beams; k++)
 {
#ifdef CONTROL
 fprintf(STDCTR,"ld: %2d: k_r = %5.2f %5.2f %5.2f\tk_i = %5.2f;",
        k, (beams+k)->k_r[1], (beams+k)->k_r[2], (beams+k)->k_r[3],
        (beams+k)->k_i[3]);
#endif

   faux_r = (beams+k)->k_r[1] * vec_ab[1] +
            (beams+k)->k_r[2] * vec_ab[2] + 
            (beams+k)->k_r[3] * vec_ab[3];
   faux_i = (beams+k)->k_i[3] * vec_ab[3];
   
   cri_expi(Pp->rel+k+1, Pp->iel+k+1, faux_r, faux_i);

   faux_r -= 2 * (beams+k)->k_r[3] * vec_ab[3];

   cri_expi(Pm->rel+k+1, Pm->iel+k+1, -faux_r, faux_i);

/*
   printf("\tPp = (%6.3f,%6.3f), Pm = (%6.3f,%6.3f)\n",
           Pp->rel[k+1], Pp->iel[k+1], Pm->rel[k+1], Pm->iel[k+1]);
*/
 }
 
/*************************************************************************
  Prepare the quantities (Ra+- P-) and  -(Rb-+ P+):
  Multiply the k-th column of Ra+- / Rb-+ with the k-th element of P-/+.
*************************************************************************/

 Maux_a = matcop(Maux_a, Rpm_a);
 Maux_b = matcop(Maux_b, Rmp_b);

 for(k = 1; k <= n_beams; k ++)
 {
   faux_r = *(Pm->rel+k);
   faux_i = *(Pm->iel+k);

   ptr_end = Maux_a->rel+nn_beams;
   for (ptr_r = Maux_a->rel+k, ptr_i = Maux_a->iel+k;
        ptr_r <= ptr_end; ptr_r += n_beams,  ptr_i += n_beams)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);

   faux_r = - *(Pp->rel+k);
   faux_i = - *(Pp->iel+k);

   ptr_end = Maux_b->rel+nn_beams;
   for (ptr_r = Maux_b->rel+k, ptr_i = Maux_b->iel+k;
        ptr_r <= ptr_end; ptr_r += n_beams,  ptr_i += n_beams)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);
 }

/*************************************************************************
  (i) Calculate
      -(Rb-+ P+ Ra+- P-) = Maux_b * Maux_a (-> Maux_b)
      and add unity.

 (ii) Matrix inversion:
       Maux_b = ( I  - (Rb-+ P+ Ra+- P-))^(-1)

(iii) Multiply with T--_b and store the result in Maux_b:
       Maux_b = ( I - (Rb-+ P+ Ra+- P-))^(-1) * Tb--

 (iv) Prepare Res:
      Res ->
         Ra+- P- * ( I - (Rb-+ P+ Ra+- P-))^(-1) * Tb-- = Maux_a * Maux_b
*************************************************************************/

/* (i) */
 Maux_b = matmul(Maux_b, Maux_b, Maux_a);

 for(k = 1; k <= nn_beams; k+= Maux_b->cols + 1)
 {
   Maux_b->rel[k] += 1.;
 }

/* (ii) */
 Maux_b = matinv(Maux_b, Maux_b);

/* (iii) */
 Maux_b = matmul(Maux_b, Maux_b, Tmm_b);

/* (iv) */
 Res = matmul(Res, Maux_a, Maux_b);

/*************************************************************************
  Prepare Maux_b = (Tb++ P+):
  Multiply the k-th column of Ta-- / Tb++ with the k-th element of P-/+.
*************************************************************************/

 Maux_b = matcop(Maux_b, Tpp_b);


 for(k = 1; k <= n_beams; k ++)
 {
   faux_r = *(Pp->rel+k);
   faux_i = *(Pp->iel+k);

   ptr_end=Maux_b->rel+nn_beams;
   for (ptr_r = Maux_b->rel+k, ptr_i = Maux_b->iel+k;
        ptr_r <= ptr_end;  ptr_r += n_beams, ptr_i += n_beams)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);
 }

/*************************************************************************
 (i) Complete the computation of the matrix product in Rab+- and Rab-+:
     Res = Maux_b * Res,
 
(ii) Finally add the reflection matrix of a single layer to the matrix
     product in Rab+-:
     
*************************************************************************/

/* (i) */
 Res = matmul(Res, Maux_b, Res);

/* (ii) */
 ptr_end = Res->rel + nn_beams;
 for(ptr_r = Res->rel+1, ptr_i = Rpm_b->rel+1;
     ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
   *ptr_r += *ptr_i;

 ptr_end = Res->iel + nn_beams;
 for(ptr_r = Res->iel+1, ptr_i = Rpm_b->iel+1;
     ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
   *ptr_r += *ptr_i;

/*************************************************************************
 - Free temporary storage space, 
 - Write results to output pointers
 - Return.
*************************************************************************/

 matfree(Pp);
 matfree(Pm);
 matfree(Maux_a);
 matfree(Maux_b);

 Rpm_ab = matcop(Rpm_ab, Res);
 matfree(Res);

 return(Rpm_ab);
}
 
/*======================================================================*/
/*======================================================================*/
