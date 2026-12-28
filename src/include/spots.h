/* cppcheck-suppress-file unusedStructMember ; used in the source files, see docs/static-analysis.md */
/*********************************************************************
 *                       SPOTS.H
 *
 *  Copyright 2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*!
 * \file
 * \brief List of the spots of a LEED pattern.
 */

#ifndef SPOTS_H
#define SPOTS_H

#include <stddef.h>

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

#define SPOT_LABEL_SIZE 64    /*!< longest label with its end */

/*! \brief Origin of a spot. */
typedef enum {
  SPOT_GS = 0,    /*!< spot of the substrate */
  SPOT_SS,        /*!< spot of a superstructure */
  SPOT_MULTIPLE   /*!< multiple scattering at substrate and incommensurate superstructure */
} spot_type_t;

/*! \brief One spot of a LEED pattern. */
typedef struct spot_t
{
  double x;                       /*!< position, unit: longest reciprocal vector of the substrate */
  double y;                       /*!< position, unit: longest reciprocal vector of the substrate */
  double h;                       /*!< first index with respect to the substrate */
  double k;                       /*!< second index with respect to the substrate */
  spot_type_t type;               /*!< origin of the spot */
  char label[SPOT_LABEL_SIZE];    /*!< indices as text, empty if the spot has no label */
} spot_t;

/*! \brief List of spots. */
typedef struct spots_t
{
  spot_t *list;       /*!< the spots */
  size_t n_spots;     /*!< number of spots */
  size_t allocated;   /*!< number of spots for which there is memory */
} spots_t;

/*!
 * \brief Make an empty list.
 * \param[out] spots list
 */
void spots_init(spots_t *spots);

/*!
 * \brief Add a copy of a spot to the end of the list.
 * \param[in,out] spots list
 * \param[in] spot new spot
 * \return 0, or 1 if there is not enough memory
 */
int spots_append(spots_t *spots, const spot_t *spot);

/*!
 * \brief Free the memory of the list. The list is empty afterwards.
 * \param[in,out] spots list
 */
void spots_free(spots_t *spots);

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
} /* extern "C" */
#endif

#endif /* SPOTS_H */
