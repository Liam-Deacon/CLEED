/*
 * leed_ms_nd keeps the lattice sum of the last call for the next layer. It must
 * not use it if only the energy in vacuum, the energy in the crystal or the
 * absorption is another one: a thread may have calculated any energy before.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"

static mat Tpp = NULL, Tmm = NULL, Rpm = NULL, Rmp = NULL;

/* specular reflection of a square lattice for the parallel momentum k_x */
static void reflection(real eng_v, real eng_r, real eng_i, real k_x, real result[2])
{
    leed_atom_t atom = {0};
    leed_layer_t layer = {0};
    leed_var_t par = {0};
    leed_beam_t beams[2];
    mat tl = matalloc(NULL, 4, 1, NUM_COMPLEX);
    int l;

    memset(beams, 0, sizeof(beams));
    for (l = 0; l < 4; l++) {
        real delta = 1. / (l + 1.);
        tl->rel[l + 1] = cos(delta) * sin(delta);
        tl->iel[l + 1] = sin(delta) * sin(delta);
    }
    atom.t_type = T_DIAG;
    layer.natoms = 1;
    layer.atoms = &atom;
    layer.rel_area = 1.;
    layer.a_lat[1] = layer.a_lat[4] = 5.;
    par.eng_v = eng_v;
    par.eng_r = eng_r;
    par.eng_i = eng_i;
    par.epsilon = 0.01;
    par.l_max = 3;
    par.p_tl = &tl;
    cri_sqrt(&beams[0].k_r[0], &beams[0].k_i[0], 2. * eng_r, 2. * par.eng_i);
    beams[0].k_par = beams[0].k_r[1] = k_x;
    cri_sqrt(&beams[0].k_r[3], &beams[0].k_i[3], 2. * eng_r - k_x * k_x, 2. * par.eng_i);
    cri_div(&beams[0].cth_r, &beams[0].cth_i, beams[0].k_r[3], beams[0].k_i[3],
            beams[0].k_r[0], beams[0].k_i[0]);
    cri_div(&beams[0].Akz_r, &beams[0].Akz_i, 0.04, 0., beams[0].k_r[3], beams[0].k_i[3]);
    beams[1].k_par = F_END_OF_LIST;

    leed_ms_nd(&Tpp, &Tmm, &Rpm, &Rmp, &par, &layer, beams);
    result[0] = Rpm->rel[1];
    result[1] = Rpm->iel[1];
    matfree(tl);
}

static int check(const char *name, real eng_v, real eng_r, real eng_i, real k_x)
{
    real first[2], after[2], other[2], alone[2];

    reflection(eng_v, eng_r, eng_i, k_x, first);
    reflection(1.1, 1.5, 0.15, 0.4, after);
    reflection(2.0, 2.5, 0.15, 0.4, other);
    reflection(1.1, 1.5, 0.15, 0.4, alone);
    if (first[0] == alone[0] || other[0] == alone[0] || !(fabs(alone[0]) > 1e-6)) {
        fprintf(stderr, "%s: the examples are not different: %g %g %g\n", name,
                first[0], other[0], alone[0]);
        return 1;
    }
    if (after[0] != alone[0] || after[1] != alone[1]) {
        fprintf(stderr, "lattice sum for another %s: (%g, %g) instead of (%g, %g)\n", name,
                after[0], after[1], alone[0], alone[1]);
        return 1;
    }
    return 0;
}

int main(void)
{
    mk_cg_coef(6);
    mk_ylm_coef(6);
    return check("vacuum energy", 1.0, 1.5, 0.15, 0.3)
         + check("optical potential", 1.1, 1.6, 0.15, 0.4)
         + check("absorption", 1.1, 1.5, 0.3, 0.4) ? 1 : 0;
}
