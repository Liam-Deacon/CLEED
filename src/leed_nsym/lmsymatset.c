/*********************************************************************
  GH/21.04.95 
  file contains functions:

  leed_ms_ymat_set            (21.04.95)
     Create the transformation matrix from angular momentum space 
     into k-space (Ylm(k)) for a given beam set.

Changes:
GH/21.04.95 - copied from leed_ms_ymat

*********************************************************************/
/**
 * @file lmsymatset.c
 * @brief Multiple scattering: spherical harmonics of the beams of one beam set.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"

/*======================================================================*/
/*======================================================================*/

static mat Ylm = NULL;

/**
 * @brief As leed_ms_ymat(), but only for the beams of one beam set (not used by the
 * programs).
 *
 * @param[in,out] Ymat  Matrix for the result, or NULL.
 * @param[in] l_max     Largest quantum number l.
 * @param[in] beams     List of beams, ended by @c k_par = F_END_OF_LIST.
 * @param[in] set       Number of the beam set.
 *
 * @return Matrix with one row for each beam of the set and (l_max+1)^2 columns. It is
 *         not necessarily equal to the first argument: use the returned value.
 *
 * @warning The function only works if the set is at the start of the list. Otherwise
 *          it writes to wrong rows and to memory outside of the matrix.
 *
 * @ingroup leed_fn_scatter
 */
mat leed_ms_ymat_set ( mat Ymat, int l_max, leed_beam_t *beams, int set)
{
int ll_max;                    /* total number of (l,m) pairs */
int off;                       /* offset in the arrays Ylm and Llm */
int size;
int i_beams, n_beams;

/**************************************************************************
  Check beam list for number of beams in current set (n_beams).
**************************************************************************/
 for( i_beams = 0, n_beams = 0; 
      ! IS_EQUAL_REAL((beams + i_beams)->k_par, F_END_OF_LIST); i_beams ++) 
  {
    if((beams + i_beams)->set == set) n_beams ++;
  }

#ifdef CONTROL
   fprintf(STDCTR,"(leed_ms_ymat_set): No of beams in set %d = %d\n", set, n_beams);
#endif

/**************************************************************************
  Allocate memory for Ymat 
**************************************************************************/
 ll_max = (l_max + 1)*(l_max + 1);
 Ymat = matalloc( Ymat, n_beams, ll_max, NUM_COMPLEX );

/**************************************************************************
  Loop over k's in the current beam set:
  Calculate the sperical harmonics Ylm(k) and copy into Ymat
**************************************************************************/

 size = ll_max*sizeof(real);

 for ( i_beams = 0, off = 1; 
      ! IS_EQUAL_REAL((beams + i_beams)->k_par, F_END_OF_LIST);
       i_beams ++, off += ll_max)
 {
   if( (beams + i_beams)->set == set)
   {
#ifdef CONTROL
     fprintf(STDCTR,"(leed_ms_ymat_set): cos(th): (%.3f %.3f), phi: %.3f\n", 
             (beams+i_beams)->cth_r, 
             (beams+i_beams)->cth_i, (beams+i_beams)->phi);
#endif

     Ylm = c_ylm(Ylm, (beams+i_beams)->cth_r, (beams+i_beams)->cth_i,
                      (beams+i_beams)->phi, l_max);
     memcpy( Ymat->rel+off, Ylm->rel+1, size);
     memcpy( Ymat->iel+off, Ylm->iel+1, size);
   }
 } 

 return(Ymat);
}
/*======================================================================*/
