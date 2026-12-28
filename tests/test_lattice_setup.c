// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "lattice.h"
#include "test_support.h"

FILE *inf_stream = NULL;
FILE *ctr_stream = NULL;

static lattice_t *create_lattice_for_setup(int latt_type)
{
    lattice_t *lat = lattice_init(1);
    if (!lat) {
        return NULL;
    }
    lat->latt_type = latt_type;
    lat->a_latt = 2.0;
    lat->c_latt = 0.0;
    lat->vec_h = 0.0;
    lat->vec_k = 0.0;
    lat->vec_l = 1.0;
    return lat;
}

static int run_setup(lattice_t *lat, coord_t *a1, coord_t *a2, coord_t *a3,
                     coord_t *nor, coord_t **bas, char **bas_name, size_t *n_bas)
{
    *bas = (coord_t *)calloc(1, sizeof(coord_t));
    *bas_name = (char *)calloc(NAMSZ, sizeof(char));
    CLEED_TEST_ASSERT(*bas != NULL);
    CLEED_TEST_ASSERT(*bas_name != NULL);
    *n_bas = 0;
    return lattice_setup(lat, a1, a2, a3, nor, bas, bas_name, n_bas);
}

static void free_setup(lattice_t *lat, coord_t *bas, char *bas_name)
{
    free(bas);
    free(bas_name);
    lattice_free(lat);
}

static int test_lattice_setup_fcc_basic(void)
{
    lattice_t *lat = create_lattice_for_setup(LAT_FCC);
    CLEED_TEST_ASSERT(lat != NULL);

    coord_t a1 = {0}, a2 = {0}, a3 = {0}, nor = {0};
    coord_t *bas = NULL;
    char *bas_name = NULL;
    size_t n_bas = 0;
    CLEED_TEST_ASSERT(run_setup(lat, &a1, &a2, &a3, &nor, &bas, &bas_name, &n_bas) == 0);

    CLEED_TEST_ASSERT(n_bas == 1);
    CLEED_TEST_ASSERT_NEAR(lat->a_nn, lat->a_latt / sqrt(2.0), 1e-12);
    CLEED_TEST_ASSERT_NEAR(nor.x, 0.0, 1e-12);
    CLEED_TEST_ASSERT_NEAR(nor.y, 0.0, 1e-12);
    CLEED_TEST_ASSERT_NEAR(nor.z, 2.0, 1e-12);

    free_setup(lat, bas, bas_name);
    return 0;
}

static int test_lattice_setup_invalid_miller_indices(void)
{
    lattice_t *lat = create_lattice_for_setup(LAT_FCC);
    CLEED_TEST_ASSERT(lat != NULL);
    lat->vec_h = 0.0;
    lat->vec_k = 0.0;
    lat->vec_l = 0.0;

    coord_t a1 = {0}, a2 = {0}, a3 = {0}, nor = {0};
    coord_t *bas = NULL;
    char *bas_name = NULL;
    size_t n_bas = 0;
    const int rc = run_setup(lat, &a1, &a2, &a3, &nor, &bas, &bas_name, &n_bas);
    CLEED_TEST_ASSERT(rc != 0);

    free_setup(lat, bas, bas_name);
    return 0;
}

static double dot(const coord_t *u, const coord_t *v)
{
    return u->x * v->x + u->y * v->y + u->z * v->z;
}

/* The normal is h b1* + k b2* + l b3*: its products with a1, a2, a3 are in the ratio of the numbers of
   the planes, all with a positive factor. */
static int test_normals_and_planes(void)
{
    const int types[4] = {LAT_FCC, LAT_BCC, LAT_HCP, LAT_DIA};
    for (int t = 0; t < 4; ++t) {
        for (int i = 0; i < 343; ++i) {
            const int h = i / 49 - 3, k = i / 7 % 7 - 3, l = i % 7 - 3;
            if (h == 0 && k == 0 && l == 0) {
                continue;
            }
            lattice_t *lat = create_lattice_for_setup(types[t]);
            CLEED_TEST_ASSERT(lat != NULL);
            lat->c_latt = 3.1;
            lat->vec_h = h;
            lat->vec_k = k;
            lat->vec_l = l;
            coord_t a[3], nor = {0};
            coord_t *bas = NULL;
            char *bas_name = NULL;
            size_t n_bas = 0;
            CLEED_TEST_ASSERT(run_setup(lat, &a[0], &a[1], &a[2], &nor, &bas, &bas_name, &n_bas) == 0);

            long long planes[3], n[3][3];
            lattice_get_planes(lat, planes);
            const double square = (double)(planes[0] * planes[0] + planes[1] * planes[1] + planes[2] * planes[2]);
            double factor = 0.;
            for (int j = 0; j < 3; ++j) {
                factor += dot(&nor, &a[j]) * planes[j] / square;
            }
            CLEED_TEST_ASSERT(factor > 0.1);
            for (int j = 0; j < 3; ++j) {
                CLEED_TEST_ASSERT_NEAR(dot(&nor, &a[j]), factor * planes[j], 1e-9);
            }

            /* b1 and b2 are parallel to the surface, and there is no plane between the atom and b3 */
            CLEED_TEST_ASSERT(lattice_surface_cell(a, planes, n) == 0);
            long long number[3], det = 0;
            for (int j = 0; j < 3; ++j) {
                number[j] = n[j][0] * planes[0] + n[j][1] * planes[1] + n[j][2] * planes[2];
                det += n[0][j] * (n[1][(j + 1) % 3] * n[2][(j + 2) % 3] - n[1][(j + 2) % 3] * n[2][(j + 1) % 3]);
            }
            CLEED_TEST_ASSERT(number[0] == 0 && number[1] == 0 && number[2] != 0);
            CLEED_TEST_ASSERT(planes[0] % number[2] == 0 && planes[1] % number[2] == 0 && planes[2] % number[2] == 0);
            CLEED_TEST_ASSERT(det == 1 || det == -1);
            free_setup(lat, bas, bas_name);
        }
    }
    return 0;
}

/* a cell without right angles, also left-handed: normal * a1, a2, a3 = h, k, l times the volume */
static int test_normal_of_oblique_cell(void)
{
    const coord_t a[3] = {{3.1, 0.2, -0.4}, {0.7, 3.6, 0.5}, {-0.3, 0.9, 5.2}};
    const double volume = 3.1 * (3.6 * 5.2 - 0.5 * 0.9) + 0.2 * (0.5 * -0.3 - 0.7 * 5.2) - 0.4 * (0.7 * 0.9 + 3.6 * 0.3);
    for (int left = 0; left < 2; ++left) {
        const coord_t *b1 = &a[left], *b2 = &a[1 - left];
        for (int i = 0; i < 343; ++i) {
            lattice_t *lat = create_lattice_for_setup(LAT_INP);
            CLEED_TEST_ASSERT(lat != NULL);
            lat->vec_h = i / 49 - 3;
            lat->vec_k = i / 7 % 7 - 3;
            lat->vec_l = i % 7 - 3;
            if (i != 171) {                               /* 0 0 0 */
                coord_t *nor = lattice_get_surface_normal(lat, b1, b2, &a[2]);
                const double v = left ? -volume : volume;
                CLEED_TEST_ASSERT(nor != NULL);
                CLEED_TEST_ASSERT_NEAR(dot(nor, b1), lat->vec_h * v, 1e-9);
                CLEED_TEST_ASSERT_NEAR(dot(nor, b2), lat->vec_k * v, 1e-9);
                CLEED_TEST_ASSERT_NEAR(dot(nor, &a[2]), lat->vec_l * v, 1e-9);
                coord_free(nor);
            }
            lattice_free(lat);
        }
    }
    return 0;
}

static int test_second_atom(void)
{
    const struct {
        int type;
        double x, y, z;
    } expected[2] = {{LAT_DIA, 0.5, 0.5, 0.5}, {LAT_HCP, 0., 1.1547005383792515, 1.55}};
    for (int t = 0; t < 2; ++t) {
        lattice_t *lat = create_lattice_for_setup(expected[t].type);
        CLEED_TEST_ASSERT(lat != NULL);
        lat->c_latt = 3.1;
        coord_t a[3], nor = {0};
        coord_t *bas = NULL;
        char *bas_name = NULL;
        size_t n_bas = 0;
        CLEED_TEST_ASSERT(run_setup(lat, &a[0], &a[1], &a[2], &nor, &bas, &bas_name, &n_bas) == 0);
        CLEED_TEST_ASSERT(n_bas == 2);
        CLEED_TEST_ASSERT_NEAR(dot(&bas[0], &bas[0]), 0., 1e-12);
        CLEED_TEST_ASSERT_NEAR(bas[1].x, expected[t].x, 1e-12);
        CLEED_TEST_ASSERT_NEAR(bas[1].y, expected[t].y, 1e-12);
        CLEED_TEST_ASSERT_NEAR(bas[1].z, expected[t].z, 1e-12);
        free_setup(lat, bas, bas_name);
    }
    return 0;
}

static int test_reduction(void)
{
    /* the same lattice with the vectors 1, 2, 3 along x, y, z, also with very long vectors */
    const coord_t cells[7][3] = {
        {{1, 0, 0}, {0, 2, 0}, {0, 0, 3}},   {{0, 0, 3}, {1, 0, 0}, {0, 2, 0}},
        {{0, 2, 0}, {0, 0, 3}, {1, 0, 0}},   {{1, 0, 0}, {100, 2, 0}, {-57, 40, 3}},
        {{5, 2, 0}, {6, 2, 0}, {0, 2e7, 3}}, {{1, 2, 3}, {1, 2, 0}, {3, 4, 3}},
        {{12, 34, 57}, {25, 16, 27}, {-13, -34, -57}},
    };
    /* the shortest third vector is a3 - a1 - a2 */
    const coord_t corner[3] = {{1, 0, 0}, {0, 2, 0}, {0.9, 1.8, 3}};
    const coord_t flat[6][3] = {
        {{1, 0, 0}, {0, 1, 0}, {0, 0, 0}},       {{1, 0, 0}, {0, 1, 0}, {3, 4, 0}},
        {{1, 0, 0}, {2, 0, 0}, {0, 0, 1}},       {{0.1, 0.2, 0.3}, {0.3, 0.1, 0.7}, {0.4, 0.3, 1.0}},
        {{1, 0, 0}, {0.31415927, 0.2, 0}, {0.7, 0.271828, 0}}, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    };
    for (int i = 0; i < 7; ++i) {
        long long n[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
        CLEED_TEST_ASSERT(lattice_reduce(cells[i], n) == 0);
        for (int j = 0; j < 3; ++j) {
            const coord_t v = {n[j][0] * cells[i][0].x + n[j][1] * cells[i][1].x + n[j][2] * cells[i][2].x,
                               n[j][0] * cells[i][0].y + n[j][1] * cells[i][1].y + n[j][2] * cells[i][2].y,
                               n[j][0] * cells[i][0].z + n[j][1] * cells[i][1].z + n[j][2] * cells[i][2].z};
            CLEED_TEST_ASSERT_NEAR(sqrt(dot(&v, &v)), j + 1., 1e-6);
        }
    }
    long long m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    CLEED_TEST_ASSERT(lattice_reduce(corner, m) == 0);
    CLEED_TEST_ASSERT(m[2][0] == -1 && m[2][1] == -1 && m[2][2] == 1);
    for (int i = 0; i < 6; ++i) {
        long long n[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
        CLEED_TEST_ASSERT(lattice_reduce(flat[i], n) != 0);
    }
    return 0;
}

/* the surface of the same lattice, given by long vectors */
static int test_surface_of_skewed_cell(void)
{
    /* a1' = a1, a2' = a2 + 400 a1, a3' = a3 - 75 a2' + 31 a1; the surface is (0 0 1) */
    const coord_t a[3] = {{1.1, 0, 0}, {0.3 + 440., 2.3, 0}, {0.4 - 75. * 440.3 + 34.1, 0.2 - 172.5, 3.7}};
    const long long planes[3] = {0, 0, 1};
    const long long expected[3][3] = {{-1, 0, 0}, {-400, 1, 0}, {31, -75, -1}};
    long long n[3][3];
    CLEED_TEST_ASSERT(lattice_surface_cell(a, planes, n) == 0);
    for (int i = 0; i < 9; ++i) {
        CLEED_TEST_ASSERT(n[i / 3][i % 3] == expected[i / 3][i % 3]);
    }

    const long long none[3] = {0, 0, 0};
    CLEED_TEST_ASSERT(lattice_surface_cell(a, none, n) != 0);
    return 0;
}

static int test_elements(void)
{
    const char *good[] = {"H", "Ni", "Ni_BVH", "O_H2O", "C_CH", "ni", "CU", "U", "Og", "X_test", "O2", "At", "Y"};
    const char *bad[] = {"Nickel", "Fred", "Q", "Xy", "A", "abc", "NiO", "", "1H", "_Ni", "iH"};
    for (size_t i = 0; i < sizeof good / sizeof good[0]; ++i) {
        CLEED_TEST_ASSERT(lattice_is_element(good[i]));
    }
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        CLEED_TEST_ASSERT(!lattice_is_element(bad[i]));
    }
    return 0;
}

/* h (a2 x a3) + k (a3 x a1) + l (a1 x a2) */
static int test_basis_normal(void)
{
    const basis_t basis = {{{2., 0., 0.}, {0., 3., 0.}, {0., 0., 4.}}};
    const miller_hkl_t hkl = {1., 2., 3.};
    coord_t *normal = basis_get_normal(&basis, &hkl);

    CLEED_TEST_ASSERT(normal != NULL);
    CLEED_TEST_ASSERT_NEAR(normal->x, 12., 1e-12);
    CLEED_TEST_ASSERT_NEAR(normal->y, 16., 1e-12);
    CLEED_TEST_ASSERT_NEAR(normal->z, 18., 1e-12);
    coord_free(normal);
    return 0;
}

int main(void)
{
    inf_stream = stderr;
    ctr_stream = stderr;

    if (test_basis_normal() != 0) {
        return 1;
    }
    if (test_lattice_setup_fcc_basic() != 0) {
        return 1;
    }
    if (test_lattice_setup_invalid_miller_indices() != 0) {
        return 1;
    }
    if (test_normals_and_planes() != 0 || test_normal_of_oblique_cell() != 0) {
        return 1;
    }
    if (test_second_atom() != 0 || test_reduction() != 0 || test_surface_of_skewed_cell() != 0 || test_elements() != 0) {
        return 1;
    }

    return 0;
}

