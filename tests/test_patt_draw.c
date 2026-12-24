/* Drawing part of the program patt: structure of the PostScript file, positions, symbols, labels and the
   size of the page. The first argument is the folder examples/patt with some figures which were made in 1994
   by version 1.3 of the program. */
#include "patt.h"
#include "test_support.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define INPUT "test_patt_draw.patt"
#define OUTPUT "test_patt_draw.ps"
#define MAX_ITEMS 2000

/* areas and texts of a figure, the coordinates are relative to the centre of the pattern */
typedef struct {
    int corners; /* 0 for a circle, -1 for a text */
    double x, y, size;
    double angle; /* direction of the first corner in degrees */
    double color[3];
    double width;
    char paint;
    char font[20];
    char text[100];
} item_t;

static int same(double a, double b)
{
    return fabs(a - b) < 1.e-6;
}

static item_t items[MAX_ITEMS];
static int n_items;
static double box[4];

static int make_figure(const char *input, int argc, const char *const *options, const char *output)
{
    static char *argv[40];
    patt_drawing_t drawing;
    pattern_t *pat[2] = {NULL, NULL};
    FILE *file;
    int n = 0, i, result;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(INPUT, input) == 0);
    argv[n++] = (char *)"patt";
    argv[n++] = (char *)"-i";
    argv[n++] = (char *)INPUT;
    argv[n++] = (char *)"-o";
    argv[n++] = (char *)output;
    for (i = 0; i < argc; i++) {
        argv[n++] = (char *)options[i];
    }
    patt_parse_args(n, argv, &drawing);
    file = fopen(INPUT, "r");
    CLEED_TEST_ASSERT(file != NULL);
    pat[0] = pattern_read(file, INPUT);
    fclose(file);
    CLEED_TEST_ASSERT(pat[0] != NULL);
    result = patt_draw(&drawing, pat, 1);
    pattern_free(pat[0]);
    remove(INPUT);
    return result;
}

static int count(const char *line, const char *word)
{
    int n = 0;
    while ((line = strstr(line, word)) != NULL) {
        n++;
        line += strlen(word);
    }
    return n;
}

/* Read a figure and check its structure. */
static int read_figure(const char *name)
{
    static const char *const sections[] = {
        "%!PS-Adobe-3.0", "%%BoundingBox: ", "%%EndComments", "%%BeginProlog", "%%EndProlog", "%%BeginSetup",
        "%%EndSetup", "%%Page: 1 1", "showpage", "%%EOF"
    };
    const int n_sections = (int)(sizeof(sections) / sizeof(sections[0]));
    char line[400];
    int section = 0, saved = 0, dictionaries = 0, page = 0, number = 0, fonts = 0;
    FILE *file = fopen(name, "r");

    CLEED_TEST_ASSERT(file != NULL);
    n_items = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        item_t *item = &items[n_items];
        char *text = line;
        int n = 0;

        number++;
        CLEED_TEST_ASSERT(strlen(line) <= 256 && strchr(line, '\n') != NULL);
        if (section < n_sections && strncmp(line, sections[section], strlen(sections[section])) == 0) {
            CLEED_TEST_ASSERT(section > 0 || number == 1);
            section++;
        }
        sscanf(line, "%%%%BoundingBox: %lf %lf %lf %lf", &box[0], &box[1], &box[2], &box[3]);
        if (strncmp(line, "%%Page: 1 1", 11) == 0) {
            page = 1;
        }
        fonts += strcmp(line, "/PattRoman /Times-Roman Latin\n") == 0;
        fonts += strcmp(line, "/PattBold /Times-Bold Latin\n") == 0;
        fonts += strcmp(line, "/PattBoldItalic /Times-BoldItalic Latin\n") == 0;
        if (!page || line[0] == '%') {
            continue;
        }
        if (strchr(line, '(') == NULL) {
            saved += count(line, "gsave") - count(line, "grestore");
            dictionaries += count(line, " begin") - count(line, "end ");
        }
        CLEED_TEST_ASSERT(n_items < MAX_ITEMS);
        item->width = 0.;
        if (sscanf(text, "%lf %lf %lf K %n", &item->color[0], &item->color[1], &item->color[2], &n) == 3 && n > 0) {
            text += n;
            n = 0;
            if (sscanf(text, "%lf W %n", &item->width, &n) == 1 && n > 0) {
                text += n;
            }
        } else if (text[0] != '(') {
            continue;
        }

        n = 0;
        if (sscanf(text, "%lf %lf %lf C %c%n", &item->x, &item->y, &item->size, &item->paint, &n) == 4 && n > 0) {
            item->corners = 0;
            n_items++;
        } else if (strncmp(text, "N ", 2) == 0) {
            double x, y, first[2] = {0., 0.};
            text += 2;
            item->corners = 0;
            item->x = item->y = 0.;
            while (sscanf(text, "%lf %lf %*[ML] %n", &x, &y, &n) == 2) {
                if (item->corners == 0) {
                    first[0] = x;
                    first[1] = y;
                }
                item->x += x;
                item->y += y;
                item->corners++;
                text += n;
            }
            item->x /= item->corners;
            item->y /= item->corners;
            item->size = hypot(first[0] - item->x, first[1] - item->y);
            item->angle = atan2(first[1] - item->y, first[0] - item->x) * 180. / 3.14159265358979;
            CLEED_TEST_ASSERT(sscanf(text, "Z %c", &item->paint) == 1);
            n_items++;
        } else {
            char *out;
            n = 0;
            if (text[0] != '(') {
                CLEED_TEST_ASSERT(sscanf(text, "%lf %lf M (%n", &item->x, &item->y, &n) == 2 && n > 0);
                text += n;
            } else { /* the text goes on */
                CLEED_TEST_ASSERT(n_items > 0 && items[n_items - 1].corners == -1);
                item->x = item->y = 1.e9;
                text++;
            }
            for (out = item->text; *text != ')' && out < item->text + sizeof(item->text) - 1; text++) {
                if (*text == '\\' && strchr("()\\", text[1]) != NULL) {
                    text++;
                }
                *out++ = *text;
            }
            *out = '\0';
            CLEED_TEST_ASSERT(sscanf(text, ") %lf /%19s %c", &item->size, item->font, &item->paint) == 3 && item->paint == 'T');
            item->corners = -1;
            n_items++;
        }
    }
    fclose(file);
    CLEED_TEST_ASSERT(section == n_sections && strcmp(line, "%%EOF\n") == 0);
    CLEED_TEST_ASSERT(saved == 0 && dictionaries == 0 && fonts == 3);
    return 0;
}

static int has_color(const item_t *item, double red, double green, double blue)
{
    return fabs(item->color[0] - red) < 0.006 && fabs(item->color[1] - green) < 0.006 &&
           fabs(item->color[2] - blue) < 0.006;
}

static int count_areas(int corners, double size)
{
    int i, n = 0;
    for (i = 0; i < n_items; i++) {
        n += (items[i].corners == corners && fabs(items[i].size - size) < 0.02);
    }
    return n;
}

static const item_t *find_text(const char *text)
{
    int i;
    for (i = 0; i < n_items; i++) {
        if (items[i].corners == -1 && strcmp(items[i].text, text) == 0) {
            return &items[i];
        }
    }
    return NULL;
}

static int count_labels(char character)
{
    int i, n = 0;
    for (i = 0; i < n_items; i++) {
        n += (items[i].corners == -1 && items[i].size < 21. && strchr(items[i].text, character) != NULL &&
              strspn(items[i].text, "-0123456789/,. ") == strlen(items[i].text));
    }
    return n;
}

/* All areas are in the box, and it is not much larger. */
static int check_box(double margin)
{
    double extent[4] = {1e9, 1e9, -1e9, -1e9};
    int i;

    for (i = 0; i < n_items; i++) {
        const item_t *item = &items[i];
        const double x = PATT_PAGE_X + item->x, y = PATT_PAGE_Y + item->y;
        const double r = (item->corners == -1) ? 0. : item->size + 0.5 * item->width;
        const double top = (item->corners == -1) ? 0.6 * item->size : r; /* capital letters */

        if (item->x > 1.e8) {
            continue;
        }
        extent[0] = fmin(extent[0], x - r);
        extent[1] = fmin(extent[1], y - r);
        extent[2] = fmax(extent[2], x + r);
        extent[3] = fmax(extent[3], y + top);
    }
    CLEED_TEST_ASSERT(box[0] <= extent[0] && box[1] <= extent[1] && box[2] >= extent[2] && box[3] >= extent[3]);
    CLEED_TEST_ASSERT(extent[0] - box[0] < margin && extent[1] - box[1] < margin);
    CLEED_TEST_ASSERT(box[3] - extent[3] < margin);
    return 0;
}

/* Is there one item with this shape, place and size, and this text, if it is one? */
static int check_item(int corners, double x, double y, double size, const char *text)
{
    int i, n = 0;

    for (i = 0; i < n_items; i++) {
        const item_t *item = &items[i];
        n += (item->corners == corners && fabs(item->x - x) < 0.011 && fabs(item->y - y) < 0.011 &&
              fabs(item->size - size) < 0.011 && (text == NULL || strcmp(item->text, text) == 0));
    }
    if (n != 1) {
        fprintf(stderr, "%d items with %d corners at %g %g, size %g '%s'\n", n, corners, x, y, size, text ? text : "");
    }
    return n != 1;
}

/* A figure with coordinates which were found without the program: a1 = (4, 0), a2 = (3, 4), therefore a1* has the
   direction (4, -3) and the length 5/16, which is the unit, and a2* is (0, 0.8). 160 points are one unit. The second
   domain is the first one, rotated by 180 degrees: it has the same spots, and no indices of its own. */
static int test_fixed_figure(void)
{
    static const char *const input = "4 0\n3 4\n1.25\n2\n2 0\n0 1\nR180\n";
    static const char *const options[] = {"-fn", "", "--vectors", "0", "0", "-g", "-60", "24"};
    static const struct {
        double x, y;
        const char *label;
    } substrate[] = {{0, 0, "0,0"}, {0, 128, "0,1"}, {0, -128, "0,-1"}, {128, -96, "1,0"}, {-128, 96, "-1,0"},
                     {128, 32, "1,1"}, {-128, -32, "-1,-1"}},
      superstructure[] = {{64, -48, "1/2, 0"}, {-64, 48, "-1/2, 0"}, {64, 80, "1/2, 1"}, {-64, -80, "-1/2, -1"},
                          {64, -176, "1/2, -1"}, {-64, 176, "-1/2, 1"}, {192, -16, "3/2, 1"}, {-192, 16, "-3/2, -1"}};
    int i;

    CLEED_TEST_ASSERT(make_figure(input, 8, options, OUTPUT) == 0 && read_figure(OUTPUT) == 0);
    for (i = 0; i < 7; i++) {
        const double x = substrate[i].x, y = substrate[i].y;
        CLEED_TEST_ASSERT(check_item(0, x, y, 8., NULL) == 0);
        CLEED_TEST_ASSERT(check_item(-1, x - 12., y + 12., 16., substrate[i].label) == 0);
        CLEED_TEST_ASSERT(check_item(0, x, y, 4., NULL) == 0 && check_item(4, x, y, 4., NULL) == 0);
    }
    for (i = 0; i < 8; i++) {
        const double x = superstructure[i].x, y = superstructure[i].y;
        CLEED_TEST_ASSERT(check_item(0, x, y, 4., NULL) == 0 && check_item(4, x, y, 4., NULL) == 0);
        CLEED_TEST_ASSERT(check_item(-1, x - 12., y + 6., 8., superstructure[i].label) == 0);
    }
    /* heads of the arrows, their ends are at the spots 1,0 and 0,1 and at 1/2,0 and 0,1 */
    CLEED_TEST_ASSERT(check_item(3, 120., -90., 10., NULL) == 0 && check_item(3, 0., 118., 10., NULL) == 0);
    CLEED_TEST_ASSERT(check_item(3, 58.667, -44., 6.667, NULL) == 0 && check_item(3, 0., 121.333, 6.667, NULL) == 0);
    CLEED_TEST_ASSERT(check_item(-1, 52.8, -71.6, 20., "a") == 0);
    /* electron gun: the holder has the width 8 and ends at (100, -173.21) */
    CLEED_TEST_ASSERT(check_item(0, 0., 0., 24., NULL) == 0);
    CLEED_TEST_ASSERT(check_item(4, 50., -86.603, 100.08, NULL) == 0);
    /* nothing else: three spots at places of the substrate, two at others, five parts of a vector, the gun */
    CLEED_TEST_ASSERT(n_items == 7 * 4 + 8 * 3 + 4 * 5 + 2);
    return 0;
}

/* Angles of the electron gun are counted from the right side to the top. */
static int test_gun(void)
{
    static const struct {
        const char *angle;
        double x, y; /* half way from the centre to the edge */
    } tests[] = {{"0", 100., 0.}, {"30", 86.603, 50.}, {"-30", 86.603, -50.}, {"135", -70.711, 70.711},
                 {"-135", -70.711, -70.711}, {"-90.0", 0., -100.}, {"-240", -50., 86.603}, {"330", 86.603, -50.}};
    size_t i;

    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        const char *options[] = {"-ni", "-g", NULL, "12"};
        options[2] = tests[i].angle;
        CLEED_TEST_ASSERT(make_figure("1 0\n0 1\n1\n0\n", 4, options, OUTPUT) == 0 && read_figure(OUTPUT) == 0);
        CLEED_TEST_ASSERT(check_item(4, tests[i].x, tests[i].y, 100.02, NULL) == 0);
        CLEED_TEST_ASSERT(check_item(0, 0., 0., 12., NULL) == 0);
    }
    return 0;
}

/* Radius of the circle at this place which was drawn last */
static double front(double x, double y)
{
    double size = 0.;
    int i;

    for (i = 0; i < n_items; i++) {
        if (items[i].corners == 0 && fabs(items[i].x - x) < 0.011 && fabs(items[i].y - y) < 0.011) {
            size = items[i].size;
        }
    }
    return size;
}

/* (2 0 / 0 1) and (2 0 / 0 2) have 7 spots at the same places, 200 points are one unit. */
static int test_shared_spots(void)
{
    static const char *const input = "1 0\n0 1\n1\n2\n2 0\n0 1\n2 0\n0 2\n";
    static const char *const no_symbols[] = {"-ns"};
    static const char *const places[] = {"1/2, 0", "-1/2, 0", "0, 1/2", "0, -1/2", "1/2, 1/2", "-1/2, 1/2", "1/2, -1/2",
                                         "-1/2, -1/2"};
    int i, run;

    for (run = 0; run < 2; run++) {
        CLEED_TEST_ASSERT(make_figure(input, run, no_symbols, OUTPUT) == 0 && read_figure(OUTPUT) == 0);
        CLEED_TEST_ASSERT(count_labels('/') == 8);
        for (i = 0; i < 8; i++) {
            const item_t *item = find_text(places[i]);
            CLEED_TEST_ASSERT(item != NULL);
            CLEED_TEST_ASSERT(i < 2 ? has_color(item, 1., 0., 0.) : has_color(item, 0., 0., 1.));
        }
        if (run == 0) {
            CLEED_TEST_ASSERT(count_areas(0, 5.) == 7 && count_areas(4, 5.) == 13);
            CLEED_TEST_ASSERT(check_item(0, 100., 0., 5., NULL) == 0 && check_item(4, 100., 0., 5., NULL) == 0);
        } else { /* the second domain is not above the first one */
            CLEED_TEST_ASSERT(count_areas(0, 5.) == 13 && count_areas(0, 2.5) == 7);
            CLEED_TEST_ASSERT(check_item(0, 100., 0., 5., NULL) == 0 && check_item(0, 100., 0., 2.5, NULL) == 0);
            CLEED_TEST_ASSERT(check_item(0, 100., 100., 5., NULL) == 0 && same(front(100., 0.), 2.5));
        }
    }
    /* three times the same domain */
    CLEED_TEST_ASSERT(make_figure("1 0\n0 1\n1\n3\n2 0\n0 1\n2 0\n0 1\n2 0\n0 1\n", 1, no_symbols, OUTPUT) == 0);
    CLEED_TEST_ASSERT(read_figure(OUTPUT) == 0 && count_labels('/') == 2);
    CLEED_TEST_ASSERT(count_areas(0, 5.) == 7 && count_areas(0, 3.333) == 7 && count_areas(0, 1.667) == 7);
    CLEED_TEST_ASSERT(fabs(front(100., 0.) - 1.667) < 0.011);
    /* two times (1.25 0 / 0 1), each with 5 spots and 16 of multiple scattering: 8 of these are at places of the 5 */
    CLEED_TEST_ASSERT(make_figure("1 0\n0 1\n1.1\n2\n1.25 0\n0 1\n1.25 0\n0 1\n", 1, no_symbols, OUTPUT) == 0);
    CLEED_TEST_ASSERT(read_figure(OUTPUT) == 0);
    CLEED_TEST_ASSERT(count_areas(0, 4.545) == 5 + 16 + 8 && count_areas(0, 2.273) == 5 + 8);
    CLEED_TEST_ASSERT(fabs(front(145.455, 0.) - 2.273) < 0.011);
    return 0;
}

/* Every spot and every label of the model is in the figure, with the documented symbol. */
static int test_all_spots(void)
{
    static const char *const input = "c Title (a\\b\n1 0\n0 1\n1.25\n8\n2 0\n0 1\nR90\n2 0\n0 2\n1 1\n-1 1\n"
                                     "1 2\n2 1\n3 0\n0 3\n4 0\n0 1\n1 0\n0 2\n";
    static const int shapes[6] = {0, 4, 3, 3, 4, 6};
    static const double angles[6] = {0., 45., 90., -90., 0., 90.};
    static const double colors[8][3] = {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {1, 0, 1},
                                        {0.08, 0.92, 0.92}, {0, 0.5, 0}, {1, 0.7, 0}, {0.7, 0.3, 0}};
    pattern_t *pat;
    spots_t spots;
    FILE *file;
    size_t i_domain, i, n_labels = 0, n_spots = 0;
    double places[200][2];
    int j, n_places = 0;

    CLEED_TEST_ASSERT(make_figure(input, 0, NULL, OUTPUT) == 0 && read_figure(OUTPUT) == 0);
    CLEED_TEST_ASSERT(check_box(12.) == 0);
    CLEED_TEST_ASSERT(cleed_test_write_text_file(INPUT, input) == 0 && (file = fopen(INPUT, "r")) != NULL);
    pat = pattern_read(file, INPUT);
    fclose(file);
    CLEED_TEST_ASSERT(pat != NULL && pat->n_domains == 8);

    for (i_domain = 0; i_domain <= 8; i_domain++) {     /* the substrate at the end */
        const int substrate = (i_domain == 8);
        const double r = (substrate ? 10. : 5.) / 1.25;
        const double *color = substrate ? NULL : colors[i_domain];

        spots_init(&spots);
        CLEED_TEST_ASSERT((substrate ? pattern_substrate_spots(pat, &spots)
                                     : pattern_domain_spots(pat, i_domain, &spots)) == 0);
        n_spots += spots.n_spots;
        for (i = 0; i < spots.n_spots; i++) {
            const spot_t *s = &spots.list[i];
            const double x = 160. * s->x, y = 160. * s->y;
            int area = 0, label = 0, written = 0;

            /* the index of a domain before */
            for (j = 0; j < n_places && !substrate; j++) {
                written |= (fabs(places[j][0] - x) < 0.02 && fabs(places[j][1] - y) < 0.02);
            }

            for (j = 0; j < n_items; j++) {
                const item_t *item = &items[j];
                if (substrate ? !has_color(item, 0., 0., 0.) : !has_color(item, color[0], color[1], color[2])) {
                    continue;
                }
                if (item->corners == (substrate ? 0 : shapes[i_domain % 6]) && fabs(item->x - x) < 0.02 &&
                    fabs(item->y - y) < 0.02 && fabs(item->size - r) < 0.02) {
                    area++;
                    CLEED_TEST_ASSERT(item->paint == 'B' && same(item->width, 2.));
                    CLEED_TEST_ASSERT(item->corners == 0 || fabs(item->angle - angles[i_domain % 6]) < 0.5);
                }
                if (item->corners == -1 && fabs(item->x + (substrate ? 1.5 : 3.) * r - x) < 0.02 &&
                    fabs(item->y - r - (substrate ? 4. : 2.) - y) < 0.02) {
                    label++;
                    CLEED_TEST_ASSERT(strcmp(item->text, s->label) == 0 && fabs(item->size - 2. * r) < 0.02);
                }
            }
            CLEED_TEST_ASSERT(area == 1 && label == (s->label[0] != '\0' && !written));
            if (label) {
                CLEED_TEST_ASSERT(n_places < (int)(sizeof(places) / sizeof(places[0])));
                places[n_places][0] = x;
                places[n_places++][1] = y;
            }
            n_labels += (size_t)label;
        }
        spots_free(&spots);
    }
    /* nothing else: spots, labels, title and footer */
    CLEED_TEST_ASSERT((size_t)n_items == n_spots + n_labels + 2);
    CLEED_TEST_ASSERT(find_text("Title (a\\b") != NULL && find_text("Title (a\\b")->y > 230.);
    CLEED_TEST_ASSERT(find_text(PATT_CREATOR) != NULL && same(find_text(PATT_CREATOR)->y, -250.));
    pattern_free(pat);
    return 0;
}

#define R7 "c first\nc second\n1.0 -1.732\n1.0 1.732\n1.1\n2\n3 2\n-2 1\nSy\n"
/* The heads of the arrows (triangles) are at the ends of the six vectors of the model. */
static int check_vectors(void)
{
    double g[3][2][2];
    pattern_t *pat;
    FILE *file;
    int i, j, k, found;

    CLEED_TEST_ASSERT(cleed_test_write_text_file(INPUT, R7) == 0 && (file = fopen(INPUT, "r")) != NULL);
    pat = pattern_read(file, INPUT);
    fclose(file);
    CLEED_TEST_ASSERT(pat != NULL);
    pattern_substrate_vectors(pat, g[0]);
    pattern_domain_vectors(pat, 0, g[1]);
    pattern_domain_vectors(pat, 1, g[2]);
    pattern_free(pat);

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            const double x = g[i][j][0] * 200. / 1.1, y = g[i][j][1] * 200. / 1.1, length = hypot(x, y);
            for (k = 0, found = 0; k < n_items; k++) {
                const item_t *item = &items[k];
                found += (item->corners == 3 && fabs(item->x * y - item->y * x) < 0.1 * length &&
                          item->x * x + item->y * y < length * length &&
                          item->x * x + item->y * y > length * (length - 12.) &&
                          has_color(item, i == 1 ? 1. : 0., 0., i == 2 ? 1. : 0.));
            }
            CLEED_TEST_ASSERT(found == 1);
            { /* the name is nearer to this vector than to the other one */
                static const char *const names[3][2] = {{"1", "2"}, {"1,0", "2,0"}, {"1,1", "2,1"}};
                const item_t *name = find_text(names[i][j]);
                double distance[2];
                CLEED_TEST_ASSERT(name != NULL && name[-1].corners == -1 && name[-1].text[0] == (i == 0 ? 'a' : 'b'));
                for (k = 0; k < 2; k++) {
                    distance[k] = hypot(name->x - 0.55 * g[i][k][0] * 200. / 1.1, name->y - 0.55 * g[i][k][1] * 200. / 1.1);
                }
                CLEED_TEST_ASSERT(distance[j] < distance[1 - j]);
            }
        }
    }
    return 0;
}

#define OPTIONS(...)                                                                                                  \
    static const char *const options[] = {__VA_ARGS__};                                                               \
    CLEED_TEST_ASSERT(make_figure(R7, (int)(sizeof(options) / sizeof(options[0])), options, OUTPUT) == 0);            \
    CLEED_TEST_ASSERT(read_figure(OUTPUT) == 0)

/* Circle of radius 1.1: 7 spots of the substrate, 31 of the superstructure of which 24 have fractional indices */
static int test_options(void)
{
    const double gs = 10. / 1.1, ss = 5. / 1.1;
    int i;

    {
        OPTIONS("--rgb");
        CLEED_TEST_ASSERT(count_areas(0, gs) == 7 && count_areas(0, ss) == 31 && count_areas(4, ss) == 31);
        CLEED_TEST_ASSERT(count_labels('/') == 48 && count_labels(',') == 48 + 7);
        CLEED_TEST_ASSERT(same(find_text("first")->y, 260.) && same(find_text("second")->y, 235.));
        CLEED_TEST_ASSERT(items[0].size < 5. && items[62].size > 9.); /* substrate in front */
        CLEED_TEST_ASSERT(has_color(&items[0], 1., 0., 0.) && has_color(&items[31], 0., 0., 1.));
    }
    {
        OPTIONS("--overlap", "--no-fill", "--ss-fill", "--black");
        CLEED_TEST_ASSERT(items[0].size > 9. && items[7].size < 5.);
        CLEED_TEST_ASSERT(items[0].paint == 'S' && items[7].paint == 'B' && items[68].paint == 'B');
        for (i = 0; i < n_items; i++) {
            CLEED_TEST_ASSERT(has_color(&items[i], 0., 0., 0.));
        }
    }
    {
        OPTIONS("--no-fill", "--gs-fill", "--greyscale", "-ns", "-fn", "");
        CLEED_TEST_ASSERT(items[0].paint == 'S' && items[62].paint == 'B');
        /* the 7 spots at places of the substrate belong to both domains */
        CLEED_TEST_ASSERT(count_areas(0, ss) == 55 && count_areas(0, 0.5 * ss) == 7 && count_areas(4, ss) == 0);
        CLEED_TEST_ASSERT(has_color(&items[0], 0.13, 0.13, 0.13) && has_color(&items[31], 0.26, 0.26, 0.26));
        CLEED_TEST_ASSERT(find_text(PATT_CREATOR) == NULL);
    }
    {
        OPTIONS("-ni", "-rg", "7", "-rs", "3.5");
        CLEED_TEST_ASSERT(count_areas(0, 7.) == 7 && count_areas(0, 3.5) == 31 && count_areas(4, 3.5) == 31);
        CLEED_TEST_ASSERT(count_labels(',') == 0);
    }
    {
        OPTIONS("-gi");
        CLEED_TEST_ASSERT(count_labels('/') == 0 && count_labels(',') == 7);
    }
    {
        OPTIONS("-si");
        CLEED_TEST_ASSERT(count_labels('/') == 48 && count_labels(',') == 48);
    }
    {
        OPTIONS("--index", "0");
        CLEED_TEST_ASSERT(count_labels('/') == 0 && count_labels(',') == 7);
    }
    {
        OPTIONS("--index", "0", "0");
        CLEED_TEST_ASSERT(count_labels('/') == 48 && count_labels(',') == 55);
    }
    {
        /* negative positions are no options */
        OPTIONS("-t", "Name", "-10.5", "300", "--header", "Top", "-e", "70", "-210", "-150", "15", "-fn", "-x");
        const item_t *item = find_text("Name");
        CLEED_TEST_ASSERT(item != NULL && same(item->x, -10.5) && same(item->y, 300.) && same(item->size, 26.));
        item = find_text("Top");
        CLEED_TEST_ASSERT(item != NULL && same(item->x, -200.) && same(item->y, 400.) && same(item->size, 10.));
        item = find_text("70 eV");
        CLEED_TEST_ASSERT(item != NULL && same(item->x, -210.) && same(item->y, -150.) && same(item->size, 15.));
        CLEED_TEST_ASSERT(find_text("-x") != NULL && find_text(PATT_CREATOR) == NULL);
        CLEED_TEST_ASSERT(strcmp(find_text("Name")->font, "PattBold") == 0);
        CLEED_TEST_ASSERT(strcmp(find_text("70 eV")->font, "PattBoldItalic") == 0);
        CLEED_TEST_ASSERT(strcmp(find_text("Top")->font, "PattRoman") == 0);
        CLEED_TEST_ASSERT(check_box(12.) == 0);
    }
    {
        /* screen: area, edge and electron gun, which points to the left */
        OPTIONS("-s", "-g", "180", "24", "-ni");
        CLEED_TEST_ASSERT(same(items[0].size, 205.) && items[0].paint == 'F' && has_color(&items[0], 0.85, 1., 0.85));
        CLEED_TEST_ASSERT(same(items[1].size, 202.5) && items[1].paint == 'S' && same(items[1].width, 5.));
        CLEED_TEST_ASSERT(count_areas(0, 24.) == 1);
        for (i = 0; i < n_items && !(items[i].corners == 4 && items[i].size > 50.); i++) {
        }
        CLEED_TEST_ASSERT(i < n_items && fabs(items[i].x + 100.) < 0.02 && fabs(items[i].y) < 0.02);
        CLEED_TEST_ASSERT(fabs(items[i].size - hypot(100., 4.)) < 0.02);
        CLEED_TEST_ASSERT(check_box(12.) == 0);
    }
    {
        OPTIONS("-g", "-ni"); /* the default is 297 degrees */
        for (i = 0; i < n_items && !(items[i].corners == 4 && items[i].size > 50.); i++) {
        }
        CLEED_TEST_ASSERT(i < n_items && fabs(items[i].x - 45.40) < 0.02 && fabs(items[i].y + 89.10) < 0.02);
        CLEED_TEST_ASSERT(count_areas(0, 30.) == 1);
    }
    {
        OPTIONS("--screen", "--no-fill");
        CLEED_TEST_ASSERT(same(items[0].size, 202.5) && items[0].paint == 'S');
    }
    {
        /* the box is not larger than the screen, although there are labels at the edge */
        OPTIONS("--clip", "-rg", "60", "-rs", "60", "--footer", "");
        CLEED_TEST_ASSERT(box[0] >= 49. && same(box[1], 194.) && same(box[2], 506.));
    }
    {
        /* vectors: 6 arrows with 3 texts each */
        OPTIONS("--vectors", "0", "0-1", "-ni");
        int arrows = 0, a = 0, b = 0;
        const item_t *item;
        for (i = 0; i < n_items; i++) {
            arrows += (items[i].corners == 3);
            a += (strcmp(items[i].text, "a") == 0 && items[i].corners == -1);
            b += (strcmp(items[i].text, "b") == 0 && items[i].corners == -1);
        }
        CLEED_TEST_ASSERT(arrows == 6 && a == 2 && b == 4);
        item = find_text("2,1");
        CLEED_TEST_ASSERT(item != NULL && has_color(item, 0., 0., 1.));
        CLEED_TEST_ASSERT(check_vectors() == 0);
    }
    {
        OPTIONS("--vectors", "-ni");
        CLEED_TEST_ASSERT(count_areas(-1, 20.) >= 2 && find_text("b") == NULL && find_text("a") != NULL);
    }
    return 0;
}

/* All names, and characters in UTF-8 and Latin-1 */
static int test_characters(void)
{
    const char *names = "SQRT DEGREES MUL PLUSMINUS PROPORTIONAL NOTEQ != APPROXEQ ~= ALPHA BETA GAMMA "
                        "ALT-GAMMA DELTA ALT-DELTA THETA ALT-THETA PHI ALT-PHI LAMBDA KAPPA OMEGA "
                        "ALT-OMEGA MU NU PI PSI ALT-PSI ";
    static const unsigned long codes[] = {0x221A, 0xB0, 0xD7, 0xB1, 0x221D, 0x2260, 0x2260, 0x2248, 0x2248, 0x3B1,
                                          0x3B2, 0x3B3, 0x393, 0x394, 0x3B4, 0x3B8, 0x3D1, 0x3C6, 0x3D5, 0x3BB,
                                          0x3BA, 0x3A9, 0x3C9, 0x3BC, 0x3BD, 0x3C0, 0x3A8, 0x3C8, 0};
    static const unsigned long expected[] = {'a', 0xE9, 'b', 0xC3, ' ', 0x221A, 0x1F600, ' ', 0xE9, 0};
    const char *text = "a\351b\303\t\342\210\232\360\237\230\200\177\351";
    int i, n;

    for (i = 0; codes[i] != 0; i++, names += n) {
        char name[40], input[50], *result;
        const char *character;

        CLEED_TEST_ASSERT(sscanf(names, "%39s %n", name, &n) == 1);
        snprintf(input, sizeof(input), "${%s}", name);
        character = result = patt_substitute(input);
        CLEED_TEST_ASSERT(result != NULL && patt_next_character(&character) == codes[i] && *character == '\0');
        free(result);
    }
    CLEED_TEST_ASSERT(*names == '\0');
    for (i = 0; i < (int)(sizeof(expected) / sizeof(expected[0])); i++) {
        CLEED_TEST_ASSERT(patt_next_character(&text) == expected[i]);
    }
    return 0;
}

/* Text in UTF-8 and Latin-1, Greek letters and lines which are too long */
static int test_texts(void)
{
    char input[400] = "c ${SQRT}7 \316\261\317\206 90\260 \303\227 ${ALT-DELTA}${NO} ${MUL}(x)\nc ";
    const item_t *item;
    int i;

    for (i = 0; i < 130; i++) {
        strcat(input, "x");
    }
    strcat(input, "\n1 0\n0 1\n1\n0\n");
    CLEED_TEST_ASSERT(make_figure(input, 0, NULL, OUTPUT) == 0 && read_figure(OUTPUT) == 0);
    for (i = 0; i < n_items && strcmp(items[i].text, "\\326") != 0; i++) {
    }
    CLEED_TEST_ASSERT(i + 5 < n_items);
    item = &items[i];
    CLEED_TEST_ASSERT(strcmp(item[1].text, "7 ") == 0 && strcmp(item[2].text, "af") == 0);
    CLEED_TEST_ASSERT(strcmp(item[3].text, " 90\\260 \\327 ") == 0 && strcmp(item[4].text, "d") == 0);
    CLEED_TEST_ASSERT(strcmp(item[5].text, "${NO} \\327(x)") == 0);
    CLEED_TEST_ASSERT(strlen(item[6].text) == 60 && strlen(item[7].text) == 60 && strlen(item[8].text) == 10);
    return 0;
}

/* The same areas and texts in the other format, y points down there */
static int test_svg(void)
{
    static const char *const options[] = {"-s", "-c", "-t", "a<b & \316\261", "--vectors", "0", "0"};
    const char *const name = "test_patt_draw.svg";
    char line[2000], number[40];
    FILE *file;
    double view[4];
    int i = 0, k, groups = 0, end = 0, title = 0, n = 0;

    CLEED_TEST_ASSERT(make_figure(R7, 7, options, OUTPUT) == 0 && read_figure(OUTPUT) == 0);
    CLEED_TEST_ASSERT(make_figure(R7, 7, options, name) == 0);
    file = fopen(name, "r");
    CLEED_TEST_ASSERT(file != NULL && fgets(line, sizeof(line), file) != NULL && strncmp(line, "<?xml ", 6) == 0);
    CLEED_TEST_ASSERT(fgets(line, sizeof(line), file) != NULL && strstr(line, "viewBox=\"") != NULL);
    CLEED_TEST_ASSERT(sscanf(strstr(line, "viewBox=\""), "viewBox=\"%lf %lf %lf %lf\"", &view[0], &view[1], &view[2],
                             &view[3]) == 4);
    CLEED_TEST_ASSERT(fabs(PATT_PAGE_X + view[0] - box[0]) <= 1. && fabs(PATT_PAGE_Y - view[1] - box[3]) <= 1.);
    CLEED_TEST_ASSERT(fabs(view[2] - (box[2] - box[0])) <= 2. && fabs(view[3] - (box[3] - box[1])) <= 2.);

    while (fgets(line, sizeof(line), file) != NULL) {
        const item_t *item = &items[i];
        double x = 0., y = 0., size = 0.;

        groups += count(line, "<g ") - count(line, "</g>");
        end = (strcmp(line, "</svg>\n") == 0);
        if (strncmp(line, "<circle ", 8) != 0 && strncmp(line, "<polygon ", 9) != 0 && strncmp(line, "<text ", 6) != 0) {
            continue;
        }
        CLEED_TEST_ASSERT(i < n_items);
        if (sscanf(line, "<circle cx=\"%lf\" cy=\"%lf\" r=\"%lf\"", &x, &y, &size) == 3) {
            CLEED_TEST_ASSERT(item->corners == 0);
        } else if (sscanf(line, "<text x=\"%lf\" y=\"%lf\" font-size=\"%lf\"", &x, &y, &size) == 3) {
            CLEED_TEST_ASSERT(item->corners == -1);
            CLEED_TEST_ASSERT((strstr(line, "bold") != NULL) == (strcmp(item->font, "PattBold") == 0));
            if (strstr(line, ">a&#60;b &#38; &#945;</text>") != NULL) {
                CLEED_TEST_ASSERT(strcmp(item->text, "a<b & ") == 0);
                title++;
            } else {
                CLEED_TEST_ASSERT(strstr(line, item->text) != NULL);
            }
        } else {
            const char *text = line + strlen("<polygon points=\"");
            double corner[2], first[2] = {0., 0.};
            for (k = 0; sscanf(text, "%lf,%lf%n", &corner[0], &corner[1], &n) == 2; k++) {
                if (k == 0) {
                    memcpy(first, corner, sizeof(first));
                }
                x += corner[0];
                y += corner[1];
                text += n;
            }
            CLEED_TEST_ASSERT(k == item->corners);
            x /= k;
            y /= k;
            size = hypot(first[0] - x, first[1] - y);
            CLEED_TEST_ASSERT(cos((atan2(y - first[1], first[0] - x) * 180. / 3.14159265358979 - item->angle) / 57.3) > 0.999);
        }
        CLEED_TEST_ASSERT(fabs(x - item->x) < 0.02 && fabs(-y - item->y) < 0.02 && fabs(size - item->size) < 0.02);
        snprintf(number, sizeof(number), "rgb(%d,%d,%d)", (int)(255. * item->color[0] + 0.5),
                 (int)(255. * item->color[1] + 0.5), (int)(255. * item->color[2] + 0.5));
        if (has_color(item, 0., 0., 0.) || has_color(item, 1., 0., 0.) || has_color(item, 0., 0., 1.)) {
            CLEED_TEST_ASSERT(strstr(line, number) != NULL);
        }
        CLEED_TEST_ASSERT((strstr(line, "stroke-width") != NULL) == (item->paint == 'B' || item->paint == 'S'));
        CLEED_TEST_ASSERT((strstr(line, "fill=\"none\"") != NULL) == (item->paint == 'S'));
        for (i++; i < n_items && items[i].x > 1.e8; i++) { /* second part of a text with another font */
        }
    }
    fclose(file);
    remove(name);
    CLEED_TEST_ASSERT(i == n_items && end && groups == 0 && title == 1);
    return 0;
}

/* Two input files: each has its own colours, and the index 0,0 is written once, also if only the second file or
   both have indices. */
static int test_two_files(void)
{
    static const struct {
        const char *files;
        int zero, labels; /* number of indices 0,0 and of all indices */
    } index[] = {{"0", 1, 5}, {"1", 1, 5}, {"0,1", 1, 9}};
    static const char *const inputs[2] = {"c one\n1 0\n0 1\n1.1\n2\n2 0\n0 1\nR90\n", "c two\n1 0\n0 1\n1.1\n1\n1 1\n-1 1\n"};
    static const char *const names[2] = {"test_patt_draw.1", "test_patt_draw.2"};
    static const double colors[2][2][3] = {{{0., 0., 0.}, {0.25, 0.25, 0.25}}, {{0.7, 0.1, 0.}, {1., 0., 0.}}};
    char *argv[] = {(char *)"patt", (char *)"-i", (char *)names[0], (char *)names[1], (char *)"-o", (char *)OUTPUT};
    patt_drawing_t drawing, indices;
    pattern_t *pat[2];
    int i, n = 0, spots[2][2] = {{0, 0}, {0, 0}};

    for (i = 0; i < 2; i++) {
        FILE *file;
        CLEED_TEST_ASSERT(cleed_test_write_text_file(names[i], inputs[i]) == 0 && (file = fopen(names[i], "r")) != NULL);
        pat[i] = pattern_read(file, names[i]);
        fclose(file);
        remove(names[i]);
        CLEED_TEST_ASSERT(pat[i] != NULL);
    }
    patt_parse_args(6, argv, &drawing);
    CLEED_TEST_ASSERT(drawing.n_files == 2);
    for (i = 0; i < 3; i++) {
        char *arguments[10];
        int j;

        memcpy(arguments, argv, sizeof(argv));
        arguments[6] = (char *)"--index";
        arguments[7] = (char *)index[i].files;
        patt_parse_args(8, arguments, &indices);
        CLEED_TEST_ASSERT(patt_draw(&indices, pat, 2) == 0 && read_figure(OUTPUT) == 0);
        for (j = 0, n = 0; j < n_items; j++) {
            n += (items[j].corners == -1 && strcmp(items[j].text, "0,0") == 0);
        }
        CLEED_TEST_ASSERT(n == index[i].zero && count_labels(',') == index[i].labels && count_labels('/') == 0);
        CLEED_TEST_ASSERT(check_item(-1, -13.636, 13.091, 18.182, "0,0") == 0);
        CLEED_TEST_ASSERT(find_text("0,0")->color[0] == (i == 1 ? 0.7 : 0.));
    }
    CLEED_TEST_ASSERT(patt_draw(&drawing, pat, 2) == 0 && read_figure(OUTPUT) == 0);
    pattern_free(pat[0]);
    pattern_free(pat[1]);

    for (i = 0, n = 0; i < n_items; i++) {
        const int large = items[i].size > 5., file = items[i].color[0] > 0.5;
        n += (items[i].corners == -1 && strcmp(items[i].text, "0,0") == 0);
        if (items[i].corners >= 0) {
            const double *color = colors[file][!large];
            CLEED_TEST_ASSERT(has_color(&items[i], color[0], color[1], color[2]));
            spots[file][large]++;
        }
    }
    /* 5 spots of the substrate, 2 x 7 and 9 of the superstructures */
    CLEED_TEST_ASSERT(n == 1 && spots[0][1] == 5 && spots[1][1] == 5 && spots[0][0] == 14 && spots[1][0] == 9);
    CLEED_TEST_ASSERT(find_text("one")->y > find_text("two")->y);
    CLEED_TEST_ASSERT(has_color(find_text("two"), 0.7, 0.1, 0.));
    return 0;
}

/* Compare with a figure of version 1.3 (1994). "sign" is -1 if the vectors were left-handed: that version wrote
   all indices with the wrong sign then. The circles must be the same, no one may be missing or too much. */
static int test_old_figure(const char *folder, const char *name, const char *input, int sign)
{
    static char used[MAX_ITEMS];
    char path[1000], line[400];
    int n_old = 0, n_new = 0, n_labels = 0, missing = 0, i, found = -1, polygon = 0;
    FILE *file;

    CLEED_TEST_ASSERT(make_figure(input, 0, NULL, OUTPUT) == 0 && read_figure(OUTPUT) == 0);
    memset(used, 0, sizeof(used));
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    file = fopen(path, "r");
    CLEED_TEST_ASSERT(file != NULL);
    while (fgets(line, sizeof(line), file) != NULL) {
        double x, y, r;
        char label[100];

        if (strncmp(line, "newpath", 7) == 0) {
            polygon = 1; /* the next label is one of the other domains */
        }
        if (sscanf(line, "%lf %lf %lf 0 360 arc", &x, &y, &r) == 3) {
            n_old++;
            polygon = 0;
            for (found = 0; found < n_items; found++) {
                const item_t *item = &items[found];
                if (item->corners == 0 && fabs(item->x - x) < 0.12 && fabs(item->y - y) < 0.12 &&
                    fabs(item->size - r) < 0.06) {
                    break;
                }
            }
            if (found == n_items) {
                missing++;
            } else {
                used[found] = 1;
            }
        } else if (!polygon && found >= 0 && found < n_items &&
                   sscanf(line, "%lf %lf moveto (%99[^)]) show", &x, &y, label) == 3) {
            const item_t *item = &items[found];
            const double size = item->size;
            const item_t *text = NULL;

            /* the indices of the substrate were 2 points nearer to the spots */
            for (i = 0; i < n_items; i++) {
                if (items[i].corners == -1 && fabs(items[i].size - 2. * size) < 0.03 &&
                    items[i].y - y > -0.15 && items[i].y - y < 2.15 && fabs(items[i].x - x) < 0.15) {
                    text = &items[i];
                }
            }
            if (text != NULL && sign < 0) {
                int h[2], k[2];
                CLEED_TEST_ASSERT(sscanf(text->text, "%d,%d", &h[0], &k[0]) == 2);
                CLEED_TEST_ASSERT(sscanf(label, "%d,%d", &h[1], &k[1]) == 2);
                CLEED_TEST_ASSERT(h[0] == -h[1] && k[0] == -k[1]);
            } else if (text == NULL || strcmp(text->text, label) != 0) {
                fprintf(stderr, "%s: label '%s' at %g %g, but '%s'\n", name, label, x, y, text ? text->text : "none");
                return 1;
            }
            n_labels++;
        }
    }
    fclose(file);
    for (i = 0; i < n_items; i++) {
        if (items[i].corners == 0) {
            n_new++;
            CLEED_TEST_ASSERT(used[i]);
        }
    }
    fprintf(stderr, "%s: %d spots, now %d, %d labels, %d missing\n", name, n_old, n_new, n_labels, missing);
    CLEED_TEST_ASSERT(missing == 0 && n_labels > 5);
    return 0;
}

static int test_lists(void)
{
    int flags[5];

    CLEED_TEST_ASSERT(patt_decode_list("0,2-3", 5, flags) == 0);
    CLEED_TEST_ASSERT(flags[0] && !flags[1] && flags[2] && flags[3] && !flags[4]);
    CLEED_TEST_ASSERT(patt_decode_list("3*", 5, flags) == 0);
    CLEED_TEST_ASSERT(!flags[0] && !flags[1] && !flags[2] && flags[3] && flags[4]);
    CLEED_TEST_ASSERT(patt_decode_list("4,1", 5, flags) == 0 && flags[4] && flags[1] && !flags[0]);
    CLEED_TEST_ASSERT(patt_decode_list("", 5, flags) && patt_decode_list("5", 5, flags));
    CLEED_TEST_ASSERT(patt_decode_list("3-1", 5, flags) && patt_decode_list("1-9", 5, flags));
    CLEED_TEST_ASSERT(patt_decode_list("1,", 5, flags) && patt_decode_list("1 2", 5, flags));
    CLEED_TEST_ASSERT(patt_decode_list("x", 5, flags) && patt_decode_list("-1", 5, flags));
    CLEED_TEST_ASSERT(patt_decode_list("0", 0, flags) && patt_decode_list("99999999999999999999999", 5, flags));
    return 0;
}

int main(int argc, char *argv[])
{
    int result;

    CLEED_TEST_ASSERT(argc == 2);
    result = test_lists() || test_fixed_figure() || test_gun() || test_shared_spots() || test_all_spots() || test_options() || test_characters() || test_texts() ||
             test_svg() || test_two_files() ||
             test_old_figure(argv[1], "pattern.2r3.patt",
                             "1.0 -1.732\n1.0 1.732\n1.1\n1\n4 2\n2 4\n", 1) ||
             test_old_figure(argv[1], "pattern.r7.patt",
                             "1.0 -1.732\n1.0 1.732\n1.2\n2\n3 2\n-2 1\nSy\n", 1) ||
             test_old_figure(argv[1], "test.out.patt",
                             "1.0 1.732\n1.0 -1.732\n2.1\n1\n1 0\n0 1\n", -1) ||
             /* multiple scattering, also at reciprocal vectors of the superstructure outside of the circle */
             test_old_figure(argv[1], "pattern.os.patt",
                             "1.0 -1.732\n1.0 1.732\n1.3\n1\n0.924 0.116\n0.116 0.924\n", 1);
    remove(OUTPUT);
    return result;
}
