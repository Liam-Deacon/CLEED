/*********************************************************************
 *                       PATT.C
 *
 *  Copyright 1993-2014 Georg Held
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *
 * Changes:
 *   GH/22.03.93 - Creation as PATTERN
 *   GH/01.06.94 - version 1.3
 *   LD/13.06.13 - version 1.4: several input files, colours, screen, electron gun, vectors
 *   LD/20.07.14 - divided into a model of the pattern, arguments and drawing
 *********************************************************************/

/*! \file
 *  Main program of patt.
 */

#include "patt.h"
#include "same_file.h"
#include <math.h>

/* Read an input file, NULL is the standard input. Returns NULL after a message if this is not possible. */
static pattern_t *read_file(const char *name)
{
  FILE *file = (name != NULL) ? fopen(name, "r") : stdin;
  pattern_t *pat;

  if (file == NULL)
  {
    fprintf(stderr, "*** error (patt): cannot open the input file '%s'\n", name);
    return(NULL);
  }
  pat = pattern_read(file, (name != NULL) ? name : "stdin");
  if (file != stdin) fclose(file);
  return(pat);
}

int main(int argc, char *argv[])
{
  patt_drawing_t drawing;
  pattern_t *patterns[PATT_MAX_FILES];
  int n_patterns = 0, error = 0, i;

  patt_parse_args(argc, argv, &drawing);
  for (i = 0; i < drawing.n_files; i++)
    if (drawing.output != NULL && same_file(drawing.output, drawing.files[i]))
    {
      fprintf(stderr, "*** error (patt): the output file '%s' is an input file\n", drawing.output);
      return(1);
    }

  if (drawing.n_files == 0) drawing.n_files = 1;      /* standard input */
  while (n_patterns < drawing.n_files && !error)
  {
    patterns[n_patterns] = read_file(drawing.files[n_patterns]);
    if (patterns[n_patterns] != NULL) n_patterns++;
    else error = 1;
  }

  if (!error)
  {
    for (i = 1; i < n_patterns; i++)
      if (fabs(patterns[i]->radius - patterns[0]->radius) > 1.e-6 * patterns[0]->radius)
        fprintf(stderr, "* warning (patt): the radius is %.4g in '%s', but %.4g in '%s'. The same distance has "
                "another length in the figure.\n", patterns[i]->radius, drawing.files[i],
                patterns[0]->radius, drawing.files[0]);
    error = patt_draw(&drawing, patterns, n_patterns);
  }
  for (i = 0; i < n_patterns; i++) pattern_free(patterns[i]);
  return(error);
}
