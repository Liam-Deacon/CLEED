/*
 * Spherical Bessel functions of imaginary and complex arguments, compared with the
 * power series. Small arguments and many angular momenta are needed for small
 * vibrations at low energies.
 */
#include <complex.h>
#include <math.h>
#include <stdio.h>

#include "leed.h"

/* z^l / (2l+1)!! * sum(k) (-z^2/2)^k / (k! (2l+3) (2l+5) ... (2l+2k+1)) */
static double complex series(int l, double complex z)
{
    double complex factor = 1., term = 1., sum = 1.;
    int k;
    for (k = 1; k <= l; k++) factor *= z / (2 * k + 1);
    for (k = 1; k < 200; k++) {
        term *= -z * z / 2. / k / (2 * l + 2 * k + 1);
        sum += term;
    }
    return factor * sum;
}

int main(void)
{
    static const double size[] = {1.e-12, 1.e-6, 1.e-4, 1.e-2, 0.5, 0.99, 1.01, 1.19, 3., 12.,
                                  40.};
    static const double complex direction[] = {-I, 1., 0.8 + 0.6 * I};
    static const int l_max[] = {1, 2, 5, 40};
    static const double zero[] = {3.141592653589793, 6.283185307179591, 4.493409457909064, 7.725251836937707};
    int failed = 0, i, j, l, n;

    for (n = 0; n < (int)(sizeof(l_max) / sizeof(*l_max)); n++)
    for (i = 0; i < (int)(sizeof(size) / sizeof(*size)); i++)
    for (j = 0; j < (size[i] < 5. ? 3 : 1); j++) { /* the series is accurate for these */
        const double complex z = size[i] * direction[j];
        mat bessel = c_bess(NULL, creal(z), cimag(z), l_max[n]);
        double worst = 0.;
        for (l = 0; l <= l_max[n]; l++) {
            const double complex expected = series(l, z);
            double error = cabs(bessel->rel[l + 1] + I * bessel->iel[l + 1] - expected);
            if (cabs(expected) > 1.e-306) error /= cabs(expected);
            if (!isfinite(error)) error = HUGE_VAL;
            if (error > worst) worst = error;
        }
        printf("z = %g %+g i, l <= %d: relative error %.1e\n", creal(z), cimag(z), l_max[n],
               worst);
        if (worst > 1.e-13) failed = 1;
        matfree(bessel);
    }
    /* near the zeros of j_0 and j_1; here, the series loses three digits */
    for (i = 0; i < (int)(sizeof(zero) / sizeof(*zero)); i++) {
        mat bessel = c_bess(NULL, zero[i], 0., 8);
        double worst = 0.;
        for (l = 0; l <= 8; l++)
            worst = fmax(worst, hypot(bessel->rel[l + 1] - creal(series(l, zero[i])), bessel->iel[l + 1]));
        printf("z = %.15g, l <= 8: error %.1e\n", zero[i], worst);
        if (!(worst < 1.e-13)) failed = 1;
        matfree(bessel);
    }
    return failed;
}
