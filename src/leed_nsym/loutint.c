/*********************************************************************
  GH/11.08.95 
  file contains function:

  leed_output_int(mat Amp, leed_beam_t *beams, leed_var_t *par, FILE * outfile)

 Intensity output function

 Changes:
 
 GH/20.01.95 - Creation
 GH/11.08.95 - Minor changes

*********************************************************************/
/**
 * @file loutint.c
 * @brief Output: intensities of one energy.
 */

#include <malloc.h>
#include <stdio.h>

#include "leed.h"

#ifndef INT_TOLERANCE            /* should be defined in "leed_def.h" */
#define INT_TOLERANCE 1.e-10               /* min intensity != 0. */
#endif

/**
 * @brief Write the intensities of all beams at one energy to the results file.
 *
 * One line contains the energy in eV (in vacuum) and the intensities of all beams of
 * the list @p beams_all in the order of this list. The intensity is the square of
 * the modulus of the amplitude. It is 0 for
 * - evanescent beams,
 * - beams which are not in the list @p beams_now, and
 * - intensities below 1.e-10 (INT_TOLERANCE).
 *
 * @param[in] Amp        Amplitudes of the beams in @p beams_now, from
 *                       leed_ld_potstep0() (n x 1).
 * @param[in] beams_now  Beams which are included at the current energy, in the
 *                       order of the amplitudes.
 * @param[in] beams_all  Beams for the output, from leed_output_beam_list().
 *                       The list ends with @c k_par = F_END_OF_LIST.
 * @param[in] par        Parameters of the current energy. Used: @c eng_v.
 * @param[in] outfile    Results file.
 *
 * @return A number which is not used by the programs. It is not the number of
 *         intensities.
 *
 * @ingroup leed_fn_output
 */
int leed_output_int(mat Amp, leed_beam_t *beams_now, leed_beam_t *beams_all,
            leed_var_t *par, FILE * outfile)
{

int i_beams_now = 0, i_beams_all, i_out;

mat Int;
real k_r;

 Int = NULL;
/*********************************************************
   Calculate intensitied as the square of the moduli of the 
   amplitudes.
*********************************************************/

 Int = matsqmod(Int, Amp);

 k_r = R_sqrt(2*par->eng_v);
 
/*********************************************************
   Print intensities for non-evanescent beams
*********************************************************/

#ifdef CONTROL
 fprintf(STDCTR,"(leed_output_int):\t     beam\t  intensity\n\t\t\t== %.2f eV ==\n", 
                par->eng_v*HART);
 for (i_beams_now = 0, i_out = 0; i_beams_now < Int->rows; i_beams_now ++)
 {
   if((beams_now + i_beams_now)->k_par <= k_r)
   {
     if(Int->rel[i_beams_now + 1] > INT_TOLERANCE)
       fprintf(STDCTR,"\t\t(%5.2f,%5.2f):\t  %.4e\n",
        (beams_now + i_beams_now)->ind_1, (beams_now + i_beams_now)->ind_2,
         Int->rel[i_beams_now + 1]);
     else
       fprintf(STDCTR,"\t\t(%5.2f,%5.2f):\t   < %.0e\n",
        (beams_now + i_beams_now)->ind_1, (beams_now + i_beams_now)->ind_2, 
         INT_TOLERANCE);
     i_out ++;
   }
/*  print also evnescent beams
   else
     fprintf(STDCTR,"\t\t(%5.2f,%5.2f):\t (evanescent)\n",
             (beams_now + i_beams_now)->ind_1, (beams_now + i_beams_now)->ind_2,
             Int->rel[i_beams_now + 1]);
*/
 }
 fprintf(STDCTR,"\t\t(%d/%d)\n",i_beams_now, i_out);
#endif

#ifdef CONTROL_ALL
 fprintf(STDCTR,"\n(leed_output_int): all beams: \n");

 for (i_beams_all = 0; ! IS_EQUAL_REAL((beams_all + i_beams_all)->k_par, F_END_OF_LIST); 
      i_beams_all ++)
 {
   fprintf(STDCTR,"\t\t(%5.2f,%5.2f)\n",
   (beams_all + i_beams_all)->ind_1, (beams_all + i_beams_all)->ind_2);
 }
 fprintf(STDCTR,"\t\t(%d)\n",i_beams_all);
#endif


 fprintf(outfile,"%.2f ", par->eng_v*HART);

 for(i_beams_all = 0; 
     ! IS_EQUAL_REAL((beams_all + i_beams_all)->k_par, F_END_OF_LIST);
     i_beams_all ++)
 {
   for(i_beams_now = 0; i_beams_now < Int->rows; i_beams_now ++)
   {
     if( IS_EQUAL_REAL((beams_all+i_beams_all)->ind_1, (beams_now+i_beams_now)->ind_1) &&
         IS_EQUAL_REAL((beams_all+i_beams_all)->ind_2, (beams_now+i_beams_now)->ind_2)  )
     {
       if((beams_now + i_beams_now)->k_par <= k_r)
       {
         if(Int->rel[i_beams_now + 1] > INT_TOLERANCE)
           fprintf(outfile,"%.6e ", Int->rel[i_beams_now + 1]);
         else
           fprintf(outfile,"%.6e ",0.);
       }
       else
         fprintf(outfile,"%.6e ",0.);
       break;
     }  /* if index = index */
   }  /* for i_beams_now */

   if( i_beams_now == Int->rows) fprintf(outfile,"%.6e ",0.);
 } /* for i_beams_all */

 fprintf(outfile,"\n");

 fflush(outfile);
 return(i_beams_now);
}  /* end of function leed_output_int */
