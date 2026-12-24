/*********************************************************************
  GH/03.08.94 
  file contains:

  cri_*    - basic mathematical operations for complex arguments. The
             input of arguments is done for real (*_r) and imaginary part 
             (*_i) separately; the output of the result is done by 
             pointers to the respective variables (again real and imaginary 
             part separately). The typical argument list is:
             
             void cri_<func> ( res_r, res_i, arg1_r, arg1_i [, arg2_r, argi_i] )
  
  cri_mul  - complex multiplication (04.08.94)
  cri_div  - complex division (03.08.94)
  cri_sqrt - complex square root (03.08.94)
  cri_exp  - complex exponent exp(z) (03.08.94)
  cri_expi - complex exponent exp(i*z) (03.08.94)
  cri_powi - integer exponent of i (23.08.94)
  
Changes:

GH/18.08.94 - type real instead of double
GH/30.08.97 - all functions are void delete all return statements).

*********************************************************************/
/**
 * @file cribasfun.c
 * @brief Basic operations with complex numbers.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "mat.h"

/*=====================================================================*/
/*=====================================================================*/

/**
 * @brief Product of two complex numbers: res = fac1 * fac2.
 *
 * In all functions cri_*, the real part (*_r) and the imaginary part (*_i) are
 * separate numbers. The result is written through pointers. These can point to the
 * arguments of the same call, because the arguments are passed by value.
 *
 * @param[out] res_r   Real part of the result.
 * @param[out] res_i   Imaginary part of the result.
 * @param[in]  fac1_r  Real part of the first factor.
 * @param[in]  fac1_i  Imaginary part of the first factor.
 * @param[in]  fac2_r  Real part of the second factor.
 * @param[in]  fac2_i  Imaginary part of the second factor.
 *
 * @ingroup leed_fn_complex
 */
void cri_mul(real *res_r, real *res_i,
            real fac1_r, real fac1_i, real fac2_r, real fac2_i)
{
 *res_r = fac1_r*fac2_r - fac1_i*fac2_i;
 *res_i = fac1_r*fac2_i + fac1_i*fac2_r;
}

/*=====================================================================*/
/*=====================================================================*/

/**
 * @brief Quotient of two complex numbers: res = num / den.
 *
 * Numerator and denominator are divided by the larger part of den, so that |den|^2
 * cannot overflow (R. L. Smith, Algorithm 116, Commun. ACM 5 (1962) 435).
 *
 * @param[out] res_r  Real part of the result.
 * @param[out] res_i  Imaginary part of the result.
 * @param[in]  num_r  Real part of the numerator.
 * @param[in]  num_i  Imaginary part of the numerator.
 * @param[in]  den_r  Real part of the denominator.
 * @param[in]  den_i  Imaginary part of the denominator.
 *
 * @ingroup leed_fn_complex
 */
void cri_div(real *res_r, real *res_i, 
            real num_r, real num_i, real den_r, real den_i)
{
real r, faux;
 if (R_fabs(den_r) >= R_fabs(den_i))
 {
   r = den_i/den_r;
   faux = den_r + r*den_i;
   *res_r = (num_r + r * num_i)/faux;
   *res_i = (num_i - r * num_r)/faux;
 }
 else
 {
   r = den_r/den_i;
   faux = den_i + r*den_r;
   *res_r = ( num_i + r * num_r)/faux;
   *res_i = (-num_r + r * num_i)/faux;
 }
} /* end of function cri_div */

/*=====================================================================*/
/*=====================================================================*/

/**
 * @brief Square root of a complex number: res = sqrt(arg).
 *
 * The real part of the result is not negative. For a negative real argument, the
 * result is positive imaginary. So the z component of the wave vector of an
 * evanescent beam has a positive imaginary part.
 *
 * @param[out] res_r  Real part of the result.
 * @param[out] res_i  Imaginary part of the result.
 * @param[in]  arg_r  Real part of the argument.
 * @param[in]  arg_i  Imaginary part of the argument.
 *
 * @ingroup leed_fn_complex
 */
void cri_sqrt(real *res_r, real *res_i, real arg_r, real arg_i)
{
 real larger, other;

 if (IS_EQUAL_REAL(arg_r, 0.0) && IS_EQUAL_REAL(arg_i, 0.0))
 {
   *res_i = *res_r = 0.;
   return;
 }

/*
  (u + iv)^2 = arg:  u^2 - v^2 = arg_r,  2uv = arg_i  and  u^2 + v^2 = |arg|.
  Therefore the larger one of u^2 and v^2 is (|arg| + |arg_r|)/2, a sum without
  cancellation. The other part follows from the product.
*/
 larger = R_sqrt(0.5 * (R_hypot(arg_r, arg_i) + R_fabs(arg_r)));
 other = 0.5 * arg_i / larger;

/* The sign is chosen such that the real part of the result is not negative. */
 if (arg_r > 0.0)
 {
   *res_r = larger;
   *res_i = other;
 }
 else if (arg_i < 0.)
 {
   *res_r = -other;
   *res_i = -larger;
 }
 else
 {
   *res_r = other;
   *res_i = larger;
 }
} /* end of function cri_sqrt */

/*=====================================================================*/
/*=====================================================================*/

/**
 * @brief Exponential function of a complex number: res = exp(arg).
 *
 * @param[out] res_r  Real part of the result.
 * @param[out] res_i  Imaginary part of the result.
 * @param[in]  arg_r  Real part of the argument.
 * @param[in]  arg_i  Imaginary part of the argument.
 *
 * @ingroup leed_fn_complex
 */
void cri_exp(real *res_r, real *res_i, real arg_r, real arg_i)
{
real faux;
 if (IS_EQUAL_REAL(arg_i, 0.))
 
 {
   *res_r = R_exp(arg_r);
   *res_i = 0.;
 } 
 else 
 {
   if (IS_EQUAL_REAL(arg_r, 0.))
   {
     *res_r = R_cos(arg_i);
     *res_i = R_sin(arg_i);
   }
   else
   {
     faux = R_exp(arg_r);
     *res_r = faux * R_cos(arg_i);
     *res_i = faux * R_sin(arg_i);
   }
 }
} /* end of function cri_exp */

/*=====================================================================*/
/*=====================================================================*/

/**
 * @brief Exponential function of i times a complex number: res = exp(i * arg).
 *
 * For a wave: arg is the product of the wave vector and the position.
 *
 * @param[out] res_r  Real part of the result.
 * @param[out] res_i  Imaginary part of the result.
 * @param[in]  arg_r  Real part of the argument.
 * @param[in]  arg_i  Imaginary part of the argument.
 *
 * @ingroup leed_fn_complex
 */
void cri_expi(real *res_r, real *res_i, real arg_r, real arg_i)
{
real faux;

/*
  Exchange values of arg_r and arg_i
*/

 faux = arg_i;
 arg_i = arg_r;
 arg_r = -faux;

/*
  From now on expi is identical to exp.
*/

 if (IS_EQUAL_REAL(arg_i, 0.))
 {
   *res_r = R_exp(arg_r);
   *res_i = 0.;
 }
 else
 {
   if (IS_EQUAL_REAL(arg_r, 0.))
   {
     *res_r = R_cos(arg_i);
     *res_i = R_sin(arg_i);
   }
   else
   {
     faux = R_exp(arg_r);
     *res_r = faux * R_cos(arg_i);
     *res_i = faux * R_sin(arg_i);
   }
 }
} /* end of function cri_expi */

/*=====================================================================*/
/*=====================================================================*/

/**
 * @brief Integer power of i: res = i^arg_int.
 *
 * @param[out] res_r    Real part of the result (1, 0 or -1).
 * @param[out] res_i    Imaginary part of the result (1, 0 or -1).
 * @param[in]  arg_int  Exponent, can be negative.
 *
 * @ingroup leed_fn_complex
 */
void cri_powi(real *res_r, real *res_i, int arg_int)
{
 arg_int = arg_int%4;
 switch(arg_int)
 {
   case(0):
   { *res_r = 1.;
     *res_i = 0.;
     break; }
   case(1): case(-3):
   { *res_r = 0.;
     *res_i = 1.;
     break; }
   case(2): case(-2):
   { *res_r =-1.;
     *res_i = 0.;
     break; }
   case(3): case(-1):
   { *res_r = 0.;
     *res_i =-1.;
     break; }
 }

} /* end of function cri_expi */

/*=====================================================================*/
/*=====================================================================*/
