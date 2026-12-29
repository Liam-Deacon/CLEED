/********************************************************************
 GH/30.08.95
 file contains function:

   int cr_lorentz( struct rfivcur *iv_cur, real vi, char *ctr)

  Sort IV curves according to the energy and check if the
  energy values are equidistant.

Changes:
GH/02.10.92 - Creation
GH/30.08.95 - Adaption to CRFAC
********************************************************************/
/*
#define CONTROL
*/

#include <stdio.h>
#include <math.h>

#include "crfac.h"          /* specific definitions etc. */

/* Join points of a sorted curve which have the same energy, e.g. if two measurements were written into one file: otherwise
   they have the wrong weight when the curve is smoothed, and there is no spline through them. Returns the new length. */
static int join_points(struct crelist *list, int leng, const char *curve)
{
int i, k, n;
int n_joined = 0, n_different = 0;

 for(i = 0, n = 0; i < leng; i = k, n++)
 {
   real sum = list[i].intens;
   int different = 0;

   for(k = i+1; (k < leng) && !(list[k].energy > list[i].energy); k++)
   {
     sum += list[k].intens;
     different = different || (list[k].intens < list[i].intens) || (list[k].intens > list[i].intens);
   }
   n_joined += k - i - 1;
   n_different += different;
   list[n].energy = list[i].energy;
   list[n].intens = different ? sum / (k - i) : list[i].intens;
 }

 if(n_joined > 0)
 {
   list[n].energy = FEND_OF_LIST;
   list[n].intens = FEND_OF_LIST;
#ifdef WARNING
   fprintf(STDWAR, "* warning (cr_sort): %d points of the %s curve have the same energy as another one",
           n_joined, curve);
   if(n_different > 0) fprintf(STDWAR, ", with different intensities at %d energies: the average is used", n_different);
   fprintf(STDWAR, "\n");
#endif
 }
 return(n);
}

int cr_sort( struct crivcur *iv_cur)

/*********************************************************************
 Sort experimental and theoretical IV curves according to their 
 energy, join points with the same energy, and check if the energy values
 are equidistant.

 parameters: iv_cur: data structure containing all essential data
	     such as theor. IV curves. The theoretical IV curves
	     wiil be modified after return.

 return value: 1, if successful.
	       I_FAIL, if failed.
*********************************************************************/
{
int i, j;

real f_aux;

/*********************************************************************
 First: sort theoretical data according to energy values
*********************************************************************/
 for (i = 0; i< iv_cur->the_leng-1; i++)
 {
  for (j = i+1; j< iv_cur->the_leng; j++)
  {
   if(iv_cur->the_list[j].energy < iv_cur->the_list[i].energy)
   {
    /* exchange energy values */
    f_aux = iv_cur->the_list[i].energy;
    iv_cur->the_list[i].energy = iv_cur->the_list[j].energy;
    iv_cur->the_list[j].energy = f_aux;

    /* exchange intensities */
    f_aux = iv_cur->the_list[i].intens;
    iv_cur->the_list[i].intens = iv_cur->the_list[j].intens;
    iv_cur->the_list[j].intens = f_aux;
   }
  }

#ifdef CONTROL
  fprintf(STDCTR,"(cr_sort): %.1f\n", iv_cur->the_list[i].energy);
#endif
 }

 iv_cur->the_leng = join_points(iv_cur->the_list, iv_cur->the_leng, "theoretical");

/*
 check equidistance
*/
 for (i = 1, iv_cur->the_equidist = 1; i< iv_cur->the_leng-1; i++)
 {
  if (R_fabs ((2*iv_cur->the_list[i].energy - 
	      iv_cur->the_list[i+1].energy - iv_cur->the_list[i-1].energy) ) 
      >  ENG_TOLERANCE ) 
  {
   iv_cur->the_equidist = 0;
  }
 }

#ifdef CONTROL /* print control output if required */
  if(iv_cur->the_equidist)
   fprintf(STDCTR,"(cr_tsort): theor. IV curve is equidistant\n");
  else
   fprintf(STDCTR,"(cr_tsort): theor. IV curve is not equidistant\n");
#endif

 if (iv_cur->the_leng > 0)                      /* 0: a beam which does not exist */
 {
   iv_cur->the_first_eng = iv_cur->the_list[0].energy;
   iv_cur->the_last_eng = iv_cur->the_list[iv_cur->the_leng - 1].energy;
 }
 iv_cur->the_sort = 1;

/*********************************************************************
 Now: sort experimental data according to energy values
*********************************************************************/

 for (i = 0; i< iv_cur->exp_leng-1; i++)
 {
  for (j = i+1; j< iv_cur->exp_leng; j++)
  {
   if(iv_cur->exp_list[j].energy < iv_cur->exp_list[i].energy)
   {
    /* exchange energy values */
    f_aux = iv_cur->exp_list[i].energy;
    iv_cur->exp_list[i].energy = iv_cur->exp_list[j].energy;
    iv_cur->exp_list[j].energy = f_aux;

    /* exchange intensities */
    f_aux = iv_cur->exp_list[i].intens;
    iv_cur->exp_list[i].intens = iv_cur->exp_list[j].intens;
    iv_cur->exp_list[j].intens = f_aux;
#ifdef CONTROL
    fprintf(STDCTR,"(cr_tsort): %i - %i - %f\n", i, j, f_aux);
#endif
   }
  }

#ifdef CONTROL
  fprintf(STDCTR,"(cr_sort): %.1f\n", iv_cur->exp_list[i].energy);
#endif
 }

 iv_cur->exp_leng = join_points(iv_cur->exp_list, iv_cur->exp_leng, "measured");

/*
 check equidistance
*/
 for (i = 1, iv_cur->exp_equidist = 1; i< iv_cur->exp_leng-1; i++)
 {
  if (R_fabs ((2*iv_cur->exp_list[i].energy - 
	      iv_cur->exp_list[i+1].energy - iv_cur->exp_list[i-1].energy) ) 
      >  ENG_TOLERANCE ) 
  {
   iv_cur->exp_equidist = 0;
  }
 }

#ifdef CONTROL /* print control output if required */
  if(iv_cur->exp_equidist)
   fprintf(STDCTR,"(cr_tsort): experimental. IV curve is equidistant\n");
  else
   fprintf(STDCTR,"(cr_tsort): experimental. IV curve is not equidistant\n");
#endif

 iv_cur->exp_first_eng = iv_cur->exp_list[0].energy;
 iv_cur->exp_last_eng = iv_cur->exp_list[iv_cur->exp_leng - 1].energy;
 iv_cur->exp_sort = 1;

 return (1);
}
