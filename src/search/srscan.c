/*********************************************************************
 *                        SRSCAN.C
 *
 *  GPL-3.0-or-later
 *********************************************************************/

/**
 * @file srscan.c
 * @brief Scan of the parameter space with rough calculations, then simplex searches from the best places.
 *
 * A simplex search only finds the minimum next to its start. The scan calculates many random structures around the
 * start with a small l_max, a coarse cutoff and few energies. This needs only a part of the time, and the order of
 * the R factors is nearly the same. The rough numbers only decide where the simplex searches start: each number of
 * the result comes from a calculation with the settings of the input file.
 */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <strings.h>

#include "leed_def.h"
#include "read_number.h"
#include "search.h"
#include "search_optimizer.h"
#include "sr_alloc.h"
#include "sr_rng.h"
#include "sr_simplex.h"

/* Rough settings. Better values of the input file are replaced by these. */
#define SCAN_LM 4
#define SCAN_EP 0.1
#define SCAN_ES 10.       /* eV, or a multiple of the step in the input file which is less */
#define SCAN_E_TOLERANCE (E_TOLERANCE * HART)    /* the LEED program calculates up to ef + this */
#define SCAN_ENERGIES 10  /* not less than these steps */

/* Draws for each structure of the scan, because structures outside of the limits are not calculated */
#define SCAN_TRIES 20

#define NOT_CALCULATED 1.e30

int sr_scan_rough_bulk(const char *file)
{
  char line[STRSZ];
  /* same defaults as the LEED program, 0: from the energy */
  real lm = 0., ep = 0., ei = 0., ef = 0., es = 4.;
  const struct { const char *key; real *value; } known[] = {
    {"lm:", &lm}, {"ep:", &ep}, {"ei:", &ei}, {"ef:", &ef}, {"es:", &es}
  };
  FILE *stream = fopen(file, "r");

  if (stream == NULL) return -1;
  while (read_input_line(line, STRSZ, stream) != NULL)
    for (size_t i = 0; i < sizeof(known) / sizeof(known[0]); i++)
      if (!strncasecmp(line, known[i].key, 3)) (void)read_number(line + 3, " \t\r\n+-#", known[i].value);
  fclose(stream);

  /* the last line with a keyword counts */
  stream = fopen(file, "a");
  if (stream == NULL) return -1;
  fprintf(stream, "\n");
  if ((lm < 1.) || (lm > SCAN_LM)) fprintf(stream, "lm: %d\n", SCAN_LM);
  if (ep < SCAN_EP) fprintf(stream, "ep: %g\n", SCAN_EP);
  if ((es > 0.) && (ef > ei) && (ef - ei < 1.e6 * es))
  {
    /* Some of the energies, always with the last one: a beam of the .ctr file which appears only there would be
       missing, and this is an error in the R factor program. */
    const int steps = (int)((ef - ei + SCAN_E_TOLERANCE) / es);
    const int every = (int)MIN((SCAN_ES + SCAN_E_TOLERANCE) / es, (real)(steps / SCAN_ENERGIES));
    if (every > 1) fprintf(stream, "ei: %f\nes: %f\n", ei + (steps % every) * es, every * es);
  }
  return (fclose(stream) == 0) ? 0 : -1;
}

/*===========================================================================*/

/* The first simplex must also stop at the largest number of calculations */
static real (*scan_func)(const real *) = NULL;
static int scan_left = 0;

static real scan_corner(const real *par)
{
  if (scan_left <= 0) return NOT_CALCULATED;
  scan_left--;
  return scan_func(par);
}

/* Random structures around the start, which is the first one. Returns how many were calculated. */
static int scan_points(const sr_scan_cfg *cfg, int ndim, real (*rough)(const real *), real **x, real *value)
{
  sr_rng rng;
  int n = 0;

  sr_rng_seed(&rng, cfg->seed);
  for (int i = 0; (n < cfg->points) && (i / SCAN_TRIES < cfg->points); i++)
  {
    for (int j = 1; j <= ndim; j++)
      x[n+1][j] = (i == 0) ? 0. : cfg->span * (2. * sr_rng_uniform01(&rng) - 1.);
    value[n+1] = rough(x[n+1]);
    if (value[n+1] < HUGE_VAL) n++;
  }
  return n;
}

/* The best structure which is left, 0: none. This one and all others near it are not used again. */
static int scan_next(int n, int ndim, real **x, real *value, real apart)
{
  int best = 0;

  for (int i = 1; i <= n; i++)
    if ((value[i] < HUGE_VAL) && ((best == 0) || (value[i] < value[best]))) best = i;
  if (best == 0) return 0;

  for (int i = 1; i <= n; i++)
  {
    real distance = 0.;
    for (int j = 1; j <= ndim; j++) distance = MAX(distance, R_fabs(x[i][j] - x[best][j]));
    if ((i != best) && (distance <= apart)) value[i] = HUGE_VAL;
  }
  return best;
}

static void scan_log(const char *log_file, const char *text)
{
  FILE *log_stream = (log_file != NULL) ? fopen(log_file, "a") : NULL;

  if (log_stream == NULL) return;
  fputs(text, log_stream);
  fclose(log_stream);
}

void sr_scan_cfg_init(sr_scan_cfg *cfg, int ndim, real dpos)
{
  if (cfg == NULL) return;
  cfg->points = MAX(200, 100 * ndim);
  cfg->span = 0.4;
  cfg->step = (dpos > 0.) ? dpos : DPOS;
  cfg->max_searches = MAX_ITER_SCAN;
  cfg->max_evals = MAX_EVAL_SCAN;
  cfg->seed = 0;
}

int sr_scan_optimize(const sr_scan_cfg *cfg, int ndim, real (*rough)(const real *), real (*func)(const real *),
                     const char *log_file, real *best, real *best_val, int *evals)
{
  sr_simplex_buffers now, kept;
  real **x;
  real *value;
  int n, result = -1;
  int stopped = 0;                        /* at the largest number of calculations */

  if ((cfg == NULL) || (rough == NULL) || (func == NULL) || (best == NULL) || (best_val == NULL) || (evals == NULL) ||
      (ndim <= 0) || (cfg->points <= 0) || (cfg->max_searches <= 0) || (cfg->max_evals <= 0) ||
      !(cfg->span > 0.) || !(cfg->step > 0.)) return -1;

  *evals = 0;
  x = sr_alloc_matrix((size_t)cfg->points, (size_t)ndim);
  value = sr_alloc_vector((size_t)cfg->points);
  if (sr_simplex_buffers_alloc(&now, ndim) != 0) (void)memset(&now, 0, sizeof(now));
  if (sr_simplex_buffers_alloc(&kept, ndim) != 0) (void)memset(&kept, 0, sizeof(kept));
  if ((x == NULL) || (value == NULL) || (now.p == NULL) || (kept.p == NULL)) goto end;

  n = scan_points(cfg, ndim, rough, x, value);
  if (n == 0)                             /* all are outside of the limits: a simplex search can come back */
  {
    for (int j = 1; j <= ndim; j++) x[1][j] = 0.;
    value[1] = 0.;
    n = 1;
    scan_log(log_file, "=> No structure of the scan is inside the limits, simplex search from the start\n\n");
  }

  for (int number = 1; number <= cfg->max_searches; number++)
  {
    const real apart = cfg->span / 4.;
    const int point = scan_next(n, ndim, x, value, apart);
    int steps = 0, low = 1;

    if (point == 0) break;
    stopped = (cfg->max_evals - *evals < ndim + 2);
    if (stopped && (number > 1)) break;

    scan_func = func;
    scan_left = cfg->max_evals - *evals;
    if (sr_simplex_build_at(&now, x[point], cfg->step, scan_corner) != 0) goto end;
    *evals = cfg->max_evals - scan_left;

    const real first = now.y[1];
    if (scan_left > 0)
    {
      const int limit = sr_amoeba_eval_limit;
      sr_amoeba_eval_limit = scan_left;
      const int code = sr_amoeba(now.p, now.y, ndim, R_TOLERANCE, func, &steps);
      sr_amoeba_eval_limit = limit;
      if ((code != 0) && (code != SR_AMOEBA_MAX_EVALS)) goto end;
      *evals += steps;
      stopped = (code == SR_AMOEBA_MAX_EVALS);
    }

    for (int i = 2; i <= now.mpar; i++) if (now.y[i] < now.y[low]) low = i;
    char text[256];
    (void)snprintf(text, sizeof(text), "\n=> Simplex search %d from structure %d of the scan: rough %.4f, exact %.4f, "
                   "at the end %.4f, %d calculations until now\n\n",
                   number, point, value[point], first, now.y[low], *evals);
    scan_log(log_file, text);
    value[point] = HUGE_VAL;

    if ((number == 1) || (now.y[low] < *best_val))
    {
      const sr_simplex_buffers other = kept;
      sr_simplex_copy_point(best, now.p[low], ndim);
      *best_val = now.y[low];
      kept = now;
      now = other;
    }
    if (stopped) break;
  }

  /* a simplex search with -v can continue from the best simplex, not from the last one */
  if (*evals >= kept.mpar) (void)sr_write_vertex_file((const real **)kept.p, kept.y, ndim);
  result = stopped ? SR_AMOEBA_MAX_EVALS : 0;

end:
  sr_simplex_buffers_free(&now);
  sr_simplex_buffers_free(&kept);
  sr_free_vector(value);
  sr_free_matrix(x);
  return result;
}

/*===========================================================================*/

static FILE *scan_open_log(const char *log_file)
{
  FILE *log_stream = fopen(log_file, "a");
  if (log_stream == NULL) { OPEN_ERROR(log_file); exit(1); }
  return log_stream;
}

void sr_scan(int ndim, real dpos, const char *bak_file, const char *log_file)
{
  sr_scan_cfg cfg;
  real best_val = 0.;
  int evals = 0;
  int code;
  real *best = sr_alloc_vector((size_t)ndim);
  FILE *log_stream;

  (void)bak_file;
  if (best == NULL)
  {
    fprintf(STDERR, "*** error (sr_scan): allocation failure\n");
    exit(1);
  }

  sr_scan_cfg_init(&cfg, ndim, dpos);
  if (sr_scan_points > 0) cfg.points = sr_scan_points;
  if (sr_scan_span > 0.) cfg.span = sr_scan_span;
  cfg.max_searches = sr_scan_iter_limit;
  cfg.max_evals = sr_scan_eval_limit;
  cfg.seed = sr_optimizer_get_seed();

  log_stream = scan_open_log(log_file);
  fprintf(log_stream, "=> SCAN: %d rough structures (lm: %d, ep: %g, es: up to %g), span %.3f, "
                      "then up to %d simplex searches with %d calculations\n\n",
          cfg.points, SCAN_LM, SCAN_EP, SCAN_ES, cfg.span, cfg.max_searches, cfg.max_evals);
  fclose(log_stream);

  code = sr_scan_optimize(&cfg, ndim, sr_evalrf_rough, sr_evalrf, log_file, best, &best_val, &evals);
  if ((code != 0) && (code != SR_AMOEBA_MAX_EVALS))
  {
    fprintf(STDERR, "*** error (sr_scan): the scan failed\n");
    exit(1);
  }

  log_stream = scan_open_log(log_file);
  if (code == SR_AMOEBA_MAX_EVALS) sr_optimizer_log_limit(log_stream, cfg.max_evals, cfg.max_evals);
  sr_optimizer_log_results(log_stream, "sr_scan", ndim, evals, best, best_val);
  fclose(log_stream);
  sr_free_vector(best);
}
