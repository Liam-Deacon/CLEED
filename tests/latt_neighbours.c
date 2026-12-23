/*
 * latt_neighbours FILE DISTANCE NUMBER [A CENTRES H K L LAYERS IMAGE]
 *
 * Check the atoms written by latt: no two atoms are closer than DISTANCE, and
 * at least one atom (inside the sample) has NUMBER neighbours at DISTANCE.
 *
 * For an fcc (CENTRES = 4) or bcc (2) crystal with the lattice constant A: the
 * first of LAYERS layers is at z = 0, and all layers have the distance of the
 * lattice planes (H,K,L). If IMAGE is not 0, the atoms fill this square.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_ATOMS 10000

static int compare(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x < y) - (x > y);
}

/* returns 0 if the layers are right */
static int check_layers(double r[][3], int n, char *arg[])
{
    static double z[MAX_ATOMS];
    double a = atof(arg[0]), image = atof(arg[6]), d, number;
    int centres = atoi(arg[1]), h = atoi(arg[2]), k = atoi(arg[3]), l = atoi(arg[4]);
    int i, layers = 1;

    /* shortest vector of the reciprocal lattice (h, k, l without common factor) */
    d = a / sqrt(h * h + k * k + l * l);
    if (centres == 4 && !(h % 2 && k % 2 && l % 2)) d /= 2.0;
    if (centres == 2 && (h + k + l) % 2) d /= 2.0;

    for (i = 0; i < n; i++) z[i] = r[i][2];
    qsort(z, n, sizeof(double), compare);
    for (i = 1; i < n; i++) {
        if (z[i - 1] - z[i] < 0.01) continue;
        layers++;
        if (fabs(z[i - 1] - z[i] - d) > 0.0021) {
            fprintf(stderr, "layers at %.3f and %.3f instead of %.4f\n", z[i - 1], z[i], d);
            return 1;
        }
    }
    if (fabs(z[0]) > 0.001 || layers != atoi(arg[5])) {
        fprintf(stderr, "%d layers from %.3f\n", layers, z[0]);
        return 1;
    }
    number = layers * image * image * d / (a * a * a / centres);
    /* a row of atoms at the edge of the square may be included or not */
    if (image > 0.0 && fabs(n - number) > 0.2 * number) {
        fprintf(stderr, "%d atoms instead of about %.0f\n", n, number);
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    static double r[MAX_ATOMS][3];
    char line[256], name[16];
    double distance, d;
    int i, j, n = 0, listed = 0, count, most = 0, expected;
    FILE *f;

    if ((argc != 4 && argc != 11) || (f = fopen(argv[1], "r")) == NULL) {
        fprintf(stderr, "usage: latt_neighbours FILE DISTANCE NUMBER [A CENTRES H K L LAYERS IMAGE]\n");
        return 1;
    }
    distance = atof(argv[2]);
    expected = atoi(argv[3]);
    if (fgets(line, sizeof(line), f) != NULL) listed = atoi(line);
    while (n < MAX_ATOMS && fgets(line, sizeof(line), f) != NULL)
        if (line[0] != '#' &&
            sscanf(line, "%15s %lf %lf %lf", name, &r[n][0], &r[n][1], &r[n][2]) == 4) n++;
    fclose(f);

    for (i = 0; i < n; i++) {
        for (count = 0, j = 0; j < n; j++) {
            if (i == j) continue;
            d = sqrt(pow(r[i][0] - r[j][0], 2) + pow(r[i][1] - r[j][1], 2) + pow(r[i][2] - r[j][2], 2));
            if (d < distance - 0.01) {
                fprintf(stderr, "atoms %d and %d: distance %.3f\n", i, j, d);
                return 1;
            }
            if (d < distance + 0.01) count++;
        }
        if (count > most) most = count;
    }
    printf("%d atoms, %d neighbours\n", n, most);
    if (n == 0 || n != listed || most != expected) return 1;
    return (argc == 11) ? check_layers(r, n, argv + 4) : 0;
}
