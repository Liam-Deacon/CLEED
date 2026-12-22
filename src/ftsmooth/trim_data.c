/*********************************************************************
LD/24.04.14
                        TRIM_DATA

  file contains functions:

  offset_data (24.04.14)
    offset data by specified amount
  
Changes:

*********************************************************************/

#include "ftsmooth.h"


/********************************************************************
*							TRIM DATA								*
*********************************************************************/
/* subroutine to trim x range */
int trim_data(double *x, double *fx, int n_x, 
	  double *lbound, double *ubound, int n_r)
{
  int ix, ir, n_t;

  for (ix=0, n_t=0; ix<n_x; ix++)
  {
    for (ir=0; ir<n_r; ir++)
      if ((x[ix]>=lbound[ir]) && (x[ix]<=ubound[ir])) break;

    if (ir < n_r)    /* inside at least one range */
    {
      x[n_t]  = x[ix];
      fx[n_t] = fx[ix];
      n_t++;
    }
  }

  return n_t;
}
