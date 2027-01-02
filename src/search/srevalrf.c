/***********************************************************************
GH/31.03.03
  file contains function:

  real sr_evalrf(const real *par)

 Calculate IV curves and evaluate R factor

 Changes:
GH/15.08.95  - Creation (copy from srcalcrf.c)
GH/11.09.95  - Variable shift (with fixed range and step)
GH/20.11.95  - correct command line for R factor calculation.
GH/01.12.95  - Default program names: cleed, crfac (no full path)
GH/02.09.97  - used environment variables "CSEARCH_LEED" and "CSEARCH_RFAC"
               for program names.
GH/27.11.01  - make R factor range independent of previous shift (needed for SA).
SRP/27.09.02 - inserted a 'flag' for testing purposes, writes a brief message 
               to the control file.
SRP/31.03.03 - Inserted a routine to write the angles to the log file 
               for the angle search
GH/09.08.04  - use modified bulk file *.bsr and copy to *.bmin if a 
               minimum is reached.
LD/30.04.14  - removed dependence on 'cp' system call, now uses 
               copy_file(char* old_filename, char *new_filename) function.

***********************************************************************/
#include <stdio.h>
#include <ctype.h>
#include "strings.h"
#include <time.h>
#include <math.h>
#include <stdlib.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "cleed_string.h"
#include "search.h"
#include "read_number.h"
#include "copy_file.h"

/*
  Define the following parameters if not yet defined in "search_def.h"
*/
#ifndef SR_EVAL_DEF
#define RFAC_TYP    "rp"
#define RFAC_SHIFT_STEP   0.5
#define RFAC_SHIFT_RANGE  5.
#endif

#ifndef FAC_THETA
#define FAC_THETA 5.
#endif

#ifndef FAC_PHI
#define FAC_PHI   50.
#endif


static FILE *open_log(const char *log_file)
{
 FILE *log_stream = fopen(log_file, "a");

 if (log_stream == NULL) { OPEN_ERROR(log_file); exit(1); }
 return log_stream;
}

#define SYS_ERROR_TO_LOG(x)   log_stream = open_log(log_file); \
     fprintf(log_stream,"*** system call \"%s\" failed ***", x); \
     fclose(log_stream); exit(1)

/* If the disk is full, the log file can be out of reach, too */
#define COPY_ERROR_TO_LOG(x,y) \
     fprintf(STDERR, "*** error (sr_evalrf): could not copy \"%s\" to \"%s\"\n", x, y); \
     log_stream = fopen(log_file, "a"); \
     if(log_stream != NULL) \
     { \
       fprintf(log_stream,"*** copying \"%s\" to \"%s\" failed ***", x, y); \
       fclose(log_stream); \
     } \
     exit(1)

extern struct sratom_str *sr_atoms;
extern struct search_str *sr_search;
extern char *sr_project;

/* Check whether environment variables CSEARCH_LEED and CSEARCH_RFAC exist */
static void check_environment(void)
{
 if(getenv("CSEARCH_LEED") == NULL)
 {
#ifdef ERROR
   fprintf(STDERR, " *** error (sr_evalrf): "
        "CSEARCH_LEED environment variable not defined\n");
#endif
   exit(1);
 }
 
 if(getenv("CSEARCH_RFAC") == NULL)
 {
#ifdef ERROR
   fprintf(STDERR, " *** error (sr_evalrf): "
        "CSEARCH_RFAC environment variable not defined\n");
#endif
   exit(1);
 }
}

/* Penalty of the geometry. no_theta is set if the LEED program cannot calculate this angle. */
static real penalty(const real *par, int *no_theta)
{
 real rgeo = sr_ckgeo(par);

 *no_theta = 0;
 if(sr_search->sr_angle)
 {
   const real theta = R_fabs(sr_search->theta_0 + par[sr_search->i_par_theta] * FAC_THETA);
   if(theta >= MAX_THETA)
   {
     *no_theta = 1;
     rgeo += 2. + theta - MAX_THETA;        /* always above 1 */
   }
 }
 return(rgeo);
}

/* Exit code of the LEED program for a structure which it does not calculate, with --candidate-phases */
#define LEED_FORBIDDEN 6

/* system() gives the exit code itself on Windows, elsewhere a status which contains it. */
static int is_exit_code(int status, int code)
{
#ifdef _WIN32
 return(status == code);
#else
 return(WIFEXITED(status) && (WEXITSTATUS(status) == code));
#endif
}

static void log_parameters(FILE *log_stream, const real *par);

/***********************************************************************
  A structure which is forbidden with --candidate-phases: no R factor, a line in the log file and a fixed high score. It does not depend on the structures before. The start structure must be allowed.
***********************************************************************/
static real forbidden(const char *log_file, const real *par, real rgeo, const char *reason)
{
 FILE *log_stream = open_log(log_file);
 const time_t t_time = time(NULL);
 const real score = SR_FORBIDDEN + rgeo;

 fprintf(log_stream, "#%3d par:", sr_evaluations);
 log_parameters(log_stream, par);
 fprintf(log_stream, " forbidden: %s rg:%.4f rt:%.4f  dt: %s", reason, rgeo, score,
         asctime(localtime(&t_time)));
 sr_close_log(log_stream);

 if (sr_evaluations == 1)
 {
   fprintf(STDERR, "*** error (sr_evalrf): the start structure is forbidden (%s). Change the positions, \"zr:\" or "
           "\"rm:\"\n", reason);
   exit(1);
 }
 if (strcmp(reason, "limits") == 0) sr_forbidden_limits ++;
 else sr_forbidden_overlap ++;
 return(score);
}

/***********************************************************************
  IV curves and R factor of the structure in par_file and *.bsr.
  The LEED program warns for each energy that a rough structure does not use
  all phase shifts. These lines go to the file *.out, not to the user.
***********************************************************************/
/* A successful candidate must produce at least one nonblank, noncomment line. The native phsh
   also validates the completeness of its numerical result. */
static int result_has_data(const char *path)
{
 FILE *stream = fopen(path, "r");
 int c, at_start = 1, found = 0, bad;
 if (stream == NULL) return 0;
 while ((c = getc(stream)) != EOF)
 {
   if (c == '\n') { at_start = 1; continue; }
   if (!at_start || isspace(c)) continue;
   at_start = 0;
   if (c != '#') found = 1;
 }
 bad = ferror(stream);
 if (fclose(stream) != 0) bad = 1;
 return(found && !bad);
}

static real calculate(const char *par_file, const char *log_file, int rough, real *shift, real *lost_beams,
                      int *overlap)
{
 char line_buffer[4096];
 FILE *io_stream, *log_stream;
 real range;
 real rfac = 0.;
 const char *lost;
 int iaux;
 *overlap = 0;

/* The curves of the structure before, which can be a rough one, must never count for this one. */
 (void)snprintf(line_buffer, sizeof(line_buffer), "%s.res", sr_project);
 io_stream = fopen(line_buffer, "w");
 if (io_stream == NULL) { OPEN_ERROR(line_buffer); exit(1); }
 if (fclose(io_stream) != 0 && sr_candidate_phases) { OPEN_ERROR(line_buffer); exit(1); }

/* Added quotation for filepath safety. On Windows, wrap the whole command in cmd /S /C ""..."" so redirection is parsed correctly. */
#ifdef _WIN32
 (void)snprintf(line_buffer, sizeof(line_buffer),
         "cmd /S /C \"\"%s\" -b \"%s.bsr\" -i \"%s\" -o \"%s.res\" > \"%s.out\"%s\"",
         getenv("CSEARCH_LEED"),      /* LEED program name */
         sr_project,                  /* project name for modified bulk file */
         par_file,                    /* parameter file for overlayer */
         sr_project,                  /* project name for results file */
         sr_project,                  /* project name for output file */
         rough ? " 2>&1" : "");
#else
 (void)snprintf(line_buffer, sizeof(line_buffer),
         "\"%s\" -b \"%s.bsr\" -i \"%s\" -o \"%s.res\" > \"%s.out\"%s",
         getenv("CSEARCH_LEED"),      /* LEED program name */
         sr_project,                  /* project name for modified bulk file */
         par_file,                    /* parameter file for overlayer */
         sr_project,                  /* project name for results file */
         sr_project,                  /* project name for output file */
         rough ? " 2>&1" : "");
#endif

#ifdef CONTROL
 fprintf(STDCTR,"(sr_evalrf): calculate IV curves:\n %s\n", line_buffer);
#endif

 const int status = system(line_buffer);
 if (sr_candidate_phases && is_exit_code(status, LEED_FORBIDDEN))
 {
   *overlap = 1;
   return(SR_FORBIDDEN);
 }
 if (status)
 {
   if (rough) fprintf(STDERR, "*** error (sr_evalrf): the LEED program has failed, its messages are in \"%s.out\"\n", sr_project);
   SYS_ERROR_TO_LOG(line_buffer);
 }

 if (sr_candidate_phases)
 {
   char result_path[sizeof(line_buffer)];
   const int length = snprintf(result_path, sizeof(result_path), "%s.res", sr_project);
   if (length < 0 || (size_t)length >= sizeof(result_path) || !result_has_data(result_path))
   {
     fprintf(STDERR, "*** error (sr_evalrf): no data in \"%s\" after phsh\n", result_path);
     SYS_ERROR_TO_LOG(line_buffer);
   }
 }

 /***********************************************************************
  Calculate R factor
***********************************************************************/

/* With another angle a measured beam can disappear. This angle is wrong, but the search must go on, and it must not find a
   smaller R factor because of the beam which is missing. */
 lost = sr_search->sr_angle ? " -l" : "";

/* changed for Sim. Ann.: range is independent of previous shift. */

/* The shifts are multiples of the step, so that 0 is one of them, and not larger than the limit. */
 range = RFAC_SHIFT_STEP * floor(sr_search->rf_range / RFAC_SHIFT_STEP + 1.e-9);

#ifdef _WIN32
 (void)snprintf(line_buffer, sizeof(line_buffer),
         "cmd /S /C \"\"%s\" -t \"%s.res\" -c \"%s.ctr\" -r \"%s\" -s %.2f,%.2f,%.2f%s > \"%s.dum\"\"",
         getenv("CSEARCH_RFAC"),      /* R factor program name */
         sr_project,                  /* project name for the. file */
         sr_project,                  /* project name for control file */
         sr_search->rf_type,          /* type of R factor */
         (range > 0.) ? -range : 0.,  /* initial shift (no "-0.00") */
         range,                       /* final shift */
         RFAC_SHIFT_STEP,             /* step of shift */
         lost,
         sr_project);                 /* project name for output file */
#else
 (void)snprintf(line_buffer, sizeof(line_buffer),
         "\"%s\" -t \"%s.res\" -c \"%s.ctr\" -r \"%s\" -s %.2f,%.2f,%.2f%s > \"%s.dum\"",
         getenv("CSEARCH_RFAC"),      /* R factor program name */
         sr_project,                  /* project name for the. file */
         sr_project,                  /* project name for control file */
         sr_search->rf_type,          /* type of R factor */
         (range > 0.) ? -range : 0.,  /* initial shift (no "-0.00") */
         range,                       /* final shift */
         RFAC_SHIFT_STEP,             /* step of shift */
         lost,
         sr_project);                 /* project name for output file */
#endif

#ifdef CONTROL
 fprintf(STDCTR,"(sr_evalrf): calculate R factor:\n %s\n", line_buffer);
#endif

 if (system (line_buffer)) {SYS_ERROR_TO_LOG(line_buffer);}

/* Read R factor value from output file */

 (void)snprintf(line_buffer, sizeof(line_buffer), "%s.dum", sr_project);
 io_stream = fopen(line_buffer, "r");

 iaux = 0;
 *lost_beams = 0.;
 while( (io_stream != NULL) && (iaux != 1) && (fgets(line_buffer, STRSZ, io_stream) != NULL) )
 {
   real value;
   const char *text = read_number(line_buffer, " \t", &rfac);     /* not "nan" */

   if (text == NULL) continue;
   text += strspn(text, " \t");
   text += strcspn(text, " \t");                                   /* RR */
   if (read_number(text, " \t\r\n", &value) == NULL) continue;
   *shift = value;
   text = strstr(line_buffer, "lost beams: ");                    /* only with -l */
   if (text != NULL) (void)read_number(text + strlen("lost beams: "), " \t\r\n", lost_beams);
   iaux = 1;
 }

/* Stop with error message if reading error */
 if( (io_stream == NULL) || (iaux != 1) )
 {
   log_stream = open_log(log_file);
   fprintf(log_stream,"*** error while reading output from %s\n",
           getenv("CSEARCH_RFAC"));
   sr_close_log(log_stream);
   fprintf(STDERR,"*** error (sr_evalrf): no R factor in \"%s.dum\"\n", sr_project);
   exit(1);
 }

 fclose (io_stream);

#ifdef CONTROL
 fprintf(STDCTR," rfac = %.4f\n", rfac);
#endif

 return(rfac);
}

/* Parameters of a structure in the log file, angles in degrees */
static void log_parameters(FILE *log_stream, const real *par)
{
 for(int i_par = 1; i_par <= sr_search->n_par_geo; i_par++)
   fprintf(log_stream," %.3f", par[i_par]);

 if(sr_search->sr_angle)
 {
   fprintf(log_stream," theta:%.2f",(par[sr_search->i_par_theta]*FAC_THETA));
   fprintf(log_stream," phi:%.2f",  (par[sr_search->i_par_phi  ]*FAC_PHI)  );
 }
}

real sr_evalrf(const real *par)

/***********************************************************************

 - check geometry
 - set up inputfile for IV program ( ... )
 - calculate IV curves (program "cleed")
 - calculate R-factor (program "crfac")

***********************************************************************/
{
static real rtot_min = 0.;   /* R factor + penalty (the function which is minimised) of the best structure */
static real rfac_max = 0.;
static real shift = 0.;
static int n_eval  = 0;
static int n_calc  = 0;

	int i_par;
	int no_theta = 0;          /* no LEED calculation with this angle */
	real rgeo = 0.;
	real rfac = 0.;
	real lost_beams = 0.;

struct tm *l_time;
time_t t_time;

char log_file[STRSZ];
char par_file[STRSZ];

FILE *log_stream;

/***********************************************************************
  Set initial values
***********************************************************************/
 n_eval ++;
 sr_evaluations = n_eval;
 (void)snprintf(log_file, sizeof(log_file), "%s.log", sr_project);
 (void)snprintf(par_file, sizeof(par_file), "%s.par", sr_project);

 check_environment();

/***********************************************************************
  Geometry assessment
***********************************************************************/

#ifdef SHORTCUT
 fprintf(STDCTR,"(sr_evalrf %d) SHORTCUT:", n_eval);
#endif

 rgeo = penalty(par, &no_theta);

#ifdef CONTROL
#ifdef SHORTCUT
 fprintf(STDCTR," rgeo = %.4f", rgeo);
#else
 fprintf(STDCTR," rgeo = %.4f\n", rgeo);
#endif
#endif

/***********************************************************************
  Return (rfac_max + rgeo), if the test geometry is seriously 
  outside the limits.
  Calculate IV curves otherwise.
***********************************************************************/

/*
*/
 /* With new phase shifts the score must not depend on the structures before, as rfac_max does. */
 if (sr_candidate_phases && (rgeo > 1.)) return(forbidden(log_file, par, rgeo, "limits"));

 if( (rgeo > 1.) && ((n_calc > 1) || no_theta) )
 {
   if(n_calc == 0) sr_search->rgeo_min = rgeo;        /* no structure was calculated yet */
#ifdef CONTROL
   fprintf(STDCTR," return rfac_max: %.4f rtot = %.4f\n", 
           rfac_max, rgeo + rfac_max);
#endif
   log_stream = open_log(log_file);

   fprintf(log_stream,"#%3d par:", n_eval);
   for(i_par=1; i_par <= sr_search->n_par; i_par++)
     fprintf(log_stream," %.3f", par[i_par]);
   fprintf(log_stream," **rfmax: %.4f** rg:%.4f rt:%.4f ",
           rfac_max, rgeo, rfac_max + rgeo);

   t_time = time(NULL);
   l_time = localtime(&t_time);
   fprintf(log_stream," dt: %s", asctime(l_time) );

   sr_close_log(log_stream);
   return(rfac_max + rgeo);
 }

/***********************************************************************
  Calculate IV curves
***********************************************************************/

 n_calc ++;
 sr_mkinp(par, n_calc, par_file);

#ifdef SHORTCUT

 rfac = 0.;
 for (i_par = 1; i_par <= sr_search->n_par; i_par ++)
   rfac += 1 - cos(PI*(par[i_par] - 2.3)) + 
           R_fabs(par[i_par] - 2.3);
 rfac /= sr_search->n_par;

#ifdef CONTROL
 fprintf(STDCTR," rfac = %.4f rtot = %.4f\n", rfac, rgeo + rfac);
#endif

 rfac_max = MAX(rfac, rfac_max);

#else

 int overlap;
 rfac = calculate(par_file, log_file, 0, &shift, &lost_beams, &overlap);
 if (overlap)
 {
   n_calc --;        /* the number in *.pmin counts the lines with an R factor */
   return(forbidden(log_file, par, rgeo, "overlap"));
 }

/***********************************************************************
  If this is the minimum of R factor + penalty copy *.res file to *.rmin.
  Without the penalty this could be a geometry outside the limits.
  A geometry with a penalty above 1 is only the best one if no other one
  was calculated.
***********************************************************************/

 if( (n_calc == 1) ||
     (((rgeo > 1.) == (sr_search->rgeo_min > 1.)) ? (rfac + rgeo < rtot_min) : (rgeo <= 1.)) )
 {
   /* removed dependence on cp system call (no VLA for MSVC builds) */
   const size_t project_len = cleed_strnlen(sr_project, 4096);
   if (!sr_project || project_len == 0 || project_len >= 4096)
   {
     fprintf(STDERR, "*** error (sr_evalrf): invalid project name\n");
     exit(1);
   }

   const size_t path_len = project_len + 6;
   char *old_path = (char *)malloc(path_len);
   char *new_path = (char *)malloc(path_len);
   if (!old_path || !new_path)
   {
     free(old_path);
     free(new_path);
     fprintf(STDERR, "*** error (sr_evalrf): allocation error\n");
     exit(1);
   }
   
   /* res file */
   snprintf(old_path, path_len, "%s.res", sr_project);
   snprintf(new_path, path_len, "%s.rmin", sr_project);
   if (copy_file(old_path, new_path)) 
   {
     COPY_ERROR_TO_LOG(old_path, new_path);
   }
   
   /* par file */
   snprintf(old_path, path_len, "%s.par", sr_project);
   snprintf(new_path, path_len, "%s.pmin", sr_project);
   if (copy_file(old_path, new_path)) 
   {
     COPY_ERROR_TO_LOG(old_path, new_path);
   }
   
   /* bsr file */
   snprintf(old_path, path_len, "%s.bsr", sr_project);
   snprintf(new_path, path_len, "%s.bmin", sr_project);
   if (copy_file(old_path, new_path)) 
   {
     COPY_ERROR_TO_LOG(old_path, new_path);
   }

   rtot_min = rfac + rgeo;
   sr_search->rgeo_min = rgeo;
   sr_search->rtot_min = rtot_min;
   sr_search->lost_min = lost_beams;
   for(i_par = 1; (sr_search->par_min != NULL) && (i_par <= sr_search->n_par); i_par++)
     sr_search->par_min[i_par] = par[i_par];

   free(old_path);
   free(new_path);
 }

 rfac_max = MAX(rfac, rfac_max);
#endif /* SHORTCUT */

/***********************************************************************
  Write parameters, R factor and time to *.log file
***********************************************************************/

 log_stream = open_log(log_file);

 fprintf(log_stream,"#%3d par:", n_eval);
 log_parameters(log_stream, par);
 fprintf(log_stream," rf:%.4f sh: %.2f rg:%.4f rt:%.4f ", 
         rfac, shift, rgeo, rfac + rgeo);

 t_time = time(NULL);
 l_time = localtime(&t_time);
 fprintf(log_stream," dt: %s", asctime(l_time) );

 sr_close_log(log_stream);

/***********************************************************************
  Return R factor
***********************************************************************/

 return (rfac + rgeo);
}

/***********************************************************************
  The same with rough settings, for the scan (sr_scan). Nothing is copied to *.pmin, and the line in the log file
  does not look like the ones of sr_evalrf, because these numbers are not a result.
***********************************************************************/
real sr_evalrf_rough(const real *par)
{
 static int n_calc = 0;
 char log_file[STRSZ], par_file[STRSZ], bulk_file[STRSZ];
 int no_theta;
 real shift, rfac, lost_beams;
 FILE *log_stream;
 const real rgeo = penalty(par, &no_theta);

 if (rgeo > 1.) return(HUGE_VAL);

 check_environment();
 (void)snprintf(log_file, sizeof(log_file), "%s.log", sr_project);
 (void)snprintf(par_file, sizeof(par_file), "%s.par", sr_project);
 (void)snprintf(bulk_file, sizeof(bulk_file), "%s.bsr", sr_project);

 n_calc ++;
 sr_mkinp(par, n_calc, par_file);
 if (sr_scan_rough_bulk(bulk_file) != 0)
 {
   fprintf(STDERR, "*** error (sr_evalrf_rough): could not write \"%s\"\n", bulk_file);
   exit(1);
 }
 int overlap;
 rfac = calculate(par_file, log_file, 1, &shift, &lost_beams, &overlap);

 log_stream = fopen(log_file, "a");
 if (log_stream != NULL)
 {
   fprintf(log_stream, "scan %d:", n_calc);
   log_parameters(log_stream, par);
   fprintf(log_stream, " rough:%.4f sh: %.2f rg:%.4f sum:%.4f\n", rfac, shift, rgeo, rfac + rgeo);
   sr_close_log(log_stream);
 }
 return(rfac + rgeo);
}
