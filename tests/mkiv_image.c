/*
 * mkiv_image FILE WIDTH HEIGHT BACKGROUND [ITEM...]
 *
 * Write a small grey TIFF image which is not compressed. All pixels have the value BACKGROUND,
 * except those of the items. A later item is drawn over the former ones:
 *
 *   disc X Y R VALUE         distance from (X,Y) not more than R
 *   ring X Y R1 R2 VALUE     distance more than R1, not more than R2
 *   rect X1 X2 Y1 Y2 VALUE   from X1 to X2 and from Y1 to Y2, with the ends
 *
 * and these which change the format:
 *
 *   bits N                   8 (default) or 16
 *   big                      high byte first
 *   white                    the value 0 is white: the pixels are written as (maximum - value)
 *   tag NUMBER VALUE         one more tag (or another value), a 16 bit number
 *   lost N                   the last N bytes are not written
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N_TAGS 9

static int big = 0;

static void put(FILE *f, unsigned long value, int bytes)
{
    int i;
    for (i = 0; i < bytes; i++)
        putc((int)(value >> (8 * (big ? bytes - 1 - i : i)) & 0xff), f);
}

int main(int argc, char *argv[])
{
    /* width, length, bits, compression, black is zero, offset, samples, rows, bytes */
    unsigned long tags[N_TAGS + 1] = {256, 257, 258, 259, 262, 273, 277, 278, 279, 0};
    unsigned long values[N_TAGS + 1] = {0, 0, 8, 1, 1, 0, 1, 0, 0, 0};
    int width, height, white = 0, n_tags = N_TAGS, i, k, x, y, n, inside;
    long lost = 0, position, size, bytes;
    double r2;
    unsigned long max;
    int *pixel, v[5];
    FILE *f;

    if (argc < 5) return 1;
    width = atoi(argv[2]);
    height = atoi(argv[3]);
    pixel = (int *)malloc(sizeof(int) * (size_t)width * (size_t)height);
    if (pixel == NULL) return 1;
    for (i = 0; i < width * height; i++) pixel[i] = atoi(argv[4]);
    values[0] = (unsigned long)width;
    values[1] = values[7] = (unsigned long)height;

    for (i = 5; i < argc; i += 1 + n) {
        const char *item = argv[i];
        n = !strcmp(item, "disc") ? 4 : !strcmp(item, "ring") || !strcmp(item, "rect") ? 5
          : !strcmp(item, "tag") ? 2 : !strcmp(item, "bits") || !strcmp(item, "lost") ? 1 : 0;
        if (i + n >= argc) return 1;
        for (k = 0; k < n; k++) v[k] = atoi(argv[i + 1 + k]);
        if (!strcmp(item, "big")) big = 1;
        else if (!strcmp(item, "white")) white = 1;
        else if (!strcmp(item, "bits")) values[2] = (unsigned long)v[0];
        else if (!strcmp(item, "lost")) lost = v[0];
        else if (!strcmp(item, "tag")) {
            for (k = 0; k < n_tags && tags[k] != (unsigned long)v[0]; k++) ;
            if (k > N_TAGS) return 1;
            if (k == n_tags) n_tags++;          /* must be the highest number */
            tags[k] = (unsigned long)v[0];
            values[k] = (unsigned long)v[1];
        }
        else if (n >= 4) {
            for (y = 0; y < height; y++)
                for (x = 0; x < width; x++) {
                    r2 = (double)(x - v[0]) * (x - v[0]) + (double)(y - v[1]) * (y - v[1]);
                    if (item[0] == 'd') inside = r2 <= (double)v[2] * v[2];
                    else if (item[1] == 'i') inside = r2 > (double)v[2] * v[2] && r2 <= (double)v[3] * v[3];
                    else inside = x >= v[0] && x <= v[1] && y >= v[2] && y <= v[3];
                    if (inside) pixel[y * width + x] = v[n - 1];
                }
        }
        else return 1;
    }

    size = (long)(values[2] / 8) * width * height;
    values[5] = (unsigned long)(8 + 2 + 12 * n_tags + 4);
    values[8] = (unsigned long)size;
    if (white) values[4] = 0;

    if ((f = fopen(argv[1], "wb")) == NULL) return 1;
    fputs(big ? "MM" : "II", f);
    put(f, 42, 2);
    put(f, 8, 4);
    put(f, (unsigned long)n_tags, 2);
    for (i = 0; i < n_tags; i++) {
        /* a 16 bit number stands at the left of its field */
        k = (tags[i] == 256 || tags[i] == 257 || tags[i] == 273 || tags[i] >= 278) && tags[i] < 280;
        put(f, tags[i], 2);
        put(f, k ? 4 : 3, 2);
        put(f, 1, 4);
        put(f, values[i], k ? 4 : 2);
        if (!k) put(f, 0, 2);
    }
    put(f, 0, 4);

    bytes = (long)(values[2] / 8);
    max = (1UL << values[2]) - 1;
    for (position = 0; position + bytes <= size - lost; position += bytes) {
        i = pixel[position / bytes];
        put(f, white ? max - (unsigned long)i : (unsigned long)i, (int)bytes);
    }
    free(pixel);
    return fclose(f) != 0;
}
