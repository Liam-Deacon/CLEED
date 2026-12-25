/***********************************************************************
GH/29.12.95
 File contains:

  sr_sa(int ndim, real dpos, const char *bak_file, const char *log_file)
 Perform a search according to SIMULATED ANNEALING
 Driver for the function sr_sa_optimize (file sr_annealing.c)

Changes
GH/20.09.95 - Creation (copy from srsx.c)
GH/29.12.95 - insert dpos in parameter list: initial displacement
              can be specified through a command line option.

***********************************************************************/

/**
 * @file srsa.c
 * @brief SEARCH driver for simulated annealing.
 */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>
// cppcheck-suppress missingIncludeSystem
#include <stdint.h>

#include "search.h"
#include "search_optimizer.h"
#include "sr_alloc.h"
#include "sr_simplex.h"

#define SA_TEMP_MAX  0.2          /* a rise of the R factor by 0.24 has then the probability 0.3 */

/**********************************************************************/

uint64_t sa_idum = 0;             /* seed for random number generator */

static FILE *sr_sa_open_log_append(const char *log_file)
{
  FILE *log_stream = fopen(log_file, "a");
  if (log_stream == NULL) {
    OPEN_ERROR(log_file);
    exit(1);
  }
  return log_stream;
}

/** @brief Start from the best vertex of a simplex. Its value may be from other data and is calculated again. */
static int sr_sa_read_start(const char *bak_file, int ndim, real *x)
{
  sr_simplex_buffers b;
  if (sr_simplex_buffers_alloc(&b, ndim) != 0) return -1;

  const int rc = sr_rdver(bak_file, b.y, b.p, ndim);
  if (rc == 1) {
    int best = 1;
    for (int i = 2; i <= b.mpar; i++) {
      if (b.y[i] < b.y[best] || isnan(b.y[best])) best = i;
    }
    sr_simplex_copy_point(x, b.p[best], ndim);
  }
  sr_simplex_buffers_free(&b);
  return rc == 1 ? 0 : -1;
}

void sr_sa(int ndim, real dpos, const char *bak_file, const char *log_file)
{
  real *x = sr_alloc_vector((size_t)ndim);       /* all parameters are 0 */
  sr_search->par_min = sr_alloc_vector((size_t)ndim);
  if (x == NULL || sr_search->par_min == NULL)
  {
    fprintf(STDERR, "*** error (sr_sa): allocation failure\n");
    exit(1);
  }

  /***********************************************************************
    SIMULATED ANNEALING
  ***********************************************************************/

  sr_sa_cfg cfg;
  sr_sa_cfg_init(&cfg, dpos);
  if (sr_eval_limit > 0) cfg.max_evals = sr_eval_limit;
  cfg.max_iters = sr_sa_iter_limit;
  cfg.temp_max = SA_TEMP_MAX;
  cfg.seed = sr_optimizer_get_seed();

  FILE *log_stream = sr_sa_open_log_append(log_file);
  fprintf(log_stream, "=> SIMULATED ANNEALING:\n\n");
  if (strcmp(bak_file, "---") != 0)
  {
    fprintf(log_stream, "=> Start from the best vertex in \"%s\"\n", bak_file);
    if (sr_sa_read_start(bak_file, ndim, x) != 0)
    {
      fclose(log_stream);
      fprintf(STDERR, "*** error (sr_sa): failed to read vertex file\n");
      exit(1);
    }
  }
  fprintf(log_stream, "=> Start search (first step = %.4f, last temperature = %.1e)\n",
          (double)cfg.step, (double)cfg.temp_end);
  fclose(log_stream);

  /***********************************************************************
    Enter search function sr_sa_optimize
  ***********************************************************************/

  real rmin = 0.0, temp_start = 0.0;
  int nfunc = 0;
  if (sr_sa_optimize(&cfg, ndim, sr_evalrf, x, &rmin, &nfunc, &temp_start) != 0)
  {
    fprintf(STDERR, "*** error (sr_sa): simulated annealing failed\n");
    exit(1);
  }

  /***********************************************************************
    Write final results to log file
  ***********************************************************************/

#ifdef CONTROL
  fprintf(STDCTR, "(sr_sa): %d function evaluations in sr_sa_optimize\n", nfunc);
#endif

  log_stream = sr_sa_open_log_append(log_file);
  if (temp_start > 0.0) fprintf(log_stream, "\n=> First temperature: %.4f\n", (double)temp_start);
  /* Not x and rmin: they can belong to a structure with a penalty above 1, which was not calculated or not saved.
     Only if no structure was calculated at all, there is nothing else. */
  const int is_saved = sr_search->rtot_min < HUGE_VAL;
  sr_optimizer_log_results(log_stream, "sr_sa", ndim, nfunc, is_saved ? sr_search->par_min : x,
                           is_saved ? sr_search->rtot_min : rmin);
  fclose(log_stream);

  sr_free_vector(sr_search->par_min);
  sr_search->par_min = NULL;
  sr_free_vector(x);
} /* end of function sr_sa */

/***********************************************************************/
