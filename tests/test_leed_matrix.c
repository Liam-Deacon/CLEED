/*
 * Product and inverse of complex matrices of all sizes at which the program
 * takes another way: single rows, blocks of rows, and the BLAS library.
 * The expected product comes from the definition; the inverse is correct if its
 * product with the matrix is the unit matrix.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "mat.h"
#ifdef USE_BLAS
#include "matblas.h"
#endif

static double next(void)              /* the same numbers on each computer */
{
    static unsigned int state = 1;
    state = state * 1103515245u + 12345u;
    return ((state >> 16) & 0x7fff) / 20859.3 - 0.785;    /* products are not exact */
}

static mat matrix(int rows, int cols)
{
    mat m = matalloc(NULL, rows, cols, NUM_COMPLEX);
    size_t i;
    for (i = 1; i <= (size_t)rows * cols; i++) {
        m->rel[i] = next();
        m->iel[i] = next();
    }
    return m;
}

/* largest difference between the product a * b and c, or the unit matrix if c is
 * NULL */
static double difference(mat a, mat b, mat c)
{
    double max = 0.;
    int i, j, k;
    for (i = 0; i < a->rows; i++)
        for (j = 0; j < b->cols; j++) {
            double re = 0., im = 0.;
            for (k = 0; k < a->cols; k++) {
                size_t p = 1 + (size_t)i * a->cols + k, q = 1 + (size_t)k * b->cols + j;
                re += a->rel[p] * b->rel[q] - a->iel[p] * b->iel[q];
                im += a->rel[p] * b->iel[q] + a->iel[p] * b->rel[q];
            }
            re -= c ? c->rel[1 + (size_t)i * b->cols + j] : (i == j);
            im -= c ? c->iel[1 + (size_t)i * b->cols + j] : 0.;
            re = hypot(re, im);
            if (!(re < 1.e300)) return 1.e300;      /* infinite, or not a number */
            if (re > max) max = re;
        }
    return max;
}

static double same(mat a, mat b)
{
    size_t i;
    for (i = 1; i <= (size_t)a->rows * a->cols; i++)
        if (a->rel[i] != b->rel[i] || a->iel[i] != b->iel[i]) return 1.;
    return 0.;
}

static int check(const char *what, int rows, int len, int cols, double value, double limit)
{
    if (value <= limit) return 0;
    fprintf(stderr, "%s %d x %d x %d: difference %g\n", what, rows, len, cols, value);
    return 1;
}

int main(void)
{
    static const int size[] = {1, 2, 3, 4, 5, 31, 47, 48, 49, 50, 95, 96, 97, 130, 200};
    static const int shape[][3] = {{1, 60, 60}, {60, 1, 60}, {60, 60, 1}, {47, 48, 49},
                                   {49, 97, 50}, {130, 49, 48}, {5, 50, 3}};
    int failed = 0, i, k;

#ifdef USE_BLAS
    mat_blas_one_thread();            /* as in the programs */
#endif
    for (i = 0; i < (int)(sizeof(shape) / sizeof(shape[0])); i++) {
        const int *s = shape[i];
        mat a = matrix(s[0], s[1]), b = matrix(s[1], s[2]), c = matmul(NULL, a, b);
        failed += check("product", s[0], s[1], s[2], difference(a, b, c), 1.e-12);
        matfree(a); matfree(b); matfree(c);
    }
    for (i = 0; i < (int)(sizeof(size) / sizeof(size[0])); i++) {
        int n = size[i];
        mat a = matrix(n, n), b = matrix(n, n), c, inverse;
        /* no usable pivot on the diagonal: rows have to be interchanged */
        if (n > 1) for (k = 0; k < n; k++) a->rel[1 + k*(n + 1)] = a->iel[1 + k*(n + 1)] = 0.;
        c = matmul(NULL, a, b);
        inverse = matinv(NULL, a);
        failed += check("product", n, n, n, difference(a, b, c), 1.e-12);
        failed += check("inverse", n, n, n, difference(a, inverse, NULL), 1.e-9);
        /* the result may replace one of the matrices */
        a = matmul(a, a, b);
        failed += check("product in place", n, n, n, same(a, c), 0.);
        matfree(a); matfree(b); matfree(c); matfree(inverse);
    }
    {
        /* The size of the elements grows by 2 with each step if the columns are
         * interchanged instead of the rows. */
        int n = 64;
        mat a = matalloc(NULL, n, n, NUM_COMPLEX), inverse;
        for (i = 0; i < n; i++)
            for (k = 0; k < n; k++)
                a->rel[1 + i*n + k] = (i == k || i == n - 1) ? 1. : (k > i) ? -0.99 : 0.;
        inverse = matinv(NULL, a);
        failed += check("growing elements", n, n, n, difference(a, inverse, NULL), 1.e-12);
        matfree(inverse);
        /* the same for the largest element of a column as pivot, without the size of
         * the row */
        for (i = 0; i < n; i++)
            for (k = 0; k < n; k++)
                a->rel[1 + i*n + k] = (k == n - 1) ? (i ? 1. : 2.) : (i == k) ? 1. : (k < i) ? -0.99 : 0.;
        inverse = matinv(NULL, a);
        failed += check("growing elements, pivot", n, n, n, difference(a, inverse, NULL), 1.e-12);
        inverse->iel[1] = NAN;
        if (difference(a, inverse, NULL) <= 1.)
            failed += check("this test: not a number", n, n, n, 1., 0.);
        matfree(a); matfree(inverse);
    }
    return failed ? 1 : 0;
}
