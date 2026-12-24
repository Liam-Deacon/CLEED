/**************************************************************************
    File Name: getint.c

**************************************************************************/

/***************************************************************************/
#include "mkiv.h"
#include <stdlib.h>

#define S2N_NO_NOISE 1000.   /* signal to noise ratio of a spot without noise */
/***************************************************************************/

int get_int(int nspot,              /* number of spots */
            Spot spot[],            /* list of measurable reflexes */
            ImageMatrix *image,     /* matrix of image data */
            ImageMatrix *imask,     /* matrix of mask image data */
            Vector *scale,          /* half axes of elliptical int. area */
            float angle,            /* angle of int.area versus horizontal */
            float use_cur,          /* normalization factor= beam current */
            int bg,                 /* background subtraction flag */
            float mins2n,           /* minimum signal-to-noise value */
            int verb,               /* verbose output flag */
            float verh,             /* integration area ratios */
            float acci,             /* integration area ratios */
            float accb)             /* integration area ratios */

/****************************************************************************
  GH /25.08.92
  CS /9.8.93

 Purpose:
  getint serves to :
  - integrate over an elliptical spot area ( axes defined as scale->xx/yy )
  - integrate over an elliptical background area (axes = VERH*scale->xx/yy )
  - if ( bg == 1 ) -> subtract background from spot intensity 
  - calculate S/N ratio :
  - set spot[i].control bit SPOT_GOOD_S2N if spot has good s/n ratio
  - set spot[i].control bit SPOT_OUT if spot touches boundaries :
    acci = percentage of spot area that must be within visible LEED-screen
    accb = percentage of background area - " -

****************************************************************************/
{
    register int i, j, k, x, y, pos;
    double val;
    int a_back;
    int e_counter=0, *e_count;        /* no.of pixels within spot area      */
    int b_counter=0, *b_count;        /* no.of pixels within background area*/
    double *e_sum;                    /* sum of the spot                    */
    double *b_sum, *b_square;         /* sum of the background, of its squares*/
    double variance, b_norm, back;
    float x_fac, y_fac, xy_fac, ellipse;
    float sgma, sgmb;
    register int cols = image->rows,        /* define image size */
                 rows = image->cols;
    float h = scale->xx,
          v = scale->yy;
    unsigned short *im = (unsigned short *)image->imagedata;
    unsigned short *mask = (unsigned short *)imask->imagedata;

/***************************************************************************/

    /* Allocate memory for the numbers of pixels and for the sums */
    e_count = (int *)calloc( nspot, sizeof(int) );
    b_count = (int *)calloc( nspot, sizeof(int) );
    e_sum = (double *)calloc( nspot, sizeof(double) );
    b_sum = (double *)calloc( nspot, sizeof(double) );
    b_square = (double *)calloc( nspot, sizeof(double) );
    if ( nspot > 0 && (e_count == NULL || b_count == NULL || e_sum == NULL ||
                       b_sum == NULL || b_square == NULL) ) 
        ERR_EXIT(getint : Memory allocation failed)

    /* Initialize */
    angle *= PI/180.;
    x_fac = PYTH2(cos(angle)/h,sin(angle)/v);
    y_fac = PYTH2(sin(angle)/h,cos(angle)/v);
    xy_fac = sin(angle) * cos(angle) * ( 2./(h*h) - 2./(v*v) );

    for (k = 0; k < nspot; k++) { 
        if ( spot[k].control & SPOT_GOOD_S2N ) continue;
        spot[k].intensity = 0.;
        spot[k].s2n = 0.;
        spot[k].s2u = 0.;
    }

/****************************************************************************

  Search for the points which lie inside the (rotated) ellipses around the 
  spot maxima and sum up the intensities for each spot ( list spot ).

  A point (x,y) being inside an ellipsis with half axes h and v is defined by 
  the following equation:
                  x*x/(h*h) + y*y/(v*v) <= 1.                 (1)
  If the coordinate system is rotated about (-angle),  x and y are transformed:
                  x(new) =  x*cos(angle) + y*sin(angle)       (2)
                  y(new) = -x*sin(angle) + y*cos(angle) 
  The ellipsis equation (1) then transforms as:
                x*x* x_fac + y*y* y_fac + x*y * xy_fac <= 1.  (3)
  
  e_sum is the sum of the spot, b_sum the sum of the background, and b_square
  the sum of SQUARE(background). They are double, because the intensity is the
  small difference of large sums.

****************************************************************************/

    /* loop over relative coordinates */
    a_back = RND( verh * MAX(h,v) );
    for (j = -a_back; j <= a_back; j++) {
        for (i = -a_back; i <= a_back; i++) {
            /* equation (3) - see above */
            ellipse = (i*i* x_fac) + (j*j* y_fac) + (i*j* xy_fac);
            if (ellipse > SQUARE(verh)) continue;    /* outside */
            if (ellipse <= 1.) e_counter++;
            else               b_counter++;
            
            /* loop over spots */
            for (k = 0; k < nspot; k++) {
            
                if( spot[k].control & SPOT_GOOD_S2N )
                    continue; /*already done*/
                    
                x = (int)spot[k].xx+i;
                y = (int)spot[k].yy+j;
                
                if ( x < 0 || x >= cols || y < 0 || y >= rows )
                    continue; /* out of frame */
                pos = y*cols + x;
                    
                if ( imask && !mask[pos] ) 
                    continue; /* outside masked area */
                val = im[ pos ];

                if (ellipse>1.) {
                    b_count[k]++;
                    b_sum[k] += val;
                    b_square[k] += SQUARE(val); 
                }
                else {
                    e_count[k]++;
                    e_sum[k] += val; 
                }
            }
        }  
     }   

    /* Normalize background.  Subtract background.  calculate s/n ratio */

    for (k = 0; k < nspot; k++) {
        if( spot[k].control & SPOT_GOOD_S2N ) continue;
        if ( (float)e_count[k]/(float)e_counter < acci ||
             (float)b_count[k]/(float)b_counter < accb ||
             e_count[k] == 0 || b_count[k] == 0 ) {
            
            spot[k].control |= SPOT_OUT;
            spot[k].intensity = INT_OUT;
            VPRINT(" (%5.2f,%5.2f)  %3.0f|%3.0f  ***out***\n",
            spot[k].lind1,spot[k].lind2,spot[k].xx,spot[k].yy );
            continue;
        }
	
        b_norm = (double)e_count[k] / (double)b_count[k];

        /* never negative, except by rounding errors */
        variance = MAX( b_square[k]*b_count[k] - SQUARE(b_sum[k]), 0. );
        sgma =sqrt( variance/b_count[k] )/b_count[k];
        sgmb =e_sum[k]/e_count[k] -b_sum[k]/b_count[k];

        back = b_sum[k] * b_norm;
        spot[k].s2u = (e_sum[k] - back) / MAX( back, 1. );

        /* a uniform background has no noise: any spot is good, but not nothing */
        if ( variance > 0. )
            spot[k].s2n = (e_sum[k] - back) / (b_norm * sqrt( variance ));
        else
            spot[k].s2n = ( e_sum[k] > back ) ? S2N_NO_NOISE : 0.;
        spot[k].intensity = ( (bg == BG_YES) ? e_sum[k] - back : e_sum[k] ) / use_cur;
        QQ {  
            printf(" (%5.2f,%5.2f)", spot[k].lind1, spot[k].lind2);
            printf("  %3.0f|%3.0f", spot[k].xx, spot[k].yy);
            printf("  i:%7.3f", spot[k].intensity);
            printf("  su:%6.3f  sn:%5.2f", spot[k].s2u, spot[k].s2n );
            printf("  n:%4d", b_count[k]);
            printf("  snn:%5.1f", sgmb/sgma);
        }
        if ( spot[k].s2n > mins2n )
            spot[k].control |= SPOT_GOOD_S2N;
        else 
            QQ printf(" bad");
        QQ printf("\n");
    }
    free( e_count );
    free( b_count );
    free( e_sum );
    free( b_sum );
    free( b_square );
    
    return 0;
}
/***************************************************************************/
