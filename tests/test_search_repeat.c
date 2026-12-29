/*
 * New simplex searches at the result of the last one (sr_sx_repeat), with functions whose minimum is known.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "test_support.h"

#include "search.h"
#include "sr_simplex.h"

#define STEP 0.1
#define MAX_CALLS 4000

static const char *log_name = "test_search_repeat.log";
static int n_calls;
static real calls[MAX_CALLS][3], lowest;

static real record(const real *x, real value)
{
  if (n_calls < MAX_CALLS) for (int j = 1; j <= 2; j++) calls[n_calls][j] = x[j];
  n_calls++;
  lowest = MIN(lowest, value);
  return value;
}

/* A narrow valley with a flat ground, not parallel to a parameter. The minimum is 0.1 at place. */
static real place[3], flat;

static real valley(const real *x)
{
  const real d1 = x[1] - place[1], d2 = x[2] - place[2];
  return record(x, 0.1 + 5. * (d1 - d2) * (d1 - d2) + flat * (d1 + d2) * (d1 + d2));
}

static void set_valley(real x1, real x2, real curvature)
{
  place[1] = x1;
  place[2] = x2;
  flat = curvature;
}

static real distance(const real *x) { return hypot(x[1] - place[1], x[2] - place[2]); }

/* No minimum: the search can go on for ever. */
static real slope(const real *x) { return record(x, -x[1] + x[2] * x[2]); }

static real bowl(const real *x) { return record(x, 5. + 20. * (x[1] * x[1] + x[2] * x[2])); }

static real not_calculated(const real *x) { (void)x; return NAN; }

/* The first search, as in sr_sx */
static int first_search(sr_simplex_buffers *b, real (*func)(const real *), int limit)
{
  int nfunc = 0;

  n_calls = 0;
  lowest = 1.e30;
  if (sr_simplex_buffers_alloc(b, 2) != 0 || sr_simplex_build_initial(b, STEP, func) != 0) return -1;
  sr_amoeba_eval_limit = limit;
  return sr_amoeba(b->p, b->y, 2, R_TOLERANCE, func, &nfunc);
}

static int best_corner(const sr_simplex_buffers *b)
{
  int low = 1;
  for (int i = 2; i <= b->mpar; i++) if (b->y[i] < b->y[low]) low = i;
  return low;
}

/* Number of lines in the log file which contain the text */
static int lines_with(const char *text)
{
  char line[512];
  int n = 0;
  FILE *stream = fopen(log_name, "r");

  if (stream == NULL) return -1;
  while (fgets(line, sizeof(line), stream) != NULL) if (strstr(line, text) != NULL) n++;
  fclose(stream);
  return n;
}

/* How far from the minimum does the first search end, and how far the repeated one? */
static int compare(real *first, real *repeated, int *n_new)
{
  sr_simplex_buffers b;
  real old[3], old_value;
  int evals, n_first, low;

  remove(log_name);
  CLEED_TEST_ASSERT(first_search(&b, valley, 2000) == 0);
  low = best_corner(&b);
  for (int j = 1; j <= 2; j++) old[j] = b.p[low][j];
  old_value = b.y[low];
  *first = distance(old);

  evals = n_first = n_calls;
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, STEP, 30, valley, 2000, log_name, &evals) == 0);
  low = best_corner(&b);
  CLEED_TEST_ASSERT(b.y[low] <= old_value && b.y[low] == lowest);
  CLEED_TEST_ASSERT(evals == n_calls && evals > n_first && evals < 2000);
  *repeated = distance(b.p[low]);

  /* the first new simplex is at the old result, with a step in the other direction than the first search */
  for (int j = 1; j <= 2; j++) CLEED_TEST_ASSERT(calls[n_first][j] == old[j]);
  CLEED_TEST_ASSERT_NEAR(calls[n_first+1][1], old[1] - STEP, 1.e-6);
  CLEED_TEST_ASSERT_NEAR(calls[n_first+2][2], old[2] - STEP, 1.e-6);

  *n_new = lines_with("at the best structure, first step");
  CLEED_TEST_ASSERT(*n_new >= 2 && *n_new < 30 && lines_with("largest change of a parameter") == *n_new);
  CLEED_TEST_ASSERT(lines_with("first step -0.1000") == (*n_new + 1) / 2 && lines_with("first step 0.1000") == *n_new / 2);
  sr_simplex_buffers_free(&b);
  remove(log_name);
  return 0;
}

static int test_flat_valley(void)
{
  real first, repeated;
  int n;

  /* The reason for the option: all corners are equal within the tolerance, but the minimum is far away. */
  set_valley(0.6, 0.1, 0.01);
  if (compare(&first, &repeated, &n) != 0) return 1;
  CLEED_TEST_ASSERT(first > 0.3 && repeated < 0.05);

  /* Here the first new simplex comes back to the wrong place, only the one in the other direction goes on. */
  set_valley(0.3, -0.2, 0.05);
  if (compare(&first, &repeated, &n) != 0) return 1;
  CLEED_TEST_ASSERT(first > 0.05 && repeated < 0.04 && n > 2);

  /* A search which was at the minimum stays there, after one simplex in each direction. */
  set_valley(0., 0., 20.);
  if (compare(&first, &repeated, &n) != 0) return 1;
  CLEED_TEST_ASSERT(first < 1.e-6 && repeated < 1.e-6 && n == 2);
  return 0;
}

static int test_number_and_limit(void)
{
  sr_simplex_buffers b;
  int evals;

  set_valley(0.6, 0.1, 0.01);
  /* one new simplex is not enough, and there is no second one */
  CLEED_TEST_ASSERT(first_search(&b, slope, 60) == SR_AMOEBA_MAX_EVALS);
  evals = n_calls;
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, STEP, 1, valley, 2000, log_name, &evals) == SR_SX_MOVES);
  CLEED_TEST_ASSERT(evals == n_calls && lines_with("at the best structure") == 1);
  sr_simplex_buffers_free(&b);
  remove(log_name);

  /* never more calculations than the limit, wherever it is reached, and the best structure is still there */
  for (int more = 0; more < 25; more++)
  {
    int first, rc;
    CLEED_TEST_ASSERT(first_search(&b, slope, 40) == SR_AMOEBA_MAX_EVALS);
    evals = first = n_calls;
    rc = sr_sx_repeat(&b, STEP, 100, slope, first + more, log_name, &evals);
    CLEED_TEST_ASSERT(rc == SR_AMOEBA_MAX_EVALS);
    CLEED_TEST_ASSERT(evals == n_calls && n_calls <= first + more);
    CLEED_TEST_ASSERT(b.y[best_corner(&b)] == lowest);
    sr_simplex_buffers_free(&b);
  }
  remove(log_name);
  return 0;
}

/* The saved structure has a larger value after the first new simplex: one inside of the range replaces one outside of it.
   This is another result, although the parameters are nearly the same. */
static struct search_str saved;
static real saved_par[3];
static int n_before;

static real replaced(const real *x)
{
  if (n_calls == n_before + 3)
  {
    saved.rtot_min = 3.;
    saved_par[1] = 0.001;
  }
  return bowl(x);
}

static int test_saved_structure_is_replaced(void)
{
  struct search_str *old = sr_search;
  sr_simplex_buffers b;
  int evals, rc;

  CLEED_TEST_ASSERT(first_search(&b, bowl, 2000) == 0);
  evals = n_before = n_calls;
  saved.rtot_min = 2.;
  saved.par_min = saved_par;
  saved_par[1] = saved_par[2] = 0.;
  sr_search = &saved;
  rc = sr_sx_repeat(&b, STEP, 30, replaced, 2000, log_name, &evals);
  sr_search = old;
  CLEED_TEST_ASSERT(rc == 0);
  CLEED_TEST_ASSERT(lines_with("from 2.0000 to 3.0000") == 1 && lines_with("at the best structure, first step") == 3);
  sr_simplex_buffers_free(&b);
  remove(log_name);
  return 0;
}

static int test_wrong_arguments(void)
{
  sr_simplex_buffers b;
  int evals;

  CLEED_TEST_ASSERT(first_search(&b, valley, 2000) == 0);
  evals = n_calls;
  CLEED_TEST_ASSERT(sr_sx_repeat(NULL, STEP, 3, valley, 2000, log_name, &evals) == -1);
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, 0., 3, valley, 2000, log_name, &evals) == -1);
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, NAN, 3, valley, 2000, log_name, &evals) == -1);
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, STEP, 3, NULL, 2000, log_name, &evals) == -1);
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, STEP, 3, valley, 2000, NULL, &evals) == -1);
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, STEP, 3, valley, 2000, log_name, NULL) == -1);
  CLEED_TEST_ASSERT(evals == n_calls);
  /* a function without a value does not look like a result which stays */
  CLEED_TEST_ASSERT(sr_sx_repeat(&b, STEP, 3, not_calculated, 200, log_name, &evals) != 0);
  sr_simplex_buffers_free(&b);
  remove(log_name);
  return 0;
}

int main(void)
{
  if (test_flat_valley() != 0) return 1;
  if (test_number_and_limit() != 0) return 1;
  if (test_saved_structure_is_replaced() != 0) return 1;
  if (test_wrong_arguments() != 0) return 1;
  return 0;
}
