/*********************************************************************
  GH/18.09.02 
  file contains functions:

  leed_ms_lsum_ij            (01.02.95)
     Calculate the lattice sum Llm used for the Greens function between 
     two periodic planes of scatterers "i" and "j".

Changes:
GH/01.02.95 - Creation
GH/17.07.95 - Change signs
GH/18.09.02 - change summation boundaries for n1 and n2 so that they comply
              with the general case of dij != 0.

*********************************************************************/
/**
 * @file lmslsumij.c
 * @brief Multiple scattering: lattice sums between two periodic planes of atoms.
 */

#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>

#include "leed.h"

#ifdef WARNING
#define WARN_LEVEL 1000
#endif

#ifndef GEO_TOLERANCE           /* should be defined in "leed_def.h" */
#define GEO_TOLERANCE 0.0001
#endif

/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the lattice sums L(l,m) between two periodic planes of atoms.
 *
 * leed_ms_tmat_ij() multiplies them with Clebsch-Gordan coefficients. This gives the
 * Green's functions between the planes (Van Hove and Tong,
 * "Surface Crystallography by LEED", p. 50, with changes). The prefactor is not the same as in
 * leed_ms_lsum_ii().
 *
 * @f[ L^+_{lm} = - 8 \pi k \, i^{l+1} \sum_{\mathbf{P}} (-1)^{l+m} \,
 *     h_l(k |\mathbf{d} + \mathbf{P}|) \, Y_{lm}(\mathbf{d} + \mathbf{P}) \,
 *     e^{- i \mathbf{k}_{in} \mathbf{P}} @f]
 * @f[ L^-_{lm} = - 8 \pi k \, i^{l+1} \sum_{\mathbf{P}} (-1)^m \,
 *     h_l(k |\mathbf{d} + \mathbf{P}|) \, Y_{lm}(\mathbf{d} + \mathbf{P}) \,
 *     e^{+ i \mathbf{k}_{in} \mathbf{P}} @f]
 *
 * with d = @p d_ij, the lattice vectors P, the spherical Hankel functions of the
 * first kind @f$ h_l @f$ and the complex k = k_r + i k_i.
 *
 * @f$ L^- @f$ is the sum for -d. If P is a lattice vector, -P is one too. Therefore
 * both sums are calculated in the same loop with
 *
 * - @f$ Y_{lm}(-\mathbf{d} - \mathbf{P}) = (-1)^l Y_{lm}(\mathbf{d} + \mathbf{P}) @f$
 * - @f$ h_l(k |-\mathbf{d} - \mathbf{P}|) = h_l(k |\mathbf{d} + \mathbf{P}|) @f$
 *
 * <b>Radius of the summation:</b> The sum ends where the amplitude of the waves is
 * smaller than epsilon: @f$ r_m = - \ln(\epsilon) / k_i @f$. All points
 * @f$ \mathbf{d} + n_1 \mathbf{a}_1 + n_2 \mathbf{a}_2 @f$ up to this radius fulfil
 *
 * @f[ r_m^2 \ge n_1^2 f_1 + n_2^2 f_2 + 2 n_1 n_2 f_{12} + 2 n_1 f_{1d} +
 *     2 n_2 f_{2d} + f_d @f]
 * @f[ f_1 = |\mathbf{a}_1|^2, \; f_2 = |\mathbf{a}_2|^2, \;
 *     f_{12} = \mathbf{a}_1 \mathbf{a}_2, \; f_{1d} = \mathbf{a}_1 \mathbf{d}, \;
 *     f_{2d} = \mathbf{a}_2 \mathbf{d}, \; f_d = |\mathbf{d}|^2 @f]
 *
 * The solution of this quadratic equation gives the limits for @f$ n_2 @f$:
 *
 * @f[ n_2 = \frac{ - (n_1 f_{12} + f_{2d}) \pm
 *     \sqrt{ (n_1 f_{12} + f_{2d})^2 - f_2 (n_1^2 f_1 + 2 n_1 f_{1d} + f_d - r_m^2) } }
 *     {f_2} @f]
 *
 * The argument of the square root must be positive, which gives the limits for
 * @f$ n_1 @f$:
 *
 * @f[ n_1 = \frac{ - f_b \pm \sqrt{f_b^2 - f_a f_c} }{f_a}, \quad
 *     f_a = f_{12}^2 - f_1 f_2, \; f_b = f_{12} f_{2d} - f_{1d} f_2, \;
 *     f_c = f_{2d}^2 - f_d f_2 + r_m^2 f_2 @f]
 *
 * Only points with @f$ |\mathbf{d} + \mathbf{P}| < r_m @f$ are included. Points near the
 * origin are left out: the function compares the SQUARE of the length with
 * GEO_TOLERANCE (1.e-3), so the limit is about 0.03 Bohr.
 *
 * @param[in,out] p_Llm_p  Lattice sum @f$ L^+ @f$ for +d_ij: column with (l_max+1)^2
 *                         elements in the natural order, i.e.
 *                         index(l,m) = l*(l+1) + m + 1, see c_ylm(). The pointer can
 *                         point to NULL for a new matrix, or to an old matrix.
 * @param[in,out] p_Llm_m  Lattice sum @f$ L^- @f$ for -d_ij, in the same way.
 * @param[in] k_r          Real part of k in 1/Bohr.
 * @param[in] k_i          Imaginary part of k (damping) in 1/Bohr, must be positive.
 * @param[in] k_in         Parallel component of the beam: k_in[1] = x, k_in[2] = y.
 *                         It must be the same as in leed_ms_lsum_ii().
 * @param[in] a            Lattice vectors of the planes in Bohr: a[1] = a1_x,
 *                         a[2] = a2_x, a[3] = a1_y, a[4] = a2_y.
 * @param[in] d_ij         Vector between the origins of the two planes in Bohr;
 *                         x = 1, y = 2, z = 3. leed_ms_compl_nd() uses
 *                         @f$ \mathbf{r}_j - \mathbf{r}_i @f$: @f$ L^+ @f$ is then
 *                         for the waves from plane i to plane j, @f$ L^- @f$ for those
 *                         from j to i.
 * @param[in] l_max        Largest l of the lattice sums. This is twice the largest l
 *                         of the scattering matrix.
 * @param[in] epsilon      If less than 1: smallest amplitude of the waves, see above.
 *                         Otherwise: radius of the summation in Bohr.
 *
 * @retval 1 if o.k.
 * @retval 0 if k_i is not positive (only if EXIT_ON_ERROR is not defined; otherwise
 *           the program ends).
 *
 * @ingroup leed_fn_scatter
 */
int leed_ms_lsum_ij ( mat *p_Llm_p, mat *p_Llm_m, 
                 real k_r, real k_i, real *k_in, 
                 real *a, real *d_ij, 
                 int l_max, real epsilon )
{
int l,m;                       /* quantum numbers l,m */
int off;                       /* offset in the arrays Ylm and Llm */
int iaux;

int n1, n1_min, n1_max;        /* counters for lattice vectors */
int n2, n2_min, n2_max;

real f1, f2, f12;              /* factors used in determining n1, n2 */
real f1d, f2d, fd;
real fa, fb, fc;

real r_x, r_y, r_z;                /* lattice vectors between the planes */
real p0_x, p0_y, p_x, p_y;          /* lattice vectors in the plane */
real r_max, r_abs, r_phi;
real a1_x, a1_y, a2_x, a2_y;        /* basic lattice vectors */

real faux_r, faux_i;
real fauxp_r, fauxp_i;
real fauxm_r, fauxm_i;
real exp_ikp_i, exp_ikp_r;

mat Llm_p, Llm_m;              /* lattice sums */
mat Hl;                        /* Hankel function */
mat Ylm;                       /* spherical harmonics */
mat pref;                      /* -8*PI * i^(l+1) */

Hl = Ylm = pref = NULL;

Llm_p = *p_Llm_p;
Llm_m = *p_Llm_m;

/*
  Check arguments: k_i
*/

 if( k_i <= 0.)                /* no convergence */
 {
#ifdef ERROR
   fprintf(STDERR," *** error (leed_ms_lsum_ij): damping too small: k_i = %.2e\n",
           k_i);
#endif

#ifdef EXIT_ON_ERROR
   leed_exit(1);
#else
   return(0);
#endif
 }

/*
  Allocate memory for Llm_p and Llm_m (and preset all Llm_p with zero).
*/
 iaux = (l_max + 1)*(l_max + 1);
 *p_Llm_p = Llm_p = matalloc( *p_Llm_p, iaux, 1, NUM_COMPLEX );
 *p_Llm_m = Llm_m = matalloc( *p_Llm_m, iaux, 1, NUM_COMPLEX );

/*
  Allocate memory for pref (and preset all Llm_p with zero).
  pref(l+1) = -8 * PI * k_0 * i^(l+1)
  (k_0 = k_r + ik_i)
*/
 iaux = l_max + 1;
 pref = matalloc( pref, iaux, 1, NUM_COMPLEX );
 
 pref->rel[0] = - 8*PI*k_r;
 pref->iel[0] = - 8*PI*k_i;
 for(l = 1; l <= iaux; l ++)
 {
    pref->rel[l] = -pref->iel[l-1];
    pref->iel[l] =  pref->rel[l-1];
 }

/*
  Quantities used to calculate the cut off radius and counters:
*/

 if (epsilon < 1.) r_max = - log(epsilon) / k_i;
 else              r_max = epsilon;

#ifdef WARNING
 if( r_max > WARN_LEVEL)    /* poor convergence */
   fprintf(STDWAR,
     " *** warning (leed_ms_lsum_ij): damping very weak: k_i = %.2e, eps = %.2e\n",
     k_i, epsilon);
#endif

 r_max *= r_max;

 a1_x = a[1]; a1_y = a[3];
 a2_x = a[2]; a2_y = a[4];

/* quantities used to determine the boundaries for counters */
 f1  = a1_x*a1_x + a1_y*a1_y;
 f2  = a2_x*a2_x + a2_y*a2_y;
 f12 = a1_x*a2_x + a1_y*a2_y;
 f1d = a1_x*d_ij[1] + a1_y*d_ij[2];
 f2d = a2_x*d_ij[1] + a2_y*d_ij[2];
 fd  = d_ij[1]*d_ij[1] + d_ij[2]*d_ij[2] + d_ij[3]*d_ij[3];

#ifdef CONTROL
 fprintf(STDCTR,
   "(leed_ms_lsum_ij): a1  = (%.3f,%.3f) A, a2  =  (%.3f,%.3f) A\n", 
     a1_x*BOHR, a1_y*BOHR, a2_x*BOHR, a2_y*BOHR);
 fprintf(STDCTR,
   "              d_ij = (%7.3f,%7.3f,%7.3f) A\n", 
     d_ij[1]*BOHR, d_ij[2]*BOHR, d_ij[3]*BOHR);
 fprintf(STDCTR,
   "              k_in = (%7.3f,%7.3f) A^-1\n", k_in[1]/BOHR, k_in[2]/BOHR);
 fprintf(STDCTR,
   "              eps = %7.5f, k_i = %7.4f A^-1, r_max = %7.3f A\n",
    epsilon, k_i/BOHR, R_sqrt(r_max)*BOHR);
#endif

   
/************************************************************************ 
  Summation over lattice points r = n1*a1 + n2*a2 +/- dij
  k_in != 0, d_ij[3] != 0: General case
************************************************************************/
  
 {
/*
     n1_max/min = -fb/fa +/- sqrt( fb^2 - fafc)/fa

     fa = (f12^2 - f1*f2)
     fb = (f12*f2d - f1d*f2)
     fc = (f2d^2 - fd*f2 + r_max*f2)
*/

   fa = f12 * f12 - f1 * f2;                     /* fa is always < 0. */
   fb = f12*f2d - f1d*f2;
   fc = f2d * f2d - f2 * fd + f2 * r_max;

   faux_i =  fb * fb - fa * fc;
   if (faux_i > 0.) 
     faux_i = R_sqrt( fb * fb - fa * fc ) / fa;
   else 
     faux_i = 0.;                                /* faux_i always <= 0. */

   faux_r = -fb / fa;

   n1_min = (int) R_nint(faux_r + faux_i);
   n1_max = (int) R_nint(faux_r - faux_i);

#ifdef CONTROL
       fprintf(STDCTR, "faux: %f, %f n1_min = %d, n1_max = %d\n", 
               faux_r, faux_i, n1_min, n1_max);
#endif

   for ( p0_x = n1_min*a1_x, p0_y = n1_min*a1_y,
         n1 = n1_min; n1 <= n1_max; n1 ++,
         p0_x += a1_x, p0_y += a1_y)
   {

/*
     n2_max/min = -(n1*f12 + f2d)/f2 +/- 
            sqrt( (n1*f12 - f2d)^2 - f2*(n1^2*f1 + 2n1*f1d + fd - r_max) )/f2 
*/

     fb = n1*f12 + f2d;
     fc = f1*n1*n1 + 2*f1d*n1 + fd - r_max;

     faux_r = -fb/f2;
     faux_i = fb*fb - f2*fc;
     if (faux_i > 0.) faux_i = R_sqrt(faux_i) / f2;
     else             faux_i = 0.;     /* n1 was rounded beyond the cut off */

     n2_min = (int) R_nint(faux_r - faux_i);
     n2_max = (int) R_nint(faux_r + faux_i);

#ifdef CONTROL
       fprintf(STDCTR, "n1 = %3d,\tn2_min = %3d,\tn2_max = %3d\n", n1, n2_min, n2_max);
#endif

     for ( p_x = p0_x + (n2_min+0)*a2_x, p_y = p0_y + (n2_min+0)*a2_y,
           n2 = n2_min; n2 <= n2_max; n2 ++,
           p_x += a2_x, p_y += a2_y)
     {
       r_x = +d_ij[1] + p_x;
       r_y = +d_ij[2] + p_y;
       r_z = +d_ij[3];
       r_abs = SQUARE(r_x) + SQUARE(r_y) + SQUARE(r_z);

     /* 
        Make sure, r is inside the radius (r_max is square of the max. 
        radius) and the origin is not included in the summation. 
     */
       
#ifdef CONTROL_X
       fprintf(STDCTR, "r_abs = %e, r_max = %e, ", r_abs, r_max);
       fprintf(STDCTR, "n1_max = %d, n2_min = %d, n2_max = %d\n", 
                        n1_max, n2_min, n2_max);
#endif

       if ( (r_abs < r_max) && (r_abs > GEO_TOLERANCE ) )
       {
         r_abs = R_sqrt(r_abs);
         Hl = c_hank1 ( Hl, k_r*r_abs, k_i*r_abs, l_max);

       /* 
          Prepare arguments for Ylm:
            cos(theta) = r_z/r_abs
            phi = arctan(r_y/r_x)
       */
         r_phi = R_atan2(r_y, r_x);
         Ylm = r_ylm(Ylm, r_z/r_abs, r_phi, l_max);

       /* Prepare prefactor exp(-ikP) */
         faux_r = +k_in[1]*p_x + k_in[2]*p_y;
         cri_expi(&exp_ikp_r, &exp_ikp_i, -faux_r, 0.); /* exp(-i*k_in*p) */
       
       /* 
         loops over l and m:
       */
         for(l = 0; l <= l_max; l++ )
         {
           off = l*(l+1) + 1;
  
       /* 
         calculate m-independent prefactors: 
          (-1)^l * -8PI * (i)^(l+1) * Hl * exp(-ikP)  for Llm_p
                   -8PI * (i)^(l+1) * Hl * exp(+ikP)  for Llm_m
       */
           cri_mul(&faux_r, &faux_i, pref->rel[l+1], pref->iel[l+1], 
                   Hl->rel[l+1], Hl->iel[l+1]);

           cri_mul(&fauxp_r, &fauxp_i, faux_r, faux_i, 
                   exp_ikp_r, +exp_ikp_i);              /* for Llm_p */

/*
           faux_r *= M1P(l);
           faux_i *= M1P(l);
*/
           cri_mul(&fauxm_r, &fauxm_i, faux_r, faux_i,
                   exp_ikp_r, -exp_ikp_i);              /* for Llm_m */

           
           for(m = -l; m <= l; m ++)
           {
           /* Hl * exp(-ikp) * Ylm  */
             cri_mul(&faux_r, &faux_i, Ylm->rel[off+m], Ylm->iel[off+m],
                     fauxp_r, fauxp_i);
             Llm_p->rel[off + m] += faux_r*M1P(l+m);
             Llm_p->iel[off + m] += faux_i*M1P(l+m);

             cri_mul(&faux_r, &faux_i, Ylm->rel[off+m], Ylm->iel[off+m],
                     fauxm_r, fauxm_i);
             Llm_m->rel[off + m] += faux_r*M1P(m);
             Llm_m->iel[off + m] += faux_i*M1P(m);
           }  /* m */
         }    /* l */
       }    /* if r < r_max */
     }  /* lattice vectors a2 */
   }    /* lattice vectors a1 */
 }  /* end of k_in != 0 */

 matfree(pref);
 matfree(Hl);
 matfree(Ylm);

 return(1);

} /* end of function leed_ms_lsum_ij */

/*======================================================================*/
/*======================================================================*/
