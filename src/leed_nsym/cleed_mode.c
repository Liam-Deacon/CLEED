/*********************************************************************
  Helpers for selecting CLEED symmetry mode.
*********************************************************************/
/**
 * @file cleed_mode.c
 * @brief Program cleed: functions for the selection of the calculation with or without
 * symmetry.
 */

// cppcheck-suppress missingIncludeSystem
#include <ctype.h>
// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>

#include "cleed_mode.h"

#define CLEED_SYM_LINE_MAX 512

static int cleed_match_value(const char *value, const char *token)
{
  while (*value != '\0' && *token != '\0')
  {
    if (tolower((unsigned char)*value) != tolower((unsigned char)*token))
    {
      return 0;
    }
    value++;
    token++;
  }

  return *value == '\0' && *token == '\0';
}

static int cleed_value_in_list(const char *value,
                               const char *const *list,
                               size_t list_size)
{
  for (size_t i = 0; i < list_size; i++)
  {
    if (cleed_match_value(value, list[i]))
    {
      return 1;
    }
  }

  return 0;
}

/**
 * @brief Read the value of the environment variable CLEED_SYM.
 *
 * @param[in] value  Text; capital and small letters are the same. NULL is allowed.
 *
 * @retval CLEED_MODE_AUTO     for "auto".
 * @retval CLEED_MODE_SYM      for "yes", "true" or "1".
 * @retval CLEED_MODE_NSYM     for "no", "false" or "0".
 * @retval CLEED_MODE_INVALID  for everything else.
 *
 * @ingroup leed_fn_program
 */
cleed_mode_t cleed_parse_mode_value(const char *value)
{
  static const char *const yes_values[] = {"yes", "true", "1"};
  static const char *const no_values[] = {"no", "false", "0"};

  if (value == NULL)
  {
    return CLEED_MODE_INVALID;
  }

  if (cleed_match_value(value, "auto"))
  {
    return CLEED_MODE_AUTO;
  }
  if (cleed_value_in_list(value, yes_values,
                          sizeof(yes_values) / sizeof(yes_values[0])))
  {
    return CLEED_MODE_SYM;
  }
  if (cleed_value_in_list(value, no_values,
                          sizeof(no_values) / sizeof(no_values[0])))
  {
    return CLEED_MODE_NSYM;
  }

  return CLEED_MODE_INVALID;
}

static const unsigned char *cleed_skip_ws(const unsigned char *p)
{
  while (*p != '\0' && isspace(*p))
  {
    p++;
  }

  return p;
}

static int cleed_is_comment_start(unsigned char c)
{
  return c == '#' || c == '!' || c == ';';
}

static int cleed_is_symmetry_token(const unsigned char *p)
{
  int first;
  int second;

  if (p[0] == '\0' || p[1] == '\0')
  {
    return 0;
  }

  first = tolower(p[0]);
  if (first != 's')
  {
    return 0;
  }

  second = tolower(p[1]);
  if (second != 'r' && second != 'm')
  {
    return 0;
  }

  return p[2] == '\0' || p[2] == ':' || isspace(p[2]);
}

static int cleed_line_has_symmetry(const char *line)
{
  const unsigned char *p = (const unsigned char *)line;

  p = cleed_skip_ws(p);
  if (*p == '\0' || cleed_is_comment_start(*p))
  {
    return 0;
  }

  return cleed_is_symmetry_token(p);
}

static FILE *cleed_open_symmetry_stream(const char *path)
{
#ifdef _MSC_VER
  FILE *stream = NULL;

  if (fopen_s(&stream, path, "r") != 0)
  {
    return NULL;
  }

  return stream;
#else
  return fopen(path, "r");
#endif
}

static int cleed_scan_symmetry_stream(FILE *stream)
{
  char line[CLEED_SYM_LINE_MAX];

  while (fgets(line, sizeof(line), stream) != NULL)
  {
    if (cleed_line_has_symmetry(line))
    {
      return 1;
    }
  }

  return 0;
}

/**
 * @brief Check if an input file contains symmetry elements (lines "sr" or "sm").
 *
 * @param[in]  path          Name of the file.
 * @param[out] has_symmetry  1 if there is such a line, otherwise 0. NULL is allowed.
 *
 * @retval 0  if o.k.
 * @retval -1 if the file cannot be read.
 *
 * @ingroup leed_fn_program
 */
int cleed_detect_symmetry_file(const char *path, int *has_symmetry)
{
  FILE *stream = NULL;
  int found = 0;

  if (has_symmetry != NULL)
  {
    *has_symmetry = 0;
  }

  if (path == NULL)
  {
    return -1;
  }

  stream = cleed_open_symmetry_stream(path);
  if (stream == NULL)
  {
    return -1;
  }

  found = cleed_scan_symmetry_stream(stream);

  fclose(stream);

  if (has_symmetry != NULL)
  {
    *has_symmetry = found;
  }

  return 0;
}

/* Does the line describe an atom which vibrates differently in each direction? */
static int cleed_line_has_nd3(const unsigned char *p)
{
  if (tolower(p[0]) != 'p' || (tolower(p[1]) != 'b' && tolower(p[1]) != 'o'))
  {
    return 0;
  }

  for (; *p != '\0'; p++)
  {
    if (isspace(*p) && strncmp((const char *)p + 1, "nd3", 3) == 0)
    {
      return 1;
    }
  }

  return 0;
}

/**
 * @brief Check if an input file needs a calculation without symmetry.
 *
 * This is the case for oblique incidence (the last line "it:" has an angle of more than
 * 1.e-6 degrees) and for anisotropic vibrations (keyword "nd3" for an atom).
 *
 * @param[in]  path       Name of the file.
 * @param[out] nsym_only  1 if symmetry cannot be used, otherwise 0. It must not be NULL.
 *
 * @retval 0  if o.k.
 * @retval -1 if the file cannot be read.
 *
 * @ingroup leed_fn_program
 */
int cleed_detect_nsym_only_file(const char *path, int *nsym_only)
{
  char line[CLEED_SYM_LINE_MAX];
  FILE *stream;
  double angle = 0.;
  int nd3 = 0;

  *nsym_only = 0;

  stream = (path == NULL) ? NULL : cleed_open_symmetry_stream(path);
  if (stream == NULL)
  {
    return -1;
  }

  while (fgets(line, sizeof(line), stream) != NULL)
  {
    const unsigned char *p = cleed_skip_ws((const unsigned char *)line);

    /* the last value counts */
    if (tolower(p[0]) == 'i' && tolower(p[1]) == 't' && p[2] == ':')
    {
      angle = strtod((const char *)p + 3, NULL);
    }
    nd3 = nd3 || cleed_line_has_nd3(p);
  }

  fclose(stream);
  *nsym_only = nd3 || fabs(angle) > 1.e-6;
  return 0;
}
