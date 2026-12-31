/* Exercise the phase reader with a real stdio error at controlled byte offsets.
   This executable compiles the reader separately so only its getc is wrapped. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static size_t fail_after;
static size_t bytes_read;
static int injected_getc(FILE *stream)
{
    if (bytes_read == 0) setvbuf(stream, NULL, _IONBF, 0);
    if (bytes_read == fail_after) {
        close(fileno(stream));
        bytes_read++;
    }
    else bytes_read++;
    return fgetc(stream);
}
#define getc injected_getc
#include "../src/leed_nsym/linpphasend.c"
#undef getc

int main(int argc, char **argv)
{
    char path[80];
    char name[80];
    real dr[4] = {0, 0, 0, 0};
    leed_phs_t *phs = NULL;
    FILE *f;
    if (argc != 2) return 2;
    if (strcmp(argv[1], "header") == 0) fail_after = 1;
    else if (strcmp(argv[1], "energy") == 0) fail_after = strlen("2 0\n1\n0.25\n");
    else if (strcmp(argv[1], "row") == 0) fail_after = strlen("2 0\n1\n0.25\n2\n0.");
    else return 2;
    snprintf(name, sizeof(name), "cleed_test_read_error_%s", argv[1]);
    snprintf(path, sizeof(path), "%s.phs", name);
    f = fopen(path, "wb");
    if (!f) return 2;
    fputs("2 0\n1\n0.25\n2\n0.5\n", f);
    if (fclose(f) != 0 || setenv("CLEED_PHASE", ".", 1) != 0) return 2;
    leed_leed_inp_phase_nd(name, dr, T_DIAG, &phs);
    remove(path);
    return 0; /* Reaching this point means the read error was accepted. */
}
