/* The parameters of sr_ckrot (line "sr:" of the search input): each structure of the search has the rotation
   axis, atoms on an axis only move along z, and all others have three parameters. */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "search.h"
#include "test_support.h"

#define MAX_ATOMS 40
#define TWO_PI 6.283185307179586

static struct sratom_str atoms[MAX_ATOMS];
static struct search_str search;
static int n_atoms;

/* decimals of the coordinates and lattice vectors, position of the axis, largest distance between equivalent atoms */
static int digits = 15;
static double axis_x = 0.3, axis_y = -0.2;
static double tolerance = 1.e-9;
static int reversed, n_tests, n_refused;

static double rounded(double value)
{
    const double unit = pow(10., -digits);
    return (digits < 15) ? unit * floor(value / unit + 0.5) : value;
}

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

static int same_place(double x1, double y1, double x2, double y2, double distance)
{
    double u1, v1, u2, v2;
    to_lattice(x1, y1, &u1, &v1);
    to_lattice(x2, y2, &u2, &v2);
    u1 -= u2;
    v1 -= v2;
    u1 -= floor(u1 + 0.5);
    v1 -= floor(v1 + 0.5);
    return hypot(u1 * search.b_lat[1] + v1 * search.b_lat[2], u1 * search.b_lat[3] + v1 * search.b_lat[4]) < distance;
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

/* Largest distance between the position where a rotation puts an atom and the next atom of its kind */
static double largest_error(int n)
{
    double largest = 0.;

    for (int i = 0; i < n_atoms; i++) {
        double x = atoms[i].x, y = atoms[i].y;
        for (int k = 1; k < n; k++) {
            double nearest = 1.e30;
            rotate(&x, &y, n);
            for (int j = 0; j < n_atoms; j++)
                for (int i1 = -4; i1 <= 4; i1++)
                    for (int i2 = -4; i2 <= 4; i2++) {
                        const double dx = atoms[j].x - x + i1 * search.b_lat[1] + i2 * search.b_lat[2];
                        const double dy = atoms[j].y - y + i1 * search.b_lat[3] + i2 * search.b_lat[4];
                        if (fabs(atoms[i].z - atoms[j].z) < 1.e-6 && hypot(dx, dy) < nearest) nearest = hypot(dx, dy);
                    }
            if (nearest > largest) largest = nearest;
        }
    }
    return largest;
}

/* n: degree of the axis, sites: positions (u, v) which end with -1, sizes: number of equivalent atoms */
static int test_axis(int n, const double lattice[4], const double *sites, const int *sizes, int z_only)
{
    double par[MAX_ATOMS * 3 + 1], x[MAX_ATOMS], y[MAX_ATOMS], z[MAX_ATOMS];
    int expected = 0;

    memset(&search, 0, sizeof(search));
    for (int i = 0; i < 4; i++) search.b_lat[i + 1] = lattice[i];
    search.rot_deg = n;
    search.rot_axis[1] = axis_x;
    search.rot_axis[2] = axis_y;
    search.z_only = z_only;
    n_atoms = 0;
    for (int i = 0; sites[2 * i] >= 0.; i++) {
        const int size = add_orbit(sites[2 * i], sites[2 * i + 1], 1. + i, n);
        CLEED_TEST_ASSERT(size == sizes[i]);
        expected += (size == n && !z_only) ? 3 : 1;
    }
    atoms[n_atoms].type = I_END_OF_LIST;

    /* the numbers as a user writes them into the input file */
    for (int i = 0; i < n_atoms; i++) {
        atoms[i].x = rounded(atoms[i].x);
        atoms[i].y = rounded(atoms[i].y);
    }
    for (int i = 1; i <= 4; i++) search.b_lat[i] = rounded(search.b_lat[i]);
    for (int i = 1; i <= 2; i++) search.rot_axis[i] = rounded(search.rot_axis[i]);

    /* the last atom first */
    for (int i = 0; reversed && i < n_atoms / 2; i++) {
        const struct sratom_str atom = atoms[i];
        atoms[i] = atoms[n_atoms - 1 - i];
        atoms[n_atoms - 1 - i] = atom;
    }
    /* two decimals are sometimes not enough, then the program stops */
    n_tests++;
    if (digits == 2 && largest_error(n) > 0.0299) {
        n_refused++;
        return 0;
    }
    /* the same lattice with a very long second vector */
    for (int i = 1; reversed && i <= 3; i += 2) search.b_lat[i + 1] += 120. * search.b_lat[i];

    CLEED_TEST_ASSERT(sr_ckrot(atoms, &search) == expected);
    for (int i = 1; reversed && i <= 3; i += 2) search.b_lat[i + 1] -= 120. * search.b_lat[i];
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
            found += fabs(z[i] - z[j]) < 1.e-9 && same_place(xr, yr, x[j], y[j], tolerance);
        if (found != 1) {
            fprintf(stderr, "axis %d: atom %d has %d equivalent atoms after a step\n", n, i, found);
            return 1;
        }
    }
    return 0;
}

/* The shortest difference against all images in a large area. The result is another image of the same point. */
static int test_nearest_image(void)
{
    srand(5);
    for (int i = 0; i < 400; i++) {
        const double length = 1. + rand() % 100 * 0.05, ratio = 1. + rand() % 30 * 0.1;
        const double angle = 0.0174532925199433 * (60 + rand() % 61), turn = 0.01 * (rand() % 628);
        const int n1 = rand() % 300 - 150, n2 = rand() % 7 - 3, m1 = rand() % 60 - 30, m2 = rand() % 60 - 30;
        const double u = 0.001 * (rand() % 1000), v = 0.001 * (rand() % 1000);
        const double a[5] = {0., length * cos(turn), ratio * length * cos(turn + angle),
                             length * sin(turn), ratio * length * sin(turn + angle)};
        /* the same lattice, with vectors which are not the shortest ones */
        const double b[5] = {0., a[1] + n2 * (a[2] + n1 * a[1]), a[2] + n1 * a[1],
                             a[3] + n2 * (a[4] + n1 * a[3]), a[4] + n1 * a[3]};
        const double det = a[1] * a[4] - a[2] * a[3];
        const double x0 = u * a[1] + v * a[2], y0 = u * a[3] + v * a[4];
        double b_red[5], x = x0 + m1 * a[1] + m2 * a[2], y = y0 + m1 * a[3] + m2 * a[4], shortest = 1.e30;

        for (int i1 = -4; i1 <= 4; i1++)
            for (int i2 = -4; i2 <= 4; i2++) {
                const double d = hypot(x0 + i1 * a[1] + i2 * a[2], y0 + i1 * a[3] + i2 * a[4]);
                if (d < shortest) shortest = d;
            }
        sr_reduce_lattice(b, b_red);
        const double found = sr_nearest_image(&x, &y, b_red);
        const double w1 = ((x - x0) * a[4] - (y - y0) * a[2]) / det, w2 = ((y - y0) * a[1] - (x - x0) * a[3]) / det;
        if (!(fabs(found - shortest) < 1.e-9) || !(fabs(hypot(x, y) - shortest) < 1.e-9) ||
            !(fabs(w1 - floor(w1 + 0.5)) < 1.e-6) || !(fabs(w2 - floor(w2 + 0.5)) < 1.e-6)) {
            fprintf(stderr, "image %d of (%g, %g): distance %g instead of %g\n", i, x0, y0, found, shortest);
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

    /* lattice constants, directions of the lattice, positions of the axis, decimals */
    const double sizes[] = {1., 0.71, 1.0817, 1.9031, 4.17};
    const double turns[] = {0., 0.5235987755982988, 1.2};
    const double axes[][2] = {{0., 0.}, {0.3, -0.2}, {1.23456, 2.34567}, {-3.7182, 0.5772}};
    const int decimals[] = {2, 3, 4, 15};
    double cell[3][4];

    for (int i = 0; i < 5 * 3 * 4 * 4; i++) {
        const double size = sizes[i % 5], c = cos(turns[i / 5 % 3]), s = sin(turns[i / 5 % 3]);
        const double *const lattices[3] = {oblique, square, hexagonal};

        for (int j = 0; j < 3; j++)
            for (int k = 0; k < 2; k++) {
                cell[j][k] = size * (c * lattices[j][k] - s * lattices[j][k + 2]);
                cell[j][k + 2] = size * (s * lattices[j][k] + c * lattices[j][k + 2]);
            }
        axis_x = axes[i / 15 % 4][0];
        axis_y = axes[i / 15 % 4][1];
        digits = decimals[i / 60];
        tolerance = (digits == 15) ? 1.e-9 : 3.1 * pow(10., -digits);
        for (int run = 0; run < 4; run++) {
            const int z_only = run % 2;
            reversed = run / 2;
            if (test_axis(1, cell[0], sites_2, (const int[]){1, 1, 1, 1}, z_only) != 0 ||
                test_axis(2, cell[0], sites_2, sizes_2, z_only) != 0 ||
                test_axis(3, cell[2], sites_3, sizes_3, z_only) != 0 ||
                test_axis(4, cell[1], sites_4, sizes_4, z_only) != 0 ||
                test_axis(6, cell[2], sites_6, sizes_6, z_only) != 0) {
                fprintf(stderr, "%d decimals, lattice constant * %g, axis (%g, %g), z_only %d, reversed %d\n",
                        digits, size, axis_x, axis_y, z_only, reversed);
                return 1;
            }
        }
    }
    CLEED_TEST_ASSERT(n_refused > 0 && n_refused < n_tests / 20);
    return test_nearest_image();
}
