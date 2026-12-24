/* R factor of two files with two columns, energy and intensity:

     cc compare.c -I"$CLEED/include" -L"$CLEED/lib" -Wl,-rpath,"$CLEED/lib" -lcleed_core -lm -o compare
     ./compare experiment.txt theory.txt

   $CLEED is the folder where CLEED is installed.
*/
#include <stdio.h>
#include <cleed_core.h>

int main(int argc, char *argv[])
{
  cleed_curve experiment, theory;
  cleed_curve_pair pair = {&experiment, &theory, 1.0};
  cleed_rfactor_options options;
  cleed_rfactor_result result;
  int error;

  if (argc != 3)
  {
    fprintf(stderr, "usage: compare <experiment> <theory>\n");
    return 1;
  }

  error = cleed_curve_read(&experiment, argv[1]);
  if (error == CLEED_OK)
  {
    error = cleed_curve_read(&theory, argv[2]);
    if (error == CLEED_OK)
    {
      cleed_rfactor_defaults(&options);
      options.shift_first = -5.0;                 /* all other options have their default values */
      options.shift_last = 5.0;
      error = cleed_rfactor(&pair, 1, &options, &result);
      cleed_curve_free(&theory);
    }
    cleed_curve_free(&experiment);
  }

  if (error != CLEED_OK)
  {
    fprintf(stderr, "%s\n", cleed_error_text(error));
    return 1;
  }
  printf("Rp = %.4f, shift %.1f eV, range %.0f eV\n", result.value, result.shift, result.range);
  return 0;
}
