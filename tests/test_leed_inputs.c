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

/* text, and then n times the character c */
static void put(FILE *f, const char *text, size_t n, int c)
{
    fputs(text, f);
    while (n-- > 0) fputc(c, f);
}

/* Long lines, also with Windows line ends and without a newline at the end of the file. */
static int test_long_phase_lines(void)
{
    static const char *path = "cleed_test_long.phs";
    static char cwd[] = "CLEED_PHASE=.";
    real dr[4] = {0.0, 0.0, 0.0, 0.0};
    size_t n;

    CLEED_TEST_ASSERT(putenv(cwd) == 0);
    /* every length around the old limit of 255 and the first sizes of a growing buffer, then longer ones */
    for (n = 0; n <= 100000; n = (n < 800) ? n + 1 : n * 3) {
        char name[STRSZ] = "cleed_test_long";
        leed_phs_t *phs = NULL;
        FILE *f = fopen(path, "wb");

        CLEED_TEST_ASSERT(f != NULL);
        put(f, "#", n, '#');
        put(f, "\r\n2 1 eV", n, ' ');
        put(f, "\r\n27.2113962", n, ' ');
        put(f, "\r\n0.25", n, ' ');
        put(f, "-0.5\r\n", n, ' ');
        put(f, "\r\n54.4227924", n, ' ');
        put(f, "\n0.75 ", n, ' ');
        put(f, "1.5", n, ' ');       /* and no newline */
        CLEED_TEST_ASSERT(fclose(f) == 0);

        leed_update_phase(0);
        CLEED_TEST_ASSERT(leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs) == 0);
        CLEED_TEST_ASSERT(phs->neng == 2 && phs->lmax == 1);
        CLEED_TEST_ASSERT_NEAR(phs->eng_min * HART, 27.2113962, 1e-9);
        CLEED_TEST_ASSERT_NEAR(phs->eng_max * HART, 54.4227924, 1e-9);
        CLEED_TEST_ASSERT(phs->pshift[0] == 0.25 && phs->pshift[1] == -0.5);
        CLEED_TEST_ASSERT(phs->pshift[2] == 0.75 && phs->pshift[3] == 1.5);
        free(phs->input_file);
        free(phs->energy);
        free(phs->pshift);
        free(phs);
    }
    cleed_test_remove_file(path);
    return 0;
}

/* Count bytes including a newline. Exercise the boundary in a comment and a
   final phase row, with and without a newline, and one byte over it. */
static int test_phase_line_limit(const char *mode)
{
    const size_t limit = 1048576;
    const int over = strstr(mode, "over") != NULL;
    const int row = strstr(mode, "row") != NULL;
    const int newline = strstr(mode, "newline") != NULL;
    const int crlf = strstr(mode, "crlf") != NULL;
    const size_t ending = crlf ? 2 : (newline ? 1 : 0);
    static const char *path = "cleed_test_line_limit.phs";
    static char cwd[] = "CLEED_PHASE=.";
    char name[] = "cleed_test_line_limit";
    real dr[4] = {0, 0, 0, 0};
    leed_phs_t *phs = NULL;
    FILE *f = fopen(path, "wb");
    CLEED_TEST_ASSERT(f != NULL);
    if (!row) {
        put(f, "#", limit - 1 - ending + over, 'x');
        /* A comment must end before the header. */
        if (crlf) fputc('\r', f);
        fputc('\n', f);
    }
    fputs("2 0\n1\n0.25\n2\n", f);
    if (row) {
        put(f, "0.5", limit - 3 - ending + over, ' ');
        if (crlf) fputc('\r', f);
        if (newline || crlf) fputc('\n', f);
    } else fputs("0.5\n", f);
    CLEED_TEST_ASSERT(fclose(f) == 0);
    CLEED_TEST_ASSERT(putenv(cwd) == 0);
    leed_update_phase(0);
    CLEED_TEST_ASSERT(leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs) == 0);
    CLEED_TEST_ASSERT(phs->neng == 2 && phs->pshift[0] == 0.25 && phs->pshift[1] == 0.5);
    free(phs->input_file);
    free(phs->energy);
    free(phs->pshift);
    free(phs);
    cleed_test_remove_file(path);
    return 0;
}

/* A control byte after one complete energy must not silently shorten a table. */
static int test_phase_control(const char *mode)
{
    static const char *path = "cleed_test_control.phs";
    static char cwd[] = "CLEED_PHASE=.";
    char name[] = "cleed_test_control";
    real dr[4] = {0, 0, 0, 0};
    leed_phs_t *phs = NULL;
    FILE *f = fopen(path, "wb");
    CLEED_TEST_ASSERT(f != NULL);
    fputs("2 0\r\n1\r\n0.25\r\n", f);
    fputc(strstr(mode, "nul") ? 0 : 26, f);
    fputs("2\r\n0.5\r\n", f);
    CLEED_TEST_ASSERT(fclose(f) == 0);
    CLEED_TEST_ASSERT(putenv(cwd) == 0);
    leed_update_phase(0);
    return leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs);
}

/* The old 255-byte read cut the final number to 0. without a warning.
   Check both the parsed value and the scattering formula independently. */
static int test_last_phase_value(void)
{
    static const char *path = "cleed_test_final_phase.phs";
    static char cwd[] = "CLEED_PHASE=.";
    char name[] = "cleed_test_final_phase";
    real dr[4] = {0, 0, 0, 0};
    leed_phs_t *phs = NULL;
    mat *tl;
    FILE *f = fopen(path, "wb");
    CLEED_TEST_ASSERT(f != NULL);
    /* A high byte in a comment is data, not EOF on signed-char systems. */
    fputs("#", f);
    fputc(0xff, f);
    fputc('\n', f);
    put(f, "2 0\n1\n0.375\n2\n", 253, ' ');
    fputs("0.125\n", f);
    CLEED_TEST_ASSERT(fclose(f) == 0);
    CLEED_TEST_ASSERT(putenv(cwd) == 0);
    leed_update_phase(0);
    CLEED_TEST_ASSERT(leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs) == 0);
    CLEED_TEST_ASSERT(phs->neng == 2);
    CLEED_TEST_ASSERT_NEAR(phs->pshift[1], 0.125, 1e-12);
    tl = leed_par_mktl_nd(NULL, phs, 1, 1.5);
    CLEED_TEST_ASSERT(tl != NULL);
    /* The rounded constants in the scattering calculation account for 1e-7. */
    CLEED_TEST_ASSERT_NEAR(tl[0]->rel[1], sin(0.25) * cos(0.25), 1e-7);
    CLEED_TEST_ASSERT_NEAR(tl[0]->iel[1], sin(0.25) * sin(0.25), 1e-7);
    cleed_test_remove_file(path);
    return 0;
}

/* 1 Rydberg = 0.5 Hartree; blank lines are skipped, an empty row ends the table */
static int test_rydberg(void)
{
    static const char *path = "cleed_test_ry.phs";
    static char cwd[] = "CLEED_PHASE=.";
    char name[STRSZ];
    real dr[4] = {0.0, 0.0, 0.0, 0.0};
    leed_phs_t *phs = NULL;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path,
        "3 1 Ry\n2.0\n0.1 0.2\n\n4.0\n0.3 0.4\n4.0\n\n") == 0);
    CLEED_TEST_ASSERT(putenv(cwd) == 0);
    strcpy(name, "cleed_test_ry");
    leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs);
    CLEED_TEST_ASSERT(phs->neng == 2);
    CLEED_TEST_ASSERT_NEAR(phs->eng_min, 1.0, 1e-12);
    CLEED_TEST_ASSERT_NEAR(phs->eng_max, 2.0, 1e-12);
    CLEED_TEST_ASSERT_NEAR(phs->pshift[3], 0.4, 1e-12);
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
    CLEED_TEST_ASSERT(leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs) == 0);
    CLEED_TEST_ASSERT(phs->neng == 1);
    tl = leed_par_mktl_nd(NULL, phs, 1, 1.5);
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
    leed_phs_t *phs = NULL;
    mat *tl;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path,
        "2 1\n1.0\n 0.3000 0.2000\n2.0\n 0.5000 0.4000\n") == 0);
    leed_update_phase(0);
    strcpy(name, "cleed_test_first");
    leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs);
    tl = leed_par_mktl_nd(NULL, phs, 1, 1.0);
    CLEED_TEST_ASSERT_NEAR(tl[0]->iel[1], sin(0.3) * sin(0.3), 1e-7);
    CLEED_TEST_ASSERT_NEAR(tl[0]->iel[2], sin(0.2) * sin(0.2), 1e-7);
    cleed_test_remove_file(path);
    return 0;
}

/* s, p and d waves between two energies. The numbers of the d wave change quickly, but do not jump. */
static int check_jumps(const char *text, const double *expected)
{
    static const char *path = "cleed_test_jump.phs";
    char name[STRSZ] = "cleed_test_jump";
    real dr[4] = {0.0, 0.0, 0.0, 0.0};
    const real energies[] = {1.0, 1.25, 2.0, 2.5, 3.5};           /* the last one is above the table */
    leed_phs_t *phs = NULL;
    mat *tl = NULL;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(path, text) == 0);
    leed_update_phase(0);
    CLEED_TEST_ASSERT(leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs) == 0);
    for (int i = 0; i < 5; i++) {
        tl = leed_par_mktl_nd(tl, phs, 2, energies[i]);
        CLEED_TEST_ASSERT(tl != NULL);
        for (int l = 0; l < 3; l++) {
            const double delta = expected[3 * i + l];
            CLEED_TEST_ASSERT_NEAR(tl[0]->rel[l + 1], sin(delta) * cos(delta), 1e-7);
            CLEED_TEST_ASSERT_NEAR(tl[0]->iel[l + 1], sin(delta) * sin(delta), 1e-7);
        }
    }
    cleed_test_remove_file(path);
    return 0;
}

/* delta and delta + pi are the same phase shift, so a jump by pi must not be interpolated */
static int test_phase_jumps(void)
{
    static const double expected[] = {-1.5, 1.4, 0.5, -1.525, 1.45, 1.025, -1.6, 1.6, 2.6, -1.65, 1.65, 2.65, -1.75, 1.75, 2.75};

    CLEED_TEST_ASSERT(check_jumps("3 2\n1.\n-1.5 1.4 0.5\n2.\n-1.6 1.6 2.6\n3.\n-1.7 1.7 2.7\n", expected) == 0);
    /* the same with values between -pi/2 and pi/2 for s and p waves, where the d wave has a real change of 2.1 */
    CLEED_TEST_ASSERT(check_jumps("3 2\n1.\n-1.5 1.4 0.5\n2.\n1.541592654 -1.541592654 2.6\n"
                                  "3.\n1.441592654 -1.441592654 2.7\n", expected) == 0);
    /* back again, and two times pi */
    CLEED_TEST_ASSERT(check_jumps("3 2\n1.\n-1.5 1.4 0.5\n2.\n1.541592654 1.6 2.6\n"
                                  "3.\n-1.7 -4.583185307 2.7\n", expected) == 0);
    return 0;
}

/* A phase shift which rises by nearly pi can be a sharp resonance. It is only a jump if the phase shift falls around it. */
static int test_resonance_or_jump(void)
{
    /* flat and rising neighbours, and a jump behind and in front of a falling phase shift. The last energy, 3.5, is above
       the tables with less than four energies, so it is extrapolated. */
    static const double four[] = {0., 0.1, -1.4, 0., 0.125, -1.425, 0., 0.2, -1.5, 1.5, 1.6, -1.55, 3., 3.1, -1.65};
    static const double three[] = {0., 0.1, -1.4, 0., 0.125, -1.425, 0., 0.2, -1.5, 1.5, 1.6, -1.55, 4.5, 4.4, -1.65};
    static const double two[] = {0., 0.1, 1.5, 0.75, 0.825, 1.570796327, 3., 3., 1.783185307, 4.5, 4.45, 1.924777961,
                                 7.5, 7.35, 2.207963268};

    CLEED_TEST_ASSERT(check_jumps("4 2\n1.\n0. 0.1 -1.4\n2.\n0. 0.2 -1.5\n3.\n3. 3. 1.541592654\n"
                                  "4.\n3. 3.2 1.441592654\n", four) == 0);
    CLEED_TEST_ASSERT(check_jumps("3 2\n1.\n0. 0.1 -1.4\n2.\n0. 0.2 -1.5\n3.\n3. 3. 1.541592654\n", three) == 0);
    /* Without neighbours, a rise stays. A fall is always a jump: a phase shift cannot fall so fast. */
    CLEED_TEST_ASSERT(check_jumps("2 2\n1.\n0. 0.1 1.5\n2.\n3. 3. -1.358407346\n", two) == 0);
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
    if (argc > 1 && strncmp(argv[1], "--limit-", 8) == 0) return test_phase_line_limit(argv[1]);
    if (argc > 1 && strncmp(argv[1], "--control-", 10) == 0) return test_phase_control(argv[1]);
    if (argc > 1 && strcmp(argv[1], "--last-phase") == 0) return test_last_phase_value();
    if (argc > 1) return read_atom_matrix(argv[1]);
    if (test_atom_matrix() != 0) return 1;
    if (test_exponent() != 0) return 1;
    if (test_scalar_inverse() != 0) return 1;
    if (test_comments() != 0) return 1;
    if (test_short_phase_line() != 0) return 1;
    if (test_phase_rows() != 0) return 1;
    if (test_long_phase_lines() != 0) return 1;
    if (test_rydberg() != 0) return 1;
    if (test_one_energy() != 0) return 1;
    if (test_first_energy() != 0) return 1;
    if (test_phase_jumps() != 0) return 1;
    if (test_resonance_or_jump() != 0) return 1;
    if (test_energy_count() != 0) return 1;
    return 0;
}
