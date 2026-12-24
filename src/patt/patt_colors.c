/*********************************************************************
 *                       PATT_COLORS.C
 *
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*! \file
 *  Colours of the spots in the figures of patt.
 */

#include "patt_colors.h"

#define N_FILE_COLORS 6
#define N_DOMAIN_COLORS 12

const patt_color_t PATT_BLACK = {0., 0., 0.};
const patt_color_t PATT_SCREEN_EDGE = {0.55, 1., 0.55};
const patt_color_t PATT_SCREEN_FILL = {0.85, 1., 0.85};

/* substrate and superstructure of each file */
static const patt_color_t file_colors[N_FILE_COLORS][2] = {
  { {0., 0., 0.},      {0.25, 0.25, 0.25} },    /* black, dark grey */
  { {0.7, 0.1, 0.},    {1., 0., 0.} },          /* dark red, red */
  { {0., 0., 1.},      {0., 1., 1.} },          /* blue, light blue */
  { {0., 0.5, 0.},     {0., 1., 0.} },          /* dark green, green */
  { {1., 0.33, 0.},    {1., 0.7, 0.} },         /* dark orange, orange */
  { {0.83, 0.83, 0.17}, {1., 1., 0.} }          /* gold, yellow */
};

/* domains of a single file */
static const patt_color_t domain_colors[N_DOMAIN_COLORS] = {
  {1., 0., 0.},        /* red */
  {0., 0., 1.},        /* blue */
  {0., 1., 0.},        /* green */
  {1., 0., 1.},        /* magenta */
  {0.08, 0.92, 0.92},  /* cyan */
  {0., 0.5, 0.},       /* dark green */
  {1., 0.7, 0.},       /* orange */
  {0.7, 0.3, 0.},      /* brown */
  {0.7, 0.3, 1.},      /* purple */
  {0.5, 0.5, 0.5},     /* grey */
  {0.7, 0.1, 0.},      /* dark red */
  {0., 0.67, 0.67}     /* dark cyan */
};

patt_color_t patt_spot_color(patt_scheme_t scheme, spot_type_t type, int i_file, int n_files, size_t i_domain)
{
  const int is_domain = (n_files == 1 && type != SPOT_GS);

  switch (scheme)
  {
    case PATT_COLOR_SCHEME:
      if (is_domain) return(domain_colors[i_domain % N_DOMAIN_COLORS]);
      return(file_colors[i_file % N_FILE_COLORS][type != SPOT_GS]);

    case PATT_GRAYSCALE_SCHEME:
    {
      const double level = 0.13 * (double)(is_domain ? (i_domain + 1) % 6 : (size_t)i_file % 6);
      const patt_color_t grey = {level, level, level};
      return(grey);
    }

    default:
      return(PATT_BLACK);
  }
}
