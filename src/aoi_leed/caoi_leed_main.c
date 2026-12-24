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
  char line[AOI_SIZE];
  angle_pair *pairs = calloc((size_t)angles + 1, sizeof(*pairs));
  FILE *file = aoi_open(bulk, "r");

  if (pairs == NULL) aoi_fail("not enough memory for %d angles", angles);
  while (fgets(line, sizeof(line), file) != NULL)
  {
    const char *text = aoi_key(line, "ipt:");
    int number = 0, end = 0;
    double phi = 0., theta = 0.;

    if (text == NULL) continue;
    if (sscanf(text, "%d %lf %lf %n", &number, &phi, &theta, &end) < 3 || (text[end] != '\0' && text[end] != '#')
        || !(fabs(phi) < 1e6) || !(fabs(theta) < 1e6))
      aoi_fail("a line needs a number, the azimuth and the polar angle: %s", line);
    if (number < 1 || number > angles) aoi_fail("the angles have the numbers 1 to %d (sa:), but not: %s", angles, line);
    if (pairs[number].found) aoi_fail("the angle %d is there twice: %s", number, line);
    pairs[number].phi = phi;
    pairs[number].theta = theta;
    pairs[number].found = 1;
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

/* All results in one file */
static void join(const char *result, int angles)
{
  char name[AOI_SIZE], text[AOI_SIZE];
  FILE *out = aoi_open(result, "w");

  for (int i = 1; i <= angles; i++)
  {
    size_t length;
    aoi_name_of_angle(name, result, i, ".res");
    FILE *in = aoi_open(name, "r");
    fprintf(out, "Copy of %s\n", name);
    while ((length = fread(text, 1, sizeof(text), in)) > 0) fwrite(text, 1, length, out);
    if (ferror(in)) aoi_fail("could not read the file \"%s\"", name);
    fclose(in);
  }
  aoi_close(out, result);
}

int main(int argc, char *argv[])
{
  char bulk[AOI_SIZE] = "", result[AOI_SIZE] = "", name[AOI_SIZE], one[AOI_SIZE], out[AOI_SIZE], arguments[3 * AOI_SIZE];
  const char *overlayer = NULL;

  aoi_program = "caoi_leed";
  if (argc < 2) { usage(STDERR); return 1; }
  for (int i = 1; i < argc; i++)
  {
    if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) { usage(stdout); return 0; }
    else if (strcmp(argv[i], "-V") == 0 || strcmp(argv[i], "--version") == 0) { info(); return 0; }
    else if (strcmp(argv[i], "-i") == 0) overlayer = aoi_value(argc, argv, &i);
    else if (strcmp(argv[i], "-b") == 0) snprintf(bulk, sizeof(bulk), "%s", aoi_value(argc, argv, &i));
    else if (strcmp(argv[i], "-o") == 0) snprintf(result, sizeof(result), "%s", aoi_value(argc, argv, &i));
    else aoi_fail("unknown option \"%s\", see caoi_leed -h", argv[i]);
  }
  if (overlayer == NULL) aoi_fail("no parameter file (option -i)");
  if (bulk[0] == '\0') aoi_name(bulk, overlayer, ".bsr");
  if (result[0] == '\0') aoi_name(result, overlayer, ".res");

  const char *program = aoi_single("CAOI_LEED");
  const int angles = aoi_number_of_angles(bulk);
  angle_pair *pairs = read_angles(bulk, angles);

  /* no old results if a calculation fails */
  remove(result);
  for (int i = 1; i <= angles; i++)
  {
    aoi_name_of_angle(one, result, i, ".res");
    remove(one);
  }
  for (int i = 1; i <= angles; i++)
  {
    aoi_name_of_angle(name, result, i, ".bsr");
    aoi_name_of_angle(one, result, i, ".res");
    aoi_name_of_angle(out, result, i, ".out");
    write_bulk(bulk, name, &pairs[i]);
    if (snprintf(arguments, sizeof(arguments), "-b \"%s\" -i \"%s\" -o \"%s\" > \"%s\"", name, overlayer, one, out)
        >= (int)sizeof(arguments)) aoi_fail("the names of the files are too long");
    aoi_run(program, arguments);
  }
  join(result, angles);
  free(pairs);
  return 0;
}
