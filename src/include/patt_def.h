/* cppcheck-suppress-file unusedStructMember ; used in the source files, see docs/static-analysis.md */
/*********************************************************************
 *                       PATT_DEF.H
 *
 *  Copyright 1993-2014 Georg Held
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*!
 * \file
 * \brief Settings of a figure and the functions of an output format.
 *
 * Lengths in a figure are points (1/72 inch). The origin is the centre of the pattern, y points up.
 */

#ifndef PATT_DEF_H
#define PATT_DEF_H

#include <stdio.h>
#include "patt_colors.h"

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

#define PATT_MAX_FILES 6          /*!< largest number of input files */
#define PATT_MAX_RADIUS 200.      /*!< radius of the pattern */
#define PATT_PAGE_X 300.          /*!< centre of the pattern on the page, from the left */
#define PATT_PAGE_Y 400.          /*!< centre of the pattern on the page, from the bottom */
#define PATT_RADIUS_GS 10.        /*!< radius of the substrate spots for a pattern with radius 1 */
#define PATT_RADIUS_SS 5.         /*!< radius of the superstructure spots for a pattern with radius 1 */
#define PATT_LINE_WIDTH 2.        /*!< width of the lines around the spots */
#define PATT_DEFAULT_Y 1.e10      /*!< title and header: above the titles of the input files */
#define PATT_SCREEN_WIDTH 5.      /*!< width of the edge of the screen */

/*! \brief Font of a text. */
typedef enum {
  PATT_ROMAN = 0,       /*!< Times */
  PATT_BOLD,            /*!< Times, bold */
  PATT_BOLD_ITALIC      /*!< Times, bold and italic */
} patt_font_t;

/*! \brief A text in the figure. */
typedef struct patt_text_t
{
  const char *text;     /*!< the text, or NULL */
  double x;             /*!< position of the first character */
  double y;             /*!< position of the first character */
  double size;          /*!< size of the font */
} patt_text_t;

struct patt_canvas_t;

/*! \brief Functions of an output format. All of them write to the stream of the canvas. */
typedef struct patt_format_t
{
  const char *name;     /*!< name for the option -f */
  /*! begin a page, box: left, bottom, right, top */
  void (*begin)(struct patt_canvas_t *canvas, const char *title, const double box[4]);
  /*! remark which is not in the picture */
  void (*comment)(struct patt_canvas_t *canvas, const char *text);
  /*! circle at x, y */
  void (*circle)(struct patt_canvas_t *canvas, double x, double y, double radius);
  /*! polygon with n corners */
  void (*polygon)(struct patt_canvas_t *canvas, const double (*corners)[2], int n);
  /*! text in UTF-8 */
  void (*text)(struct patt_canvas_t *canvas, double x, double y, double size, patt_font_t font, const char *text);
  /*! draw only inside of a circle around the origin, until the next call with radius 0 */
  void (*clip)(struct patt_canvas_t *canvas, double radius);
  /*! end of the page */
  void (*end)(struct patt_canvas_t *canvas);
} patt_format_t;

/*! \brief A figure while it is drawn. */
typedef struct patt_canvas_t
{
  const patt_format_t *format;    /*!< functions */
  FILE *stream;                   /*!< output */
  patt_color_t color;             /*!< present colour */
  double line_width;              /*!< width of the lines, 0 for areas without a line */
  int fill;                       /*!< 1 if circles and polygons are filled */
  double box[4];                  /*!< extent of the drawing so far: left, bottom, right, top */
  double clip_radius;             /*!< 0 or radius of the clipping circle */
} patt_canvas_t;

/*! \brief Settings of a figure. */
typedef struct patt_drawing_t
{
  int n_files;                              /*!< number of input files, 0 for stdin */
  const char *files[PATT_MAX_FILES];        /*!< names of the input files */
  const char *output;                       /*!< name of the output file, NULL for stdout */
  const patt_format_t *format;              /*!< output format */

  patt_text_t title;                        /*!< title of the figure */
  patt_text_t header;                       /*!< small text at the top */
  patt_text_t footer;                       /*!< small text at the bottom */
  patt_text_t energy;                       /*!< energy */
  char energy_text[64];                     /*!< energy with its unit, if the text is a number */

  int clip;                                 /*!< draw nothing outside of the screen */
  int screen;                               /*!< draw the screen */
  int gun;                                  /*!< draw the electron gun */
  double gun_angle;                         /*!< direction of its holder in degrees, from the x axis */
  double gun_radius;                        /*!< its radius */

  patt_scheme_t scheme;                     /*!< colours */
  int symbols;                              /*!< different symbols for the domains */
  int overlap;                              /*!< superstructure spots over the substrate spots */
  int fill_gs;                              /*!< fill the substrate spots */
  int fill_ss;                              /*!< fill the superstructure spots */
  int fill_screen;                          /*!< fill the screen */
  double radius_gs;                         /*!< radius of the substrate spots, 0 for the default */
  double radius_ss;                         /*!< radius of the superstructure spots, 0 for the default */

  int index_gs[PATT_MAX_FILES];             /*!< write the indices of the substrate spots of a file */
  int index_ss[PATT_MAX_FILES];             /*!< write the indices of the superstructure spots of a file */

  int vectors;                              /*!< draw the reciprocal lattice vectors */
  int n_lists;                              /*!< number of lists for them */
  const char *lists[PATT_MAX_FILES + 1];    /*!< list of files, and a list of domains for each file */
} patt_drawing_t;

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
} /* extern "C" */
#endif

#endif /* PATT_DEF_H */
