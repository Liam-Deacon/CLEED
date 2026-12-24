/*********************************************************************
 *                       PATT_DECODE_VECTORS.C
 *
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*! \file
 *  Lists of files and domains in the arguments of patt.
 */

#include "patt_func.h"
#include <ctype.h>
#include <stdlib.h>

/* Read a number from 0 to n - 1. Returns 0, or 1 if there is none. */
static int read_index(const char **text, size_t n, size_t *value)
{
  char *end;

  if (!isdigit((unsigned char)**text)) return(1);
  *value = (size_t) strtoul(*text, &end, 10);
  *text = end;
  return(*value >= n);
}

int patt_decode_list(const char *text, size_t n, int *flags)
{
  size_t i, first, last;

  for (i = 0; i < n; i++) flags[i] = 0;

  for (;;)
  {
    if (read_index(&text, n, &first)) return(1);
    last = first;
    if (*text == '*')
    {
      last = n - 1;
      text++;
    }
    else if (*text == '-')
    {
      text++;
      if (read_index(&text, n, &last) || last < first) return(1);
    }
    for (i = first; i <= last; i++) flags[i] = 1;

    if (*text == '\0') return(0);
    if (*text++ != ',') return(1);
  }
}
