/*
 * leed_image FILE ENERGY
 *
 * Write an 8 bit TIFF file (400 x 400) with the LEED spots of a square lattice
 * around (200,200). The distance between the spots is 100 pixels at 100 eV.
 * ENERGY = 0 gives a white image (mask).
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define SIZE 400

static void put(FILE *f, unsigned long value, int bytes)
{
    for (; bytes > 0; bytes--, value >>= 8) putc((int)(value & 0xff), f);
}

static void tag(FILE *f, int id, unsigned long value)
{
    put(f, (unsigned long)id, 2);
    put(f, 4, 2);                      /* type: 32 bit integer */
    put(f, 1, 4);
    put(f, value, 4);
}

int main(int argc, char *argv[])
{
    double energy, a, x, y, value;
    int h, k, row, col;
    FILE *f;

    if (argc != 3 || (f = fopen(argv[1], "wb")) == NULL) return 1;
    energy = atof(argv[2]);
    a = (energy > 0.0) ? 100.0 * sqrt(100.0 / energy) : 0.0;

    put(f, 0x4949, 2);                 /* little endian TIFF */
    put(f, 42, 2);
    put(f, 8, 4);
    put(f, 8, 2);                      /* number of tags */
    tag(f, 256, SIZE);                 /* width, length, bits per sample */
    tag(f, 257, SIZE);
    tag(f, 258, 8);
    tag(f, 259, 1);                    /* not compressed, black is zero */
    tag(f, 262, 1);
    tag(f, 273, 8 + 2 + 8 * 12 + 4);   /* strip: offset, rows, bytes */
    tag(f, 278, SIZE);
    tag(f, 279, (unsigned long)SIZE * SIZE);
    put(f, 0, 4);

    for (row = 0; row < SIZE; row++)
        for (col = 0; col < SIZE; col++) {
            value = (energy > 0.0) ? 20.0 : 255.0;
            for (h = -1; h <= 1 && energy > 0.0; h++)
                for (k = -1; k <= 1; k++) {
                    if (h == 0 && k == 0) continue;
                    x = col - 200 - h * a;
                    y = row - 200 - k * a;
                    value += (150 + 40 * h + 20 * k) * exp(-(x * x + y * y) / 18.0);
                }
            putc((int)(value + 0.5), f);
        }
    return fclose(f) != 0;
}
