/*
 * Reflection and transmission of one layer of atoms which scatter weakly. Then
 * multiple scattering is negligible, and the amplitudes are known exactly:
 *
 *   M(k',k) = 2 pi i / (A k'_z) * f(k',k),   A: area of the unit cell
 *   f(k',k) = 1/k * Sum (2l+1) t_l P_l(cos) * exp( -1/2 * Sum ua^2 (k'a - ka)^2 )
 *
 * with the root mean square displacements ux, uy, uz of the atoms. All wave
 * vectors are complex because of the absorption, but the vibrations are calculated
 * for the real energy, so k^2 = 2 E in the second exponent. For a mixed site, f is the
 * average of the amplitudes of its elements, weighted with the concentrations.
 */
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"

#undef I
#define I _Complex_I

#define N_BEAMS 5
#define L_0 3                   /* angular momenta of the atom at rest */
#define L_MAX 9                 /* with vibrations */
#define SIDE 6.

typedef double complex number;
enum { AT_REST, WITH_DIAGONAL, WITH_MATRIX };

static const double pi = 3.14159265358979323846;
static const double phase_shift[3][L_0 + 1] = {{1.e-6, -5.e-7, 3.3e-7, 2.5e-7},
                                               {-4.e-7, 8.e-7, 1.e-7, 6.e-7},
                                               {0., 9.e-7, 0., 0.}};

/* Concentrations of the elements with these phase shifts. The rest are vacancies. */
static int check_site(const char *what, int kind, const double u[3][3], const double part[3])
{
    static const double g[N_BEAMS][2] = {{0., 0.}, {1., 0.}, {0., 1.}, {-1., 0.}, {1., -1.}};
    static int set = 0;
    const double eng_r = 2., eng_i = 0.05, area = SIDE * SIDE, in[2] = {0.13, 0.07};
    const number k = csqrt(2. * (eng_r + eng_i * I));
    number v[N_BEAMS][3];
    double error = 0., difference;
    leed_atom_t atom;
    leed_layer_t layer;
    leed_var_t par;
    leed_beam_t beams[N_BEAMS + 1];
    mat t_0[3], t_all[3] = {NULL, NULL, NULL}, t;
    leed_mix_t mix[3];
    leed_phs_t site;
    mat Tpp = NULL, Tmm = NULL, Rpm = NULL, Rmp = NULL;
    int i, j, l, a, side, n;

    memset(&site, 0, sizeof(site));
    memset(&atom, 0, sizeof(atom));
    memset(&layer, 0, sizeof(layer));
    memset(&par, 0, sizeof(par));
    memset(beams, 0, sizeof(beams));

    for (n = 0; n < 3; n++) {
        t_0[n] = matalloc(NULL, L_MAX + 1, 1, NUM_COMPLEX);
        for (l = 0; l <= L_MAX; l++) {
            double delta = (l <= L_0) ? phase_shift[n][l] : 0.;
            t_0[n]->rel[l + 1] = cos(delta) * sin(delta);
            t_0[n]->iel[l + 1] = sin(delta) * sin(delta);
        }
        if (kind == AT_REST) t_all[n] = matcop(NULL, t_0[n]);
        if (kind == WITH_DIAGONAL)
            t_all[n] = leed_par_temp_tl(NULL, t_0[n], 3. * u[n][0] * u[n][0], eng_r, L_MAX, L_MAX);
        if (kind == WITH_MATRIX)
            t_all[n] = leed_par_cumulative_tl(NULL, t_0[n], u[n][0], u[n][1], u[n][2], eng_r, L_MAX, L_MAX);
        mix[n].set = n;
        mix[n].part = part[n];
    }
    site.t_type = (kind == WITH_MATRIX) ? T_NOND : T_DIAG;
    site.n_mix = 3;
    site.mix = mix;
    t = leed_par_average_tl(NULL, t_all, &site, L_MAX);

    atom.t_type = (kind == WITH_MATRIX) ? T_NOND : T_DIAG;
    layer.natoms = 1;
    layer.atoms = &atom;
    layer.rel_area = 1.;
    layer.a_lat[1] = layer.a_lat[4] = SIDE;
    par.eng_v = par.eng_r = eng_r;
    par.eng_i = eng_i;
    par.epsilon = 0.001;
    par.l_max = L_MAX;
    par.p_tl = &t;
    set++;
    for (i = 0; i < N_BEAMS; i++) {
        leed_beam_t *b = &beams[i];
        double x = in[0] + 2. * pi / SIDE * g[i][0], y = in[1] + 2. * pi / SIDE * g[i][1];
        number z = csqrt(k * k - x * x - y * y), factor = 1. / (area * z);

        b->k_r[0] = creal(k); b->k_i[0] = cimag(k);
        b->k_r[1] = x;        b->k_r[2] = y;
        b->k_r[3] = creal(z); b->k_i[3] = cimag(z);
        b->k_par = hypot(x, y);
        b->cth_r = creal(z / k); b->cth_i = cimag(z / k);
        b->phi = atan2(y, x);
        b->Akz_r = creal(factor); b->Akz_i = cimag(factor);
        b->set = set;
        v[i][0] = x; v[i][1] = y; v[i][2] = z;
    }
    beams[N_BEAMS].k_par = F_END_OF_LIST;

    leed_ms_nd(&Tpp, &Tmm, &Rpm, &Rmp, &par, &layer, beams);

    /* rows: outgoing beams; columns: incoming beams */
    for (i = 0; i < N_BEAMS; i++)
        for (j = 0; j < N_BEAMS; j++)
            for (side = 0; side < 4; side++) {
                mat m = (side == 0) ? Tpp : (side == 1) ? Tmm : (side == 2) ? Rpm : Rmp;
                int p = i * N_BEAMS + j + 1;
                number f = 0., expected, found;

                for (n = 0; n < 3; n++) {
                    number cosine = 0., exponent = 0., f_n = 0., last = 1., legendre, next;

                    for (a = 0; a < 3; a++) {
                        number other = (a == 2 && side > 1) ? -v[j][a] : v[j][a];
                        cosine += v[i][a] * other / (k * k);
                        if (kind != AT_REST)
                            exponent -= 0.5 * u[n][a] * u[n][a] * cpow(v[i][a] - other, 2.) * 2. * eng_r / (k * k);
                    }
                    legendre = cosine;
                    for (l = 0; l <= L_0; l++) {
                        f_n += (2. * l + 1.) * (t_0[n]->rel[l + 1] + I * t_0[n]->iel[l + 1]) * last;
                        next = ((2. * l + 3.) * cosine * legendre - (l + 1.) * last) / (l + 2.);
                        last = legendre;
                        legendre = next;
                    }
                    f += part[n] * f_n * cexp(exponent);
                }
                expected = 2. * pi * I / (area * v[i][2]) * f / k;
                found = m->rel[p] + I * m->iel[p];
                if (side < 2 && i == j) found -= 1.;                /* not scattered */
                difference = cabs(found / expected - 1.);
                if (!isfinite(difference)) difference = HUGE_VAL;
                if (difference > error) error = difference;
            }
    printf("%-24s %g %g %g: largest relative error %.1e\n", what, u[0][0], u[0][1], u[0][2], error);
    for (n = 0; n < 3; n++) { matfree(t_0[n]); matfree(t_all[n]); }
    matfree(t); matfree(Tpp); matfree(Tmm); matfree(Rpm); matfree(Rmp);
    return error < 1.e-5 ? 0 : 1;               /* multiple scattering: about 2e-6 */
}

static int check(const char *what, int kind, const double u[3])
{
    const double all[3][3] = {{u[0], u[1], u[2]}, {0., 0., 0.}, {0., 0., 0.}};
    const double part[3] = {1., 0., 0.};

    return check_site(what, kind, all, part);
}

int main(void)
{
    static const double part[3] = {0.3, 0.45, 0.05};
    static const double equal[3][3] = {{0.15, 0.15, 0.15}, {0.05, 0.05, 0.05}, {0.2, 0.2, 0.2}};
    static const double different[3][3] = {{0.05, 0.1, 0.2}, {0.2, 0., 0.}, {0.1, 0.15, 0.05}};
    static const double u[][3] = {{0.15, 0.15, 0.15}, {0.05, 0.05, 0.05}, {0., 0., 0.2},
                                  {0.2, 0., 0.}, {0., 0.2, 0.}, {0.05, 0.1, 0.2}};
    int failed, i;

    mk_cg_coef(2 * L_MAX);
    failed = check("no vibrations", AT_REST, u[0]);
    for (i = 0; i < 2; i++) failed += check("isotropic, diagonal", WITH_DIAGONAL, u[i]);
    for (i = 0; i < 6; i++) failed += check("any vibrations, matrix", WITH_MATRIX, u[i]);
    failed += check_site("mixed, no vibrations", AT_REST, equal, part);
    failed += check_site("mixed, isotropic", WITH_DIAGONAL, equal, part);
    failed += check_site("mixed, any vibrations", WITH_MATRIX, different, part);
    return failed ? 1 : 0;
}
