/*********************************************************************
  GH/26.08.94 
  file contains function:

  leed_beam_set

*********************************************************************/
/**
 * @file lbmset.c
 * @brief Beams: one beam set.
 */

#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>
#include <string.h>
#include "leed.h"


/*======================================================================*/

/**
 * @brief Copy the beams which belong to one beam set into a new list.
 *
 * The bulk does not couple beams of different sets. Therefore its reflection matrix
 * is calculated for each set separately.
 *
 * @param[in,out] p_beams_out  Address of the pointer to the list of the beams of the
 *                          set. If the pointer is NULL, a new list is allocated.
 *                          Otherwise the memory of the old list is used again. The
 *                          caller frees the list with free(). The list ends with an
 *                          element with @c k_par = F_END_OF_LIST.
 * @param[in] beams_in      List of beams with the same end mark, for example from
 *                          leed_beam_get_selection().
 * @param[in] set           Number of the beam set.
 *
 * @return Number of beams in the new list. The program ends if there is no memory.
 *
 * @ingroup leed_fn_beams
 */
int leed_beam_set(leed_beam_t ** p_beams_out, leed_beam_t * beams_in, int set)
{
int i_beams_in, i_beams_out;
int n_beams_out;

leed_beam_t *beams_out;

/************************************************************************
  Check input array beams_in for max. number of beams
  and allocate memory for the beam list p_beams_out.
*************************************************************************/

 for( i_beams_in = 0, n_beams_out = 0; 
      ! IS_EQUAL_REAL((beams_in + i_beams_in)->k_par, F_END_OF_LIST); 
      i_beams_in ++) 
   if( (beams_in + i_beams_in)->set == set) n_beams_out ++;

 n_beams_out ++;

 if (*p_beams_out == NULL)
   beams_out = *p_beams_out = (leed_beam_t *)
                 calloc(n_beams_out, sizeof(leed_beam_t));
 else
   beams_out = *p_beams_out = (leed_beam_t *)
                 realloc(*p_beams_out, n_beams_out*sizeof(leed_beam_t));

 if(beams_out == NULL)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (leed_beam_set): allocation error.\n");
#endif
   leed_exit(1);
 }

/*********************************************************
  Copy those beams in list beams_in which belong to the required beam
  set into list beams_out.
  - loop over beam indices.
*********************************************************/ 
 
#ifdef CONTROL
 fprintf(STDCTR,"(leed_beam_set): %d beams in beam set %d:\n", n_beams_out-1, set);
#endif

 i_beams_out = 0;
 for(i_beams_in = 0; 
     ! IS_EQUAL_REAL((beams_in + i_beams_in)->k_par, F_END_OF_LIST); 
     i_beams_in ++)
 {
   if( (beams_in + i_beams_in)->set == set)
   {
     memcpy( beams_out+i_beams_out, beams_in+i_beams_in, 
             sizeof(leed_beam_t) );

#ifdef CONTROL

 fprintf(STDCTR,"beam%3d [set%d]: (%6.2f, %6.2f)\n", i_beams_out, 
    (beams_out + i_beams_out)->set,
    (beams_out + i_beams_out)->ind_1, (beams_out + i_beams_out)->ind_2);
#endif
     i_beams_out ++;
   } /* if */
 }

/*
  Set k_par of the last element of the list to the terminating value.
*/
 (beams_out + i_beams_out)->k_par = F_END_OF_LIST;

 return(i_beams_out);
}  /* end of function leed_beam_set */

/*======================================================================*/
