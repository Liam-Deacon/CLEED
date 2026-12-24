/* The parameters of sr_ckrot (line "sr:" of the search input): each structure of the search has the rotation
   axis, atoms on an axis only move along z, and all others have three parameters. */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "search.h"
#include "test_support.h"

#define MAX_ATOMS 40
#define TWO_PI 6.283185307179586

static struct sratom_str atoms[MAX_ATOMS];
static struct search_str search;
static int n_atoms;

/* position relative to the axis, in units of the lattice vectors */
static void to_lattice(double x, double y, double *u, double *v)
{
    const double det = search.b_lat[1] * search.b_lat[4] - search.b_lat[2] * search.b_lat[3];
    x -= search.rot_axis[1];
    y -= search.rot_axis[2];
    *u = (x * search.b_lat[4] - y * search.b_lat[2]) / det;
    *v = (y * search.b_lat[1] - x * search.b_lat[3]) / det;
}

static void rotate(double *x, double *y, int n)
{
    const double c = cos(TWO_PI / n), s = sin(TWO_PI / n);
    const double dx = *x - search.rot_axis[1], dy = *y - search.rot_axis[2];
    *x = search.rot_axis[1] + c * dx - s * dy;
    *y = search.rot_axis[2] + s * dx + c * dy;
}

static int same_place(double x1, double y1, double x2, double y2, double tolerance)
{
    double u1, v1, u2, v2;
    to_lattice(x1, y1, &u1, &v1);
    to_lattice(x2, y2, &u2, &v2);
    u1 -= u2;
    v1 -= v2;
    return fabs(u1 - floor(u1 + 0.5)) < tolerance && fabs(v1 - floor(v1 + 0.5)) < tolerance;
}

/* An atom at (u, v) in units of the lattice vectors from the axis, and its equivalent atoms. Returns their number. */
static int add_orbit(double u, double v, double z, int n)
{
    const int first = n_atoms;
    double x = search.rot_axis[1] + u * search.b_lat[1] + v * search.b_lat[2];
    double y = search.rot_axis[2] + u * search.b_lat[3] + v * search.b_lat[4];

    for (int i = 0; i < n; i++, rotate(&x, &y, n)) {
        int known = 0;
        for (int j = first; j < n_atoms; j++) known |= same_place(x, y, atoms[j].x, atoms[j].y, 1.e-6);
        if (known) continue;
        memset(&atoms[n_atoms], 0, sizeof(atoms[0]));
        snprintf(atoms[n_atoms].name, sizeof(atoms[0].name), "X");
        atoms[n_atoms].ref = atoms[n_atoms].nref = I_END_OF_LIST;
        atoms[n_atoms].x = x + (i % 2) * search.b_lat[1];           /* also in another cell */
        atoms[n_atoms].y = y + (i % 2) * search.b_lat[3];
        atoms[n_atoms++].z = z;
    }
    return n_atoms - first;
}

/* n: degree of the axis, sites: positions (u, v) which end with -1, sizes: number of equivalent atoms */
static int test_axis(int n, const double lattice[4], const double *sites, const int *sizes, int z_only)
{
    double par[MAX_ATOMS * 3 + 1], x[MAX_ATOMS], y[MAX_ATOMS], z[MAX_ATOMS];
    int expected = 0;

    memset(&search, 0, sizeof(search));
    for (int i = 0; i < 4; i++) search.b_lat[i + 1] = lattice[i];
    search.rot_deg = n;
    search.rot_axis[1] = 0.3;
    search.rot_axis[2] = -0.2;
    search.z_only = z_only;
    n_atoms = 0;
    for (int i = 0; sites[2 * i] >= 0.; i++) {
        const int size = add_orbit(sites[2 * i], sites[2 * i + 1], 1. + i, n);
        CLEED_TEST_ASSERT(size == sizes[i]);
        expected += (size == n && !z_only) ? 3 : 1;
    }
    atoms[n_atoms].type = I_END_OF_LIST;

    CLEED_TEST_ASSERT(sr_ckrot(atoms, &search) == expected);
    CLEED_TEST_ASSERT(search.n_par == expected);

    for (int i = 1; i <= expected; i++) par[i] = 0.01 * i + 0.003 * (i % 3);
    for (int i = 0; i < n_atoms; i++) {
        x[i] = atoms[i].x;
        y[i] = atoms[i].y;
        z[i] = atoms[i].z;
        for (int j = 1; j <= expected; j++) {
            if (!z_only) {
                x[i] += atoms[i].x_par[j] * par[j];
                y[i] += atoms[i].y_par[j] * par[j];
            }
            z[i] += atoms[i].z_par[j] * par[j];
        }
    }
    for (int i = 0; i < n_atoms; i++) {
        double xr = x[i], yr = y[i];
        int found = 0;
        CLEED_TEST_ASSERT(z[i] - atoms[i].z > 0.009);
        rotate(&xr, &yr, n);
        for (int j = 0; j < n_atoms; j++)
            found += fabs(z[i] - z[j]) < 1.e-9 && same_place(xr, yr, x[j], y[j], 1.e-6);
        if (found != 1) {
            fprintf(stderr, "axis %d: atom %d has %d equivalent atoms after a step\n", n, i, found);
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    /* b1x, b2x, b1y, b2y */
    const double oblique[4] = {4.0, 1.1, 0.3, 5.0};
    const double square[4] = {4.0, 0.0, 0.0, 4.0};
    const double hexagonal[4] = {4.0, -2.0, 0.0, 3.4641016151377544};
    const double half = 0.5, third = 1. / 3.;

    /* atoms on an axis before and behind the others */
    const double sites_2[] = {0., half, 0.21, 0.13, half, half, 0.4, 0.05, -1.};
    const int sizes_2[] = {1, 2, 1, 2};
    const double sites_3[] = {2. * third, third, 0.21, 0.13, 0., 0., 0.4, 0.05, -1.};
    const int sizes_3[] = {1, 3, 1, 3};
    const double sites_4[] = {half, 0., 0.21, 0.13, half, half, half, 0., 0.4, 0.05, 0., 0., -1.};
    const int sizes_4[] = {2, 4, 1, 2, 4, 1};
    const double sites_6[] = {half, 0., 0.21, 0.13, 2. * third, third, half, 0., 0., 0., 0.4, 0.05, -1.};
    const int sizes_6[] = {3, 6, 2, 3, 1, 6};

    for (int z_only = 0; z_only <= 1; z_only++) {
        if (test_axis(1, oblique, sites_2, (const int[]){1, 1, 1, 1}, z_only) != 0) return 1;
        if (test_axis(2, oblique, sites_2, sizes_2, z_only) != 0) return 1;
        if (test_axis(3, hexagonal, sites_3, sizes_3, z_only) != 0) return 1;
        if (test_axis(4, square, sites_4, sizes_4, z_only) != 0) return 1;
        if (test_axis(6, hexagonal, sites_6, sizes_6, z_only) != 0) return 1;
    }
    return 0;
}
