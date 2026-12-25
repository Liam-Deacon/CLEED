/*********************************************************************
 *                       SR_ANNEALING.C
 *
 *  GPL-3.0-or-later
 *
 *  Simulated annealing for continuous parameters.
 *
 *  Legacy SEARCH conventions: vectors are used with indices 1..ndim.
 *********************************************************************/

/**
 * @file sr_annealing.c
 * @brief Adaptive simulated annealing used by SEARCH.
 *
 * This is a heuristic for a small number of evaluations. It uses the rule of
 * Metropolis, but a step and the step back are not equally probable, so there
 * is no detailed balance.
 *
 * Written from the descriptions in these papers:
 * - S. Kirkpatrick, C. D. Gelatt, M. P. Vecchi, Science 220 (1983) 671:
 *   steps to a worse point are accepted with the probability exp(-df/T) of
 *   Metropolis et al., and T falls in equal ratios.
 * - A. Corana, M. Marchesi, C. Martini, S. Ridella, ACM Trans. Math. Softw.
 *   13 (1987) 262: steps along one parameter after the other, each with its
 *   own length, which follows the ratio of accepted steps. After each
 *   temperature the search goes on from the best point.
 * Inspired by these papers:
 * - R. Hooke, T. A. Jeeves, J. ACM 8 (1961) 212: after a step which has not found
 *   a better point the next step of this parameter goes to the other side.
 * - W. R. Gilks, G. O. Roberts, E. I. George, The Statistician 43 (1994) 179:
 *   some steps have the direction between two earlier points of the search.
 *   They find the way along narrow valleys between the parameters.
 *
 * A calculation of a LEED curve is slow, so the number of evaluations is given
 * and the temperatures are spread over it. The first temperature follows from
 * the differences between the first function values.
 */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>

#include "search.h"
#include "sr_alloc.h"
#include "sr_rng.h"
#include "sr_simplex.h"

#define SA_TEMPERATURES    30    /* number of temperatures */
#define SA_START_ACCEPT    0.3   /* a typical rise is accepted with this probability at the first temperature */
#define SA_START_VALUES    4     /* the first temperature needs so many differences, or one for each parameter */
#define SA_ADAPT_STEPS     4     /* change the length of a step after so many steps of the parameter */
#define SA_ADAPT_FACTOR    2.0   /* by a factor of up to 1 + SA_ADAPT_FACTOR */
#define SA_ACCEPT_LOW      0.4   /* ... if fewer steps are accepted, the steps become shorter */
#define SA_ACCEPT_HIGH     0.6   /* ... if more steps are accepted, the steps become longer */
#define SA_LONGEST_STEP    5.0   /* in units of the first step */
#define SA_SHORTEST_STEP   1.e-3
#define SA_SINGLE_STEPS    3     /* so many steps along one parameter, or one for each, between two in a direction */
#define SA_PAST_POINTS     8     /* accepted points for the directions, for each parameter */
#define SA_WARM_UP         20    /* the first random numbers of small seeds are not independent */

/**
 * @brief State of one search.
 */
typedef struct sr_sa_state {
  int ndim;
  real (*func)(const real *);
  sr_rng rng;

  int used;           /* evaluations */
  int limit;

  real *x;            /* the current point */
  real fx;
  real *trial;
  real *best;         /* the best point of all */
  real fbest;

  real first_step;
  real *step;         /* length of the steps of each parameter */
  real *side;         /* 1 or -1, the side of the next step */
  real *tried;        /* steps since the last change of the length */
  real *accepted;
  int parameter;      /* the last one which was changed */
  int single_steps;   /* since the last step in a direction */

  real **past;        /* accepted points, the oldest one is replaced */
  int n_past;
  int max_past;

  real temp;          /* 0 until the first temperature is known */
  real temp_start;
  real temp_max;
  real temp_end;
  int temp_from;      /* evaluations before the cooling */
  int temp_index;
  int temp_steps;     /* evaluations at each temperature, or 0 if they depend on the limit */
  int max_iters;
  real *difference;   /* half of each of the first differences of function values */
  int n_difference;
  int max_difference;
} sr_sa_state;

static real sr_sa_random(sr_sa_state *s)    /* -1 ... 1 */
{
  return (real)(2.0 * sr_rng_uniform01(&s->rng) - 1.0);
}

static real sr_sa_evaluate(sr_sa_state *s, const real *x)
{
  const real f = (*s->func)(x);
  s->used++;
  return isnan(f) ? (real)HUGE_VAL : f;    /* worse than any other point */
}

/** @brief Take the trial point as the current one, and keep it if it is the best. */
static void sr_sa_accept(sr_sa_state *s, real f)
{
  sr_simplex_copy_point(s->x, s->trial, s->ndim);
  s->fx = f;
  sr_simplex_copy_point(s->past[1 + s->n_past % s->max_past], s->x, s->ndim);
  s->n_past++;

  if (f < s->fbest) {
    sr_simplex_copy_point(s->best, s->x, s->ndim);
    s->fbest = f;
  }
}

/** @brief The rule of Metropolis. Written in this way, a search can also leave a region without values. */
static int sr_sa_is_accepted(sr_sa_state *s, real f)
{
  if (!(f > s->fx)) return 1;
  if (!(s->temp > 0.0)) return 0;
  return sr_rng_uniform01(&s->rng) < exp((double)((s->fx - f) / s->temp));
}

/** @brief Follow the ratio of accepted steps of one parameter (Corana et al.). */
static void sr_sa_adapt_step(sr_sa_state *s, int j, int is_accepted)
{
  s->tried[j] += 1.0;
  if (is_accepted) s->accepted[j] += 1.0;
  if (s->tried[j] < SA_ADAPT_STEPS) return;

  const real ratio = s->accepted[j] / s->tried[j];
  if (ratio > SA_ACCEPT_HIGH) {
    s->step[j] *= 1.0 + SA_ADAPT_FACTOR * (ratio - SA_ACCEPT_HIGH) / (1.0 - SA_ACCEPT_HIGH);
  } else if (ratio < SA_ACCEPT_LOW) {
    s->step[j] /= 1.0 + SA_ADAPT_FACTOR * (SA_ACCEPT_LOW - ratio) / SA_ACCEPT_LOW;
  }
  if (s->step[j] > SA_LONGEST_STEP * s->first_step) s->step[j] = SA_LONGEST_STEP * s->first_step;
  if (s->step[j] < SA_SHORTEST_STEP * s->first_step) s->step[j] = SA_SHORTEST_STEP * s->first_step;
  s->tried[j] = 0.0;
  s->accepted[j] = 0.0;
}

static int sr_sa_compare(const void *a, const void *b)
{
  const real x = *(const real *)a, y = *(const real *)b;
  return (x > y) - (x < y);
}

/**
 * @brief Collect the first differences, and set the first temperature if there are enough of them.
 *
 * The median is not changed by the few very large values of geometries outside the limits.
 */
static void sr_sa_first_temperature(sr_sa_state *s, real difference)
{
  if (!isfinite(difference)) return;
  s->difference[++s->n_difference] = (real)(0.5 * fabs((double)difference));    /* the sum of two is a number then */
  if (s->n_difference < s->max_difference) return;

  const int n = s->n_difference;
  qsort(s->difference + 1, (size_t)n, sizeof(real), sr_sa_compare);
  const real median = s->difference[(n + 1) / 2] + s->difference[n / 2 + 1];

  s->temp_start = (real)(-(double)median / log(SA_START_ACCEPT));
  if (s->temp_max > 0.0 && s->temp_start > s->temp_max) s->temp_start = s->temp_max;
  if (s->temp_start < s->temp_end) s->temp_start = s->temp_end;
  s->temp = s->temp_start;
  s->temp_from = s->used;
  /* The start and the first steps do not use the temperature. */
  const int start = s->used > 2 * s->ndim + 1 ? s->used : 2 * s->ndim + 1;
  if (s->max_iters > 0 && s->max_iters < (s->limit - start) / SA_TEMPERATURES + 1) {
    const int limit = start + s->max_iters * SA_TEMPERATURES;
    if (limit < s->limit) {
      s->limit = limit;
      s->temp_from = start;
      s->temp_steps = s->max_iters;
    }
  }
}

/** @brief The next temperature, if it is time and the first steps are done. Then go on from the best point. */
static void sr_sa_cool(sr_sa_state *s)
{
  if (s->used <= s->temp_from) return;

  const double done = (double)(s->used - s->temp_from) / (double)(s->limit - s->temp_from);
  int index = s->temp_steps > 0 ? (s->used - s->temp_from) / s->temp_steps : (int)(done * SA_TEMPERATURES);
  if (index > SA_TEMPERATURES - 1) index = SA_TEMPERATURES - 1;
  if (index == s->temp_index) return;
  if (s->used <= 2 * s->ndim + 1) {    /* the start and the first steps, which do not use the temperature */
    s->temp_from = s->used;
    return;
  }

  s->temp_index = index;
  s->temp = s->temp_start * (real)pow((double)(s->temp_end / s->temp_start), index / (SA_TEMPERATURES - 1.0));
  sr_simplex_copy_point(s->x, s->best, s->ndim);
  s->fx = s->fbest;
}

/** @brief A trial point along the next parameter. The first two steps of each parameter have the full length. */
static void sr_sa_single_trial(sr_sa_state *s, int is_first)
{
  const real part = is_first ? (real)1.0 : (real)sr_rng_uniform01(&s->rng);

  s->parameter = 1 + s->parameter % s->ndim;
  sr_simplex_copy_point(s->trial, s->x, s->ndim);
  s->trial[s->parameter] += part * s->side[s->parameter] * s->step[s->parameter];
}

/**
 * @brief A trial point in the direction between two earlier points, at most twice as far.
 *
 * Without the limit the distances could grow in a geometric series, if all points are accepted.
 */
static void sr_sa_directed_trial(sr_sa_state *s)
{
  const int n = s->n_past < s->max_past ? s->n_past : s->max_past;
  const int a = 1 + (int)(sr_rng_uniform01(&s->rng) * n);
  int b = 1 + (int)(sr_rng_uniform01(&s->rng) * (n - 1));
  if (b >= a) b++;

  const real longest = SA_LONGEST_STEP * s->first_step;
  real scale = (real)2.0 * sr_sa_random(s), largest = 0.0;
  for (int j = 1; j <= s->ndim; j++) {
    const real change = (real)fabs((double)(scale * (s->past[a][j] - s->past[b][j])));
    if (change > largest) largest = change;
  }
  if (largest > longest) scale *= longest / largest;
  for (int j = 1; j <= s->ndim; j++) s->trial[j] = s->x[j] + scale * (s->past[a][j] - s->past[b][j]);
}

static void sr_sa_run(sr_sa_state *s)
{
  const int single_steps = s->ndim < SA_SINGLE_STEPS ? s->ndim : SA_SINGLE_STEPS;

  for (int j = 1; j <= s->ndim; j++) {
    s->step[j] = s->first_step;
    s->side[j] = sr_sa_random(s) < 0.0 ? -1.0 : 1.0;
  }

  while (s->used < s->limit) {
    const real before = s->fx;
    const int is_first = s->used <= 2 * s->ndim;
    const int is_directed = !is_first && s->ndim > 1 && s->n_past > 2 && s->single_steps >= single_steps;

    if (is_directed) sr_sa_directed_trial(s);
    else sr_sa_single_trial(s, is_first);
    s->single_steps = is_directed ? 0 : s->single_steps + 1;

    const real f = sr_sa_evaluate(s, s->trial);
    const int is_better = f < before;    /* not if the values are equal, or if both points have no value */
    const int is_accepted = is_first ? is_better : sr_sa_is_accepted(s, f);
    if (is_accepted) sr_sa_accept(s, f);
    if (!is_directed) {
      /* Next time to the other side. Without this for equal values, all steps on a plateau would go the same way. */
      if (!is_better) s->side[s->parameter] = -s->side[s->parameter];
      if (!is_first) sr_sa_adapt_step(s, s->parameter, is_accepted);
    }

    if (s->n_difference < s->max_difference) sr_sa_first_temperature(s, f - before);
    else sr_sa_cool(s);
  }
}

static int sr_sa_alloc(sr_sa_state *s)
{
  const size_t n = (size_t)s->ndim;
  s->max_past = SA_PAST_POINTS * s->ndim;
  s->max_difference = s->ndim > SA_START_VALUES ? s->ndim : SA_START_VALUES;

  s->x = sr_alloc_vector(n);
  s->trial = sr_alloc_vector(n);
  s->step = sr_alloc_vector(n);
  s->side = sr_alloc_vector(n);
  s->tried = sr_alloc_vector(n);
  s->accepted = sr_alloc_vector(n);
  s->difference = sr_alloc_vector((size_t)s->max_difference);
  s->past = sr_alloc_matrix((size_t)s->max_past, n);
  return (s->x && s->trial && s->step && s->side && s->tried && s->accepted && s->difference && s->past) ? 0 : -1;
}

static void sr_sa_free(sr_sa_state *s)
{
  sr_free_vector(s->x);
  sr_free_vector(s->trial);
  sr_free_vector(s->step);
  sr_free_vector(s->side);
  sr_free_vector(s->tried);
  sr_free_vector(s->accepted);
  sr_free_vector(s->difference);
  sr_free_matrix(s->past);
}

void sr_sa_cfg_init(sr_sa_cfg *cfg, real dpos)
{
  if (cfg == NULL) return;
  cfg->max_evals = MAX_EVAL_SA;
  cfg->max_iters = MAX_ITER_SA;
  cfg->step = (dpos > 0.0) ? dpos : (real)1.0;
  cfg->temp_max = 0.0;
  cfg->temp_end = (real)1.e-4;
  cfg->seed = 0;
}

int sr_sa_optimize(const sr_sa_cfg *cfg, int ndim, real (*func)(const real *), real *best, real *best_val,
                   int *evals, real *temp_start)
{
  if (ndim <= 0 || func == NULL || best == NULL || best_val == NULL) return -1;

  sr_sa_cfg defaults;
  sr_sa_cfg_init(&defaults, (real)1.0);
  if (cfg == NULL) cfg = &defaults;

  sr_sa_state s = {0};
  s.ndim = ndim;
  s.func = func;
  s.best = best;
  s.limit = cfg->max_evals > 0 ? cfg->max_evals : defaults.max_evals;
  s.max_iters = cfg->max_iters;
  s.first_step = cfg->step > 0.0 ? cfg->step : defaults.step;
  s.temp_max = cfg->temp_max;
  s.temp_end = cfg->temp_end > 0.0 ? cfg->temp_end : defaults.temp_end;
  if (sr_sa_alloc(&s) != 0) {
    sr_sa_free(&s);
    return -1;
  }
  sr_rng_seed(&s.rng, cfg->seed);
  for (int i = 0; i < SA_WARM_UP; i++) (void)sr_rng_uniform01(&s.rng);

  sr_simplex_copy_point(s.trial, best, ndim);
  s.fbest = (real)HUGE_VAL;
  sr_sa_accept(&s, sr_sa_evaluate(&s, s.trial));
  sr_sa_run(&s);

  *best_val = s.fbest;
  if (evals != NULL) *evals = s.used;
  if (temp_start != NULL) *temp_start = s.temp_start;
  sr_sa_free(&s);
  return 0;
}
