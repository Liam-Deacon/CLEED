#include "latt.h"
#include "atom.h"
#include "lattice.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <limits.h>
#include "cleed_memory.h"
#include "cleed_string.h"

#ifndef PATH_MAX
#ifdef _WIN32
#ifndef _MAX_PATH
#define _MAX_PATH 260
#endif
#define PATH_MAX _MAX_PATH
#else
#define PATH_MAX 4096
#endif
#endif

/* the argument of the option argv[*i_arg]; *i_arg is moved to it */
static const char *option_value(int argc, char *argv[], int *i_arg)
{
  if (*i_arg + 1 >= argc)
  {
    fprintf(stderr, "*** error (latt): option %s needs a value\n", argv[*i_arg]);
    exit(INVALID_ARGUMENT_ERROR);
  }
  return argv[++(*i_arg)];
}

/* a number which is not less than min */
static double option_number(int argc, char *argv[], int *i_arg, double min)
{
  const char *option = argv[*i_arg];
  const char *text = option_value(argc, argv, i_arg);
  char *end;
  double value = strtod(text, &end);

  if (end == text || *end != '\0' || !(fabs(value) <= INT_MAX) || value < min)
  {
    fprintf(stderr, "*** error (latt): '%s' is not a valid number for %s\n", text, option);
    exit(INVALID_ARGUMENT_ERROR);
  }
  return value;
}

static int option_integer(int argc, char *argv[], int *i_arg, double min)
{
  double value = option_number(argc, argv, i_arg, min);

  if (value != floor(value))
  {
    fprintf(stderr, "*** error (latt): %s needs an integer, not '%s'\n",
            argv[*i_arg - 1], argv[*i_arg]);
    exit(INVALID_ARGUMENT_ERROR);
  }
  return (int)value;
}

static void option_file_name(int argc, char *argv[], int *i_arg, char *name)
{
  const char *text = option_value(argc, argv, i_arg);

  if (*text == '\0' || strlen(text) >= PATH_MAX)
  {
    fprintf(stderr, "*** error (latt): the name of the file for %s is empty or too long\n",
            argv[*i_arg - 1]);
    exit(INVALID_ARGUMENT_ERROR);
  }
  strcpy(name, text);
}

static int option_lattice_type(int argc, char *argv[], int *i_arg)
{
  const char *text = option_value(argc, argv, i_arg);

  if (strcmp(text, "fcc") == 0) return LAT_FCC;
  if (strcmp(text, "hcp") == 0) return LAT_HCP;
  if (strcmp(text, "bcc") == 0) return LAT_BCC;
  if (strcmp(text, "dia") == 0 || strcmp(text, "diamond") == 0) return LAT_DIA;

  fprintf(stderr, "*** error (latt): '%s' is not a lattice type (fcc, bcc, hcp, dia)\n", text);
  exit(INVALID_ARGUMENT_ERROR);
}

void latt_parse_args(int argc, char *argv[], lattice_t *latt)
{
  int i_arg; 
  int from_file = 0, type_given = 0, b_given = 0;
  atom_t *atom_list = (atom_t*) cleed_need(malloc(sizeof(atom_t)));
  char *at_name = (char*) cleed_need(malloc(sizeof(char) * NAMSZ));
  
  if (latt == NULL) latt = lattice_init(1);
  
  /* Carbon is default element */
  strcpy(at_name, "C");
  free(latt->atoms);
  latt->atoms = atom_list;
  latt->atoms[0].element = at_name;
  latt->n_atoms = 1;
  latt->allocated_atoms = 1;
  
  #if (DEBUG == 1)
  fprintf(stderr, "** debug (latt_parse_args):\n");
  fprintf(stderr, "%s should be %s\n", (latt->atoms[0]).element, at_name);
  #endif
  
  if (argc == 1) /* no arguments given */
  {
    /* read from stdin */
    latt->latt_type = LAT_INP;
    strcpy(latt->input_filename, "stdin");
  }

  for (i_arg = 1; i_arg < argc; i_arg++)
  {
    #if (DEBUG == 1)
    fprintf(stderr, "#%2i: '%s' -> '%s'\n", i_arg, argv[i_arg], argv[i_arg+1]);
    #endif
    
    if (*argv[i_arg] != '-')
    {
      fprintf(stderr, "SYNTAX ERROR: '%s'\n\n", argv[i_arg]);
      latt_usage(stderr);
      exit(INVALID_ARGUMENT_ERROR);
    }

    /* lattice constants */
    else if (ARG_IS("-a"))
    {
      latt->a_latt = (float)option_number(argc, argv, &i_arg, TOLERANCE);
    }
    else if (ARG_IS("-c"))
    {
      latt->c_latt = (float)option_number(argc, argv, &i_arg, 0.);
    }
    else if (ARG_IS("-b"))
    {
      option_value(argc, argv, &i_arg);
      b_given = 1;
    }

    /* d: length of the longest vector to be tried */
    else if (ARG_IS("-d") || ARG_IS("--max-displacement"))
    {
      latt->max_disp_z = (float)option_number(argc, argv, &i_arg, 0.);
    }

    /* size of the sample */
    else if (ARG_IS("--max-layers"))
    {
      latt->max_layers = (size_t)option_integer(argc, argv, &i_arg, 0.);
    }
    else if (ARG_IS("--max-cells"))
    {
      latt->max_cells = (size_t)option_integer(argc, argv, &i_arg, 0.);
    }
    else if (ARG_IS("--max-atoms"))
    {
      latt->max_atoms = (size_t)option_integer(argc, argv, &i_arg, 0.);
    }

    /* help, also -h without a value */
    else if (ARG_IS("--help") || (ARG_IS("-h") && i_arg + 1 >= argc))
    {
      latt_usage(stdout);
      exit(0);
    }

    /* Miller indices */
    else if (ARG_IS("-h"))
    {
      latt->vec_h = option_integer(argc, argv, &i_arg, -INT_MAX);
    }
    else if (ARG_IS("-k"))
    {
      latt->vec_k = option_integer(argc, argv, &i_arg, -INT_MAX);
    }
    else if (ARG_IS("-l"))
    {
      latt->vec_l = option_integer(argc, argv, &i_arg, -INT_MAX);
    }

    /* i: input file (read complicated basis) */
    else if (ARG_IS("-i") || ARG_IS("--input"))
    {
      option_file_name(argc, argv, &i_arg, latt->input_filename);
      from_file = 1;
    }

    /* n: name of atoms */
    else if (ARG_IS("-n") || ARG_IS("--atom"))
    {
      const char *text = option_value(argc, argv, &i_arg);
      if (!isalpha((unsigned char)*text))
      {
        fprintf(stderr, "*** error (latt): the name of an atom starts with a letter, not '%s'\n",
                text);
        exit(INVALID_ARGUMENT_ERROR);
      }
      if (!lattice_is_element(text))
      {
        fprintf(stderr, "*** error (latt): '%s' does not start with the symbol of an element, "
                "for example Ni or Ni_BVH\n", text);
        exit(INVALID_ARGUMENT_ERROR);
      }
      cleed_strlcpy(at_name, text, NAMSZ);
    }

    /* s: script or text for the comment line of the output file */
    else if (ARG_IS("-s") || ARG_IS("--script"))
    {
      cleed_strlcpy(latt->script, option_value(argc, argv, &i_arg), STRSZ * STRSZ);
    }

    /* t: lattice type */
    else if (ARG_IS("-t") || ARG_IS("--lattice"))
    {
      latt->latt_type = option_lattice_type(argc, argv, &i_arg);
      type_given = 1;
    }

    /* version */
    else if (ARG_IS("--version") || ARG_IS("-V"))
    {
      latt_info();
      exit(0);
    }

    /* o: output file (and info) */
    else if (ARG_IS("-o") || ARG_IS("--output"))
    {
      option_file_name(argc, argv, &i_arg, latt->output_filename);
    }

    else
    {
      fprintf(stderr, "*** error (latt): unknown option '%s', see latt --help\n", argv[i_arg]);
      exit(INVALID_ARGUMENT_ERROR);
    }
  }  /* for i_arg */

  /* the file contains the lattice, whatever the order of the options is */
  if (from_file)
  {
    latt->latt_type = LAT_INP;
    if (type_given)
      fprintf(stderr, "*** warning (latt): -t is ignored, the lattice is read from '%s'\n",
              latt->input_filename);
    if (b_given)
      fprintf(stderr, "*** warning (latt): -b is ignored, the lattice is read from '%s'\n",
              latt->input_filename);
  }
  else if (b_given)
  {
    fprintf(stderr, "*** error (latt): no lattice type has a constant b (-b), "
            "use an input file (-i)\n");
    exit(INVALID_ARGUMENT_ERROR);
  }
  
  #if (DEBUG == 1)
  lattice_debug(latt);
  fprintf(stderr, "** debug (latt_parse_args): finished parsing args.\n");
  #endif
 
}
