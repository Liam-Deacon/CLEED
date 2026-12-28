/**************************************************************************<
    File Name: mkmask.c
    
**************************************************************************/

/**************************************************************************/
#include "mkiv.h"
#include <stdlib.h>
/**************************************************************************/
 
int mkmask(
        ImageMatrix *mask,      /* output: the mask */
        const ImageMatrix *image, /* image, for the size of the mask */
        const Coord *center,    /* centre of LEED screen */
        float router,           /* outer radius (boundary) of LEED screen */
        float rinner            /* inner radius (boundary) of LEED screen */
    )

/***************************************************************************
  CS/18.08.93
  VJ/06.02.03    
  GH/11.03.03
  LD/16/06/14 - update for ImageMatrix
  
  mkmask makes the mask of a LEED-screen without a mask file: a ring around
  the centre is visible, from rinner to router, and nothing else.

***************************************************************************/
{
    int h, v, cols = image->rows, rows = image->cols;
    double r2;
    unsigned short *data;

/**************************************************************************/

    if (rinner < 0. || router <= rinner)
        mkiv_error("mask: ROUTER must be greater than RINNER, and RINNER at least 0");

    data = (unsigned short *)malloc((size_t)cols * rows * sizeof(unsigned short));
    if (data == NULL) mkiv_error("no memory for the mask");

    for (v = 0; v < rows; v++) {
        for (h = 0; h < cols; h++) {
            r2 = (double)(h - center->xx) * (h - center->xx) +
                 (double)(v - center->yy) * (v - center->yy);
            data[v*cols + h] = (r2 >= (double)rinner * rinner &&
                                r2 <= (double)router * router) ? 0xFFFF : 0;
        }
    }

    free(mask->imagedata);
    mask->rows = image->rows;
    mask->cols = image->cols;
    mask->imagedata = (uint32_t *)data;
    return 0;
}
/**************************************************************************/
