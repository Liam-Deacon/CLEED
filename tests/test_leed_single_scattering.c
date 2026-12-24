/*
 * Reflection and transmission of one layer of atoms which scatter weakly. Then
 * multiple scattering is negligible, and the amplitudes are known exactly:
 *
 *   M(k',k) = 2 pi i / (A k'_z) * f(k',k),   A: area of the unit cell
 *   f(k',k) = 1/k * Sum (2l+1) t_l P_l(cos) * exp( -1/2 * Sum ua^2 (k'a - ka)^2 )
 *
 * with the root mean square displacements ux, uy, uz of the atoms. All wave
 * vectors are complex because of the absorption, but the vibrations are calculated
 * for the real energy, so k^2 = 2 E in the second exponent.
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
static const double phase_shift[L_0 + 1] = {1.e-6, -5.e-7, 3.3e-7, 2.5e-7};

static int check(const char *what, int kind, const double u[3])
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
    mat t_0 = matalloc(NULL, L_MAX + 1, 1, NUM_COMPLEX), t = NULL;
    mat Tpp = NULL, Tmm = NULL, Rpm = NULL, Rmp = NULL;
    int i, j, l, a, side;

    memset(&atom, 0, sizeof(atom));
    memset(&layer, 0, sizeof(layer));
    memset(&par, 0, sizeof(par));
    memset(beams, 0, sizeof(beams));

    for (l = 0; l <= L_MAX; l++) {
        double delta = (l <= L_0) ? phase_shift[l] : 0.;
        t_0->rel[l + 1] = cos(delta) * sin(delta);
        t_0->iel[l + 1] = sin(delta) * sin(delta);
    }
    if (kind == AT_REST) t = matcop(NULL, t_0);
    if (kind == WITH_DIAGONAL) t = leed_par_temp_tl(NULL, t_0, 3. * u[0] * u[0], eng_r, L_MAX, L_MAX);
    if (kind == WITH_MATRIX) t = leed_par_cumulative_tl(NULL, t_0, u[0], u[1], u[2], eng_r, L_MAX, L_MAX);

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
                number cosine = 0., exponent = 0., f = 0., last = 1., legendre, next, expected, found;

                for (a = 0; a < 3; a++) {
                    number other = (a == 2 && side > 1) ? -v[j][a] : v[j][a];
                    cosine += v[i][a] * other / (k * k);
                    if (kind != AT_REST) exponent -= 0.5 * u[a] * u[a] * cpow(v[i][a] - other, 2.) * 2. * eng_r / (k * k);
                }
                legendre = cosine;
                for (l = 0; l <= L_0; l++) {
                    f += (2. * l + 1.) * (t_0->rel[l + 1] + I * t_0->iel[l + 1]) * last;
                    next = ((2. * l + 3.) * cosine * legendre - (l + 1.) * last) / (l + 2.);
                    last = legendre;
                    legendre = next;
                }
                expected = 2. * pi * I / (area * v[i][2]) * f / k * cexp(exponent);
                found = m->rel[p] + I * m->iel[p];
                if (side < 2 && i == j) found -= 1.;                /* not scattered */
                difference = cabs(found / expected - 1.);
                if (!isfinite(difference)) difference = HUGE_VAL;
                if (difference > error) error = difference;
            }
    printf("%-24s %g %g %g: largest relative error %.1e\n", what, u[0], u[1], u[2], error);
    matfree(t_0); matfree(t); matfree(Tpp); matfree(Tmm); matfree(Rpm); matfree(Rmp);
    return error < 1.e-5 ? 0 : 1;               /* multiple scattering: about 2e-6 */
}

int main(void)
{
    static const double u[][3] = {{0.15, 0.15, 0.15}, {0.05, 0.05, 0.05}, {0., 0., 0.2},
                                  {0.2, 0., 0.}, {0., 0.2, 0.}, {0.05, 0.1, 0.2}};
    int failed, i;

    mk_cg_coef(2 * L_MAX);
    failed = check("no vibrations", AT_REST, u[0]);
    for (i = 0; i < 2; i++) failed += check("isotropic, diagonal", WITH_DIAGONAL, u[i]);
    for (i = 0; i < 6; i++) failed += check("any vibrations, matrix", WITH_MATRIX, u[i]);
    return failed ? 1 : 0;
}
