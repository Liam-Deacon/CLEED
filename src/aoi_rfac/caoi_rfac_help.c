/*********************************************************************
LD/24.04.14
  file contains functions:

  usage (24.04.14)
     Provides syntax help and other information before exiting

  info (24.04.14)
     Provides version information then exits
  
Changes:

*********************************************************************/

#include "caoi_rfac.h"
#include <stdio.h>

void usage(FILE *output) {
    fputs("usage: caoi_rfac -c <control_file> -t <res_file> [options]\n"
          "\n"
          "Start the R factor program (environment variable CAOI_RFAC) once for each angle of incidence,\n"
          "and print the average R factor, its relative error, the average shift and the energy range.\n"
          "\n"
          "  -c --control <file>            : control file with the lines \"ia: <number of the angle> ef=...\"\n"
          "  -t --theory <file>             : result file of caoi_leed\n"
          "  -r --rfactor r1|r2|rb|rp|rs    : R factor, default rp\n"
          "  -s --shift first[,last[,step]] : energy shifts in eV, default -10,10,0.5\n"
          "  -v --potential <number>        : imaginary part of the optical potential in eV, default 4.0\n"
          "  -h --help                      : print help and exit\n"
          "  -V --version                   : print version and information about this program\n"
          "\n"
          "The number of angles (sa:) is read from the bulk file with the name of the control file (.bul).\n"
          "The result file has one part for each angle. Files such as *.rmin of csearch are possible, too.\n", output);
}

void info()
{
    printf("%s - version %s (%s)\n", PROG, PROG_VERSION, PROG_PLAT);
    printf("\n%s\n", PROG_SHORTDESC);
    printf("\n%s\n%s\n", PROG_COPYRIGHT, PROG_LICENSE);
    printf("\nContact either Georg Held (g.held@reading.ac.uk) " 
        "or %s for reporting bugs or submitting fixes.\n", PROG_MAINTAINER);
}
