/*********************************************************************
  GH/02.09.97
  file contains function:

  double leed_cpu_time(void)

 Check elapsed cpu time and used memory

Changes:
GH/24.07.95 - Creation
GH/02.09.97 - Add hostname
LD/04.06.13 - Add windows headers

*********************************************************************/
/**
 * @file prgcheck.c
 * @brief Program: elapsed cpu time.
 */

#include <malloc.h>
#include <stdio.h>

#if defined(WIN32) || defined(_WIN32)|| \
defined(__WIN32__) || defined(__MINGW__) || defined(_WIN64) 

/* alternative headers for WINDOWS */
#include "getrusage_win32.h"
#include <Winsock2.h>

#else

/* use LINUX headers */
#include <unistd.h>
#include <sys/time.h>
#include <sys/resource.h>

#endif

#include "gh_stddef.h"
#include "leed_energies.h"
#include "mat_func.h"

#ifndef MBYTE
#define MBYTE 1048576
#endif

/**
 * @brief Print the cpu time which the program has used.
 *
 * The output is one line with the message, the name of the computer, the total cpu
 * time in seconds (user time of all threads) and the difference since the last call by
 * the same thread.
 *
 * @param[in] outp     Stream for the output, or NULL for no output.
 * @param[in] message  Text at the start of the line.
 *
 * @return Always 0. The elapsed time is only printed.
 *
 * @ingroup leed_fn_program
 */
double leed_cpu_time(FILE * outp, const char * message)
{
double new_secs;
static LEED_THREAD_LOCAL double old_secs = 0.;
static LEED_THREAD_LOCAL struct rusage *r_usage = NULL;  /* stucture defined in sys/resource.h 
                                          and sys/time.h (timeval) */
static LEED_THREAD_LOCAL char *hostname;

 if (r_usage == NULL) 
 {
   r_usage = (struct rusage *) leed_need(malloc (sizeof(struct rusage)));
   hostname = (char *) leed_need(malloc (STRSZ * sizeof(char)));
   if (gethostname(hostname, STRSZ) != 0)
   {
     snprintf(hostname, STRSZ, "unknown");
   }
   hostname[STRSZ - 1] = '\0';
 }

 getrusage ( RUSAGE_SELF, r_usage );

 new_secs = (double)r_usage->ru_utime.tv_sec + 
        (double)r_usage->ru_utime.tv_usec * 1.e-6;

 if(outp != NULL)
 {
   fprintf(outp,
     "%s\t(leed_cpu_time) total time on %s: %10.6f s, diff: %10.6f s\n", 
                message, hostname, new_secs, new_secs-old_secs);
 }
 old_secs = new_secs;
 return(new_secs - old_secs);
}  /* end of function leed_cpu_time */

/*************************************************************************/
