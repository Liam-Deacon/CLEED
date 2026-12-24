/*
 * mkiv_exact CASE            write an image with known spots, a mask and the input files for mkiv
 * mkiv_exact CASE OUT LOG    compare the intensities (OUT) and the signal to noise ratios (LOG) of
 *                            mkiv with the exact ones, and the marked pixels in ima.byte with
 *                            the two ellipses
 *
 * The exact values are sums over the pixels of the image, which is calculated again. A pixel belongs
 * to the integration area if its distance from the true centre of the spot, along the two axes of
 * the ellipse, fulfils (u/a)^2 + (v/b)^2 <= 1, and to the background if it is outside of it and
 * (u/a)^2 + (v/b)^2 <= VERH^2. mkiv does not know the true centre, but looks for it. Therefore the
 * axes are chosen so that the same pixels belong to the areas if the centre moves by MARGIN pixels in
 * any direction. The program checks this.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 300
#define ORIGIN 150            /* position of the spot (0,0) */
#define LENGTH 80             /* distance of the spots (1,0) and (0,1) from it */
#define CURRENT 7.            /* option -b */
#define N_SPOTS 8

typedef struct {
    double x, y;              /* distance from the point of the lattice in pixels */
    double height, width1, width2;
} peak;

typedef struct {
    const char *name;
    double a, b, angle, verh, range;
    double background, slope_x, slope_y;
    int noise;                /* the background is 0 to noise higher */
    int hidden[4];            /* x1, x2, y1, y2: covered by the mask */
    double margin;
    peak peaks[N_SPOTS];
} test_case;

static const int h[N_SPOTS] = {1, 0, -1, 0, 1, -1, -1, 1}, k[N_SPOTS] = {0, 1, 0, -1, 1, 1, -1, -1};

static const test_case cases[] = {
    /* circles on a slope: spots between the pixels. The background is low, because it is a part of
       the centre of mass, which mkiv takes as the position. */
    {"slope", 5.3, 5.3, 0., 1.5, 4., 300., 0.9, -0.6, 0, {0, -1, 0, -1}, 0.03,
     {{0.42, 0., 30000., 1.1, 1.1}, {0., -0.42, 45000., 1., 1.}, {0., 0., 12000., 2.5, 2.5},
      {-0.42, 0., 25000., 1.2, 1.2}, {2., -1., 22222., 2., 2.}, {-2., 1., 17000., 1., 1.},
      {0., 0.42, 40000., 1.2, 1.2}, {0., 0., 9000., 3., 3.}}},
    /* two different axes, turned; the area of the spot (1,0) is partly covered */
    {"ellipse", 8., 3.5, 27., 1.6, 4., 7000., 0., 0., 300, {ORIGIN + LENGTH + 5, SIZE - 1, 140, 152}, 0.03,
     {{0., 0., 30000., 3., 1.2}, {0., 0., 21000., 2., 2.}, {0., 0., 12000., 3.5, 1.5},
      {1., 1., 25000., 1.2, 2.}, {2., -1., 22222., 2., 1.}, {-2., 1., 17000., 1., 1.},
      {-1., 2., 40000., 4., 1.5}, {0., -2., 9000., 3., 2.}}},
    /* less than the background: the position is not searched */
    {"negative", 4.6, 6.7, -40., 1.4, 0., 20000., 5., 4., 500, {0, -1, 0, -1}, 0.,
     {{0., 0., -3000., 2., 2.}, {0., 0., -9000., 1.5, 3.}, {0., 0., 300., 2.5, 2.5}, {0., 0., -100., 2., 2.},
      {0., 0., 0., 1., 1.}, {0., 0., 2000., 1., 3.}, {0., 0., -15000., 3., 3.}, {0., 0., 40000., 2., 2.}}},
    /* no noise at all: places without a spot must have the ratio 0, not infinite and not a number */
    {"even", 3., 1.8, 35., 1.5, 4., 9830., 0., 0., 0, {0, -1, 0, -1}, 0.,
     {{0., 0., 30000., .3, .3}, {0., 0., 0., 1., 1.}, {0., 0., 12000., .3, .3}, {0., 0., 0., 1., 1.},
      {0., 0., 0., 1., 1.}, {0., 0., 1000., .3, .3}, {0., 0., 0., 1., 1.}, {0., 0., 0., 1., 1.}}}
};

static int image[SIZE][SIZE], visible[SIZE][SIZE];

/* the left side of the equation of the ellipse */
static double ellipse(double x, double y, double a, double b, double angle)
{
    double c = cos(angle * 3.14159265358979 / 180.), s = sin(angle * 3.14159265358979 / 180.);
    double u = (c * x + s * y) / a, v = (c * y - s * x) / b;
    return u * u + v * v;
}

static void centre(const test_case *t, int i, double *x, double *y)
{
    *x = ORIGIN + LENGTH * h[i] + t->peaks[i].x;
    *y = ORIGIN + LENGTH * k[i] + t->peaks[i].y;
}

static void make_image(const test_case *t)
{
    int x, y, i;
    unsigned long random = 1;
    double value, cx, cy;

    for (y = 0; y < SIZE; y++)
        for (x = 0; x < SIZE; x++) {
            random = (random * 1103515245UL + 12345UL) & 0x7fffffffUL;
            value = t->background + t->slope_x * (x - ORIGIN) + t->slope_y * (y - ORIGIN);
            value += (double)(random >> 16) / 32768. * t->noise;
            for (i = 0; i < N_SPOTS; i++) {
                centre(t, i, &cx, &cy);
                value += t->peaks[i].height * exp(-0.5 * ellipse(x - cx, y - cy, t->peaks[i].width1,
                                                                 t->peaks[i].width2, t->angle));
            }
            if (value < 0. || value > 65535.) {
                fprintf(stderr, "%s: value %g\n", t->name, value);
                exit(1);
            }
            image[y][x] = (int)floor(value + 0.5);
            visible[y][x] = x < t->hidden[0] || x > t->hidden[1] || y < t->hidden[2] || y > t->hidden[3];
        }
}

static void put(FILE *f, unsigned long value, int bytes)
{
    while (bytes-- > 0) {
        putc((int)(value & 0xff), f);
        value >>= 8;
    }
}

/* grey TIFF image with 16 bits which is not compressed */
static int write_image(const char *name, int mask)
{
    static const unsigned long tags[9][3] = {{256, 3, SIZE}, {257, 3, SIZE}, {258, 3, 16}, {259, 3, 1}, {262, 3, 1},
        {273, 3, 122}, {277, 3, 1}, {278, 3, SIZE}, {279, 4, 2UL * SIZE * SIZE}};
    int i, x, y;
    FILE *f = fopen(name, "wb");

    if (f == NULL) return 1;
    fputs("II", f);
    put(f, 42, 2);
    put(f, 8, 4);
    put(f, 9, 2);
    for (i = 0; i < 9; i++) {
        put(f, tags[i][0], 2);
        put(f, tags[i][1], 2);
        put(f, 1, 4);
        put(f, tags[i][2], 4);
    }
    put(f, 0, 4);
    for (y = 0; y < SIZE; y++)
        for (x = 0; x < SIZE; x++) put(f, (unsigned long)(mask ? 65535 * visible[y][x] : image[y][x]), 2);
    return fclose(f) != 0;
}

static int write_case(const test_case *t)
{
    int i;
    FILE *f;

    if (write_image("spot.100", 0) || write_image("mask.tif", 1)) return 1;
    if ((f = fopen("mkiv.inp", "w")) == NULL) return 1;
    fprintf(f, "REF_NAME spot.100\nMASK_NAME mask.tif\nNSTART 100\nNSTOP 100\nKP_LEN_10 1.\nNDESIRE %d\n", N_SPOTS);
    for (i = 0; i < N_SPOTS; i++) fprintf(f, "%d %d\n", h[i], k[i]);
    if (fclose(f)) return 1;
    if ((f = fopen("mkiv.var", "w")) == NULL) return 1;
    fprintf(f, "RATIO 0\nSTEP 1\nRANGE_MIN 0\nSCALE_MIN 0\nDISTANCE 20\nREF_DEV 1000\nACCI 0.5\nACCB 0.5\n");
    fprintf(f, "RANGE %.8f\nSCALE_A %.8f\nSCALE_B %.8f\nANGLE %g\nVERH %g\n", t->range / LENGTH, t->a / LENGTH,
            t->b / LENGTH, t->angle, t->verh);
    if (fclose(f)) return 1;
    if ((f = fopen("stdin.txt", "w")) == NULL) return 1;
    fprintf(f, "3\n1 0\n%d %d\n0 1\n%d %d\n-1 0\n%d %d\n100.\n", ORIGIN + LENGTH, ORIGIN, ORIGIN, ORIGIN + LENGTH,
            ORIGIN - LENGTH, ORIGIN);
    return fclose(f) != 0;
}

/* 0: integration area, 1: background, 2: outside */
static int area(const test_case *t, double x, double y)
{
    double value = ellipse(x, y, t->a, t->b, t->angle);
    return value <= 1. ? 0 : value <= t->verh * t->verh ? 1 : 2;
}

/* the exact intensity, signal to noise ratio, signal to background ratio and number of background pixels */
static int exact(const test_case *t, int i, double *intensity, double *sn, double *su, int *n_back)
{
    int x, y, j, d, n[2] = {0, 0};
    double cx, cy, mean[2], sum[2] = {0., 0.}, square = 0., f;

    centre(t, i, &cx, &cy);
    for (y = 0; y < SIZE; y++)
        for (x = 0; x < SIZE; x++) {
            j = area(t, x - cx, y - cy);
            for (d = 0; d < 16; d++) {
                f = d * 3.14159265358979 / 8.;
                if (area(t, x - cx + t->margin * cos(f), y - cy + t->margin * sin(f)) != j) {
                    fprintf(stderr, "%s, spot %d: pixel %d %d is too near to the edge of the area\n", t->name, i, x, y);
                    return 1;
                }
            }
            if (j == 2 || !visible[y][x]) continue;
            n[j]++;
            sum[j] += image[y][x];
        }
    for (j = 0; j < 2; j++) mean[j] = sum[j] / n[j];
    for (y = 0; y < SIZE; y++)
        for (x = 0; x < SIZE; x++)
            if (visible[y][x] && area(t, x - cx, y - cy) == 1) square += (image[y][x] - mean[1]) * (image[y][x] - mean[1]);
    *intensity = n[0] * (mean[0] - mean[1]) / CURRENT;
    *su = mean[0] / mean[1] - 1.;
    *n_back = n[1];
    if (square > 0.) *sn = (mean[0] - mean[1]) / sqrt(square / n[1]);
    else *sn = mean[0] > mean[1] ? 1000. : 0.;
    return 0;
}

/* the two ellipses around each spot have the largest value of the image, also at their ends */
static int check_marks(const test_case *t, const char *name)
{
    static unsigned char marked[SIZE][SIZE];
    int i, x, y, largest = 0, count, errors = 0;
    double cx, cy, value;
    FILE *f = fopen(name, "rb");

    /* 8 bits, not compressed, directly behind the header */
    if (f == NULL || fseek(f, 8, SEEK_SET) || fread(marked, 1, sizeof marked, f) != sizeof marked) return 1;
    fclose(f);
    for (y = 0; y < SIZE; y++)
        for (x = 0; x < SIZE; x++)
            if (marked[y][x] > largest) largest = marked[y][x];
    for (i = 0; i < N_SPOTS; i++) {
        centre(t, i, &cx, &cy);
        cx = floor(cx + 0.5);
        cy = floor(cy + 0.5);
        count = 0;
        for (y = (int)cy - 20; y <= cy + 20; y++)
            for (x = (int)cx - 20; x <= cx + 20; x++) {
                /* a circle around the point of the lattice is drawn over the ellipses */
                if (hypot(x - ORIGIN - LENGTH * h[i], y - ORIGIN - LENGTH * k[i]) <= t->range + 1.) continue;
                value = ellipse(x - cx, y - cy, t->a, t->b, t->angle);
                if (fabs(value - 1.) < 0.06 || fabs(value - t->verh * t->verh) < 0.12) {
                    count++;
                    if (marked[y][x] == largest) continue;
                }
                /* nothing is marked between them, except for the two lines through the centre of the screen */
                else if (value < 1.08 || value > t->verh * t->verh - 0.14 || x == ORIGIN || y == ORIGIN ||
                         marked[y][x] < largest)
                    continue;
                fprintf(stderr, "%s (%d,%d): pixel %d %d has the value %d in %s\n", t->name, h[i], k[i], x, y,
                        marked[y][x], name);
                errors++;
            }
        printf("%s (%2d,%2d): %d marked pixels\n", t->name, h[i], k[i], count);
        if (count < 8 && t->a > t->range) {
            fprintf(stderr, "%s (%d,%d): only %d pixels of the ellipses\n", t->name, h[i], k[i], count);
            errors++;
        }
    }
    return errors > 0;
}

static int check_case(const test_case *t, const char *out, const char *log)
{
    char row[2000], line[2000], *p, *end;
    int i, n, n_back, found, errors = 0;
    double intensity, sn, su, value, v_i, v_su, v_sn, v_snn, v_d, d, x, y;
    FILE *f;

    if ((f = fopen(out, "r")) == NULL) return 1;
    for (i = 0; i < 4; i++)
        if (fgets(row, sizeof row, f) == NULL) return 1;
    fclose(f);
    strtod(row, &p);                       /* the energy */
    for (i = 0; i < N_SPOTS; i++, p = end) {
        value = strtod(p, &end);
        if (end == p || exact(t, i, &intensity, &sn, &su, &n_back)) return 1;
        printf("%s (%2d,%2d): %14.5f, exact %14.5f, sn %8.3f, n %d\n", t->name, h[i], k[i], value, intensity, sn, n_back);
        if (!(fabs(value - intensity) <= 1e-5 * fabs(intensity) + 1e-4)) {
            fprintf(stderr, "%s (%d,%d): intensity %g, not %g\n", t->name, h[i], k[i], value, intensity);
            errors++;
        }
        /* all lines about this spot */
        if ((f = fopen(log, "r")) == NULL) return 1;
        found = 0;
        while (fgets(line, sizeof line, f) != NULL)
            if (sscanf(line, " ( %lf, %lf) %*[ 0-9]|%*[ 0-9] i:%lf su:%lf sn:%lf n:%d snn:%lf d:%lf", &x, &y, &v_i, &v_su,
                       &v_sn, &n, &v_snn, &v_d) == 8 && fabs(x - h[i]) < .01 && fabs(y - k[i]) < .01) {
                found = 1;
                /* distance from the point of the lattice */
                d = sqrt(t->peaks[i].x * t->peaks[i].x + t->peaks[i].y * t->peaks[i].y);
                if (t->peaks[i].height != 0. && !(fabs(v_d - d) <= 0.051 + t->margin)) {
                    fprintf(stderr, "%s (%d,%d): d %g expected: %s", t->name, h[i], k[i], d, line);
                    errors++;
                }
                if (!(fabs(v_sn - sn) <= 0.0051) || !(fabs(v_su - su) <= 0.00051) || n != n_back ||
                    !(fabs(v_snn - (sn == 1000. ? sn : sn * sqrt(n_back))) <= 0.051)) {
                    fprintf(stderr, "%s (%d,%d): sn %g, su %g, n %d expected: %s", t->name, h[i], k[i], sn, su,
                            n_back, line);
                    errors++;
                }
            }
        fclose(f);
        if (!found) {
            fprintf(stderr, "%s (%d,%d): no line in %s\n", t->name, h[i], k[i], log);
            errors++;
        }
    }
    return errors > 0 || check_marks(t, "ima.byte");
}

int main(int argc, char *argv[])
{
    size_t i;

    for (i = 0; argc >= 2 && i < sizeof cases / sizeof cases[0]; i++)
        if (strcmp(argv[1], cases[i].name) == 0) {
            make_image(&cases[i]);
            return argc == 4 ? check_case(&cases[i], argv[2], argv[3]) : write_case(&cases[i]);
        }
    return 2;
}
