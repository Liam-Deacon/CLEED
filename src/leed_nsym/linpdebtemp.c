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
/**
 * @file linpdebtemp.c
 * @brief Input: thermal vibrations from the Debye temperature.
 */

#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>

#include "leed.h"

#ifndef PREF_DEBWAL
#define PREF_DEBWAL 1559.04170632481439  /* prefactor for the evaluation
                                            of <dr^2> from temperature
                                            and Debye temperature */
#endif

/********************************************************************/

#define N_STEPS 1000              /* for the integral: relative error below 1e-6 */

/**
 * @brief Calculate the mean square displacement of an atom from the Debye
 * temperature, the mass and the temperature.
 *
 * Debye model:
 *
 * @f[ \langle r^2 \rangle = \frac{9 \hbar^2}{m k_B T_D} \left[ \frac{1}{4} +
 *     \left( \frac{T}{T_D} \right)^2 \int_0^{T_D/T} \frac{x}{e^x - 1} dx
 *     \right] @f]
 *
 * Equations 27 and 28 on page 30 of Van Hove and Tong,
 * "Surface Crystallography by LEED", are the limits of this formula for low and high temperatures.
 *
 * @f$ \langle r^2 \rangle = \langle x^2 \rangle + \langle y^2 \rangle +
 * \langle z^2 \rangle @f$ is the total mean square displacement. There is no other
 * factor (see tests/test_debye.c).
 *
 * @param[in] deb_temp  Debye temperature in K.
 * @param[in] mass      Mass of the atom in atomic mass units.
 * @param[in] temp      Temperature in K.
 *
 * @return Mean square displacement in Bohr^2.
 * @retval -1. if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *             program ends).
 *
 * @note Also used by the search program.
 *
 * @ingroup leed_fn_input
 */
real leed_inp_debye_temp(real deb_temp, real mass, real temp)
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
