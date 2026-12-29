/********************************************************************
GH/07.09.95
file contains function:

   real cr_r1( const real *eng, const real *e_int, const real *t_int)

Calculate R1-factor

Changes:
  GH/01.10.92
  GH/26.10.92 - Change normalisation.
  28.12.2026  - Definition of the literature.
********************************************************************/

#include <stdio.h>
#include <math.h>          /* needed for fabs */

#include "crfac.h"          /* specific definitions etc. */

real cr_r1( const real *eng, const real *e_int, const real *t_int)

/********************************************************************
 compute R1-factor:

INPUT:

  real *eng, *e_int, *t_int - (input) lists containing energies, expt.
             and theoretical intensities, respectively, in the same order.
             At least eng must be terminated by F_END_OF_LIST. F_GAP is
             between two parts of the range which do not touch.

DESIGN:

  R1 = S|Ie - c*It| / S Ie,   c = S Ie / S It

  M. A. Van Hove et al., Surf. Sci. Rep. 19 (1993) 191, page 219. S is
  the integral over the common energies (trapezoidal rule, cr_width).
  From 1992 to 2026 the scale was on the experimental side and the
  denominator was S|It - <It>|, which is another number for each model.

RETURN VALUE: 
     R1-factor, if successful.
     F_FAIL, if one of the curves has no intensity.
********************************************************************/
{
int i_eng;
real exp_sum, the_sum;
real exp_abs, the_abs;     /* the spline can have negative values, also the sums */
real rf_sum;

/* 
 calculate integrals
*/

 exp_sum = the_sum = 0.;
 exp_abs = the_abs = 0.;

 for(i_eng = 0; 
     ! IS_EQUAL_REAL(eng[i_eng], F_END_OF_LIST); i_eng ++)
 {
   const real width = cr_width(eng, i_eng);

   exp_sum += width * e_int[i_eng];
   the_sum += width * t_int[i_eng];
   exp_abs += width * R_fabs( e_int[i_eng] );
   the_abs += width * R_fabs( t_int[i_eng] );
 }

 if( !(R_fabs(exp_sum) > I_ROUND * exp_abs) || !(R_fabs(the_sum) > I_ROUND * the_abs) ) return(F_FAIL);

/*
 calculate R-factor
*/

 rf_sum = 0.;
 for(i_eng = 0; 
     ! IS_EQUAL_REAL(eng[i_eng], F_END_OF_LIST); i_eng ++)
   rf_sum += cr_width(eng, i_eng) * R_fabs( e_int[i_eng] - (exp_sum / the_sum) * t_int[i_eng] );

 return (rf_sum/R_fabs(exp_sum));
}
