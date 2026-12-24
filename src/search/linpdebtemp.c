/*********************************************************************
GH/28.09.00 
  file contains function:

  leed_inp_debye_temp
 
!!!
!!! This function is used in CLEED and in CSEARCH
!!!

Changes:

GH/27.09.00 - bug fix in Debye Waller-Temp input
*********************************************************************/

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>

#include "leed.h"

#define WARNING
#define ERROR

#define EXIT_ON_ERROR

#define PREF_DEBWAL 1559.04170632481439  /* prefactor for the evaluation
                                            of <dr^2> from temperature
                                            and Debye temperature */

/********************************************************************/

#define N_STEPS 1000              /* for the integral: relative error below 1e-6 */

real leed_inp_debye_temp(real deb_temp, real mass, real temp)

/*********************************************************************

  Calculate mean square displacement <dr^2> from Debye temperature,
  mass and temperature.

  INPUT

  real deb_temp  - Debye temperature in K
  real mass      - mass in amu
  real temp      - temperature in K

DESIGN

  Debye model (VHT p.30, equations 27/28 are its limits for small and large T):

    <r^2> = 9/(m*k_B*T_D) * ( 1/4 + (T/T_D)^2 * Integral x/(exp(x)-1) dx )
                                                  from x = 0 to T_D/T
    (PREF_DEBWAL m= 9/(m*k_B) )
    <r^2> = <x^2> + <y^2> + <z^2> is the mean square displacement; there is no
    other factor (tests/test_debye.c).

  FUNCTION CALLS

  RETURN VALUES

  <dr^2>
   -1. if failed (and EXIT_ON_ERROR is not defined)

*********************************************************************/
{

real dr2;
real faux, step;              /* integral, step of x */
int i;


/*********************************************************************
 Check parameters
*********************************************************************/

 if (deb_temp <= 0.) 
 {
#ifdef ERROR
   fprintf(STDERR, 
           "*** error (leed_inp_debye_temp): wrong value for Debye temperature: %f\n",             deb_temp);
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(-1.);
#endif
 }

 if (mass <= 0.)
 {
#ifdef ERROR
   fprintf(STDERR,
           "*** error (leed_inp_debye_temp): wrong value for mass: %f\n", mass);
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(-1.);
#endif
 }

 if (temp < 0.)
 {
#ifdef ERROR
   fprintf(STDERR,
           "*** error (leed_inp_debye_temp): wrong value for temperature: %f\n", temp);
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(-1.);
#endif
 }

/*********************************************************************
 calculate dr2
*********************************************************************/

#ifdef CONTROL
 fprintf(STDCTR, "(leed_inp_debye_temp): Debye = %.1f, Mass = %.1f, Temp. = %.1f\n", 
         deb_temp, mass, temp);
#endif

/* <r^2> = 9 hbar^2/(m k_B T_D) * (1/4 + (T/T_D)^2 * Integral x/(exp(x)-1) dx) from
   x = 0 to T_D/T, as in the program debye. For x > 40, nothing is added. */
 faux = 0.;
 if(temp > 0.)
 {
   step = deb_temp / temp;
   step = ((step < 40.) ? step : 40.) / N_STEPS;
   for(i = 0; i < N_STEPS; i ++) faux += (i + 0.5) * step / expm1( (i + 0.5) * step );
   faux *= step * (temp / deb_temp) * (temp / deb_temp);
 }
 dr2 = PREF_DEBWAL / (mass * deb_temp) * (0.25 + faux);

#ifdef CONTROL
 fprintf(STDCTR, "(leed_inp_debye_temp): dr2 = %.3f dr1 = %.3f \n", 
         dr2 * BOHR * BOHR, R_sqrt(dr2)*BOHR );
#endif

 return(dr2);
}  /* end of function leed_inp_debye_temp */
