/*********************************************************************
  GH/27.01.95 
  file contains functions:

  leed_ld_potstep        (27.01.95)
     Calculate the reflection matrix R+- for a stack of two (super)layers
     by layer doubling

Changes:
 GH/27.01.95 - Creation

*********************************************************************/
/**
 * @file lldpotstep.c
 * @brief Layer doubling: crystal and potential step at the surface, with reflection.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"


/*======================================================================*/

/**
 * @brief Calculate the amplitudes of the beams outside the crystal, with
 * refraction and reflection at a potential step.
 *
 * The result is the first column of the reflection matrix (+-), which contains
 * the amplitudes of the backscattered beams for the incoming (00) beam. The stack
 * consists of one (super) layer "a", which can be the complete crystal, and a
 * square potential step "b" above it, z(a) < z(b). Therefore @p vec_ab[3]
 * must be greater than 0, otherwise there is no convergence.
 *
 * @f[ R_{ab}^{+-} = R_b^{+-} + T_b^{++} P^+ R_a^{+-} P^-
 *     \left( I - R_b^{-+} P^+ R_a^{+-} P^- \right)^{-1} T_b^{--} @f]
 *
 * The matrices of the potential step are diagonal. For each beam
 *
 * @f[ R_b^{-+} = \frac{k_c - k_v}{k_c + k_v}, \quad
 *     R_b^{+-} = - R_b^{-+}, \quad
 *     T_b^{++} = \frac{2 k_c}{k_c + k_v}, \quad
 *     T_b^{--} = \frac{2 k_v}{k_c + k_v} @f]
 *
 * where @f$ k_c = \sqrt{2 E_i - k_\parallel^2} @f$ is the z component of k inside
 * the crystal (@c k_r[3], @c k_i[3] of the beam) and
 * @f$ k_v = \sqrt{2 E_v - k_\parallel^2} @f$ the one in vacuum. For the
 * propagators @f$ P^\pm @f$ see leed_ld_2lay().
 *
 * @param[out] Rpm1_ab  First column of the reflection matrix (+-). It can be
 *                      NULL.
 * @param[in]  Rpm_a    Reflection matrix (+-) of the lower layer "a" (n x n for n
 *                      beams).
 * @param[in]  beams    Beams of the matrix, in the same order. The first one must
 *                      be the (00) beam. Used: @c k_r, @c k_i and @c k_par
 *                      (in 1/Bohr).
 * @param[in]  eng_vac  Energy in vacuum (Hartree).
 * @param[in]  vec_ab   Vector from the origin of layer "a" to the potential step
 *                      in Bohr; x = 1, y = 2, z = 3.
 *
 * @return Amplitudes of the n beams (n x 1). The matrix is not necessarily equal
 *         to the first argument: use the returned value.
 *
 * @warning Do not use this function before its code is corrected. The code calculates
 *          @f$ \left( I + R_b^{-+} P^+ R_a^{+-} P^- \right)^{-1} @f$ at present: the sign
 *          of the multiple reflection between the crystal and the step is wrong. The
 *          formula above is the correct one. The programs do not call this function.
 *
 * @note The programs use leed_ld_potstep0(), which has no reflection at the
 *       step. Its factor for the direction of the beams is not included here.
 *
 * @ingroup leed_fn_doubling
 */
mat leed_ld_potstep ( mat Rpm1_ab, mat Rpm_a,
                leed_beam_t *beams, real eng_vac, real *vec_ab )
{
int k;
int n_beams, nn_beams;             /* total number of beams */

real faux_r, faux_i;
real *ptr_r, *ptr_i, *ptr_end;

mat kv, Pp, Pm, Maux_a, Maux_b;    /* temp. storage space */
mat Res;                           /* result will be copied to Rpm_ab */


 Res = kv = Pp = Pm = Maux_a = Maux_b = NULL;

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

 for( k = 0; k < n_beams; k++)
 {

   faux_r = (beams+k)->k_r[1] * vec_ab[1] +
            (beams+k)->k_r[2] * vec_ab[2] + 
            (beams+k)->k_r[3] * vec_ab[3];
   faux_i = (beams+k)->k_i[3] * vec_ab[3];
   
   cri_expi(Pp->rel+k+1, Pp->iel+k+1, faux_r, faux_i);

   faux_r -= 2 * (beams+k)->k_r[3] * vec_ab[3];

   cri_expi(Pm->rel+k+1, Pm->iel+k+1, -faux_r, faux_i);

 }
/*************************************************************************
  Calculate kz in vacuum and store the results in kv.
*************************************************************************/
 kv = matalloc(kv, n_beams, 1, NUM_COMPLEX );

 for( k = 0; k < n_beams; k++)
 {
   faux_r = 2*eng_vac - SQUARE((beams+k)->k_par);
   if (faux_r >= 0.)
   {
     kv->rel[k+1] = sqrt(faux_r);
     kv->iel[k+1] = 0.;
   }
   else
   {
     kv->rel[k+1] = 0.;
     kv->iel[k+1] = sqrt(-faux_r);
   }
 }
 
/*************************************************************************
  Prepare (Ra+- P-) (-> Maux_a):
  Multiply the k-th column of Ra+- with the k-th element of P-.
*************************************************************************/

 Maux_a = matcop(Maux_a, Rpm_a);

 for(k = 1; k <= n_beams; k ++)
 {
   faux_r = *(Pm->rel+k);
   faux_i = *(Pm->iel+k);

   ptr_end = Maux_a->rel+nn_beams;
   for (ptr_r = Maux_a->rel+k, ptr_i = Maux_a->iel+k;
        ptr_r <= ptr_end; ptr_r += n_beams,  ptr_i += n_beams)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);
 }

/*************************************************************************
  Calculate I - (Rb-+ P+ Ra+- P-) (-> Maux_b):
  Multiply the k-th row of Maux_a with the k-th element of P+ and Rpot
   R = (kc - kv) / (kc + kv)
  and add unity (I).
*************************************************************************/

 Maux_b = matcop(Maux_b, Maux_a);

 for(k = 1; k <= n_beams; k ++)
 {
   cri_div(&faux_r, &faux_i, 
         (beams+k-1)->k_r[3] - kv->rel[k], (beams+k-1)->k_i[3] - kv->iel[k],
         (beams+k-1)->k_r[3] + kv->rel[k], (beams+k-1)->k_i[3] + kv->iel[k]);
   cri_mul(&faux_r, &faux_i, Pp->rel[k], Pp->iel[k], faux_r, faux_i);

   ptr_end = Maux_b->rel + k*Maux_b->cols;
   for (ptr_r = Maux_b->rel + (k-1)*Maux_b->cols + 1, 
        ptr_i = Maux_b->iel + (k-1)*Maux_b->cols + 1;
        ptr_r <= ptr_end; ptr_r ++,  ptr_i ++)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);
 }

/* add unity */
 for(k = 1; k <= nn_beams; k+= Maux_b->cols + 1)
 {
   Maux_b->rel[k] += 1.;
 }

/*************************************************************************
  (i) Matrix inversion:
       Maux_b = ( I  - (Rb-+ P+ Ra+- P-))^(-1)

 (ii) Multiply the first row with T--(00) and store the result in Res:
       Res = ( I - (Rb-+ P+ Ra+- P-))^(-1)k1 * Tb--(00)
      (First allocate Res)

(iii) Prepare Res:
       Res ->
       Ra+- P- * ( I - (Rb-+ P+ Ra+- P-))^(-1) * Tb-- = Maux_a * Res
*************************************************************************/

/* (i) */
 Maux_b = matinv(Maux_b, Maux_b);

/* (ii) */

/* T-(00) = 2*kv / (kv + kc) */
 cri_div(&faux_r, &faux_i,
         2*kv->rel[1], 2*kv->iel[1], 
         beams->k_r[3] + kv->rel[1], beams->k_i[3] + kv->iel[1]);

/* Multiply first column with T-(00) */
 Res = matcol(Res, Maux_b, 1);
 for(k = 1; k <= n_beams; k ++)
 {
   cri_mul(Res->rel+k, Res->iel+k, Res->rel[k], Res->iel[k], faux_r, faux_i);
 }

/* (iii) */
 Res = matmul(Res, Maux_a, Res);

/*************************************************************************
  Complete the computation of the matrix product in R+-:

   (i) Multiply with T++ P+, i.e. multiply the elements of Res with 
       T++ * P+
  (ii) Add the reflextion of (00) at the potential step: 
       R+- = (- kc + kv) / (kc + kv)
*************************************************************************/

/* (i) */
 for(k = 1; k <= n_beams; k ++)
 {
   cri_div(&faux_r, &faux_i,
         2*((beams+k-1)->k_r[3]), 2*((beams+k-1)->k_i[3]),
         (beams+k-1)->k_r[3] + kv->rel[k], (beams+k-1)->k_i[3] + kv->iel[k]);
   cri_mul(&faux_r, &faux_i, Pp->rel[k], Pp->iel[k], faux_r, faux_i);

   cri_mul(Res->rel+k, Res->iel+k, Res->rel[k], Res->iel[k], faux_r, faux_i);
 }

/* (ii) */
 
 cri_div(&faux_r, &faux_i,
      - beams->k_r[3] + kv->rel[1], - beams->k_i[3] + kv->iel[1],
      beams->k_r[3] + kv->rel[1], beams->k_i[3] + kv->iel[1]);

 Res->rel[1] += faux_r;
 Res->iel[1] += faux_i;

/*************************************************************************
 - Write the result to the output pointer
 - Free temporary storage space, 
 - Return.
*************************************************************************/

 Rpm1_ab = matcop(Rpm1_ab, Res);

 matfree(Pp);
 matfree(Pm);
 matfree(kv);
 matfree(Maux_a);
 matfree(Maux_b);
 matfree(Res);

 return(Rpm1_ab);
}
 
/*======================================================================*/
/*======================================================================*/
