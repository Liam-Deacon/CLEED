#include "search.h"

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>

#include "test_support.h"

static real quadratic_2d(const real *x)
{
    const real dx = x[1] - 1.0;
    const real dy = x[2] + 2.0;
    return (dx * dx) + (dy * dy);
}

static int run_powell_regression(void)
{
    const int ndim = 2;

    real *p = cleed_test_alloc_vector_1based(ndim);
    real **xi = cleed_test_alloc_matrix_1based(ndim, ndim);
    if (!p || !xi) {
        fprintf(stderr, "allocation failed\n");
        cleed_test_free_vector_1based(p);
        cleed_test_free_matrix_1based(xi);
        return 1;
    }

    p[1] = 0.0;
    p[2] = 0.0;

    for (int i = 1; i <= ndim; i++) {
        for (int j = 1; j <= ndim; j++) {
            xi[i][j] = (i == j) ? 1.0 : 0.0;
        }
    }

    int iter = 0;
    real fret = 0.0;
    const int rc = sr_powell(p, xi, ndim, 1e-6, &iter, &fret, quadratic_2d);
    if (rc != 0) {
        fprintf(stderr, "sr_powell failed: %d\n", rc);
        cleed_test_free_vector_1based(p);
        cleed_test_free_matrix_1based(xi);
        return 1;
    }

    CLEED_TEST_ASSERT_NEAR(p[1], 1.0, 1e-3);
    CLEED_TEST_ASSERT_NEAR(p[2], -2.0, 1e-3);
    CLEED_TEST_ASSERT_NEAR(fret, 0.0, 1e-6);
    CLEED_TEST_ASSERT(iter > 0);
    CLEED_TEST_ASSERT(iter <= 100);

    cleed_test_free_vector_1based(p);
    cleed_test_free_matrix_1based(xi);

    return 0;
}

/* The search must give the best of all points which were calculated. */
static int calls, dims;
static real centre[4], best_f, best_p[4];

static real record(const real *x, real f)
{
    calls++;
    if (f < best_f) {
        best_f = f;
        for (int i = 1; i <= dims; i++) best_p[i] = x[i];
    }
    return f;
}

/* R factors look like this: they have a limited number of digits, so they are constant near to the minimum. */
static real rounded(const real *x)
{
    const real dx = x[1] - centre[1], dy = x[2] - centre[2], dz = x[3] - centre[3];
    return record(x, floor((0.2 + 9. * dx * dx + 7. * dy * dy + 4. * dz * dz + 3. * dx * dy) * 1e4 + 0.5) / 1e4);
}

/* Several minima along each parameter. */
static real waves(const real *x)
{
    real f = 0.5;
    for (int i = 1; i <= dims; i++) {
        const real d = x[i] - centre[i];
        f += 3. * d * d - 0.05 * cos(40. * d);
    }
    return record(x, f);
}

/* A narrow valley between the directions of the parameters. */
static real valley(const real *x)
{
    const real a = x[1] - x[2], b = x[1] + x[2] - 0.8;
    return record(x, 0.1 + 40. * a * a + 0.5 * b * b);
}

static real valley_3(const real *x)
{
    const real a = x[2] - x[3], b = x[2] + x[3] - 0.8, c = x[1] - 0.05;
    return record(x, 0.1 + 40. * a * a + 0.5 * b * b + 2. * c * c);
}

/* The second parameter has no effect. */
static real one_parameter(const real *x)
{
    const real d = x[1] - 0.04;
    return record(x, 0.1 + 5. * d * d);
}

/* No value at the start and to the right of 0.05. */
static real undefined(const real *x)
{
    const real d = x[1] + 0.13;
    return record(x, (x[1] == 0.0 || x[1] > 0.05) ? NAN : 0.1 + 5. * d * d);
}

/* Lower and lower values without an end. */
static real falling(const real *x)
{
    return record(x, 1. / (1. + fabs(x[1])) - (x[1] > 0. ? 0.1 : 0.));
}

static real no_value(const real *x)
{
    return record(x, NAN);
}

/* Start at 0 with steps of 0.1, like the program with the option -d 0.1. */
static int powell(real (*f)(const real *), int n, int limit, real *result, int *iter)
{
    real p[4] = {0.0, 0.0, 0.0, 0.0};
    real **xi = cleed_test_alloc_matrix_1based(n, n);
    CLEED_TEST_ASSERT(xi != NULL);
    for (int i = 1; i <= n; i++)
        for (int j = 1; j <= n; j++) xi[i][j] = (i == j) ? 0.1 : 0.0;

    calls = 0;
    dims = n;
    best_f = HUGE_VAL;
    for (int i = 0; i < 4; i++) best_p[i] = 0.0;
    sr_eval_limit = limit;
    const int rc = sr_powell(p, xi, n, R_TOLERANCE, iter, result, f);
    sr_eval_limit = 0;
    cleed_test_free_matrix_1based(xi);

    if (rc < 0) return rc;
    CLEED_TEST_ASSERT(*result == best_f);
    for (int i = 1; i <= n; i++) CLEED_TEST_ASSERT_NEAR(p[i], best_p[i], 1e-12);
    return rc;
}

static void set_centre(real x, real y, real z)
{
    centre[1] = x;
    centre[2] = y;
    centre[3] = z;
}

static int test_limit_of_evaluations(void)
{
    real result;
    int iter = 0;
    real (*const functions[])(const real *) = {rounded, waves, valley};

    for (int k = 0; k < 3; k++) {
        const int n = (k == 2) ? 2 : 3;
        set_centre(0.013, -0.021, 0.13);
        CLEED_TEST_ASSERT(powell(functions[k], n, 0, &result, &iter) == 0);
        const int needed = calls;
        CLEED_TEST_ASSERT(needed > 10 && needed < 120);

        /* the limit is exact, and the result is the best of all evaluations */
        for (int limit = 1; limit < needed; limit++) {
            CLEED_TEST_ASSERT(powell(functions[k], n, limit, &result, &iter) == SR_POWELL_MAX_EVALS);
            CLEED_TEST_ASSERT(calls == limit);
        }
        CLEED_TEST_ASSERT(powell(functions[k], n, needed + 1, &result, &iter) == 0);
        CLEED_TEST_ASSERT(calls == needed);
    }
    return 0;
}

/* The start can be anywhere near to the minimum, also closer than one step. */
static int test_distance_of_the_start(void)
{
    real result;
    int iter = 0, sum = 0, runs = 0;

    for (int i = -30; i <= 30; i++) {
        set_centre(0.01 * i, 0.004 * i - 0.05, 0.03 - 0.007 * i);
        CLEED_TEST_ASSERT(powell(rounded, 3, 0, &result, &iter) == 0);
        CLEED_TEST_ASSERT(result < 0.2002);
        for (int j = 1; j <= 3; j++) CLEED_TEST_ASSERT_NEAR(best_p[j], centre[j], 0.01);
        sum += calls;
        runs++;
    }
    fprintf(stderr, "%.1f evaluations for each search\n", (double)sum / runs);
    CLEED_TEST_ASSERT(sum < 45 * runs);
    return 0;
}

/* The way of one iteration becomes a new direction, otherwise this would need many iterations. */
static int test_new_direction(void)
{
    real result;
    int iter = 0;

    CLEED_TEST_ASSERT(powell(valley, 2, 0, &result, &iter) == 0);
    fprintf(stderr, "valley: %.6f after %d iterations, %d evaluations\n", (double)result, iter, calls);
    CLEED_TEST_ASSERT(result < 0.1002);
    CLEED_TEST_ASSERT_NEAR(best_p[1], 0.4, 0.02);
    CLEED_TEST_ASSERT_NEAR(best_p[2], 0.4, 0.02);
    CLEED_TEST_ASSERT(iter <= 4);

    /* the valley is between the second and the third parameter, so these directions must be replaced */
    CLEED_TEST_ASSERT(powell(valley_3, 3, 0, &result, &iter) == 0);
    fprintf(stderr, "valley: %.6f after %d iterations, %d evaluations\n", (double)result, iter, calls);
    CLEED_TEST_ASSERT(result < 0.1002);
    CLEED_TEST_ASSERT_NEAR(best_p[1], 0.05, 0.01);
    CLEED_TEST_ASSERT_NEAR(best_p[2], 0.4, 0.02);
    CLEED_TEST_ASSERT_NEAR(best_p[3], 0.4, 0.02);
    CLEED_TEST_ASSERT(iter <= 4);
    return 0;
}

static int test_limit_of_iterations(void)
{
    real result;
    int iter = 0;

    sr_powell_iter_limit = 1;
    const int rc = powell(valley, 2, 0, &result, &iter);
    sr_powell_iter_limit = 0;
    CLEED_TEST_ASSERT(rc == SR_POWELL_MAX_ITERS);
    CLEED_TEST_ASSERT(iter == 1);
    return 0;
}

static int test_unusual_functions(void)
{
    real result;
    int iter = 0;

    CLEED_TEST_ASSERT(powell(one_parameter, 2, 0, &result, &iter) == 0);
    CLEED_TEST_ASSERT_NEAR(best_p[1], 0.04, 0.005);
    CLEED_TEST_ASSERT(calls < 20);

    CLEED_TEST_ASSERT(powell(undefined, 1, 0, &result, &iter) == 0);
    CLEED_TEST_ASSERT_NEAR(result, 0.1, 1e-3);
    CLEED_TEST_ASSERT_NEAR(best_p[1], -0.13, 0.01);

    CLEED_TEST_ASSERT(powell(no_value, 2, 0, &result, &iter) < 0);
    CLEED_TEST_ASSERT(calls < 10);

    /* no minimum: an error, but not if the search was stopped by the limit */
    CLEED_TEST_ASSERT(powell(falling, 1, 0, &result, &iter) < 0);
    const int needed = calls;
    for (int limit = needed - 3; limit <= needed; limit++) {
        CLEED_TEST_ASSERT(powell(falling, 1, limit, &result, &iter) == SR_POWELL_MAX_EVALS);
    }
    return 0;
}

int main(void)
{
    if (run_powell_regression() != 0) return 1;
    if (test_limit_of_evaluations() != 0) return 1;
    if (test_distance_of_the_start() != 0) return 1;
    if (test_new_direction() != 0) return 1;
    if (test_limit_of_iterations() != 0) return 1;
    return test_unusual_functions();
}
