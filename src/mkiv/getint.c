/**************************************************************************
    File Name: getint.c

**************************************************************************/

/***************************************************************************/
#include "mkiv.h"

#define S2N_NO_NOISE 1000.   /* signal to noise ratio of a spot without noise */
/***************************************************************************/

#define SPOT 0                /* index in struct area: the integration area */
#define BACK 1                /*                       the background */
#define ON_LINE 1e-5          /* a pixel on the line belongs to the area */

/* the pixels of the integration area and of the background area of a spot */
struct area
{
    int all[2];               /* number of pixels, also those out of sight */
    int count[2];             /* number of visible pixels */
    double sum[2];            /* sum of the visible pixels */
    double square[2];         /* sum of their squares */
};

/****************************************************************************

  Search for the points which lie inside the (rotated) ellipses around the 
  spot maximum and sum up the intensities.

  A point (x,y) being inside an ellipsis with half axes h and v is defined by 
  the following equation:
                  x*x/(h*h) + y*y/(v*v) <= 1.                 (1)
  If the coordinate system is rotated about (-angle),  x and y are transformed:
                  x(new) =  x*cos(angle) + y*sin(angle)       (2)
                  y(new) = -x*sin(angle) + y*cos(angle) 
  The ellipsis equation (1) then transforms as:
                x*x* x_fac + y*y* y_fac + x*y * xy_fac <= 1.  (3)
  
  x and y are the distances of the centers of the pixels from the position of
  the spot, which is not a whole number. The sums are double, because the
  intensity is the small difference of large sums.

****************************************************************************/
static void sum_area(struct area *area, float xx, float yy, ImageMatrix *image,
                     ImageMatrix *imask, Vector *scale, float angle, float verh)
{
    int x, y, k;
    int cols = imask->rows,           /* define image size */
        rows = imask->cols;
    double h = scale->xx,
           v = scale->yy;
    double x_fac, y_fac, xy_fac, ellipse, dx, dy, r, val;
    unsigned short *im = (image != NULL) ? (unsigned short *)image->imagedata : NULL;
    unsigned short *mask = (unsigned short *)imask->imagedata;
    static const struct area nothing;

    *area = nothing;
    angle *= PI/180.;
    x_fac = PYTH2(cos(angle)/h,sin(angle)/v);
    y_fac = PYTH2(sin(angle)/h,cos(angle)/v);
    xy_fac = sin(angle) * cos(angle) * ( 2./(h*h) - 2./(v*v) );

    r = verh * MAX(h,v);
    for (y = (int)floor(yy-r); y <= yy+r+1.; y++) {
        for (x = (int)floor(xx-r); x <= xx+r+1.; x++) {
            /* equation (3) - see above */
            dx = x - (double)xx;
            dy = y - (double)yy;
            ellipse = (dx*dx* x_fac) + (dy*dy* y_fac) + (dx*dy* xy_fac);
            if (ellipse > SQUARE((double)verh) + ON_LINE) continue;    /* outside */
            k = (ellipse <= 1. + ON_LINE) ? SPOT : BACK;
            area->all[k]++;

            if ( x < 0 || x >= cols || y < 0 || y >= rows )
                continue; /* out of frame */
            if ( !mask[y*cols + x] )
                continue; /* outside masked area */
            area->count[k]++;
            if (im == NULL) continue;
            val = im[y*cols + x];
            area->sum[k] += val;
            area->square[k] += SQUARE(val);
        }  
    }
}

/* 1 if enough of the integration area (acci) and of the background (accb) is
   on the visible screen, else 0 */
static int area_visible(const struct area *area, float acci, float accb)
{
    return area->count[SPOT] > 0 && area->count[BACK] > 0 &&
           (float)area->count[SPOT]/(float)area->all[SPOT] >= acci &&
           (float)area->count[BACK]/(float)area->all[BACK] >= accb;
}

/* the same for a spot at the position (xx,yy) */
int spot_visible(float xx, float yy, ImageMatrix *imask, Vector *scale,
                 float angle, float verh, float acci, float accb)
{
    struct area area;

    sum_area(&area, xx, yy, NULL, imask, scale, angle, verh);
    return area_visible(&area, acci, accb);
}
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
  - calculate the S/N ratio: the difference between the mean values of the spot
    and of the background, divided by the standard deviation of the background
  - set spot[i].control bit SPOT_GOOD_S2N if spot has good s/n ratio
  - set spot[i].control bit SPOT_OUT if spot touches boundaries :
    acci = percentage of spot area that must be within visible LEED-screen
    accb = percentage of background area - " -

****************************************************************************/
{
    int k, n_e, n_b;                  /* no.of pixels: spot, background     */
    struct area area;
    double variance, back, net;
    float sgma, sgmb;

/***************************************************************************/

    /* Normalize background.  Subtract background.  calculate s/n ratio */

    for (k = 0; k < nspot; k++) {
        if( spot[k].control & SPOT_GOOD_S2N ) continue; /*already done*/
        spot[k].s2n = 0.;
        spot[k].s2u = 0.;

        sum_area(&area, spot[k].xx, spot[k].yy, image, imask, scale, angle, verh);
        if ( !area_visible(&area, acci, accb) ) {
            
            spot[k].control |= SPOT_OUT;
            spot[k].intensity = INT_OUT;
            VPRINT(" (%5.2f,%5.2f)  %3.0f|%3.0f  ***out***\n",
            spot[k].lind1,spot[k].lind2,spot[k].xx,spot[k].yy );
            continue;
        }
	
        n_e = area.count[SPOT];
        n_b = area.count[BACK];

        /* the sums are whole numbers: net is exactly 0 without a spot */
        back = area.sum[BACK] * n_e / n_b;
        net = ( area.sum[SPOT]*n_b - area.sum[BACK]*n_e ) / n_b;

        /* never negative, except by rounding errors */
        variance = MAX( area.square[BACK]*n_b - SQUARE(area.sum[BACK]), 0. );
        sgma =sqrt( variance/n_b )/n_b;
        sgmb =area.sum[SPOT]/n_e -area.sum[BACK]/n_b;

        spot[k].s2u = net / MAX( back, 1. );

        /* a uniform background has no noise: any spot is good, but not nothing */
        if ( variance > 0. )
            spot[k].s2n = net * n_b / (n_e * sqrt( variance ));
        else
            spot[k].s2n = ( net > 0. ) ? S2N_NO_NOISE : 0.;
        spot[k].intensity = ( (bg == BG_YES) ? net : area.sum[SPOT] ) / use_cur;
        QQ {  
            printf(" (%5.2f,%5.2f)", spot[k].lind1, spot[k].lind2);
            printf("  %3.0f|%3.0f", spot[k].xx, spot[k].yy);
            printf("  i:%7.3f", spot[k].intensity);
            printf("  su:%6.3f  sn:%5.2f", spot[k].s2u, spot[k].s2n );
            printf("  n:%4d", n_b);
            /* sn * sqrt(n): in units of the error of the mean background */
            printf("  snn:%5.1f", ( variance > 0. ) ? sgmb/sgma : spot[k].s2n);
            printf("  d:%4.1f", PYTH(spot[k].xx-spot[k].x0, spot[k].yy-spot[k].y0));
        }
        if ( spot[k].s2n > mins2n )
            spot[k].control |= SPOT_GOOD_S2N;
        else 
            QQ printf(" bad");
        QQ printf("\n");
    }
    
    return 0;
}
/***************************************************************************/
