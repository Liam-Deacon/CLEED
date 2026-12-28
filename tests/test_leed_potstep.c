/*
 * Crystal and potential step at the surface, with reflection at the step.
 *
 * Nothing is lost without absorption: if the crystal reflects each electron,
 * the crystal with the step does so too, whatever the height of the step, its
 * distance and the reflection of the crystal are. Some of the beams cannot
 * leave the crystal and are completely reflected at the step. For one beam the
 * amplitude is also compared with the formula for two reflecting planes.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "leed.h"

#define N 4

static double next(void)              /* the same numbers on each computer: 0 to 1 */
{
    static unsigned int state = 1;
    state = state * 1103515245u + 12345u;
    return ((state >> 16) & 0x7fff) / 32768.;
}

/* Columns which are perpendicular to each other and have the length 1 */
static void unitary(int n, double re[N][N], double im[N][N])
{
    for (int c = 0; c < n; c++) {
        double length = 0.;
        for (int r = 0; r < n; r++) { re[r][c] = next() - 0.5; im[r][c] = next() - 0.5; }
        for (int twice = 0; twice < 2; twice++)
            for (int b = 0; b < c; b++) {
                double x = 0., y = 0.;
                for (int r = 0; r < n; r++) {
                    x += re[r][b] * re[r][c] + im[r][b] * im[r][c];
                    y += re[r][b] * im[r][c] - im[r][b] * re[r][c];
                }
                for (int r = 0; r < n; r++) {
                    const double a = re[r][b], d = im[r][b];
                    re[r][c] -= a * x - d * y;
                    im[r][c] -= a * y + d * x;
                }
            }
        for (int r = 0; r < n; r++) length += re[r][c] * re[r][c] + im[r][c] * im[r][c];
        length = sqrt(length);
        for (int r = 0; r < n; r++) { re[r][c] /= length; im[r][c] /= length; }
    }
}

/* The sum of n beams in vacuum for one incoming electron, and the error of the amplitude of one beam */
static double reflected(int n, double *error, double e_vac, double depth, double distance)
{
    const double k_par[N] = {0., 0.6, 1.1, 1.9};
    leed_beam_t *beams = (leed_beam_t *)calloc(N, sizeof(leed_beam_t));
    double re[N][N], im[N][N], sum = 0., first = sqrt(2. * e_vac);
    real vec[4] = {0., 0.3, -0.7, 0.};
    mat crystal = matalloc(NULL, n, n, NUM_COMPLEX), result;

    if (beams == NULL) exit(1);
    vec[3] = distance;
    unitary(n, re, im);
    for (int i = 0; i < n; i++) {
        beams[i].k_par = k_par[i];
        beams[i].k_r[1] = k_par[i] * cos(i);
        beams[i].k_r[2] = k_par[i] * sin(i);
        beams[i].k_r[3] = sqrt(2. * (e_vac + depth) - k_par[i] * k_par[i]);
    }
    /* The current of a beam is proportional to the z component of its wave vector */
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            const double current = sqrt(beams[j].k_r[3] / beams[i].k_r[3]);
            crystal->rel[1 + i*n + j] = re[i][j] * current;
            crystal->iel[1 + i*n + j] = im[i][j] * current;
        }
    result = leed_ld_potstep(NULL, crystal, beams, e_vac, vec);
    for (int i = 0; i < n; i++) {
        const double kz2 = 2. * e_vac - k_par[i] * k_par[i];
        if (kz2 > 0.) sum += (pow(result->rel[1 + i], 2) + pow(result->iel[1 + i], 2)) * sqrt(kz2) / first;
    }
    *error = 0.;
    if (n == 1) {
        const double k = beams[0].k_r[3], r = (k - first) / (k + first);
        /* q: crystal seen from the step. The amplitude is (q - r) / (1 - r q). */
        const double c = cos(2. * k * distance), s = sin(2. * k * distance);
        const double q_r = re[0][0] * c - im[0][0] * s, q_i = re[0][0] * s + im[0][0] * c;
        const double b_r = result->rel[1], b_i = result->iel[1];
        *error = fabs(b_r * (1. - r * q_r) + b_i * r * q_i - (q_r - r)) + fabs(b_i * (1. - r * q_r) - b_r * r * q_i - q_i);
    }
    matfree(result);
    matfree(crystal);
    free(beams);
    return sum;
}

int main(void)
{
    const double energies[] = {0.2, 0.9, 1.6, 5.}, depths[] = {0., 0.4, 2.};
    int failed = 0;

    for (int run = 0; run < 2 * 4 * 3 * 5; run++) {
        const int n = run % 2 ? N : 1;
        const double energy = energies[run / 2 % 4], depth = depths[run / 8 % 3], distance = 0.5 + run / 24;
        double sum, error;
        if (n > 1 && 2. * (energy + depth) < 1.9 * 1.9 + 0.01) continue;   /* all beams exist in the crystal */
        sum = reflected(n, &error, energy, depth, distance);
        if (fabs(sum - 1.) < 1.e-10 && error < 1.e-10) continue;
        printf("%d beams, energy %.1f H, step %.1f H, distance %.1f: %.12f of the electrons come back, error %.1e\n",
               n, energy, depth, distance, sum, error);
        failed++;
    }
    return failed ? 1 : 0;
}
