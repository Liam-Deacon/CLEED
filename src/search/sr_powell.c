/*********************************************************************
 *                       SR_POWELL.C
 *
 *  GPL-3.0-or-later
 *
 *  Open implementation of Powell's direction-set method using a
 *  derivative-free 1D line minimiser (bracketing + Brent).
 *
 *  Legacy SEARCH conventions:
 *  - vectors are expected to be usable with indices 1..n
 *  - direction matrix xi is expected as xi[1..n][1..n] (columns = directions)
 *********************************************************************/

/**
 * @file sr_powell.c
 * @brief Powell direction-set minimiser used by SEARCH.
 *
 * Parts: values along a line, bracket of a minimum, line search after R. P. Brent, change of the directions.
 */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>

#include "search.h"
#include "sr_alloc.h"

#ifndef MAX_ITER_POWELL
#define MAX_ITER_POWELL 100
#endif

#define SR_POWELL_CONVERGED 3

/**
 * @brief The objective function, and how often it was called.
 */
typedef struct sr_objective {
  real (*func)(const real *);
  int used;
  int limit;        /* sr_eval_limit, 0: no limit */
} sr_objective;

static real sr_objective_call(sr_objective *obj, const real *p)
{
  obj->used++;
  const real f = (*obj->func)(p);
  return isnan(f) ? (real)HUGE_VAL : f;    /* worse than any other point */
}

static int sr_objective_exhausted(const sr_objective *obj)
{
  return obj->limit > 0 && obj->used >= obj->limit;
}

/**
 * @brief Context for evaluating the objective along a line.
 *
 * The line is defined as `p(alpha) = p0 + alpha * dir`, with all vectors
 * using legacy 1-based indexing. The best point is kept, so the search can
 * stop at any time.
 */
typedef struct sr_line_ctx {
  int n;
  const real *p0;   /* base point (1..n) */
  const real *dir;  /* direction (1..n) */
  real *tmp;        /* scratch (1..n) */
  sr_objective *obj;
  real best_alpha;
  real best_f;
} sr_line_ctx;

static real sr_line_eval(real alpha, sr_line_ctx *ctx)
{
  for (int j = 1; j <= ctx->n; j++) {
    ctx->tmp[j] = ctx->p0[j] + alpha * ctx->dir[j];
  }
  real f = sr_objective_call(ctx->obj, ctx->tmp);
  if (f < ctx->best_f) {
    ctx->best_f = f;
    ctx->best_alpha = alpha;
  }
  return f;
}

/**
 * @brief Three points on the line, b between a and c, with f(b) <= f(a) and f(b) <= f(c).
 */
typedef struct sr_bracket {
  real a, b, c;
  real fa, fb, fc;
} sr_bracket;

/**
 * @brief Find a bracket. The value at 0 is known (`best_f`), those at -1 and 1 may be known, too (or NULL).
 *
 * Returns 0, 1 if there is nothing more to do (no evaluations are left, or the values at -1, 0 and 1 are the
 * same), or -1 if the function still falls after the last step.
 */
static int sr_bracket_minimum(sr_bracket *k, const real *f_minus, const real *f_plus, sr_line_ctx *ctx)
{
  const real golden = (real)1.618033988749895;
  const int max_expand = 64;
  const real f0 = ctx->best_f;

  k->a = 0.0;
  k->fa = f0;
  k->b = 1.0;
  k->fb = (f_plus != NULL) ? *f_plus : sr_line_eval(k->b, ctx);
  if (!(k->fb < f0)) {
    const real f_1 = k->fb;
    if (f_minus == NULL && sr_objective_exhausted(ctx->obj)) return 1;
    k->b = -1.0;
    k->fb = (f_minus != NULL) ? *f_minus : sr_line_eval(k->b, ctx);
    if (!(k->fb < f0)) {
      const int constant = (k->fb == f0) && (f_1 == f0);
      k->a = -1.0;
      k->fa = k->fb;
      k->b = 0.0;
      k->fb = f0;
      k->c = 1.0;
      k->fc = f_1;
      return constant;
    }
  }

  /* go on downhill */
  for (int i = 0; i < max_expand; i++) {
    if (sr_objective_exhausted(ctx->obj)) return 1;
    k->c = k->b + golden * (k->b - k->a);
    k->fc = sr_line_eval(k->c, ctx);
    if (!(k->fc < k->fb)) return 0;
    k->a = k->b;
    k->fa = k->fb;
    k->b = k->c;
    k->fb = k->fc;
  }
  return sr_objective_exhausted(ctx->obj) ? 1 : -1;
}

/** @brief A point on the line and the value there. */
typedef struct sr_point {
  real x;
  real f;
} sr_point;

/**
 * @brief State of the line search.
 *
 * The method is the one of R. P. Brent, "Algorithms for Minimization without Derivatives", Prentice-Hall 1973,
 * chapter 5 (procedure `localmin`; `fmin.f` at netlib.org is a Fortran version of it): a parabola through three
 * points, or a golden section step if the parabola is not trusted. The code is written for CLEED. It differs from
 * `localmin` in the start with three known points, in the accuracy, and in the limit for the evaluations.
 */
typedef struct sr_line_search {
  real low, high;               /* the minimum is between them */
  sr_point best, second, third; /* the points for the parabola, `best` has the lowest value so far */
  real step;                    /* the last step as calculated, before `tol` is applied, */
  real step_before;             /* and the one before, or the distance to the end after a golden section step */
} sr_line_search;

static void sr_line_search_init(sr_line_search *s, const sr_bracket *k)
{
  const sr_point a = {k->a, k->fa}, b = {k->b, k->fb}, c = {k->c, k->fc};
  const int a_is_better = a.f < c.f;

  s->low = (a.x < c.x) ? a.x : c.x;
  s->high = (a.x < c.x) ? c.x : a.x;
  s->best = b;
  s->second = a_is_better ? a : c;
  s->third = a_is_better ? c : a;
  s->step = s->high - s->low;     /* the first step can be a parabola through the three points */
  s->step_before = s->step;
}

/**
 * @brief Step from the best point to the minimum of the parabola through the three points.
 *
 * Returns 0 if the parabola is not trusted: its minimum is outside of the interval, or the step is not shorter
 * than half of the step before the last one (Brent's condition).
 */
static int sr_parabola_step(const sr_line_search *s, real *step)
{
  const real to_second = s->best.x - s->second.x, to_third = s->best.x - s->third.x;
  const real rise_second = to_second * (s->best.f - s->third.f);
  const real rise_third = to_third * (s->best.f - s->second.f);
  real top = to_third * rise_third - to_second * rise_second;
  real bottom = (real)2.0 * (rise_third - rise_second);

  if (bottom > 0.0) top = -top;
  else bottom = -bottom;

  /* also no parabola if one of the numbers is NaN, for example after infinite values */
  if (!(R_fabs(top) < R_fabs((real)0.5 * bottom * s->step_before))) return 0;
  if (!(top > bottom * (s->low - s->best.x) && top < bottom * (s->high - s->best.x))) return 0;

  *step = top / bottom;
  return 1;
}

/** @brief Next point of the search, about `tol` or more away from the best point and from the ends of the interval. */
static real sr_line_search_next(sr_line_search *s, real middle, real tol)
{
  const real golden_section = (real)0.3819660112501051;    /* (3 - sqrt(5)) / 2 */
  const real inwards = (s->best.x < middle) ? tol : -tol;
  const int long_enough = !(R_fabs(s->step_before) <= tol);
  real step;

  if (long_enough && sr_parabola_step(s, &step)) {
    const real x = s->best.x + step;
    s->step_before = s->step;
    const real to_the_end = (real)fmin((double)(x - s->low), (double)(s->high - x));
    if (to_the_end < (real)2.0 * tol) step = inwards;
  } else {
    s->step_before = ((s->best.x < middle) ? s->high : s->low) - s->best.x;    /* towards the end which is further away */
    step = golden_section * s->step_before;
  }
  s->step = step;

  if (!(R_fabs(step) >= tol)) step = (step > 0) ? tol : -tol;
  return s->best.x + step;
}

/**
 * @brief Take over a new point: make the interval smaller and choose the points for the next parabola.
 *
 * Points can be equal within the digits of `real`. A parabola needs three different ones, so a point which is
 * there twice is replaced even if the new one is worse.
 */
static void sr_line_search_add(sr_line_search *s, sr_point p)
{
  const int is_best = p.f <= s->best.f;
  const real end = is_best ? s->best.x : p.x;    /* the worse one of the two is a new end of the interval */
  const int second_is_double = s->second.x == s->best.x;
  const int third_is_double = s->third.x == s->best.x || s->third.x == s->second.x;

  if ((p.x < s->best.x) == is_best) s->high = end;
  else s->low = end;

  if (is_best) {
    s->third = s->second;
    s->second = s->best;
    s->best = p;
  } else if (p.f <= s->second.f) {
    s->third = s->second;
    s->second = p;
  } else if (second_is_double) {
    s->second = p;
  } else if (third_is_double || p.f <= s->third.f) {
    s->third = p;
  }
}

/**
 * @brief Find the minimum between the ends of a bracket. The line context keeps the best point.
 *
 * The accuracy is relative to the length of the direction, or to x if this is larger, so a minimum near to 0 is
 * not calculated more accurately than necessary.
 */
static void sr_line_search_run(const sr_bracket *k, sr_line_ctx *ctx, real accuracy)
{
  const int max_steps = 100;
  sr_line_search s;
  sr_line_search_init(&s, k);

  for (int i = 0; i < max_steps && !sr_objective_exhausted(ctx->obj); i++) {
    const real middle = (s.low + s.high) * (real)0.5;
    const real tol = accuracy * (real)fmax(fabs((double)s.best.x), 1.0);

    if (R_fabs(s.best.x - middle) <= (real)2.0 * tol - (s.high - s.low) * (real)0.5) return;
    if (IS_EQUAL_REAL(s.second.f, s.best.f) && IS_EQUAL_REAL(s.third.f, s.best.f)) return;    /* flat */

    sr_point p;
    p.x = sr_line_search_next(&s, middle, tol);
    p.f = sr_line_eval(p.x, ctx);
    sr_line_search_add(&s, p);
  }
}

/**
 * @brief Go to the minimum along a line. `fret` is the value at p, before and after.
 *
 * The values at p - dir and p + dir are calculated if they are NULL.
 */
static int sr_linmin(real *p, const real *dir, int n, real ftol, real *fret, sr_objective *obj,
                     const real *f_minus, const real *f_plus)
{
  const real tol = (real)sqrt((double)ftol);   /* the function is a parabola near to its minimum */

  sr_line_ctx ctx;
  ctx.n = n;
  ctx.p0 = p;
  ctx.dir = dir;
  ctx.obj = obj;
  ctx.best_alpha = 0.0;
  ctx.best_f = *fret;
  ctx.tmp = sr_alloc_vector((size_t)n);
  if (ctx.tmp == NULL) return -1;

  sr_bracket k;
  int rc = sr_bracket_minimum(&k, f_minus, f_plus, &ctx);
  if (rc == 0) sr_line_search_run(&k, &ctx, tol);

  if (ctx.best_f < *fret) {
    for (int j = 1; j <= n; j++) p[j] += ctx.best_alpha * dir[j];
    *fret = ctx.best_f;
  }

  sr_free_vector(ctx.tmp);
  return (rc < 0) ? -2 : 0;
}

static int sr_powell_alloc_work(int n, real **out_p_prev, real **out_p_extrap, real **out_dir)
{
  real *p_prev = sr_alloc_vector((size_t)n);
  real *p_extrap = sr_alloc_vector((size_t)n);
  real *dir = sr_alloc_vector((size_t)n);
  if (p_prev == NULL || p_extrap == NULL || dir == NULL) {
    sr_free_vector(p_prev);
    sr_free_vector(p_extrap);
    sr_free_vector(dir);
    return -1;
  }
  *out_p_prev = p_prev;
  *out_p_extrap = p_extrap;
  *out_dir = dir;
  return 0;
}

static void sr_powell_free_work(real *p_prev, real *p_extrap, real *dir)
{
  sr_free_vector(dir);
  sr_free_vector(p_extrap);
  sr_free_vector(p_prev);
}

static int sr_powell_minimise_all_directions(real *p, real **xi, int n, real ftol, real *fret, sr_objective *obj,
                                             real *dir, int *out_best_dir)
{
  real biggest_drop = 0.0;
  int best_dir = 1;

  for (int i = 1; i <= n && !sr_objective_exhausted(obj); i++) {
    for (int j = 1; j <= n; j++) dir[j] = xi[j][i];
    real f_before = *fret;
    if (sr_linmin(p, dir, n, ftol, fret, obj, NULL, NULL) != 0) return -2;

    real drop = (real)fabs((double)(f_before - *fret));
    if (drop > biggest_drop) {
      biggest_drop = drop;
      best_dir = i;
    }
  }

  *out_best_dir = best_dir;
  return 0;
}

static int sr_powell_converged(real f_start, real f_end, real ftol)
{
  return !(f_start - f_end > (real)0.5 * ftol);    /* also if there is no value at all */
}

typedef struct sr_powell_run_ctx {
  real *p;
  real **xi;
  int n;
  real ftol;
  real *fret;
  sr_objective obj;
  real *p_prev;
  real *p_extrap;
  real *dir;
} sr_powell_run_ctx;

/**
 * @brief The way of the last iteration as a new direction, instead of the one with the largest drop.
 *
 * p_prev (value f_start), p (value fret) and the extrapolated point p + (p - p_prev) are on one line.
 */
static void sr_powell_new_direction(sr_powell_run_ctx *ctx, int best_dir, real f_start)
{
  for (int j = 1; j <= ctx->n; j++) {
    ctx->dir[j] = ctx->p[j] - ctx->p_prev[j];
    ctx->p_extrap[j] = ctx->p[j] + ctx->dir[j];
  }
  const real f_extrap = sr_objective_call(&ctx->obj, ctx->p_extrap);
  const real f_end = *ctx->fret;
  const real *f_minus = &f_start, *f_plus = &f_extrap;

  if (!(f_extrap < f_start)) return;
  if (f_extrap < f_end) {                                  /* go on from there */
    for (int j = 1; j <= ctx->n; j++) ctx->p[j] = ctx->p_extrap[j];
    *ctx->fret = f_extrap;
    f_minus = &f_end;
    f_plus = NULL;
  }
  if (sr_objective_exhausted(&ctx->obj)) return;

  if (sr_linmin(ctx->p, ctx->dir, ctx->n, ctx->ftol, ctx->fret, &ctx->obj, f_minus, f_plus) != 0) return;
  if (!(*ctx->fret < f_end)) return;

  for (int j = 1; j <= ctx->n; j++) ctx->xi[j][best_dir] = ctx->dir[j];
}

/** @brief Returns 0 to go on, SR_POWELL_..., or a negative number for an error. */
static int sr_powell_iteration(sr_powell_run_ctx *ctx)
{
  const real f_start = *ctx->fret;
  int best_dir = 1;

  for (int j = 1; j <= ctx->n; j++) ctx->p_prev[j] = ctx->p[j];
  if (sr_powell_minimise_all_directions(ctx->p, ctx->xi, ctx->n, ctx->ftol, ctx->fret, &ctx->obj, ctx->dir,
                                        &best_dir) != 0) {
    return -2;
  }

  if (sr_objective_exhausted(&ctx->obj)) return SR_POWELL_MAX_EVALS;
  if (sr_powell_converged(f_start, *ctx->fret, ctx->ftol)) return SR_POWELL_CONVERGED;

  sr_powell_new_direction(ctx, best_dir, f_start);
  return sr_objective_exhausted(&ctx->obj) ? SR_POWELL_MAX_EVALS : 0;
}

static int sr_powell_run(sr_powell_run_ctx *ctx, int *iter)
{
  const int limit = sr_powell_iter_limit > 0 ? sr_powell_iter_limit : MAX_ITER_POWELL;
  for (*iter = 1; ; (*iter)++) {
    const int rc = sr_powell_iteration(ctx);
    if (rc != 0) return (rc == SR_POWELL_CONVERGED) ? 0 : rc;
    if (*iter >= limit) return SR_POWELL_MAX_ITERS;
  }
}

int sr_powell(real *p, real **xi, int n, real ftol, int *iter,
              real *fret, real (*func)(const real *))
{
  if (p == NULL) return -1;
  if (xi == NULL) return -1;
  if (n <= 0) return -1;
  if (iter == NULL) return -1;
  if (fret == NULL) return -1;
  if (func == NULL) return -1;

  real *p_prev = NULL;
  real *p_extrap = NULL;
  real *dir = NULL;
  if (sr_powell_alloc_work(n, &p_prev, &p_extrap, &dir) != 0) return -1;

  sr_powell_run_ctx ctx;
  ctx.p = p;
  ctx.xi = xi;
  ctx.n = n;
  ctx.ftol = ftol;
  ctx.fret = fret;
  ctx.obj.func = func;
  ctx.obj.used = 0;
  ctx.obj.limit = sr_eval_limit;
  ctx.p_prev = p_prev;
  ctx.p_extrap = p_extrap;
  ctx.dir = dir;

  *fret = sr_objective_call(&ctx.obj, p);

  int rc = sr_powell_run(&ctx, iter);
  sr_powell_free_work(p_prev, p_extrap, dir);
  return (rc >= 0 && !(*fret < (real)HUGE_VAL)) ? -3 : rc;    /* the function had no value at all */
}
