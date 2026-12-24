/*********************************************************************
  GH/15.08.94 
  file contains functions:

  leed_ms_ymat            (15.08.94)
     Create the transformation matrix from angular momentum space 
     into k-space: Ylm(k).

*********************************************************************/
/**
 * @file lmsymat.c
 * @brief Multiple scattering: spherical harmonics of all beams.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"
#include "leed_energies.h"

/*======================================================================*/
/*======================================================================*/

static LEED_THREAD_LOCAL mat Ylm = NULL;

/**
 * @brief Calculate the matrix which transforms spherical waves into plane waves:
 * @f$ Y_{lm}(\mathbf{k}^+) @f$ for all beams.
 *
 * Each row belongs to a beam, each column to a pair (l,m) in the natural order, see
 * c_ylm():
 *
 * | k / (l,m) | (0,0)   | (1,-1)    | (1,0)    | (1,1)    | (2,-2)   | ... |
 * |-----------|---------|-----------|----------|----------|----------|-----|
 * | k1        | Y00(k1) | Y1-1(k1)  | Y10(k1)  | Y11(k1)  | Y2-2(k1) | ... |
 * | k2        | Y00(k2) | Y1-1(k2)  | Y10(k2)  | Y11(k2)  | Y2-2(k2) | ... |
 * | ...       |         |           |          |          |          |     |
 *
 * @param[in,out] Ymat  Matrix for the result, or NULL.
 * @param[in] l_max     Largest quantum number l.
 * @param[in] beams     List of beams. Used: @c cth_r, @c cth_i (cosine of the angle
 *                      from the z axis, complex) and @c phi.
 * @param[in] n_beams   Number of beams.
 *
 * @return Matrix with n_beams rows and (l_max+1)^2 columns. It is not necessarily
 *         equal to the first argument: use the returned value.
 *
 * @ingroup leed_fn_scatter
 */
mat leed_ms_ymat ( mat Ymat, int l_max, leed_beam_t *beams, int n_beams)
{
int ll_max;                    /* total number of (l,m) pairs */
int off;                       /* offset in the arrays Ylm and Llm */
int size;
int i_beams;


/*
  Check arguments:
*/

/*
  Allocate memory for Ymat 
*/
 ll_max = (l_max + 1)*(l_max + 1);
 Ymat = matalloc( Ymat, n_beams, ll_max, NUM_COMPLEX );

/*
  Loop over k's:
  Calculate the sperical harmonics Ylm(k) and copy into Ymat
*/

 size = ll_max*sizeof(real);

 for (i_beams = 0, off = 1; i_beams < n_beams; i_beams ++, off += ll_max)
 {

#ifdef CONTROL
   fprintf(STDCTR,"(leed_ms_ymat): cos(th): (%.3f %.3f), phi: %.3f\n", 
           (beams+i_beams)->cth_r, 
           (beams+i_beams)->cth_i, (beams+i_beams)->phi);
#endif

   Ylm = c_ylm(Ylm, (beams+i_beams)->cth_r, (beams+i_beams)->cth_i,
                    (beams+i_beams)->phi, l_max);
   memcpy( Ymat->rel+off, Ylm->rel+1, size);
   memcpy( Ymat->iel+off, Ylm->iel+1, size);
 } 

 return(Ymat);
}
 
/*======================================================================*/
/*======================================================================*/
