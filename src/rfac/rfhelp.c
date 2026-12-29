/*********************************************************************
LD/07.03.14
  RFHELP
    
File contains:
  rf_help(), rf_info()

Changes:
  GH/15.02.94 - Creation
  LD/07.03.14 - Added hard-coded help if no RF_HELP_FILE in env
********************************************************************/
#include <stdlib.h>
#include <stdio.h>

#include "crfac.h"
#include "rfac_ver.h"
#include "cleed_revision.h"

/* print crfac help */
void rf_help(FILE *output)
/*
 Print a short program description explaining all arguments.
*/
{
    const char *name = getenv("RF_HELP_FILE");
    FILE *file = (name == NULL) ? NULL : fopen(name, "r");
    int c, shown = 0;

    if (file != NULL)
    {
        while ((c = getc(file)) != EOF) { putc(c, output); shown = 1; }
        fclose(file);
    }

    if (!shown)                           /* no file or an empty file */
    {
        /* use hard-coded help */
        fprintf(output, "SYNTAX:");
        fprintf(output, "\n  crfac -c <control_file> -t <theory_file> [OPTIONS...]    ");
        fprintf(output, "\n");
        fprintf(output, "\n  ");
        fprintf(output, "\nOPTIONS:");
        fprintf(output, "\n  ");
        fprintf(output, "\n  --print");
        fprintf(output, "\n  -a <flag> ");
        fprintf(output, "\n      print only the average R factor, or also the R factors of all");
        fprintf(output, "\n	  groups of curves with the same number \"id=\" in the control file.");
        fprintf(output, "\n	  arguments: \"all\", \"average\".");
        fprintf(output, "\n	  default: \"average\".");
        fprintf(output, "\n	  note only first two letters are significant.");
        fprintf(output, "\n");
        fprintf(output, "\n  --control");
        fprintf(output, "\n  -c <filename> ");
        fprintf(output, "\n      specify control file for averaging and assigning data input.");
        fprintf(output, "\n	  e.g. *.ctr");
        fprintf(output, "\n");
        fprintf(output, "\n  --help");
        fprintf(output, "\n  -h ");
        fprintf(output, "\n      print this text, or the text of the file RF_HELP_FILE");
        fprintf(output, "\n	  (environment variable), and stop.");
        fprintf(output, "\n");
        fprintf(output, "\n  --lost");
        fprintf(output, "\n  -l ");
        fprintf(output, "\n      a beam which was measured, but does not exist in the theory, adds 10");
        fprintf(output, "\n	  to the R factor, for a search of the angle of incidence. If it is");
        fprintf(output, "\n	  lost in a part of the measured points, it adds this part of 10.");
        fprintf(output, "\n	  Without this option it is ignored, or the program stops.");
        fprintf(output, "\n");
        fprintf(output, "\n  --output");
        fprintf(output, "\n  -o <output file> ");
        fprintf(output, "\n      specify a file name for the r factor output to be written to.");
        fprintf(output, "\n	  valid arguments: \"stdout\" / \"-\", <file name>.");
        fprintf(output, "\n	  default: \"stdout\".");
        fprintf(output, "\n");
        fprintf(output, "\n  --rfactor");
        fprintf(output, "\n  -r <r_factor>: specify a particular R-factor to be used for comparison.");
        fprintf(output, "\n	  valid arguments: \"r1\", \"r2\", \"rb\", \"rp\", \"rs\".");
        fprintf(output, "\n	  default: \"rp\".");
        fprintf(output, "\n");
        fprintf(output, "\n  --shift");
        fprintf(output, "\n  -s <shift>");
        fprintf(output, "\n      specify an energy range for shifting experimental and");
        fprintf(output, "\n	  theoretical data with respect to each other (Ee = Et + shift).");
        fprintf(output, "\n	  1-3 arguments: <first shift>{,<last shift>,<step>}");
        fprintf(output, "\n      default: -10, 10, 0.5;");
        fprintf(output, "\n");
        fprintf(output, "\n  --theory");
        fprintf(output, "\n  -t <filename>");
        fprintf(output, "\n      specify theoretical input file (outside control file) e.g. *.res");
        fprintf(output, "\n");
        fprintf(output, "\n  --potential");
        fprintf(output, "\n  -v <potential>");
        fprintf(output, "\n      imaginary part of optical potential (used for smoothing and for ");
        fprintf(output, "\n      computation of Pendry's and R_S factors).");
        fprintf(output, "\n	  arguments: positive floating point number [eV].");
        fprintf(output, "\n	  default: 4.0");
        fprintf(output, "\n");
        fprintf(output, "\n  --write");
        fprintf(output, "\n  -w <filename> ");
        fprintf(output, "\n      specify file name for iv curves output:");
        fprintf(output, "\n	  <filename>.01e, <filename>.01t, <filename>.02e, ...");
        fprintf(output, "\n");
        fprintf(output, "\n  --version");
        fprintf(output, "\n  -V ");
        fprintf(output, "\n      print the version of the program and stop.");
        fprintf(output, "\n");
    }
}

void rf_info()
{
    printf("%s - version %s (%s)\n", PROG, PROG_VERSION, PROG_PLAT);
    printf("Revision: %s\n", CLEED_REVISION);
    printf("%s\n", PROG_SHORTDESC);
    printf("%s\n", PROG_COPYRIGHT);
    printf("%s\n", PROG_LICENSE);
    printf("Contact: %s\n", PROG_MAINTAINER);
}

/********************************************************************/
