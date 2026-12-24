/*
 * Helper functions of caoi_leed and caoi_rfac, see aoi_tools.h
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "aoi_tools.h"
#include "cleed_string.h"

const char *aoi_program = "";

void aoi_fail(const char *format, ...)
{
  va_list arguments;

  fflush(stdout);
  fprintf(stderr, "*** error (%s): ", aoi_program);
  va_start(arguments, format);
  vfprintf(stderr, format, arguments);
  va_end(arguments);
  fputc('\n', stderr);
  exit(1);
}

const char *aoi_value(int argc, char *argv[], int *i)
{
  if (*i + 1 >= argc) aoi_fail("the option %s needs a value", argv[*i]);
  (*i)++;
  if (argv[*i][0] == '\0') aoi_fail("the value of %s is empty", argv[*i - 1]);
  if (strlen(argv[*i]) > AOI_SIZE / 8) aoi_fail("the value of %s is too long", argv[*i - 1]);
  return argv[*i];
}

void aoi_name(char *name, const char *file, const char *text)
{
  const char *end = strrchr(file, '.');
  int length = (int)strlen(file);

  if (end != NULL && strpbrk(end, "/\\") == NULL && end != file) length = (int)(end - file);
  if (snprintf(name, AOI_SIZE, "%.*s%s", length, file, text) >= AOI_SIZE) aoi_fail("the name %s is too long", file);
}

void aoi_name_of_angle(char *name, const char *file, int number, const char *ending)
{
  char text[64];

  snprintf(text, sizeof(text), "ia_%d%s", number, ending);
  aoi_name(name, file, text);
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
    int end = 0;

    if (text == NULL) continue;
    if (sscanf(text, "%d %n", &angles, &end) < 1 || angles < 1 || (text[end] != '\0' && text[end] != '#'))
      aoi_fail("the number of angles must be 1 or more, \"%s\" has the line: %s", name, line);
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
  char command[4 * AOI_SIZE];
#ifdef _WIN32
  const int length = snprintf(command, sizeof(command), "cmd /S /C \"\"%s\" %s\"", program, arguments);
#else
  const int length = snprintf(command, sizeof(command), "\"%s\" %s", program, arguments);
#endif
  if (length >= (int)sizeof(command)) aoi_fail("the command is too long");
  if (system(command) != 0) aoi_fail("this command failed: %s", command);
}
