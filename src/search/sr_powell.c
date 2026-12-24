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
 * The refactor splits the algorithm into small helpers:
 * - line evaluation via a context object
 * - bracketing a 1D minimum
 * - Brent line minimisation state machine
 *
 * This keeps the public `sr_powell()` signature stable while making the
 * implementation easier to review and unit test.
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
 * Returns 0, 1 if there is nothing more to do (no evaluations are left, or the function does not change along
 * the line), or -1 if the function falls without end.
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
  return -1;
}

/**
 * @brief Mutable state for Brent's 1D minimiser.
 *
 * Kept as a struct to reduce parameter counts and improve readability.
 */
typedef struct sr_brent_state {
  real a;
  real b;
  real x;
  real w;
  real v;
  real fx;
  real fw;
  real fv;
  real d;
  real e;
} sr_brent_state;

static void sr_brent_init(sr_brent_state *s, const sr_bracket *k)
{
  const int a_is_better = k->fa < k->fc;

  s->a = (k->a < k->c) ? k->a : k->c;
  s->b = (k->a < k->c) ? k->c : k->a;
  s->x = k->b;
  s->fx = k->fb;
  s->w = a_is_better ? k->a : k->c;
  s->fw = a_is_better ? k->fa : k->fc;
  s->v = a_is_better ? k->c : k->a;
  s->fv = a_is_better ? k->fc : k->fa;
  s->d = s->b - s->a;       /* the first step can be a parabola through the three points */
  s->e = s->d;
}

static int sr_brent_is_converged(const sr_brent_state *s, real m, real tol2)
{
  return ((real)fabs((double)(s->x - m)) <= (tol2 - (s->b - s->a) * (real)0.5)) ? 1 : 0;
}

static void sr_brent_golden_step(sr_brent_state *s, real m, real cgold)
{
  s->e = (s->x >= m) ? (s->a - s->x) : (s->b - s->x);
  s->d = cgold * s->e;
}

static void sr_brent_adjust_step(sr_brent_state *s, real m, real tol1, real tol2)
{
  real u = s->x + s->d;
  if (u - s->a < tol2) {
    s->d = (s->x < m) ? tol1 : -tol1;
    return;
  }
  if (s->b - u < tol2) {
    s->d = (s->x < m) ? tol1 : -tol1;
  }
}

static int sr_brent_parabolic_step(sr_brent_state *s, real m, real tol1, real tol2)
{
  real r = (s->x - s->w) * (s->fx - s->fv);
  real q = (s->x - s->v) * (s->fx - s->fw);
  real p = (s->x - s->v) * q - (s->x - s->w) * r;
  q = (real)2.0 * (q - r);
  if (q > 0.0) p = -p;
  q = (real)fabs((double)q);

  real etmp = s->e;
  s->e = s->d;

  /* written in this way, infinite values give no parabola */
  if (!((real)fabs((double)p) < (real)fabs((double)((real)0.5 * q * etmp)))) return -1;
  if (!(p > q * (s->a - s->x))) return -1;
  if (!(p < q * (s->b - s->x))) return -1;

  s->d = p / q;
  sr_brent_adjust_step(s, m, tol1, tol2);
  return 0;
}

static void sr_brent_choose_step(sr_brent_state *s, real m, real tol1, real tol2, real cgold)
{
  if ((real)fabs((double)s->e) <= tol1) {
    sr_brent_golden_step(s, m, cgold);
    return;
  }

  if (sr_brent_parabolic_step(s, m, tol1, tol2) != 0) {
    sr_brent_golden_step(s, m, cgold);
  }
}

static real sr_brent_propose_u(const sr_brent_state *s, real tol1)
{
  real d = s->d;
  if ((real)fabs((double)d) >= tol1) return s->x + d;
  return s->x + ((d > 0) ? tol1 : -tol1);
}

static void sr_brent_update_better(sr_brent_state *s, real u, real fu)
{
  if (u >= s->x) s->a = s->x;
  else s->b = s->x;

  s->v = s->w;
  s->fv = s->fw;
  s->w = s->x;
  s->fw = s->fx;
  s->x = u;
  s->fx = fu;
}

static void sr_brent_update_worse(sr_brent_state *s, real u, real fu)
{
  if (u < s->x) s->a = u;
  else s->b = u;

  if (fu <= s->fw) {
    s->v = s->w;
    s->fv = s->fw;
    s->w = u;
    s->fw = fu;
    return;
  }

  if (s->w == s->x) {
    s->w = u;
    s->fw = fu;
    return;
  }

  if (fu <= s->fv) {
    s->v = u;
    s->fv = fu;
    return;
  }

  if (s->v == s->x) {
    s->v = u;
    s->fv = fu;
    return;
  }

  if (s->v == s->w) {
    s->v = u;
    s->fv = fu;
  }
}

static void sr_brent_update(sr_brent_state *s, real u, real fu)
{
  if (fu <= s->fx) {
    sr_brent_update_better(s, u, fu);
    return;
  }
  sr_brent_update_worse(s, u, fu);
}

/**
 * @brief Can the minimum of the parabola through the best three points be lower than the best one by `gain`?
 *
 * Also true if there is no such parabola.
 */
static int sr_brent_can_gain(const sr_brent_state *s, real gain)
{
  const real xw = s->w - s->x, xv = s->v - s->x;

  if (IS_EQUAL_REAL(xw, 0.0) || IS_EQUAL_REAL(xv, 0.0) || IS_EQUAL_REAL(xw, xv)) return 1;

  const real slope_w = (s->fw - s->fx) / xw, slope_v = (s->fv - s->fx) / xv;
  const real curvature = (slope_w - slope_v) / (xw - xv);    /* f = fx + slope * x + curvature * x^2 */
  const real slope = slope_w - curvature * xw;

  if (!(curvature > 0.0)) return !(IS_EQUAL_REAL(slope_w, 0.0) && IS_EQUAL_REAL(slope_v, 0.0));
  return !(slope * slope / ((real)4.0 * curvature) < gain);
}

static void sr_brent_minimise(const sr_bracket *k, sr_line_ctx *ctx, real tol, real gain)
{
  /*
   * Brent's method (derivative-free) on a bracket.
   * This implementation is written from the algorithm description.
   * The accuracy is relative to the length of the direction, or to x if this is
   * larger. Without the first part a minimum near to 0 would never be accurate
   * enough. The search ends earlier if no more than `gain` can be expected.
   */
  const int itmax = 100;
  const real cgold = (real)0.3819660112501051; /* 1 - 1/phi */

  sr_brent_state s;
  sr_brent_init(&s, k);

  for (int iter = 0; iter < itmax && !sr_objective_exhausted(ctx->obj); iter++) {
    real m = (s.a + s.b) * (real)0.5;
    real tol1 = tol * (real)fmax(fabs((double)s.x), 1.0);
    real tol2 = (real)2.0 * tol1;

    if (sr_brent_is_converged(&s, m, tol2) || !sr_brent_can_gain(&s, gain)) return;

    sr_brent_choose_step(&s, m, tol1, tol2, cgold);
    real u = sr_brent_propose_u(&s, tol1);
    sr_brent_update(&s, u, sr_line_eval(u, ctx));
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
  const real gain = (real)0.1 * ftol;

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
  if (rc == 0) sr_brent_minimise(&k, &ctx, tol, gain);

  for (int j = 1; j <= n; j++) {
    p[j] += ctx.best_alpha * dir[j];
  }
  *fret = ctx.best_f;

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
  return rc;
}
