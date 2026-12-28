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

/* Row k of the matrix multiplied by f(k): column k of the inverse is divided by f(k).
 * For powers of 2, there are no rounding errors: all digits must be the same. */
static int inverse_of_rows_with_different_size(void)
{
    const int n = 70;
    mat a = matrix(n, n), scaled = matcop(NULL, a), inverse = matinv(NULL, a), other;
    int failed = 0, i, k;
    for (i = 0; i < n; i++)
        for (k = 0; k < n; k++) {
            scaled->rel[1 + i*n + k] = ldexp(a->rel[1 + i*n + k], (i * 37) % 401 - 200);
            scaled->iel[1 + i*n + k] = ldexp(a->iel[1 + i*n + k], (i * 37) % 401 - 200);
        }
    other = matinv(NULL, scaled);
    for (i = 0; i < n; i++)
        for (k = 0; k < n; k++) {
            other->rel[1 + i*n + k] = ldexp(other->rel[1 + i*n + k], (k * 37) % 401 - 200);
            other->iel[1 + i*n + k] = ldexp(other->iel[1 + i*n + k], (k * 37) % 401 - 200);
        }
    failed += check("inverse, size of the rows", n, n, n, same(inverse, other), 0.);
    failed += check("inverse, size of the rows", n, n, n, difference(a, other, NULL), 1.e-9);
    matfree(a); matfree(scaled); matfree(inverse); matfree(other);
    return failed;
}

/* Diagonal 1 + i/2, below -1.2, last column 1.5. If |re| + |im| selects the pivots instead
 * of the modulus, nothing is exchanged and rounding errors grow by 2^n (LAPACK: 2000).
 * For any choice of pivots, there are other matrices for which this happens. */
static int inverse_with_modulus(void)
{
    const int n = 64;
    mat a = matalloc(NULL, n, n, NUM_COMPLEX), inverse;
    int failed, i, k;
    for (i = 0; i < n; i++)
        for (k = 0; k < n; k++) {
            a->rel[1 + i*n + k] = (k == n - 1) ? 1.5 : (i == k) ? 1. : (i > k) ? -1.2 : 0.;
            a->iel[1 + i*n + k] = (i == k && k != n - 1) ? 0.5 : 0.;
        }
    inverse = matinv(NULL, a);
    failed = check("pivots", n, n, n, difference(a, inverse, NULL), 1.e-12);
    matfree(a); matfree(inverse);
    return failed;
}

static int inverse_of_special_matrices(void)
{
    static const double tiny[] = {1., 1.e-17, 1.e-200};
    real a_r[9], a_i[9], x_r[9], x_i[9];
    int failed = 0, i, k;
    mat a, inverse;

    /* small numbers are not 0: diag(1, t, 2 t) and an element of the size 1 */
    for (k = 0; k < 3; k++) {
        const double t = tiny[k];
        for (i = 0; i < 9; i++) a_r[i] = a_i[i] = 0.;
        a_r[0] = 1.; a_r[2] = 1.; a_r[4] = t; a_i[8] = 2. * t;
        if (mat_inverse(x_r, x_i, a_r, a_i, 3) != 1) failed += check("small pivot", 3, 3, 3, 1., 0.);
        failed += check("small pivot", 3, 3, 3,
                        fabs(x_r[0] - 1.) + fabs(x_r[4]*t - 1.) + fabs(x_i[8]*t + 0.5) + fabs(x_i[2]*t - 0.5)
                        + fabs(x_r[8]*t) + fabs(x_r[1]) + fabs(x_r[3]), 1.e-14);
    }

    /* a pivot far smaller than the rounding error of 1 is still right */
    a_r[0] = 1.; a_r[1] = 1.e-20; a_r[2] = 1.; a_r[3] = 3.e-20;
    for (i = 0; i < 4; i++) a_i[i] = 0.;
    if (mat_inverse(x_r, x_i, a_r, a_i, 2) != 1) failed += check("tiny column", 2, 2, 2, 1., 0.);
    failed += check("tiny column", 2, 2, 2,
                    fabs(x_r[0] - 1.5) + fabs(x_r[1] + 0.5) + fabs(x_r[2]*1.e-20 + 0.5) + fabs(x_r[3]*1.e-20 - 0.5), 1.e-14);

    /* 1 / 1e-310 is not possible */
    a_r[0] = 1.e-310; a_r[1] = a_r[2] = 0.; a_r[3] = 1.;
    for (i = 0; i < 4; i++) a_i[i] = 0.;
    if (mat_inverse(x_r, x_i, a_r, a_i, 2) != 0) failed += check("denormal row", 2, 2, 2, 1., 0.);

    /* singular matrices: a row of 0, a column of 0, two equal rows */
    for (k = 0; k < 3; k++) {
        for (i = 0; i < 9; i++) {
            a_r[i] = (k == 0 && i / 3 == 1) || (k == 1 && i % 3 == 2) ? 0. : 1 + (i * i) % 7;
            a_i[i] = 0.;
        }
        if (k == 2) for (i = 0; i < 3; i++) a_r[6 + i] = a_r[i] = 1 << i;
        if (mat_inverse(x_r, x_i, a_r, a_i, 3) != 0) failed += check("singular", 3, 3, k, 1., 0.);
    }

    if (mat_inverse(x_r, x_i, a_r, a_i, 0) != 1) failed += check("nothing to do", 0, 0, 0, 1., 0.);

    /* not a number in the matrix must not become a number in the inverse */
    for (i = 0; i < 9; i++) { a_r[i] = (i % 4 == 0) ? 2. : 0.5; a_i[i] = 0.; }
    a_r[4] = NAN;
    if (mat_inverse(x_r, x_i, a_r, a_i, 3) != 0) {
        for (i = 0, k = 0; i < 9; i++) if (isnan(x_r[i])) k++;
        failed += check("not a number", 3, 3, 3, k == 0, 0.);
    }

    /* real matrices */
    a = matalloc(NULL, 60, 60, NUM_REAL);
    for (i = 1; i <= 3600; i++) a->rel[i] = next();
    inverse = matinv(NULL, a);
    if (inverse->num_type != NUM_REAL) failed += check("real matrix", 60, 60, 60, 1., 0.);
    for (i = 0; i < 60; i++)
        for (k = 0; k < 60; k++) {
            double sum = (i == k) ? -1. : 0.;
            int l;
            for (l = 0; l < 60; l++) sum += a->rel[1 + i*60 + l] * inverse->rel[1 + l*60 + k];
            if (!(fabs(sum) < 1.e-10)) failed += check("real matrix", i, k, 60, fabs(sum), 1.e-10);
        }
    matfree(a); matfree(inverse);
    return failed;
}

/* Elements for a result, with one more behind the end which must not change */
static mat result_with_guard(int rows, int cols, int num_type)
{
    const size_t n = (size_t)rows * cols + 1;
    mat m = matalloc(NULL, rows, cols, num_type);
    m->rel = (real *)realloc(m->rel, (n + 1) * sizeof(real));
    m->rel[n] = 4711.;
    if (num_type == NUM_COMPLEX) {
        m->iel = (real *)realloc(m->iel, (n + 1) * sizeof(real));
        m->iel[n] = 4711.;
    }
    return m;
}

/* Rows and columns of real, complex and diagonal matrices */
static int rows_and_columns(void)
{
    const int kinds[][3] = {{3, 5, 0}, {4, 4, 0}, {1, 4, 0}, {4, 1, 0}, {1, 1, 0}, {4, 4, MAT_DIAG}};
    int failed = 0;
    for (int kind = 0; kind < 6; kind++)
        for (int complex = 0; complex < 2; complex++) {
            const int rows = kinds[kind][0], cols = kinds[kind][1], diagonal = kinds[kind][2] != 0;
            const int type = complex ? NUM_COMPLEX : NUM_REAL;
            const int n = diagonal ? cols : rows * cols;
            mat m = matalloc(NULL, rows, cols, kinds[kind][2] | type);
            for (int i = 1; i <= n; i++) {
                m->rel[i] = next();
                if (complex) m->iel[i] = next();
            }
            for (int is_row = 0; is_row < 2; is_row++) {
                const int number = is_row ? rows : cols, length = is_row ? cols : rows;
                mat r = is_row ? result_with_guard(1, cols, type) : result_with_guard(rows, 1, type);
                double wrong = 0.;
                for (int k = 1; k <= number; k++) {
                    r = is_row ? matrow(r, m, k) : matcol(r, m, k);
                    for (int i = 1; i <= length; i++) {
                        const int at = diagonal ? i : is_row ? (k - 1)*cols + i : (i - 1)*cols + k;
                        const int zero = diagonal && i != k;
                        wrong += fabs(r->rel[i] - (zero ? 0. : m->rel[at]));
                        if (complex) wrong += fabs(r->iel[i] - (zero ? 0. : m->iel[at]));
                    }
                    wrong += (r->rel[length + 1] != 4711.) + (complex && r->iel[length + 1] != 4711.);
                }
                failed += check(is_row ? "row" : "column", rows, cols, complex + 2*diagonal, wrong, 0.);
                matfree(r);
            }
            matfree(m);
        }
    return failed;
}

/* Product with a number: real or complex, in place or not */
static int product_with_number(void)
{
    int failed = 0;
    for (int variant = 0; variant < 24; variant++) {
        const int complex = variant & 1, diagonal = variant & 2, in_place = variant & 4;
        const int small = variant >= 16;      /* a small imaginary part must not be left out */
        const double re = small ? 0. : -1.5, im = small ? 1.e-20 : (variant & 8) ? 0.75 : 0.;
        const int n = diagonal ? 4 : 12;
        mat m = matalloc(NULL, diagonal ? 4 : 3, 4, (diagonal ? MAT_DIAG : 0) | (complex ? NUM_COMPLEX : NUM_REAL));
        mat copy, r;
        double wrong = 0.;
        for (int i = 1; i <= n; i++) {
            m->rel[i] = next();
            if (complex) m->iel[i] = next();
        }
        copy = matcop(NULL, m);
        r = matscal(in_place ? m : NULL, m, re, im);
        for (int i = 1; i <= n; i++) {
            const double x = copy->rel[i], y = complex ? copy->iel[i] : 0.;
            wrong += fabs(r->rel[i] - (x * re - y * im));
            if (complex || im != 0.) wrong += fabs(r->iel[i] - (x * im + y * re));
        }
        wrong += (r->num_type != ((complex || im != 0.) ? NUM_COMPLEX : NUM_REAL));
        failed += check("product with a number", variant, n, 4, wrong, small ? 1.e-33 : 1.e-13);
        if (!in_place) matfree(r);
        matfree(m);
        matfree(copy);
    }
    return failed;
}

/* the sum of all differences, for 2 rows with 3 columns and for 3 rows with 2 columns */
static int difference_of_matrices(void)
{
    int failed = 0, rows, i;

    for (rows = 2; rows <= 3; rows++) {
        mat a = matalloc(NULL, rows, 5 - rows, NUM_COMPLEX), b = matalloc(NULL, rows, 5 - rows, NUM_COMPLEX);
        for (i = 1; i <= 6; i++) { a->rel[i] = i; b->rel[i] = 2. * i; b->iel[i] = -1.; }
        failed += check("difference", rows, 5 - rows, 0, fabs(matdiff(a, b) - 27.), 1.e-12);
        matfree(a); matfree(b);
    }
    return failed;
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
    failed += inverse_of_rows_with_different_size();
    failed += inverse_of_special_matrices();
    failed += inverse_with_modulus();
    failed += rows_and_columns();
    failed += product_with_number();
    failed += difference_of_matrices();
    return failed ? 1 : 0;
}
