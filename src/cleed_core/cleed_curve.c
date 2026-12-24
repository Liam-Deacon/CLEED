/*
 * I(V) curves in memory, see cleed_core.h
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cleed_core.h"

#define REAL_IS_DOUBLE
#include "read_number.h"

#define LINE_SIZE 4096

const char *cleed_error_text(int error)
{
  switch (error)
  {
    case CLEED_OK: return "no error";
    case CLEED_ERROR_ARGUMENT: return "an argument is missing or out of its range";
    case CLEED_ERROR_CURVE: return "a curve needs two or more points with increasing energies and finite numbers";
    case CLEED_ERROR_OVERLAP: return "there is nothing to compare: no common energies, or no structure";
    case CLEED_ERROR_MEMORY: return "not enough memory";
    case CLEED_ERROR_FILE: return "the file cannot be read, or a line does not have two numbers";
    default: return "unknown error";
  }
}

const char *cleed_core_version(void)
{
  return CLEED_CORE_VERSION;
}

int cleed_core_abi(void)
{
  return CLEED_CORE_ABI;
}

int cleed_curve_alloc(cleed_curve *curve, size_t n)
{
  if (curve == NULL) return CLEED_ERROR_ARGUMENT;
  curve->n = 0;
  curve->energy = curve->intensity = NULL;
  if (n == 0) return CLEED_ERROR_ARGUMENT;
  if (n > SIZE_MAX / 2) return CLEED_ERROR_MEMORY;

  curve->energy = (double *)calloc(n, sizeof(double));
  curve->intensity = (double *)calloc(n, sizeof(double));
  if (curve->energy == NULL || curve->intensity == NULL)
  {
    cleed_curve_free(curve);
    return CLEED_ERROR_MEMORY;
  }
  curve->n = n;
  return CLEED_OK;
}

void cleed_curve_free(cleed_curve *curve)
{
  if (curve == NULL) return;
  free(curve->energy);
  free(curve->intensity);
  curve->n = 0;
  curve->energy = curve->intensity = NULL;
}

int cleed_curve_copy(cleed_curve *copy, const cleed_curve *curve)
{
  int rc;

  if (copy == NULL || copy == curve) return CLEED_ERROR_ARGUMENT;
  copy->n = 0;
  copy->energy = copy->intensity = NULL;
  if (curve == NULL || curve->energy == NULL || curve->intensity == NULL) return CLEED_ERROR_ARGUMENT;
  rc = cleed_curve_alloc(copy, curve->n);
  if (rc != CLEED_OK) return rc;
  memcpy(copy->energy, curve->energy, curve->n * sizeof(double));
  memcpy(copy->intensity, curve->intensity, curve->n * sizeof(double));
  return CLEED_OK;
}

typedef struct point { double energy, intensity; } point;

static int compare_points(const void *a, const void *b)
{
  const double x = ((const point *)a)->energy, y = ((const point *)b)->energy;
  return (x > y) - (x < y);
}

/* The points of the file in the sequence of its lines */
static int read_points(FILE *file, point **points, size_t *n)
{
  char line[LINE_SIZE];
  size_t size = 0;

  while (fgets(line, sizeof(line), file) != NULL)
  {
    const char *text = line;
    point next;

    if (strlen(line) == sizeof(line) - 1 && line[sizeof(line) - 2] != '\n')      /* skip the rest of a long line */
    {
      int c;
      do c = getc(file); while (c != '\n' && c != EOF);
    }
    if (line[0] == '#' || line[strspn(line, " \t\r\n")] == '\0') continue;
    text = read_number(text, " \t", &next.energy);
    if (text == NULL || read_number(text, " \t\r\n#,;", &next.intensity) == NULL) return CLEED_ERROR_FILE;

    if (*n == size)
    {
      point *more;
      size = (size == 0) ? 256 : 2 * size;
      more = (point *)realloc(*points, size * sizeof(point));
      if (more == NULL) return CLEED_ERROR_MEMORY;
      *points = more;
    }
    (*points)[(*n)++] = next;
  }
  return (ferror(file) || *n == 0) ? CLEED_ERROR_FILE : CLEED_OK;
}

int cleed_curve_read(cleed_curve *curve, const char *file)
{
  point *points = NULL;
  size_t n = 0;
  int rc;
  FILE *stream;

  if (curve == NULL) return CLEED_ERROR_ARGUMENT;
  curve->n = 0;
  curve->energy = curve->intensity = NULL;
  if (file == NULL) return CLEED_ERROR_ARGUMENT;

  stream = fopen(file, "r");
  if (stream == NULL) return CLEED_ERROR_FILE;
  rc = read_points(stream, &points, &n);
  fclose(stream);

  if (rc == CLEED_OK) rc = cleed_curve_alloc(curve, n);
  if (rc == CLEED_OK)
  {
    qsort(points, n, sizeof(point), compare_points);
    for (size_t i = 0; i < n; i++)
    {
      curve->energy[i] = points[i].energy;
      curve->intensity[i] = points[i].intensity;
    }
  }
  free(points);
  return rc;
}

double cleed_curve_interp(const cleed_curve *curve, double energy)
{
  size_t lo = 0, hi;
  double part;

  if (curve == NULL || curve->n == 0 || curve->energy == NULL || curve->intensity == NULL || isnan(energy)) return NAN;
  hi = curve->n - 1;
  if (energy <= curve->energy[0]) return curve->intensity[0];
  if (energy >= curve->energy[hi]) return curve->intensity[hi];

  while (hi - lo > 1)
  {
    const size_t middle = lo + (hi - lo) / 2;
    if (curve->energy[middle] <= energy) lo = middle;
    else hi = middle;
  }
  part = (energy - curve->energy[lo]) / (curve->energy[hi] - curve->energy[lo]);
  return curve->intensity[lo] + part * (curve->intensity[hi] - curve->intensity[lo]);
}
