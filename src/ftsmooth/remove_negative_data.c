/*********************************************************************
LD/24.04.14
                        FTSMOOTH_REM_NEG_DATA

  file contains functions:

  rm_neg_data (24.04.14)
     removes negative f(x) data entries
  
Changes:

*********************************************************************/

#include "ftsmooth.h"


/********************************************************************
*						REMOVE NEGATIVE DATA						*
*********************************************************************/
/* subroutine to remove negative f(x) entries, this is essential for
Intensity data as there can be no negative intensities
NOTE: mkiv often produces negative data
 */
int rm_neg_data(double *x, double *fx, int n_x)
{
  int ix, n_t;

  for (ix=0, n_t=0; ix<n_x; ix++)
    if (fx[ix] >= 0.)
    {
      x[n_t]  = x[ix];
      fx[n_t] = fx[ix];
      n_t++;
    }

  return n_t;
}
