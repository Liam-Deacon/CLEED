/*********************************************************************
  GH/06.04.95 
  file contains functions:

  leed_ms_ymmat            (06.04.95)
     Create the transformation matrix from angular momentum space 
     into k-space: Ylm(k-).
 Changes:
GH/06.04.95 - Creation - copied from leed_ms_ymat.

*********************************************************************/
/**
 * @file lmsymmat.c
 * @brief Multiple scattering: spherical harmonics of all beams for the opposite direction.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"

/*======================================================================*/
/*======================================================================*/

/**
 * @brief As leed_ms_ymat(), but for the direction of -z:
 * @f$ Y_{lm}(\mathbf{k}^-) @f$ (not used by the programs).
 *
 * @param[in,out] Ymat  Matrix for the result, or NULL.
 * @param[in] l_max     Largest quantum number l.
 * @param[in] beams     List of beams. Used: @c cth_r, @c cth_i and @c phi.
 * @param[in] n_beams   Number of beams.
 *
 * @return Matrix with n_beams rows and (l_max+1)^2 columns, see leed_ms_ymat(). It is
 *         not necessarily equal to the first argument: use the returned value.
 *
 * @see leed_ms_yp_ym() calculates the same matrix from that of leed_ms_ymat().
 *
 * @ingroup leed_fn_scatter
 */
mat leed_ms_ymmat ( mat Ymat, int l_max, leed_beam_t *beams, int n_beams)
{
int ll_max;                    /* total number of (l,m) pairs */
int off;                       /* offset in the arrays Ylm and Llm */
int size;
int i_beams;

mat Ylm;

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

 Ylm = NULL;
 size = ll_max*sizeof(real);

 for (i_beams = 0, off = 1; i_beams < n_beams; i_beams ++, off += ll_max)
 {

#ifdef CONTROL
   fprintf(STDCTR,"(leed_ms_ymmat): cos(th): (%.3f %.3f), phi: %.3f\n", 
           (beams+i_beams)->cth_r, 
           (beams+i_beams)->cth_i, (beams+i_beams)->phi);
#endif

   Ylm = c_ylm(Ylm, -(beams+i_beams)->cth_r, -(beams+i_beams)->cth_i,
                    (beams+i_beams)->phi, l_max);
   memcpy( Ymat->rel+off, Ylm->rel+1, size);
   memcpy( Ymat->iel+off, Ylm->iel+1, size);
 } 

/*
  Finally: multiply the columns of Ymat by i^l
*/
/*
 ptr_end = Ymat->rel + ll_max*n_beams;
 faux_r = 1.; faux_i = 0.;
 for (l = 0, off = 1; l<= l_max; l++ )
 {
   for(m = -l; m<= l; m++, off ++)
   {
     for (ptr_i = Ymat->iel+off, ptr_r  = Ymat->rel+off; 
          ptr_r <= ptr_end; ptr_r += Ymat->cols, ptr_i += Ymat->cols)
     cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);
   }
   cri_mul(&faux_r, &faux_i, faux_r, faux_i, 0., 1.);
 }
*/

 return(Ymat);
}
 
/*======================================================================*/
/*======================================================================*/
