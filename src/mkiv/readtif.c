/****************************************************************************
VJ/   02.03
GH/28.07.03
LD/02.03.14

File Name: v_readtif.c

History:
VJ/   02.03
GH/19.03.03 - allocate tifvalues inside subroutine.
GH/27.07.03 - allocate buffer according to bitspersample (8/16)
LD/02.03.14 - check image files exist before trying to open & prevent IO error

****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "mkiv.h"

int readtif (tifvalues *tifimage, char *v_input)
{
  
    unsigned long row;
    long imagelength, scanlinesize;
    uint32_t width = 0, length = 0, rowsperstrip = 0;
    uint16_t samples = 1, format = SAMPLEFORMAT_UINT;
  
   
    /* Check tifimage and allocate memory */

    if(tifimage == NULL) {
        fprintf(stderr, "*** error (v_readtif): structure does not exist\n");
        exit(1);
    }
    else {
        free(tifimage->buf);
        tifimage->buf = NULL;
    }

    /* Open input file and read parameters */
    if (!file_exists(v_input)) {
        fprintf(stderr, "*** error: cannot read tiff file '%s'\n", v_input);
        exit(1);
    }
    tifimage->tif_in = (TIFF *)TIFFOpen(v_input, "r");

    if (tifimage->tif_in == NULL) {
        fprintf(stderr, "*** error: cannot read tiff file '%s'\n", v_input);
        exit(1);
    }

    /* libtiff stores 32 bit integers; tags which are not in the file keep
       the values preset here. The buffer is read by scanlines, therefore the
       position of the strips is not needed. */
    TIFFGetField (tifimage->tif_in, TIFFTAG_IMAGEWIDTH, &width);
    TIFFGetField (tifimage->tif_in, TIFFTAG_IMAGELENGTH, &length);
    TIFFGetFieldDefaulted (tifimage->tif_in, TIFFTAG_ROWSPERSTRIP, &rowsperstrip);
    tifimage->imagewidth = width;
    tifimage->imagelength = length;
    tifimage->rowsperstrip = rowsperstrip;
    tifimage->stripoffsets = tifimage->stripbytecounts = 0;

    tifimage->photometricinterpretation = PHOTOMETRIC_MINISBLACK;
    tifimage->xresolution = tifimage->yresolution = 1.;
    TIFFGetFieldDefaulted (tifimage->tif_in, TIFFTAG_BITSPERSAMPLE, &tifimage->bitspersample);
    TIFFGetFieldDefaulted (tifimage->tif_in, TIFFTAG_COMPRESSION, &tifimage->compression);
    TIFFGetField (tifimage->tif_in, TIFFTAG_PHOTOMETRIC, &tifimage->photometricinterpretation);
    TIFFGetField (tifimage->tif_in, TIFFTAG_XRESOLUTION, &tifimage->xresolution);
    TIFFGetField (tifimage->tif_in, TIFFTAG_YRESOLUTION, &tifimage->yresolution);
    TIFFGetFieldDefaulted (tifimage->tif_in, TIFFTAG_PLANARCONFIG, &tifimage->planarconfiguration);
    TIFFGetFieldDefaulted (tifimage->tif_in, TIFFTAG_RESOLUTIONUNIT, &tifimage->resolutionunit);
    TIFFGetFieldDefaulted (tifimage->tif_in, TIFFTAG_SAMPLESPERPIXEL, &samples);
    TIFFGetFieldDefaulted (tifimage->tif_in, TIFFTAG_SAMPLEFORMAT, &format);

    /* the values of other images are not the intensities */
    if (samples != 1 || (format != SAMPLEFORMAT_UINT && format != SAMPLEFORMAT_VOID) ||
        (tifimage->photometricinterpretation != PHOTOMETRIC_MINISBLACK &&
         tifimage->photometricinterpretation != PHOTOMETRIC_MINISWHITE))
        mkiv_error("'%s' is not a grey image", v_input);

/*********************************************
  Allocate buffer for image data:
   8 bit:
    imagelength =  tifimage->imagelength;
    scanlinesize = TIFFScanlineSize(tifimage->tif_in);

   16 bit:
    imagelength =  2 * tifimage->imagelength;
    scanlinesize = TIFFScanlineSize(tifimage->tif_in);
*********************************************/
    fprintf(stdout,"(v_readtif): read file %s\n", v_input);

    if(tifimage->bitspersample == 8) {
        fprintf(stdout,"(v_readtif): 8 bit TIFF\n");
        imagelength =  tifimage->imagelength;
        scanlinesize = TIFFScanlineSize(tifimage->tif_in);
    }
    else if(tifimage->bitspersample == 16)
    {
        fprintf(stdout,"(v_readtif): 16 bit TIFF\n" );
        /* before:
            imagelength =  2* tifimage->imagelength;
        */
        imagelength =  tifimage->imagelength;
        scanlinesize = TIFFScanlineSize(tifimage->tif_in);
    }
    else
    {
        fprintf(stderr,
            "*** error (v_readtif): unknown TIFF format: bitspersample = %d\n",
            tifimage->bitspersample);
        exit(1);
    }

  fprintf(stdout,
          "(v_readtif): length = %ld, width = %lu, scanlinesize = %ld, buffersize = %ld\n", 
          imagelength, tifimage->imagewidth, scanlinesize, imagelength * scanlinesize);

  if (imagelength < 1 || scanlinesize != (long)tifimage->imagewidth * tifimage->bitspersample / 8)
    mkiv_error("wrong size of the image '%s'", v_input);

  if ((double)imagelength * tifimage->imagewidth > PIXELS_MAX)
    mkiv_error("the image '%s' is too large or damaged: %lu x %ld pixels", v_input,
               tifimage->imagewidth, imagelength);

  tifimage->buf = (char *)malloc(imagelength * scanlinesize);
  if(tifimage->buf == NULL) 
  {
    fprintf(stderr,"*** error (v_readtif): memory allocation failed (buffer)\n");
    exit(1);
  }

  for (row = 0; row < tifimage->imagelength; row++)
  {
    if (TIFFReadScanline( tifimage->tif_in, 
                          tifimage->buf+row * scanlinesize,
                          row, 0 ) != 1)
      mkiv_error("cannot read line %lu of the image '%s'", row, v_input);
  }

#ifdef CONTROL
    fprintf(stdout," * v_readtif: *\n");
    fprintf(stdout,"imagewidth = %lu\n", tifimage->imagewidth);
    fprintf(stdout,"imagelength = %lu\n", tifimage->imagelength);
    fprintf(stdout,"bitspersample = %d\n", tifimage->bitspersample);
    fprintf(stdout,"compression = %d\n", tifimage->compression);
    fprintf(stdout,"photometricinterpretation = %d\n", tifimage->photometricinterpretation);
    fprintf(stdout,"stripoffsets = %lu\n", tifimage->stripoffsets);
    fprintf(stdout,"rowsperstrip = %lu\n", tifimage->rowsperstrip);
    fprintf(stdout,"stripbytecounts = %lu\n", tifimage->stripbytecounts);
    fprintf(stdout,"xresolution = %f\n", tifimage->xresolution);
    fprintf(stdout,"yresolution = %f\n", tifimage->yresolution);
    fprintf(stdout,"planarconfiguration = %d\n", tifimage->planarconfiguration);
    fprintf(stdout,"resolutionunit = %d\n",tifimage->resolutionunit);
#endif
  
    TIFFClose(tifimage->tif_in);
    
    return 0; /* success */
}
