/*
 * leed_compare FILE1 FILE2 TOLERANCE
 *
 * Compare the intensities in two result files of cleed_sym or cleed_nsym.
 * Every beam of FILE1 must be in FILE2 and agree within TOLERANCE * strongest
 * beam. FILE1 may list only one of several equivalent beams (cleed_sym),
 * therefore every intensity of FILE2 must occur in FILE1.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BEAMS 2000
#define MAX_ENERGIES 10
#define LINE_SIZE (20 * MAX_BEAMS)

struct result {
    int n_beams, n_energies;
    double index[MAX_BEAMS][2];
    double energy[MAX_ENERGIES];
    double intensity[MAX_ENERGIES][MAX_BEAMS];
};

static struct result results[2];

static void read_result(const char *path, struct result *r)
{
    static char line[LINE_SIZE];
    FILE *f = fopen(path, "r");
    char *p, *end;
    int i;

    if (f == NULL) { perror(path); exit(1); }
    while (fgets(line, sizeof(line), f) != NULL) {
        if (strncmp(line, "#bi", 3) == 0) {
            if (r->n_beams == MAX_BEAMS ||
                sscanf(line, "#bi %*d %lf %lf", &r->index[r->n_beams][0],
                       &r->index[r->n_beams][1]) != 2) {
                fprintf(stderr, "%s: cannot use: %s", path, line);
                exit(1);
            }
            r->n_beams++;
        } else if (line[0] != '#' && line[strspn(line, " \r\n")] != '\0') {
            if (r->n_energies == MAX_ENERGIES) { fprintf(stderr, "too many energies\n"); exit(1); }
            r->energy[r->n_energies] = strtod(line, &p);
            for (i = 0; i < r->n_beams; i++, p = end) {
                r->intensity[r->n_energies][i] = strtod(p, &end);
                if (end == p) { fprintf(stderr, "%s: incomplete row\n", path); exit(1); }
            }
            r->n_energies++;
        }
    }
    fclose(f);
}

int main(int argc, char *argv[])
{
    struct result *a = &results[0], *b = &results[1];
    double tolerance, peak, diff, max_diff = 0.0;
    int e, i, j;

    if (argc != 4) { fprintf(stderr, "usage: leed_compare FILE1 FILE2 TOLERANCE\n"); return 1; }
    read_result(argv[1], a);
    read_result(argv[2], b);
    tolerance = atof(argv[3]);

    if (a->n_beams == 0 || a->n_energies == 0 || a->n_energies != b->n_energies) {
        fprintf(stderr, "%d beams, %d and %d energies\n", a->n_beams, a->n_energies, b->n_energies);
        return 1;
    }
    for (e = 0; e < a->n_energies; e++) {
        if (fabs(a->energy[e] - b->energy[e]) > 1e-3) {
            fprintf(stderr, "energies %g and %g\n", a->energy[e], b->energy[e]);
            return 1;
        }
        for (peak = 0.0, j = 0; j < b->n_beams; j++) peak = fmax(peak, b->intensity[e][j]);
        for (i = 0; i < a->n_beams; i++) {
            for (j = 0; j < b->n_beams; j++)
                if (fabs(a->index[i][0] - b->index[j][0]) < 1e-3 &&
                    fabs(a->index[i][1] - b->index[j][1]) < 1e-3) break;
            if (j == b->n_beams) {
                fprintf(stderr, "beam (%g,%g) is missing\n", a->index[i][0], a->index[i][1]);
                return 1;
            }
            diff = fabs(a->intensity[e][i] - b->intensity[e][j]) / peak;
            if (!(diff <= tolerance)) {
                fprintf(stderr, "beam (%g,%g), energy %d: %g and %g\n", a->index[i][0],
                        a->index[i][1], e, a->intensity[e][i], b->intensity[e][j]);
                return 1;
            }
            max_diff = fmax(max_diff, diff);
        }
        for (j = 0; j < b->n_beams; j++) {
            for (diff = 1.0, i = 0; i < a->n_beams; i++)
                diff = fmin(diff, fabs(a->intensity[e][i] - b->intensity[e][j]) / peak);
            if (!(diff <= tolerance)) {
                fprintf(stderr, "no beam equivalent to (%g,%g), energy %d\n",
                        b->index[j][0], b->index[j][1], e);
                return 1;
            }
        }
    }
    printf("%d beams, largest difference %.1e\n", a->n_beams, max_diff);
    return 0;
}
