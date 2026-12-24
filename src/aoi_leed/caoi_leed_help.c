/*********************************************************************
LD/24.04.14
  file contains functions:

  usage (24.04.14)
     Provides syntax help and other information before exiting

  info (24.04.14)
     Provides version information then exits
  
Changes:

*********************************************************************/

#include "caoi_leed.h"
#include "proghelp.h"

void usage(FILE *output) {
    fputs("usage: caoi_leed -i <par_file> [-b <bulk_file>] [-o <res_file>]\n"
          "\n"
          "Start the LEED program (environment variable CAOI_LEED) once for each angle of incidence.\n"
          "\n"
          "  -i <par_file>   : file with the atoms of the overlayer\n"
          "  -b <bulk_file>  : bulk file with the angles, default: name of -i with the ending .bsr\n"
          "  -o <res_file>   : results of all angles, default: name of -i with the ending .res\n"
          "  -h --help       : print help and exit\n"
          "  -V --version    : print version and information about this program\n"
          "\n"
          "Lines of the bulk file:\n"
          "  sa: <number of angles>\n"
          "  ipt: <number of the angle> <azimuth> <polar angle>\n"
          "\n"
          "The results of each angle are in <res_file without its ending>ia_<number>.res\n", output);
}

void info()
{
    printf("%s - version %s (%s)\n", PROG, PROG_VERSION, PROG_PLAT);
    printf("\n%s\n", PROG_SHORTDESC);
    printf("\n%s\n%s\n", PROG_COPYRIGHT, PROG_LICENSE);
    printf("\nContact either Georg Held (g.held@reading.ac.uk) " 
        "or %s for reporting bugs or submitting fixes.\n", PROG_MAINTAINER);
}