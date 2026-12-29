/* The library cleed_core from C: test_cleed_core theory.res type,vi,first,last,step,R,RR,shift,range ... */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cleed_core.h"
#include "test_support.h"

#define N 61

/* A curve with two peaks */
static double peaks(double e)
{
    return exp(-pow((e - 90.) / 6., 2)) + 0.6 * exp(-pow((e - 115.) / 8., 2)) + 0.05;
}

static int make_curve(cleed_curve *curve, double shift, double scale)
{
    CLEED_TEST_ASSERT(cleed_curve_alloc(curve, N) == CLEED_OK);
    for (int i = 0; i < N; i++) {
        curve->energy[i] = 70. + i;
        curve->intensity[i] = scale * peaks(curve->energy[i] - shift);
    }
    return 0;
}

static int test_curves(void)
{
    cleed_curve a, b;
    char text[64];

    CLEED_TEST_ASSERT(cleed_curve_alloc(&a, 0) == CLEED_ERROR_ARGUMENT);
    CLEED_TEST_ASSERT(a.n == 0 && a.energy == NULL && a.intensity == NULL);
    CLEED_TEST_ASSERT(cleed_curve_alloc(NULL, 3) == CLEED_ERROR_ARGUMENT);
    CLEED_TEST_ASSERT(cleed_curve_alloc(&a, (size_t)-1) == CLEED_ERROR_MEMORY);
    CLEED_TEST_ASSERT(isnan(cleed_curve_interp(&a, 1.)) && isnan(cleed_curve_interp(NULL, 1.)));
    cleed_curve_free(&a);
    cleed_curve_free(NULL);

    CLEED_TEST_ASSERT(cleed_curve_alloc(&a, 3) == CLEED_OK);
    CLEED_TEST_ASSERT(a.n == 3 && a.energy[2] == 0. && a.intensity[2] == 0.);
    for (int i = 0; i < 3; i++) {
        a.energy[i] = 10. + i * i;            /* 10, 11, 14 */
        a.intensity[i] = 5. * i;
    }
    CLEED_TEST_ASSERT(cleed_curve_interp(&a, 0.) == 0. && cleed_curve_interp(&a, 99.) == 10.);
    CLEED_TEST_ASSERT(cleed_curve_interp(&a, 10.) == 0. && cleed_curve_interp(&a, 11.) == 5.);
    CLEED_TEST_ASSERT(cleed_curve_interp(&a, 14.) == 10.);
    CLEED_TEST_ASSERT_NEAR(cleed_curve_interp(&a, 10.5), 2.5, 1e-12);
    CLEED_TEST_ASSERT_NEAR(cleed_curve_interp(&a, 12.5), 7.5, 1e-12);
    CLEED_TEST_ASSERT(isnan(cleed_curve_interp(&a, NAN)));

    CLEED_TEST_ASSERT(cleed_curve_copy(&b, &a) == CLEED_OK);
    CLEED_TEST_ASSERT(b.n == 3 && b.energy != a.energy && b.intensity != a.intensity);
    a.energy[1] = a.intensity[1] = 0.;
    CLEED_TEST_ASSERT(b.energy[1] == 11. && b.intensity[1] == 5.);
    CLEED_TEST_ASSERT(cleed_curve_copy(&a, &a) == CLEED_ERROR_ARGUMENT);
    CLEED_TEST_ASSERT(cleed_curve_copy(NULL, &a) == CLEED_ERROR_ARGUMENT);
    CLEED_TEST_ASSERT(a.n == 3);               /* not changed */
    cleed_curve_free(&b);
    CLEED_TEST_ASSERT(b.n == 0 && b.energy == NULL && b.intensity == NULL);
    for (int i = 0; i < 2; i++) {
        cleed_curve c;
        memset(&c, 0x55, sizeof(c));            /* never used before */
        CLEED_TEST_ASSERT(cleed_curve_copy(&c, i == 0 ? &b : NULL) == CLEED_ERROR_ARGUMENT);
        CLEED_TEST_ASSERT(c.n == 0 && c.energy == NULL && c.intensity == NULL);
    }
    cleed_curve_free(&a);

    snprintf(text, sizeof(text), "%s", cleed_error_text(1234));
    for (int error = CLEED_OK; error >= CLEED_ERROR_FILE; error--) {
        CLEED_TEST_ASSERT(strcmp(cleed_error_text(error), text) != 0);      /* each has its own text */
        snprintf(text, sizeof(text), "%s", cleed_error_text(error));
    }
    CLEED_TEST_ASSERT(strchr(cleed_core_version(), '.') != NULL);
    CLEED_TEST_ASSERT(cleed_core_abi() == CLEED_CORE_ABI);
    return 0;
}

static int read_text(cleed_curve *curve, const char *text)
{
    const char *name = "curve.txt";
    int rc;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(name, text) == 0);
    rc = cleed_curve_read(curve, name);
    remove(name);
    return rc;
}

static int test_files(void)
{
    static const char *const wrong[] = {"", "# only text\n", "1 2\n3\n", "1 2\n3,5 4\n", "1 2\nx y\n", "1 nan\n2 3\n",
                                        "1 2.d-3\n"};
    cleed_curve c;
    char *line = calloc(6000, 1);

    CLEED_TEST_ASSERT(line != NULL);
    CLEED_TEST_ASSERT(read_text(&c, "# energy intensity\n\n  30 3.5 text\r\n10. 1e-3\n \t\n20\t2 # x\n25 7,\n") == CLEED_OK);
    CLEED_TEST_ASSERT(c.n == 4);
    CLEED_TEST_ASSERT(c.energy[0] == 10. && c.energy[1] == 20. && c.energy[2] == 25. && c.energy[3] == 30.);
    CLEED_TEST_ASSERT(c.intensity[0] == 1e-3 && c.intensity[1] == 2. && c.intensity[2] == 7. && c.intensity[3] == 3.5);
    cleed_curve_free(&c);

    for (size_t i = 0; i < sizeof(wrong) / sizeof(wrong[0]); i++) {
        CLEED_TEST_ASSERT(read_text(&c, wrong[i]) == CLEED_ERROR_FILE);
        CLEED_TEST_ASSERT(c.n == 0 && c.energy == NULL && c.intensity == NULL);
    }
    memset(line, ' ', 5000);                    /* the numbers are behind the end of the buffer */
    strcpy(line + 5000, "1 2\n");
    CLEED_TEST_ASSERT(read_text(&c, line) == CLEED_ERROR_FILE);
    memcpy(line, "1 2 #", 5);                   /* a long text behind the numbers */
    strcpy(line + 5000, " 7 8\n3 4\n");
    CLEED_TEST_ASSERT(read_text(&c, line) == CLEED_OK);
    CLEED_TEST_ASSERT(c.n == 2 && c.energy[0] == 1. && c.intensity[0] == 2. && c.energy[1] == 3. && c.intensity[1] == 4.);
    cleed_curve_free(&c);
    free(line);
    CLEED_TEST_ASSERT(read_text(&c, "1 2\n") == CLEED_OK && c.n == 1);
    cleed_curve_free(&c);
    CLEED_TEST_ASSERT(cleed_curve_read(&c, "missing.txt") == CLEED_ERROR_FILE);
    CLEED_TEST_ASSERT(cleed_curve_read(&c, NULL) == CLEED_ERROR_ARGUMENT);
    CLEED_TEST_ASSERT(cleed_curve_read(NULL, "missing.txt") == CLEED_ERROR_ARGUMENT);
    return 0;
}

static int test_rfactor(void)
{
    cleed_curve experiment, theory, other;
    cleed_curve_pair pairs[3];
    cleed_rfactor_options o;
    cleed_rfactor_result r, before;

    if (make_curve(&experiment, 0., 1.) != 0 || make_curve(&theory, 3., 50.) != 0) return 1;
    for (int i = 0; i < 3; i++) {
        pairs[i].experiment = &experiment;
        pairs[i].theory = &theory;
        pairs[i].weight = 1.;
    }

    /* the theory is 3 eV too high. The smoothing changes the ends of the two curves in different ways. */
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 1, NULL, &r) == CLEED_OK);
    CLEED_TEST_ASSERT(r.value > 1e-3 && r.value < 0.02 && r.shift == -3. && r.range == 57. && r.curves == 1);
    CLEED_TEST_ASSERT_NEAR(r.error, sqrt(32. / 57.), 1e-12);
    cleed_rfactor_defaults(&o);
    o.vi = 0.1;
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 1, &o, &r) == CLEED_OK);
    CLEED_TEST_ASSERT(r.value < 1e-4 && r.shift == -3.);

    /* the same curves: 0 for all R factors, also without smoothing */
    pairs[0].theory = &experiment;
    cleed_rfactor_defaults(&o);
    CLEED_TEST_ASSERT(o.type == CLEED_RP && o.vi == 4. && o.shift_first == -10. && o.shift_last == 10. && o.shift_step == 0.5);
    for (o.type = CLEED_RP; o.type <= CLEED_RS; o.type++) {
        o.vi = (o.type == CLEED_R2) ? 0.01 : 4.;
        CLEED_TEST_ASSERT(cleed_rfactor(pairs, 1, &o, &r) == CLEED_OK);
        CLEED_TEST_ASSERT(fabs(r.value) < 1e-9 && r.shift == 0. && r.range == 60.);
    }
    pairs[0].theory = &theory;

    /* three times the same pair, with any weights */
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 1, NULL, &before) == CLEED_OK);
    pairs[1].weight = 7.;
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 3, NULL, &r) == CLEED_OK);
    CLEED_TEST_ASSERT_NEAR(r.value, before.value, 1e-12);
    CLEED_TEST_ASSERT(r.range == 3 * before.range && r.curves == 3);
    pairs[1].weight = 1.;

    /* the weights are used: the second pair fits worse */
    if (make_curve(&other, -5., 1.) != 0) return 1;
    pairs[1].theory = &other;
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 2, NULL, &r) == CLEED_OK);
    pairs[1].weight = 0.01;
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 2, NULL, &before) == CLEED_OK);
    CLEED_TEST_ASSERT(before.value < 0.2 * r.value && before.shift == -3.);

    /* a beam which appears later, one without any intensity, and one at other energies */
    for (int i = 0; i < 5; i++) theory.intensity[i] = 0.;
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 1, NULL, &r) == CLEED_OK);
    CLEED_TEST_ASSERT(r.shift == -3. && r.range == 55. && r.value < 0.05);
    for (int i = 0; i < N; i++) other.intensity[i] = 0.;
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 2, NULL, &before) == CLEED_OK);
    CLEED_TEST_ASSERT(before.curves == 1 && before.value == r.value);
    CLEED_TEST_ASSERT(cleed_rfactor(pairs + 1, 1, NULL, &r) == CLEED_ERROR_OVERLAP);
    other.intensity[N - 1] = 1.;                /* one point is not enough */
    CLEED_TEST_ASSERT(cleed_rfactor(pairs + 1, 1, NULL, &r) == CLEED_ERROR_OVERLAP);
    for (int i = 0; i < N; i++) {
        other.energy[i] += 500.;
        other.intensity[i] = 1. + i % 7;
    }
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 2, NULL, &r) == CLEED_OK && r.curves == 1);
    CLEED_TEST_ASSERT(cleed_rfactor(pairs + 1, 1, NULL, &r) == CLEED_ERROR_OVERLAP);
    CLEED_TEST_ASSERT(r.value == before.value && r.curves == 1);         /* not changed by the error */

    cleed_curve_free(&experiment);
    cleed_curve_free(&theory);
    cleed_curve_free(&other);
    return 0;
}

/* R factor of the points (e, i) with n = 3 without smoothing, for one shift */
static int compare(int type, const double (*curves)[3], int n, const double *weights, double step, cleed_rfactor_result *r)
{
    static double energy[] = {50., 51., 52.};
    cleed_curve list[8];
    cleed_curve_pair pairs[4];
    cleed_rfactor_options o = {CLEED_RP, 0.1, 0., 0., 1.};

    if (step == 1000.) o.shift_first = o.shift_last = 1.9995;           /* only 0.0005 eV in common */

    o.type = type;
    o.shift_step = step;
    for (int i = 0; i < 2 * n; i++) {
        list[i].n = 3;
        list[i].energy = energy;
        list[i].intensity = (double *)curves[i];
    }
    for (int i = 0; i < n; i++) {
        pairs[i].experiment = &list[2 * i];
        pairs[i].theory = &list[2 * i + 1];
        pairs[i].weight = weights[i];
    }
    return cleed_rfactor(pairs, (size_t)n, &o, r);
}

static int test_special_curves(void)
{
    static const double equal[][3] = {{1., 5., 2.}, {1., 5., 2.}, {1., 5., 2.}, {3., 3., 3.}, {0., 0., 0.}, {1., 5., 2.}};
    static const double flat[][3] = {{1., 100., 1.}, {1., 1.001, 1.}};
    static const double ones[] = {1., 1., 1.}, tiny[] = {1e-20};
    cleed_rfactor_result r;

    /* one pair without a result does not change the others */
    for (int type = CLEED_RP; type <= CLEED_RS; type++) {
        CLEED_TEST_ASSERT(compare(type, equal, 1, ones, 1., &r) == CLEED_OK);
        CLEED_TEST_ASSERT(r.curves == 1 && fabs(r.value) < 1e-7 && r.range == 2.);
        CLEED_TEST_ASSERT(compare(type, equal, 3, ones, 1., &r) == CLEED_OK && isfinite(r.value));
        CLEED_TEST_ASSERT(r.curves == 2 && r.range == 4.);                /* the third one has no measured intensity */
        CLEED_TEST_ASSERT(compare(type, equal, 1, tiny, 1., &r) == CLEED_OK && r.curves == 1 && fabs(r.value) < 1e-7);
        /* the step is larger than the range, and very much larger */
        CLEED_TEST_ASSERT(compare(type, equal, 1, ones, 100., &r) == CLEED_OK && r.range == 2.);
        CLEED_TEST_ASSERT(compare(type, equal, 1, ones, 1000., &r) == CLEED_OK && isfinite(r.value));
        CLEED_TEST_ASSERT_NEAR(r.range, 0.0005, 1e-9);
    }
    CLEED_TEST_ASSERT(compare(CLEED_R1, equal + 4, 1, ones, 1., &r) == CLEED_ERROR_OVERLAP);
    CLEED_TEST_ASSERT(compare(CLEED_R2, equal + 4, 1, ones, 1., &r) == CLEED_ERROR_OVERLAP);

    /* Definitions of the literature: R1 = S|e - c t| / Se and R2 = S(e - c t)^2 / Se^2 with c = Se / St. S is an integral,
       so the first and the last point have half the weight. The scaled theory of the first pair is 6.5 / 2 = 3.25. */
    CLEED_TEST_ASSERT(compare(CLEED_R1, equal + 2, 1, ones, 1., &r) == CLEED_OK);
    CLEED_TEST_ASSERT_NEAR(r.value, 3.5 / 6.5, 1e-12);
    CLEED_TEST_ASSERT(compare(CLEED_R2, equal + 2, 1, ones, 1., &r) == CLEED_OK);
    CLEED_TEST_ASSERT_NEAR(r.value, 6.375 / 27.5, 1e-12);
    CLEED_TEST_ASSERT(compare(CLEED_R1, flat, 1, ones, 1., &r) == CLEED_OK);
    CLEED_TEST_ASSERT_NEAR(r.value, (101. / 2.001 - 1. + 100. - 1.001 * 101. / 2.001) / 101., 1e-12);
    return 0;
}

/* R = sum of (weight x range x R) / sum of (weight x range) */
static int test_average(void)
{
    cleed_curve curves[4];
    cleed_curve_pair pairs[2];
    cleed_rfactor_options o;
    cleed_rfactor_result one[2], both;

    for (int i = 0; i < 4; i++) {
        if (make_curve(&curves[i], i, 1.) != 0) return 1;
    }
    curves[3].n = 31;                           /* a shorter range */
    for (int i = 0; i < 2; i++) {
        pairs[i].experiment = &curves[0];
        pairs[i].theory = &curves[1 + 2 * i];
        pairs[i].weight = 1. + 1.5 * i;
    }
    cleed_rfactor_defaults(&o);
    o.shift_first = o.shift_last = 0.;
    for (o.type = CLEED_RP; o.type <= CLEED_RS; o.type++) {
        CLEED_TEST_ASSERT(cleed_rfactor(&pairs[0], 1, &o, &one[0]) == CLEED_OK && one[0].range == 60.);
        CLEED_TEST_ASSERT(cleed_rfactor(&pairs[1], 1, &o, &one[1]) == CLEED_OK && one[1].range == 30.);
        CLEED_TEST_ASSERT(cleed_rfactor(pairs, 2, &o, &both) == CLEED_OK && both.range == 90.);
        CLEED_TEST_ASSERT(fabs(one[0].value - one[1].value) > 0.01);
        CLEED_TEST_ASSERT_NEAR(both.value, (60. * one[0].value + 2.5 * 30. * one[1].value) / (60. + 2.5 * 30.), 1e-12);
        CLEED_TEST_ASSERT_NEAR(both.error, sqrt(32. / 90.), 1e-12);
    }
    curves[3].n = N;
    for (int i = 0; i < 4; i++) cleed_curve_free(&curves[i]);
    return 0;
}

static int test_wrong_arguments(void)
{
    cleed_curve a, b;
    cleed_curve_pair pair = {&a, &b, 1.};
    cleed_rfactor_result r;
    const cleed_curve empty = {0, NULL, NULL};
    const double values[] = {NAN, HUGE_VAL, -HUGE_VAL};

    if (make_curve(&a, 0., 1.) != 0 || make_curve(&b, 0., 1.) != 0) return 1;
    CLEED_TEST_ASSERT(cleed_rfactor(NULL, 1, NULL, &r) == CLEED_ERROR_ARGUMENT);
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 0, NULL, &r) == CLEED_ERROR_ARGUMENT);
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, NULL) == CLEED_ERROR_ARGUMENT);
    cleed_rfactor_defaults(NULL);

#define WRONG_OPTION(name, value)                                                       \
    do {                                                                                \
        cleed_rfactor_options o;                                                        \
        cleed_rfactor_defaults(&o);                                                     \
        o.name = value;                                                                 \
        CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, &o, &r) == CLEED_ERROR_ARGUMENT);     \
    } while (0)
    WRONG_OPTION(type, 0);
    WRONG_OPTION(type, 6);
    WRONG_OPTION(vi, 0.);
    WRONG_OPTION(vi, -4.);
    WRONG_OPTION(vi, 1001.);
    WRONG_OPTION(shift_first, -2e6);
    WRONG_OPTION(shift_last, 2e6);
    WRONG_OPTION(shift_step, 1001.);
    WRONG_OPTION(shift_first, 10.5);
    WRONG_OPTION(shift_step, 0.);
    WRONG_OPTION(shift_step, -0.5);
    WRONG_OPTION(shift_step, 1e-9);
    for (int i = 0; i < 3; i++) {
        WRONG_OPTION(vi, values[i]);
        WRONG_OPTION(shift_first, values[i]);
        WRONG_OPTION(shift_last, values[i]);
        WRONG_OPTION(shift_step, values[i]);
        pair.weight = values[i];
        CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_ARGUMENT);
        pair.weight = 1.;
        b.intensity[7] = values[i];
        CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_CURVE);
        b.intensity[7] = 1.;
        a.energy[60] = values[i];
        CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_CURVE);
        a.energy[60] = 130.;
    }
    pair.weight = 0.;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_ARGUMENT);
    pair.weight = 1.;

    pair.weight = 2e30;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_ARGUMENT);
    pair.weight = 1.;
    a.energy[60] = 1.1e6;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_CURVE);
    a.energy[60] = 9e5;                         /* too many steps of 0.5 eV */
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_ARGUMENT);
    a.energy[60] = 130.;
    b.intensity[7] = -2e30;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_CURVE);
    b.intensity[7] = 1.;

    a.energy[7] = a.energy[6];
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_CURVE);
    a.energy[7] = 77.;
    a.energy[0] = -9999.;                       /* the end of a list in crfac */
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_CURVE);
    a.energy[0] = 70.;
    a.n = 1;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_CURVE);
    a.n = N;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_OK);
    pair.theory = &empty;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_ARGUMENT);
    pair.theory = NULL;
    CLEED_TEST_ASSERT(cleed_rfactor(&pair, 1, NULL, &r) == CLEED_ERROR_ARGUMENT);
    cleed_curve_free(&a);
    cleed_curve_free(&b);
    return 0;
}

/* The beams h,k of a result file of cleed_nsym, added */
static int read_beams(cleed_curve *curve, const char *file, int n, const double (*beams)[2])
{
    static char line[65536];
    int columns = 0, wanted[64] = {0}, n_wanted = 0, points = 0;
    FILE *stream = fopen(file, "r");

    CLEED_TEST_ASSERT(stream != NULL);
    while (fgets(line, sizeof(line), stream) != NULL) {
        int number;
        double h, k;
        if (sscanf(line, "#en %d", &number) == 1) CLEED_TEST_ASSERT(cleed_curve_alloc(curve, (size_t)number) == CLEED_OK);
        else if (sscanf(line, "#bn %d", &columns) == 1) CLEED_TEST_ASSERT(columns <= 64);
        else if (sscanf(line, "#bi %d %lf %lf", &number, &h, &k) == 3) {
            for (int i = 0; i < n; i++) {
                if (fabs(beams[i][0] - h) + fabs(beams[i][1] - k) < 1e-3) {
                    wanted[number] = 1;
                    n_wanted++;
                }
            }
        }
        else if (line[0] != '#' && points < (int)curve->n) {
            char *text = line;
            curve->energy[points] = strtod(text, &text);
            for (int i = 0; i < columns; i++) {
                const double value = strtod(text, &text);
                if (wanted[i]) curve->intensity[points] += value;
            }
            points++;
        }
    }
    fclose(stream);
    CLEED_TEST_ASSERT(n_wanted == n && points == (int)curve->n);
    return 0;
}

/* The same as crfac for the example */
static int test_example(int argc, char *argv[])
{
    static const char *const files[5] = {"nicu_11.smo2", "nicu_10.fsm", "nicu_01.fsm", "nicu_02.fsm", "nicu_20.fsm"};
    static const double beams[6][2] = {{1, 1}, {2, -1}, {1, 0}, {0, 1}, {0, 2}, {2, 0}};
    static const char *const names[5] = {"rp", "r1", "r2", "rb", "rs"};
    cleed_curve experiment[5], theory[5];
    cleed_curve_pair pairs[5];

    for (int i = 0; i < 5; i++) {
        CLEED_TEST_ASSERT(cleed_curve_read(&experiment[i], files[i]) == CLEED_OK);
        if (read_beams(&theory[i], argv[1], i == 0 ? 2 : 1, i == 0 ? beams : beams + i + 1) != 0) return 1;
        pairs[i].experiment = &experiment[i];
        pairs[i].theory = &theory[i];
        pairs[i].weight = 1.;
    }
    for (int i = 2; i < argc; i++) {
        cleed_rfactor_options o;
        cleed_rfactor_result crfac, r;
        char name[3];

        CLEED_TEST_ASSERT(sscanf(argv[i], "%2s,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf", name, &o.vi, &o.shift_first, &o.shift_last,
                                 &o.shift_step, &crfac.value, &crfac.error, &crfac.shift, &crfac.range) == 9);
        for (o.type = 1; strcmp(names[o.type - 1], name) != 0; o.type++) CLEED_TEST_ASSERT(o.type < 5);
        CLEED_TEST_ASSERT(cleed_rfactor(pairs, 5, &o, &r) == CLEED_OK);
        printf("%s: %f, crfac: %f\n", argv[i], r.value, crfac.value);
        CLEED_TEST_ASSERT_NEAR(r.value, crfac.value, 2e-6);
        CLEED_TEST_ASSERT_NEAR(r.error, crfac.error, 2e-6);
        CLEED_TEST_ASSERT_NEAR(r.shift, crfac.shift, 0.006);
        CLEED_TEST_ASSERT_NEAR(r.range, crfac.range, 0.006);
        CLEED_TEST_ASSERT(r.curves == 5);
    }
    for (int i = 0; i < 5; i++) {
        cleed_curve_free(&experiment[i]);
        cleed_curve_free(&theory[i]);
    }
    printf("%d comparisons with crfac\n", argc - 2);
    return 0;
}

int main(int argc, char *argv[])
{
    if (test_curves() != 0 || test_files() != 0 || test_rfactor() != 0 || test_special_curves() != 0 || test_average() != 0
        || test_wrong_arguments() != 0)
        return 1;
    return test_example(argc, argv);
}
