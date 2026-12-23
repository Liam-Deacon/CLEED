/*
 * Mean square displacement in the Debye model:
 *
 *   <r^2> = 9 hbar^2 / (m kB T_D) * ( 1/4 + (T/T_D)^2 * Integral x/(exp(x)-1) dx )
 *
 * with the integral from 0 to T_D/T. leed_inp_debye_temp uses approximations
 * which are better than 3 %. The programs for LEED and for the search have the
 * same function in two files; this test is built with each of them.
 */
#include <math.h>
#include <stdio.h>

#include "leed.h"

int main(void)
{
    const double hbar = 1.054571817e-34, k_b = 1.380649e-23, amu = 1.66053907e-27, bohr = 5.29177211e-11;
    const double t_d = 343., mass = 63.546;
    double ratio;
    int failed = 0;

    for (ratio = 0.02; ratio < 30.; ratio *= 1.3) {
        double h = 1. / (ratio * 2000.), sum = 0., exact, value;
        int i;
        for (i = 0; i < 2000; i++) sum += h * h * (i + 0.5) / expm1(h * (i + 0.5));
        exact = 9. * hbar * hbar / (mass * amu * k_b * t_d) * (0.25 + ratio * ratio * sum) / (bohr * bohr);
        value = leed_inp_debye_temp(t_d, mass, ratio * t_d);
        if (!(fabs(value / exact - 1.) < 0.03)) {
            fprintf(stderr, "T/T_D = %g: %g instead of %g\n", ratio, value, exact);
            failed = 1;
        }
    }
    return failed;
}
