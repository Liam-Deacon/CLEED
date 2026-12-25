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

/* The rough settings of the scan are the last line with l_max in the bulk file. */
static int is_rough(const char *bulk_path)
{
    char line[512];
    int rough = 0;
    FILE *in = (bulk_path != NULL) ? fopen(bulk_path, "rb") : NULL;

    while (in != NULL && fgets(line, (int)sizeof(line), in) != NULL) {
        if (strncmp(line, "lm:", 3) == 0) {
            rough = strncmp(line, "lm: 4", 5) == 0;
        }
    }
    if (in != NULL) {
        fclose(in);
    }
    return rough;
}

int main(int argc, char **argv)
{
    const char *out_path = arg_value(argc, argv, "-o");
    if (out_path == NULL) {
        fprintf(stderr, "fake_csearch_leed: missing -o <output>\n");
        return 2;
    }

    if (is_rough(arg_value(argc, argv, "-b"))) {
        fprintf(stderr, "fake_csearch_leed: message for a rough structure\n");
        if (getenv("FAKE_CSEARCH_FAIL") != NULL) {
            return 4;
        }
    }

    /* an exact calculation which says nothing, but does not write its file */
    if (getenv("FAKE_CSEARCH_NO_CURVES") != NULL && !is_rough(arg_value(argc, argv, "-b"))) {
        return 0;
    }

    FILE *fp = fopen(out_path, "wb");
    if (fp == NULL) {
        fprintf(stderr, "fake_csearch_leed: failed to open output: %s\n", out_path);
        return 3;
    }

    fputs("# fake cleed output for csearch e2e tests\n", fp);

    /* the atoms, so that the test sees to which geometry the output belongs */
    const char *in_path = arg_value(argc, argv, "-i");
    FILE *in = (in_path != NULL) ? fopen(in_path, "rb") : NULL;
    if (in != NULL) {
        char line[512];
        while (fgets(line, (int)sizeof(line), in) != NULL) {
            if (strncmp(line, "po:", 3) == 0) {
                fputs(line, fp);
            }
        }
        fclose(in);
    }

    /* and l_max of the bulk file, so that the test sees which settings were used */
    const char *bulk_path = arg_value(argc, argv, "-b");
    in = (bulk_path != NULL) ? fopen(bulk_path, "rb") : NULL;
    if (in != NULL) {
        char line[512];
        while (fgets(line, (int)sizeof(line), in) != NULL) {
            if (strncmp(line, "lm:", 3) == 0) {
                fputs(line, fp);
            }
        }
        fclose(in);
    }
    fclose(fp);
    return 0;
}

