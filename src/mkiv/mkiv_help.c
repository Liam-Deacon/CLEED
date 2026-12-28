/*********************************************************************
LD/24.04.14
  file contains functions:

  mkiv_usage (24.04.14)
     Provides syntax help and other information before exiting

  mkiv_info (24.04.14)
     Provides version information then exits
  
Changes:

*********************************************************************/

#include "mkiv_ver.h"
#include "cleed_revision.h"
#include <stdio.h>

/* Print usage */
void mkiv_usage(FILE *output) 
{ 
    fprintf(output,"Syntax:\n  %s -b <beam current> [OPTIONS...]\n\n", MKIV);
    fprintf(output, "Options:\n");
    fprintf(output, "  -b --current <float> : beam current, all intensities are divided by it\n");
    fprintf(output, "  -i --input <prefix>  : prefix of the input files .inp, .var and .pos [default='mkiv']\n");
    fprintf(output, "  -P --pos <file>      : position file [default='mkiv.pos']\n");
    fprintf(output, "  -m --mask <file>     : mask, instead of MASK_NAME in the input file\n");
    fprintf(output, "  -M --make-mask       : make the mask from ROUTER and RINNER, use it and write it\n");
    fprintf(output, "                         to the file of the mask [default='mask.byte']\n");
    fprintf(output, "  -o --output <file>   : file for the I(V) curves [default='mkiv.ivdat']\n");
    fprintf(output, "  -p --param <file>    : file for the list of the used parameters [default='mkiv.param']\n");
    fprintf(output, "  -B --beam <prefix>   : prefix of the files .raw and .smo with the beam current [default='beam']\n");
    fprintf(output, "  -s --save-images     : save each image with the marked spots, not only the last one\n");
    fprintf(output, "  -q --quiet --quick   : print less, read the reference spots from the position file\n");
    fprintf(output, "  -v --verbose         : give more detailed information during computations\n");
    fprintf(output, "  -h --help            : print help\n");
    fprintf(output, "  -V --version         : give version and additional information about this program\n");
    fprintf(output, "\n");
    fprintf(output, "Input files:\n");
    fprintf(output, "  *.inp: input file for mkiv run\n");
    fprintf(output, "  *.var: variable file for mkiv run\n");
    fprintf(output, "  *.pos: positions of the reference spots\n");
    fprintf(output, "  LEED images: grey TIFF files (8 or 16 bit), the ending of the name is the energy, e.g. spot.100\n");
    fprintf(output, "  mask: TIFF file of the same size, black regions are ignored during processing\n");
    fprintf(output, "\n");
    fprintf(output, "Output files (old I(V) curves, positions, masks and beam currents are kept as *.bak_<date>_<time>):\n");
    fprintf(output, "  mkiv.ivdat: the I(V) curves\n");
    fprintf(output, "  mkiv.param: the used parameters\n");
    fprintf(output, "  mkiv.pos  : the reference spots which were typed in\n");
    fprintf(output, "  beam.raw, beam.smo: the beam current for each energy\n");
    fprintf(output, "  ima.byte  : the last image with the marked spots (TIFF), or <image>.byte with -s\n");
}

/* print useful version information */
void mkiv_info()
{
    printf("%s - version %s (%s)\n", MKIV, MKIV_VERSION, PROG_PLAT);
    printf("Revision: %s\n", CLEED_REVISION);
    printf("%s\n", MKIV_SHORTDESC);
    printf("%s\n", MKIV_COPYRIGHT);
    printf("%s\n", MKIV_LICENSE);
    printf("Contact: %s\n", MKIV_MAINTAINER);
}
