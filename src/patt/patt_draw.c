/*********************************************************************
 *                       PATT_DRAW.C
 *
 *  Copyright 1993-2014 Georg Held
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*! \file
 *  The figure: spots, indices, vectors, screen, electron gun and texts. It is drawn with the functions of
 *  an output format. The figure is drawn twice, first only to find its size.
 */

#include "patt.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define TITLE_X (-250.)       /* titles of the input files */
#define TITLE_Y 235.          /* the last one, above the indices of the spots */
#define TITLE_STEP 25.
#define TITLE_SIZE 20.
#define MAIN_TITLE_Y 350.     /* title and header of the arguments, higher if there are many titles below */
#define HEADER_Y 400.
#define COMMENT_SIZE 200
#define MARGIN 1.             /* around the figure, the circles of Ghostscript are not exact */

/* The spots of one input file and what is drawn of them */
typedef struct layer_t
{
  const pattern_t *pat;
  spots_t gs;               /* substrate */
  spots_t *ss;              /* superstructure, for each domain */
  int vectors_gs;           /* draw the reciprocal vectors of the substrate */
  int *vectors_ss;          /* and of each domain */
} layer_t;

/*********************************************************************
 * Size of the figure
 *********************************************************************/

/* Extend the size by a rectangle, or by its part in the clipping circle. */
static void extend(patt_canvas_t *canvas, double left, double bottom, double right, double top)
{
  const double edges[4] = {left, bottom, right, top};
  int i;

  for (i = 0; i < 4; i++)
  {
    double value = edges[i];
    const double limit = canvas->clip_radius;

    if (limit > 0.) value = (value > limit) ? limit : (value < -limit) ? -limit : value;
    if ((i < 2) ? value < canvas->box[i] : value > canvas->box[i]) canvas->box[i] = value;
  }
}

static void box_begin(patt_canvas_t *canvas, const char *title, const double box[4])
{
  (void)canvas;
  (void)title;
  (void)box;
}

static void box_comment(patt_canvas_t *canvas, const char *text)
{
  (void)canvas;
  (void)text;
}

static void box_circle(patt_canvas_t *canvas, double x, double y, double radius)
{
  const double r = radius + 0.5 * canvas->line_width;
  extend(canvas, x - r, y - r, x + r, y + r);
}

static void box_polygon(patt_canvas_t *canvas, const double (*corners)[2], int n)
{
  const double w = canvas->line_width;      /* the lines of a triangle meet in a point outside */
  int i;

  for (i = 0; i < n; i++) extend(canvas, corners[i][0] - w, corners[i][1] - w, corners[i][0] + w, corners[i][1] + w);
}

/* The width of the characters is not known exactly, but they are not wider than this. */
static void box_text(patt_canvas_t *canvas, double x, double y, double size, patt_font_t font, const char *text)
{
  double width = 0.;
  unsigned long c;

  (void)font;
  while ((c = patt_next_character(&text)) != 0)
  {
    if (c < 0x7F && strchr("mwMW%@&", (int)c) != NULL) width += 1.;
    else if (c < 0x7F && strchr(" ijlt.,:;'!|()[]-/", (int)c) != NULL) width += 0.36;
    else if (c >= 'A' && c <= 'Z') width += 0.8;
    else if (c >= 0x7F) width += 1.;
    else width += 0.58;
  }
  extend(canvas, x, y - 0.25 * size, x + width * size, y + 0.95 * size);
}

static void box_clip(patt_canvas_t *canvas, double radius)
{
  (void)canvas;
  (void)radius;
}

static void box_end(patt_canvas_t *canvas)
{
  (void)canvas;
}

static const patt_format_t box_format = {
  "box", box_begin, box_comment, box_circle, box_polygon, box_text, box_clip, box_end
};

/*********************************************************************
 * Parts of the figure
 *********************************************************************/

static void circle(patt_canvas_t *canvas, double x, double y, double radius)
{
  canvas->format->circle(canvas, x, y, radius);
}

/* regular polygon, the first corner is in the direction "angle" */
static void regular_polygon(patt_canvas_t *canvas, double x, double y, double radius, int n, double angle)
{
  double corners[6][2];
  int i;

  for (i = 0; i < n; i++)
  {
    const double phi = (angle + 360. * i / n) * M_PI / 180.;
    corners[i][0] = x + radius * cos(phi);
    corners[i][1] = y + radius * sin(phi);
  }
  canvas->format->polygon(canvas, (const double (*)[2]) corners, n);
}

/* Draw a spot. Every domain has another shape, after six of them they are repeated. */
static void draw_spot(patt_canvas_t *canvas, double x, double y, double radius, size_t shape)
{
  switch (shape % 6)
  {
    case 0: circle(canvas, x, y, radius); break;
    case 1: regular_polygon(canvas, x, y, radius, 4, 45.); break;     /* square */
    case 2: regular_polygon(canvas, x, y, radius, 3, 90.); break;     /* triangle, up */
    case 3: regular_polygon(canvas, x, y, radius, 3, -90.); break;    /* triangle, down */
    case 4: regular_polygon(canvas, x, y, radius, 4, 0.); break;      /* diamond */
    default: regular_polygon(canvas, x, y, radius, 6, 90.); break;    /* hexagon */
  }
}

/* Straight line as an area. The ends are at from and to. */
static void draw_bar(patt_canvas_t *canvas, const double from[2], const double to[2], double width)
{
  const double dx = to[0] - from[0], dy = to[1] - from[1], length = hypot(dx, dy);
  const double nx = -0.5 * width * dy / length, ny = 0.5 * width * dx / length;
  double corners[4][2];

  corners[0][0] = from[0] + nx;
  corners[0][1] = from[1] + ny;
  corners[1][0] = to[0] + nx;
  corners[1][1] = to[1] + ny;
  corners[2][0] = to[0] - nx;
  corners[2][1] = to[1] - ny;
  corners[3][0] = from[0] - nx;
  corners[3][1] = from[1] - ny;
  canvas->format->polygon(canvas, (const double (*)[2]) corners, 4);
}

/* Arrow from the origin to g, and a name like a1* on the side which is not the one of the vector "other" */
static void draw_vector(patt_canvas_t *canvas, const double g[2], const double other[2], double width, double size,
                        const char *name, const char *number)
{
  const double origin[2] = {0., 0.};
  const double length = hypot(g[0], g[1]), ex = g[0] / length, ey = g[1] / length;
  const double head = (length > 10. * width) ? 5. * width : 0.5 * length;
  const double side = (ex * other[1] - ey * other[0] > 0.) ? 1. : -1.;
  double corners[3][2], neck[2], x, y;

  neck[0] = (length - head) * ex;
  neck[1] = (length - head) * ey;
  draw_bar(canvas, origin, neck, width);
  corners[0][0] = g[0];
  corners[0][1] = g[1];
  corners[1][0] = neck[0] - 0.4 * head * ey;
  corners[1][1] = neck[1] + 0.4 * head * ex;
  corners[2][0] = neck[0] + 0.4 * head * ey;
  corners[2][1] = neck[1] - 0.4 * head * ex;
  canvas->format->polygon(canvas, (const double (*)[2]) corners, 3);

  x = 0.55 * g[0] + side * 0.8 * size * ey - 0.4 * size;
  y = 0.55 * g[1] - side * 0.8 * size * ex - 0.3 * size;
  canvas->format->text(canvas, x, y, size, PATT_BOLD, name);
  canvas->format->text(canvas, x + 0.58 * size, y - 0.2 * size, 0.5 * size, PATT_BOLD, number);
  canvas->format->text(canvas, x + 0.58 * size, y + 0.2 * size, 0.8 * size, PATT_BOLD, "*");
}

/* Is an earlier input file drawn with the indices of the substrate? Then 0,0 is there already. */
static int earlier_index(const patt_drawing_t *drawing, int i_file)
{
  while (i_file > 0)
    if (drawing->index_gs[--i_file]) return(1);
  return(0);
}

/* Draw the substrate spots of a file, or their indices. */
static void draw_substrate(patt_canvas_t *canvas, const patt_drawing_t *drawing, const layer_t *layer, int i_file,
                           int indices)
{
  const double scale = PATT_MAX_RADIUS / layer->pat->radius;
  const double r = (drawing->radius_gs > 0.) ? drawing->radius_gs : PATT_RADIUS_GS / layer->pat->radius;
  const int without_00 = earlier_index(drawing, i_file);
  size_t i;

  for (i = 0; i < layer->gs.n_spots; i++)
  {
    const spot_t *spot = &layer->gs.list[i];
    const double x = scale * spot->x, y = scale * spot->y;

    if (!indices) draw_spot(canvas, x, y, r, 0);
    else if (!without_00 || spot->h != 0. || spot->k != 0.)
      canvas->format->text(canvas, x - 1.5 * r, y + r + 4., 2. * r, PATT_ROMAN, spot->label);
  }
}

/* Draw the superstructure spots of a file, or their indices. Domains can have a spot at the same place. The
   index is written once then, for the first of them. Without symbols the later spots are smaller, so that all
   of them can be seen. */
static void draw_superstructure(patt_canvas_t *canvas, const patt_drawing_t *drawing, const layer_t *layer, int i_file,
                                int indices)
{
  const double scale = PATT_MAX_RADIUS / layer->pat->radius;
  const double r = (drawing->radius_ss > 0.) ? drawing->radius_ss : PATT_RADIUS_SS / layer->pat->radius;
  size_t i, i_domain;

  for (i_domain = 0; i_domain < layer->pat->n_domains; i_domain++)
  {
    const pattern_domain_t *domain = &layer->pat->domains[i_domain];
    const spots_t *spots = &layer->ss[i_domain];

    canvas->color = patt_spot_color(drawing->scheme, SPOT_SS, i_file, drawing->n_files, i_domain);
    if (!indices)
    {
      char comment[COMMENT_SIZE];
      snprintf(comment, sizeof(comment), "domain %lu: M = (%.3f %.3f / %.3f %.3f), %s", (unsigned long)i_domain,
               domain->M[0][0], domain->M[0][1], domain->M[1][0], domain->M[1][1],
               domain->commensurate ? "commensurate" : "incommensurate");
      canvas->format->comment(canvas, comment);
    }
    for (i = 0; i < spots->n_spots; i++)
    {
      const spot_t *spot = &spots->list[i];
      const double x = scale * spot->x, y = scale * spot->y;
      size_t before = 0, after = 0, j;

      if (indices ? spot->label[0] != '\0' : !drawing->symbols)
        for (j = 0; j < layer->pat->n_domains; j++)
          if (j != i_domain && pattern_domain_has(layer->pat, j, spot)) (*(j < i_domain ? &before : &after))++;

      if (!indices)
        draw_spot(canvas, x, y, r * (double)(after + 1) / (double)(before + after + 1), drawing->symbols ? i_domain : 0);
      else if (spot->label[0] != '\0' && before == 0)
        canvas->format->text(canvas, x - (domain->commensurate ? 3. : 4.) * r, y + r + 2., 2. * r, PATT_ROMAN,
                             spot->label);
    }
  }
}

/* Draw the spots of a file, or their indices. The last ones are in front of the others. */
static void draw_spots(patt_canvas_t *canvas, const patt_drawing_t *drawing, const layer_t *layer, int i_file,
                       int indices)
{
  int part;

  canvas->line_width = PATT_LINE_WIDTH;
  for (part = 0; part < 2; part++)
  {
    if (part == (drawing->overlap ? 0 : 1))
    {
      canvas->color = patt_spot_color(drawing->scheme, SPOT_GS, i_file, drawing->n_files, 0);
      canvas->fill = drawing->fill_gs;
      if (!indices) canvas->format->comment(canvas, "substrate");
      if (!indices || drawing->index_gs[i_file]) draw_substrate(canvas, drawing, layer, i_file, indices);
    }
    else
    {
      canvas->fill = drawing->fill_ss;
      if (!indices || drawing->index_ss[i_file]) draw_superstructure(canvas, drawing, layer, i_file, indices);
    }
  }
}

static void draw_vectors(patt_canvas_t *canvas, const patt_drawing_t *drawing, const layer_t *layer, int i_file)
{
  const double scale = PATT_MAX_RADIUS / layer->pat->radius;
  size_t i_domain;
  int i, j;

  canvas->line_width = 0.;
  canvas->fill = 1;
  for (i_domain = 0; i_domain <= layer->pat->n_domains; i_domain++)
  {
    const int substrate = (i_domain == layer->pat->n_domains);      /* in front of the others */
    double g[2][2];

    if (substrate ? !layer->vectors_gs : !layer->vectors_ss[i_domain]) continue;
    if (substrate) pattern_substrate_vectors(layer->pat, g);
    else pattern_domain_vectors(layer->pat, i_domain, g);
    for (i = 0; i < 2; i++)
      for (j = 0; j < 2; j++) g[i][j] *= scale;

    canvas->color = patt_spot_color(drawing->scheme, substrate ? SPOT_GS : SPOT_SS, i_file, drawing->n_files, i_domain);
    for (i = 0; i < 2; i++)
    {
      char number[32];

      if (substrate) snprintf(number, sizeof(number), "%d", i + 1);
      else snprintf(number, sizeof(number), "%d,%lu", i + 1, (unsigned long)i_domain);
      draw_vector(canvas, g[i], g[1 - i], substrate ? 3. : 2., substrate ? 20. : 14., substrate ? "a" : "b", number);
    }
  }
}

static void draw_screen_edge(patt_canvas_t *canvas)
{
  canvas->color = PATT_SCREEN_EDGE;
  canvas->line_width = PATT_SCREEN_WIDTH;
  canvas->fill = 0;
  canvas->format->comment(canvas, "edge of the screen");
  circle(canvas, 0., 0., PATT_MAX_RADIUS + 0.5 * PATT_SCREEN_WIDTH);
}

static void draw_gun(patt_canvas_t *canvas, const patt_drawing_t *drawing)
{
  const double phi = drawing->gun_angle * M_PI / 180.;
  const double origin[2] = {0., 0.};
  double edge[2];

  edge[0] = PATT_MAX_RADIUS * cos(phi);
  edge[1] = PATT_MAX_RADIUS * sin(phi);
  canvas->color = PATT_BLACK;
  canvas->line_width = 0.;
  canvas->fill = 1;
  canvas->format->comment(canvas, "electron gun");
  draw_bar(canvas, origin, edge, drawing->gun_radius / 3.);
  circle(canvas, 0., 0., drawing->gun_radius);
}

/* Write a text of the arguments or of a file. Returns 0, or 1 if there is not enough memory. */
static int draw_text(patt_canvas_t *canvas, const patt_text_t *text, patt_font_t font)
{
  char *result;

  if (text->text == NULL || text->text[0] == '\0') return(0);
  result = patt_substitute(text->text);
  if (result == NULL) return(1);
  canvas->format->text(canvas, text->x, text->y, text->size, font, result);
  free(result);
  return(0);
}

/* The text at its default place, which is at least "distance" above the text below it */
static patt_text_t above(patt_text_t text, double y, double below, double distance)
{
  if (text.y == PATT_DEFAULT_Y) text.y = fmax(y, below + distance);
  return(text);
}

/* Draw everything. Returns 0, or 1 if there is not enough memory. */
static int draw_figure(patt_canvas_t *canvas, const patt_drawing_t *drawing, const layer_t *layers, int n_layers)
{
  const char *name = drawing->title.text;
  patt_text_t main_title, header;
  size_t n_titles = 0, i;
  double top;
  int i_file, indices, error = 0;
  char *title;

  for (i_file = 0; i_file < n_layers; i_file++)
  {
    n_titles += layers[i_file].pat->n_titles;
    if (name == NULL && layers[i_file].pat->n_titles > 0) name = layers[i_file].pat->titles[0];
  }
  top = TITLE_Y + TITLE_STEP * ((double)n_titles - 1.);
  main_title = above(drawing->title, MAIN_TITLE_Y, top, 30.);
  if (drawing->title.y == PATT_DEFAULT_Y && main_title.text != NULL && main_title.text[0] != '\0')
    top = main_title.y + 5.;
  header = above(drawing->header, HEADER_Y, top, 25.);

  title = patt_substitute((name != NULL) ? name : "LEED pattern");
  if (title == NULL) return(1);
  canvas->format->begin(canvas, title, canvas->box);
  free(title);

  if (drawing->screen && drawing->fill_screen)
  {
    canvas->color = PATT_SCREEN_FILL;
    canvas->line_width = 0.;
    canvas->fill = 1;
    circle(canvas, 0., 0., PATT_MAX_RADIUS + PATT_SCREEN_WIDTH);
  }
  if (drawing->screen && !drawing->clip) draw_screen_edge(canvas);      /* behind the indices */

  if (drawing->clip) canvas->format->clip(canvas, canvas->clip_radius = PATT_MAX_RADIUS + PATT_SCREEN_WIDTH);
  for (indices = 0; indices < 2; indices++)       /* the indices are in front of all spots */
    for (i_file = 0; i_file < n_layers; i_file++)
    {
      if (!indices)
      {
        char comment[COMMENT_SIZE];
        snprintf(comment, sizeof(comment), "input file %d: radius %.4g", i_file, layers[i_file].pat->radius);
        canvas->format->comment(canvas, comment);
      }
      draw_spots(canvas, drawing, &layers[i_file], i_file, indices);
    }
  if (drawing->clip) canvas->format->clip(canvas, canvas->clip_radius = 0.);
  if (drawing->screen && drawing->clip) draw_screen_edge(canvas);       /* over the parts of spots */

  if (drawing->gun) draw_gun(canvas, drawing);
  if (drawing->vectors)
  {
    canvas->format->comment(canvas, "reciprocal lattice vectors");
    for (i_file = 0; i_file < n_layers; i_file++) draw_vectors(canvas, drawing, &layers[i_file], i_file);
  }

  canvas->line_width = 0.;
  canvas->format->comment(canvas, "texts");
  for (i_file = 0; i_file < n_layers; i_file++)
  {
    canvas->color = patt_spot_color(drawing->scheme, SPOT_GS, i_file, drawing->n_files, 0);
    for (i = 0; i < layers[i_file].pat->n_titles; i++)
    {
      patt_text_t line = {NULL, TITLE_X, TITLE_Y, TITLE_SIZE};
      line.text = layers[i_file].pat->titles[i];
      line.y += TITLE_STEP * (double)--n_titles;
      error |= draw_text(canvas, &line, PATT_ROMAN);
    }
  }
  canvas->color = PATT_BLACK;
  error |= draw_text(canvas, &main_title, PATT_BOLD);
  error |= draw_text(canvas, &header, PATT_ROMAN);
  error |= draw_text(canvas, &drawing->footer, PATT_ROMAN);
  error |= draw_text(canvas, &drawing->energy, PATT_BOLD_ITALIC);

  canvas->format->end(canvas);
  return(error);
}

/*********************************************************************
 * Preparation and output
 *********************************************************************/

/* Which vectors are drawn? Returns 0, or 1 with a message. */
static int select_vectors(const patt_drawing_t *drawing, layer_t *layers, int n_layers)
{
  int flags[PATT_MAX_FILES], i;

  if (!drawing->vectors) return(0);
  if (drawing->n_lists > n_layers + 1)
  {
    fprintf(stderr, "*** error (patt): --vectors has %d lists of domains, but there are %d input files\n",
            drawing->n_lists - 1, n_layers);
    return(1);
  }
  if (patt_decode_list(drawing->lists[0], (size_t)n_layers, flags))
  {
    fprintf(stderr, "*** error (patt): wrong list of files '%s' for --vectors, the last file has number %d\n",
            drawing->lists[0], n_layers - 1);
    return(1);
  }
  for (i = 0; i < n_layers; i++) layers[i].vectors_gs = flags[i];
  for (i = 0; i < drawing->n_lists - 1; i++)
    if (patt_decode_list(drawing->lists[i + 1], layers[i].pat->n_domains, layers[i].vectors_ss))
    {
      fprintf(stderr, "*** error (patt): wrong list of domains '%s' for --vectors, input file %d has %lu domains "
              "(the first one has number 0)\n", drawing->lists[i + 1], i, (unsigned long)layers[i].pat->n_domains);
      return(1);
    }
  return(0);
}

/* Calculate the spots of one file. Returns 0, or 1 if there is not enough memory. */
static int prepare_layer(const pattern_t *pat, layer_t *layer)
{
  size_t i;

  layer->pat = pat;
  layer->ss = (spots_t *) calloc(pat->n_domains + 1, sizeof(spots_t));
  layer->vectors_ss = (int *) calloc(pat->n_domains + 1, sizeof(int));
  if (layer->ss == NULL || layer->vectors_ss == NULL || pattern_substrate_spots(pat, &layer->gs)) return(1);
  for (i = 0; i < pat->n_domains; i++)
    if (pattern_domain_spots(pat, i, &layer->ss[i])) return(1);
  return(0);
}

static void free_layer(layer_t *layer)
{
  size_t i;

  if (layer->ss != NULL)
    for (i = 0; i < layer->pat->n_domains; i++) spots_free(&layer->ss[i]);
  free(layer->ss);
  free(layer->vectors_ss);
  spots_free(&layer->gs);
}

/* Write the figure. Returns 0, or 1 with a message. */
static int write_figure(patt_canvas_t *canvas, const patt_drawing_t *drawing, const layer_t *layers, int n_layers)
{
  const char *name = (drawing->output != NULL) ? drawing->output : "stdout";
  int error;

  canvas->format = drawing->format;
  canvas->stream = (drawing->output != NULL) ? fopen(drawing->output, "w") : stdout;
  if (canvas->stream == NULL)
  {
    fprintf(stderr, "*** error (patt): cannot open the output file '%s'\n", name);
    return(1);
  }
  error = draw_figure(canvas, drawing, layers, n_layers);
  if (ferror(canvas->stream)) error = 1;
  if ((canvas->stream == stdout) ? fflush(stdout) : fclose(canvas->stream)) error = 1;
  if (error) fprintf(stderr, "*** error (patt): cannot write '%s'\n", name);
  return(error);
}

int patt_draw(const patt_drawing_t *drawing, pattern_t *const *patterns, int n_patterns)
{
  layer_t layers[PATT_MAX_FILES];
  patt_canvas_t canvas;
  int i, n_layers = 0, error = 0;

  memset(layers, 0, sizeof(layers));
  memset(&canvas, 0, sizeof(canvas));
  canvas.format = &box_format;

  while (n_layers < n_patterns && !error)
  {
    error = prepare_layer(patterns[n_layers], &layers[n_layers]);
    n_layers++;
  }
  if (!error) error = select_vectors(drawing, layers, n_layers) ? 2 : 0;
  if (!error) error = draw_figure(&canvas, drawing, layers, n_layers);
  for (i = 0; i < 4; i++) canvas.box[i] += (i < 2) ? -MARGIN : MARGIN;
  if (error == 1) fprintf(stderr, "*** error (patt): not enough memory\n");
  if (!error) error = write_figure(&canvas, drawing, layers, n_layers);

  for (i = 0; i < n_layers; i++) free_layer(&layers[i]);
  return(error != 0);
}
