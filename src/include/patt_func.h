/*********************************************************************
 *                       PATT_FUNC.H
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
 * \brief Functions of the program patt.
 */

#ifndef PATT_FUNC_H
#define PATT_FUNC_H

#include <stdio.h>
#include "patt_def.h"
#include "pattern.h"

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

/*!
 * \brief Print the help text.
 * \param stream output
 */
void patt_usage(FILE *stream);

/*! \brief Print the version. */
void patt_info(void);

/*!
 * \brief Read the arguments of the program.
 *
 * Stops the program after --help and --version, and with a message if an argument is wrong.
 *
 * \param argc number of arguments
 * \param argv arguments
 * \param[out] drawing settings of the figure
 */
void patt_parse_args(int argc, char *argv[], patt_drawing_t *drawing);

/*!
 * \brief Read a list like "0,2", "1-3" or "1*" (from 1 to the last).
 * \param[in] text list
 * \param n number of possible values, from 0 to n - 1
 * \param[out] flags 1 for the numbers in the list, otherwise 0
 * \return 0, or 1 if the list is wrong or has a number which is too large
 */
int patt_decode_list(const char *text, size_t n, int *flags);

/*!
 * \brief Replace names like ${SQRT} by characters.
 * \param[in] text text
 * \return new text in UTF-8 for free(), or NULL if there is not enough memory
 */
char *patt_substitute(const char *text);

/*!
 * \brief Next character of a text in UTF-8. Bytes which are no UTF-8 are read as Latin-1.
 * \param[in,out] text position in the text, moved behind the character
 * \return Unicode number, 0 at the end
 */
unsigned long patt_next_character(const char **text);

/*!
 * \brief Draw a figure with one or several patterns.
 *
 * The output file is only opened if the settings are correct.
 *
 * \param[in] drawing settings
 * \param[in] patterns one pattern for each input file
 * \param n_patterns number of patterns
 * \return 0, or 1 after a message on stderr
 */
int patt_draw(const patt_drawing_t *drawing, pattern_t *const *patterns, int n_patterns);

extern const patt_format_t patt_ps_format;    /*!< PostScript with one page, also for EPS */
extern const patt_format_t patt_svg_format;   /*!< Scalable Vector Graphics */

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
} /* extern "C" */
#endif

#endif /* PATT_FUNC_H */
