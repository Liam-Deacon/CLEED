/*
 * Helper functions of caoi_leed and caoi_rfac, see aoi_tools.h
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define REAL_IS_DOUBLE
#include "aoi_tools.h"
#include "cleed_string.h"
#include "read_number.h"

#ifdef _WIN32
#define SHELL_CHARACTERS "\"%"
#else
#define SHELL_CHARACTERS "\"$`\\"
#endif

const char *aoi_program = "";

static void message(const char *kind, const char *format, va_list arguments)
{
  fflush(stdout);
  fprintf(stderr, "%s (%s): ", kind, aoi_program);
  vfprintf(stderr, format, arguments);
  fputc('\n', stderr);
}

void aoi_fail(const char *format, ...)
{
  va_list arguments;

  va_start(arguments, format);
  message("*** error", format, arguments);
  va_end(arguments);
  exit(1);
}

void aoi_warn(const char *format, ...)
{
  va_list arguments;

  va_start(arguments, format);
  message("* warning", format, arguments);
  va_end(arguments);
}

const char *aoi_value(int argc, char *argv[], int *i)
{
  if (*i + 1 >= argc) aoi_fail("the option %s needs a value", argv[*i]);
  (*i)++;
  if (argv[*i][0] == '\0') aoi_fail("the value of %s is empty", argv[*i - 1]);
  if (strlen(argv[*i]) >= AOI_SIZE) aoi_fail("the value of %s is too long", argv[*i - 1]);
  return argv[*i];
}

const char *aoi_file_value(int argc, char *argv[], int *i)
{
  const char *name = aoi_value(argc, argv, i);

  if (strpbrk(name, SHELL_CHARACTERS) != NULL)
    aoi_fail("the characters %s are not possible in the name of a file: %s", SHELL_CHARACTERS, name);
  return name;
}

int aoi_number(const char **text, const char *followers, double *value)
{
  const char *end = read_number(*text, followers, value);

  if (end == NULL) return 0;
  *text = end;
  return 1;
}

int aoi_only_text(const char *text)
{
  return !begins_like_number(text + strspn(text, " \t"));
}

void aoi_name(char *name, const char *file, const char *text)
{
  static const char *const endings[] = {".par", ".inp", ".bul", ".bsr", ".ctr", ".res"};
  int length = (int)strlen(file);

  if (length > 4 && strchr("/\\", file[length - 5]) == NULL)
  {
    for (size_t i = 0; i < sizeof(endings) / sizeof(endings[0]); i++)
      if (strcmp(file + length - 4, endings[i]) == 0)
      {
        length -= 4;
        break;
      }
  }
  if (snprintf(name, AOI_SIZE, "%.*s%s", length, file, text) >= AOI_SIZE) aoi_fail("the name %s is too long", file);
}

void aoi_name_of_angle(char *name, const char *file, int number, const char *ending)
{
  char text[64];

  snprintf(text, sizeof(text), "ia_%d%s", number, ending);
  aoi_name(name, file, text);
}

int aoi_same_file(const char *a, const char *b)
{
  struct stat x, y;

  if (strcmp(a, b) == 0) return 1;
  if (stat(a, &x) != 0 || stat(b, &y) != 0) return 0;
  return x.st_ino != 0 && x.st_ino == y.st_ino && x.st_dev == y.st_dev;      /* always 0 on Windows */
}

FILE *aoi_open(const char *name, const char *mode)
{
  FILE *file = fopen(name, mode);

  if (file == NULL) aoi_fail("could not %s the file \"%s\"", mode[0] == 'r' ? "read" : "write", name);
  return file;
}

void aoi_close(FILE *file, const char *name)
{
  const int failed = ferror(file);

  if (fclose(file) != 0 || failed) aoi_fail("could not write the file \"%s\"", name);
}

void aoi_remove(const char *name)
{
  FILE *file;

  if (remove(name) == 0) return;
  file = fopen(name, "r");
  if (file == NULL) return;
  fclose(file);
  aoi_fail("could not delete the old file \"%s\"", name);
}

const char *aoi_key(const char *line, const char *key)
{
  line += strspn(line, " \t");
  return strncasecmp(line, key, strlen(key)) == 0 ? line + strlen(key) : NULL;
}

int aoi_number_of_angles(const char *name)
{
  char line[AOI_SIZE];
  int angles = 0;
  FILE *file = aoi_open(name, "r");

  while (fgets(line, sizeof(line), file) != NULL)
  {
    const char *text = aoi_key(line, "sa:");
    double number;

    if (text == NULL) continue;
    if (!aoi_number(&text, " \t\r\n#", &number) || !aoi_only_text(text) || number < 1. || number > 1000.
        || floor(number) != number)
      aoi_fail("the number of angles must be an integer from 1 to 1000, \"%s\" has the line: %s", name, line);
    angles = (int)number;
  }
  fclose(file);
  if (angles == 0) aoi_fail("there is no number of angles (sa:) in \"%s\"", name);
  return angles;
}

const char *aoi_single(const char *variable)
{
  const char *program = getenv(variable);

  if (program == NULL || program[0] == '\0')
    aoi_fail("the environment variable %s is not set. It is the name of the program for one angle", variable);
  return program;
}

void aoi_run(const char *program, const char *arguments)
{
  char command[AOI_ARGUMENTS + AOI_SIZE];
  /* cmd.exe removes the first and the last quotation mark */
#ifdef _WIN32
  const int length = snprintf(command, sizeof(command), "\"\"%s\" %s\"", program, arguments);
#else
  const int length = snprintf(command, sizeof(command), "\"%s\" %s", program, arguments);
#endif
  if (length >= (int)sizeof(command)) aoi_fail("the command is too long");
  if (system(command) != 0) aoi_fail("this command failed: %s", command);
}
