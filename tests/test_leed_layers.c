/*
 * Which atoms are put into one layer: leed_inp_bul_layer, leed_inp_overlayer and the same
 * functions of cleed_sym. Atoms which are closer in height than LAYER_DIST (1.5 A) must be
 * in one composite layer. If the bulk has no larger distance, it is split at its largest
 * distances. The positions of the atoms must not change.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "leed.h"
#include "leed_def.h"
#include "leed_func.h"

#include "test_support.h"

#define MAX_ATOMS 6

typedef struct {
    const char *name;
    int n;
    double z[MAX_ATOMS];         /* angstrom, highest atom first for the bulk, lowest first for the overlayer */
    double height;               /* of the bulk unit cell */
    int n_layers;                /* periodic ones for the bulk */
    int n_atoms[MAX_ATOMS];      /* in each layer in this order, but the bulk can begin with any layer */
} layers_case_t;

static const layers_case_t bulk_cases[] = {
    {"one atom", 1, {0.0}, 2.0, 1, {1}},
    {"one atom, small distance", 1, {0.0}, 1.0, 1, {1}},
    {"fcc(110) with two atoms", 2, {0.0, -1.25}, 2.5, 2, {1, 1}},
    {"wide and narrow", 2, {0.0, -0.6}, 2.6, 1, {2}},
    {"narrow distance to the next cell", 2, {0.0, -2.0}, 2.6, 1, {2}},
    {"1.45 A is narrow", 3, {0.0, -1.45, -3.1}, 4.75, 2, {2, 1}},
    {"1.55 A is wide", 3, {0.0, -1.55, -3.2}, 4.85, 3, {1, 1, 1}},
    {"two narrow distances, 1.3 A between the cells", 2, {0.0, -0.95}, 2.25, 1, {2}},
    {"two narrow distances, 1.3 A in the cell", 2, {0.0, -1.3}, 2.25, 1, {2}},
    {"narrow distances 1.0, 1.3, 1.25 A", 3, {0.0, -1.0, -2.3}, 3.55, 2, {2, 1}},
    {"narrow distances 1.3, 1.25, 1.0 A", 3, {0.0, -1.3, -2.55}, 3.55, 2, {1, 2}},
    {"double layers", 4, {0.0, -0.95, -2.95, -3.9}, 5.9, 2, {2, 2}},
    {"double layer in two cells", 4, {0.0, -2.0, -2.95, -4.95}, 5.9, 2, {2, 2}},
    /* the same crystal must be split in the same way, wherever its unit cell begins */
    {"just narrow in the cell", 2, {0.0, -1.4985}, 3.5985, 1, {2}},
    {"just narrow to the next cell", 2, {0.0, -2.1}, 3.5985, 1, {2}},
    {"just wide in the cell", 2, {0.0, -1.5015}, 3.6015, 2, {1, 1}},
    {"just wide to the next cell", 2, {0.0, -2.1}, 3.6015, 2, {1, 1}},
    {"equal to the limit in the cell", 2, {0.0, -LAYER_DIST * BOHR}, 2.1 + LAYER_DIST * BOHR, 2, {1, 1}},
    {"equal to the limit to the next cell", 2, {0.0, -2.1}, 2.1 + LAYER_DIST * BOHR, 2, {1, 1}},
    {"equal to the smallest limit", 1, {0.0}, MIN_DIST * BOHR, 1, {1}},
    {"all distances equal to the smallest limit", 3, {0.0, -MIN_DIST * BOHR, -2 * MIN_DIST * BOHR}, 3 * MIN_DIST * BOHR, 3, {1, 1, 1}},
    {"90 % of the largest distance in the cell", 2, {0.0, -1.08}, 2.28, 2, {1, 1}},
    {"90 % of the largest distance to the next cell", 2, {0.0, -1.2}, 2.28, 2, {1, 1}},
    {"89 % of the largest distance in the cell", 2, {0.0, -1.07}, 2.27, 1, {2}},
    {"89 % of the largest distance to the next cell", 2, {0.0, -1.2}, 2.27, 1, {2}},
    {"rounded numbers of a uniform crystal", 3, {0.0, -1.24, -2.49}, 3.73, 3, {1, 1, 1}},
};

static const layers_case_t over_cases[] = {
    {"one atom", 1, {1.0}, 0.0, 1, {1}},
    {"narrow", 2, {0.3, 1.75}, 0.0, 1, {2}},
    {"wide", 2, {-0.2, 1.35}, 0.0, 2, {1, 1}},
    {"chain of narrow distances", 4, {0.0, 1.2, 2.4, 3.6}, 0.0, 1, {4}},
    {"molecule on two layers", 5, {0.0, 2.0, 2.1, 4.1, 5.2}, 0.0, 3, {1, 2, 2}},
    {"just narrow", 2, {0.0, 1.4985}, 0.0, 1, {2}},
    {"just wide", 2, {0.0, 1.5015}, 0.0, 2, {1, 1}},
    {"equal to the limit", 2, {0.0, LAYER_DIST * BOHR}, 0.0, 2, {1, 1}},
};

/* Warning if the overlayer is too close to the bulk */
typedef struct {
    double gap[2];               /* distances of the layers in the bulk, angstrom */
    double border;               /* distance of the overlayer */
    int warning;                 /* 1: overlayer too close, 2: all distances in the bulk are small, 3: both */
} border_case_t;

static const border_case_t border_cases[] = {
    {{1.55, 1.55}, 1.55, 0}, {{1.55, 1.55}, 1.5015, 0}, {{1.55, 1.55}, 1.4985, 1}, {{1.55, 1.55}, 1.40, 1},
    {{1.25, 1.25}, 1.13, 0}, {{1.25, 1.25}, 1.12, 1}, {{1.40, 1.55}, 1.40, 1}, {{1.55, 1.40}, 1.40, 1},
    {{2.0, 1.2}, 1.3, 1}, {{1.2, 2.0}, 1.3, 1}, {{2.0, 2.0}, 1.5, 0}, {{2.0, 2.0}, -1.0, 1}, {{2.0, 2.0}, -1.8, 1},
    {{1.11, 0.9}, 1.11, 0}, {{0.9, 1.11}, 1.11, 0}, {{1.09, 0.9}, 1.09, 2}, {{0.85, 0.85}, 0.80, 2}, {{0.85, 0.85}, 0.79, 3},
};

static double x_of(int i) { return 0.4 * i; }
static double y_of(int i) { return 0.7 * i; }

/* distance of two points on the square lattice with 5 A, for the bulk also in other unit cells */
static double distance(const double *p, const double *q, const double *a3)
{
    double d[3];
    int k;

    for (k = 0; k < 3; k++) d[k] = p[k] - q[k];
    if (a3 != NULL) {
        const double cells = floor(d[2] / a3[2] + 0.5);
        for (k = 0; k < 3; k++) d[k] -= cells * a3[k];
    }
    d[0] -= 5.0 * floor(d[0] / 5.0 + 0.5);
    d[1] -= 5.0 * floor(d[1] / 5.0 + 0.5);
    return sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

static int check(const layers_case_t *c, int bulk, int symmetric)
{
    const double a3[3] = {1.1, 0.6, -c->height};
    leed_atom_t *list = (leed_atom_t *)calloc((size_t)c->n + 2, sizeof(leed_atom_t));
    leed_cryst_t crystal;
    real vector[4] = {0.0};
    double place[MAX_ATOMS][3], next[3] = {0.0, 0.0, 0.0};
    int numbers[MAX_ATOMS] = {0}, found[MAX_ATOMS] = {0};
    int i, k, n, n_layers, last, fits = 0;

    CLEED_TEST_ASSERT(list != NULL);
    memset(&crystal, 0, sizeof(crystal));
    crystal.a[1] = crystal.a[4] = crystal.b[1] = crystal.b[4] = 5.0 / BOHR;
    crystal.natoms = c->n;
    crystal.n_rot = 1;
    for (i = 0; i < c->n; i++) {
        list[i].type = i;
        list[i].pos[1] = x_of(i) / BOHR;
        list[i].pos[2] = y_of(i) / BOHR;
        list[i].pos[3] = c->z[i] / BOHR;
    }
    list[c->n].type = I_END_OF_LIST;
    for (k = 0; k < 3; k++) vector[k + 1] = a3[k] / BOHR;

    printf("%s%s, %s\n", bulk ? "bulk" : "overlayer", symmetric ? " (sym)" : "", c->name);
    if (bulk) n_layers = symmetric ? leed_leed_inp_bul_layer_sym(&crystal, list, vector) : leed_inp_bul_layer(&crystal, list, vector);
    else n_layers = symmetric ? leed_inp_overlayer_sym(&crystal, list) : leed_inp_overlayer(&crystal, list);
    free(list);
    CLEED_TEST_ASSERT(n_layers > 0 && n_layers <= c->n && n_layers == crystal.nlayers);

    /* a layer which crosses the border of the unit cell is there twice: complete at the lower side, and its atoms
     * of the highest cell above all others. This highest layer is not periodic. */
    last = n_layers - 1;
    if (bulk && !crystal.layers[last].periodic) last--;
    CLEED_TEST_ASSERT(last + 1 == c->n_layers);
    for (n = 0; n <= last; n++) numbers[bulk ? last - n : n] = crystal.layers[n].natoms;
    for (k = 0; k < (bulk ? c->n_layers : 1); k++) {
        for (i = 0; i <= last && numbers[i] == c->n_atoms[(i + k) % c->n_layers]; i++) ;
        fits |= i > last;
    }
    CLEED_TEST_ASSERT(fits);

    /* Origins of the layers. z of the atoms is relative to the highest atom of a bulk layer and to the lowest atom of
     * an overlayer. z of the vectors is the distance between the nearest atoms of two layers. */
    if (bulk) {
        for (n = last; n >= 0; n--) {  /* down through one unit cell, from the highest periodic layer */
            const leed_layer_t *layer = crystal.layers + n;
            double thickness = 0.0;
            if (n == last) for (k = 0; k < 3; k++) next[k] = -layer->vec_to_next[k + 1] * BOHR;
            if (n == last && last < n_layers - 1) {  /* below the layer which is not periodic */
                const leed_layer_t *top = layer + 1;
                for (i = 0; i < top->natoms; i++) thickness = fmax(thickness, -top->atoms[i].pos[3] * BOHR);
                for (k = 0; k < 3; k++) {
                    place[n + 1][k] = -top->vec_to_next[k + 1] * BOHR;
                    next[k] += place[n + 1][k] - (k == 2 ? thickness : 0.0);
                }
                thickness = 0.0;
            }
            for (i = 0; i < layer->natoms; i++) thickness = fmax(thickness, -layer->atoms[i].pos[3] * BOHR);
            for (k = 0; k < 3; k++) {
                place[n][k] = next[k];
                next[k] -= layer->vec_from_last[k + 1] * BOHR + (k == 2 ? thickness : 0.0);
            }
        }
        for (k = 0; k < 3; k++) next[k] -= place[last][k];
        CLEED_TEST_ASSERT(distance(next, a3, NULL) < 1e-6);
    } else {
        for (n = 0; n < n_layers; n++) {
            const leed_layer_t *layer = crystal.layers + n;
            for (k = 0; k < 3; k++) next[k] = place[n][k] = next[k] + layer->vec_from_last[k + 1] * BOHR;
            next[2] += layer->atoms[layer->natoms - 1].pos[3] * BOHR;
        }
    }
    for (n = 0; n < n_layers; n++) {
        for (i = 0; i < crystal.layers[n].natoms; i++) {
            const leed_atom_t *atom = crystal.layers[n].atoms + i;
            double is[3], expected[3];
            CLEED_TEST_ASSERT(atom->type >= 0 && atom->type < c->n);
            for (k = 0; k < 3; k++) is[k] = place[n][k] + atom->pos[k + 1] * BOHR;
            expected[0] = x_of(atom->type); expected[1] = y_of(atom->type); expected[2] = c->z[atom->type];
            CLEED_TEST_ASSERT(distance(is, expected, bulk ? a3 : NULL) < 1e-6);
            if (n <= last) found[atom->type]++;
        }
        free(crystal.layers[n].atoms);
    }
    for (i = 0; i < c->n; i++) CLEED_TEST_ASSERT(found[i] == 1);
    free(crystal.layers);
    return 0;
}

/* The warning goes to stderr, which is a file here. So failures are written to stdout. */
static int check_border(const border_case_t *c)
{
    static const char name[] = "leed_layers_warning.txt";
    leed_layer_t layers[2], over;
    leed_cryst_t bulk, overlayer;
    char text[1000] = "", place[100];
    FILE *file;
    size_t n;
    real distance;
    int warning;

    memset(layers, 0, sizeof(layers));
    memset(&over, 0, sizeof(over));
    memset(&bulk, 0, sizeof(bulk));
    memset(&overlayer, 0, sizeof(overlayer));
    bulk.layers = layers;
    bulk.nlayers = 2;
    layers[0].vec_from_last[3] = c->gap[0] / BOHR;
    layers[0].vec_to_next[3] = layers[1].vec_from_last[3] = c->gap[1] / BOHR;
    overlayer.layers = &over;
    overlayer.nlayers = 1;
    over.vec_from_last[3] = c->border / BOHR;

    if (freopen(name, "w", stderr) == NULL) { printf("cannot write %s\n", name); return 1; }
    distance = leed_inp_check_border(&bulk, &overlayer);
    fflush(stderr);
    file = fopen(name, "r");
    if (file == NULL) { printf("cannot read %s\n", name); return 1; }
    n = fread(text, 1, sizeof(text) - 1, file);
    text[n] = '\0';
    fclose(file);

    warning = (strstr(text, "* warning (leed_inp_check_border): the lowest overlayer atom") != NULL)
        + 2 * (strstr(text, "* warning (leed_inp_check_border): the largest distance between the bulk layers") != NULL);
    sprintf(place, c->border < 0.0 ? "is %.2f A below the highest bulk atom" : "is only %.2f A above the highest bulk atom", fabs(c->border));
    printf("bulk %.2f and %.2f A, border %.4f A: warning %d\n", c->gap[0], c->gap[1], c->border, warning);
    if (warning != c->warning || ((warning & 1) && strstr(text, place) == NULL) || fabs(distance * BOHR - c->border) > 1e-9) {
        printf("wrong, the text is: %s\n", text);
        return 1;
    }
    return 0;
}

int main(void)
{
    size_t i;
    int symmetric;

    for (symmetric = 0; symmetric < 2; symmetric++) {
        for (i = 0; i < sizeof(bulk_cases) / sizeof(bulk_cases[0]); i++) if (check(bulk_cases + i, 1, symmetric)) return 1;
        for (i = 0; i < sizeof(over_cases) / sizeof(over_cases[0]); i++) if (check(over_cases + i, 0, symmetric)) return 1;
    }
    for (i = 0; i < sizeof(border_cases) / sizeof(border_cases[0]); i++) if (check_border(border_cases + i)) return 1;
    return 0;
}
