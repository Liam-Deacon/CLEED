/*********************************************************************
 *                       SPOTS.C
 *
 *  Copyright 2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*! \file
 *  List of the spots of a LEED pattern.
 */

#include "spots.h"
#include <stdlib.h>

void spots_init(spots_t *spots)
{
  spots->list = NULL;
  spots->n_spots = 0;
  spots->allocated = 0;
}

int spots_append(spots_t *spots, const spot_t *spot)
{
  if (spots->n_spots == spots->allocated)
  {
    const size_t size = (spots->allocated > 0) ? 2 * spots->allocated : 64;
    spot_t *list = (spot_t *) realloc(spots->list, size * sizeof(spot_t));

    if (list == NULL) return(1);
    spots->list = list;
    spots->allocated = size;
  }
  spots->list[spots->n_spots++] = *spot;
  return(0);
}

void spots_free(spots_t *spots)
{
  free(spots->list);
  spots_init(spots);
}
