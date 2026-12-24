/*********************************************************************
GH/11.08.95 
  file contains function:

  int leed_out_head( FILE * outfile)

 Write header information to output file.

 Changes:
 
 GH/11.08.95 - Creation

*********************************************************************/
/**
 * @file louthead.c
 * @brief Output: header of the results file.
 */

#include <stdio.h>
#include <time.h>

#include "leed.h"
#include "cleed_revision.h"

#ifndef LEED_VERSION               /* should be defined in leed_def.h */
#define LEED_VERSION "0.0 (test version GH/11.08.95)"
#endif

/**
 * @brief Write version, revision and time to the results file.
 *
 * Lines of the output, after a title in lines which start with "# ":
 * - @c \#vn version number;
 * - @c \#rv revision of the source code (commit and date);
 * - @c \#ts date and time of the start.
 *
 * @param[in] outfile  Results file.
 *
 * @return Always 1.
 *
 * @ingroup leed_fn_output
 */
int leed_out_head(FILE * outfile)
{

struct tm *l_time;
time_t t_time;

 fprintf(outfile, "# ####################################### #\n");
 fprintf(outfile, "#            output from CLEED            #\n");
 fprintf(outfile, "# ####################################### #\n");

/************************************************************************
  Write version number and start time to output file
************************************************************************/

 fprintf(outfile, "#vn %s\n", LEED_VERSION);
 fprintf(outfile, "#rv %s\n", CLEED_REVISION);

 t_time = time(NULL);
 l_time = localtime(&t_time);
 
 fprintf(outfile, "#ts %s", asctime(l_time) );
 fprintf(outfile, "#\n");

#ifdef CONTROL
 fprintf(STDCTR,"(leed_out_head): Start date: %s", asctime(l_time) );
#endif
 

 return(1);
}  /* end of function leed_out_head */
/************************************************************************/
