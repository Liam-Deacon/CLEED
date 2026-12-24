/* Model of the program patt: input, spots and indices, without drawing.

   The spots are compared with those of patt_reference.py, which calculates them in another way. The input
   files in the arguments (examples) are tested with the Laue conditions. */
#include "pattern.h"
#include "test_support.h"
#include "patt_reference.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define N_REFERENCES ((int)(sizeof(references) / sizeof(references[0])))
#define INPUT "test_patt_pattern.tmp"

static pattern_t *read_text(const char *text)
{
    FILE *file;
    pattern_t *pat;

    if (cleed_test_write_text_file(INPUT, text) || (file = fopen(INPUT, "r")) == NULL) {
        return NULL;
    }
    pat = pattern_read(file, INPUT);
    fclose(file);
    remove(INPUT);
    return pat;
}

static int all_spots(const pattern_t *pat, spots_t *spots, size_t *begin)
{
    size_t i;

    spots_init(spots);
    if (pattern_substrate_spots(pat, spots)) {
        return 1;
    }
    for (i = 0; i < pat->n_domains; i++) {
        begin[i] = spots->n_spots;
        if (pattern_domain_spots(pat, i, spots)) {
            return 1;
        }
    }
    begin[pat->n_domains] = spots->n_spots;
    return 0;
}

/* Every spot of the reference exactly once, and no other */
static int test_reference(const reference_t *ref)
{
    pattern_t *pat = read_text(ref->input);
    spots_t spots;
    size_t begin[16], i;
    int j, *used;

    CLEED_TEST_ASSERT(pat != NULL && pat->n_domains < 15);
    CLEED_TEST_ASSERT(pat->n_titles == 1 && strcmp(pat->titles[0], ref->name) == 0);
    CLEED_TEST_ASSERT(all_spots(pat, &spots, begin) == 0);
    fprintf(stderr, "%s: %d spots, %d expected\n", ref->name, (int)spots.n_spots, ref->n_spots);
    CLEED_TEST_ASSERT((int)spots.n_spots == ref->n_spots);
    used = (int *)calloc(spots.n_spots, sizeof(int));
    CLEED_TEST_ASSERT(used != NULL);

    for (j = 0; j < ref->n_spots; j++) {
        const reference_spot_t *r = &ref->spots[j];
        size_t first = (r->type == 0) ? 0 : begin[r->domain];
        size_t end = (r->type == 0) ? ((pat->n_domains > 0) ? begin[0] : spots.n_spots) : begin[r->domain + 1];

        for (i = first; i < end; i++) {
            const spot_t *s = &spots.list[i];
            if (!used[i] && (int)s->type == r->type && fabs(s->x - r->x) < 2e-6 && fabs(s->y - r->y) < 2e-6) {
                break;
            }
        }
        if (i == end || strcmp(spots.list[i].label, r->label) != 0) {
            fprintf(stderr, "spot %d of %s: %g %g '%s', but '%s'\n", j, ref->name, r->x, r->y, r->label,
                    (i == end) ? "no spot there" : spots.list[i].label);
            return 1;
        }
        used[i] = 1;
    }
    free(used);
    spots_free(&spots);
    CLEED_TEST_ASSERT(spots.n_spots == 0 && spots.list == NULL);
    pattern_free(pat);
    return 0;
}

static int same(double a, double b)
{
    return fabs(a - b) < 1.e-12;
}

static double nearest(double value)
{
    return fabs(value - floor(value + 0.5));
}

/* The Laue conditions for all spots of a pattern: with the lattice vectors b1, b2 of the domain, the products
   with the positions are whole numbers, different for all spots. All of them in the circle are there. */
static int test_laue(const pattern_t *pat, const char *name)
{
    const double det_a = fabs(pat->a1[0] * pat->a2[1] - pat->a1[1] * pat->a2[0]);
    const double length = fmax(hypot(pat->a1[0], pat->a1[1]), hypot(pat->a2[0], pat->a2[1])) / det_a;
    const double reach = pat->radius * 1.001;
    size_t i_lattice, i;

    for (i_lattice = 0; i_lattice <= pat->n_domains; i_lattice++) {
        const pattern_domain_t *domain = (i_lattice > 0) ? &pat->domains[i_lattice - 1] : NULL;
        double b[2][2], det;
        spots_t spots;
        long most[2], n[2], n_expected = 0, n_found = 0;
        char *seen;
        int j;

        for (j = 0; j < 2; j++) {
            const double m1 = domain ? domain->M[j][0] : (j == 0), m2 = domain ? domain->M[j][1] : (j == 1);
            b[j][0] = m1 * pat->a1[0] + m2 * pat->a2[0];
            b[j][1] = m1 * pat->a1[1] + m2 * pat->a2[1];
            most[j] = (long)(hypot(b[j][0], b[j][1]) * reach * length) + 1;
        }
        spots_init(&spots);
        CLEED_TEST_ASSERT((domain ? pattern_domain_spots(pat, i_lattice - 1, &spots)
                                  : pattern_substrate_spots(pat, &spots)) == 0);
        seen = (char *)calloc((size_t)(2 * most[0] + 1) * (size_t)(2 * most[1] + 1), 1);
        CLEED_TEST_ASSERT(seen != NULL);

        for (i = 0; i < spots.n_spots; i++) {
            const spot_t *s = &spots.list[i];
            const double h = (s->x * pat->a1[0] + s->y * pat->a1[1]) * length;
            const double k = (s->x * pat->a2[0] + s->y * pat->a2[1]) * length;
            double p[2];

            CLEED_TEST_ASSERT(hypot(s->x, s->y) <= pat->radius * 1.0010001);
            CLEED_TEST_ASSERT_NEAR(s->h, h, 1e-6);
            CLEED_TEST_ASSERT_NEAR(s->k, k, 1e-6);
            if (s->type == SPOT_MULTIPLE) {
                CLEED_TEST_ASSERT(domain && !domain->commensurate && s->label[0] == '\0');
                continue;
            }
            n_found++;
            for (j = 0; j < 2; j++) {
                p[j] = (s->x * b[j][0] + s->y * b[j][1]) * length;
                CLEED_TEST_ASSERT(nearest(p[j]) < 1e-6);
                n[j] = (long)floor(p[j] + 0.5) + most[j];
                CLEED_TEST_ASSERT(n[j] >= 0 && n[j] <= 2 * most[j]);
            }
            CLEED_TEST_ASSERT(!seen[n[0] * (2 * most[1] + 1) + n[1]]);
            seen[n[0] * (2 * most[1] + 1) + n[1]] = 1;
            if (domain == NULL) {
                char label[SPOT_LABEL_SIZE];
                snprintf(label, sizeof(label), "%d,%d", (int)floor(h + 0.5), (int)floor(k + 0.5));
                CLEED_TEST_ASSERT(strcmp(label, s->label) == 0);
            } else if (domain->commensurate && s->label[0] != '\0') {
                int a, b1 = 1, c, d1 = 1;
                CLEED_TEST_ASSERT(sscanf(s->label, "%d/%d, %d/%d", &a, &b1, &c, &d1) == 4 ||
                                  (d1 = 1, sscanf(s->label, "%d/%d, %d", &a, &b1, &c) == 3) ||
                                  (b1 = d1 = 1, sscanf(s->label, "%d, %d/%d", &a, &c, &d1) == 3));
                CLEED_TEST_ASSERT(b1 > 0 && d1 > 0);
                CLEED_TEST_ASSERT_NEAR((double)a / b1, s->h, 1e-9);
                CLEED_TEST_ASSERT_NEAR((double)c / d1, s->k, 1e-9);
            } else if (s->label[0] == '\0') {
                CLEED_TEST_ASSERT(nearest(s->h) < 0.0051 && nearest(s->k) < 0.0051);
            }
        }

        det = b[0][0] * b[1][1] - b[0][1] * b[1][0];
        for (n[0] = -most[0]; n[0] <= most[0]; n[0]++) {
            for (n[1] = -most[1]; n[1] <= most[1]; n[1]++) {
                const double x = ((double)n[0] * b[1][1] - (double)n[1] * b[0][1]) / det / length;
                const double y = ((double)n[1] * b[0][0] - (double)n[0] * b[1][0]) / det / length;
                if (hypot(x, y) <= reach) {
                    n_expected++;
                }
            }
        }
        if (n_found != n_expected) {
            fprintf(stderr, "%s, domain %d: %ld spots instead of %ld\n", name, (int)i_lattice - 1, n_found, n_expected);
            return 1;
        }
        free(seen);
        spots_free(&spots);
    }
    return 0;
}

/* Real space vectors with three digits: the rotated and mirrored domains stay commensurate. */
static int test_rounded_vectors(void)
{
    pattern_t *pat = read_text("c\n1.00 -1.73\n1.00 1.73\n1.1\n5\n4 1\n1 5\nR 120\nR-120.0 back\nSy\nS x\n");
    int M[2][2] = {{4, 1}, {1, 5}}, i;

    CLEED_TEST_ASSERT(pat != NULL && pat->n_domains == 5);
    for (i = 0; i < 5; i++) {
        const pattern_domain_t *d = &pat->domains[i];
        CLEED_TEST_ASSERT(d->commensurate);
        CLEED_TEST_ASSERT(abs(d->M_int[0][0] * d->M_int[1][1] - d->M_int[0][1] * d->M_int[1][0]) == 19);
        CLEED_TEST_ASSERT(d->M[0][0] == d->M_int[0][0] && d->M[0][1] == d->M_int[0][1]);
        CLEED_TEST_ASSERT(d->M[1][0] == d->M_int[1][0] && d->M[1][1] == d->M_int[1][1]);
        /* R 120: a1 -> a2, a2 -> -a1 - a2.  Sy: a1 -> -a2, a2 -> -a1.  Sx: a1 -> a2, a2 -> a1 */
        if (i == 1) {
            const int N[2][2] = {{-M[0][1], M[0][0] - M[0][1]}, {-M[1][1], M[1][0] - M[1][1]}};
            CLEED_TEST_ASSERT(memcmp(N, d->M_int, sizeof(N)) == 0);
        } else if (i == 0 || i == 2) {
            CLEED_TEST_ASSERT(memcmp(M, d->M_int, sizeof(M)) == 0);
        } else if (i == 3) {
            const int N[2][2] = {{-M[0][1], -M[0][0]}, {-M[1][1], -M[1][0]}};
            CLEED_TEST_ASSERT(memcmp(N, d->M_int, sizeof(N)) == 0);
        } else {
            const int N[2][2] = {{-M[0][0], -M[0][1]}, {-M[1][0], -M[1][1]}};
            CLEED_TEST_ASSERT(memcmp(N, d->M_int, sizeof(N)) == 0);
        }
    }
    CLEED_TEST_ASSERT(test_laue(pat, "rounded vectors") == 0);
    pattern_free(pat);
    return 0;
}

/* With a large matrix the same vectors are not good enough: elements of the rotated matrix are not whole numbers
   any more. Positions and indices belong to that matrix, this is no commensurate domain. */
static int test_large_rounded_matrix(void)
{
    pattern_t *pat = read_text("1.00 -1.73\n1.00 1.73\n1.1\n3\n16 1\n1 17\nR120\nR-120\n");

    CLEED_TEST_ASSERT(pat != NULL);
    CLEED_TEST_ASSERT(pat->domains[0].commensurate && !pat->domains[1].commensurate && pat->domains[2].commensurate);
    CLEED_TEST_ASSERT_NEAR(pat->domains[1].M[0][0], -1.0184, 1e-3);
    CLEED_TEST_ASSERT_NEAR(pat->domains[1].M[0][1], 14.9917, 1e-3);
    CLEED_TEST_ASSERT(test_laue(pat, "large rounded matrix") == 0);
    pattern_free(pat);
    return 0;
}

typedef struct {
    double x, y;
    const char *label;
} place_t;

/* Superstructure spots (type 1) or those of multiple scattering (type 2) of the first domain: these places in
   any order, and no others. Places and indices are written here, they are not calculated. */
static int check_places(const char *input, int type, const place_t *places, int n_places)
{
    pattern_t *pat = read_text(input);
    spots_t spots;
    size_t i;
    int j, n = 0, found[40] = {0};

    CLEED_TEST_ASSERT(pat != NULL && n_places <= 40);
    spots_init(&spots);
    CLEED_TEST_ASSERT(pattern_domain_spots(pat, 0, &spots) == 0);
    for (i = 0; i < spots.n_spots; i++) {
        const spot_t *s = &spots.list[i];

        if ((int)s->type != type) {
            continue;
        }
        n++;
        for (j = 0; j < n_places; j++) {
            if (!found[j] && fabs(s->x - places[j].x) < 1e-9 && fabs(s->y - places[j].y) < 1e-9 &&
                strcmp(s->label, places[j].label) == 0) {
                break;
            }
        }
        if (j == n_places) {
            fprintf(stderr, "a spot too much: %g %g '%s' for\n%s", s->x, s->y, s->label, input);
            return 1;
        }
        found[j] = 1;
    }
    if (n != n_places) {
        fprintf(stderr, "%d spots of type %d instead of %d for\n%s", n, type, n_places, input);
        return 1;
    }
    spots_free(&spots);
    pattern_free(pat);
    return 0;
}

/* The index of the superstructure spot at this place, for a square lattice */
static int check_label(const char *matrix, double x, double y, const char *label)
{
    char input[100];
    pattern_t *pat;
    spots_t spots;
    size_t i;
    int n = 0;

    snprintf(input, sizeof(input), "1 0\n0 1\n1.1\n1\n%s", matrix);
    pat = read_text(input);
    CLEED_TEST_ASSERT(pat != NULL);
    spots_init(&spots);
    CLEED_TEST_ASSERT(pattern_domain_spots(pat, 0, &spots) == 0);
    for (i = 0; i < spots.n_spots; i++) {
        const spot_t *s = &spots.list[i];
        if (s->type == SPOT_SS && fabs(s->x - x) < 1e-9 && fabs(s->y - y) < 1e-9) {
            n++;
            CLEED_TEST_ASSERT(strcmp(s->label, label) == 0);
        }
    }
    CLEED_TEST_ASSERT(n == 1);
    spots_free(&spots);
    pattern_free(pat);
    return 0;
}

#define CHECK_PLACES(input, type, places) \
    CLEED_TEST_ASSERT(check_places(input, type, places, (int)(sizeof(places) / sizeof(places[0]))) == 0)

/* Cells for which places and indices can be found without a computer. The substrate is a square lattice with
   the length 1, therefore x and y are also the indices. */
static int test_fixed_places(void)
{
    static const place_t superstructure[] = {
        {0., 0., ""}, {0.8, 0., "0.80,0.00"}, {-0.8, 0., "-0.80,0.00"}, {0., 1., ""}, {0., -1., ""}
    };
    /* Reciprocal vectors (0.8, 0) and (0, 1). For 0.6, 0 the beam -1,0 and the vector (1.6, 0) are necessary,
       which is longer than the radius. The spots at 0,0 and 0.8,0 have two ways each. */
    static const place_t multiple[] = {
        {0.2, 0., ""}, {0.2, 1., ""}, {0.2, -1., ""}, {-0.6, 0., ""},
        {-0.2, 0., ""}, {-0.2, 1., ""}, {-0.2, -1., ""}, {0.6, 0., ""},
        {0., 0., ""}, {0.8, 0., ""}, {-0.8, 0., ""}, {0., -1., ""},
        {0., 0., ""}, {0.8, 0., ""}, {-0.8, 0., ""}, {0., 1., ""}
    };
    static const place_t square[] = {{0., 0., ""}, {1., 0., ""}, {-1., 0., ""}, {0., 1., ""}, {0., -1., ""}};
    static const place_t five[] = {{0., 0., ""}, {0.625, 0., "0.63,0.00"}, {-0.625, 0., "-0.63,0.00"}};
    static const place_t single[] = {{0., 0., ""}};
    static const place_t oblique_places[] = {
        {0., 0., ""}, {-0.5, 0.5, "-1/2, 1/2"}, {0.5, -0.5, "1/2, -1/2"}, {0.5, 0.5, "1/2, 1/2"},
        {-0.5, -0.5, "-1/2, -1/2"}, {1., 0., ""}, {-1., 0., ""}, {0., 1., ""}, {0., -1., ""}
    };

    CHECK_PLACES("1 0\n0 1\n1.1\n1\n1.25 0\n0 1\n", 1, superstructure);
    CHECK_PLACES("1 0\n0 1\n1.1\n1\n1.25 0\n0 1\n", 2, multiple);
    CHECK_PLACES("1 0\n0 1\n0.9\n1\n1.6 0\n0 1\n", 1, five);      /* 5 as the third digit */
    /* an index which is a whole number after rounding is not written: 3 / 2.98567 = 1.0048, 3 / 2.98448 = 1.0052 */
    CHECK_PLACES("1 0\n0 1\n0.9\n1\n0.98656 0\n0 1\n", 1, single);
    CLEED_TEST_ASSERT(check_label("2.98567 0\n0 1\n", 3. / 2.98567, 0., "") == 0);
    CLEED_TEST_ASSERT(check_label("2.98448 0\n0 1\n", 3. / 2.98448, 0., "1.01,0.00") == 0);
    CLEED_TEST_ASSERT(check_label("1 0\n0 2.98567\n", 0., -3. / 2.98567, "") == 0);
    CLEED_TEST_ASSERT(check_label("1 0\n0 2.98448\n", 0., -3. / 2.98448, "0.00,-1.01") == 0);
    CHECK_PLACES("1 0\n0 1\n1.1\n1\n1 1\n-1 1\n", 1, oblique_places);
    CLEED_TEST_ASSERT(check_places("1 0\n0 1\n1.1\n1\n1 1\n-1 1\n", 2, NULL, 0) == 0);    /* commensurate */
    /* The matrix is rounded to (1 1 / 100 101) with the determinant 1. With 1.009 there would be a spot at
       0.524, 0.471 with the index of 1,0. */
    CHECK_PLACES("1 0\n0 1\n1.2\n1\n1.009 1\n100 101\n", 1, square);
    return 0;
}

/* The edge of the screen: spots which are up to 0.1 % outside are drawn. */
static int test_cutoff(void)
{
    static const struct {
        const char *input;
        int substrate, superstructure, multiple;
    } tests[] = {
        {"1 0\n0 1\n1\n1\n2 0\n0 1\n", 5, 7, 0},         /* 1,0 and 0,1 are on the circle */
        {"1 0\n0 1\n0.9995\n1\n2 0\n0 1\n", 5, 7, 0},    /* 0.05 % outside */
        {"1 0\n0 1\n0.9991\n1\n2 0\n0 1\n", 5, 7, 0},    /* 0.09 % */
        {"1 0\n0 1\n0.9989\n1\n2 0\n0 1\n", 1, 3, 0},    /* 0.11 % */
        {"1 0\n0 1\n0.4996\n1\n2 0\n0 1\n", 1, 3, 0},    /* 1/2,0 is 0.08 % outside */
        {"1 0\n0 1\n0.4994\n1\n2 0\n0 1\n", 1, 1, 0},    /* 0.12 % */
        {"1 0\n0 1\n1.0190\n1\n1.25 0\n0 1\n", 5, 5, 16}, /* 0.2,1 of multiple scattering: 0.08 % outside */
        {"1 0\n0 1\n1.0185\n1\n1.25 0\n0 1\n", 5, 5, 12}, /* 0.13 % */
        {"1 0\n0 1\n0.9995\n1\n1.25 0\n0 1\n", 5, 5, 12}, /* the beams 1,0 and 0,1 are 0.05 % outside */
        {"1 0\n0 1\n0.9985\n1\n1.25 0\n0 1\n", 1, 3, 0}   /* 0.15 %: without these beams nothing */
    };
    size_t i, j;

    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        pattern_t *pat = read_text(tests[i].input);
        int n[3] = {0, 0, 0};
        spots_t spots;

        CLEED_TEST_ASSERT(pat != NULL);
        spots_init(&spots);
        CLEED_TEST_ASSERT(pattern_substrate_spots(pat, &spots) == 0 && pattern_domain_spots(pat, 0, &spots) == 0);
        for (j = 0; j < spots.n_spots; j++) {
            n[spots.list[j].type]++;
        }
        fprintf(stderr, "cutoff %d: %d %d %d spots\n", (int)i, n[0], n[1], n[2]);
        CLEED_TEST_ASSERT(n[0] == tests[i].substrate && n[1] == tests[i].superstructure && n[2] == tests[i].multiple);
        spots_free(&spots);
        pattern_free(pat);
    }
    return 0;
}

/* A figure with a larger radius has the same spots in the smaller circle, as long as it has no other beams of the
   substrate: 1.35 is smaller than the distance of 1,1. Vectors of the superstructure do not need to be in the circle.
   With still more beams there are only additional spots of multiple scattering. */
static int test_radius(void)
{
    static const char *const domains[] = {"1.25 0\n0 1\n", "0.924 0.116\n0.116 0.924\n", "1.1 1.1\n1.1 -1.1\n",
                                          "2.3 0\n1.1 1.7\n", "3 1\n-1 3\n"};
    static const double radii[] = {1.05, 1.35, 2.2};
    size_t i, j, k;

    for (i = 0; i < sizeof(domains) / sizeof(domains[0]); i++) {
        spots_t spots[3];

        for (k = 0; k < 3; k++) {
            char input[200];
            pattern_t *pat;

            snprintf(input, sizeof(input), "1 0\n0 1\n%g\n1\n%s", radii[k], domains[i]);
            pat = read_text(input);
            CLEED_TEST_ASSERT(pat != NULL);
            spots_init(&spots[k]);
            CLEED_TEST_ASSERT(pattern_domain_spots(pat, 0, &spots[k]) == 0);
            pattern_free(pat);
        }
        for (k = 1; k < 3; k++) {
            size_t n_small = 0, n_large = 0;

            for (j = 0; j < spots[k].n_spots; j++) {
                const spot_t *s = &spots[k].list[j];
                n_large += (hypot(s->x, s->y) <= radii[0] * 1.001 && (k == 1 || s->type == SPOT_SS));
            }
            for (j = 0; j < spots[0].n_spots; j++) { /* the same number of spots at each place */
                const spot_t *s = &spots[0].list[j];
                size_t l, n[2] = {0, 0};

                n_small += (k == 1 || s->type == SPOT_SS);
                for (l = 0; l < spots[0].n_spots; l++) {
                    n[0] += (fabs(spots[0].list[l].x - s->x) + fabs(spots[0].list[l].y - s->y) < 1e-9);
                }
                for (l = 0; l < spots[k].n_spots; l++) {
                    n[1] += (fabs(spots[k].list[l].x - s->x) + fabs(spots[k].list[l].y - s->y) < 1e-9);
                }
                CLEED_TEST_ASSERT(k == 1 ? n[0] == n[1] : n[0] <= n[1]);
            }
            fprintf(stderr, "domain %d: %d and %d spots in the circle\n", (int)i, (int)n_small, (int)n_large);
            CLEED_TEST_ASSERT(n_small == n_large && n_small > 0);
        }
        for (k = 0; k < 3; k++) {
            spots_free(&spots[k]);
        }
    }
    return 0;
}

/* Which domains have a spot at the same place? */
static int test_same_place(void)
{
    /* rows: spots of this pattern, columns: domains (2 0 / 0 1), rotated by 90 degrees, (2 0 / 0 2),
       (1.25 0 / 0 1), (2 0.013 / 0 1) */
    static const double places[][2] = {{0., 0.}, {0.5, 0.}, {0., 0.5}, {0.5, 0.5}, {0.8, 0.}, {0., 1.}, {0., 2.},
                                      {0.8004, 0.}, {0.8015, 0.}};    /* 0.1 % of the radius: 0.0011 */
    static const int expected[][5] = {{1, 1, 1, 1, 1}, {1, 0, 1, 0, 1}, {0, 1, 1, 0, 0}, {0, 0, 1, 0, 0},
                                      {0, 0, 0, 1, 0}, {1, 1, 1, 1, 0}, {0, 0, 0, 0, 0},
                                      {0, 0, 0, 1, 0}, {0, 0, 0, 0, 0}};
    pattern_t *pat = read_text("1 0\n0 1\n1.1\n5\n2 0\n0 1\nR90\n2 0\n0 2\n1.25 0\n0 1\n2 0.013\n0 1\n");
    spot_t spot;
    size_t i, j;

    CLEED_TEST_ASSERT(pat != NULL);
    memset(&spot, 0, sizeof(spot));
    for (i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
        spot.x = spot.h = places[i][0];
        spot.y = spot.k = places[i][1];
        for (j = 0; j < 5; j++) {
            if (pattern_domain_has(pat, j, &spot) != expected[i][j]) {
                fprintf(stderr, "spot %g %g of domain %d\n", spot.x, spot.y, (int)j);
                return 1;
            }
        }
    }
    pattern_free(pat);
    return 0;
}

/* Is a slightly different matrix or rotation taken for a commensurate one? */
static int test_nearly_commensurate(void)
{
    static const struct {
        const char *input;
        int commensurate;
    } tests[] = {
        {"1 0\n0 1\n1\n1\n1.96 0\n0 2\n", 0},      {"1 0\n0 1\n1\n1\n2.001 0\n0 2\n", 1},
        {"1 0\n0 1\n1\n1\n1 0\n0.95 2\n", 0},      {"1 0\n0 1\n1\n2\n1 0\n0 1\nR2\n", 0},
        {"1 0\n0 1\n1\n1\n1 1\n1 1.005\n", 0}, /* the determinant would be zero */
        {"1 0\n0 1\n1\n1\n2 0\n0 2.3\n", 0},       {"1 0\n0 1\n10\n1\n2 0\n0 2\n", 1},
        {"1 0\n0 1\n1\n2\n2 0\n0 2\nR90\n", 1},    {"1 0\n0 1\n1\n2\n2 0\n0 2\nR45\n", 0},
        {"1 0\n0 1\n1\n2\n2 1\n-1 2\nR36.87\n", 1}, /* (r5 x r5) and its mirror image */
        {"1 0\n0 1\n1\n2\n2 1\n-1 2\nR53.13\n", 0},
        {"1 0\n0 1\n1\n1\n2.0098 0\n0 -2\n", 1},   {"1 0\n0 1\n1\n1\n2.0102 0\n0 -2\n", 0},
        {"1 0\n0 1\n1\n1\n2 0\n0 -1.9902\n", 1},   {"1 0\n0 1\n1\n1\n2 0\n0 -1.9898\n", 0},
        /* an incommensurate domain, and a commensurate one after it: a square with the side 1, turned by 45 degrees */
        {"1 0\n0 1\n1\n2\n0.7071 0.7071\n-0.7071 0.7071\nR45\n", 1},
        {"1 0\n0 1\n1\n2\n0.7071 0.7071\n-0.7071 0.7071\nR90\n", 0},
        {"1 0\n0 1\n1\n2\n1.25 0\n0 1\nSx\n", 0}
    };
    size_t i;

    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        pattern_t *pat = read_text(tests[i].input);
        CLEED_TEST_ASSERT(pat != NULL);
        fprintf(stderr, "input %d\n", (int)i);
        CLEED_TEST_ASSERT(pat->domains[pat->n_domains - 1].commensurate == tests[i].commensurate);
        pattern_free(pat);
    }
    return 0;
}

/* What is allowed in input files */
static int test_format(void)
{
    pattern_t *pat = read_text("\357\273\277# comment\r\n\r\n c  first title \r\n#\nc\nc third\n"
                               "  2. .5e0 7 8 a1\r\n+1.0\t-3 a2\n# c no title\n\n1.5#radius\n1.0 domain\n -2 0 M\n  0 +2\n"
                               "3 0\n");
    double g[2][2];

    CLEED_TEST_ASSERT(pat != NULL);
    CLEED_TEST_ASSERT(pat->n_titles == 3 && strcmp(pat->titles[0], "first title") == 0);
    CLEED_TEST_ASSERT(strcmp(pat->titles[1], "") == 0 && strcmp(pat->titles[2], "third") == 0);
    CLEED_TEST_ASSERT(same(pat->a1[0], 2.) && same(pat->a1[1], 0.5) && same(pat->a2[0], 1.) && same(pat->a2[1], -3.));
    CLEED_TEST_ASSERT(same(pat->radius, 1.5) && pat->n_domains == 1);
    CLEED_TEST_ASSERT(same(pat->domains[0].M[0][0], -2.) && same(pat->domains[0].M[1][1], 2.));

    /* a1* is perpendicular to a2 and on the side of a1, the longest one has the length 1 */
    pattern_substrate_vectors(pat, g);
    CLEED_TEST_ASSERT_NEAR(g[0][0] * pat->a2[0] + g[0][1] * pat->a2[1], 0., 1e-12);
    CLEED_TEST_ASSERT_NEAR(g[1][0] * pat->a1[0] + g[1][1] * pat->a1[1], 0., 1e-12);
    CLEED_TEST_ASSERT(g[0][0] * pat->a1[0] + g[0][1] * pat->a1[1] > 0.);
    CLEED_TEST_ASSERT(g[1][0] * pat->a2[0] + g[1][1] * pat->a2[1] > 0.);
    CLEED_TEST_ASSERT_NEAR(hypot(g[0][0], g[0][1]), 1., 1e-12);
    pattern_domain_vectors(pat, 0, g);
    CLEED_TEST_ASSERT_NEAR(hypot(g[0][0], g[0][1]), 0.5, 1e-12);
    CLEED_TEST_ASSERT(g[0][0] * pat->a1[0] + g[0][1] * pat->a1[1] < 0.);
    pattern_free(pat);
    pattern_free(NULL);
    return 0;
}

/* Wrong input is noticed. */
static int test_wrong_input(void)
{
    static const char *const inputs[] = {
        "",
        "# only a comment\n",
        "c title\n",
        "title\n1 0\n0 1\n1\n0\n",
        "1\n0 1\n1\n0\n",
        "1 x\n0 1\n1\n0\n",
        "1 0,5\n0 1\n1\n0\n",
        "1 0\n",
        "1 0\n0 1.d0\n1\n0\n",
        "1 0\n0 0\n1\n0\n",
        "1 2\n2 4\n1\n0\n",
        "2 1\n4 2\n1\n0\n",
        "3 -1\n-1.5 0.5\n1\n0\n",
        "0 3\n0 1\n1\n0\n",
        "3 0\n1 0\n1\n0\n",
        "1 0\n1 1e-9\n1\n0\n",
        "1000 0\n1000 1e-4\n1\n0\n",
        "1 nan\n0 1\n1\n0\n",
        "1 0\n0 1\n0\n0\n",
        "1 0\n0 1\n-1\n0\n",
        "1 0\n0 1\n0.0099\n0\n",
        "1 0\n0 1\n1.1e-306\n0\n",
        "1 0\n0 1\nr\n0\n",
        "1 0\n0 1\n1e4\n0\n",                  /* too many spots */
        "1 0\n0 1\n1\n",
        "1 0\n0 1\n1\n-1\n",
        "1 0\n0 1\n1\n1.5\n1 0\n0 1\n",
        "1 0\n0 1\n1\n1e30\n1 0\n0 1\n",
        "1 0\n0 1\n1\n1\n",
        "1 0\n0 1\n1\n1\n1 0\n",
        "1 0\n0 1\n1\n1\n1 0\nR90\n",
        "1 0\n0 1\n1\n1\n1\n0 1\n",
        "1 0\n0 1\n1\n1\n1 0\n2 0\n",
        "1 0\n0 1\n1\n1\n1e5 0\n0 1\n",
        "300000 0\n0 1\n0.4\n0\n", /* 240001 lines with a single spot */
        "0 1\n300000 0\n0.4\n0\n",
        "1 0\n0 1\n260\n0\n",
        "1 0\n0 1\n1\n1\n1000 0\n0 1000\n",    /* too many spots */
        "1 0\n0 1\n10\n1\n1.5 0\n0 1.5\n",     /* too many spots of multiple scattering */
        "1 0\n100 1\n1\n2\n1 0\n0 1\nR90\n",  /* the rotated matrix is too large */
        "1 0\n0 1\n1\n1\nR90\n",
        "1 0\n0 1\n1\n1\nSx\n",
        "1 0\n0 1\n1\n2\n1 0\n0 1\n",
        "1 0\n0 1\n1\n2\n1 0\n0 1\nR\n",
        "1 0\n0 1\n1\n2\n1 0\n0 1\nR9O\n",
        "1 0\n0 1\n1\n2\n1 0\n0 1\nS\n",
        "1 0\n0 1\n1\n2\n1 0\n0 1\nSz\n",
        "1 0\n0 1\n1\n2\n1 0\n0 1\nSxy\n",
        "1 0\n0 1\n1\n2\n1 0\n0 1\nr90\n",
    };
    static const struct {
        const char *radius_and_matrix; /* square lattice, then the matrix is rotated */
        int accepted, refused; /* numbers of domains */
    } limits[] = {
        {"0.99\n%d\n100 0\n0 100\n", 6, 7},           /* about 30800 spots for each domain */
        {"1\n%d\n10000 0\n0 0.0001\n", 0, 40},        /* a line of spots: the area is the one of a single spot */
        {"1\n%d\n1 0\n0 1\n", 39999, 40000},          /* 5 spots for each domain, and 5 of the substrate */
        {"10\n%d\n1.2 0\n0 1.2\n", 1, 2}              /* multiple scattering: 317 beams, about 452 vectors */
    };
    char *text = (char *)malloc(300000);
    FILE *file;
    size_t i;

    for (i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        pattern_t *pat = read_text(inputs[i]);
        if (pat != NULL) {
            fprintf(stderr, "wrong input was accepted:\n%s", inputs[i]);
            return 1;
        }
    }

    /* the limit is for all domains together */
    CLEED_TEST_ASSERT(text != NULL);
    for (i = 0; i < 2 * sizeof(limits) / sizeof(limits[0]); i++) {
        const int n = (i % 2 == 0) ? limits[i / 2].accepted : limits[i / 2].refused;
        pattern_t *pat;
        int j;

        if (n == 0) {
            continue;
        }
        strcpy(text, "1 0\n0 1\n");
        snprintf(text + 8, 100, limits[i / 2].radius_and_matrix, n);
        file = fopen(INPUT, "w");
        CLEED_TEST_ASSERT(file != NULL && fputs(text, file) >= 0);
        for (j = 1; j < n; j++) {
            fputs("R90\n", file);
        }
        fclose(file);
        file = fopen(INPUT, "r");
        CLEED_TEST_ASSERT(file != NULL);
        pat = pattern_read(file, INPUT);
        fclose(file);
        fprintf(stderr, "limit %d with %d domains: %s\n", (int)i / 2, n, pat != NULL ? "accepted" : "refused");
        CLEED_TEST_ASSERT((pat != NULL) == (i % 2 == 0));
        pattern_free(pat);
    }

    /* long lines: only comments */
    memset(text, 'x', 2000);
    strcpy(text + 2000, "\n1 0\n0 1\n1\n0\n");
    text[0] = 'c';
    CLEED_TEST_ASSERT(read_text(text) == NULL);
    text[0] = '#';
    {
        pattern_t *pat = read_text(text);
        CLEED_TEST_ASSERT(pat != NULL && pat->n_domains == 0);
        pattern_free(pat);
    }
    /* the longest line has 1023 characters */
    text[0] = 'c';
    strcpy(text + 1023, "\n1 0\n0 1\n1\n0\n");
    {
        pattern_t *pat = read_text(text);
        CLEED_TEST_ASSERT(pat != NULL && pat->n_titles == 1 && strlen(pat->titles[0]) == 1022);
        pattern_free(pat);
    }
    text[1023] = 'x';
    strcpy(text + 1024, "\n1 0\n0 1\n1\n0\n");
    CLEED_TEST_ASSERT(read_text(text) == NULL);
    free(text);

    /* binary data */
    file = fopen(INPUT, "wb");
    CLEED_TEST_ASSERT(file != NULL);
    fwrite("1 0\0 0\n0 1\n1\n0\n", 1, 15, file);
    fclose(file);
    file = fopen(INPUT, "r");
    CLEED_TEST_ASSERT(file != NULL && pattern_read(file, INPUT) == NULL);
    fclose(file);
    remove(INPUT);
    return 0;
}

int main(int argc, char *argv[])
{
    int i;

    for (i = 0; i < N_REFERENCES; i++) {
        if (test_reference(&references[i])) {
            return 1;
        }
    }
    if (test_rounded_vectors() || test_large_rounded_matrix() || test_fixed_places() || test_cutoff() || test_radius() ||
        test_same_place() || test_nearly_commensurate() || test_format() || test_wrong_input()) {
        return 1;
    }
    for (i = 1; i < argc; i++) {
        FILE *file = fopen(argv[i], "r");
        pattern_t *pat;

        CLEED_TEST_ASSERT(file != NULL);
        pat = pattern_read(file, argv[i]);
        fclose(file);
        if (pat == NULL || test_laue(pat, argv[i])) {
            fprintf(stderr, "error for %s\n", argv[i]);
            return 1;
        }
        pattern_free(pat);
    }
    return 0;
}
