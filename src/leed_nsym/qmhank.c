/*********************************************************************
  GH/09.08.94 
  file contains functions:

  r_hank1            (09.08.94)

       Calculate all Hankel functions H(1)l up to l = l_max for a given 
       real argument.

  c_hank1            (09.08.94)

       Calculate all Hankel functions H(1)l up to l = l_max for a given 
       complex argument.

  (Tested for PI/2, PI, i and -i.)

*********************************************************************/
/**
 * @file qmhank.c
 * @brief Spherical Hankel functions of the first kind.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>

#include "mat.h"
#include "qm.h"

/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the spherical Hankel functions of the first kind of a real
 * argument x for all l up to l_max.
 *
 * @f[ h_0(x) = - \frac{i}{x} e^{i x} = \frac{\sin x}{x} - i \frac{\cos x}{x}, \quad
 *     h_1(x) = h_0(x) \left( \frac{1}{x} - i \right), \quad
 *     h_l(x) = \frac{2l-1}{x} h_{l-1}(x) - h_{l-2}(x) @f]
 *
 * @param[in,out] Hl  Matrix for the result, or NULL.
 * @param[in] x       Argument, must not be 0.
 * @param[in] l_max   Largest l.
 *
 * @return Column with the functions; the index of h_l is l + 1. It is not
 *         necessarily equal to the first argument: use the returned value.
 * @retval NULL if the argument is 0 (only if EXIT_ON_ERROR is not defined;
 *              otherwise the program ends).
 *
 * @ingroup leed_fn_qm
 */
mat r_hank1 ( mat Hl, real x, int l_max )
{
int l;                        /* quantum number l */

real faux;
real z_inv;
real *ptr_r, *ptr_i;


/*
  Check arguments x and l_max
*/

 if(IS_EQUAL_REAL(x, 0.))
 {
#ifdef ERROR
   fprintf(STDERR," *** error (r_hank1): invalid argument x = 0.\n");
#endif

#ifndef EXIT_ON_ERROR
   return(NULL);
#endif

#ifdef EXIT_ON_ERROR
   leed_exit(1);
#endif
 }
 
 if (l_max < 1) l_max = 1;   /* we need at least that much storage */

/*
  Allocate memory for Hl
*/
 Hl = matalloc( Hl, (l_max+1), 1, NUM_COMPLEX );

/* Add the offset of 1 to r/ptr_i */
 ptr_r = Hl->rel+1;
 ptr_i = Hl->iel+1;

/*
  Some often used values
*/
 z_inv = 1./x;
 
/*
  H0 and H1 are calculated from the exact formula:
  H0(x) = sin(x)/x - i*cos(x)/x.
  H1(x) = H0(x) * (1/x - i).
*/
 
 /* H0(x) */
 ptr_r[0] =  z_inv * sin(x);
 ptr_i[0] = -z_inv * cos(x);

 /* H1(x) */
 cri_mul(ptr_r+1, ptr_i+1, ptr_r[0], ptr_i[0], z_inv, -1.);
 

/* 
 loop over l:

  Hl (x) = (2*l-1)/x Hl-1(x) - Hl-2(x)
*/
 for(l = 2; l <= l_max; l++ )
 {
   faux = (2*l - 1) * z_inv;
   cri_mul(ptr_r+l, ptr_i+l, faux, 0., ptr_r[l-1], ptr_i[l-1]);
   ptr_r[l] -= ptr_r[l-2];
   ptr_i[l] -= ptr_i[l-2];
 }   /* l */

 return(Hl);

} /* end of function r_hank1 */

/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the spherical Hankel functions of the first kind of a complex
 * argument z for all l up to l_max.
 *
 * @f[ h_0(z) = - \frac{i}{z} e^{i z}, \quad
 *     h_1(z) = h_0(z) \left( \frac{1}{z} - i \right), \quad
 *     h_l(z) = \frac{2l-1}{z} h_{l-1}(z) - h_{l-2}(z) @f]
 *
 * @param[in,out] Hl  Matrix for the result, or NULL.
 * @param[in] z_r     Real part of the argument.
 * @param[in] z_i     Imaginary part of the argument. z must not be 0.
 * @param[in] l_max   Largest l.
 *
 * @return Column with the functions; the index of h_l is l + 1. It is not
 *         necessarily equal to the first argument: use the returned value.
 * @retval NULL if the argument is 0 (only if EXIT_ON_ERROR is not defined;
 *              otherwise the program ends).
 *
 * @ingroup leed_fn_qm
 */
mat c_hank1 ( mat Hl, real z_r, real z_i, int l_max )
{
int l;                        /* quantum number l */

real faux_r, faux_i;
real z_inv_r, z_inv_i;
real *ptr_r, *ptr_i;


/*
  Check arguments z and l_max
*/

 if( IS_EQUAL_REAL(z_r, 0.) && IS_EQUAL_REAL(z_i, 0.) )
 {
#ifdef ERROR
   fprintf(STDERR," *** error (r_hank1): invalid argument z = (0., 0.)\n");
#endif

#ifndef EXIT_ON_ERROR
   return(NULL);
#endif

#ifdef EXIT_ON_ERROR
   leed_exit(1);
#endif
 }

 if (l_max < 1) l_max = 1;   /* we need at least that much storage */

/*
  Allocate memory for Hl
*/
 Hl = matalloc( Hl, (l_max+1), 1, NUM_COMPLEX );

/* Add the offset of 1 to r/ptr_i */
 ptr_r = Hl->rel+1;
 ptr_i = Hl->iel+1;

/*
  Some often used values
*/
 cri_div(&z_inv_r, &z_inv_i, 1., 0., z_r, z_i); 
 
/*
  H0 and H1 are calculated from the exact formula:
  H0(z) = - i/z * exp(iz).
  H1(x) = H0(x) * (1/x - i).
*/
 
 /* H0(x) */
 cri_expi(&faux_r, &faux_i, z_r, z_i);
 
 /* -i * z_inv = z_inv_i - i* z_inv_r */
 cri_mul(ptr_r  , ptr_i  , z_inv_i , -z_inv_r , faux_r, faux_i);

 /* H1(x) */
 cri_mul(ptr_r+1, ptr_i+1, ptr_r[0], ptr_i[0], z_inv_r, z_inv_i - 1.);
 

/* 
 loop over l:

  Hl (z) = (2*l-1)/z Hl-1(z) - Hl-2(z)
*/
 for(l = 2; l <= l_max; l++ )
 {
   faux_r = (2*l - 1) * z_inv_r;
   faux_i = (2*l - 1) * z_inv_i;

   cri_mul(ptr_r+l, ptr_i+l, faux_r, faux_i, ptr_r[l-1], ptr_i[l-1]);
   ptr_r[l] -= ptr_r[l-2];
   ptr_i[l] -= ptr_i[l-2];
 }   /* l */

 return(Hl);

} /* end of function c_hank1 */

/*======================================================================*/
/*======================================================================*/
