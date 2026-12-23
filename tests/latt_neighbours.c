/*
 * latt_neighbours FILE DISTANCE NUMBER
 *
 * Check the atoms written by latt: no two atoms are closer than DISTANCE, and
 * at least one atom (inside the sample) has NUMBER neighbours at DISTANCE.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_ATOMS 10000

int main(int argc, char *argv[])
{
    static double r[MAX_ATOMS][3];
    char line[256], name[16];
    double distance, d;
    int i, j, n = 0, listed = 0, count, most = 0, expected;
    FILE *f;

    if (argc != 4 || (f = fopen(argv[1], "r")) == NULL) {
        fprintf(stderr, "usage: latt_neighbours FILE DISTANCE NUMBER\n");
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
    return (n == 0 || n != listed || most != expected);
}
