/*********************************************************************
 *                       PATT_COLORS.H
 *
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*!
 * \file
 * \brief Colours of the spots in the figures of patt.
 */

#ifndef PATT_COLORS_H
#define PATT_COLORS_H

#include "spots.h"

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

/*! \brief Colour with fractions of red, green and blue from 0 to 1. */
typedef struct patt_color_t
{
  double red;           /*!< fraction of red */
  double green;         /*!< fraction of green */
  double blue;          /*!< fraction of blue */
} patt_color_t;

/*! \brief Selection of colours. */
typedef enum {
  PATT_COLOR_SCHEME = 0,      /*!< colours */
  PATT_GRAYSCALE_SCHEME,      /*!< shades of grey */
  PATT_MONOCHROME_SCHEME      /*!< everything black */
} patt_scheme_t;

extern const patt_color_t PATT_BLACK;         /*!< text and electron gun */
extern const patt_color_t PATT_SCREEN_EDGE;   /*!< edge of the screen */
extern const patt_color_t PATT_SCREEN_FILL;   /*!< area of the screen */

/*!
 * \brief Colour of a group of spots.
 *
 * With one input file each domain has its own colour. With several files each file has its own.
 *
 * \param scheme selection of colours
 * \param type spots of the substrate or of the superstructure
 * \param i_file number of the file, from 0
 * \param n_files number of files
 * \param i_domain number of the domain, from 0
 * \return colour
 */
patt_color_t patt_spot_color(patt_scheme_t scheme, spot_type_t type, int i_file, int n_files, size_t i_domain);

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
} /* extern "C"  */
#endif

#endif /* PATT_COLORS_H */
