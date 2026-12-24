/* Regression tests for the LEED input readers: comment storage, incomplete
 * phase shift files and the number of energies. Run them in a build with
 * -fsanitize=address to detect overruns that do not change the results. */

// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "gh_stddef.h"
#include "leed.h"
#include "leed_def.h"
#include "leed_func.h"
#include "leed_comments.h"
#include "test_support.h"

int leed_leed_inp_phase(char *phaseinp, real *dr, leed_phs_t **p_phs_shifts);
int leed_leed_inp_phase_nd(char *phaseinp, real *dr, int t_type,
                           leed_phs_t **p_phs_shifts);

static int test_comments(void)
{
    char **comments = (char **)calloc(1, sizeof(char *));
    char line[64];
    char expected[128];
    int n;

    /* every length, so that some fill a malloc size class exactly */
    for (n = 0; n < 40; n++) {
        memset(line, 'x', sizeof(line));
        memcpy(line, "c: ", 3);
        line[3 + n] = '\n';
        line[4 + n] = '\0';
        CLEED_TEST_ASSERT(leed_comment_add(&comments, n, "file.bul", line) == 0);
        snprintf(expected, sizeof(expected), "(file.bul): %s", line + 2);
        CLEED_TEST_ASSERT(strcmp(comments[n], expected) == 0);
        CLEED_TEST_ASSERT(comments[n + 1] == NULL);
    }

    /* lines shorter than the identifier have no text */
    CLEED_TEST_ASSERT(leed_comment_add(&comments, n, "f", "c") == 0);
    CLEED_TEST_ASSERT(strcmp(comments[n], "(f): ") == 0);

    for (n = 0; comments[n] != NULL; n++) free(comments[n]);
    free(comments);
    return 0;
}

static int check_phases(const leed_phs_t *p)
{
    CLEED_TEST_ASSERT(p->neng == 2);
    CLEED_TEST_ASSERT(p->lmax == 3);
    /* no unit in the header: Hartree */
    CLEED_TEST_ASSERT_NEAR(p->eng_min, 1.0, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p->eng_max, 2.0, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p->pshift[0], 0.1, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p->pshift[1], -0.2, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p->pshift[2], -0.3, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p->pshift[3], 0.4, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p->pshift[4], 0.5, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p->pshift[5], 0.6, 1e-12);
    /* missing: must be zero, not left over from the previous line */
    CLEED_TEST_ASSERT(p->pshift[6] == 0.0);
    CLEED_TEST_ASSERT(p->pshift[7] == 0.0);
    return 0;
}

static int test_short_phase_line(void)
{
    static const char *path = "cleed_test_short.phs";
    char name[STRSZ];
    static char cwd[] = "CLEED_PHASE=.";   /* kept by putenv */
    real dr[4] = {0.0, 0.0, 0.0, 0.0};
    leed_phs_t *phs = NULL;
    int i;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path,
        "# comment\n2 3\n1.0\n 0.1000-0.2000-3.0E-01 4.0E-01\n"
        "2.0\n 0.5000 0.6000\n") == 0);
    CLEED_TEST_ASSERT(putenv(cwd) == 0);
    strcpy(name, "cleed_test_short");

    i = leed_leed_inp_phase(name, dr, &phs);
    CLEED_TEST_ASSERT(i == 0);
    CLEED_TEST_ASSERT(check_phases(phs + i) == 0);

    phs = NULL;
    i = leed_leed_inp_phase_nd(name, dr, 0, &phs);
    CLEED_TEST_ASSERT(i == 0);
    CLEED_TEST_ASSERT(check_phases(phs + i) == 0);

    cleed_test_remove_file(path);
    return 0;
}

static int test_phase_rows(void)
{
    char commas[] = "0.1000, 0.2000,-3.0D-01\n";
    char stars[] = " 0.1000 ****** 0.3000\n";
    char empty[] = "\n";
    real p[3];

    CLEED_TEST_ASSERT(leed_read_phase_row(commas, 3, p) == 0);
    CLEED_TEST_ASSERT_NEAR(p[0], 0.1, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p[1], 0.2, 1e-12);
    CLEED_TEST_ASSERT_NEAR(p[2], -0.3, 1e-12);

    CLEED_TEST_ASSERT(leed_read_phase_row(stars, 3, p) == 1);
    CLEED_TEST_ASSERT_NEAR(p[0], 0.1, 1e-12);
    CLEED_TEST_ASSERT(p[1] == 0.0);
    CLEED_TEST_ASSERT_NEAR(p[2], 0.3, 1e-12);

    CLEED_TEST_ASSERT(leed_read_phase_row(empty, 3, p) == 3);
    return 0;
}

/* 1 Rydberg = 0.5 Hartree; blank lines are skipped, an empty row ends the table */
static int test_rydberg(void)
{
    static const char *path = "cleed_test_ry.phs";
    static char cwd[] = "CLEED_PHASE=.";
    char name[STRSZ];
    real dr[4] = {0.0, 0.0, 0.0, 0.0};
    leed_phs_t *phs;
    int i;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path,
        "3 1 Ry\n2.0\n0.1 0.2\n\n4.0\n0.3 0.4\n4.0\n\n") == 0);
    CLEED_TEST_ASSERT(putenv(cwd) == 0);
    for (i = 0; i < 2; i++) {
        phs = NULL;
        strcpy(name, "cleed_test_ry");
        if (i == 0) leed_leed_inp_phase(name, dr, &phs);
        else leed_leed_inp_phase_nd(name, dr, 0, &phs);
        CLEED_TEST_ASSERT(phs->neng == 2);
        CLEED_TEST_ASSERT_NEAR(phs->eng_min, 1.0, 1e-12);
        CLEED_TEST_ASSERT_NEAR(phs->eng_max, 2.0, 1e-12);
        CLEED_TEST_ASSERT_NEAR(phs->pshift[3], 0.4, 1e-12);
    }
    cleed_test_remove_file(path);
    return 0;
}

/* a table with one energy is used as it is for higher energies */
static int test_one_energy(void)
{
    static const char *path = "cleed_test_single.phs";
    char name[STRSZ] = "cleed_test_single";
    real dr[4] = {0.0, 0.0, 0.0, 0.0};
    leed_phs_t *phs = NULL;
    mat *tl;

    /* the second energy has no phase shifts */
    CLEED_TEST_ASSERT(cleed_test_write_text_file(path,
        "2 1\n1.0\n 0.3000 0.2000\n2.0\n") == 0);
    CLEED_TEST_ASSERT(leed_leed_inp_phase(name, dr, &phs) == 0);
    CLEED_TEST_ASSERT(phs->neng == 1);
    tl = leed_par_mktl(NULL, phs, 1, 1.5);
    CLEED_TEST_ASSERT(tl != NULL);
    /* t = sin(delta) * exp(i*delta); rounded constants give a factor 1 - 7e-9 */
    CLEED_TEST_ASSERT_NEAR(tl[0]->rel[1], sin(0.3) * cos(0.3), 1e-7);
    CLEED_TEST_ASSERT_NEAR(tl[0]->iel[1], sin(0.3) * sin(0.3), 1e-7);
    CLEED_TEST_ASSERT_NEAR(tl[0]->iel[2], sin(0.2) * sin(0.2), 1e-7);
    cleed_test_remove_file(path);
    return 0;
}

/* the first energy of the table must not use the values before it */
static int test_first_energy(void)
{
    static const char *path = "cleed_test_first.phs";
    char name[STRSZ];
    real dr[4] = {0.0, 0.0, 0.0, 0.0};
    leed_phs_t *phs;
    mat *tl;
    int i;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path,
        "2 1\n1.0\n 0.3000 0.2000\n2.0\n 0.5000 0.4000\n") == 0);
    for (i = 0; i < 2; i++) {
        phs = NULL;
        leed_update_phase(0);
        strcpy(name, "cleed_test_first");
        if (i == 0) leed_leed_inp_phase(name, dr, &phs);
        else leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs);
        tl = (i == 0) ? leed_par_mktl(NULL, phs, 1, 1.0) : leed_par_mktl_nd(NULL, phs, 1, 1.0);
        CLEED_TEST_ASSERT_NEAR(tl[0]->iel[1], sin(0.3) * sin(0.3), 1e-7);
        CLEED_TEST_ASSERT_NEAR(tl[0]->iel[2], sin(0.2) * sin(0.2), 1e-7);
    }
    cleed_test_remove_file(path);
    return 0;
}

static int count(real ini, real fin, real stp)
{
    leed_energy_t eng;
    eng.ini = ini / HART;
    eng.fin = fin / HART;
    eng.stp = stp / HART;
    return leed_energy_count(&eng);
}

static int test_energy_count(void)
{
    CLEED_TEST_ASSERT(count(76., 86., 5.) == 3);
    CLEED_TEST_ASSERT(count(80., 140.1, 20.) == 4);
    CLEED_TEST_ASSERT(count(30., 250.1, 4.) == 56);
    CLEED_TEST_ASSERT(count(50., 50., 4.) == 1);
    CLEED_TEST_ASSERT(count(50., 50., 0.) == 1);
    CLEED_TEST_ASSERT(count(86., 76., 5.) == 0);
    CLEED_TEST_ASSERT(count(76., 86., -5.) == 0);
    CLEED_TEST_ASSERT(count(76., 86., 0.) == 0);
    return 0;
}

/* one beam, or l_max = 1 */
static int test_scalar_inverse(void)
{
    mat m = matalloc(NULL, 1, 1, NUM_COMPLEX);

    CLEED_TEST_ASSERT(m != NULL);
    m->rel[1] = 2.;
    m->iel[1] = 1.;
    m = matinv(m, m);
    CLEED_TEST_ASSERT(m != NULL);
    CLEED_TEST_ASSERT_NEAR(m->rel[1], 0.4, 1e-14);
    CLEED_TEST_ASSERT_NEAR(m->iel[1], -0.2, 1e-14);
    matfree(m);
    return 0;
}

/* matrix of an atom from a file */
static int read_atom_matrix(const char *path)
{
    mat m = leed_inp_mat_lm(NULL, 1, path);

    CLEED_TEST_ASSERT(m != NULL && m->rows == 4);
    /* row (1,-1), column (1,1), times the wave number */
    CLEED_TEST_ASSERT_NEAR(m->rel[(2 - 1) * 4 + 4], 0.5 * 2., 1e-12);
    CLEED_TEST_ASSERT_NEAR(m->iel[(2 - 1) * 4 + 4], -0.25 * 2., 1e-12);
    matfree(m);
    return 0;
}

static int test_atom_matrix(void)
{
    static const char *path = "cleed_test_matrix.dat";
    int failed;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path, "# text\n#\n1 2.\n1 -1 1 1 0 0 0.5 -0.25\n") == 0);
    failed = read_atom_matrix(path);
    cleed_test_remove_file(path);
    return failed;
}

/* v_exp is not changed by a line which begins with another letter */
static int test_exponent(void)
{
    static char path[] = "cleed_test_exponent.inp";
    leed_cryst_t bulk = {0};
    leed_var_t *v_par = NULL;
    leed_energy_t *e_par = NULL;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path, "ei: 50.\nef: 60.\nes: 5.\nve: 0.5\nlm: 7\nle: 3.\n") == 0);
    leed_inp_leed_read_par(&v_par, &e_par, &bulk, path);
    cleed_test_remove_file(path);
    CLEED_TEST_ASSERT(v_par->l_max == 7);
    CLEED_TEST_ASSERT_NEAR(v_par->vi_exp, 0.5, 1e-12);
    free(v_par);
    free(e_par);
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc > 1) return read_atom_matrix(argv[1]);
    if (test_atom_matrix() != 0) return 1;
    if (test_exponent() != 0) return 1;
    if (test_scalar_inverse() != 0) return 1;
    if (test_comments() != 0) return 1;
    if (test_short_phase_line() != 0) return 1;
    if (test_phase_rows() != 0) return 1;
    if (test_rydberg() != 0) return 1;
    if (test_one_energy() != 0) return 1;
    if (test_first_energy() != 0) return 1;
    if (test_energy_count() != 0) return 1;
    return 0;
}
