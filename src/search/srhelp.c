/*********************************************************************
LD/24.04.14
  file contains functions:

  search_usage (24.04.14)
     Provides syntax help and other information before exiting

  search_info (24.04.14)
     Provides version information then exits
  
Changes:

*********************************************************************/

#include "search_optimizer.h"
#include "search_ver.h"
#include "cleed_revision.h"

void search_usage(FILE *output) {
	fprintf(output,"usage: \t%s -i <inp_file> \n", SEARCH);
    fprintf(output, "      \t   [-d <delta> -v <vertex_file> -s <search_type> ...]\n");
    fprintf(output, "\n");
    fprintf(output, "Options:\n");
    fprintf(output, "  -d <delta>            : initial displacement\n");
    fprintf(output, "  --candidate-phases    : experimental: new phase shifts for each structure. CSEARCH_LEED\n"
                    "                         is the Rust program phsh (not released). Only the methods\n"
                    "                         simplex, powell and annealing.\n");
    fprintf(output, "  -h --help             : print help and exit\n");
	fprintf(output, "  -i <inp_file>         : surface parameter input file <name>.inp. The files\n"
                    "                         <name>.bul and <name>.ctr in the current folder\n"
                    "                         are also read.\n");
    fprintf(output, "  -s <search_type>      : can be \n");
    sr_optimizer_print_help(output);
    fprintf(output, "  --max-evals <n>       : limit objective evaluations.\n");
    fprintf(output, "  --max-iters <n>       : limit iterations (Powell/annealing/PSO/DE),\n"
                    "                         or the simplex searches of the scan.\n");
    fprintf(output, "  --seed <n>            : seed stochastic optimizers (annealing/PSO/DE/scan,\n"
                    "                         0=default).\n");
    fprintf(output, "  --pso-swarm <n>       : set PSO swarm size.\n");
    fprintf(output, "  --pso-inertia <n>     : set PSO inertia weight.\n");
    fprintf(output, "  --pso-c1 <n>          : set PSO cognitive coefficient.\n");
    fprintf(output, "  --pso-c2 <n>          : set PSO social coefficient.\n");
    fprintf(output, "  --pso-vmax <n>        : set PSO velocity clamp.\n");
    fprintf(output, "  --de-pop <n>          : set DE population size.\n");
    fprintf(output, "  --de-weight <n>       : set DE weight factor.\n");
    fprintf(output, "  --de-cr <n>           : set DE crossover rate.\n");
    fprintf(output, "  --de-span <n>         : set DE initial span.\n");
    fprintf(output, "  --repeat <n>          : simplex: at the end start again with a new simplex around\n"
                    "                         the result, up to n times, until the result stays.\n");
    fprintf(output, "  --scan-points <n>     : set number of rough structures in the scan.\n");
    fprintf(output, "  --scan-span <n>       : set largest change of each parameter in the scan.\n");
    fprintf(output, "  -v <vertex_file>      : file to read vertex information if resuming search\n"
                    "                         (simplex/annealing)\n");
    fprintf(output, "  -V --version          : print version and information about this program\n");
    fprintf(output, "\n");
}

void search_info()
{
    printf("%s - version %s (%s)\n", SEARCH, SEARCH_VERSION, PROG_PLAT);
    printf("Revision: %s\n", CLEED_REVISION);
    printf("\n%s\n", SEARCH_SHORTDESC);
    printf("\n%s\n%s\n", SEARCH_COPYRIGHT, SEARCH_LICENSE);
    printf("\nQuestions, error reports and corrections: %s\n", SEARCH_MAINTAINER);
}
