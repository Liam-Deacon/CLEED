
/**************************************************************************<
    >
    >         File Name: calcoi.c
    >
>**************************************************************************/

/**************************************************************************/
#include "mkiv.h"
#include <stdlib.h>
/**************************************************************************/
 
int calcoi(
        int nspot,              /* number of spots in list spot */
        struct spot spot[],     /* list of spots */
        float range,            /* radius of area for computation */
        ImageMatrix *image,     /* image as an internal matrix structure */
        ImageMatrix *imask      /* matrix of mask image data */
    )

/***************************************************************************
  CS/9.8.93    

 Purpose:
  calcoi.c recalculates the center of each spot using the
  center of gravity method within the disc: center = position found by fimax
                                            radius = range 
  if spot[i].control -bit SPOT_GOOD_S2N is set, the calculation is suppressed.

  A pixel is left out if it, or the pixel opposite to it, is outside of the
  image or covered by the mask. Without the opposite pixel the background would
  move the center.

 Input:
  list spot with all measurable reflexes

 Output:
  spot.yy/xx = the calculated spot-positions

***************************************************************************/

{
   register int i,v,h,v0,h0;          /* auxiliaries */
   double val,hsum,vsum,valsum;
   int irange = (int)range;

   unsigned short *im = (unsigned short *)image->imagedata;
   unsigned short *mask = (unsigned short *)imask->imagedata;
   int cols = image->rows,
       rows = image->cols;

/**************************************************************************/

/* loop over all apots in list spot */

   for( i=0; i<nspot; i++)
   {
      if( spot[i].control & SPOT_GOOD_S2N ) continue;

      h0 = RND( spot[i].xx );
      v0 = RND( spot[i].yy );

/* loop over integration area rectangle */

      hsum = 0;
      vsum = 0;
      valsum = 1;

      for( v=-irange; v<=irange; v++)
      {
	 for( h=-irange; h<=irange; h++)
	 {
	    if ( h0-abs(h) < 0 || h0+abs(h) >= cols ||
		 v0-abs(v) < 0 || v0+abs(v) >= rows ) continue; /* out of frame */
	    if ( !mask[ (v0+v)*cols + h0+h ] || !mask[ (v0-v)*cols + h0-h ] )
	       continue;                             /* covered */
	    val = im[ (v0+v)*cols + h0+h ];
	    hsum += val * h;
	    vsum += val * v;
	    valsum += val;
         }
      }

/* calculate the center of gravity according to the formula :
	   mean(x) = sum(val * x) / sum(val)                    */

      spot[i].xx = h0 + hsum/valsum;
      spot[i].yy = v0 + vsum/valsum;
   }
   
   return 0;
}
/**************************************************************************/
