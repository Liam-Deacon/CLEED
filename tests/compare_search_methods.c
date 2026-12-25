/* How often do simulated annealing and the simplex method find the best minimum of model functions?
   This program makes the second table of doc/algorithms/simulated_annealing.rst:

       compare_search_methods [searches [row]]

   The default is 1000 searches for each row, which takes some minutes. The same seeds give the same searches. */

#include "search.h"

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>

#include "sr_rng.h"
#include "sr_simplex.h"

#define PI2         6.28318530717958648
#define MAX_DIM     10
#define TOLERANCE   0.01   /* so much above the lowest value the minimum counts as found */

static int dims, calls, limit;
static real centre[MAX_DIM + 1];
static real lowest;
static real (*function)(const real *);

/* The function which the searches use. Nothing is calculated after `limit` values. */
static real counted(const real *x)
{
    if (calls >= limit) return HUGE_VAL;
    calls++;
    const real f = (*function)(x);
    if (f < lowest) lowest = f;
    return f;
}

/* Minima at distances of 0.15 along each parameter, the lowest one is at the centre. */
static real several_minima(const real *x)
{
    real f = 0.1;
    for (int j = 1; j <= dims; j++) {
        const real d = x[j] - centre[j];
        f += 4.0 * d * d + 0.06 * (1.0 - cos(PI2 * d / 0.15));
    }
    return f;
}

/* Interference of the layers of an fcc(111) crystal without multiple scattering: five beams, 60 to 300 eV. The heights
   of the first layers are the parameters. The value is the Pendry R factor to curves with another attenuation, for the
   best of 11 energy shifts, rounded like the output of crfac. */
#define BEAMS       5
#define ENERGIES    120
#define ENERGY_STEP 2.0
#define LAYERS      40     /* the others are too weak */

static real reference[BEAMS][ENERGIES];

static void amplitudes(const real *z, int first, int last, real attenuation, real a[BEAMS][ENERGIES + 1][2])
{
    static const real g2[BEAMS] = {0.0, 6.31, 12.6, 18.9, 31.5};    /* square of the parallel momentum */
    static const int registry[BEAMS] = {0, 2, 1, 1, 0};
    for (int layer = first; layer <= last; layer++) {
        const real height = -1.78 * (layer - 1) + (z != NULL ? z[layer] : 0.0);
        const real strength = pow(attenuation, layer - 1) * (layer == 1 ? 0.8 : 1.0);
        for (int beam = 0; beam < BEAMS; beam++) {
            for (int i = 0; i <= ENERGIES; i++) {
                const real k2 = 0.26246 * (60.0 + ENERGY_STEP * i + 10.0);    /* 10 eV: inner potential */
                const real kz = sqrt(k2) + sqrt(fmax(k2 - g2[beam], 0.01));
                const real phase = kz * height + PI2 / 3.0 * registry[beam] * (layer % 3);
                a[beam][i][0] += strength * cos(phase);
                a[beam][i][1] += strength * sin(phase);
            }
        }
    }
}

/* The Y function of Pendry for an optical potential of 4 eV. */
static void y_function(real a[BEAMS][ENERGIES + 1][2], real y[BEAMS][ENERGIES])
{
    for (int beam = 0; beam < BEAMS; beam++) {
        for (int i = 0; i < ENERGIES; i++) {
            const real *one = a[beam][i], *two = a[beam][i + 1];
            const real below = one[0] * one[0] + one[1] * one[1] + 1e-3;
            const real above = two[0] * two[0] + two[1] * two[1] + 1e-3;
            const real slope = (above - below) / ENERGY_STEP / (0.5 * (above + below));
            y[beam][i] = slope / (1.0 + 16.0 * slope * slope);
        }
    }
}

static real curves(const real *x)
{
    static real bulk[BEAMS][ENERGIES + 1][2];
    static int bulk_dims = 0;
    if (bulk_dims != dims) {
        real all[BEAMS][ENERGIES + 1][2] = {{{0.0}}};
        amplitudes(NULL, 1, LAYERS, 0.66, all);
        y_function(all, reference);
        for (int i = 0; i < BEAMS * (ENERGIES + 1) * 2; i++) (&bulk[0][0][0])[i] = 0.0;
        amplitudes(NULL, dims + 1, LAYERS, 0.6, bulk);
        bulk_dims = dims;
    }

    real z[MAX_DIM + 1], a[BEAMS][ENERGIES + 1][2], y[BEAMS][ENERGIES], best = HUGE_VAL;
    for (int j = 1; j <= dims; j++) z[j] = x[j] - centre[j];
    for (int i = 0; i < BEAMS * (ENERGIES + 1) * 2; i++) (&a[0][0][0])[i] = (&bulk[0][0][0])[i];
    amplitudes(z, 1, dims, 0.6, a);
    y_function(a, y);
    for (int shift = -5; shift <= 5; shift++) {
        const int first = shift < 0 ? -shift : 0, last = shift > 0 ? ENERGIES - shift : ENERGIES;
        real difference = 0.0, sum = 0.0;
        for (int beam = 0; beam < BEAMS; beam++) {
            for (int i = first; i < last; i++) {
                const real one = y[beam][i + shift], two = reference[beam][i];
                difference += (one - two) * (one - two);
                sum += one * one + two * two;
            }
        }
        best = fmin(best, difference / sum);
    }
    return floor(best * 1e4 + 0.5) / 1e4;
}

typedef struct row {
    const char *name;
    real (*f)(const real *);
    int n;
    int evals;
    real step;    /* option -d */
    real move;    /* the minimum is up to so far away from the start, in each parameter */
} row;

static const row rows[] = {
    {"several minima", several_minima, 3, 150, 0.1, 0.3},
    {"several minima", several_minima, 5, 250, 0.1, 0.3},
    {"several minima", several_minima, 5, 1000, 0.1, 0.3},
    {"several minima", several_minima, 10, 500, 0.1, 0.3},
    {"curves", curves, 3, 150, 0.2, 0.2},
    {"curves", curves, 3, 150, 0.1, 0.2},
    {"curves", curves, 3, 400, 0.2, 0.2},
    {"curves", curves, 3, 1000, 0.2, 0.3},
    {"curves", curves, 5, 250, 0.2, 0.2},
    {"curves", curves, 5, 1500, 0.2, 0.2},
    {"curves", curves, 10, 1000, 0.1, 0.1},
};
#define N_ROWS ((int)(sizeof(rows) / sizeof(rows[0])))

static real random_number(sr_rng *rng)    /* -1 ... 1 */
{
    return 2.0 * sr_rng_uniform01(rng) - 1.0;
}

/* One simplex search from `start` (0 if NULL), with the values which are left. */
static int simplex(const row *r, const real *start)
{
    sr_simplex_buffers b;
    int evals = 0;
    if (sr_simplex_buffers_alloc(&b, r->n) != 0) return -1;
    for (int i = 1; i <= r->n + 1; i++) {
        for (int j = 1; j <= r->n; j++) b.p[i][j] = (start != NULL ? start[j] : 0.0) + (i == j + 1 ? r->step : 0.0);
        b.y[i] = counted(b.p[i]);
    }
    sr_amoeba_eval_limit = limit > calls ? limit - calls : 1;
    (void)sr_amoeba(b.p, b.y, r->n, R_TOLERANCE, counted, &evals);    /* it is no error if the limit has ended it */
    sr_simplex_buffers_free(&b);
    return 0;
}

static int compare(const row *r, int searches)
{
    int found[3] = {0, 0, 0};
    double used = 0.0;
    dims = r->n;
    function = r->f;
    limit = r->evals;
    for (int seed = 1; seed <= searches; seed++) {
        sr_rng rng;
        sr_rng_seed(&rng, 1000003ULL * (uint64_t)seed);
        for (int i = 0; i < 20; i++) (void)random_number(&rng);
        for (int j = 1; j <= r->n; j++) centre[j] = r->move * random_number(&rng);
        const real enough = (*function)(centre) + TOLERANCE;

        /* annealing */
        sr_sa_cfg cfg;
        real x[MAX_DIM + 1] = {0.0}, value = 0.0;
        int evals = 0;
        sr_sa_cfg_init(&cfg, r->step);
        cfg.max_evals = r->evals;
        cfg.temp_max = 0.2;    /* like csearch */
        cfg.seed = (uint64_t)seed;
        calls = 0;
        lowest = HUGE_VAL;
        if (sr_sa_optimize(&cfg, r->n, counted, x, &value, &evals, NULL) != 0 || evals != r->evals) return -1;
        found[0] += lowest <= enough;

        /* one simplex search, and then others from random starts until all values are used */
        calls = 0;
        lowest = HUGE_VAL;
        if (simplex(r, NULL) != 0) return -1;
        found[1] += lowest <= enough;
        used += calls;
        while (calls < limit) {
            for (int j = 1; j <= r->n; j++) x[j] = r->move * random_number(&rng);
            if (simplex(r, x) != 0) return -1;
        }
        found[2] += lowest <= enough;
    }
    printf("%-16s %10d %6d %5.2f %5.2f %9.1f %% %9.1f %% %9.1f %% %8.0f\n", r->name, r->n, r->evals, (double)r->step,
           (double)r->move, 100.0 * found[0] / searches, 100.0 * found[1] / searches, 100.0 * found[2] / searches,
           used / searches);
    (void)fflush(stdout);
    return 0;
}

int main(int argc, char *argv[])
{
    const int searches = argc > 1 ? atoi(argv[1]) : 1000, only = argc > 2 ? atoi(argv[2]) : 0;
    if (searches < 1 || only < 0 || only > N_ROWS) {
        fprintf(stderr, "usage: compare_search_methods [searches [row]], rows 1 to %d\n", N_ROWS);
        return 1;
    }
    printf("%-16s %10s %6s %5s %5s %11s %11s %11s %8s\n", "function", "parameters", "values", "-d", "start",
           "annealing", "simplex", "simplexes", "(values)");
    for (int k = 0; k < N_ROWS; k++) {
        if ((only == 0 || only == k + 1) && compare(&rows[k], searches) != 0) {
            fprintf(stderr, "search failed\n");
            return 1;
        }
    }
    return 0;
}
