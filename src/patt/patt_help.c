/*********************************************************************
 *                       PATT_HELP.C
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
 *  Help text and version of patt.
 */

#include "patt.h"

void patt_usage(FILE *stream)
{
  fputs(
    "syntax: patt -i <input> [<input> ...] -o <output> [OPTIONS]\n"
    "\n"
    "Draw the LEED pattern of a surface with one or several superstructure domains.\n"
    "\n"
    "Files:\n"
    "  -i --input <files>         one to six input files (default: standard input)\n"
    "  -o --output <file>         output file (default: standard output)\n"
    "  -f --format <ps|eps|svg>   format of the output (default: svg for a file *.svg,\n"
    "                             otherwise ps)\n"
    "Texts, x and y are points (1/72 inch) from the centre of the pattern:\n"
    "  -t --title <text> [x y [size]]    title\n"
    "  -fn --footer <text> [x y [size]]  text at the bottom\n"
    "  --header <text> [x y [size]]      small text at the top\n"
    "  -e --energy <text> [x y [size]]   energy, a number has the unit eV\n"
    "Indices:\n"
    "  -ni --no-index             no indices\n"
    "  -gi --index-gs             only the indices of the substrate spots\n"
    "  -si --index-ss             only the indices of the superstructure spots\n"
    "  --index <files> [<files>]  substrate and superstructure spots of these input files\n"
    "Spots:\n"
    "  -rg --radius-gs <number>   radius of the substrate spots\n"
    "  -rs --radius-ss <number>   radius of the superstructure spots\n"
    "  -ns --no-symbols           the same symbol for all domains\n"
    "  --rgb                      colours (default)\n"
    "  --greyscale --grayscale    shades of grey\n"
    "  --black                    everything black\n"
    "  --no-fill                  fill nothing\n"
    "  --gs-fill --ss-fill --screen-fill\n"
    "                             after --no-fill: fill the substrate spots, the\n"
    "                             superstructure spots, the screen\n"
    "  --overlap                  superstructure spots over the substrate spots\n"
    "Other parts:\n"
    "  -c --clip                  cut off spots and indices at the edge of the screen\n"
    "  -s --screen                draw the screen\n"
    "  -g --gun [angle [radius]]  draw the electron gun, angle of its holder in degrees\n"
    "  --vectors [<files> [<domains> ...]]\n"
    "                             reciprocal lattice vectors: list of files for the\n"
    "                             substrate, then a list of domains for each file\n"
    "  -h --help                  print this help\n"
    "  -V --version               print the version\n"
    "\n"
    "Lists of files and domains begin with 0, for example 0,2 or 1-3 or 1* (all from 1).\n"
    "\n"
    "Input file:\n"
    "  # comment\n"
    "  c 2 domains of (3 2 / -2 1)   title, more than one line is possible\n"
    "  1.0  1.732                    lattice vector a1: x y\n"
    "  1.0 -1.732                    lattice vector a2: x y\n"
    "  1.5                           radius in units of the longest reciprocal vector,\n"
    "                                spots up to 0.1 % outside are also drawn\n"
    "  2                             number of domains\n"
    "   3 2                          superstructure matrix of the first domain\n"
    "  -2 1\n"
    "  Sy                            next domain: a matrix, or a change of the one before:\n"
    "                                R<angle> rotation in degrees, Sx or Sy mirror axis\n",
    stream);
}

void patt_info(void)
{
  printf("%s\n\nDraw LEED patterns\n\nCopyright (C) 1993-2014 Georg Held\nCopyright (C) 2013-2014 Liam Deacon\n",
         PATT_CREATOR);
}
