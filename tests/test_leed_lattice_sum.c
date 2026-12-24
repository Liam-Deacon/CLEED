/* Compare leed_ms_lsum_ij with a direct sum over all lattice points within
 * the cut-off radius, for oblique lattices and arbitrary layer offsets. */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>

#include "gh_stddef.h"
#include "leed.h"
#include "leed_def.h"
#include "leed_func.h"
#include "test_support.h"

#define L_MAX 4
#define N_LM ((L_MAX + 1) * (L_MAX + 1))
#define EPSILON 1.e-3

/* reproducible on every platform */
static real uniform(real from, real to)
{
    static unsigned long state = 7;
    state = (state * 1103515245UL + 12345UL) & 0x7fffffffUL;
    return from + (to - from) * (real)state / 2147483648.0;
}

/* sum_re/im[l*(l+1) + m] = -8 PI k i^(l+1) *
 *     sum(P) (-1)^(l+m) Ylm(P + d) H(1)l(k|P + d|) exp(-i k_in P) */
static void direct_sum(real k_r, real k_i, const real *k_in, const real *a,
                       const real *d, real *sum_re, real *sum_im)
{
    const real r_max = -log(EPSILON) / k_i;
    const real area = fabs(a[1] * a[4] - a[2] * a[3]);
    const int n = 2 + (int)((r_max + fabs(d[1]) + fabs(d[2])) *
                            (hypot(a[1], a[3]) + hypot(a[2], a[4])) / area);
    mat hank = NULL, ylm = NULL;
    int i, j, l, m;

    for (i = 0; i < N_LM; i++) sum_re[i] = sum_im[i] = 0.;

    for (i = -n; i <= n; i++)
    for (j = -n; j <= n; j++) {
        const real px = i * a[1] + j * a[2];
        const real py = i * a[3] + j * a[4];
        const real x = px + d[1], y = py + d[2];
        const real r = sqrt(x * x + y * y + d[3] * d[3]);
        const real phase = -(k_in[1] * px + k_in[2] * py);
        real pre_re = -8. * PI * k_r, pre_im = -8. * PI * k_i;

        if (r >= r_max || r <= GEO_TOLERANCE) continue;
        hank = c_hank1(hank, k_r * r, k_i * r, L_MAX);
        ylm = r_ylm(ylm, d[3] / r, atan2(y, x), L_MAX);

        for (l = 0; l <= L_MAX; l++) {
            const real swap = -pre_im;   /* multiply by i */
            real h_re, h_im, f_re, f_im;
            pre_im = pre_re;
            pre_re = swap;
            h_re = pre_re * hank->rel[l + 1] - pre_im * hank->iel[l + 1];
            h_im = pre_re * hank->iel[l + 1] + pre_im * hank->rel[l + 1];
            f_re = h_re * cos(phase) - h_im * sin(phase);
            f_im = h_re * sin(phase) + h_im * cos(phase);
            for (m = -l; m <= l; m++) {
                const int lm = l * (l + 1) + m;
                const real sign = ((l + m) & 1) ? -1. : 1.;
                sum_re[lm] += sign * (ylm->rel[lm + 1] * f_re - ylm->iel[lm + 1] * f_im);
                sum_im[lm] += sign * (ylm->rel[lm + 1] * f_im + ylm->iel[lm + 1] * f_re);
            }
        }
    }
    matfree(hank);
    matfree(ylm);
}

int main(void)
{
    int i_case, i;

    mk_ylm_coef(2 * L_MAX);

    for (i_case = 0; i_case < 60; i_case++) {
        const real angle = uniform(1.05, 2.2);
        const real a1 = uniform(4.5, 12.);
        const real a2 = a1 * uniform(1., 1.6);
        const real u = uniform(-0.5, 0.5), v = uniform(-0.5, 0.5);
        const real k_r = uniform(1.2, 3.2), k_i = uniform(0.06, 0.16);
        real a[5] = {0., 0., 0., 0., 0.};
        real d[4] = {0., 0., 0., 0.};
        real k_in[4] = {0., 0., 0., 0.};
        real sum_re[N_LM], sum_im[N_LM];
        real diff = 0., norm = 0.;
        mat llm_p = NULL, llm_m = NULL;

        a[1] = a1;
        a[2] = a2 * cos(angle);
        a[4] = a2 * sin(angle);
        d[1] = u * a[1] + v * a[2];
        d[2] = u * a[3] + v * a[4];
        d[3] = uniform(-3., 3.);
        k_in[1] = uniform(-0.3, 0.3);
        k_in[2] = uniform(-0.3, 0.3);

        leed_ms_lsum_ij(&llm_p, &llm_m, k_r, k_i, k_in, a, d, L_MAX, EPSILON);
        CLEED_TEST_ASSERT(llm_p != NULL);
        direct_sum(k_r, k_i, k_in, a, d, sum_re, sum_im);

        for (i = 0; i < N_LM; i++) {
            diff += pow(llm_p->rel[i + 1] - sum_re[i], 2) +
                    pow(llm_p->iel[i + 1] - sum_im[i], 2);
            norm += sum_re[i] * sum_re[i] + sum_im[i] * sum_im[i];
        }
        if (!(sqrt(diff / norm) < 1.e-10))
            fprintf(stderr, "case %d: relative error %.2e\n", i_case, sqrt(diff / norm));
        CLEED_TEST_ASSERT(sqrt(diff / norm) < 1.e-10);
        matfree(llm_p);
        matfree(llm_m);
    }
    return 0;
}
