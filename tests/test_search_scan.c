/*
 * The scan with a rough function and simplex searches with the exact one (srscan.c), with functions whose minimum is
 * known, and the rough settings in the bulk file.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "test_support.h"

#include "search.h"

#define MAX_CALLS 2000

static int n_dim, n_rough, n_exact;
static real start_of_rough[4], largest, points[MAX_CALLS][4], exact_first[4];
static real best_seen, limit_low;
static real wrong_place;      /* minimum of the rough function */

static void begin(int ndim)
{
  n_dim = ndim;
  n_rough = n_exact = 0;
  largest = 0.;
  best_seen = 1.e30;
  limit_low = -10.;
  wrong_place = 0.25;
}

/* Two valleys in the first parameter: at -0.25 (value 0.2) and at +0.25 (value 0). */
static real valleys(const real *x, real place)
{
  real sum = MIN(20. * (x[1] + 0.25) * (x[1] + 0.25) + 0.2, 20. * (x[1] - place) * (x[1] - place));
  for (int j = 2; j <= n_dim; j++) sum += (x[j] - 0.1) * (x[j] - 0.1);
  return sum;
}

static real rough(const real *x)
{
  if (x[1] < limit_low) return HUGE_VAL;
  for (int j = 1; j <= n_dim; j++)
  {
    if (n_rough == 0) start_of_rough[j] = x[j];
    if (n_rough < MAX_CALLS) points[n_rough][j] = x[j];
    largest = MAX(largest, fabs(x[j]));
  }
  n_rough++;
  return 100. + valleys(x, wrong_place);          /* the values are wrong, but the order is right */
}

static real exact(const real *x)
{
  const real value = valleys(x, 0.25);
  if (n_exact == 0) memcpy(exact_first, x, sizeof(real) * (size_t)(n_dim + 1));
  n_exact++;
  best_seen = MIN(best_seen, value);
  return value;
}

static int run(const sr_scan_cfg *cfg, const char *log, real *best, real *value, int *evals)
{
  return sr_scan_optimize(cfg, n_dim, rough, exact, log, best, value, evals);
}

static int test_best_valley(void)
{
  sr_scan_cfg cfg;
  real best[4], value = -1.;
  int evals = -1;

  begin(3);
  sr_scan_cfg_init(&cfg, 3, 0.05);
  CLEED_TEST_ASSERT(cfg.points == 300 && cfg.span == 0.4 && cfg.step == 0.05);
  CLEED_TEST_ASSERT(run(&cfg, NULL, best, &value, &evals) == 0);

  /* the scan: first the start, all inside of the span, and the span is used */
  CLEED_TEST_ASSERT(n_rough == 300 && start_of_rough[1] == 0. && start_of_rough[2] == 0. && start_of_rough[3] == 0.);
  CLEED_TEST_ASSERT(largest <= 0.4 && largest > 0.38);
  /* the result is from the exact function, in the better valley */
  CLEED_TEST_ASSERT_NEAR(best[1], 0.25, 0.02);
  CLEED_TEST_ASSERT_NEAR(best[2], 0.1, 0.05);
  CLEED_TEST_ASSERT_NEAR(best[3], 0.1, 0.05);
  CLEED_TEST_ASSERT(value == best_seen && value == valleys(best, 0.25) && value < 1.e-3);
  CLEED_TEST_ASSERT(evals == n_exact);

  /* the first simplex search starts at the best rough point */
  int low = 0;
  for (int i = 1; i < n_rough; i++) if (valleys(points[i], 0.25) < valleys(points[low], 0.25)) low = i;
  for (int j = 1; j <= 3; j++) CLEED_TEST_ASSERT(exact_first[j] == points[low][j]);
  return 0;
}

/* The best rough point is in the wrong valley, which is not deep. The second search must start far away from it. */
static int test_wrong_rough_order(void)
{
  sr_scan_cfg cfg;
  real best[4], value;
  int evals;

  begin(1);
  wrong_place = 5.;
  sr_scan_cfg_init(&cfg, 1, 0.05);
  CLEED_TEST_ASSERT(cfg.points == 200);
  cfg.max_searches = 1;
  CLEED_TEST_ASSERT(run(&cfg, NULL, best, &value, &evals) == 0);
  CLEED_TEST_ASSERT_NEAR(best[1], -0.25, 0.02);
  CLEED_TEST_ASSERT_NEAR(value, 0.2, 1.e-3);

  begin(1);
  wrong_place = 5.;
  cfg.max_searches = 10;
  CLEED_TEST_ASSERT(run(&cfg, NULL, best, &value, &evals) == 0);
  CLEED_TEST_ASSERT_NEAR(best[1], 0.25, 0.02);
  CLEED_TEST_ASSERT(value == best_seen && evals == n_exact);
  return 0;
}

/* The starts of two searches differ by more than a quarter of the span, and the log file has a line for each one. */
static int test_distance_and_log(void)
{
  const char *log = "test_search_scan.log";
  sr_scan_cfg cfg;
  real best[4], value, lowest = 1.e30;
  real starts[10][4];
  char line[512];
  int evals, n = 0, last = 0;
  FILE *stream;

  remove(log);
  begin(2);
  sr_scan_cfg_init(&cfg, 2, 0.05);
  cfg.span = 0.8;
  cfg.seed = 3;
  CLEED_TEST_ASSERT(run(&cfg, log, best, &value, &evals) == 0);
  stream = fopen(log, "r");
  CLEED_TEST_ASSERT(stream != NULL);
  while (fgets(line, sizeof(line), stream) != NULL)
  {
    int number, point, until;
    double rough_value, first, end;
    if (sscanf(line, "=> Simplex search %d from structure %d of the scan: rough %lf, exact %lf, at the end %lf, %d",
               &number, &point, &rough_value, &first, &end, &until) != 6) continue;
    CLEED_TEST_ASSERT(number == n + 1 && n < 10 && point >= 1 && point <= n_rough && until > last && end <= first);
    last = until;
    for (int j = 1; j <= 2; j++) starts[n][j] = points[point-1][j];
    CLEED_TEST_ASSERT_NEAR(rough_value, 100. + valleys(starts[n], 0.25), 1.e-4);
    CLEED_TEST_ASSERT_NEAR(first, valleys(starts[n], 0.25), 1.e-4);
    lowest = MIN(lowest, end);
    for (int i = 0; i < n; i++)
      CLEED_TEST_ASSERT(MAX(fabs(starts[i][1] - starts[n][1]), fabs(starts[i][2] - starts[n][2])) > 0.2);
    n++;
  }
  fclose(stream);
  remove(log);
  CLEED_TEST_ASSERT(n == 10 && last == evals && evals == n_exact);
  CLEED_TEST_ASSERT_NEAR(lowest, value, 1.e-4);

  /* a search with -v continues from the simplex of the best search, not from the last one */
  stream = fopen("test_search_scan.ver", "r");
  CLEED_TEST_ASSERT(stream != NULL);
  CLEED_TEST_ASSERT(fgets(line, sizeof(line), stream) != NULL && !strncmp(line, "2 3 test_search_scan", 20));
  lowest = 1.e30;
  for (int i = 0; i < 3; i++)
  {
    double y;
    CLEED_TEST_ASSERT(fgets(line, sizeof(line), stream) != NULL && sscanf(line, "%lf", &y) == 1);
    lowest = MIN(lowest, y);
  }
  fclose(stream);
  CLEED_TEST_ASSERT(fabs(lowest - value) <= 1.e-6 * value + 1.e-12);
  return 0;
}

/* The largest number of calculations is never exceeded, and then the best point is still returned. */
static int test_limit(void)
{
  sr_scan_cfg cfg;
  real best[4], value;
  int evals;

  sr_scan_cfg_init(&cfg, 3, 0.05);
  cfg.points = 50;
  for (int limit = 1; limit <= 130; limit++)
  {
    begin(3);
    cfg.max_evals = limit;
    CLEED_TEST_ASSERT(run(&cfg, NULL, best, &value, &evals) == SR_AMOEBA_MAX_EVALS);
    CLEED_TEST_ASSERT(n_rough == 50 && evals == n_exact && evals <= limit && evals > limit - 5);
    CLEED_TEST_ASSERT(value == best_seen && value == valleys(best, 0.25));
  }
  return 0;
}

/* Structures outside of the limits do not count. Without any structure, one search from the start. */
static int test_outside(void)
{
  sr_scan_cfg cfg;
  real best[4], value;
  int evals;

  begin(2);
  limit_low = 0.3;                      /* the start is outside, and seven of eight others */
  sr_scan_cfg_init(&cfg, 2, 0.05);
  CLEED_TEST_ASSERT(run(&cfg, NULL, best, &value, &evals) == 0);
  CLEED_TEST_ASSERT(n_rough == 200 && start_of_rough[1] >= 0.3);

  begin(2);
  limit_low = 1.;
  remove("test_search_scan.log");
  CLEED_TEST_ASSERT(run(&cfg, "test_search_scan.log", best, &value, &evals) == 0);
  CLEED_TEST_ASSERT(n_rough == 0 && exact_first[1] == 0. && exact_first[2] == 0.);
  CLEED_TEST_ASSERT(evals == n_exact && value == best_seen);

  char text[1024] = "";
  FILE *stream = fopen("test_search_scan.log", "r");
  CLEED_TEST_ASSERT(stream != NULL);
  (void)fread(text, 1, sizeof(text) - 1, stream);
  fclose(stream);
  remove("test_search_scan.log");
  CLEED_TEST_ASSERT(strstr(text, "=> Simplex search 1 from the start, exact ") != NULL);
  CLEED_TEST_ASSERT(strstr(text, "=> Simplex search 2") == NULL && strstr(text, "rough") == NULL);
  return 0;
}

static int test_seed_and_arguments(void)
{
  sr_scan_cfg cfg;
  real best[4], value, first[2];
  int evals;

  sr_scan_cfg_init(&cfg, 2, 0.);
  CLEED_TEST_ASSERT(cfg.step == DPOS && cfg.max_searches == MAX_ITER_SCAN && cfg.max_evals == MAX_EVAL_SCAN);
  for (int i = 0; i < 3; i++)
  {
    begin(2);
    cfg.seed = (i == 2) ? 8 : 7;
    CLEED_TEST_ASSERT(run(&cfg, NULL, best, &value, &evals) == 0);
    if (i == 0) { first[0] = points[1][1]; first[1] = points[199][2]; }
    if (i == 1) CLEED_TEST_ASSERT(first[0] == points[1][1] && first[1] == points[199][2]);
    if (i == 2) CLEED_TEST_ASSERT(first[0] != points[1][1] && first[1] != points[199][2]);
  }

  sr_scan_cfg wrong[5] = { cfg, cfg, cfg, cfg, cfg };
  wrong[0].points = 0;
  wrong[1].span = 0.;
  wrong[2].step = NAN;
  wrong[3].max_searches = 0;
  wrong[4].max_evals = 0;
  for (int i = 0; i < 5; i++) CLEED_TEST_ASSERT(run(wrong + i, NULL, best, &value, &evals) == -1);
  CLEED_TEST_ASSERT(sr_scan_optimize(&cfg, 0, rough, exact, NULL, best, &value, &evals) == -1);
  CLEED_TEST_ASSERT(sr_scan_optimize(&cfg, 2, NULL, exact, NULL, best, &value, &evals) == -1);
  CLEED_TEST_ASSERT(sr_scan_optimize(NULL, 2, rough, exact, NULL, best, &value, &evals) == -1);
  return 0;
}

/* Which lines are added to the bulk file: the last line of each keyword counts. */
static int test_rough_settings(void)
{
  static const struct { const char *text, *added; } cases[] = {
    { "lm: 9\nep: 1.e-4\nei: 70.\nef: 170.\nes: 5.\n", "\nlm: 4\nep: 0.1\n" },
    { "lm: 9\nep: 1.e-4\nes: 5.",                      "\nlm: 4\nep: 0.1\n" },     /* no newline at the end */
    { "ei: 70.\nef: 230.\n",                          "\nlm: 4\nep: 0.1\n" },     /* no such lines */
    { "lm: 3\nep: 0.5\n",                             "\n" },                     /* already rough */
    { "lm: 4\nep: 0.1\n",                             "\n" },
    { "lm: 3\nep: 1.e-4\n",                           "\nep: 0.1\n" },
    { "lm: 5\nep: 0.2\n",                             "\nlm: 4\n" },
    { "LM:\t9 \n  Ep: 1.e-4\n",                       "\nlm: 4\nep: 0.1\n" },
    { "lm: 9\nep: 1.e-4\nlm: 2\nep: 0.3\n",           "\n" },
    { "lm: 2\nep: 0.3\nlm: 9\nep: 1.e-4\n",           "\nlm: 4\nep: 0.1\n" }
  };
  const char *name = "test_search_scan.bsr";

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
  {
    char expected[256], found[256] = "";
    FILE *stream = fopen(name, "wb");

    CLEED_TEST_ASSERT(stream != NULL);
    fputs(cases[i].text, stream);
    fclose(stream);
    CLEED_TEST_ASSERT(sr_scan_rough_bulk(name) == 0);

    snprintf(expected, sizeof(expected), "%s%s", cases[i].text, cases[i].added);
    stream = fopen(name, "r");
    CLEED_TEST_ASSERT(stream != NULL);
    (void)fread(found, 1, sizeof(found) - 1, stream);
    fclose(stream);
    remove(name);
    if (strcmp(found, expected)) fprintf(stderr, "case %d: %s\n", (int)i, found);
    CLEED_TEST_ASSERT(!strcmp(found, expected));
  }
  CLEED_TEST_ASSERT(sr_scan_rough_bulk("no such folder/x.bsr") == -1);
  return 0;
}

int main(void)
{
  sr_project = (char *)"test_search_scan";
  if (test_best_valley() != 0) return 1;
  if (test_wrong_rough_order() != 0) return 1;
  if (test_distance_and_log() != 0) return 1;
  if (test_limit() != 0) return 1;
  if (test_outside() != 0) return 1;
  if (test_seed_and_arguments() != 0) return 1;
  if (test_rough_settings() != 0) return 1;
  remove("test_search_scan.ver");
  remove("test_search_scan.vbk");
  return 0;
}
