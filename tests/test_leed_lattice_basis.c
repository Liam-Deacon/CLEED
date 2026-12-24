/*
 * The lattice sums include the atoms within a radius. So they must not depend on
 * the choice of the basis vectors for the same lattice. They are also compared with
 * a direct sum over a larger range of lattice points.
 */
#include <math.h>
#include <stdio.h>

#include "leed.h"

#define L_MAX 6

/* as in leed_ms_lsum_ii:
 * (-1)^m 4 PI Ylm(cos = 0, phi = 0) sum(R) H(1)l(k|R|) exp(i(k_in R - m phi(R))) */
static mat direct_sum(real k_r, real k_i, const real *k_in, const real *a, real radius)
{
    mat sum = matalloc(NULL, (L_MAX + 1) * (L_MAX + 1), 1, NUM_COMPLEX);
    mat hankel = NULL, ylm = NULL;
    int i, j, l, m;

    for (i = -40; i <= 40; i++)
    for (j = -40; j <= 40; j++) {
        const real x = i * a[1] + j * a[2], y = i * a[3] + j * a[4];
        const real r = hypot(x, y);
        if ((i == 0 && j == 0) || r > radius * (1. + 1.e-9)) continue;
        hankel = c_hank1(hankel, k_r * r, k_i * r, L_MAX);
        for (l = 0; l <= L_MAX; l++)
        for (m = -l; m <= l; m++) {
            const real phase = k_in[1] * x + k_in[2] * y - m * atan2(y, x);
            const int n = l * (l + 1) + m + 1;
            sum->rel[n] += hankel->rel[l + 1] * cos(phase) - hankel->iel[l + 1] * sin(phase);
            sum->iel[n] += hankel->rel[l + 1] * sin(phase) + hankel->iel[l + 1] * cos(phase);
        }
    }
    ylm = r_ylm(ylm, 0., 0., L_MAX);
    for (l = 0; l <= L_MAX; l++)
    for (m = -l; m <= l; m++) {
        const int n = l * (l + 1) + m + 1;
        const real factor = ((m & 1) ? -4. : 4.) * PI * ylm->rel[n];
        sum->rel[n] *= factor;
        sum->iel[n] *= factor;
    }
    matfree(hankel);
    matfree(ylm);
    return sum;
}

int main(void)
{
    /* a[1], a[3]: x and y of a1; a[2], a[4]: of a2 (atomic units). The second lattice
     * has a2 + a1 instead of a2, the third a2 - 2 a1. In the fourth one, seven times a1
     * is exactly the radius. The fifth one is a square lattice of 4.1, which is also
     * the radius. */
    static const real lattice[5][5] = {{0., 5.2, -2.5, 0., 4.3}, {0., 5.2, 2.7, 0., 4.3},
                                       {0., 5.2, -12.9, 0., 4.3}, {0., 4.1, 0., 0., 5.},
                                       {0., 43*4.1, -42*4.1, -4.1, 4.1}};
    static const real square[5] = {0., 4.1, 0., 0., 4.1};
    static const real k_in[2][3] = {{0., 0., 0.}, {0., 0.38, -0.21}};
    const real k_r = 2.1, epsilon = 0.01;
    int failed = 0, i, j, n;

    mk_ylm_coef(2 * L_MAX);

    for (i = 0; i < 2; i++)
    for (j = 0; j < 5; j++) {
        const real k_i = (j < 3) ? 0.13 : -log(epsilon) / ((j < 4) ? 28.7 : 4.1);
        real k[3], a[5];
        mat sum, reference = direct_sum(k_r, k_i, k_in[i],
                                        (j < 3) ? lattice[0] : (j < 4) ? lattice[3] : square,
                                        -log(epsilon) / k_i);
        double difference = 0., size = 0.;
        for (n = 0; n < 3; n++) k[n] = k_in[i][n];
        for (n = 0; n < 5; n++) a[n] = lattice[j][n];
        sum = leed_ms_lsum_ii(NULL, k_r, k_i, k, a, L_MAX, epsilon);
        for (n = 1; n <= sum->rows * sum->cols; n++) {
            const double error = hypot(sum->rel[n] - reference->rel[n],
                                       sum->iel[n] - reference->iel[n]);
            if (!(error <= difference)) difference = error; /* also NaN, which stays */
            size = fmax(size, hypot(reference->rel[n], reference->iel[n]));
        }
        printf("k_in %d, lattice %d: relative difference %.1e\n", i, j, difference / size);
        if (!(difference < 1.e-10 * size)) failed = 1;
        matfree(sum);
        matfree(reference);
    }
    return failed;
}
