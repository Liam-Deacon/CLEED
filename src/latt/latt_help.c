/*********************************************************************
LD/24.04.14
  file contains functions:

  latt_usage (24.04.14)
     Provides syntax help and other information before exiting

  latt_info (24.04.14)
     Provides version information then exits
  
Changes:

*********************************************************************/

#include "latt.h"

void latt_usage(FILE *output) {
	fprintf(output,"usage: %s -h <h> -k <k> -l <l> [OPTIONS...]\n", PROG);
    fprintf(output,"       %s -i <input> [OPTIONS...]\n", PROG);
    fprintf(output,"       %s < <input>\n", PROG);
    fprintf(output, "\n");
    fprintf(output, "Options:\n");
    fprintf(output, "  -t --lattice <type>   : 'fcc' (default), 'bcc', 'hcp' or 'dia'\n");
    fprintf(output, "  -a <lattice_constant> : lattice constant a in Angstrom (default 1)\n");
    fprintf(output, "  -c <lattice_constant> : lattice constant c, only for hcp (0: 1.59 a)\n");
    fprintf(output, "  -h -k -l <int>        : Miller indices of the surface (default 0 0 1)\n");
    fprintf(output, "  -n --atom <string>    : name of the atoms, it starts with the symbol\n");
    fprintf(output, "                          of an element, as Ni or Ni_BVH (default C)\n");
	fprintf(output, "  -i --input <input>    : read lattice vectors and atoms from a file,\n");
    fprintf(output, "                          -t, -a, -c and -n are not used then, -h -k -l\n");
    fprintf(output, "                          refer to a1, a2, a3 after m1 and m2 were applied\n");
    fprintf(output, "  -d --max-displacement <length>\n");
    fprintf(output, "                        : longest vector of the surface cell to be accepted,\n");
    fprintf(output, "                          in units of the shortest one (at least 10)\n");
	fprintf(output, "  --max-layers <int>    : number of layers (default 20, 0: automatic)\n");
	fprintf(output, "  --max-cells <int>     : number of lateral unit cells (default 5, 0: fill image)\n");
	fprintf(output, "  --max-atoms <int>     : stop if there are more atoms (0: no limit)\n");
	fprintf(output, "  -o --output <output>  : file for the atoms (default is stdout)\n");
	fprintf(output, "  -s --script <text>    : text or script for the comment line of the output\n");
    fprintf(output, "  -h --help             : print help and exit, no argument must follow -h\n");
    fprintf(output, "  -V --version          : print version and information about this program\n");
    fprintf(output, "\n");
    fprintf(output, "Input files:\n");
    fprintf(output, "  *.latt, *.bul: lattice vectors a1:, a2:, a3: and atoms pb:, po:\n");
    fprintf(output, "\n");
    fprintf(output, "Output files:\n");
    fprintf(output, "  <output>    : atoms in the XYZ format\n"); 
    fprintf(output, "  <output>.inf: lattice vectors of the surface\n"); 
    fprintf(output, "  Without -o the lattice vectors are written to stderr.\n");
}

void latt_info()
{
    printf("%s - version %s (%s)\n", PROG, PROG_VERSION, PROG_PLAT);
    printf("\n%s\n", PROG_SHORTDESC);
    printf("\n%s\n%s\n", PROG_COPYRIGHT, PROG_LICENSE);
    printf("\nContact either Georg Held (g.held@reading.ac.uk) " 
        "or %s for reporting bugs or submitting fixes.\n", PROG_MAINTAINER);
}