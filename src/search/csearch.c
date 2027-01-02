/***********************************************************************
GH/29.12.95
CSEARCH main program for search

 Modified:

version 0.1
 GH/23.08.95
 GH/29.12.95 - include option d (initial displacement).
               print version number to log file
 LD/03.04.14 - added double quotes around pathnames to enable spaces
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// cppcheck-suppress missingIncludeSystem
#include <limits.h>
// cppcheck-suppress missingIncludeSystem
#include <errno.h>
#include <math.h>
#include "search.h"
#include "cleed_revision.h"
#include "search_optimizer.h"
#include "sr_alloc.h"

/**********************************************************************/

static const char *sr_consume_arg(int argc, char *argv[], int *i_arg,
                                  const char *missing_msg)
{
  (*i_arg)++;
  if (*i_arg < argc) {
    return argv[*i_arg];
  }
#ifdef ERROR
  fprintf(STDERR,"%s", missing_msg);
#endif
  exit(1);
}

static int sr_parse_positive_int(const char *value, const char *invalid_msg)
{
  char *end = NULL;
  long parsed;

  errno = 0;
  parsed = strtol(value, &end, 10);
  if (end == value || *end != '\0' || errno == ERANGE || parsed <= 0 || parsed > INT_MAX) {
#ifdef ERROR
    fprintf(STDERR,"%s", invalid_msg);
#endif
    exit(1);
  }
  return (int)parsed;
}

static uint64_t sr_parse_seed(const char *value, const char *invalid_msg)
{
  char *end = NULL;
  unsigned long long parsed;

  errno = 0;
  parsed = strtoull(value, &end, 10);
  if (end == value || *end != '\0' || errno == ERANGE) {
#ifdef ERROR
    fprintf(STDERR,"%s", invalid_msg);
#endif
    exit(1);
  }
  return (uint64_t)parsed;
}

static real sr_parse_positive_real(const char *value, const char *invalid_msg)
{
  char *end = NULL;
  double parsed = strtod(value, &end);
  if (end == value || *end != '\0' || !(parsed > 0.0 && parsed < 1.e30)) {
#ifdef ERROR
    fprintf(STDERR,"%s", invalid_msg);
#endif
    exit(1);
  }
  return (real)parsed;
}

static int sr_parse_required_positive_int(int argc, char *argv[], int *i_arg,
                                          const char *missing_msg,
                                          const char *invalid_msg)
{
  const char *value = sr_consume_arg(argc, argv, i_arg, missing_msg);
  return sr_parse_positive_int(value, invalid_msg);
}

static uint64_t sr_parse_required_seed(int argc, char *argv[], int *i_arg,
                                       const char *missing_msg,
                                       const char *invalid_msg)
{
  const char *value = sr_consume_arg(argc, argv, i_arg, missing_msg);
  return sr_parse_seed(value, invalid_msg);
}

static real sr_parse_required_positive_real(int argc, char *argv[], int *i_arg,
                                            const char *missing_msg,
                                            const char *invalid_msg)
{
  const char *value = sr_consume_arg(argc, argv, i_arg, missing_msg);
  return sr_parse_positive_real(value, invalid_msg);
}

/* --candidate-phases: stop with a message before the first evaluation unless CSEARCH_LEED is the Rust program phsh and
   its variables are set. A search with the fixed tables of another program looks like one with new tables. */
static void sr_check_candidate_programs(void)
{
  static const char *const names[] = { "CSEARCH_LEED", "PHSH_PLAN", "PHASESHIFTS_LEED" };
  char command[4096], line[256] = "";

  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
  {
    const char *value = getenv(names[i]);
    if (value != NULL && value[0] != '\0') continue;
    fprintf(STDERR, "*** error (SEARCH): with --candidate-phases set CSEARCH_LEED to the Rust program phsh, PHSH_PLAN "
            "to the plan of \"phsh seal\" and PHASESHIFTS_LEED to the LEED program: set %s\n", names[i]);
    exit(1);
  }

  /* only cleed_nsym was tested */
  const char *leed = getenv("PHASESHIFTS_LEED");
  for (const char *c = leed; *c != '\0'; c++) if (*c == '/' || *c == '\\') leed = c + 1;
  if (strncmp(leed, "cleed_sym", strlen("cleed_sym")) == 0)
  {
    fprintf(STDERR, "*** error (SEARCH): --candidate-phases cannot be used with cleed_sym (PHASESHIFTS_LEED), "
            "use cleed_nsym\n");
    exit(1);
  }

#ifdef _WIN32
  (void)snprintf(command, sizeof(command), "cmd /S /C \"\"%s\" --version\"", getenv("CSEARCH_LEED"));
  FILE *stream = _popen(command, "r");
#else
  (void)snprintf(command, sizeof(command), "\"%s\" --version", getenv("CSEARCH_LEED"));
  FILE *stream = popen(command, "r");
#endif
  if (stream != NULL && fgets(line, (int)sizeof(line), stream) == NULL) line[0] = '\0';
#ifdef _WIN32
  const int failed = (stream == NULL) || (_pclose(stream) != 0);
#else
  const int failed = (stream == NULL) || (pclose(stream) != 0);
#endif

  if (failed || strncmp(line, "phsh ", 5) != 0 || strstr(line, "(Rust program)") == NULL)
  {
    fprintf(STDERR, "*** error (SEARCH): \"%s\" (CSEARCH_LEED) is not the Rust program phsh, which --candidate-phases "
            "needs. \"--version\" must print a line \"phsh ... (Rust program) ...\"\n", getenv("CSEARCH_LEED"));
    exit(1);
  }
}

int main(int argc, char *argv[])
{

  int i_arg;
  int i_par;
  int i_atoms;
  int ndim;
  int repeat_given = 0;
  const sr_optimizer_def *optimizer;
  sr_optimizer_config opt_cfg;

  real delta;

  char inp_file[STRSZ];
  char bak_file[STRSZ];
  char log_file[STRSZ];

  FILE *log_stream;

/*********************************************************************
  Preset program parameters and
  Decode arguments:

    -d <delta> - (optional) first step of the search, for all methods. The
                simplex method ignores it with the -v option.
    -i <inp_file> - (mandatory input file) overlayer parameters of all 
                    parameters.
    -v <bak_file> - (optional input file) vertex.

    -s <search_type> - (optional) default is "simplex"
*********************************************************************/

  sr_project = (char *) malloc(STRSZ * sizeof(char) );
  if (sr_project == NULL) {
    fprintf(STDERR, "*** error (SEARCH): allocation error (sr_project)\n");
    exit(1);
  }
  (void)snprintf(sr_project, STRSZ, "%s", "search");

  delta = DPOS;
  (void)snprintf(inp_file, sizeof(inp_file), "%s", "---");
  (void)snprintf(bak_file, sizeof(bak_file), "%s", "---");

  optimizer = sr_optimizer_by_type(SR_SIMPLEX);
  sr_optimizer_config_init(&opt_cfg);
  sr_optimizer_config_from_env(&opt_cfg);

  if (!argc) {search_usage(STDERR);exit(1);}
  
  for (i_arg = 1; i_arg < argc; i_arg++)
  {
    if (argv[i_arg][0] != '-')
    {
      #ifdef ERROR
      fprintf(STDERR,"*** error (SEARCH):\tsyntax error:\n");
      search_usage(STDERR);exit(1);
      #endif
      exit(1);
    }

    /* Read initial displacement */
    if (strcmp(argv[i_arg], "-d") == 0) {
      const char *value = sr_consume_arg(argc, argv, &i_arg,
          "*** error (SEARCH): initial displacement value not given\n");
      delta = sr_parse_positive_real(value,
          "*** error (SEARCH): the initial displacement (option -d) must be a number above 0\n");
      continue;
    }

    /* Read parameter input file */
    if (strcmp(argv[i_arg], "-i") == 0) {
      const char *value = sr_consume_arg(argc, argv, &i_arg,
          "*** error (SEARCH): no input file specified\n");
      (void)snprintf(inp_file, sizeof(inp_file), "%s", value);
      continue;
    }

    /* Read vertex file */
    if (strcmp(argv[i_arg], "-v") == 0) {
      const char *value = sr_consume_arg(argc, argv, &i_arg,
          "*** error (SEARCH): no vertex file specified\n");
      (void)snprintf(bak_file, sizeof(bak_file), "%s", value);
      continue;
    }

    /* Read search type */
    if (strcmp(argv[i_arg], "-s") == 0) {
      const char *value = sr_consume_arg(argc, argv, &i_arg,
          "*** error (SEARCH): no search algorithm specified\n");
      optimizer = sr_optimizer_by_name(value);
      if (!optimizer) {
        #ifdef ERROR
        fprintf(STDERR,
           "*** error (SEARCH): unknown search type \"%s\" (option -s)\n",
           value);
        #endif
        exit(1);
      }
      continue;
    }

    if (strcmp(argv[i_arg], "--max-evals") == 0) {
      opt_cfg.max_evals = sr_parse_required_positive_int(
          argc, argv, &i_arg,
          "*** error (SEARCH): max evals value not given\n",
          "*** error (SEARCH): invalid max evals value\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--max-iters") == 0) {
      opt_cfg.max_iters = sr_parse_required_positive_int(
          argc, argv, &i_arg,
          "*** error (SEARCH): max iters value not given\n",
          "*** error (SEARCH): invalid max iters value\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--seed") == 0) {
      opt_cfg.seed = sr_parse_required_seed(
          argc, argv, &i_arg,
          "*** error (SEARCH): seed value not given\n",
          "*** error (SEARCH): invalid seed value\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--pso-swarm") == 0) {
      opt_cfg.pso_swarm_size = sr_parse_required_positive_int(
          argc, argv, &i_arg,
          "*** error (SEARCH): PSO swarm size not given\n",
          "*** error (SEARCH): invalid PSO swarm size\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--pso-inertia") == 0) {
      opt_cfg.pso_inertia = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): PSO inertia not given\n",
          "*** error (SEARCH): invalid PSO inertia\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--pso-c1") == 0) {
      opt_cfg.pso_c1 = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): PSO c1 not given\n",
          "*** error (SEARCH): invalid PSO c1\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--pso-c2") == 0) {
      opt_cfg.pso_c2 = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): PSO c2 not given\n",
          "*** error (SEARCH): invalid PSO c2\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--pso-vmax") == 0) {
      opt_cfg.pso_vmax = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): PSO vmax not given\n",
          "*** error (SEARCH): invalid PSO vmax\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--de-pop") == 0) {
      opt_cfg.de_population = sr_parse_required_positive_int(
          argc, argv, &i_arg,
          "*** error (SEARCH): DE population not given\n",
          "*** error (SEARCH): invalid DE population\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--de-weight") == 0) {
      opt_cfg.de_weight = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): DE weight not given\n",
          "*** error (SEARCH): invalid DE weight\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--de-cr") == 0) {
      opt_cfg.de_crossover = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): DE crossover not given\n",
          "*** error (SEARCH): invalid DE crossover rate\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--de-span") == 0) {
      opt_cfg.de_init_span = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): DE span not given\n",
          "*** error (SEARCH): invalid DE span\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--repeat") == 0) {
      opt_cfg.repeats = sr_parse_required_positive_int(
          argc, argv, &i_arg,
          "*** error (SEARCH): number of new simplices not given\n",
          "*** error (SEARCH): invalid number of new simplices (option --repeat)\n");
      repeat_given = 1;
      continue;
    }

    if (strcmp(argv[i_arg], "--scan-points") == 0) {
      opt_cfg.scan_points = sr_parse_required_positive_int(
          argc, argv, &i_arg,
          "*** error (SEARCH): number of structures in the scan not given\n",
          "*** error (SEARCH): invalid number of structures in the scan\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--scan-span") == 0) {
      opt_cfg.scan_span = sr_parse_required_positive_real(
          argc, argv, &i_arg,
          "*** error (SEARCH): span of the scan not given\n",
          "*** error (SEARCH): invalid span of the scan\n");
      continue;
    }

    if (strcmp(argv[i_arg], "--candidate-phases") == 0) {
      sr_candidate_phases = 1;
      continue;
    }

    /* help */
    if ((strcmp(argv[i_arg], "-h") == 0) ||
        (strcmp(argv[i_arg], "--help") == 0)) {
      search_usage(STDOUT);
      exit(0);
    }

    /* version information */
    if ((strcmp(argv[i_arg], "-V") == 0) ||
        (strcmp(argv[i_arg], "--version") == 0)) {
      search_info();
      exit(0);
    }

    #ifdef ERROR
    fprintf(STDERR, "*** error (SEARCH): unknown option \"%s\", see csearch -h\n", argv[i_arg]);
    #endif
    exit(1);
  }  /* for i_arg */

#ifdef __EMSCRIPTEN__
  if (sr_candidate_phases)
  {
    fprintf(STDERR, "*** error (SEARCH): --candidate-phases is not available in the WebAssembly build, "
            "which cannot start phsh. Use a native build\n");
    exit(1);
  }
#endif

/*********************************************************************
  Check arguments:
  - check existence of inp_file.
  - only the methods with a simplex can continue from a vertex file.
*********************************************************************/

  if(strncmp(inp_file, "---", 3) == 0)
  {
    #ifdef ERROR
    fprintf(STDERR,
      "*** error (SEARCH): no parameter input file (option -i) specified\n");
    #endif
    exit(1);
  }

  if (strcmp(bak_file, "---") != 0 && optimizer != NULL &&
      optimizer->type != SR_SIMPLEX && optimizer->type != SR_SIM_ANNEALING)
  {
    #ifdef ERROR
    fprintf(STDERR,
      "*** error (SEARCH): \"%s\" cannot continue from a vertex file (option -v)\n",
      optimizer->name);
    #endif
    exit(1);
  }

  if (repeat_given && optimizer != NULL && optimizer->type != SR_SIMPLEX)
  {
    #ifdef ERROR
    fprintf(STDERR, "*** error (SEARCH): only the simplex method can use --repeat, not \"%s\"\n", optimizer->name);
    #endif
    exit(1);
  }

  /* the scan changes the bulk file, which phsh does not accept, and pso and de do not begin with the start */
  if (sr_candidate_phases && optimizer != NULL && optimizer->type != SR_SIMPLEX && optimizer->type != SR_POWELL &&
      optimizer->type != SR_SIM_ANNEALING)
  {
    fprintf(STDERR, "*** error (SEARCH): with --candidate-phases only the methods simplex, powell and annealing can be "
            "used, not \"%s\"\n", optimizer->name);
    exit(1);
  }
  if (sr_candidate_phases && strcmp(bak_file, "---") != 0)
  {
    fprintf(STDERR, "*** error (SEARCH): --candidate-phases cannot be used with -v\n");
    exit(1);
  }

/***********************************************************************
  Read input and assign external variables.
  Build name of log file.
***********************************************************************/

  fprintf(STDCTR,"(SEARCH): sr_project  = %s\n", sr_project);

  sr_rdinp(inp_file);

  fprintf(STDCTR,"(SEARCH): sr_project  = %s\n", sr_project);

  if (sr_candidate_phases)
  {
    if (sr_search->sr_angle)     /* the angles change the bulk file, which phsh does not accept */
    {
      fprintf(STDERR, "*** error (SEARCH): --candidate-phases cannot be used with the angle search (\"sa:\")\n");
      exit(1);
    }
    fprintf(STDERR, "*** warning (SEARCH): best files (.pmin, .rmin, .bmin) may be from an earlier search "
                    "or an incomplete run unless this search reports a completed result\n");
    sr_check_candidate_programs();
  }

  /* build log file */
  (void)snprintf(log_file, sizeof(log_file), "%s.log", sr_project);

  /* dimension of the search */
  ndim = sr_search->n_par;

  #ifdef CONTROL
  fprintf(STDCTR,"(SEARCH): project name  = %s\n", sr_project);
  fprintf(STDCTR,"(SEARCH): log file name = %s\n", log_file);
  fprintf(STDCTR,"(SEARCH): dimension = %d\n", ndim);
  #endif

/***********************************************************************
  Write header and geometrical details to log file
***********************************************************************/

  if( (log_stream = fopen(log_file, "w")) == NULL) { OPEN_ERROR(log_file); }

  fprintf(log_stream,"CSEARCH - version %s\n", SR_VERSION);
  fprintf(log_stream,"=> Revision: %s\n\n", CLEED_REVISION);
  fprintf(log_stream,"=> Atoms in search:\n\n");
  for(i_atoms = 0; (sr_atoms + i_atoms)->type != I_END_OF_LIST; i_atoms ++)
  {
    fprintf(log_stream,"%d \"%s\": (%6.3f, %6.3f, %6.3f) ref: %d nref: %d",
            i_atoms, 
            (sr_atoms + i_atoms)->name,
            (sr_atoms + i_atoms)->x, 
            (sr_atoms + i_atoms)->y, 
            (sr_atoms + i_atoms)->z,
            (sr_atoms + i_atoms)->ref, 
            (sr_atoms + i_atoms)->nref);
    fprintf(log_stream," r_min: %.3f\n", (sr_atoms + i_atoms)->r_min);

    if(!sr_search->z_only)
    {
      fprintf(log_stream,"x_par:\t");
      for(i_par = 1; i_par <= sr_search->n_par_geo; i_par ++)
      { 
        fprintf(log_stream,"%.3f ", 
                (sr_atoms+i_atoms)->x_par[i_par]); 
      }
      fprintf(log_stream,"\ny_par:\t");
      for(i_par = 1; i_par <= sr_search->n_par_geo; i_par ++)
      { 
        fprintf(log_stream,"%.3f ", 
               (sr_atoms+i_atoms)->y_par[i_par]); 
      }
      fprintf(log_stream,"\n");
    }
    fprintf(log_stream,"z_par:\t");
    for(i_par = 1; i_par <= sr_search->n_par_geo; i_par ++)
    { 
      fprintf(log_stream,"%.3f ", 
              (sr_atoms+i_atoms)->z_par[i_par]); 
    }
    fprintf(log_stream,"\n\n");
  }

  sr_close_log(log_stream);

  log_stream = fopen(log_file, "a");
  if (log_stream == NULL) { OPEN_ERROR(log_file); }
  fprintf(log_stream, "=> Optimizer: %s\n", optimizer ? optimizer->name : "simplex");
  sr_optimizer_log_config(log_stream, &opt_cfg);
  if (sr_candidate_phases) fprintf(log_stream, "=> New phase shifts for each structure (--candidate-phases)\n");
  sr_close_log(log_stream);

/***********************************************************************
  Perform the search according to the selected algorithm.
***********************************************************************/

  if (!optimizer) {
    optimizer = sr_optimizer_by_type(SR_SIMPLEX);
  }
  sr_search->par_min = sr_alloc_vector((size_t)ndim);
  if (sr_search->par_min == NULL)
  {
    #ifdef ERROR
    fprintf(STDERR, "*** error (SEARCH): allocation failure\n");
    #endif
    exit(1);
  }
  if (sr_optimizer_run(optimizer, &opt_cfg, ndim, delta, bak_file, log_file) != 0)
  {
    #ifdef ERROR
    fprintf(STDERR,
           "*** error (SEARCH): failed to run search type\n");
    #endif
    exit(1);
  }

/***********************************************************************
  sr_evalrf does not calculate structures with a penalty above 1, except
  the first two. If no other structure was calculated, *.pmin and *.rmin are
  one of these.
***********************************************************************/

  if (!(sr_search->rtot_min < HUGE_VAL))
  {
    log_stream = fopen(log_file, "a");
    if (log_stream == NULL) { OPEN_ERROR(log_file); }
    fprintf(log_stream, "\n=> No useful result: no structure was calculated, theta was too large\n");
    sr_close_log(log_stream);
    #ifdef ERROR
    fprintf(STDERR,
           "*** error (SEARCH): no structure was calculated, because theta was never below %.3f degrees. "
           "If there are files \"%s.pmin\", \"%s.bmin\" and \"%s.rmin\", they are from an earlier search\n",
           MAX_THETA, sr_project, sr_project, sr_project);
    #endif
    exit(1);
  }
  if (sr_search->rgeo_min > 1.)
  {
    log_stream = fopen(log_file, "a");
    if (log_stream == NULL) { OPEN_ERROR(log_file); }
    fprintf(log_stream, "\n=> No useful result: no geometry inside the limits was found (zr, rm)\n");
    sr_close_log(log_stream);
    #ifdef ERROR
    fprintf(STDERR,
           "*** error (SEARCH): no geometry inside the limits was found (penalty rg = %.4f of the best structure). "
           "Check \"zr:\", \"rm:\" and the start positions in \"%s\"\n",
           sr_search->rgeo_min, inp_file);
    #endif
    exit(1);
  }

/* The same line for all methods. The simplex method also prints values of structures outside the limits. */
  log_stream = fopen(log_file, "a");
  if (log_stream == NULL) { OPEN_ERROR(log_file); }
  if (sr_search->lost_min > 0.)
  {
    fprintf(log_stream, "\n=> Not all measured beams exist at all their energies in the best structure: %.4f of the R factor",
            sr_search->lost_min);
    fprintf(STDWAR, "* warning (SEARCH): at least one measured beam of \"%s.ctr\" does not exist at all its energies in the best "
            "structure. This adds %.4f to the R factor, 10 for a beam without any intensities. Check the angle, or remove the "
            "beam\n", sr_project, sr_search->lost_min);
  }
  if (sr_candidate_phases)
  {
    fprintf(log_stream, "\n=> Evaluations: %d, forbidden by limits: %d, forbidden by overlap: %d\n",
            sr_evaluations, sr_forbidden_limits, sr_forbidden_overlap);
  }
  fprintf(log_stream, "\n=> Result, the best structure inside the limits: R factor + penalty = %.4f, "
          "files %s.pmin, %s.bmin and %s.rmin\n", sr_search->rtot_min, sr_project, sr_project, sr_project);
  sr_close_log(log_stream);
  sr_free_vector(sr_search->par_min);

  if (sr_log_incomplete || sr_vertex_incomplete)
  {
    fprintf(STDERR, "*** error (SEARCH): the file \"%s.%s\" is not complete, a part of it could not be written. "
            "Is the disk full?\n", sr_project, sr_log_incomplete ? "log" : "ver");
    exit(1);
  }
  return 0;
  
}  /* end of main */

/**********************************************************************/
