// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

static const char *arg_value(int argc, char **argv, const char *key)
{
    for (int i = 1; i + 1 < argc; i++) {
        if (strcmp(argv[i], key) == 0) {
            return argv[i + 1];
        }
    }
    return NULL;
}

static int ends_with(const char *s, const char *suffix)
{
    const size_t slen = strlen(s);
    const size_t tlen = strlen(suffix);
    if (slen < tlen) {
        return 0;
    }
    return memcmp(s + slen - tlen, suffix, tlen) == 0;
}

static void replace_suffix(char *path, size_t cap, const char *suffix, const char *replacement)
{
    size_t len = strlen(path);
    size_t slen = strlen(suffix);
    if (len < slen) {
        return;
    }
    if (!ends_with(path, suffix)) {
        return;
    }
    path[len - slen] = '\0';
    (void)snprintf(path + (len - slen), cap - (len - slen), "%s", replacement);
}

static int read_first_po_z(const char *par_path, double *out_z)
{
    FILE *fp = fopen(par_path, "rb");
    if (fp == NULL) {
        return -1;
    }

    char line[512];
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        if (strncmp(line, "po:", 3) != 0) {
            continue;
        }

        char name[128];
        double x = 0.0, y = 0.0, z = 0.0;
        if (sscanf(line, "po: %127s %lf %lf %lf", name, &x, &y, &z) == 4) {
            fclose(fp);
            *out_z = z;
            return 0;
        }
    }

    fclose(fp);
    return -1;
}

/* Were the rough settings of the scan used? The LEED program copies the lines with l_max. */
static int is_rough(const char *res_path)
{
    FILE *fp = fopen(res_path, "rb");
    char line[512];
    int rough = 0;

    while (fp != NULL && fgets(line, (int)sizeof(line), fp) != NULL) {
        if (strncmp(line, "lm:", 3) == 0) {
            rough = strncmp(line, "lm: 4", 5) == 0;
        }
    }
    if (fp != NULL) {
        fclose(fp);
    }
    return rough;
}

int main(int argc, char **argv)
{
    const char *res_path = arg_value(argc, argv, "-t");
    if (res_path == NULL) {
        fprintf(stderr, "fake_csearch_rfac: missing -t <res>\n");
        return 2;
    }

    FILE *res = fopen(res_path, "rb");
    const int first = (res != NULL) ? fgetc(res) : EOF;
    if (res != NULL) {
        fclose(res);
    }
    if (first == EOF) {
        fprintf(stderr, "fake_csearch_rfac: no curves in %s\n", res_path);
        return 5;
    }

    char par_path[1024];
    (void)snprintf(par_path, sizeof(par_path), "%s", res_path);
    replace_suffix(par_path, sizeof(par_path), ".res", ".par");

    double z = 0.0;
    if (read_first_po_z(par_path, &z) != 0) {
        fprintf(stderr, "fake_csearch_rfac: failed to read z from %s\n", par_path);
        return 3;
    }

    /*
     * Create a small, smooth objective with a minimum near z=1.2.
     * csearch passes the R factor value to its optimisers (y), and expects
     * the R-factor program stdout to contain at least three numbers:
     *   rfac rr shift
     *
     * sr_evalrf parses: rfac (1st) and shift (3rd), skipping rr (2nd).
     * sr_er parses: rfac (1st) and rr (2nd).
     */
    const double target_z = 1.2;
    const double dz = z - target_z;
    /* A rough value is always better than an exact one: it must never become the result. */
    const double rfac = (is_rough(res_path) ? 0.01 : 0.10) + (dz * dz) +
                        (getenv("FAKE_RFAC_HIGH") != NULL ? 1000000.0 : 0.0);
    const double rr = 0.25;
    const double shift = 0.25;

    if (getenv("FAKE_CSEARCH_NAN") != NULL) {
        printf("nan nan %.6f\n", shift);
        return 0;
    }
    printf("%.6f %.6f %.6f\n", rfac, rr, shift);

    /* the options, so that the test sees them in the .dum file */
    const char *type = arg_value(argc, argv, "-r");
    const char *shifts = arg_value(argc, argv, "-s");
    int lost = 0;
    for (int i = 1; i < argc; i++) {
        lost |= strcmp(argv[i], "-l") == 0;
    }
    printf("# -r %s -s %s%s\n", type ? type : "", shifts ? shifts : "", lost ? " -l" : "");
    return 0;
}

