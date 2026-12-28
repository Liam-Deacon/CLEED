/* cppcheck-suppress-file unusedStructMember ; used in the source files, see docs/static-analysis.md */
/*********************************************************************
 *                           PATTERN.H
 *
 *  Copyright 1993-2014 Georg Held
 *  Copyright 2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*!
 * \file
 * \brief Model of a LEED pattern: input file, lattices, domains and spots.
 *
 * Nothing is drawn here. All positions have the unit of the radius in the input file: the longest
 * reciprocal lattice vector of the substrate. The x and y axes are those of the lattice vectors in
 * the input file, y points up.
 */

#ifndef PATTERN_H
#define PATTERN_H

#include <stdio.h>
#include "spots.h"

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

/*! Limit for the number of spots of one input file. More would be a black area. */
#define PATTERN_MAX_SPOTS 200000

/*! \brief One domain of the superstructure. */
typedef struct pattern_domain_t
{
  double M[2][2];       /*!< superstructure matrix: b1 = M[0][0] a1 + M[0][1] a2 */
  int commensurate;     /*!< 1 if all elements were whole numbers within 0.01, they are rounded then */
  int M_int[2][2];      /*!< the same matrix as M, if it is commensurate */
} pattern_domain_t;

/*! \brief Contents of an input file. */
typedef struct pattern_t
{
  char **titles;                /*!< lines with "c" */
  size_t n_titles;              /*!< number of titles */
  double a1[2];                 /*!< first lattice vector of the substrate */
  double a2[2];                 /*!< second lattice vector of the substrate */
  double radius;                /*!< radius of the pattern in units of the longest reciprocal vector */
  pattern_domain_t *domains;    /*!< domains of the superstructure */
  size_t n_domains;             /*!< number of domains, 0 for the clean surface */
} pattern_t;

/*!
 * \brief Read an input file.
 *
 * Wrong input gives a message on stderr with the name of the file and the line.
 *
 * \param file open file
 * \param[in] name name of the file for messages
 * \return new pattern for pattern_free(), or NULL if the input is wrong
 */
pattern_t *pattern_read(FILE *file, const char *name);

/*!
 * \brief Free a pattern.
 * \param pat pattern or NULL
 */
void pattern_free(pattern_t *pat);

/*!
 * \brief Reciprocal lattice vectors of the substrate.
 * \param[in] pat pattern
 * \param[out] g vectors a1* = g[0] and a2* = g[1]
 */
void pattern_substrate_vectors(const pattern_t *pat, double g[2][2]);

/*!
 * \brief Reciprocal lattice vectors of a domain.
 * \param[in] pat pattern
 * \param domain number of the domain, from 0
 * \param[out] g vectors b1* = g[0] and b2* = g[1]
 */
void pattern_domain_vectors(const pattern_t *pat, size_t domain, double g[2][2]);

/*!
 * \brief Add all spots of the substrate in the circle to a list.
 * \param[in] pat pattern
 * \param[in,out] spots list
 * \return 0, or 1 if there is not enough memory
 */
int pattern_substrate_spots(const pattern_t *pat, spots_t *spots);

/*!
 * \brief Add all spots of a domain in the circle to a list.
 *
 * Spots at the position of a substrate spot have no label. If the domain is incommensurate, the spots
 * of the superstructure are followed by those of multiple scattering: the sums of one substrate spot in the
 * circle, apart from 0,0, and any reciprocal lattice vector of the superstructure, if the sum is in the circle.
 *
 * \param[in] pat pattern
 * \param domain number of the domain, from 0
 * \param[in,out] spots list
 * \return 0, or 1 if there is not enough memory
 */
int pattern_domain_spots(const pattern_t *pat, size_t domain, spots_t *spots);

/*!
 * \brief Does a domain have a superstructure spot at the place of this spot?
 *
 * The places may differ by 0.1 % of the radius, because vectors have few digits. Spots of multiple scattering
 * of the domain do not count.
 *
 * \param[in] pat pattern
 * \param domain number of the domain, from 0
 * \param[in] spot spot of this pattern
 * \return 1 or 0
 */
int pattern_domain_has(const pattern_t *pat, size_t domain, const spot_t *spot);

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
} /* extern "C" */
#endif

#endif /* PATTERN_H */
