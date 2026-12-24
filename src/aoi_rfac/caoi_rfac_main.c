/*********************************************************************
ZZ/03.03.08
  main program of caoi_rfac: calls the R factor program for each angle of incidence

Changes:
 LD/24.12.26 - stop if anything is missing or if a calculation fails,
               read the file of the option -t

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

/* Write the part of each angle to its own file. The parts begin with a line "Copy of ...", see caoi_leed. */
static void split_results(const char *results, const char *control, int angles)
{
  char line[AOI_SIZE], name[AOI_SIZE] = "";
  int parts = 0;
  FILE *in = aoi_open(results, "r"), *out = NULL;

  while (fgets(line, sizeof(line), in) != NULL)
  {
    if (strncmp(line, "Copy of ", 8) == 0)
    {
      if (out != NULL) aoi_close(out, name);
      out = NULL;
      if (++parts > angles) break;
      aoi_name_of_angle(name, control, parts, ".the");
      out = aoi_open(name, "w");
    }
    else if (out != NULL) fputs(line, out);
    else if (parts == 0 && line[0] != '#') break;
  }
  if (ferror(in)) aoi_fail("could not read the file \"%s\"", results);
  fclose(in);
  if (out != NULL) aoi_close(out, name);
  if (parts == 0) aoi_fail("\"%s\" is not a result file of caoi_leed: there is no line \"Copy of ...\"", results);
  if (parts != angles)
    aoi_fail("the bulk file has %d angles (sa:), but \"%s\" has %s", angles, results, parts > angles ? "more" : "less");
}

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
      double number;
      if (!aoi_number(&text, " \t\r\n:e", &number) || number < 1. || floor(number) != number)
        aoi_fail("the number of the angle is missing: %s", line);
      text += strspn(text, " \t:");
      if (!isalpha((unsigned char)*text)) aoi_fail("this line has no curve: %s", line);
      if (number > angles && angle == 1)
        aoi_warn("there are only %d angles (sa:), this line is not used: %s", angles, line);
      if ((int)number != angle) continue;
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
  static const char *const behind = " \t\r\n#";
  char line[AOI_SIZE];
  r_factor r = {0., 0., 0., 0.};
  FILE *file = aoi_open(name, "r");

  while (fgets(line, sizeof(line), file) != NULL)
  {
    const char *text = line;
    r_factor next;
    if (aoi_number(&text, behind, &next.value) && aoi_number(&text, behind, &next.error)
        && aoi_number(&text, behind, &next.shift) && aoi_number(&text, behind, &next.range)) r = next;
  }
  fclose(file);
  if (!(r.range > 0.) || !(r.error > 0.)) aoi_fail("there is no R factor in \"%s\"", name);
  return r;
}

/* Copy up to "most" numbers with commas between them */
static void copy_numbers(char *copy, size_t size, const char *option, const char *value, int most)
{
  const char *text = value;
  size_t length = 0;

  for (int i = 0; i < most; i++)
  {
    double number;
    if (!aoi_number(&text, " \t,", &number)) break;
    length += (size_t)snprintf(copy + length, size - length, "%s%.10g", i > 0 ? "," : "", number);
    text += strspn(text, " \t");
    if (*text == '\0') return;
    if (*text++ != ',') break;
  }
  aoi_fail("wrong value of %s: %s", option, value);
}

int main(int argc, char *argv[])
{
  char bulk[AOI_SIZE], one[AOI_SIZE], theory[AOI_SIZE], out[AOI_SIZE], arguments[AOI_ARGUMENTS];
  char shift[128] = "-10,10,0.5", potential[64] = "";
  const char *control = NULL, *results = NULL, *type = "rp";
  double sum = 0., sum_range = 0., sum_shift = 0., sum_error = 0.;

  aoi_program = "caoi_rfac";
  if (argc < 2) { usage(STDERR); return 1; }
  for (int i = 1; i < argc; i++)
  {
#define IS(a, b) (strcmp(argv[i], a) == 0 || strcmp(argv[i], b) == 0)
    if (IS("-h", "--help")) { usage(stdout); return 0; }
    else if (IS("-V", "--version")) { info(); return 0; }
    else if (IS("-t", "--theory")) results = aoi_file_value(argc, argv, &i);
    else if (IS("-c", "--control")) control = aoi_file_value(argc, argv, &i);
    else if (IS("-r", "--rfactor")) type = aoi_value(argc, argv, &i);
    else if (IS("-s", "--shift")) copy_numbers(shift, sizeof(shift), "-s", aoi_value(argc, argv, &i), 3);
    else if (IS("-v", "--potential")) copy_numbers(potential, sizeof(potential), "-v", aoi_value(argc, argv, &i), 1);
    else aoi_fail("unknown option \"%s\", see caoi_rfac -h", argv[i]);
  }
  if (results == NULL) aoi_fail("no result file (option -t)");
  if (control == NULL) aoi_fail("no control file (option -c)");

  const char letter = (char)tolower((unsigned char)type[1]);       /* crfac also reads two characters */
  if (potential[0] != '\0' && !(atof(potential) > 0.)) aoi_fail("the potential (-v) must be larger than 0");
  if (tolower((unsigned char)type[0]) != 'r' || letter == '\0' || strchr("12bps", letter) == NULL)
    aoi_fail("wrong value of -r: %s, it can be r1, r2, rb, rp or rs", type);

  aoi_name(bulk, control, ".bul");
  const char *program = aoi_single("CAOI_RFAC");
  const int angles = aoi_number_of_angles(bulk);
  split_results(results, control, angles);

  for (int i = 1; i <= angles; i++)
  {
    aoi_name_of_angle(one, control, i, ".ctr");
    aoi_name_of_angle(theory, control, i, ".the");
    aoi_name_of_angle(out, control, i, ".dum");
    write_control(control, one, i, angles);
    if (snprintf(arguments, sizeof(arguments), "-t \"%s\" -c \"%s\" -r r%c -s %s%s%s > \"%s\"", theory, one, letter,
                 shift, potential[0] ? " -v " : "", potential, out) >= (int)sizeof(arguments))
      aoi_fail("the names of the files are too long");
    aoi_run(program, arguments);

    const r_factor r = read_r_factor(out);
    printf("# angle %d: %f %f %f %f\n", i, r.value, r.error, r.shift, r.range);
    sum += r.value * r.range;
    sum_range += r.range;
    sum_shift += r.shift;
    sum_error += 1. / (r.error * r.error);
  }
  printf("%f %f %f %f     #     R%c%s  RR  shift range\n", sum / sum_range, sqrt(1. / sum_error), sum_shift / angles,
         sum_range, letter, letter == 'b' ? "1" : "");
  if (fflush(stdout) != 0 || ferror(stdout)) aoi_fail("could not write the output");
  return 0;
}
