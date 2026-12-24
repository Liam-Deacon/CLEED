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

#endif /* LEED_ARGS_H */
