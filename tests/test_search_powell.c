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

/* R factors look like this: they have a limited number of digits, so they are constant near to the minimum. */
static int calls;
static real rounded(const real *x)
{
    const real dx = x[1] - 0.013, dy = x[2] + 0.021, dz = x[3];
    calls++;
    return floor((0.2 + 9. * dx * dx + 7. * dy * dy + 4. * dz * dz + 3. * dx * dy) * 1e4 + 0.5) / 1e4;
}

/* Start at (0,0,0) with steps of 0.1, like the program with the option -d 0.1. */
static int powell_of_rounded(int limit, real *best, real *p, int *iter)
{
    real **xi = cleed_test_alloc_matrix_1based(3, 3);
    CLEED_TEST_ASSERT(xi != NULL);
    for (int i = 1; i <= 3; i++) {
        p[i] = 0.0;
        for (int j = 1; j <= 3; j++) xi[i][j] = (i == j) ? 0.1 : 0.0;
    }
    calls = 0;
    sr_eval_limit = limit;
    const int rc = sr_powell(p, xi, 3, R_TOLERANCE, iter, best, rounded);
    sr_eval_limit = 0;
    cleed_test_free_matrix_1based(xi);
    return rc;
}

static int test_number_of_evaluations(void)
{
    real p[4], best;
    int iter = 0;

    CLEED_TEST_ASSERT(powell_of_rounded(0, &best, p, &iter) == 0);
    CLEED_TEST_ASSERT_NEAR(best, 0.2, 3e-4);
    CLEED_TEST_ASSERT_NEAR(p[1], 0.013, 0.01);
    CLEED_TEST_ASSERT_NEAR(p[2], -0.021, 0.01);
    CLEED_TEST_ASSERT_NEAR(p[3], 0.0, 0.01);
    const int needed = calls;
    fprintf(stderr, "%d evaluations in %d iterations\n", needed, iter);
    CLEED_TEST_ASSERT(needed < 40 * iter);

    /* the limit is exact, and the result is the best of all evaluations */
    real earlier = 1e9;
    for (int limit = 1; limit < needed; limit++) {
        CLEED_TEST_ASSERT(powell_of_rounded(limit, &best, p, &iter) == 0);
        CLEED_TEST_ASSERT(calls == limit);
        CLEED_TEST_ASSERT(best <= earlier);
        CLEED_TEST_ASSERT(rounded(p) == best);
        earlier = best;
    }
    return 0;
}

int main(void)
{
    if (run_powell_regression() != 0) return 1;
    return test_number_of_evaluations();
}
