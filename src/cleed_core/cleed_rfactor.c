/*
 * R factor of curves in memory, see cleed_core.h. The calculation is that of crfac (src/rfac).
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <limits.h>
#include <math.h>
#include <stdlib.h>

#include "cleed_core.h"
#include "crfac.h"

#define MAX_STEPS 1.e6   /* energies of one curve, and shifts */

void cleed_rfactor_defaults(cleed_rfactor_options *options)
{
  if (options == NULL) return;
  options->type = CLEED_RP;
  options->vi = 4.0;
  options->shift_first = -10.0;
  options->shift_last = 10.0;
  options->shift_step = 0.5;
}

/* All comparisons are written in such a way that nan is an error */
static int check_options(const cleed_rfactor_options *o)
{
  if (o->type < CLEED_RP || o->type > CLEED_RS) return CLEED_ERROR_ARGUMENT;
  if (!(o->vi > 0.0 && o->vi <= 1.e3)) return CLEED_ERROR_ARGUMENT;
  if (!(fabs(o->shift_first) <= 1.e6 && fabs(o->shift_last) <= 1.e6)) return CLEED_ERROR_ARGUMENT;
  if (!(o->shift_step > 0.0 && o->shift_step <= 1.e3)) return CLEED_ERROR_ARGUMENT;
  if (!(o->shift_last >= o->shift_first)) return CLEED_ERROR_ARGUMENT;
  if (!((o->shift_last - o->shift_first) / o->shift_step <= MAX_STEPS)) return CLEED_ERROR_ARGUMENT;
  return CLEED_OK;
}

static int check_curve(const cleed_curve *curve, double step)
{
  if (curve == NULL || curve->energy == NULL || curve->intensity == NULL) return CLEED_ERROR_ARGUMENT;
  if (curve->n < 2 || curve->n > INT_MAX / 2) return CLEED_ERROR_CURVE;
  for (size_t i = 0; i < curve->n; i++)
  {
    if (!(curve->energy[i] >= 0.0 && curve->energy[i] <= 1.e6 && fabs(curve->intensity[i]) <= 1.e30)) return CLEED_ERROR_CURVE;
    if (i > 0 && !(curve->energy[i] > curve->energy[i - 1])) return CLEED_ERROR_CURVE;
  }
  if (!((curve->energy[curve->n - 1] - curve->energy[0]) / step <= MAX_STEPS)) return CLEED_ERROR_ARGUMENT;
  return CLEED_OK;
}

/* The first point of a theoretical curve which counts, see cr_rdcleed */
static size_t first_point(const cleed_curve *curve)
{
  size_t i = 0;
  double sum = 0.0;

  while (i < curve->n)
  {
    sum += curve->intensity[i];
    if (sum > ZERO_TOLERANCE) break;
    i++;
  }
  return i;
}

static struct crelist *copy_points(const cleed_curve *curve, size_t first, int *n)
{
  struct crelist *list = (struct crelist *)calloc(curve->n - first + 1, sizeof(*list));

  if (list == NULL) return NULL;
  *n = (int)(curve->n - first);
  for (int i = 0; i < *n; i++)
  {
    list[i].energy = curve->energy[first + (size_t)i];
    list[i].intens = curve->intensity[first + (size_t)i];
  }
  return list;
}

/* Smooth both curves and prepare the splines */
static int prepare(struct crivcur *curve, const cleed_curve_pair *pair, size_t first, double vi)
{
  char theory[] = "t", experiment[] = "e";

  curve->group_id = DEFAULT_GROUP_ID;
  curve->weight = pair->weight;
  curve->exp_sort = curve->the_sort = 1;
  curve->exp_list = copy_points(pair->experiment, 0, &curve->exp_leng);
  curve->the_list = copy_points(pair->theory, first, &curve->the_leng);
  if (curve->exp_list == NULL || curve->the_list == NULL) return CLEED_ERROR_MEMORY;

  if (vi / 2. >= ENG_TOLERANCE    /* like crfac */
      && (cr_lorentz(curve, vi / 2., experiment) != 1 || cr_lorentz(curve, vi / 2., theory) != 1))
    return CLEED_ERROR_MEMORY;
  if (cr_spline(curve->exp_list, curve->exp_leng) != 1 || cr_spline(curve->the_list, curve->the_leng) != 1)
    return CLEED_ERROR_MEMORY;
  curve->exp_spline = curve->the_spline = 1;
  return CLEED_OK;
}

int cleed_rfactor(const cleed_curve_pair *pairs, size_t n, const cleed_rfactor_options *options,
                  cleed_rfactor_result *result)
{
  cleed_rfactor_options defaults;
  struct crargs args = {0};
  struct crivcur *curves;
  int rc, used = 0;

  if (pairs == NULL || n == 0 || n > INT_MAX / 2 || result == NULL) return CLEED_ERROR_ARGUMENT;
  if (options == NULL)
  {
    cleed_rfactor_defaults(&defaults);
    options = &defaults;
  }
  rc = check_options(options);
  for (size_t i = 0; i < n && rc == CLEED_OK; i++)
  {
    if (!(pairs[i].weight > 0.0 && pairs[i].weight <= 1.e30)) return CLEED_ERROR_ARGUMENT;
    rc = check_curve(pairs[i].experiment, options->shift_step);
    if (rc == CLEED_OK) rc = check_curve(pairs[i].theory, options->shift_step);
  }
  if (rc != CLEED_OK) return rc;

  curves = (struct crivcur *)calloc(n + 1, sizeof(*curves));
  if (curves == NULL) return CLEED_ERROR_MEMORY;

  for (size_t i = 0; i < n && rc == CLEED_OK; i++)
  {
    const size_t first = first_point(pairs[i].theory);
    if (first + 2 > pairs[i].theory->n) continue;         /* the beam does not exist */
    rc = prepare(&curves[used++], &pairs[i], first, options->vi);
  }

  if (rc == CLEED_OK && used == 0) rc = CLEED_ERROR_OVERLAP;
  if (rc == CLEED_OK)
  {
    double value, shift, range;
    int compared;

    curves[used].group_id = I_END_OF_LIST;
    args.r_type = options->type;
    args.vi = options->vi;
    args.s_ini = options->shift_first;
    args.s_fin = options->shift_last;
    args.s_step = options->shift_step;
    compared = cr_best_shift(curves, &args, NULL, &value, &shift, &range);
    if (compared < 0) rc = CLEED_ERROR_MEMORY;
    else if (compared == 0) rc = CLEED_ERROR_OVERLAP;
    else
    {
      result->value = value;
      result->error = sqrt(8. * options->vi / range);
      result->shift = shift;
      result->range = range;
      result->curves = (size_t)compared;
    }
  }

  for (size_t i = 0; i < n; i++)
  {
    free(curves[i].exp_list);
    free(curves[i].the_list);
  }
  free(curves);
  return rc;
}
