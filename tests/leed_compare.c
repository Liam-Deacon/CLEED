/*
 * leed_compare FILE1 FILE2 BULK TOLERANCE [TOLERANCE2]
 *
 * Compare the intensities in two result files of cleed_sym or cleed_nsym.
 * Every beam of FILE1 must be in FILE2 and agree within TOLERANCE * strongest
 * beam. FILE1 may list only one of several equivalent beams (cleed_sym): every
 * other beam of FILE2 must be equivalent to a beam of FILE1 by the symmetry
 * (sr, sm) in the bulk input file BULK, and have the same intensities at all
 * energies, within TOLERANCE2 (default: TOLERANCE). No two beams of FILE1 may
 * be equivalent.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BEAMS 2000
#define MAX_ENERGIES 10
#define MAX_MIRRORS 12
#define MAX_EQUIVALENT 24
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

/* symmetry of the surface; k = h * b[0] + k * b[1]: parallel wave vector */
static struct {
    double b[2][2];
    int n_rot, n_mirror;
    double mirror[MAX_MIRRORS];     /* angles of the mirror lines */
} sym;

static void read_symmetry(const char *path)
{
    static char line[LINE_SIZE];
    double a[2][2], x, y, det;
    FILE *f = fopen(path, "r");
    int i, n = 0;

    if (f == NULL) { perror(path); exit(1); }
    sym.n_rot = 1;
    while (fgets(line, sizeof(line), f) != NULL) {
        for (i = 0; i < 2; i++)
            if (line[0] == 'a' && line[1] == '1' + i && line[2] == ':' &&
                sscanf(line + 3, "%lf %lf", &a[i][0], &a[i][1]) == 2) n++;
        sscanf(line, "sr: %d", &sym.n_rot);
        if (sym.n_mirror < MAX_MIRRORS && sscanf(line, "sm: %lf %lf", &x, &y) == 2)
            sym.mirror[sym.n_mirror++] = atan2(y, x);
    }
    fclose(f);
    if (n != 2 || sym.n_rot < 1) {
        fprintf(stderr, "%s: a1, a2 or sr is wrong\n", path);
        exit(1);
    }
    det = a[0][0] * a[1][1] - a[0][1] * a[1][0];
    sym.b[0][0] =  a[1][1] / det; sym.b[0][1] = -a[1][0] / det;
    sym.b[1][0] = -a[0][1] / det; sym.b[1][1] =  a[0][0] / det;
}

/* Is there a combination of rotations and reflections from beam p to beam q? */
static int equivalent(const double p[2], const double q[2])
{
    double found[MAX_EQUIVALENT][2], goal[2], limit;
    int i, m, n, next, n_found = 1;

    for (i = 0; i < 2; i++) {
        found[0][i] = p[0] * sym.b[0][i] + p[1] * sym.b[1][i];
        goal[i] = q[0] * sym.b[0][i] + q[1] * sym.b[1][i];
    }
    limit = 1e-3 * (hypot(sym.b[0][0], sym.b[0][1]) + hypot(found[0][0], found[0][1]));

    for (next = 0; next < n_found; next++) {
        if (hypot(found[next][0] - goal[0], found[next][1] - goal[1]) < limit) return 1;
        for (m = -1; m < sym.n_mirror; m++) {
            const double angle = (m >= 0) ? 2.0 * sym.mirror[m] : 2.0 * acos(-1.0) / sym.n_rot;
            const double x = found[next][0], y = (m >= 0) ? -found[next][1] : found[next][1];
            const double x_new = cos(angle) * x - sin(angle) * y;
            const double y_new = sin(angle) * x + cos(angle) * y;
            for (n = 0; n < n_found; n++)
                if (hypot(found[n][0] - x_new, found[n][1] - y_new) < limit) break;
            if (n == n_found && n_found < MAX_EQUIVALENT) {
                found[n_found][0] = x_new;
                found[n_found++][1] = y_new;
            }
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    struct result *a = &results[0], *b = &results[1];
    double tolerance, tolerance2, peak[MAX_ENERGIES], diff, best, max_diff = 0.0;
    int e, i, j;

    if (argc != 5 && argc != 6) {
        fprintf(stderr, "usage: leed_compare FILE1 FILE2 BULK TOLERANCE [TOLERANCE2]\n");
        return 1;
    }
    read_result(argv[1], a);
    read_result(argv[2], b);
    read_symmetry(argv[3]);
    tolerance = atof(argv[4]);
    tolerance2 = (argc == 6) ? atof(argv[5]) : tolerance;

    if (a->n_beams == 0 || a->n_energies == 0 || a->n_energies != b->n_energies) {
        fprintf(stderr, "%d beams, %d and %d energies\n", a->n_beams, a->n_energies, b->n_energies);
        return 1;
    }
    for (i = 0; i < a->n_beams; i++)
        for (j = 0; j < i; j++)
            if (equivalent(a->index[i], a->index[j])) {
                fprintf(stderr, "beams (%g,%g) and (%g,%g) are equivalent\n", a->index[i][0],
                        a->index[i][1], a->index[j][0], a->index[j][1]);
                return 1;
            }
    for (e = 0; e < a->n_energies; e++) {
        if (fabs(a->energy[e] - b->energy[e]) > 1e-3) {
            fprintf(stderr, "energies %g and %g\n", a->energy[e], b->energy[e]);
            return 1;
        }
        for (peak[e] = 0.0, j = 0; j < b->n_beams; j++) peak[e] = fmax(peak[e], b->intensity[e][j]);
        for (i = 0; i < a->n_beams; i++) {
            for (j = 0; j < b->n_beams; j++)
                if (fabs(a->index[i][0] - b->index[j][0]) < 1e-3 &&
                    fabs(a->index[i][1] - b->index[j][1]) < 1e-3) break;
            if (j == b->n_beams) {
                fprintf(stderr, "beam (%g,%g) is missing\n", a->index[i][0], a->index[i][1]);
                return 1;
            }
            diff = fabs(a->intensity[e][i] - b->intensity[e][j]) / peak[e];
            if (!(diff <= tolerance)) {
                fprintf(stderr, "beam (%g,%g), energy %d: %g and %g\n", a->index[i][0],
                        a->index[i][1], e, a->intensity[e][i], b->intensity[e][j]);
                return 1;
            }
            max_diff = fmax(max_diff, diff);
        }
    }
    for (j = 0; j < b->n_beams; j++) {
        for (best = 1.0, i = 0; i < a->n_beams; i++) {
            if (!equivalent(a->index[i], b->index[j])) continue;
            for (diff = 0.0, e = 0; e < a->n_energies; e++) {
                double d = fabs(a->intensity[e][i] - b->intensity[e][j]) / peak[e];
                diff = fmax(diff, isnan(d) ? 1.0 : d);
            }
            best = fmin(best, diff);
        }
        if (!(best <= tolerance2)) {
            fprintf(stderr, "beam (%g,%g) has no equivalent beam (difference %.1e)\n",
                    b->index[j][0], b->index[j][1], best);
            return 1;
        }
    }
    printf("%d beams, largest difference %.1e\n", a->n_beams, max_diff);
    return 0;
}
