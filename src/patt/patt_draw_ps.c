/*********************************************************************
 *                       PATT_DRAW_PS.C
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
 *  PostScript output: one page, which can also be included in other documents (EPS).
 */

#include "patt.h"
#include <math.h>
#include <string.h>

/* Characters of the font Symbol */
static const struct { unsigned long character; int code; } symbols[] = {
  { 0x221A, 0326 },   /* square root */
  { 0x221D, 0265 },   /* proportional */
  { 0x2260, 0271 },   /* not equal */
  { 0x2248, 0273 },   /* approximately equal */
  { 0x0393, 'G' }, { 0x0394, 'D' }, { 0x0398, 'Q' }, { 0x039B, 'L' }, { 0x03A0, 'P' }, { 0x03A3, 'S' },
  { 0x03A6, 'F' }, { 0x03A8, 'Y' }, { 0x03A9, 'W' }, { 0x03B1, 'a' }, { 0x03B2, 'b' }, { 0x03B3, 'g' },
  { 0x03B4, 'd' }, { 0x03B5, 'e' }, { 0x03B6, 'z' }, { 0x03B7, 'h' }, { 0x03B8, 'q' }, { 0x03BA, 'k' },
  { 0x03BB, 'l' }, { 0x03BC, 'm' }, { 0x03BD, 'n' }, { 0x03BE, 'x' }, { 0x03C0, 'p' }, { 0x03C1, 'r' },
  { 0x03C3, 's' }, { 0x03C4, 't' }, { 0x03C6, 'f' }, { 0x03C7, 'c' }, { 0x03C8, 'y' }, { 0x03C9, 'w' },
  { 0x03D1, 'J' }, { 0x03D5, 'j' }
};

#define N_SYMBOLS (sizeof(symbols) / sizeof(symbols[0]))
#define RUN_LENGTH 60   /* longest text in one line of the file, at most four bytes for a character */

static const char *const font_names[] = { "PattRoman", "PattBold", "PattBoldItalic" };

/* One line of a comment, in ASCII */
static void put_comment(FILE *stream, const char *text)
{
  int n;

  for (n = 0; *text != '\0' && n < 200; n++)
  {
    const unsigned long c = patt_next_character(&text);
    fputc((c < 0x7F) ? (int)c : '?', stream);
  }
  fputc('\n', stream);
}

static void ps_begin(patt_canvas_t *canvas, const char *title, const double box[4])
{
  FILE *stream = canvas->stream;

  fputs("%!PS-Adobe-3.0 EPSF-3.0\n%%Title: ", stream);
  put_comment(stream, (strcmp(title, "(atend)") == 0) ? "atend" : title);      /* it has a meaning there */
  fprintf(stream, "%%%%Creator: %s\n", PATT_CREATOR);
  fprintf(stream, "%%%%BoundingBox: %.0f %.0f %.0f %.0f\n",
          floor(PATT_PAGE_X + box[0]), floor(PATT_PAGE_Y + box[1]),
          ceil(PATT_PAGE_X + box[2]), ceil(PATT_PAGE_Y + box[3]));
  fputs("%%LanguageLevel: 2\n"
        "%%Pages: 1\n"
        "%%DocumentNeededResources: font Times-Roman Times-Bold Times-BoldItalic Symbol\n"
        "%%EndComments\n"
        "%%BeginProlog\n"
        "/PattDict 20 dict def\n"
        "PattDict begin\n"
        "/N /newpath load def\n"
        "/M /moveto load def\n"
        "/L /lineto load def\n"
        "/Z /closepath load def\n"
        "/C { newpath 0 360 arc closepath } bind def   % x y radius C: circle\n"
        "/F /fill load def\n"
        "/S /stroke load def\n"
        "/B { gsave fill grestore stroke } bind def    % area and line\n"
        "/K /setrgbcolor load def\n"
        "/W /setlinewidth load def\n"
        "/T { findfont exch scalefont setfont show } bind def   % (text) size /Font T\n"
        "/PattEncoding ISOLatin1Encoding 256 array copy def\n"
        "PattEncoding 45 /hyphen put\n"
        "/Latin { findfont dup length dict begin       % /NewFont /Font Latin\n"
        "  { 1 index /FID ne { def } { pop pop } ifelse } forall\n"
        "  /Encoding PattEncoding def currentdict end definefont pop } bind def\n"
        "end\n"
        "%%EndProlog\n"
        "%%BeginSetup\n"
        "PattDict begin\n"
        "/PattRoman /Times-Roman Latin\n"
        "/PattBold /Times-Bold Latin\n"
        "/PattBoldItalic /Times-BoldItalic Latin\n"
        "end\n"
        "%%EndSetup\n"
        "%%Page: 1 1\n"
        "gsave PattDict begin\n", stream);
  fprintf(stream, "%.1f %.1f translate   %% the origin is the centre of the pattern\n", PATT_PAGE_X, PATT_PAGE_Y);
}

static void ps_comment(patt_canvas_t *canvas, const char *text)
{
  fputs("% ", canvas->stream);
  put_comment(canvas->stream, text);
}

/* colour and line of the next area, text or line */
static void put_state(patt_canvas_t *canvas)
{
  fprintf(canvas->stream, "%.3g %.3g %.3g K ", canvas->color.red, canvas->color.green, canvas->color.blue);
  if (canvas->line_width > 0.) fprintf(canvas->stream, "%.2f W ", canvas->line_width);
}

static void put_paint(const patt_canvas_t *canvas)
{
  fputs(!canvas->fill ? " S\n" : (canvas->line_width > 0.) ? " B\n" : " F\n", canvas->stream);
}

static void ps_circle(patt_canvas_t *canvas, double x, double y, double radius)
{
  put_state(canvas);
  fprintf(canvas->stream, "%.2f %.2f %.2f C", x, y, radius);
  put_paint(canvas);
}

static void ps_polygon(patt_canvas_t *canvas, const double (*corners)[2], int n)
{
  int i;

  put_state(canvas);
  for (i = 0; i < n; i++)
    fprintf(canvas->stream, "%s%.2f %.2f %s ", (i == 0) ? "N " : "", corners[i][0], corners[i][1], (i == 0) ? "M" : "L");
  fputc('Z', canvas->stream);
  put_paint(canvas);
}

static void ps_text(patt_canvas_t *canvas, double x, double y, double size, patt_font_t font, const char *text)
{
  FILE *stream = canvas->stream;
  const char *present = NULL;       /* font of the open string */
  unsigned long c;
  int length = 0;

  put_state(canvas);
  fprintf(stream, "%.2f %.2f M ", x, y);
  while ((c = patt_next_character(&text)) != 0)
  {
    const char *name = font_names[font];

    if (c > 0xFF)
    {
      size_t i = 0;

      while (i < N_SYMBOLS && symbols[i].character != c) i++;
      if (i < N_SYMBOLS)
      {
        name = "Symbol";
        c = (unsigned long)symbols[i].code;
      }
      else
      {
        fprintf(stderr, "* warning (patt): no character U+%04lX in the fonts of PostScript, '?' instead\n", c);
        c = '?';
      }
    }
    if (present != name || length == RUN_LENGTH)
    {
      if (present != NULL) fprintf(stream, ") %.2f /%s T\n", size, present);
      fputc('(', stream);
      present = name;
      length = 0;
    }
    if (c >= 0x7F) fprintf(stream, "\\%03lo", c);
    else
    {
      if (c == '(' || c == ')' || c == '\\') fputc('\\', stream);
      fputc((int)c, stream);
    }
    length++;
  }
  if (present != NULL) fprintf(stream, ") %.2f /%s T\n", size, present);
}

static void ps_clip(patt_canvas_t *canvas, double radius)
{
  if (radius > 0.) fprintf(canvas->stream, "gsave 0 0 %.2f C clip\n", radius);
  else fputs("grestore\n", canvas->stream);
}

static void ps_end(patt_canvas_t *canvas)
{
  fputs("end grestore\nshowpage\n%%Trailer\n%%EOF\n", canvas->stream);
}

const patt_format_t patt_ps_format = {
  "ps", ps_begin, ps_comment, ps_circle, ps_polygon, ps_text, ps_clip, ps_end
};
