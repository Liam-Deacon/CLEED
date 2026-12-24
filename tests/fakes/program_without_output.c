/* Successful, but without any output. If the environment variable EMPTY_FILE is set, the file of the option -o is
   created, but it is empty. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
  if (getenv("EMPTY_FILE") != NULL)
    for (int i = 1; i + 1 < argc; i++)
      if (strcmp(argv[i], "-o") == 0)
      {
        FILE *file = fopen(argv[i + 1], "w");
        if (file == NULL) return 1;
        fclose(file);
      }
  return 0;
}
