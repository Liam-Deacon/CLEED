/*********************************************************************
 *                       SR_SIMPLEX.C
 *
 *  GPL-3.0-or-later
 *********************************************************************/

/**
 * @file sr_simplex.c
 * @brief Implementation of shared simplex helpers for SEARCH.
 */

#include "sr_simplex.h"

// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "sr_alloc.h"

static void sr_simplex_zero(real *v, int n)
{
  for (int j = 1; j <= n; j++) v[j] = 0.0;
}

static void sr_simplex_add(real *acc, const real *x, int n)
{
  for (int j = 1; j <= n; j++) acc[j] += x[j];
}

static void sr_simplex_scale(real *v, int n, real s)
{
  for (int j = 1; j <= n; j++) v[j] *= s;
}

void sr_simplex_copy_point(real *dst, const real *src, int ndim)
{
  if (dst == NULL || src == NULL || ndim <= 0) return;
  for (int j = 1; j <= ndim; j++) dst[j] = src[j];
}

void sr_simplex_centroid_excluding(const real **p, real *centroid, int ndim, int exclude_index)
{
  if (p == NULL || centroid == NULL || ndim <= 0) return;

  int mpts = ndim + 1;
  sr_simplex_zero(centroid, ndim);

  for (int i = 1; i <= mpts; i++) {
    if (i == exclude_index) continue;
    sr_simplex_add(centroid, p[i], ndim);
  }

  sr_simplex_scale(centroid, ndim, (real)1.0 / (real)ndim);
}

/* A corner of the simplex and its value (with the sign -1 in the search for the smallest value) */
typedef struct {
  int index;
  real value;
} sr_simplex_choice;

static void sr_simplex_consider(sr_simplex_choice *best, const real *y, int corner, int sign)
{
  real value = (sign < 0) ? -y[corner] : y[corner];

  if (best->index != 0 && !(value > best->value)) return;
  best->index = corner;
  best->value = value;
}

/* Of equal values the first corner counts, but corner 2 before corner 1 in the search for the largest value. This order
   decides which corner moves first, so another one would change the way of a search. */
void sr_simplex_extremes(const real *y, int ndim, int *ilo, int *ihi, int *inhi)
{
  sr_simplex_choice lowest = {0, 0.}, highest = {0, 0.}, second = {0, 0.};

  if (y == NULL || ilo == NULL || ihi == NULL || inhi == NULL || ndim <= 0) return;

  sr_simplex_consider(&highest, y, 2, 1);
  for (int corner = 1; corner <= ndim + 1; corner++) {
    sr_simplex_consider(&lowest, y, corner, -1);
    sr_simplex_consider(&highest, y, corner, 1);
  }
  for (int corner = 1; corner <= ndim + 1; corner++) {
    if (corner != highest.index) sr_simplex_consider(&second, y, corner, 1);
  }

  *ilo = lowest.index;
  *ihi = highest.index;
  *inhi = second.index;
}

int sr_simplex_buffers_alloc(sr_simplex_buffers *b, int ndim)
{
  if (b == NULL || ndim <= 0) return -1;

  (void)memset(b, 0, sizeof(*b));
  b->ndim = ndim;
  b->mpar = ndim + 1;

  b->x = sr_alloc_vector((size_t)ndim);
  b->y = sr_alloc_vector((size_t)b->mpar);
  b->p = sr_alloc_matrix((size_t)b->mpar, (size_t)ndim);
  if (b->x == NULL || b->y == NULL || b->p == NULL) {
    sr_simplex_buffers_free(b);
    return -1;
  }

  return 0;
}

void sr_simplex_buffers_free(sr_simplex_buffers *b)
{
  if (b == NULL) return;
  sr_free_matrix(b->p);
  sr_free_vector(b->y);
  sr_free_vector(b->x);
  b->p = NULL;
  b->y = NULL;
  b->x = NULL;
  b->ndim = 0;
  b->mpar = 0;
}

/* Corner 1 is the start. Each other corner differs from it in one parameter. */
static void sr_simplex_set_corner(sr_simplex_buffers *b, int corner, real dpos)
{
  if (corner > 1) {
    sr_simplex_copy_point(b->p[corner], b->p[1], b->ndim);
    b->p[corner][corner - 1] += dpos;
  }
  sr_simplex_copy_point(b->x, b->p[corner], b->ndim);
}

int sr_simplex_build_initial(sr_simplex_buffers *b, real dpos,
                             real (*func)(const real *))
{
  return sr_simplex_build_at(b, NULL, dpos, func);
}

int sr_simplex_build_at(sr_simplex_buffers *b, const real *start, real dpos,
                        real (*func)(const real *))
{
  if (b == NULL || b->p == NULL || b->y == NULL || b->x == NULL || b->ndim <= 0 || func == NULL) return -1;

  if (start == NULL) sr_simplex_zero(b->p[1], b->ndim);
  else sr_simplex_copy_point(b->p[1], start, b->ndim);

  for (int i = 1; i <= b->mpar; i++) {
    sr_simplex_set_corner(b, i, dpos);
    b->y[i] = (*func)(b->x);
  }

  return 0;
}

int sr_simplex_read_vertex(sr_simplex_buffers *b, const char *bak_file,
                           real (*func)(const real *))
{
  if (b == NULL || b->p == NULL || b->y == NULL || b->x == NULL || bak_file == NULL || func == NULL) return -1;
  if (sr_rdver(bak_file, b->y, b->p, b->ndim) != 1) return -1;

  for (int i = 1; i <= b->mpar; i++) {
    for (int j = 1; j <= b->ndim; j++) b->x[j] = b->p[i][j];
    b->y[i] = (*func)(b->x);
  }

  return 0;
}
