/*********************************************************************
  GH/17.03.95 
  file contains functions:

  leed_ld_2lay            (06.09.94)
     Calculate the layer scattering matrices for a stack of two layers
     by layer doubling

Changes:
 GH/06.09.94 - Creation
 GH/30.01.95 - 

*********************************************************************/
/**
 * @file lld2lay.c
 * @brief Layer doubling: scattering matrices of a stack of two layers.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"


/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the scattering matrices of a stack of two layers "a" and
 * "b" by layer doubling.
 *
 * Layer "a" lies below layer "b", z(a) < z(b). Therefore
 * @p vec_ab[3] must be greater than 0, otherwise there is no convergence.
 * The four matrices of the stack are
 *
 * @f[ T_{ab}^{++} = T_b^{++} P^+
 *     \left( I - R_a^{+-} P^- R_b^{-+} P^+ \right)^{-1} T_a^{++} @f]
 * @f[ R_{ab}^{-+} = R_a^{-+} + T_a^{--} P^- R_b^{-+} P^+
 *     \left( I - R_a^{+-} P^- R_b^{-+} P^+ \right)^{-1} T_a^{++} @f]
 * @f[ T_{ab}^{--} = T_a^{--} P^-
 *     \left( I - R_b^{-+} P^+ R_a^{+-} P^- \right)^{-1} T_b^{--} @f]
 * @f[ R_{ab}^{+-} = R_b^{+-} + T_b^{++} P^+ R_a^{+-} P^-
 *     \left( I - R_b^{-+} P^+ R_a^{+-} P^- \right)^{-1} T_b^{--} @f]
 *
 * @f$ P^+ @f$ and @f$ P^- @f$ are diagonal. They describe the propagation of
 * each beam from the origin of "a" to the origin of "b" and back:
 *
 * @f[ P^\pm = \exp\left[ \pm i ( k_x v_x + k_y v_y \pm k_z v_z ) \right] @f]
 *
 * with v = @p vec_ab. The formulas are those of Pendry,
 * "Low Energy Electron Diffraction", and of Van Hove and Tong, "Surface Crystallography by LEED".
 *
 * The first sign of each matrix belongs to the outgoing beam and the second one
 * to the incoming beam: "+" is a wave in the direction of +z (out of the
 * crystal), "-" a wave in the direction of -z (into the crystal). All matrices
 * have the dimension n x n, where n is the number of beams in the list
 * @p beams. The rows belong to the outgoing beams, the columns to the incoming
 * beams.
 *
 * @param[out] p_Tpp_ab  Transmission matrix (++) of the stack "ab".
 * @param[out] p_Tmm_ab  Transmission matrix (`--`) of the stack "ab".
 * @param[out] p_Rpm_ab  Reflection matrix (+-) of the stack "ab".
 * @param[out] p_Rmp_ab  Reflection matrix (-+) of the stack "ab".
 * @param[in]  Tpp_a     Transmission matrix (++) of layer "a".
 * @param[in]  Tmm_a     Transmission matrix (`--`) of layer "a".
 * @param[in]  Rpm_a     Reflection matrix (+-) of layer "a".
 * @param[in]  Rmp_a     Reflection matrix (-+) of layer "a".
 * @param[in]  Tpp_b     Transmission matrix (++) of layer "b".
 * @param[in]  Tmm_b     Transmission matrix (`--`) of layer "b".
 * @param[in]  Rpm_b     Reflection matrix (+-) of layer "b".
 * @param[in]  Rmp_b     Reflection matrix (-+) of layer "b".
 * @param[in]  beams     Beams of the matrices, in the same order. Only @c k_r and
 *                       @c k_i are used (in 1/Bohr).
 * @param[in]  vec_ab    Vector from the origin of layer "a" to the origin of
 *                       layer "b" in Bohr; x = 1, y = 2, z = 3.
 *
 * @return Always 1.
 *
 * @note Each output matrix may be the same as one of the input matrices, because
 *       the results are copied at the end. The output pointers must point to
 *       valid matrices or to NULL; NULL is replaced by a new matrix, which the
 *       caller frees with matfree().
 *
 * @see leed_ld_2lay_rpm(), leed_ld_2n()
 *
 * @ingroup leed_fn_doubling
 */
int leed_ld_2lay ( mat *p_Tpp_ab, mat *p_Tmm_ab, mat *p_Rpm_ab, mat *p_Rmp_ab,
              mat Tpp_a,  mat Tmm_a,  mat Rpm_a,  mat Rmp_a, 
              mat Tpp_b,  mat Tmm_b,  mat Rpm_b,  mat Rmp_b,
              leed_beam_t *beams, real *vec_ab )
{
int k;
int n_beams, nn_beams;                   /* total number of beams */

real faux_r, faux_i;
real *ptr_r, *ptr_i, *ptr_end;

mat Pp, Pm, Maux_a = NULL, Maux_b = NULL;
mat Tpp_ab = NULL, Tmm_ab = NULL, Rpm_ab = NULL, Rmp_ab = NULL;

/*************************************************************************
  Check arguments:
*************************************************************************/

/*************************************************************************
  Allocate memory and set up propagators Pp and Pm. 

  Pp = exp[ i *( k_x*v_ab_x + k_y*v_ab_y + k_z*v_ab_z) ]
  Pm = exp[-i *( k_x*v_ab_x + k_y*v_ab_y - k_z*v_ab_z) ]
     = exp[ i *(-k_x*v_ab_x - k_y*v_ab_y + k_z*v_ab_z) ]
*************************************************************************/
 n_beams = Tpp_a->cols;
 nn_beams = n_beams * n_beams;

 Pp = matalloc(NULL, n_beams, 1, NUM_COMPLEX );
 Pm = matalloc(NULL, n_beams, 1, NUM_COMPLEX );

#ifdef CONTROL
 fprintf(STDCTR, "(leed_ld_2lay): vec_ab(%.2f %.2f %.2f) = vec_from_last\n", 
         vec_ab[1] * BOHR, vec_ab[2] * BOHR , vec_ab[3] * BOHR);
#endif

 for( k = 0; k < n_beams; k++)
 {
#ifdef CONTROL
   fprintf(STDCTR, "(leed_ld_2lay): %2d: k_r = %6.3f %6.3f %6.3f, k_i = %6.3f;",
           k, (beams+k)->k_r[1], (beams+k)->k_r[2], (beams+k)->k_r[3],
           (beams+k)->k_i[3]);
#endif

   faux_r = (beams+k)->k_r[1] * vec_ab[1] +
            (beams+k)->k_r[2] * vec_ab[2] + 
            (beams+k)->k_r[3] * vec_ab[3];
   faux_i = (beams+k)->k_i[3] * vec_ab[3];

   cri_expi(Pp->rel+k+1, Pp->iel+k+1, faux_r, faux_i);

   faux_r -= 2. * (beams+k)->k_r[3] * vec_ab[3];

   cri_expi(Pm->rel+k+1, Pm->iel+k+1, -faux_r, faux_i);

#ifdef CONTROL
   fprintf(STDCTR," Pp = (%6.3f,%6.3f), Pm = (%6.3f,%6.3f)",
           Pp->rel[k+1], Pp->iel[k+1], Pm->rel[k+1], Pm->iel[k+1]);

   cri_mul(&faux_r,&faux_i,
           Pp->rel[k+1],Pp->iel[k+1],Pm->rel[k+1],Pm->iel[k+1]);
   fprintf(STDCTR,": (%6.3f,%6.3f)\n", faux_r, faux_i);
#endif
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
  (i) Calculate the quantities  
      -(Ra+- P- Rb-+ P+) = Maux_a * Maux_b (-> Tpp_ab)  and
      -(Rb-+ P+ Ra+- P-) = Maux_b * Maux_a (-> Tmm_ab)
      and add unity.

 (ii) Matrix inversion:
       Tpp_ab = ( I  - (Ra+- P- Rb-+ P+))^(-1)
       Tmm_ab = ( I  - (Rb-+ P+ Ra+- P-))^(-1)

(iii) Multiply with T++_a or T--_b, respectively and store the matrices in
      Tpp_ab and Tmm_ab respectively:
       Tpp_ab = ( I - (Ra+- P- Rb-+ P+))^(-1) * Ta++
       Tmm_ab = ( I - (Rb-+ P+ Ra+- P-))^(-1) * Tb--

 (iv) Prepare Rpm_ab and Rmp_ab:
      Rpm_ab ->
         Ra+- P- * ( I - (Rb-+ P+ Ra+- P-))^(-1) * Tb-- = Maux_a * Tmm_ab
      Rmp_ab ->
       - Rb-+ P+ * ( I - (Ra+- P- Rb-+ P+))^(-1) * Ta++ = Maux_b * Tpp_ab
      (the sign will be corrected later on)
*************************************************************************/

/* (i) */
 Tpp_ab = matmul(Tpp_ab, Maux_a, Maux_b);
 Tmm_ab = matmul(Tmm_ab, Maux_b, Maux_a);

 for(k = 1; k <= nn_beams; k+= Maux_b->cols + 1)
 {
   Tpp_ab->rel[k] += 1.;
   Tmm_ab->rel[k] += 1.;
 }

#ifdef CONTROL
 fprintf(STDCTR,
"(leed_ld_2lay): Tpp_ab = matmul(Tpp_ab, Maux_a, Maux_b)\n");
 matshow(Tpp_ab);
 fprintf(STDCTR,
"(leed_ld_2lay): Tmm_ab = matmul(Tmm_ab, Maux_b, Maux_a)\n");
 matshow(Tmm_ab);
#endif

/* (ii) */
 Tpp_ab = matinv(Tpp_ab, Tpp_ab);
 Tmm_ab = matinv(Tmm_ab, Tmm_ab);

/* (iii) */
 Tpp_ab = matmul(Tpp_ab, Tpp_ab, Tpp_a);
 Tmm_ab = matmul(Tmm_ab, Tmm_ab, Tmm_b);


/* (iv) */
 Rpm_ab = matmul(Rpm_ab, Maux_a, Tmm_ab);
 Rmp_ab = matmul(Rmp_ab, Maux_b, Tpp_ab);

/*************************************************************************
  Prepare the quantities 
  Maux_a = (Ta-- P-) and Maux_b = (Tb++ P+):
  Multiply the k-th column of Ta-- / Tb++ with the k-th element of P-/+.
*************************************************************************/

 Maux_a = matcop(Maux_a, Tmm_a);
 Maux_b = matcop(Maux_b, Tpp_b);

 for(k = 1; k <= n_beams; k ++)
 {
   faux_r = *(Pm->rel+k);
   faux_i = *(Pm->iel+k);

   ptr_end=Maux_a->rel+nn_beams;
   for (ptr_r = Maux_a->rel+k, ptr_i = Maux_a->iel+k;
        ptr_r <= ptr_end; ptr_r += n_beams, ptr_i += n_beams)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);

   faux_r = *(Pp->rel+k);
   faux_i = *(Pp->iel+k);

   ptr_end=Maux_b->rel+nn_beams;
   for (ptr_r = Maux_b->rel+k, ptr_i = Maux_b->iel+k;
        ptr_r <= ptr_end;  ptr_r += n_beams, ptr_i += n_beams)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);
 }

/*************************************************************************
  (i) Finish the computation of Tab++ and Tab--:
      Tpp_ab = Maux_b * Tpp_ab,
      Tmm_ab = Maux_a * Tmm_ab.

 (ii) Complete the computation of the matrix product in Rab+- and Rab-+:
      Rpm_ab = Maux_b * Rpm_ab,
      Rmp_ab = Maux_a * Rmp_ab.
 
(iii) Finally add the reflection matrix of a single layer to the matrix
      product in Rab+- and Rab-+:
     
      (The minus sign in Rab-+ is due to the negative sign of the matrix
      product).

*************************************************************************/

/* (i) */
 Tpp_ab = matmul(Tpp_ab, Maux_b, Tpp_ab);
 Tmm_ab = matmul(Tmm_ab, Maux_a, Tmm_ab);

/* (ii) */
 Rpm_ab = matmul(Rpm_ab, Maux_b, Rpm_ab);
 Rmp_ab = matmul(Rmp_ab, Maux_a, Rmp_ab); 

/* (iii) */

/* Rpm_ab: */
 ptr_end = Rpm_ab->rel + nn_beams;
 for(ptr_r = Rpm_ab->rel+1, ptr_i = Rpm_b->rel+1;
     ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
   *ptr_r += *ptr_i;

 ptr_end = Rpm_ab->iel + nn_beams;
 for(ptr_r = Rpm_ab->iel+1, ptr_i = Rpm_b->iel+1;
     ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
   *ptr_r += *ptr_i;

/* Rmp_ab: */
 ptr_end = Rmp_ab->rel + nn_beams;
 for(ptr_r = Rmp_ab->rel+1, ptr_i = Rmp_a->rel+1;
     ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
   *ptr_r = *ptr_i - *ptr_r;

 ptr_end = Rmp_ab->iel + nn_beams;
 for(ptr_r = Rmp_ab->iel+1, ptr_i = Rmp_a->iel+1;
     ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
   *ptr_r = *ptr_i - *ptr_r;

/*************************************************************************
 - Free temporary storage space, 
 - Write results to output pointers
 - Return.
*************************************************************************/

 matfree(Pp);
 matfree(Pm);
 matfree(Maux_a);
 matfree(Maux_b);

 *p_Tpp_ab = matcop(*p_Tpp_ab, Tpp_ab);
 *p_Tmm_ab = matcop(*p_Tmm_ab, Tmm_ab);
 *p_Rpm_ab = matcop(*p_Rpm_ab, Rpm_ab);
 *p_Rmp_ab = matcop(*p_Rmp_ab, Rmp_ab);

 matfree(Tpp_ab);
 matfree(Tmm_ab);
 matfree(Rpm_ab);
 matfree(Rmp_ab);

 return(1);
}
 
/*======================================================================*/
/*======================================================================*/
