/********************************************************************
GH/29.08.95
file contains function:

   real cr_rp( const real *eng, const real *e_int, const real *t_int, real vi)

Calculate Pendry's R-factor

Changes:
GH/06.10.92 - Creation
GH/29.08.95 - adjust to crfac format.
  
********************************************************************/
/*
#define CONTROL
*/

#include <stdio.h>
#include <math.h>          /* needed for sqrt */

#include "crfac.h"          /* specific definitions etc. */


/* Y = L/(1 + L^2 vi^2) with L = I'/I between two points, multiplied by I^2:
   the intensity may be 0. Y is 0 where the beam has neither intensity nor
   slope. */
static real y_function(real i_1, real i_2, real e_step, real vi)
{
 real intens = 0.5 * (i_1 + i_2);
 real slope  = (i_2 - i_1) / e_step;
 real norm   = SQUARE(intens) + SQUARE(vi*slope);

 return( (norm > 0.) ? intens*slope / norm : 0. );
}

real cr_rp( const real *eng, const real *e_int, const real *t_int, real vi)

/********************************************************************
 compute Pendry's R-factor:

INPUT:

  real *eng, *e_int, *t_int - (input) lists containing energies, expt.
             and theoretical intensities, respectively, in the same order.
             At least eng must be terminated by F_END_OF_LIST. F_GAP is
             between two parts of the range which do not touch.

  real vi - (input) imaginary part of the optical potential.

DESIGN:

  Rp = S(Ye - Yt)^2 / S(Ye^2 + Yt^2)

RETURN VALUE: 
  Rp, if successful.
  F_FAIL, if both curves are constant.

********************************************************************/
{
int i_eng;
real rf_sum, exp_y_sum, the_y_sum;
real Y_exp, Y_the, e_step;

/* 
 compute integrals
*/

 exp_y_sum = 0.;
 the_y_sum = 0.;
 rf_sum = 0.;
 for(i_eng = 1; 
     ! IS_EQUAL_REAL(eng[i_eng], F_END_OF_LIST); i_eng ++)
 {
  if(IS_EQUAL_REAL(eng[i_eng], F_GAP) || IS_EQUAL_REAL(eng[i_eng-1], F_GAP)) continue;
  e_step = eng[i_eng] - eng[i_eng-1];

/* theoretical Y function */
  Y_the = y_function(t_int[i_eng-1], t_int[i_eng], e_step, vi);
  the_y_sum += SQUARE(Y_the)*e_step;

/* experimental Y function */
  Y_exp = y_function(e_int[i_eng-1], e_int[i_eng], e_step, vi);
  exp_y_sum += SQUARE(Y_exp)*e_step;

/* compute R-factor sum */
  rf_sum += SQUARE(Y_the - Y_exp)*e_step;
 }

#ifdef CONTROL
  fprintf(STDCTR, "(cr_rp): exp_sum: %f the_sum: %f rf_sum: %f\n", 
	 exp_y_sum, the_y_sum, rf_sum);
#endif

/* 
   Divide rf_sum by the normalizing factor (exp_y_sum + the_y_sum)
   and return result. There is no result for two constant curves.
*/
 if(IS_EQUAL_REAL(exp_y_sum + the_y_sum, 0.)) return (F_FAIL);
 rf_sum /= (exp_y_sum + the_y_sum);
 return (rf_sum);
}
