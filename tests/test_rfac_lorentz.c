/* The Lorentzian smoothing of both curves against values of a separate calculation. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "crfac.h"

/* expected < 0: not compared */
static int check(const char *name, int even, double vi, const double *energy, const double *in,
                 const double *expected, int n)
{
    struct crelist list[2][52];
    struct crivcur curve = {0};
    int i, k, errors = 0;

    for (k = 0; k < 2; k++)
        for (i = 0; i < n; i++) {
            list[k][i].energy = energy[i];
            list[k][i].intens = in[i];
        }
    curve.the_list = list[0];
    curve.exp_list = list[1];
    curve.the_leng = curve.exp_leng = n;
    curve.the_sort = curve.exp_sort = 1;
    curve.the_equidist = curve.exp_equidist = even;

    if (cr_lorentz(&curve, vi, "t") != 1 || cr_lorentz(&curve, vi, "e") != 1) {
        fprintf(stderr, "%s: failed\n", name);
        return 1;
    }
    for (k = 0; k < 2; k++)
        for (i = 0; i < n; i++)
            if (expected[i] >= 0. && !(fabs(list[k][i].intens - expected[i]) < 1e-5)) {
                fprintf(stderr, "%s, %s curve, %.0f eV: %f instead of %f\n", name,
                        k ? "measured" : "theoretical", energy[i], list[k][i].intens, expected[i]);
                errors++;
            }
    return errors;
}

int main(void)
{
    /* weights at distances of 0, 1, 2, 3, 4 eV: 2/4, 2/5, 2/8, 2/13, 2/20 */
    const double even[] = {50, 51, 52, 53, 54}, peak[] = {0, 0, 1, 0, 0};
    const double smooth[] = {0.178082, 0.234763, 0.277778, 0.234763, 0.178082};
    const double step[] = {4, 0, 0, 0, 0};          /* not symmetric */
    const double slope[] = {1.424658, 0.939052, 0.555556, 0.361174, 0.284932};
    /* energy intervals of 1, 1, 4.5, 4.5, 1 eV */
    const double uneven[] = {50, 51, 52, 60, 61}, gap[] = {1, 1, 9, 1, 1};
    const double wide[] = {5.230241, 6.097141, 6.890279, 1.374790, 1.346997};
    /* a point outside the range of 3.95 eV must not matter */
    const double far_60[] = {50, 51, 52, 60}, far_80[] = {50, 51, 52, 80}, line[] = {1, 1, 9, 1};
    const double near_line[] = {1.030540, 1.119403, 8.848711, 1.};
    const double below_42[] = {42, 50, 51, 52}, below_22[] = {22, 50, 51, 52}, back[] = {1, 9, 1, 1};
    const double near_back[] = {1., 8.848711, 1.119403, 1.030540};
    /* steps of 0.1 eV, which are not exact numbers */
    double fine[52], signal[52], smooth_fine[52];
    int i;

    for (i = 0; i < 52; i++) {
        fine[i] = 58.1 + 0.1 * i;
        signal[i] = (i * i * 7) % 11;
        smooth_fine[i] = -1.;
    }
    smooth_fine[0] = 3.874474;
    smooth_fine[1] = 5.260498;
    smooth_fine[25] = 6.136284;
    smooth_fine[39] = 6.909846;
    smooth_fine[50] = 7.003375;
    smooth_fine[51] = 5.613100;
    return check("peak", 1, 2., even, peak, smooth, 5) + check("step", 1, 2., even, step, slope, 5)
         + check("uneven", 0, 2., uneven, gap, wide, 5)
         + check("no smoothing", 1, 0.0999, even, peak, peak, 5)
         + check("60 eV", 0, 0.125, far_60, line, near_line, 4)
         + check("80 eV", 0, 0.125, far_80, line, near_line, 4)
         + check("42 eV", 0, 0.125, below_42, back, near_back, 4)
         + check("22 eV", 0, 0.125, below_22, back, near_back, 4)
         + check("0.1 eV", 1, 0.125, fine, signal, smooth_fine, 52) ? 1 : 0;
}
