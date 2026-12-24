/*********************************************************************
ZZ/03.03.08
  main program of caoi_rfac: calls the R factor program for each angle of incidence

Changes:
 LD/24.12.26 - stop if anything is missing or if a calculation fails

*********************************************************************/

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aoi_tools.h"
#include "caoi_rfac.h"
#include "proghelp.h"

typedef struct r_factor { double value, error, shift, range; } r_factor;

/* The control file for one angle: the lines "ia: <number> ..." of this angle, and all lines without "ia:" */
static void write_control(const char *control, const char *name, int angle, int angles)
{
  char line[AOI_SIZE];
  int curves = 0;
  FILE *in = aoi_open(control, "r"), *out = aoi_open(name, "w");

  while (fgets(line, sizeof(line), in) != NULL)
  {
    const char *text = aoi_key(line, "ia:");
    if (text != NULL)
    {
      int number = 0, end = 0;
      if (sscanf(text, "%d%n", &number, &end) < 1) aoi_fail("the number of the angle is missing: %s", line);
      text += end;
      text += strspn(text, " \t:");
      if (!isalpha((unsigned char)*text)) aoi_fail("this line has no curve: %s", line);
      if (number < 1 || number > angles)
        aoi_fail("the angles have the numbers 1 to %d (sa:), but not: %s", angles, line);
      if (number != angle) continue;
    }
    else text = line;
    curves += text[0] != '#' && strstr(text, "ef=") != NULL;
    fputs(text, out);
  }
  fclose(in);
  aoi_close(out, name);
  if (curves == 0) aoi_fail("there is no curve (ef=) for the angle %d in \"%s\"", angle, control);
}

/* The line "R factor, error, shift, range" of crfac */
static r_factor read_r_factor(const char *name)
{
  char line[AOI_SIZE];
  r_factor r = {0., 0., 0., 0.};
  int found = 0;
  FILE *file = aoi_open(name, "r");

  while (fgets(line, sizeof(line), file) != NULL)
  {
    r_factor next;
    if (sscanf(line, "%lf %lf %lf %lf", &next.value, &next.error, &next.shift, &next.range) != 4) continue;
    r = next;
    found = 1;
  }
  fclose(file);
  if (!found || !(fabs(r.value) < 1e6) || !(r.error >= 0.) || !(fabs(r.shift) < 1e6) || !(r.range > 0. && r.range < 1e9))
    aoi_fail("there is no R factor in \"%s\"", name);
  return r;
}

/* Only numbers, and commas if there may be more than one */
static const char *numbers(const char *option, const char *value, const char *allowed)
{
  if (value[strspn(value, allowed)] != '\0') aoi_fail("wrong value of %s: %s", option, value);
  return value;
}

int main(int argc, char *argv[])
{
  char bulk[AOI_SIZE], control[AOI_SIZE], result[AOI_SIZE], out[AOI_SIZE], arguments[3 * AOI_SIZE];
  const char *ctr_file = NULL, *res_file = NULL, *type = "rp", *shift = "-10,10,0.5", *potential = NULL;
  double sum = 0., sum_range = 0., sum_shift = 0., sum_error = 0.;

  aoi_program = "caoi_rfac";
  if (argc < 2) { usage(STDERR); return 1; }
  for (int i = 1; i < argc; i++)
  {
#define IS(a, b) (strcmp(argv[i], a) == 0 || strcmp(argv[i], b) == 0)
    if (IS("-h", "--help")) { usage(stdout); return 0; }
    else if (IS("-V", "--version")) { info(); return 0; }
    else if (IS("-t", "--theory")) res_file = aoi_value(argc, argv, &i);
    else if (IS("-c", "--control")) ctr_file = aoi_value(argc, argv, &i);
    else if (IS("-r", "--rfactor")) type = aoi_value(argc, argv, &i);
    else if (IS("-s", "--shift")) shift = numbers("-s", aoi_value(argc, argv, &i), "0123456789+-.eE,");
    else if (IS("-v", "--potential")) potential = numbers("-v", aoi_value(argc, argv, &i), "0123456789+-.eE");
    else aoi_fail("unknown option \"%s\", see caoi_rfac -h", argv[i]);
  }
  if (res_file == NULL) aoi_fail("no result file (option -t)");
  if (ctr_file == NULL) aoi_fail("no control file (option -c)");
  if (strlen(type) != 2 || !strchr("rR", type[0]) || !strchr("12bBpPsS", type[1]))
    aoi_fail("wrong value of -r: %s, it can be r1, r2, rb, rp or rs", type);

  aoi_name(bulk, ctr_file, ".bul");
  const char *program = aoi_single("CAOI_RFAC");
  const int angles = aoi_number_of_angles(bulk);

  for (int i = 1; i <= angles; i++)
  {
    aoi_name_of_angle(control, ctr_file, i, ".ctr");
    aoi_name_of_angle(result, res_file, i, ".res");
    aoi_name_of_angle(out, ctr_file, i, ".dum");
    write_control(ctr_file, control, i, angles);
    if (snprintf(arguments, sizeof(arguments), "-t \"%s\" -c \"%s\" -r \"%s\" -s %s%s%s > \"%s\"", result, control, type,
                 shift, potential ? " -v " : "", potential ? potential : "", out) >= (int)sizeof(arguments)) aoi_fail("the names of the files are too long");
    aoi_run(program, arguments);

    const r_factor r = read_r_factor(out);
    printf("# angle %d: %f %f %f %f\n", i, r.value, r.error, r.shift, r.range);
    sum += r.value * r.range;
    sum_range += r.range;
    sum_shift += r.shift;
    if (r.error > 0.) sum_error += 1. / (r.error * r.error);
  }
  printf("%f %f %f %f     #     R%c  RR  shift range\n", sum / sum_range, sum_error > 0. ? sqrt(1. / sum_error) : 0.,
         sum_shift / angles, sum_range, tolower((unsigned char)type[1]));
  return 0;
}
