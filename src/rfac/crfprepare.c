/********************************************************************
file contains functions:

   int cr_part( const struct crelist *list, int leng, real gap)
   int cr_prepare( struct crivcur *curve, real vi, FILE *warnings)
   real cr_width( const real *eng, int i)

Everything between the input of two curves and their comparison. The same
for crfac and for the library cleed_core.
********************************************************************/
#include <stdlib.h>
#include <string.h>

#include "crfac.h"

static int compare_steps(const void *a, const void *b)
{
  const real one = *(const real *)a, two = *(const real *)b;

  return (one > two) - (one < two);
}

/* The largest step between two points of a curve which is not a gap. I_NO_MEMORY, if there is not enough memory.

   The rule: more than three times the usual step (median), and more than the width 2 vi of a peak. A narrower gap cannot
   hide a peak, and a curve with large but equal steps has no gap. */
static real largest_step(const struct crelist *list, int leng, real vi)
{
  const int n = leng - 1;
  real *steps;
  real median;

  if (n < 1) return 0.;
  steps = (real *)malloc((size_t)n * sizeof(real));
  if (steps == NULL) return I_NO_MEMORY;
  for (int i = 0; i < n; i++) steps[i] = list[i + 1].energy - list[i].energy;
  qsort(steps, (size_t)n, sizeof(real), compare_steps);
  median = (steps[(n - 1) / 2] + steps[n / 2]) / 2.;
  free(steps);
  return MAX(3. * median, 2. * vi) + E_ROUND;
}

/* Leave out two or more zeros in a row at an end of a sorted measured curve. Returns the new length.

   They mean "not measured": all beams are in one table, or a program writes 0. A single zero can be a real minimum, or a
   background which is a little too high. It is a measured value. */
static int cut_zeros(struct crelist *list, int leng, const char *file, FILE *warnings)
{
  int first = 0, last = leng;

  while ((last > 0) && (list[last - 1].intens == 0.)) last--;
  while ((first < last) && (list[first].intens == 0.)) first++;
  if (last == leng - 1) last = leng;
  if (first == 1) first = 0;

  if ((warnings != NULL) && (last - first < leng))
  {
    fprintf(warnings, "* warning (cr_prepare): two or more measured intensities in a row at an end of \"%s\" are 0. "
            "These energies are left out: ", (file != NULL) ? file : "");
    if (first > 0) fprintf(warnings, "%.1f to %.1f eV", list[0].energy, list[first - 1].energy);
    if ((first > 0) && (last < leng)) fprintf(warnings, " and ");
    if (last < leng) fprintf(warnings, "%.1f to %.1f eV", list[last].energy, list[leng - 1].energy);
    fprintf(warnings, "\n");
  }
  if (first > 0) memmove(list, list + first, (size_t)(last - first) * sizeof(*list));
  return last - first;
}

/* Smooth each part between two gaps and prepare the spline. A single point between two gaps stays as it is. */
static int prepare_parts(const struct crivcur *curve, int theory, real vi)
{
  char name[2] = { theory ? 't' : 'e', '\0' };
  struct crelist *const list = theory ? curve->the_list : curve->exp_list;
  const int leng = theory ? curve->the_leng : curve->exp_leng;
  int n;

  for (int i = 0; i < leng; i += n)
  {
    struct crivcur part = *curve;

    n = cr_part(list + i, leng - i, theory ? curve->the_gap : curve->exp_gap);
    part.the_list = part.exp_list = list + i;
    part.the_leng = part.exp_leng = n;
    if (((n > 1) || (leng < 2)) && (cr_lorentz(&part, vi / 2., name) == I_NO_MEMORY)) return I_NO_MEMORY;
    if (cr_spline(list + i, n) != 1) return I_NO_MEMORY;
  }
  return 1;
}

/********************************************************************
 Number of points of a sorted curve before the first gap.

 real gap - (input) the largest step which is not a gap, 0: there are no gaps.
********************************************************************/
int cr_part( const struct crelist *list, int leng, real gap)
{
  int n = 1;

  if (!(gap > 0.)) return leng;
  while ((n < leng) && !(list[n].energy - list[n - 1].energy > gap)) n++;
  return n;
}

/********************************************************************
 Sort, smooth and interpolate both curves of a pair. Only energies with an
 intensity are used:

 - Two or more zeros in a row at the beginning or at the end of a measured
   curve mean "not measured". The reader of the theoretical curves
   (cr_beam_exists) leaves out the energies where a beam does not exist yet.
 - The curves are smoothed and interpolated on each side of a gap, but not
   across it.

  FILE *warnings - (input) for a message about energies which are left out,
         or NULL.

RETURN VALUE:
  1, if successful,
  0, if the measured curve has less than two points because of the zeros,
  I_NO_MEMORY, if there is not enough memory.
********************************************************************/
int cr_prepare( struct crivcur *curve, real vi, FILE *warnings)
{
  int n;

  if (!curve->the_sort || !curve->exp_sort) cr_sort(curve);

  n = cut_zeros(curve->exp_list, curve->exp_leng, curve->exp_file, warnings);
  if (n < curve->exp_leng)
  {
    curve->exp_leng = n;
    if (n < 2) return 0;
  }

  curve->exp_gap = largest_step(curve->exp_list, curve->exp_leng, vi);
  curve->the_gap = largest_step(curve->the_list, curve->the_leng, vi);
  if ((curve->exp_gap < 0.) || (curve->the_gap < 0.)) return I_NO_MEMORY;

  if ((prepare_parts(curve, 0, vi) != 1) || (prepare_parts(curve, 1, vi) != 1)) return I_NO_MEMORY;
  curve->exp_spline = curve->the_spline = 1;
  return 1;
}

static int is_energy(real eng)
{
  return !IS_EQUAL_REAL(eng, F_GAP) && !IS_EQUAL_REAL(eng, F_END_OF_LIST);
}

/********************************************************************
 Weight of point i of the common energies in an integral (trapezoidal
 rule): half of the steps to its neighbours. There is no step across
 F_GAP, and none at the ends of the list.
********************************************************************/
real cr_width( const real *eng, int i)
{
  real width = 0.;

  if (!is_energy(eng[i])) return 0.;
  if ((i > 0) && is_energy(eng[i - 1])) width += eng[i] - eng[i - 1];
  if (is_energy(eng[i + 1])) width += eng[i + 1] - eng[i];
  return width / 2.;
}
