/*********************************************************************
 *                       PATT_DRAW_SVG.C
 *
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*! \file
 *  Output of Scalable Vector Graphics (SVG), for example for web pages. The y axis points down there.
 */

#include "patt.h"

/* Text with ASCII characters only */
static void put_text(FILE *stream, const char *text)
{
  unsigned long c;

  while ((c = patt_next_character(&text)) != 0)
  {
    if (c >= 0x7F || c == '<' || c == '>' || c == '&') fprintf(stream, "&#%lu;", c);
    else fputc((int)c, stream);
  }
}

static void svg_begin(patt_canvas_t *canvas, const char *title, const double box[4])
{
  FILE *stream = canvas->stream;

  fprintf(stream, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
          "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.0fpt\" height=\"%.0fpt\" "
          "viewBox=\"%.2f %.2f %.2f %.2f\">\n<title>",
          box[2] - box[0], box[3] - box[1], box[0], -box[3], box[2] - box[0], box[3] - box[1]);
  put_text(stream, title);
  fprintf(stream, "</title>\n<desc>%s</desc>\n", PATT_CREATOR);
}

/* "--" is not allowed in a comment */
static void svg_comment(patt_canvas_t *canvas, const char *text)
{
  unsigned long c, before = ' ';

  fputs("<!-- ", canvas->stream);
  while ((c = patt_next_character(&text)) != 0)
  {
    fputc((c >= 0x7F) ? '?' : (c == '-' && before == '-') ? ' ' : (int)c, canvas->stream);
    before = (c == '-' && before == '-') ? ' ' : c;
  }
  fputs(" -->\n", canvas->stream);
}

static void put_color(const patt_canvas_t *canvas)
{
  const patt_color_t *color = &canvas->color;

  fprintf(canvas->stream, "rgb(%d,%d,%d)", (int)(255. * color->red + 0.5), (int)(255. * color->green + 0.5),
          (int)(255. * color->blue + 0.5));
}

/* attributes of an area, and its end */
static void put_paint(const patt_canvas_t *canvas)
{
  fputs(" fill=\"", canvas->stream);
  if (canvas->fill) put_color(canvas);
  else fputs("none", canvas->stream);
  if (canvas->line_width > 0.)
  {
    fputs("\" stroke=\"", canvas->stream);
    put_color(canvas);
    fprintf(canvas->stream, "\" stroke-width=\"%.2f", canvas->line_width);
  }
  fputs("\"/>\n", canvas->stream);
}

static void svg_circle(patt_canvas_t *canvas, double x, double y, double radius)
{
  fprintf(canvas->stream, "<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\"", x, 0. - y, radius);
  put_paint(canvas);
}

static void svg_polygon(patt_canvas_t *canvas, const double (*corners)[2], int n)
{
  int i;

  fputs("<polygon points=\"", canvas->stream);
  for (i = 0; i < n; i++) fprintf(canvas->stream, "%s%.2f,%.2f", (i == 0) ? "" : " ", corners[i][0], 0. - corners[i][1]);
  fputc('"', canvas->stream);
  put_paint(canvas);
}

static void svg_text(patt_canvas_t *canvas, double x, double y, double size, patt_font_t font, const char *text)
{
  fprintf(canvas->stream, "<text x=\"%.2f\" y=\"%.2f\" font-size=\"%.2f\" font-family=\"Times New Roman, Times, serif\"%s%s fill=\"",
          x, 0. - y, size, (font != PATT_ROMAN) ? " font-weight=\"bold\"" : "",
          (font == PATT_BOLD_ITALIC) ? " font-style=\"italic\"" : "");
  put_color(canvas);
  fputs("\">", canvas->stream);
  put_text(canvas->stream, text);
  fputs("</text>\n", canvas->stream);
}

static void svg_clip(patt_canvas_t *canvas, double radius)
{
  if (radius > 0.)
    fprintf(canvas->stream, "<clipPath id=\"patt-screen\"><circle cx=\"0\" cy=\"0\" r=\"%.2f\"/></clipPath>\n"
            "<g clip-path=\"url(#patt-screen)\">\n", radius);
  else fputs("</g>\n", canvas->stream);
}

static void svg_end(patt_canvas_t *canvas)
{
  fputs("</svg>\n", canvas->stream);
}

const patt_format_t patt_svg_format = {
  "svg", svg_begin, svg_comment, svg_circle, svg_polygon, svg_text, svg_clip, svg_end
};
