/* Stand-in for the Rust program phsh in the tests of csearch --candidate-phases. It prints the line of --version,
   decides by the height of the first atom what happens, and starts PHASESHIFTS_LEED for the curves.

   FAKE_PHSH_VERSION    another line for --version
   FAKE_PHSH_BELOW      a height below this one is a forbidden structure (exit code 6)
   FAKE_PHSH_ABOVE      the same for a height above this one
   FAKE_PHSH_FAIL       a height above this one: exit code 7
   FAKE_PHSH_SILENT     a height above this one: exit code 0 without a result */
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

static int above(const char *name, double z)
{
    const char *limit = getenv(name);
    return limit != NULL && z > atof(limit);
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        const char *version = getenv("FAKE_PHSH_VERSION");
        puts(version != NULL ? version : "phsh 0.0.0 (Rust program), stand-in of the tests");
        return 0;
    }

    const char *bulk = arg_value(argc, argv, "-b");
    const char *par = arg_value(argc, argv, "-i");
    const char *out = arg_value(argc, argv, "-o");
    const char *leed = getenv("PHASESHIFTS_LEED");
    if (bulk == NULL || par == NULL || out == NULL || leed == NULL) {
        return 2;
    }

    double z = 0.;
    char line[2048];
    FILE *in = fopen(par, "r");
    while (in != NULL && fgets(line, (int)sizeof(line), in) != NULL) {
        if (sscanf(line, "po: %*s %*f %*f %lf", &z) == 1) {
            break;
        }
    }
    if (in == NULL) {
        return 2;
    }
    fclose(in);

    const char *below = getenv("FAKE_PHSH_BELOW");
    if ((below != NULL && z < atof(below)) || above("FAKE_PHSH_ABOVE", z)) {
        (void)remove(out);
        return 6;
    }
    if (above("FAKE_PHSH_FAIL", z)) {
        (void)remove(out);
        return 7;
    }
    if (above("FAKE_PHSH_COMMENT", z)) {
        FILE *result = fopen(out, "w");
        if (result == NULL) return 2;
        fputs("# incomplete\n  # another comment\n\n", result);
        fclose(result);
        return 0;
    }
    if (above("FAKE_PHSH_PARTIAL", z)) {
        FILE *result = fopen(out, "w");
        if (result == NULL) return 2;
        fputs("1.0", result);
        fclose(result);
        return 7;
    }
    if (above("FAKE_PHSH_SILENT", z)) {
        (void)remove(out);
        return 0;
    }

#ifdef _WIN32
    (void)snprintf(line, sizeof(line), "cmd /S /C \"\"%s\" -b \"%s\" -i \"%s\" -o \"%s\"\"", leed, bulk, par, out);
#else
    (void)snprintf(line, sizeof(line), "\"%s\" -b \"%s\" -i \"%s\" -o \"%s\"", leed, bulk, par, out);
#endif
    return system(line) != 0;
}
