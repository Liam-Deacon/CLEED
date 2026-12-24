/*********************************************************************
  leed_args.h

  Private helper shared by the command line parsers of cleed_sym and
  cleed_nsym.
*********************************************************************/

#ifndef LEED_ARGS_H
#define LEED_ARGS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "same_file.h"

/*********************************************************************
  Copy the value following option argv[*i_arg] to dest and advance
  *i_arg. Exits with an error message if the value is missing (nothing or
  another option follows, i.e. "-" and further characters) or does
  not fit into dest (size characters including the terminating '\0').
*********************************************************************/
static void leed_arg_value(char *dest, size_t size, int argc, char *argv[],
                           int *i_arg, const char *prog)
{
 if( (*i_arg + 1 >= argc) ||
     ((argv[*i_arg + 1][0] == '-') && (argv[*i_arg + 1][1] != '\0')) )
 {
   fprintf(stderr, "*** error (%s): option \"%s\" needs a value\n",
           prog, argv[*i_arg]);
   exit(1);
 }
 (*i_arg) ++;

 if(strlen(argv[*i_arg]) >= size)
 {
   fprintf(stderr, "*** error (%s): value of option \"%s\" is too long\n",
           prog, argv[*i_arg - 1]);
   exit(1);
 }
 strcpy(dest, argv[*i_arg]);
}

/*********************************************************************
  Exits with an error message if the output file of the option is also
  one of the files other_1 and other_2: this file would be lost.
*********************************************************************/
static void leed_arg_output(const char *name, const char *option, const char *other_1,
                            const char *other_2, const char *prog)
{
 if( (strcmp(name, other_1) == 0) || (strcmp(name, other_2) == 0) ||
     same_file(name, other_1) || same_file(name, other_2) )
 {
   fprintf(stderr, "*** error (%s): the file \"%s\" of the option %s is also used for another option\n",
           prog, name, option);
   exit(1);
 }
}

#endif /* LEED_ARGS_H */
