/***********************************************************************
GH/29.12.95
 File contains:

  sr_sx(int ndim, real dpos, char *bak_file, char *log_file)
 Perform a search according to the SIMPLEX METHOD
 Driver for the function sr_amoeba (file sr_amoeba.c)

 Modified:
GH/23.08.95
GH/29.12.95 - insert dpos in parameter list: initial displacement
              can be specified through a command line option.

***********************************************************************/

/**
 * @file srsx.c
 * @brief SEARCH driver for the Nelder–Mead simplex minimiser.
 */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "cleed_memory.h"
#include "search.h"
#include "search_optimizer.h"
#include "sr_alloc.h"
#include "sr_simplex.h"
#include "sr_vertex_stats.h"

/**********************************************************************/

static FILE *sr_sx_open_log_append(const char *log_file)
{
  FILE *log_stream = fopen(log_file, "a");
  if (log_stream == NULL) {
    OPEN_ERROR(log_file);
  }
  return log_stream;
}

/* Largest number of calculations, and how many the first simplex has used */
static int sr_sx_limit = 0;
static int sr_sx_evals = 0;

#define SR_SX_NOT_CALCULATED 1.e30

static real (*sr_sx_func)(const real *) = sr_evalrf;

/* Function value of a corner of the first simplex. The limit is also valid here. */
static real sr_sx_first_eval(const real *par)
{
  if (sr_sx_evals >= sr_sx_limit) return SR_SX_NOT_CALCULATED;
  sr_sx_evals++;
  return sr_sx_func(par);
}

/* The best corner, or the structure in *.pmin. Returns 0 if no structure was calculated. */
static int sr_sx_best(const sr_simplex_buffers *b, real *best, real *value)
{
  int low = 1;

  for (int i = 2; i <= b->mpar; i++) if (b->y[i] < b->y[low]) low = i;
  sr_simplex_copy_point(best, b->p[low], b->ndim);
  *value = b->y[low];
  return sr_optimizer_use_saved(b->ndim, best, value);
}

/* n_known: number of corners which were calculated, less than all only after a very small limit */
static void sr_sx_log_final_simplex(FILE *log_stream, const sr_simplex_buffers *b, int nfunc, int n_known)
{
  fprintf(log_stream, "\n=> No. of function evaluations in sr_amoeba: %3d\n", nfunc);
  fprintf(log_stream, "=> Corners of the last simplex, with R factor + penalty:\n");

  for (int i_par = 1; i_par <= n_known; i_par++ )
  {
    if (i_par == 1) fprintf(log_stream, "%3d:", i_par);
    else fprintf(log_stream, "%3d ", i_par);

    for (int j_par = 1; j_par <= b->ndim; j_par++ ) {
      fprintf(log_stream, "%7.4f ", (double)b->p[i_par][j_par]);
    }
    fprintf(log_stream, "%7.4f\n", (double)b->y[i_par]);
  }

  if (n_known < b->mpar) return;

  real avg_y = 0.0;
  real *avg_p = (real *)cleed_need(sr_alloc_vector((size_t)b->ndim));

  sr_vertex_avg(b->y, b->p, b->ndim, b->mpar, &avg_y, avg_p);

  fprintf(log_stream, "\navg:");
  for (int j_par = 1; j_par <= b->ndim; j_par++) {
    fprintf(log_stream, "%7.4f ", (double)avg_p[j_par]);
  }
  fprintf(log_stream, "%7.4f\n", (double)avg_y);

  sr_free_vector(avg_p);
}

/* The simplex method with the calculations which are left. The ones of the first simplex also count. */
static int sr_sx_minimise(sr_simplex_buffers *b, int *nfunc)
{
  int rc;

  *nfunc = 0;
  if (sr_sx_evals >= sr_sx_limit) return SR_AMOEBA_MAX_EVALS;
  sr_amoeba_eval_limit = sr_sx_limit - sr_sx_evals;
  rc = sr_amoeba(b->p, b->y, b->ndim, R_TOLERANCE, sr_sx_func, nfunc);
  sr_amoeba_eval_limit = sr_sx_limit;
  sr_sx_evals += *nfunc;
  return rc;
}

/* One new simplex around the best structure. *stays: was this the same minimum? */
static int sr_sx_again(sr_simplex_buffers *b, int number, real step, real *start, const char *log_file, int *stays)
{
  FILE *log_stream;
  real before = 0., after = 0., moved = 0.;
  int nfunc = 0, rc;

  if (!sr_sx_best(b, start, &before)) return -1;
  if (sr_sx_limit - sr_sx_evals < b->mpar) return SR_AMOEBA_MAX_EVALS;    /* not enough for its corners */

  log_stream = sr_sx_open_log_append(log_file);
  fprintf(log_stream, "\n=> New simplex %d at the best structure, first step %.4f\n", number, (double)step);
  sr_close_log(log_stream);
  if (sr_simplex_build_at(b, start, step, sr_sx_first_eval) != 0) return -1;
  (void)sr_write_vertex_file((const real **)b->p, b->y, b->ndim);
  rc = sr_sx_minimise(b, &nfunc);
  if (rc != 0 && rc != SR_AMOEBA_MAX_EVALS) return -1;

  (void)sr_sx_best(b, b->x, &after);
  for (int j = 1; j <= b->ndim; j++) moved = MAX(moved, R_fabs(b->x[j] - start[j]));
  *stays = (rc == 0) && (moved <= SR_SX_SAME_PAR) && (R_fabs(before - after) <= R_TOLERANCE);

  log_stream = sr_sx_open_log_append(log_file);
  sr_sx_log_final_simplex(log_stream, b, nfunc, b->mpar);
  fprintf(log_stream, "\n=> New simplex %d: R factor + penalty from %.4f to %.4f, largest change of a parameter %.4f, "
          "%d calculations until now\n", number, (double)before, (double)after, (double)moved, sr_sx_evals);
  sr_close_log(log_stream);
  return rc;
}

int sr_sx_repeat(sr_simplex_buffers *b, real dpos, int repeats, real (*func)(const real *), int limit,
                 const char *log_file, int *evals)
{
  int rc = 0, n_same = 0;
  real *start;

  if (b == NULL || func == NULL || log_file == NULL || evals == NULL || !(dpos > 0.)) return -1;
  start = sr_alloc_vector((size_t)b->ndim);
  if (start == NULL) return -1;

  sr_sx_func = func;
  sr_sx_limit = limit;
  sr_sx_evals = *evals;
  /* One simplex alone can come back to its start in a valley which is not parallel to a parameter. So two of them, with
     steps in both directions, must end there. */
  for (int number = 1; number <= repeats && rc == 0 && n_same < 2; number++)
  {
    int stays = 0;
    rc = sr_sx_again(b, number, (number % 2 != 0) ? -dpos : dpos, start, log_file, &stays);
    n_same = stays ? n_same + 1 : 0;
  }
  *evals = sr_sx_evals;
  sr_sx_func = sr_evalrf;
  sr_free_vector(start);
  return (rc == 0 && n_same < 2) ? SR_SX_MOVES : rc;
}

static void sr_sx_run_repeats(sr_simplex_buffers *b, real dpos, const char *log_file)
{
  int evals = sr_sx_evals;
  const int limit = sr_sx_limit;
  const int rc = sr_sx_repeat(b, dpos, sr_simplex_repeats, sr_evalrf, limit, log_file, &evals);
  FILE *log_stream;

  if (rc != 0 && rc != SR_SX_MOVES && rc != SR_AMOEBA_MAX_EVALS)
  {
    fprintf(STDERR, "*** error (sr_sx): the search with a new simplex failed\n");
    exit(1);
  }
  log_stream = sr_sx_open_log_append(log_file);
  if (rc == 0) fprintf(log_stream, "\n=> Two new simplices end at the same structure\n");
  else if (rc == SR_AMOEBA_MAX_EVALS && evals < limit)
    fprintf(log_stream, "\n=> No new simplex: only %d of %d calculations are left (--max-evals)\n", limit - evals, limit);
  else if (rc == SR_AMOEBA_MAX_EVALS) sr_optimizer_log_limit(log_stream, limit, limit);
  else
  {
    fprintf(log_stream, "\n=> There were no two new simplices in a row which ended at the same structure (--repeat %d)\n", sr_simplex_repeats);
    fprintf(STDWAR, "* warning (sr_sx): of %d new simplices no two in a row ended at the same structure. The minimum is perhaps "
            "not reached: use a larger --repeat, or another start\n", sr_simplex_repeats);
  }
  sr_close_log(log_stream);
}

void sr_sx(int ndim, real dpos, const char *bak_file, const char *log_file)
{
  int nfunc = 0;
  int rc = SR_AMOEBA_MAX_EVALS;
  sr_simplex_buffers b;

  sr_sx_limit = (sr_amoeba_eval_limit > 0) ? sr_amoeba_eval_limit : MAX_ITER_AMOEBA;
  sr_sx_evals = 0;

  if (sr_simplex_buffers_alloc(&b, ndim) != 0)
  {
    sr_simplex_buffers_free(&b);
    fprintf(STDERR, "*** error (sr_sx): allocation failure\n");
    exit(1);
  }

  FILE *log_stream = sr_sx_open_log_append(log_file);
  fprintf(log_stream, "=> SIMPLEX SEARCH:\n\n");

  /***********************************************************************
    Set up vertex if no vertex file was specified, read vertex otherwise.
  ***********************************************************************/

  if (strncmp(bak_file, "---", 3) == 0)
  {
    fprintf(log_stream, "=> Set up vertex:\n");
    sr_close_log(log_stream);

    if (sr_simplex_build_initial(&b, dpos, sr_sx_first_eval) != 0) {
      sr_simplex_buffers_free(&b);
      fprintf(STDERR, "*** error (sr_sx): failed to initialise simplex\n");
      exit(1);
    }
  }
  else
  {
    fprintf(log_stream, "=> Read vertex from \"%s\":\n", bak_file);
    sr_close_log(log_stream);

    if (sr_simplex_read_vertex(&b, bak_file, sr_sx_first_eval) != 0) {
      sr_simplex_buffers_free(&b);
      fprintf(STDERR, "*** error (sr_sx): failed to read vertex file\n");
      exit(1);
    }
  }

  /* the search can already be continued from here */
  if (sr_sx_evals == b.mpar) (void)sr_write_vertex_file((const real **)b.p, b.y, ndim);

  /***********************************************************************
    Enter amoeba
  ***********************************************************************/

  int n_known = sr_sx_evals;
  if (sr_sx_evals < sr_sx_limit)
  {
#ifdef CONTROL
    fprintf(STDCTR, "(sr_sx): Enter amoeba\n");
#endif

    log_stream = sr_sx_open_log_append(log_file);
    fprintf(log_stream, "=> Start search (abs. tolerance = %.3e)\n", R_TOLERANCE);
    sr_close_log(log_stream);

    rc = sr_sx_minimise(&b, &nfunc);
  }
  if (rc != 0 && rc != SR_AMOEBA_MAX_EVALS)
  {
    sr_simplex_buffers_free(&b);
    fprintf(STDERR, "*** error (sr_sx): simplex minimiser failed\n");
    exit(1);
  }

  /***********************************************************************
    Write final results to log file
  ***********************************************************************/

#ifdef CONTROL
  fprintf(STDCTR, "(sr_sx): %d function evaluations in sr_amoeba\n", nfunc);
#endif

  log_stream = sr_sx_open_log_append(log_file);
  if (rc == SR_AMOEBA_MAX_EVALS) sr_optimizer_log_limit(log_stream, nfunc, nfunc);
  sr_sx_log_final_simplex(log_stream, &b, nfunc, (n_known < b.mpar) ? n_known : b.mpar);
  sr_close_log(log_stream);

  real value;
  if (rc == 0 && sr_simplex_repeats > 0 && sr_sx_best(&b, b.x, &value)) sr_sx_run_repeats(&b, dpos, log_file);

  sr_simplex_buffers_free(&b);
} /* end of function sr_sx */

/***********************************************************************/
