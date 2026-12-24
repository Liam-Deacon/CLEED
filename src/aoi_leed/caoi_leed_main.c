/*********************************************************************
ZZ/03.03.08
  main program of caoi_leed: calls the LEED program for each angle of incidence

Changes:
 LD/25.04.14 - added help() and info()
 LD/24.12.26 - stop if anything is missing or if a calculation fails

*********************************************************************/

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aoi_tools.h"
#include "caoi_leed.h"
#include "proghelp.h"

typedef struct angle_pair { double phi, theta; int found; } angle_pair;

/* The lines "ipt: <number> <azimuth> <polar angle>" */
static angle_pair *read_angles(const char *bulk, int angles)
{
  static const char *const behind = " \t\r\n#";
  char line[AOI_SIZE];
  angle_pair *pairs = calloc((size_t)angles + 1, sizeof(*pairs));
  FILE *file = aoi_open(bulk, "r");

  if (pairs == NULL) aoi_fail("not enough memory for %d angles", angles);
  while (fgets(line, sizeof(line), file) != NULL)
  {
    const char *text = aoi_key(line, "ipt:");
    double number, phi, theta;

    if (text == NULL) continue;
    if (!aoi_number(&text, behind, &number) || !aoi_number(&text, behind, &phi) || !aoi_number(&text, behind, &theta)
        || !aoi_only_text(text) || number < 1. || floor(number) != number)
      aoi_fail("a line needs the number of the angle, the azimuth and the polar angle: %s", line);
    if (number > angles)
    {
      aoi_warn("there are only %d angles (sa:), this line is not used: %s", angles, line);
      continue;
    }
    angle_pair *pair = &pairs[(int)number];
    if (pair->found) aoi_fail("the angle %d is there twice: %s", (int)number, line);
    pair->phi = phi;
    pair->theta = theta;
    pair->found = 1;
  }
  fclose(file);
  for (int i = 1; i <= angles; i++)
    if (!pairs[i].found) aoi_fail("there is no line \"ipt: %d <azimuth> <polar angle>\" in \"%s\"", i, bulk);
  return pairs;
}

/* A copy of the bulk file with only one angle of incidence */
static void write_bulk(const char *bulk, const char *name, const angle_pair *pair)
{
  static const char *const keys[] = {"sa:", "ipt:", "ip:", "it:"};
  char line[AOI_SIZE];
  FILE *in = aoi_open(bulk, "r"), *out = aoi_open(name, "w");

  fprintf(out, "ip: %.6f\nit: %.6f\n", pair->phi, pair->theta);
  while (fgets(line, sizeof(line), in) != NULL)
  {
    int own = 0;
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) own |= aoi_key(line, keys[i]) != NULL;
    if (!own) fputs(line, out);
  }
  fclose(in);
  aoi_close(out, name);
}

/* Add the results of one angle to the file with all results */
static void add_result(FILE *all, const char *name)
{
  char line[AOI_SIZE];
  int data = 0;
  FILE *in = aoi_open(name, "r");

  fprintf(all, "Copy of %s\n", name);
  while (fgets(line, sizeof(line), in) != NULL)
  {
    data |= line[0] != '#' && line[strspn(line, " \t\r\n")] != '\0';
    fputs(line, all);
  }
  if (ferror(in)) aoi_fail("could not read the file \"%s\"", name);
  fclose(in);
  if (!data) aoi_fail("there are no intensities in the file \"%s\"", name);
}

int main(int argc, char *argv[])
{
  static const char *const files[] = {".bsr", ".res", ".out"};
  char bulk[AOI_SIZE] = "", result[AOI_SIZE] = "", part[AOI_SIZE + 8];
  char name[3][AOI_SIZE], arguments[AOI_ARGUMENTS];
  const char *overlayer = NULL;

  aoi_program = "caoi_leed";
  if (argc < 2) { usage(STDERR); return 1; }
  for (int i = 1; i < argc; i++)
  {
    if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) { usage(stdout); return 0; }
    else if (strcmp(argv[i], "-V") == 0 || strcmp(argv[i], "--version") == 0) { info(); return 0; }
    else if (strcmp(argv[i], "-i") == 0) overlayer = aoi_file_value(argc, argv, &i);
    else if (strcmp(argv[i], "-b") == 0) snprintf(bulk, sizeof(bulk), "%s", aoi_file_value(argc, argv, &i));
    else if (strcmp(argv[i], "-o") == 0) snprintf(result, sizeof(result), "%s", aoi_file_value(argc, argv, &i));
    else aoi_fail("unknown option \"%s\", see caoi_leed -h", argv[i]);
  }
  if (overlayer == NULL) aoi_fail("no parameter file (option -i)");
  if (bulk[0] == '\0') aoi_name(bulk, overlayer, ".bsr");
  if (result[0] == '\0') aoi_name(result, overlayer, ".res");

  const char *program = aoi_single("CAOI_LEED");
  fclose(aoi_open(overlayer, "r"));
  const int angles = aoi_number_of_angles(bulk);
  angle_pair *pairs = read_angles(bulk, angles);

  /* never write to an input file */
  if (aoi_same_file(result, overlayer) || aoi_same_file(result, bulk))
    aoi_fail("the results cannot be written to an input file: %s", result);
  for (int i = 1; i <= angles; i++)
    for (int j = 0; j < 3; j++)
    {
      aoi_name_of_angle(name[j], result, i, files[j]);
      if (aoi_same_file(name[j], overlayer) || aoi_same_file(name[j], bulk))
        aoi_fail("this input file would be overwritten: %s", name[j]);
    }

  /* no old results if a calculation fails */
  aoi_remove(result);
  for (int i = 1; i <= angles; i++)
  {
    aoi_name_of_angle(name[1], result, i, ".res");
    aoi_remove(name[1]);
  }

  /* the file with all results gets its name when it is complete */
  snprintf(part, sizeof(part), "%s.part", result);
  FILE *all = aoi_open(part, "w");
  for (int i = 1; i <= angles; i++)
  {
    for (int j = 0; j < 3; j++) aoi_name_of_angle(name[j], result, i, files[j]);
    write_bulk(bulk, name[0], &pairs[i]);
    if (snprintf(arguments, sizeof(arguments), "-b \"%s\" -i \"%s\" -o \"%s\" > \"%s\"", name[0], overlayer, name[1],
                 name[2]) >= (int)sizeof(arguments)) aoi_fail("the names of the files are too long");
    aoi_run(program, arguments);
    add_result(all, name[1]);
  }
  aoi_close(all, part);
  if (rename(part, result) != 0) aoi_fail("could not write the file \"%s\"", result);
  free(pairs);
  return 0;
}
