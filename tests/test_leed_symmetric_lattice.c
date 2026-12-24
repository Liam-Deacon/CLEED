/*
 * leed_make_lattice_symmetric: lattice vectors and directions of mirror planes which are
 * rounded to three or four digits must fit exactly to each other afterwards.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"

#include "test_support.h"

static const double pi = 3.14159265358979323846;

/* largest |R A - A M| for integer M */
static double misfit(const real *A, const double *R)
{
    const double det = A[1] * A[4] - A[2] * A[3];
    double B[5], M[5], largest = 0.0;
    int i;

    B[1] = R[1] * A[1] + R[2] * A[3]; B[2] = R[1] * A[2] + R[2] * A[4];
    B[3] = R[3] * A[1] + R[4] * A[3]; B[4] = R[3] * A[2] + R[4] * A[4];
    M[1] = (A[4] * B[1] - A[2] * B[3]) / det; M[2] = (A[4] * B[2] - A[2] * B[4]) / det;
    M[3] = (A[1] * B[3] - A[3] * B[1]) / det; M[4] = (A[1] * B[4] - A[3] * B[2]) / det;
    for (i = 1; i <= 4; i++) largest = fmax(largest, fabs(M[i] - floor(M[i] + 0.5)));
    return largest;
}

static double rounded(double x, double unit) { return unit * floor(x / unit + 0.5); }

typedef struct { const char *name; double a1[2], a2[2]; int n_mir; double first, step; int n_rot; } lattice_t;

static const lattice_t lattices[] = {
    {"square, 4 planes", {3.0, 0.0}, {0.0, 3.0}, 4, 0.0, 45.0, 4},
    {"square, 1 plane", {3.0, 0.0}, {0.0, 3.0}, 1, 45.0, 0.0, 2},
    {"rectangular", {3.0, 0.0}, {0.0, 4.3}, 2, 0.0, 90.0, 2},
    {"centred", {1.5, 2.15}, {-1.5, 2.15}, 2, 0.0, 90.0, 2},
    {"hexagonal, 6 planes", {3.0, 0.0}, {-1.5, 2.598076211353316}, 6, 0.0, 30.0, 6},
    {"hexagonal, 3 planes", {3.0, 0.0}, {-1.5, 2.598076211353316}, 3, 30.0, 60.0, 3},
    {"hexagonal, 1 plane", {3.0, 0.0}, {-1.5, 2.598076211353316}, 1, 150.0, 0.0, 3},
};

static const int bases[][4] = {{1, 0, 0, 1}, {1, 0, 1, 1}, {2, 1, 1, 1}, {0, -1, 1, 0}, {1, 3, 0, 1}};

static int check_lattice(const lattice_t *lattice, double turn, const int *basis, double unit, int mirrors)
{
    leed_cryst_t crystal;
    double exact[5], R[5], old[5];
    real alpha[13], planes[27];
    const double c = cos(turn), s = sin(turn);
    int i, k;

    memset(&crystal, 0, sizeof(crystal));
    for (k = 0; k < 2; k++) {
        const double x = basis[2 * k] * lattice->a1[0] + basis[2 * k + 1] * lattice->a2[0];
        const double y = basis[2 * k] * lattice->a1[1] + basis[2 * k + 1] * lattice->a2[1];
        exact[1 + k] = c * x - s * y;
        exact[3 + k] = s * x + c * y;
    }
    for (i = 1; i <= 4; i++) old[i] = crystal.a[i] = rounded(exact[i], unit);
    crystal.alpha = alpha;
    crystal.m_plane = planes;
    crystal.n_rot = mirrors ? 1 : lattice->n_rot;
    crystal.n_mir = mirrors ? lattice->n_mir : 0;
    for (i = 0; i < crystal.n_mir; i++) {
        const double angle = turn + (lattice->first + i * lattice->step) * pi / 180.0;
        /* a direction with few digits, e.g. "sm: 1.732 1." */
        const double sign = (i % 2) ? -1.0 : 1.0;
        alpha[i] = atan2(rounded(sign * 2.0 * sin(angle), unit), rounded(sign * 2.0 * cos(angle), unit));
    }

    leed_make_lattice_symmetric(&crystal);

    for (i = 1; i <= 4; i++) CLEED_TEST_ASSERT_NEAR(old[i], crystal.a[i], 10.0 * unit);
    for (i = 0; i < crystal.n_mir; i++) {
        const double angle = turn + (lattice->first + i * lattice->step) * pi / 180.0;
        CLEED_TEST_ASSERT_NEAR(0.0, sin(alpha[i] - angle), 2.0 * unit);
        CLEED_TEST_ASSERT_NEAR(i * pi / crystal.n_mir, alpha[i] - alpha[0], 1e-12);
        R[1] = cos(2.0 * alpha[i]); R[2] = sin(2.0 * alpha[i]); R[3] = R[2]; R[4] = -R[1];
        CLEED_TEST_ASSERT_NEAR(0.0, misfit(crystal.a, R), 1e-13);
    }
    for (i = 1; i < crystal.n_rot; i++) {
        const double angle = 2.0 * pi * i / crystal.n_rot;
        R[1] = cos(angle); R[2] = -sin(angle); R[3] = -R[2]; R[4] = R[1];
        CLEED_TEST_ASSERT_NEAR(0.0, misfit(crystal.a, R), 1e-13);
    }
    return 0;
}

/* a lattice without the symmetry, or without area, must not be changed */
static int check_unchanged(real a1x, real a1y, real a2x, real a2y, int n_rot, double degrees)
{
    leed_cryst_t crystal;
    real alpha[13], planes[27];

    memset(&crystal, 0, sizeof(crystal));
    crystal.a[1] = a1x; crystal.a[3] = a1y; crystal.a[2] = a2x; crystal.a[4] = a2y;
    crystal.alpha = alpha;
    crystal.m_plane = planes;
    crystal.n_rot = n_rot;
    crystal.n_mir = (n_rot == 1);
    alpha[0] = degrees * pi / 180.0;
    leed_make_lattice_symmetric(&crystal);
    CLEED_TEST_ASSERT(crystal.a[1] == a1x && crystal.a[3] == a1y);
    CLEED_TEST_ASSERT(crystal.a[2] == a2x && crystal.a[4] == a2y);
    CLEED_TEST_ASSERT(n_rot > 1 || alpha[0] == (real)(degrees * pi / 180.0));
    return 0;
}

int main(void)
{
    size_t l, b;
    int turn, digits, mirrors, n = 0;

    for (l = 0; l < sizeof(lattices) / sizeof(lattices[0]); l++)
        for (b = 0; b < sizeof(bases) / sizeof(bases[0]); b++)
            for (turn = 0; turn < 360; turn += 13)
                /* three digits are too few for the larger cells */
                for (digits = (b == 0) ? 3 : 4; digits <= 7; digits++)
                    for (mirrors = 0; mirrors < 2; mirrors++, n++)
                        if (check_lattice(lattices + l, turn * pi / 180.0, bases[b],
                                          pow(10.0, -digits) * 0.25, mirrors)) {
                            fprintf(stderr, "%s, basis %d, %d degrees, %d digits, %s\n", lattices[l].name,
                                    (int)b, turn, digits, mirrors ? "mirror planes" : "rotation");
                            return 1;
                        }
    CLEED_TEST_ASSERT(check_unchanged(3.0, 0.0, 0.3, 3.1, 1, 0.0) == 0);
    CLEED_TEST_ASSERT(check_unchanged(3.0, 0.0, 0.0, 3.1, 4, 0.0) == 0);
    CLEED_TEST_ASSERT(check_unchanged(3.0, 0.0, 0.0, 3.0, 1, 10.0) == 0);
    CLEED_TEST_ASSERT(check_unchanged(3.0, 0.0, 6.0, 0.0, 1, 0.0) == 0);
    CLEED_TEST_ASSERT(check_unchanged(3.0, 0.0, 6.0, 0.0, 2, 0.0) == 0);
    printf("%d lattices\n", n);
    return 0;
}
