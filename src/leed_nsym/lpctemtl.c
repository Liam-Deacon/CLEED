 /*********************************************************************
GH/19.09.00 
  file contains function:

  leed_par_temp_tl(mat tl_t, mat tl_0,
           real dr2, real energy, int l_max_t, int l_max_0)

 Calculate temperature dependent atomic scattering factors.

CHANGES:
GH/18.07.95 - Creation
GH/13.09.95 - Use the original phase shifts only up to l_max_t
GH/04.05.00 - bug fixed in the summation of l3 (fac_l3)
GH/19.09.00 - change definition of dr2: mean square displacement.

*********************************************************************/
/**
 * @file lpctemtl.c
 * @brief Parameters: atomic scattering factors with isotropic vibrations.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <strings.h>

#include "leed.h"


#ifdef REAL_IS_FLOAT
#define MAX_ALPHA  80.          /* cosh overflows at 89 */
#else
#define MAX_ALPHA 700.          /* cosh overflows at 710 */
#endif

/**
 * @brief Calculate atomic scattering factors which depend on the temperature
 * (isotropic vibrations).
 *
 * Formula 23 on page 29 of Van Hove and Tong, "Surface Crystallography by LEED":
 *
 * @f[ t_{l_1}(T) = \sum_{l_2, l_3} i^{l_3} e^{-4 a E} j_{l_3}(-4 i a E) \;
 *     t_{l_2}(0) \sqrt{ \frac{4 \pi (2 l_2 + 1)(2 l_3 + 1)}{2 l_1 + 1} } \;
 *     C(l_3,0; l_2,0; l_1,0) @f]
 *
 * with @f$ a = \langle r^2 \rangle / 6 @f$, the kinetic energy E inside the
 * crystal, the spherical Bessel functions @f$ j_l @f$ of c_bess() and the
 * coefficients C of cg(). The amplitude of the atom for the scattering from
 * @f$ \mathbf{k} @f$ to @f$ \mathbf{k}' @f$ is then multiplied by
 * @f$ \exp( -\frac{1}{2} \langle ((\mathbf{k}' - \mathbf{k}) \cdot
 * \mathbf{r})^2 \rangle ) @f$ (see tests/test_leed_single_scattering.c).
 *
 * @param[in,out] tl_t  Matrix for the result, or NULL.
 * @param[in] tl_0      Scattering factors @f$ \sin \delta_l \, e^{i \delta_l} @f$
 *                      for T = 0 as a column; index l + 1. It is copied first,
 *                      therefore it can be the same as @p tl_t.
 * @param[in] dr2       Mean square displacement in Bohr^2 (not its square root):
 *                      @f$ \langle r^2 \rangle = \langle x^2 \rangle +
 *                      \langle y^2 \rangle + \langle z^2 \rangle =
 *                      3 \langle x^2 \rangle @f$.
 * @param[in] energy    Energy in the crystal, real part (Hartree).
 * @param[in] l_max_t   Largest l of the result (output).
 * @param[in] l_max_0   Largest l of @p tl_0 (input). Values of @p tl_0 above
 *                      @p l_max_t are not used.
 *
 * @return Scattering factors as a column with (l_max_t+1) elements. The matrix is
 *         not necessarily equal to the first argument: use the returned value.
 *
 * @note The program ends with an error if 4 a E is above MAX_ALPHA, for example with
 *       vibrations of more than 4 Angstrom at 500 eV.
 *
 * @ingroup leed_fn_param
 */
mat leed_par_temp_tl(mat tl_t, mat tl_0, 
             real dr2, real energy, int l_max_t, int l_max_0)
{

int l1, l2, l3;
int l3_min, l3_max;

real alpha_4e;
real faux_r, faux_i;
real fac_l1, fac_l2, fac_l3, fac_l12;
mat tl_aux;                    /* backup of original scattering factors */
mat Jl;                        /* Bessel function */

 tl_aux = NULL;
 Jl = NULL;

#ifdef CONTROL
   fprintf(STDCTR,"(leed_par_temp_tl): Enter function: \n");
   fprintf(STDCTR,"\tdr2 = %.3f [au^2], energy = %.3f [H], lmax_t = %d, lmax_0 = %d\n", 
   dr2, energy, l_max_t, l_max_0);
   matshow(tl_0);
#endif

/* 
  backup original scattering factors
  and allocate output array 
*/
 tl_aux = matcop(tl_aux, tl_0);
 tl_t =  matalloc(tl_t, l_max_t+1, 1, NUM_COMPLEX);

/*
  Make sure that l_max_0 is not greater than l_max_t, and that all C.G. 
  coefficients are available (recalculate if necessary).
*/
 if(l_max_0 > l_max_t)
 {
   l_max_0 = l_max_t;
#ifdef WARNING
   fprintf(STDWAR,
   "* warning (leed_par_temp_tl): input phase shifts are only used up to l_max = %d\n",
   l_max_0);
#endif
 } 

 mk_cg_coef(l_max_t+l_max_0);

/******************************************* 
  Calculate often used values:
   alpha_4e = 4 * a * E = 4 * 1/6 <(dr)^2>(T) * E;
   i^l3 * Jl3(-i*alpha_4e);
*******************************************/

/* This gives exp( -1/2 <((k' - k) dr)^2> ) for each scattering angle
   (tests/test_leed_single_scattering.c). From GH/19.09.00 to 2026 the factor was
   8./6., as if dr2 were half of the mean square displacement. */
 alpha_4e = 4./6. * dr2 * energy;

/* cosh(alpha_4e) is too large for a number. exp(-alpha_4e) is 0 then, and the result would be NaN. */
 if(alpha_4e > MAX_ALPHA)
 {
#ifdef ERROR
   fprintf(STDERR, "*** error (leed_par_temp_tl): the vibration of an atom, %.3f Angstrom, is too large for %.0f eV in "
           "the crystal. The limit is %.3f Angstrom. Has the number behind \"dr1\" or \"dr3\" the right unit?\n",
           R_sqrt(dr2)*BOHR, energy*HART, R_sqrt(MAX_ALPHA*6./4./energy)*BOHR);
#endif
   leed_exit(1);
 }
 Jl = c_bess(Jl, 0., -alpha_4e, l_max_t+l_max_0);

/* multiply Bessel function with sqrt(4pi) * i^l * exp(-alpha_4e) */

 faux_r = 3.54490770181103205461 * R_exp(-alpha_4e);
 faux_i = 0.;
 for(l1= 1; l1 <= (l_max_t + l_max_0 + 1); l1++)
 {
   cri_mul(Jl->rel+l1, Jl->iel+l1, faux_r, faux_i, Jl->rel[l1],Jl->iel[l1]);
   cri_mul(&faux_r, &faux_i, 0., 1., faux_r, faux_i);
 }
 
/******************************************* 
  Calculate tl_t
*******************************************/

/* loop over output l's */
 for(l1 = 0, fac_l1 = 1.; l1 <= l_max_t; l1 ++, fac_l1 += 2.)
 {
/* loop over input l's */
   for(l2 = 0, fac_l2 = 1.; l2 <= l_max_0; l2 ++, fac_l2 += 2.)
   {
     fac_l12 = fac_l2 / fac_l1;

     l3_min = abs(l2-l1); 
     l3_max = l2+l1;

/* bug fixed */
     for(l3 = l3_min, fac_l3 = l3_min*2. + 1.; 
         l3 <= l3_max; l3 ++, fac_l3 += 2. )
     {
       faux_r = cg(l3,0, l2,0, l1,0);
       faux_r *= R_sqrt(fac_l3*fac_l12);

#ifdef CONTROL_X
       fprintf(STDCTR,"(leed_par_temp_tl): pref (%d %d %d) = %f (%f)\n", 
               l1, l2, l3, faux_r, R_sqrt(fac_l3*fac_l12));
#endif

       cri_mul(&faux_r, &faux_i,
               tl_aux->rel[l2+1], tl_aux->iel[l2+1],
               faux_r * Jl->rel[l3+1], faux_r * Jl->iel[l3+1]);

       tl_t->rel[l1+1] += faux_r;
       tl_t->iel[l1+1] += faux_i;
     }  /* l3 */
   }  /* l2 */
#ifdef CONTROL
   const real kappa = R_sqrt(2* energy);
   fprintf(STDCTR,
"(leed_par_temp_tl): %d: tl_0=(%7.4f, %7.4f)\ttl_t=(%7.4f, %7.4f)\ttl_t/kappa=(%7.4f, %7.4f)\n", 
                  l1, (l1 <= l_max_0) ? tl_aux->rel[l1+1] : 0., (l1 <= l_max_0) ? tl_aux->iel[l1+1] : 0.,
                      tl_t->rel[l1+1], tl_t->iel[l1+1],
                      -(tl_t->rel[l1+1])/kappa, -(tl_t->iel[l1+1])/kappa);
#endif
 }  /* l1 */

 return(tl_t);

}  /* end of function leed_par_temp_tl */
