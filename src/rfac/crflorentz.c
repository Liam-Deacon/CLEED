/********************************************************************
 GH/25.08.95
 file contains function:

   int cr_lorentz( struct rfivcur *iv_cur, real vi, char *ctr)

Do a Lorentzian smooth for experimental or theoretiacl IV curves 

Changes:
  GH/05.10.92
********************************************************************/
#define ERROR

#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>

#include "crfac.h"          /* specific definitions etc. */

#define  EPSILON   0.001    /* determines the integration range 
                               for smooth */

static int smooth_list(struct crelist *list, int leng, real vi)

/********************************************************************
 Replace the intensities of one curve by the average over their
 neighbours. The same function is used for both curves, otherwise the
 R factor of identical curves would not be 0.

 The weight of a neighbour is dE vi / [(E-E')^2 + vi^2], where dE is the
 half distance between the energies on both sides of E'. Points outside the
 range do not count, neither with their intensity nor in dE.
********************************************************************/
{
int i, j, lo, hi;
real range, weight, sum, norm;
real *old;

 if(leng < 2) return(I_FAIL);

/* the list is sorted */
 if( !(list[leng-1].energy > list[0].energy) )
 {
#ifdef ERROR
   fprintf(STDERR,"*** error (cr_lorentz): all energies are equal\n");
#endif
   return(I_FAIL);
 }

/* Leave out weights below EPSILON (relative to the point itself) */
 range = vi * R_sqrt(1./EPSILON - 1.);

 old = (real *)malloc(leng * sizeof(real));
 if(old == NULL)
 {
#ifdef ERROR
   fprintf(STDERR,"*** error (cr_lorentz): allocation error\n");
#endif
   return(I_NO_MEMORY);
 }
 for(i = 0; i < leng; i++) old[i] = list[i].intens;

 for(i = 0; i < leng; i++)
 {
/* points lo ... hi within the range */
   for(lo = i; (lo > 0) && (list[i].energy - list[lo-1].energy <= range); lo --) { ; }
   for(hi = i; (hi < leng-1) && (list[hi+1].energy - list[i].energy <= range); hi ++) { ; }
   if(lo == hi) continue;

   sum = norm = 0.;
   for(j = lo; j <= hi; j++)
   {
     weight = vi / (SQUARE(list[j].energy - list[i].energy) + SQUARE(vi));
     if(j == lo)      weight *= list[j+1].energy - list[j].energy;
     else if(j == hi) weight *= list[j].energy - list[j-1].energy;
     else             weight *= (list[j+1].energy - list[j-1].energy) / 2.;
     sum  += weight * old[j];
     norm += weight;
   }
   if(norm > 0.) list[i].intens = sum / norm;
 }

 free(old);
 return(1);
}

int cr_lorentz( struct crivcur *iv_cur, real vi, char *ctr)

/********************************************************************
 Do a Lorentzian smooth for experimental or theoretiacl IV curve
 (equidistant or not):

          I(E') = c * S { I(E')* vi dE /[(E-E')^2 + vi^2] } .

	  c = 1/ S { vi dE /[(E-E')^2 + vi^2] }.
 
 If the IV curve is not sorted yet (iv_cur->the/exp_sort = 0), the 
 routine cr_(t)sort will be called to perform sorting.

 parameters: iv_cur: data structure containing all essential data
	     such as theor. IV curves. The theoretical IV curves
	     wiil be modified after return.

	     vi: width of Lorentzian.

	     ctr: "t" - smooth theoretical data.
	          "e" - smooth experimental data.

 return value: 1, if successful.
	       I_FAIL, if failed.
	       I_NO_MEMORY, if there is not enough memory.
********************************************************************/

{
 int ok;
 int the = (ctr[0] == 't');
 struct crelist *list;
 int leng;

 if( (ctr[0] != 't') && (ctr[0] != 'e') ) return(I_FAIL);

/* First check if vi is nonzero */
 if (vi < ENG_TOLERANCE)
 {
#ifdef ERROR
  fprintf(STDERR,"*** error (cr_lorentz): Vi is too small\n");
#endif
  return(I_FAIL);
 }

/* Sort IV curve if not yet done */
 if( (!iv_cur->the_sort) || (!iv_cur->exp_sort) )
   cr_sort(iv_cur);

 list = the ? iv_cur->the_list : iv_cur->exp_list;
 leng = the ? iv_cur->the_leng : iv_cur->exp_leng;

 ok = smooth_list(list, leng, vi);
 if(ok != 1) return(ok);

 if(the) iv_cur->the_smooth = SM_LORENTZ;
 else    iv_cur->exp_smooth = SM_LORENTZ;

 return (1);
}
