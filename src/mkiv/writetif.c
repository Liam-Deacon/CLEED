/****************************************************************************
GH/28.07.03
LD/02.03.14

File Name: v_writetif.c

Purpose:
    write tiff output images (8 bit). The text "software" is written into the
    file if it is not NULL.
    
Return value: 0, or 1 if the file cannot be written
****************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include "mkiv.h"

int writetif (tifvalues *tifimage, char *v_output, const char *software)
{
    unsigned long row;
    int failed = 0;

    tifimage->tif_out = (TIFF *)TIFFOpen (v_output, "w");
    if (tifimage->tif_out == NULL) return 1;

    TIFFSetField (tifimage->tif_out, TIFFTAG_IMAGEWIDTH, (uint32_t)tifimage->imagewidth);
    TIFFSetField (tifimage->tif_out, TIFFTAG_IMAGELENGTH, (uint32_t)tifimage->imagelength);
    TIFFSetField (tifimage->tif_out, TIFFTAG_SAMPLESPERPIXEL, 1);
    TIFFSetField (tifimage->tif_out, TIFFTAG_BITSPERSAMPLE, tifimage->bitspersample);
    TIFFSetField (tifimage->tif_out, TIFFTAG_COMPRESSION, tifimage->compression);
    TIFFSetField (tifimage->tif_out, TIFFTAG_PHOTOMETRIC, tifimage->photometricinterpretation);
    TIFFSetField (tifimage->tif_out, TIFFTAG_ROWSPERSTRIP, (uint32_t)tifimage->rowsperstrip);
    TIFFSetField (tifimage->tif_out, TIFFTAG_XRESOLUTION, tifimage->xresolution);
    TIFFSetField (tifimage->tif_out, TIFFTAG_YRESOLUTION, tifimage->yresolution);
    TIFFSetField (tifimage->tif_out, TIFFTAG_PLANARCONFIG, tifimage->planarconfiguration);
    TIFFSetField (tifimage->tif_out, TIFFTAG_RESOLUTIONUNIT, tifimage->resolutionunit);

    if (software != NULL) TIFFSetField (tifimage->tif_out, TIFFTAG_SOFTWARE, software);

    for (row = 0; row < tifimage->imagelength && !failed; row++) {
        failed = TIFFWriteScanline( tifimage->tif_out, 
                                    (tifimage->buf+row*tifimage->imagewidth), 
                                    row, 0) != 1;
    }
    if (!TIFFFlush(tifimage->tif_out)) failed = 1;

    TIFFClose(tifimage->tif_out);
    
    return failed;
}
