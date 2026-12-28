#include "search.h"

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "sr_simplex.h"
#include "test_support.h"

#define MAX_DIM    10
#define MAX_CALLS  6000

/* Every evaluation is recorded, so the search can be compared with what it has really calculated. */
static int calls, dims;
static real points[MAX_CALLS][MAX_DIM + 1], values[MAX_CALLS];
static real centre[MAX_DIM + 1], scale = 1.0;

/* Exactly the same number, false for NAN. */
static int same(real a, real b)
{
    return a <= b && a >= b;
}

static real record(const real *x, real f)
{
    if (calls < MAX_CALLS) {
        for (int i = 1; i <= dims; i++) points[calls][i] = x[i];
        values[calls] = f;
    }
    calls++;
    return f;
}

static real sum_of_squares(const real *x)
{
    real f = 0.0;
    for (int i = 1; i <= dims; i++) f += (real)(4 + i) * (x[i] - centre[i]) * (x[i] - centre[i]);
    return f;
}

static real quadratic(const real *x)
{
    return record(x, scale * (0.1 + sum_of_squares(x)));
}

static real rosenbrock(const real *x)
{
    const real a = 1.0 - x[1], b = x[2] - x[1] * x[1];
    return record(x, a * a + 100.0 * b * b);
}

/* A narrow valley along the diagonal: the parameters must be changed together, like the heights of two atoms. */
static real valley(const real *x)
{
    const real across = x[1] - x[2], along = 0.5 * (x[1] + x[2]) - 0.5;
    return record(x, 0.1 + 500.0 * across * across + 1.0 * along * along);
}

/* Minima at distances of 0.15 along each parameter, the deepest one is at the centre. */
static real several_minima(const real *x)
{
    real f = 0.1;
    for (int i = 1; i <= dims; i++) {
        const real d = x[i] - centre[i];
        f += 4.0 * d * d + 0.06 * (1.0 - cos(2.0 * 3.14159265358979 * d / 0.15));
    }
    return record(x, f);
}

/* Like a geometry outside the limits: the minimum of the function alone is at x[1] = 0.3, the limit is 0.1. */
static real limited(const real *x)
{
    const real d = x[1] - 0.3, e = x[2];
    real f = 0.1 + 2.0 * d * d + 5.0 * e * e;
    if (x[1] > 0.1) f += 1.0 + 1000.0 * (x[1] - 0.1) * (x[1] - 0.1);
    return record(x, f);
}

/* No value around the start and to the right. */
static real partly_undefined(const real *x)
{
    const int inside = x[1] * x[1] + x[2] * x[2] < 0.15 * 0.15;
    return record(x, (inside || x[1] > 0.4) ? NAN : 0.1 + sum_of_squares(x));
}

/* The same with a very large value instead. */
static real partly_infinite(const real *x)
{
    const int inside = x[1] * x[1] + x[2] * x[2] < 0.15 * 0.15;
    return record(x, (inside || x[1] > 0.4) ? HUGE_VAL : 0.1 + sum_of_squares(x));
}

static real undefined(const real *x)
{
    return record(x, NAN);
}

static real constant(const real *x)
{
    return record(x, 0.5);
}

/* the difference of two values is a number, but not their sum */
static real enormous(const real *x)
{
    return record(x, sum_of_squares(x) > 0.0 ? 1.6e308 : 0.0);
}

/* Equal values, or none, if x[1] is larger than -gap. Only the other side of the start is of use. */
static real gap, plateau;

static real one_side(const real *x)
{
    return record(x, x[1] > -gap ? plateau : 0.1 + sum_of_squares(x));
}

static real rounded(const real *x)
{
    return record(x, floor((0.1 + sum_of_squares(x)) * 1e4 + 0.5) / 1e4);
}

typedef struct result {
    real best[MAX_DIM + 1];
    real value;
    real temp;
} result;

/* Start at 0. The number of evaluations must be exact, and the result must be the best of them. */
static int anneal(real (*f)(const real *), int n, int evals, real step, uint64_t seed, result *r)
{
    sr_sa_cfg cfg;
    sr_sa_cfg_init(&cfg, step);
    cfg.max_evals = evals;
    cfg.seed = seed;

    int used = -1;
    calls = 0;
    dims = n;
    memset(r, 0, sizeof(*r));
    CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, n, f, r->best, &r->value, &used, &r->temp) == 0);
    CLEED_TEST_ASSERT(used == calls);
    CLEED_TEST_ASSERT(calls == evals && calls <= MAX_CALLS);

    int lowest = -1;
    for (int i = 0; i < calls; i++) {
        for (int j = 1; j <= n; j++) CLEED_TEST_ASSERT(isfinite(points[i][j]));
        if (!isnan(values[i]) && (lowest < 0 || values[i] < values[lowest])) lowest = i;
    }
    if (lowest >= 0) {
        CLEED_TEST_ASSERT(same(r->value, values[lowest]));
        for (int j = 1; j <= n; j++) CLEED_TEST_ASSERT(same(r->best[j], points[lowest][j]));
    }
    return 0;
}

/* Another centre for each seed, up to `size` from the start in each parameter. */
static void move_centre(int seed, real size)
{
    for (int i = 1; i <= MAX_DIM; i++) {
        centre[i] = size * sin(1.7 * seed + 2.3 * i * i);
    }
}

/* How many of 100 searches end at most `tolerance` above `minimum`? -1 for an error. */
static int successes(const char *name, real (*f)(const real *), int n, int evals, real step, real size,
                     real minimum, real tolerance)
{
    int found = 0;
    result r;
    for (int seed = 1; seed <= 100; seed++) {
        move_centre(seed, size);
        if (anneal(f, n, evals, step, (uint64_t)seed, &r) != 0) return -1;
        if (r.value <= minimum + tolerance) found++;
    }
    fprintf(stderr, "%s: %d of 100\n", name, found);
    return found;
}

static int test_success_with_many_seeds(void)
{
    CLEED_TEST_ASSERT(successes("quadratic, 1 parameter", quadratic, 1, 60, 0.1, 0.3, 0.1, 1e-3) >= 90);
    CLEED_TEST_ASSERT(successes("quadratic, 3 parameters", quadratic, 3, 150, 0.1, 0.3, 0.1, 2e-3) >= 90);
    CLEED_TEST_ASSERT(successes("quadratic, 10 parameters", quadratic, 10, 1000, 0.1, 0.2, 0.1, 1e-2) >= 90);
    CLEED_TEST_ASSERT(successes("rounded, 3 parameters", rounded, 3, 200, 0.1, 0.2, 0.1, 2e-3) >= 90);
    CLEED_TEST_ASSERT(successes("Rosenbrock", rosenbrock, 2, 2000, 0.5, 0.0, 0.0, 1e-2) >= 90);
    CLEED_TEST_ASSERT(successes("valley", valley, 2, 1000, 0.1, 0.0, 0.1, 1e-2) >= 75);
    CLEED_TEST_ASSERT(successes("several minima, 1 parameter", several_minima, 1, 200, 0.1, 0.3, 0.1, 1e-2) >= 80);
    CLEED_TEST_ASSERT(successes("several minima, 3 parameters", several_minima, 3, 1000, 0.1, 0.3, 0.1, 1e-2) >= 75);
    return 0;
}

/* The simplex method goes to the nearest minimum. */
static int test_better_than_simplex(void)
{
    int found = 0;
    dims = 3;
    sr_simplex_buffers b;
    CLEED_TEST_ASSERT(sr_simplex_buffers_alloc(&b, 3) == 0);
    for (int seed = 1; seed <= 100; seed++) {
        int evals = 0;
        real lowest = HUGE_VAL;
        calls = 0;
        move_centre(seed, 0.3);
        CLEED_TEST_ASSERT(sr_simplex_build_initial(&b, 0.1, several_minima) == 0);
        (void)sr_amoeba(b.p, b.y, 3, R_TOLERANCE, several_minima, &evals);
        for (int i = 1; i <= 4; i++) lowest = b.y[i] < lowest ? b.y[i] : lowest;
        if (lowest <= 0.1 + 1e-2) found++;
    }
    sr_simplex_buffers_free(&b);
    fprintf(stderr, "several minima, simplex: %d of 100\n", found);
    CLEED_TEST_ASSERT(found <= 50);
    return 0;
}

/* The limit is exact and all evaluations are used, also if there are fewer than parameters. */
static int test_number_of_evaluations(void)
{
    result r;
    const int dimensions[] = {1, 2, 3, 10};
    for (int k = 0; k < 4; k++) {
        for (int evals = 1; evals <= 80; evals++) {
            move_centre(evals, 0.2);
            CLEED_TEST_ASSERT(anneal(quadratic, dimensions[k], evals, 0.1, 5, &r) == 0);
        }
    }

    /* 30 temperatures: start, 2 * 3 first steps, 30 * max_iters */
    sr_sa_cfg cfg;
    int used = 0;
    sr_sa_cfg_init(&cfg, 0.1);
    CLEED_TEST_ASSERT(cfg.max_evals == 2000 && cfg.max_iters == 0);
    cfg.max_iters = 2;
    calls = 0;
    dims = 3;
    memset(&r, 0, sizeof(r));
    CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 3, quadratic, r.best, &r.value, &used, NULL) == 0);
    CLEED_TEST_ASSERT(used == 1 + 6 + 30 * 2 && calls == used);

    /* also with one evaluation for each temperature the first steps are not all: the last ones are at a temperature */
    cfg.max_iters = 1;
    for (int k = 0; k < 4; k++) {
        const int n = dimensions[k];
        const int first = 2 * n + 1 > 5 ? 2 * n + 1 : 5;
        calls = 0;
        dims = n;
        CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, n, quadratic, r.best, &r.value, &used, NULL) == 0);
        CLEED_TEST_ASSERT(used == first + 30 && calls == used);
    }
    cfg.max_iters = 2;
    dims = 3;

    /* no limit without a temperature: no two points have a value */
    calls = 0;
    CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 3, undefined, r.best, &r.value, &used, NULL) == 0);
    CLEED_TEST_ASSERT(used == 2000 && calls == used && !isfinite(r.value));

    cfg.max_iters = 100000000;
    cfg.max_evals = 90;
    calls = 0;
    CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 3, quadratic, r.best, &r.value, &used, NULL) == 0);
    CLEED_TEST_ASSERT(used == 90 && calls == used);

    /* defaults */
    calls = 0;
    memset(&r, 0, sizeof(r));
    CLEED_TEST_ASSERT(sr_sa_optimize(NULL, 3, quadratic, r.best, &r.value, NULL, NULL) == 0);
    CLEED_TEST_ASSERT(calls == 2000);
    return 0;
}

static int test_same_seed_same_search(void)
{
    static real first[300][4];
    result a = {0}, b = {0};
    move_centre(3, 0.2);
    for (int seed = 0; seed <= 3; seed++) {
        CLEED_TEST_ASSERT(anneal(several_minima, 3, 300, 0.1, (uint64_t)seed, &a) == 0);
        for (int i = 0; i < 300; i++) memcpy(first[i], points[i], sizeof(first[i]));

        /* no point is calculated twice */
        for (int i = 0; i < 300; i++) {
            for (int k = 0; k < i; k++) {
                CLEED_TEST_ASSERT(!same(points[i][1], points[k][1]) || !same(points[i][2], points[k][2])
                                  || !same(points[i][3], points[k][3]));
            }
        }

        CLEED_TEST_ASSERT(anneal(several_minima, 3, 300, 0.1, (uint64_t)seed, &b) == 0);
        for (int i = 0; i < 300; i++) {
            for (int j = 1; j <= 3; j++) CLEED_TEST_ASSERT(same(first[i][j], points[i][j]));
        }
        CLEED_TEST_ASSERT(same(a.value, b.value) && same(a.temp, b.temp));

        /* another seed: nearly all points are different */
        CLEED_TEST_ASSERT(anneal(several_minima, 3, 300, 0.1, (uint64_t)seed + 1, &b) == 0);
        int different = 0;
        for (int i = 0; i < 300; i++) {
            different += !same(first[i][1], points[i][1]) || !same(first[i][2], points[i][2]);
        }
        CLEED_TEST_ASSERT(different > 250);
    }
    return 0;
}

/* The first steps have the length of the option -d, one parameter after the other, first on one side of the
   start and then on the other one, or further on the better side. */
static int test_first_steps(void)
{
    result r;
    int plus = 0;
    for (int seed = 1; seed <= 100; seed++) {
        for (int j = 1; j <= 4; j++) centre[j] = 0.0;          /* the start is the minimum */
        CLEED_TEST_ASSERT(anneal(quadratic, 4, 400, 0.07, (uint64_t)seed, &r) == 0);
        for (int j = 1; j <= 4; j++) CLEED_TEST_ASSERT(points[0][j] == 0.0);
        for (int i = 1; i < 9; i++) {                          /* no worse point is accepted */
            const int parameter = 1 + (i - 1) % 4;
            for (int j = 1; j <= 4; j++) {
                CLEED_TEST_ASSERT_NEAR(fabs((double)points[i][j]), j == parameter ? 0.07 : 0.0, 1e-12);
            }
            if (i < 5) plus += points[i][i] > 0.0;
            else CLEED_TEST_ASSERT(same(points[i][parameter], -points[i - 4][parameter]));
        }

        centre[1] = 5.0;                                      /* one parameter, the minimum is far away */
        CLEED_TEST_ASSERT(anneal(quadratic, 1, 3, 0.07, (uint64_t)seed, &r) == 0);
        const real one = points[1][1], two = points[2][1];
        if (one > 0.0) CLEED_TEST_ASSERT_NEAR(two, 0.14, 1e-12);
        else CLEED_TEST_ASSERT_NEAR(two, 0.07, 1e-12);
        CLEED_TEST_ASSERT_NEAR(fabs((double)one), 0.07, 1e-12);
    }
    CLEED_TEST_ASSERT(plus > 100 && plus < 300);

    /* without any better value they are on both sides of the start, no point is calculated twice */
    for (int k = 0; k < 2; k++) {
        CLEED_TEST_ASSERT(anneal(k == 0 ? constant : undefined, 4, 9, 0.07, 3, &r) == 0);
        for (int i = 1; i < 9; i++) {
            for (int j = 1; j <= 4; j++) {
                CLEED_TEST_ASSERT_NEAR(fabs((double)points[i][j]), j == 1 + (i - 1) % 4 ? 0.07 : 0.0, 1e-12);
                if (i > 4) CLEED_TEST_ASSERT(same(points[i][j], -points[i - 4][j]));
            }
        }
    }

    /* small seeds also give different searches from the start */
    int sides[9];
    for (int seed = 1; seed <= 8; seed++) {
        for (int j = 1; j <= 8; j++) centre[j] = 0.0;
        CLEED_TEST_ASSERT(anneal(quadratic, 8, 9, 0.07, (uint64_t)seed, &r) == 0);
        sides[seed] = 0;
        for (int j = 1; j <= 8; j++) sides[seed] = 2 * sides[seed] + (points[j][j] > 0.0);
        for (int other = 1; other < seed; other++) CLEED_TEST_ASSERT(sides[seed] != sides[other]);
    }
    return 0;
}

/* Steps along one parameter are never longer than 5 times the first one, but they do become longer and shorter. */
static int test_length_of_steps(void)
{
    result r;
    real longest = 0.0;
    centre[1] = 10.0;
    CLEED_TEST_ASSERT(anneal(quadratic, 1, 400, 0.1, 1, &r) == 0);
    CLEED_TEST_ASSERT_NEAR(r.best[1], 10.0, 0.01);
    for (int i = 1; i < 100; i++) {
        const real step = (real)fabs((double)(points[i][1] - points[i - 1][1]));
        if (step > longest) longest = step;
    }
    CLEED_TEST_ASSERT(longest > 0.3 && longest < 2.0);

    /* near to the end all steps are short */
    for (int i = 380; i < 400; i++) CLEED_TEST_ASSERT_NEAR(points[i][1], 10.0, 0.05);

    /* a very narrow minimum: the steps become shorter, but not without end */
    centre[1] = 0.05;
    scale = 1e6;
    CLEED_TEST_ASSERT(anneal(quadratic, 1, 2000, 0.1, 1, &r) == 0);
    scale = 1.0;
    longest = 0.0;
    for (int i = 1950; i < 2000; i++) longest = (real)fmax(longest, fabs((double)(points[i][1] - points[i - 1][1])));
    CLEED_TEST_ASSERT(longest > 0.5e-4 && longest < 5e-4);

    /* without any slope all steps are accepted: they become long, but not without end */
    CLEED_TEST_ASSERT(anneal(constant, 2, 500, 0.1, 1, &r) == 0);
    CLEED_TEST_ASSERT(r.value == 0.5);
    int long_steps = 0, returns = 0;
    for (int i = 1; i < 500; i++) {
        const real step = (real)fmax(fabs((double)(points[i][1] - points[i - 1][1])),
                                     fabs((double)(points[i][2] - points[i - 1][2])));
        if (step > 0.5 + 1e-9) returns++;                      /* to the best point, after each temperature */
        else if (step > 0.4) long_steps++;
    }
    CLEED_TEST_ASSERT(long_steps > 10 && returns < 30);
    return 0;
}

/* The largest change of a parameter from one recorded point to another one, without the parameter `except`. */
static real largest_change(int from, int to, int except)
{
    real largest = 0.0;
    for (int j = 1; j <= dims; j++) {
        if (j != except) largest = (real)fmax(largest, fabs((double)(points[to][j] - points[from][j])));
    }
    return largest;
}

/* The step from one point to another one is `factor` times the distance between two of the `n` points in `list`.
   The smallest possible factor, or HUGE_VAL. */
static real factor_of_direction(int from, int to, const int *list, int n)
{
    real factor = HUGE_VAL;
    for (int k = 0; k < n; k++) {
        const real *a = points[list[k]];
        for (int m = k + 1; m < n; m++) {
            const real *b = points[list[m]];
            real length = 0.0, product = 0.0, rest = 0.0;
            for (int j = 1; j <= dims; j++) {
                length += (b[j] - a[j]) * (b[j] - a[j]);
                product += (b[j] - a[j]) * (points[to][j] - points[from][j]);
            }
            for (int j = 1; j <= dims; j++) {
                const real change = product / length * (b[j] - a[j]);
                rest = (real)fmax(rest, fabs((double)(points[to][j] - points[from][j] - change)));
            }
            if (rest < 1e-10) factor = (real)fmin(factor, fabs((double)(product / length)));
        }
    }
    return factor;
}

/* Without any slope all steps after the first ones are accepted, so the rule for them can be seen: three steps along
   one parameter after the other (two for two parameters), then one in the direction between two of the last 8 n
   accepted points, up to twice as far. Each step starts from the point before, or from the best one, which is the
   start here, after a change of the temperature. */
static int test_steps_in_a_direction(void)
{
    static const int dimensions[] = {2, 3, 5};
    int directed = 0, far_ones = 0;
    result r;
    for (int seed = 1; seed <= 20; seed++) {
        for (int k = 0; k < 3; k++) {
            const int n = dimensions[k], period = n < 3 ? 3 : 4;
            int accepted[300], n_accepted = 0, singles = 0;
            accepted[n_accepted++] = 0;    /* the start, but not the first steps */
            CLEED_TEST_ASSERT(anneal(constant, n, 300, 0.1, (uint64_t)seed, &r) == 0);
            for (int i = 2 * n + 1; i < 300; i++) {
                if (i > 2 * n + 2 && (i - 2 * n - 3) % period == 0) {
                    const int number = n_accepted < 8 * n ? n_accepted : 8 * n;
                    const int *last = accepted + n_accepted - number;
                    const real factor = (real)fmin(factor_of_direction(i - 1, i, last, number),
                                                   factor_of_direction(0, i, last, number));
                    CLEED_TEST_ASSERT(factor <= 2.0 + 1e-6);
                    directed++;
                    far_ones += factor > 1.0 + 1e-6;
                } else {
                    const int parameter = 1 + singles++ % n;
                    CLEED_TEST_ASSERT(largest_change(i - 1, i, parameter) <= 0.0
                                      || largest_change(0, i, parameter) <= 0.0);
                }
                accepted[n_accepted++] = i;
            }
        }
    }
    fprintf(stderr, "%d of %d steps are longer than the distance between the two points\n", far_ones, directed);
    CLEED_TEST_ASSERT(far_ones > directed / 10);
    return 0;
}

/* The start is on a plateau, or it has no value, and there is a minimum on one side. A search which always goes on in
   the same direction finds it in half of the cases. */
static int test_start_on_a_plateau(void)
{
    result r;
    for (int k = 0; k < 2; k++) {
        plateau = k == 0 ? NAN : 5.0;
        for (int n = 1; n <= 5; n += 2) {
            for (int is_far = 0; is_far < 2; is_far++) {
                int lost = 0;
                gap = is_far ? 0.15 : 0.05;
                for (int j = 1; j <= n; j++) centre[j] = 0.0;
                centre[1] = -gap - 0.05;
                for (int seed = 1; seed <= 100; seed++) {
                    CLEED_TEST_ASSERT(anneal(one_side, n, 2000, 0.1, (uint64_t)seed, &r) == 0);
                    lost += !(r.value < 0.11);
                }
                fprintf(stderr, "%s, %d parameters, minimum begins at %.2f: not found in %d of 100\n",
                        k == 0 ? "no value" : "plateau", n, (double)gap, lost);
                CLEED_TEST_ASSERT(lost <= (is_far ? 20 : 0));    /* the first steps are longer than 0.05 */
            }
        }
    }
    return 0;
}

/* The last temperatures are 0 then, but the first one is set only once. */
static int test_enormous_values(void)
{
    result r;
    sr_sa_cfg cfg;
    real temp[2];

    for (int j = 1; j <= 3; j++) centre[j] = 0.0;
    CLEED_TEST_ASSERT(anneal(enormous, 3, 200, 0.1, 1, &r) == 0);
    CLEED_TEST_ASSERT(r.value == 0.0 && r.temp > 1e308 && isfinite(r.temp));

    sr_sa_cfg_init(&cfg, 0.1);
    cfg.temp_end = 1e-300;
    scale = 1e300;
    for (int k = 0; k < 2; k++) {
        cfg.max_evals = k == 0 ? 5 : 200;
        calls = 0;
        dims = 3;
        memset(&r, 0, sizeof(r));
        CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 3, quadratic, r.best, &r.value, NULL, &temp[k]) == 0);
        CLEED_TEST_ASSERT(calls == cfg.max_evals);
    }
    scale = 1.0;
    CLEED_TEST_ASSERT(temp[0] > 1e298 && same(temp[0], temp[1]));
    return 0;
}

/* The temperature comes from the function values, so a function with other units gives the same search. */
static int test_first_temperature(void)
{
    static real first[400][4];
    result a = {0}, b = {0};
    sr_sa_cfg cfg;

    /* start in the minimum: the four differences are 5, 6, 7 and 5 times 0.01, the median is 0.055 */
    for (int j = 1; j <= 3; j++) centre[j] = 0.0;
    CLEED_TEST_ASSERT(anneal(quadratic, 3, 4, 0.1, 1, &a) == 0);
    CLEED_TEST_ASSERT(a.temp == 0.0);                          /* not known yet */
    CLEED_TEST_ASSERT(anneal(quadratic, 3, 5, 0.1, 1, &a) == 0);
    CLEED_TEST_ASSERT_NEAR(a.temp, 0.055 / log(1.0 / 0.3), 1e-9);

    /* one difference for each parameter if there are more than four: 0.05, 0.06 ... 0.14 */
    for (int j = 1; j <= 10; j++) centre[j] = 0.0;
    CLEED_TEST_ASSERT(anneal(quadratic, 10, 10, 0.1, 1, &a) == 0);
    CLEED_TEST_ASSERT(a.temp == 0.0);
    CLEED_TEST_ASSERT(anneal(quadratic, 10, 11, 0.1, 1, &a) == 0);
    CLEED_TEST_ASSERT_NEAR(a.temp, 0.095 / log(1.0 / 0.3), 1e-9);

    move_centre(2, 0.2);
    sr_sa_cfg_init(&cfg, 0.1);
    cfg.max_evals = 400;
    cfg.seed = 9;
    for (int k = 0; k < 2; k++) {
        result *r = k == 0 ? &a : &b;
        scale = k == 0 ? 1.0 : 1024.0;
        cfg.temp_end = scale * 1e-4;
        calls = 0;
        dims = 3;
        memset(r, 0, sizeof(*r));
        CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 3, quadratic, r->best, &r->value, NULL, &r->temp) == 0);
        if (k == 0) for (int i = 0; i < 400; i++) memcpy(first[i], points[i], sizeof(first[i]));
    }
    scale = 1.0;
    CLEED_TEST_ASSERT_NEAR(b.temp / a.temp, 1024.0, 1e-6);
    for (int i = 0; i < 400; i++) {
        for (int j = 1; j <= 3; j++) CLEED_TEST_ASSERT_NEAR(first[i][j], points[i][j], 1e-9);
    }

    /* limits of the first temperature */
    cfg.temp_end = 1e-4;
    cfg.temp_max = 0.5 * a.temp;
    memset(b.best, 0, sizeof(b.best));
    CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 3, quadratic, b.best, &b.value, NULL, &b.temp) == 0);
    CLEED_TEST_ASSERT(same(b.temp, cfg.temp_max));
    CLEED_TEST_ASSERT(anneal(constant, 2, 100, 0.1, 1, &a) == 0);
    CLEED_TEST_ASSERT(same(a.temp, (real)1e-4));
    return 0;
}

/* The first 2 n steps do not use the temperature. The cooling must wait for them in a short search too: the step after
   them has the first temperature, where many worse points are accepted. The step behind it shows if it was accepted. */
static int test_no_cooling_before_the_first_steps(void)
{
    result r;
    int accepted = 0;
    for (int j = 1; j <= 10; j++) centre[j] = 0.0;    /* the start is the minimum */
    for (int seed = 1; seed <= 1000; seed++) {
        CLEED_TEST_ASSERT(anneal(quadratic, 10, 71, 0.1, (uint64_t)seed, &r) == 0);
        for (int j = 1; j <= 10; j++) CLEED_TEST_ASSERT(j == 1 || same(points[21][j], 0.0));
        CLEED_TEST_ASSERT(!same(points[21][1], 0.0));
        accepted += same(points[22][1], points[21][1]);
    }
    fprintf(stderr, "first step after the first 2 n steps: %d of 1000 are accepted\n", accepted);
    CLEED_TEST_ASSERT(accepted > 750);
    return 0;
}

/* At the first temperatures the search is far above the best value, at the last ones near to it. */
static int test_cooling(void)
{
    result r;
    real early = 0.0, late = 0.0;
    for (int seed = 1; seed <= 100; seed++) {
        move_centre(seed, 0.2);
        CLEED_TEST_ASSERT(anneal(several_minima, 3, 600, 0.1, (uint64_t)seed, &r) == 0);
        for (int i = 20; i < 120; i++) early += values[i] - r.value;
        for (int i = 500; i < 600; i++) late += values[i] - r.value;
    }
    early /= 100 * 100;
    late /= 100 * 100;
    fprintf(stderr, "above the best value: %.4f at the start, %.4f at the end\n", (double)early, (double)late);
    CLEED_TEST_ASSERT(early > 0.1);
    CLEED_TEST_ASSERT(late < 0.05 * early);
    return 0;
}

/* At a constant temperature the values above the minimum are proportional to it (Boltzmann distribution). */
static int test_rule_of_metropolis(void)
{
    for (int k = 0; k < 2; k++) {
        const real temp = k == 0 ? 0.001 : 0.01;
        real sum = 0.0;
        centre[1] = 0.0;
        dims = 1;
        for (int seed = 1; seed <= 50; seed++) {
            sr_sa_cfg cfg;
            real x[2] = {0.0, 0.0}, value = 0.0;
            sr_sa_cfg_init(&cfg, 0.1);
            cfg.max_evals = 4000;
            cfg.temp_max = temp;
            cfg.temp_end = temp;
            cfg.seed = (uint64_t)seed;
            calls = 0;
            CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 1, quadratic, x, &value, NULL, NULL) == 0);
            for (int i = 100; i < 4000; i++) sum += values[i] - 0.1;
        }
        const real mean = sum / (50 * 3900 * temp);
        fprintf(stderr, "mean value above the minimum: %.3f of the temperature %g\n", (double)mean, (double)temp);
        CLEED_TEST_ASSERT(mean > 3.0 && mean < 5.0);
    }
    return 0;
}

/* After each temperature the search goes on from the best point, with the value of this point. With one evaluation at
   each temperature and a temperature at which all points are accepted, all trial points are beside the best one. If the
   last one was worse, the next one is on the other side. */
static int test_return_to_the_best_point(void)
{
    int worse = 0;
    for (int seed = 1; seed <= 20; seed++) {
        sr_sa_cfg cfg;
        real x[2] = {0.0, 0.0}, value = 0.0;
        int used = 0, best = 0;
        sr_sa_cfg_init(&cfg, 0.1);
        cfg.max_iters = 1;
        cfg.temp_end = 1e6;
        cfg.seed = (uint64_t)seed;
        move_centre(seed, 0.3);
        dims = 1;
        calls = 0;
        CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 1, quadratic, x, &value, &used, NULL) == 0);
        CLEED_TEST_ASSERT(used == 35);
        for (int i = 1; i < used - 1; i++) {
            const int is_worse = values[i] > values[best];
            const real before = points[i][1] - points[best][1], after = points[i + 1][1] - points[best][1];
            if (i > 5 && is_worse) {
                CLEED_TEST_ASSERT(before * after <= 0.0);
                worse++;
            }
            if (!is_worse) best = i;
        }
    }
    CLEED_TEST_ASSERT(worse > 100);
    return 0;
}

static int number_of_changes(const real *a, const real *b)
{
    int n = 0;
    for (int i = 1; i <= dims; i++) n += !same(a[i], b[i]);
    return n;
}

/* Every temperature has max_iters evaluations, counted from the first steps. Most steps change one of the parameters. The
   first step of a temperature begins at the best point, the others at the last one, because all points are accepted. */
static int test_same_number_at_each_temperature(void)
{
    const int numbers[] = {1, 2, 3, 5};
    for (int k = 0; k < 12; k++) {
        const int number = numbers[k % 4], first = k < 4 ? 7 : 21;    /* 2 * dims + 1 */
        int from_best = 0, from_last = 0;
        dims = k < 4 ? 3 : 10;
        for (int seed = 1; seed <= 20; seed++) {
            sr_sa_cfg cfg;
            real x[MAX_DIM + 1] = {0.0}, value = 0.0;
            int used = 0, best = 0;
            sr_sa_cfg_init(&cfg, 0.1);
            cfg.max_iters = number;
            if (k >= 8) cfg.max_evals = first + 30 * number;    /* both limits are the same */
            cfg.temp_end = 1e6;
            cfg.seed = (uint64_t)seed;
            move_centre(seed, 0.3);
            calls = 0;
            CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, dims, quadratic, x, &value, &used, NULL) == 0);
            CLEED_TEST_ASSERT(used == first + 30 * number);
            for (int i = 1; i < used; i++) {
                if (i > first && best < i - 1) {
                    const int changes_best = number_of_changes(points[i], points[best]);
                    const int changes_last = number_of_changes(points[i], points[i - 1]);
                    if ((i - first) % number == 0) {
                        CLEED_TEST_ASSERT(changes_last > 1 || changes_best == 1);
                        from_best += changes_best == 1;
                    } else {
                        CLEED_TEST_ASSERT(changes_best > 1 || changes_last == 1);
                        from_last += changes_last == 1;
                    }
                }
                if (values[i] < values[best]) best = i;
            }
        }
        CLEED_TEST_ASSERT(from_best > 100 && (number == 1 || from_last > 100));
    }
    return 0;
}

static int test_limits_and_missing_values(void)
{
    result r;
    int found = 0;
    for (int seed = 1; seed <= 100; seed++) {
        CLEED_TEST_ASSERT(anneal(limited, 2, 200, 0.1, (uint64_t)seed, &r) == 0);
        CLEED_TEST_ASSERT(r.best[1] <= 0.1);
        found += r.value < 0.1 + 2.0 * 0.04 + 0.01;
    }
    fprintf(stderr, "limited: %d of 100\n", found);
    CLEED_TEST_ASSERT(found >= 90);

    found = 0;
    for (int seed = 1; seed <= 100; seed++) {
        centre[1] = 0.3;
        centre[2] = -0.1;
        CLEED_TEST_ASSERT(anneal(partly_undefined, 2, 200, 0.1, (uint64_t)seed, &r) == 0);
        found += r.value < 0.11;
    }
    fprintf(stderr, "partly undefined: %d of 100\n", found);
    CLEED_TEST_ASSERT(found >= 80);

    /* a missing value is a very bad one, so it is only accepted if the present point has no value either */
    static real first[200][3];
    for (int seed = 1; seed <= 20; seed++) {
        CLEED_TEST_ASSERT(anneal(partly_undefined, 2, 200, 0.1, (uint64_t)seed, &r) == 0);
        for (int i = 0; i < 200; i++) memcpy(first[i], points[i], sizeof(first[i]));
        CLEED_TEST_ASSERT(anneal(partly_infinite, 2, 200, 0.1, (uint64_t)seed, &r) == 0);
        for (int i = 0; i < 200; i++) {
            CLEED_TEST_ASSERT(same(first[i][1], points[i][1]) && same(first[i][2], points[i][2]));
        }
    }

    CLEED_TEST_ASSERT(anneal(undefined, 2, 200, 0.1, 1, &r) == 0);
    CLEED_TEST_ASSERT(isinf(r.value) && r.value > 0.0);
    CLEED_TEST_ASSERT(r.best[1] == 0.0 && r.best[2] == 0.0);
    CLEED_TEST_ASSERT(r.temp == 0.0);
    return 0;
}

/* The start point is an input. */
static int test_start(void)
{
    sr_sa_cfg cfg;
    sr_sa_cfg_init(&cfg, 0.1);
    cfg.max_evals = 1;
    real x[3] = {0.0, 0.25, -3.0}, value = 0.0;
    dims = 2;
    calls = 0;
    centre[1] = 0.0;
    centre[2] = 0.0;
    CLEED_TEST_ASSERT(sr_sa_optimize(&cfg, 2, quadratic, x, &value, NULL, NULL) == 0);
    CLEED_TEST_ASSERT(calls == 1 && same(points[0][1], 0.25) && same(points[0][2], -3.0));
    CLEED_TEST_ASSERT(same(x[1], 0.25) && same(x[2], -3.0) && same(value, values[0]));
    return 0;
}

static int test_wrong_input(void)
{
    real x[2] = {0.0, 0.0}, value = 0.0;
    calls = 0;
    CLEED_TEST_ASSERT(sr_sa_optimize(NULL, 0, quadratic, x, &value, NULL, NULL) != 0);
    CLEED_TEST_ASSERT(sr_sa_optimize(NULL, 1, NULL, x, &value, NULL, NULL) != 0);
    CLEED_TEST_ASSERT(sr_sa_optimize(NULL, 1, quadratic, NULL, &value, NULL, NULL) != 0);
    CLEED_TEST_ASSERT(sr_sa_optimize(NULL, 1, quadratic, x, NULL, NULL, NULL) != 0);
    CLEED_TEST_ASSERT(calls == 0);
    sr_sa_cfg_init(NULL, 0.1);

    sr_sa_cfg cfg;
    sr_sa_cfg_init(&cfg, 0.0);
    CLEED_TEST_ASSERT(cfg.step == 1.0);
    return 0;
}

int main(void)
{
    if (test_number_of_evaluations() != 0) return 1;
    if (test_start() != 0) return 1;
    if (test_first_steps() != 0) return 1;
    if (test_length_of_steps() != 0) return 1;
    if (test_steps_in_a_direction() != 0) return 1;
    if (test_start_on_a_plateau() != 0) return 1;
    if (test_first_temperature() != 0) return 1;
    if (test_no_cooling_before_the_first_steps() != 0) return 1;
    if (test_enormous_values() != 0) return 1;
    if (test_cooling() != 0) return 1;
    if (test_rule_of_metropolis() != 0) return 1;
    if (test_return_to_the_best_point() != 0) return 1;
    if (test_same_number_at_each_temperature() != 0) return 1;
    if (test_same_seed_same_search() != 0) return 1;
    if (test_limits_and_missing_values() != 0) return 1;
    if (test_success_with_many_seeds() != 0) return 1;
    if (test_better_than_simplex() != 0) return 1;
    return test_wrong_input();
}
