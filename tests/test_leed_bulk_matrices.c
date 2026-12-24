/* A bulk matrix is only used for the calculation for which it was saved. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "leed.h"

#define N_BEAMS 3

static leed_atom_t atoms[2] = {{0, 0, T_DIAG, {0., 0., 0., 0.}, 0.}, {0, 1, T_DIAG, {0., 1., 2., -.5}, 0.}};
static leed_layer_t layer;
static leed_cryst_t bulk;
static leed_var_t par;
static leed_beam_t beams[N_BEAMS + 1];
static real alpha[2] = {30., 0.};
static mat tl[2];

static void setup(void)
{
    int i, l;

    layer.natoms = 2;
    layer.periodic = 1;
    layer.rel_area = 1.;
    layer.atoms = atoms;
    for (i = 1; i < 4; i++) layer.vec_from_last[i] = .1 * i;
    bulk.nlayers = 1;
    bulk.layers = &layer;
    bulk.n_rot = 1;
    bulk.n_mir = 1;
    bulk.alpha = alpha;
    for (i = 0; i < 2; i++) {
        tl[i] = matalloc(NULL, 4, 1, NUM_COMPLEX);
        for (l = 1; l <= 4; l++) {
            tl[i]->rel[l] = .1 * l;
            tl[i]->iel[l] = .01 * l + i;
        }
    }
    par.p_tl = tl;
    par.eng_v = 2.;
    par.eng_r = 2.5;
    par.eng_i = .1;
    par.epsilon = .01;
    par.l_max = 3;
    for (i = 0; i < N_BEAMS; i++) {
        beams[i].ind_1 = i;
        beams[i].k_r[0] = 1.;
        beams[i].n_eqb_b = 2;
        beams[i].k_x_sym[1] = i;
    }
    beams[N_BEAMS].k_par = F_END_OF_LIST;
}

static FILE *save(mat R)
{
    FILE *file = tmpfile();

    if (!file || leed_bulk_write(file, R, &bulk, &par, beams) != 1) {
        fprintf(stderr, "could not save a matrix\n");
        exit(1);
    }
    return file;
}

/* the matrix saved in file, NULL if it is refused */
static mat load(FILE *file)
{
    rewind(file);
    return leed_bulk_read(NULL, file, &bulk, &par, beams);
}

#define N_INPUT 11     /* the first values of the list are input */

int main(void)
{
    int i, errors = 0;
    size_t size, n;
    char *copy;
    mat R, S;
    FILE *file, *part;
    struct { const char *name; real *value; } change[] = {
        {"energy", &par.eng_v}, {"inner potential", &par.eng_r}, {"absorption", &par.eng_i},
        {"direction of incidence", &par.k_in[2]}, {"accuracy", &par.epsilon},
        {"mirror line", &alpha[0]}, {"lattice", &bulk.a[2]},
        {"position", &atoms[1].pos[3]}, {"layer distance", &layer.vec_from_last[3]},
        {"registry", &layer.reg_shift[1]}, {"phase shift", NULL},
        {"wave number", &beams[1].k_r[0]}, {"absorption in the wave number", &beams[1].k_i[0]},
        {"beam direction", &beams[2].phi},
        {"wave vector", &beams[1].k_i[3]}, {"equivalent beam", &beams[2].k_x_sym[1]},
        {"direction of an equivalent beam", &beams[2].k_p_sym[1]}};
    struct { const char *name; int *value; } count[] = {
        {"lm", &par.l_max}, {"rotation", &bulk.n_rot}, {"atom type", &atoms[1].type},
        {"beam set", &beams[1].set}, {"equivalent beams", &beams[1].n_eqb_b}};

    setup();
    change[10].value = &tl[1]->iel[4];
    /* not 0, whose next number can be treated as 0 with -ffast-math */
    for (i = 0; i < (int)(sizeof(change) / sizeof(*change)); i++)
        if (*change[i].value == 0.) *change[i].value = 0.25;
    R = matalloc(NULL, N_BEAMS, N_BEAMS, NUM_COMPLEX);
    for (i = 1; i <= N_BEAMS * N_BEAMS; i++) {
        R->rel[i] = 1. / (3. * i);
        R->iel[i] = -1. / (7. * i);
    }

    file = save(R);
    S = load(file);
    if (!S || memcmp(R->rel + 1, S->rel + 1, 9 * sizeof(real)) != 0
        || memcmp(R->iel + 1, S->iel + 1, 9 * sizeof(real)) != 0) {
        fprintf(stderr, "the matrix is not the same after reading\n");
        errors++;
    }

    for (i = 0; i < (int)(sizeof(change) / sizeof(*change)); i++) {
        real old = *change[i].value;

        *change[i].value = old * (1. + 1.e-12) + 1.e-12;
        if (load(file)) {
            fprintf(stderr, "used for another %s\n", change[i].name);
            errors++;
        }
        /* the last digit: only wave numbers and directions of beams, which are calculated */
        *change[i].value = nextafter(old, HUGE_VAL);
        if (!load(file) != (i < N_INPUT)) {
            fprintf(stderr, "rounding error of the %s: %s\n", change[i].name,
                    (i < N_INPUT) ? "used" : "refused");
            errors++;
        }
        *change[i].value = HUGE_VAL;
        if (load(file)) {
            fprintf(stderr, "used for an infinite %s\n", change[i].name);
            errors++;
        }
        *change[i].value = old;
    }
    for (i = 0; i < (int)(sizeof(count) / sizeof(*count)); i++) {
        int old = *count[i].value;

        *count[i].value = old ? 0 : 1;
        if (load(file)) {
            fprintf(stderr, "used for another %s\n", count[i].name);
            errors++;
        }
        *count[i].value = old;
    }
    beams[N_BEAMS - 1].k_par = F_END_OF_LIST;
    if (load(file)) {
        fprintf(stderr, "used for fewer beams\n");
        errors++;
    }
    beams[N_BEAMS - 1].k_par = 0.;
    if (!load(file)) {
        fprintf(stderr, "refused after all changes were undone\n");
        errors++;
    }

    /* incomplete or damaged files */
    fseek(file, 0, SEEK_END);
    size = (size_t)ftell(file);
    copy = (char *)malloc(size);
    rewind(file);
    if (!copy || fread(copy, 1, size, file) != size) return 1;
    for (n = 0; n < size; n += (n + 40 < size) ? 97 : 1) {
        part = tmpfile();
        if (!part || fwrite(copy, 1, n, part) != n) return 1;
        if (load(part)) {
            fprintf(stderr, "used with %lu of %lu bytes\n", (unsigned long)n, (unsigned long)size);
            errors++;
        }
        fclose(part);
    }
    for (n = 0; n < size; n += (n + 200 < size) ? 41 : 1) {
        part = tmpfile();
        copy[n] ^= (char)0x80;
        if (!part || fwrite(copy, 1, size, part) != size) return 1;
        if (load(part)) {
            fprintf(stderr, "used with a change in byte %lu\n", (unsigned long)n);
            errors++;
        }
        fclose(part);
        copy[n] ^= (char)0x80;
    }
    return errors ? 1 : 0;
}
