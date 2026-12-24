/*********************************************************************
 *                       PATT_ARGS.C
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
 *  Arguments of patt.
 */

#include "patt.h"
#include "read_number.h"
#include <ctype.h>

/* the arguments, i is the number of the present one */
typedef struct arguments_t
{
  int argc;
  char **argv;
  int i;
} arguments_t;

/* Is the present argument one of the two names of an option? */
static int is_option(const arguments_t *args, const char *name, const char *other)
{
  const char *argument = args->argv[args->i];
  return( strcmp(argument, name) == 0 || (other != NULL && strcmp(argument, other) == 0) );
}

/* The same text without difference between capital and small letters? */
static int same_letters(const char *a, const char *b)
{
  while (*a != '\0' && tolower((unsigned char)*a) == tolower((unsigned char)*b)) a++, b++;
  return(*a == '\0' && *b == '\0');
}

/* The next argument, which must exist, for example a file or a text */
static const char *next_value(arguments_t *args)
{
  if (args->i + 1 >= args->argc)
  {
    fprintf(stderr, "*** error (patt): option %s needs a value\n", args->argv[args->i]);
    exit(1);
  }
  return(args->argv[++args->i]);
}

/* The next argument, which must be the name of a file and no option */
static const char *next_file(arguments_t *args)
{
  const char *option = args->argv[args->i], *name = next_value(args);

  if (name[0] == '-' || name[0] == '\0')
  {
    fprintf(stderr, "*** error (patt): option %s needs the name of a file, not '%s'\n", option, name);
    exit(1);
  }
  return(name);
}

/* The next argument, if there is one and it is no option */
static const char *optional_value(arguments_t *args)
{
  if (args->i + 1 >= args->argc || args->argv[args->i + 1][0] == '-') return(NULL);
  return(args->argv[++args->i]);
}

/* Read the numbers which follow, at most n. They may be negative. Returns how many. */
static int optional_numbers(arguments_t *args, double *values, int n)
{
  int i;
  real value;

  for (i = 0; i < n && args->i + 1 < args->argc; i++)
  {
    if (read_number(args->argv[args->i + 1], "", &value) == NULL) break;
    values[i] = value;
    args->i++;
  }
  return(i);
}

static double next_radius(arguments_t *args)
{
  const char *option = args->argv[args->i];
  double value = 0.;

  if (optional_numbers(args, &value, 1) == 0 || !(value > 0.))
  {
    fprintf(stderr, "*** error (patt): option %s needs a number larger than zero\n", option);
    exit(1);
  }
  return(value);
}

/* text [x y [size]] */
static void next_text(arguments_t *args, patt_text_t *text)
{
  const char *option = args->argv[args->i];
  double values[3];
  int n;

  text->text = next_value(args);
  n = optional_numbers(args, values, 3);
  if (n == 1 || (n == 3 && !(values[2] > 0.)))
  {
    fprintf(stderr, "*** error (patt): option %s needs a text and its position x y, or x y and the size\n", option);
    exit(1);
  }
  if (n >= 2)
  {
    text->x = values[0];
    text->y = values[1];
  }
  if (n == 3) text->size = values[2];
}

/* Output format. Without a name it depends on the end of the file name. */
static const patt_format_t *find_format(const char *name, const char *file)
{
  /* formats which Ghostscript or other programs can make from PostScript */
  static const char *const others[] = { "pdf", "png", "jpg", "jpeg", "tif", "tiff", "gif", "bmp", "webp", "emf", "wmf" };
  const size_t n_others = sizeof(others) / sizeof(others[0]);
  const char *end = (file != NULL) ? strrchr(file, '.') : NULL;
  const char *format = (name != NULL) ? name : (end != NULL) ? end + 1 : "ps";
  size_t i = 0;

  if (same_letters(format, "ps") || same_letters(format, "eps")) return(&patt_ps_format);
  if (same_letters(format, "svg")) return(&patt_svg_format);
  while (i < n_others && !same_letters(format, others[i])) i++;
  if (name == NULL && i == n_others) return(&patt_ps_format);     /* another name, for example "pattern.1" */

  fprintf(stderr, "*** error (patt): no output format '%s', only ps, eps and svg%s\n", format,
          (i < n_others) ? ". Ghostscript converts PostScript" : "");
  exit(1);
}

static void set_defaults(patt_drawing_t *drawing)
{
  /* title and header without a position are moved up in patt_draw.c if there are many titles in the input files */
  static const patt_text_t title = { NULL, -PATT_MAX_RADIUS, PATT_DEFAULT_Y, 26. };
  static const patt_text_t header = { NULL, -PATT_MAX_RADIUS, PATT_DEFAULT_Y, 10. };
  static const patt_text_t footer = { PATT_CREATOR, -PATT_MAX_RADIUS, -PATT_MAX_RADIUS - 50., 10. };
  static const patt_text_t energy = { NULL, 141.4, -169.7, 20. };
  int i;

  memset(drawing, 0, sizeof(patt_drawing_t));
  drawing->title = title;
  drawing->header = header;
  drawing->footer = footer;
  drawing->energy = energy;
  drawing->gun_angle = 297.;
  drawing->gun_radius = 30.;
  drawing->scheme = PATT_COLOR_SCHEME;
  drawing->symbols = 1;
  drawing->fill_gs = drawing->fill_ss = drawing->fill_screen = 1;
  for (i = 0; i < PATT_MAX_FILES; i++) drawing->index_gs[i] = drawing->index_ss[i] = 1;
}

/* Write the indices for all files or for none. The last option is valid, lists of --index before are forgotten. */
static void set_index(patt_drawing_t *drawing, const char *index_lists[2], int gs, int ss)
{
  int i;

  index_lists[0] = index_lists[1] = NULL;
  for (i = 0; i < PATT_MAX_FILES; i++)
  {
    drawing->index_gs[i] = gs;
    drawing->index_ss[i] = ss;
  }
}

/* Lists of --index: files for the substrate spots, then for the superstructure spots */
static void read_index_lists(const patt_drawing_t *drawing, const char *const lists[2], int *index_gs, int *index_ss)
{
  const size_t n = (drawing->n_files > 0) ? (size_t)drawing->n_files : 1;
  int i;

  for (i = 0; i < 2; i++)
    if (lists[i] != NULL && patt_decode_list(lists[i], n, (i == 0) ? index_gs : index_ss))
    {
      fprintf(stderr, "*** error (patt): wrong list of files '%s' for --index, the last file has number %lu\n",
              lists[i], (unsigned long)n - 1);
      exit(1);
    }
}

/* Read one option with its values. Returns 0, or 1 if there is no such option. */
static int read_option(arguments_t *args, patt_drawing_t *drawing, const char **format, const char *index_lists[2])
{
  const char *value;

  if (is_option(args, "-i", "--input"))
  {
    for (value = next_file(args); value != NULL; value = optional_value(args))
    {
      if (drawing->n_files == PATT_MAX_FILES)
      {
        fprintf(stderr, "*** error (patt): too many input files, at most %d\n", PATT_MAX_FILES);
        exit(1);
      }
      drawing->files[drawing->n_files++] = value;
    }
  }
  else if (is_option(args, "-o", "--output")) drawing->output = next_file(args);
  else if (is_option(args, "-f", "--format")) *format = next_value(args);

  else if (is_option(args, "-t", "--title")) next_text(args, &drawing->title);
  else if (is_option(args, "-fn", "--footer")) next_text(args, &drawing->footer);
  else if (is_option(args, "--header", NULL)) next_text(args, &drawing->header);
  else if (is_option(args, "-e", "--energy"))
  {
    real energy;

    next_text(args, &drawing->energy);
    if (read_number(drawing->energy.text, "", &energy) != NULL && strlen(drawing->energy.text) < 60)
    {
      snprintf(drawing->energy_text, sizeof(drawing->energy_text), "%s eV", drawing->energy.text);
      drawing->energy.text = drawing->energy_text;
    }
  }

  else if (is_option(args, "-c", "--clip")) drawing->clip = 1;
  else if (is_option(args, "-s", "--screen")) drawing->screen = 1;
  else if (is_option(args, "-g", "--gun"))
  {
    drawing->gun = 1;
    if (optional_numbers(args, &drawing->gun_angle, 1) == 1 &&
        optional_numbers(args, &drawing->gun_radius, 1) == 1 && !(drawing->gun_radius > 0.))
    {
      fprintf(stderr, "*** error (patt): the radius of the electron gun must be larger than zero\n");
      exit(1);
    }
  }
  else if (is_option(args, "--vectors", NULL))
  {
    drawing->vectors = 1;
    drawing->n_lists = 0;
    while ((value = optional_value(args)) != NULL)
    {
      if (drawing->n_lists == PATT_MAX_FILES + 1)
      {
        fprintf(stderr, "*** error (patt): too many lists for --vectors\n");
        exit(1);
      }
      drawing->lists[drawing->n_lists++] = value;
    }
    if (drawing->n_lists == 0) drawing->lists[drawing->n_lists++] = "0";
  }

  else if (is_option(args, "-ni", "--no-index")) set_index(drawing, index_lists, 0, 0);
  else if (is_option(args, "-gi", "--index-gs")) set_index(drawing, index_lists, 1, 0);
  else if (is_option(args, "-si", "--index-ss")) set_index(drawing, index_lists, 0, 1);
  else if (is_option(args, "--index", NULL))
  {
    set_index(drawing, index_lists, 0, 0);
    index_lists[0] = next_value(args);
    index_lists[1] = optional_value(args);
  }

  else if (is_option(args, "-rg", "--radius-gs")) drawing->radius_gs = next_radius(args);
  else if (is_option(args, "-rs", "--radius-ss")) drawing->radius_ss = next_radius(args);
  else if (is_option(args, "-ns", "--no-symbols")) drawing->symbols = 0;
  else if (is_option(args, "--rgb", NULL)) drawing->scheme = PATT_COLOR_SCHEME;
  else if (is_option(args, "--greyscale", "--grayscale")) drawing->scheme = PATT_GRAYSCALE_SCHEME;
  else if (is_option(args, "--black", NULL)) drawing->scheme = PATT_MONOCHROME_SCHEME;
  else if (is_option(args, "--no-fill", NULL)) drawing->fill_gs = drawing->fill_ss = drawing->fill_screen = 0;
  else if (is_option(args, "--gs-fill", NULL)) drawing->fill_gs = 1;
  else if (is_option(args, "--ss-fill", NULL)) drawing->fill_ss = 1;
  else if (is_option(args, "--screen-fill", NULL)) drawing->fill_screen = 1;
  else if (is_option(args, "--overlap", NULL)) drawing->overlap = 1;

  else if (is_option(args, "-h", "--help"))
  {
    patt_usage(stdout);
    exit(0);
  }
  else if (is_option(args, "-V", "--version"))
  {
    patt_info();
    exit(0);
  }
  else return(1);
  return(0);
}

void patt_parse_args(int argc, char *argv[], patt_drawing_t *drawing)
{
  const char *format = NULL;
  const char *index_lists[2] = { NULL, NULL };
  arguments_t args;

  set_defaults(drawing);
  if (argc < 2)
  {
    patt_usage(stderr);
    exit(1);
  }

  args.argc = argc;
  args.argv = argv;
  for (args.i = 1; args.i < argc; args.i++)
    if (read_option(&args, drawing, &format, index_lists))
    {
      fprintf(stderr, "*** error (patt): unknown argument '%s', see patt --help\n", argv[args.i]);
      exit(1);
    }

  drawing->format = find_format(format, drawing->output);
  read_index_lists(drawing, index_lists, drawing->index_gs, drawing->index_ss);
}
