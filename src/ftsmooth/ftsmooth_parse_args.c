/*********************************************************************
LD/24.04.14
                        FTSMOOTH_PARSE_ARGS

  file contains functions:

  parse_args (24.04.14)
     evaluates arguments and sets appropriate values for ftsmooth
     
  decode_ranges (24.04.14)
     decode string arguments into x ranges
  
Changes:

*********************************************************************/

#include "ftsmooth.h"
#include "cleed_cstring.h"
#include "cleed_string.h"


/****************************************************************
*						PARSE ARGUMENTS							*
*****************************************************************/
/* subroutine to deal with commandline arguments */
int parse_args(int argc, char *argv[], 
	  FILE **in_stream, FILE **out_stream,
	  int *stdin_flag, int *stdout_flag,
	  double *cutoff, double *tailoff, char *mode,
	  int *offset_flag, double *offset, int *range_flag, int *i_r,
	  double *lbound, double *ubound, int *del_flag)
{
 int i_arg;
 
 if (!argc) {ftsmooth_usage(stderr);exit(1);}
 
 for (i_arg = 1; i_arg < argc; i_arg++)
 {
  if(*argv[i_arg] != '-')
  {
   fprintf(stderr,"\n\tsyntax error\n");
   ftsmooth_usage(stdout);
   exit(1);
  }
  else
  {
   if((!strncmp(argv[i_arg], "-i", 2)) || 
      (!strcmp(argv[i_arg], "--input")))
   {
/* Open input file */
    if (i_arg + 1 >= argc)
    {
      fprintf(stderr, "***error (ftsmooth): no argument value for option '%s'\n",
              argv[i_arg]);
      exit(INVALID_ARGUMENT_ERROR);
    }
    i_arg++;
    if ((*in_stream = fopen(argv[i_arg],"r")) == NULL)
    {
     fprintf(stderr,"error: failed to open '%s'\n",argv[i_arg]);
     exit(1);
    }
	*stdin_flag = 0;
   }
/* Open output file */
   if((!strncmp(argv[i_arg], "-o", 2)) ||
      (!strcmp(argv[i_arg], "--output"))) 
   {
    if (i_arg + 1 >= argc)
    {
      fprintf(stderr, "***error (ftsmooth): no argument value for option '%s'\n",
              argv[i_arg]);
      exit(INVALID_ARGUMENT_ERROR);
    }
    i_arg++;
    if ((*out_stream = fopen(argv[i_arg],"w")) == NULL)
    {
     fprintf(stderr,"error: failed to open '%s'\n",argv[i_arg]);
     exit(1);
    }
	*stdout_flag = 0;
   }

/* Define cutoff */
   if((!strncmp(argv[i_arg], "-c", 2)) ||
	  (!strcmp(argv[i_arg], "--cutoff")))
   {
    if (i_arg + 1 >= argc)
    {
      fprintf(stderr, "***error (ftsmooth): no argument value for option '%s'\n",
              argv[i_arg]);
      exit(INVALID_ARGUMENT_ERROR);
    }
     i_arg++;
     *cutoff = (double)atof(argv[i_arg]);
     if (*cutoff > 1.)
     *cutoff = 1.;
     if (!(*cutoff > 0.))
     {
       fprintf(stderr, "***error (ftsmooth): cutoff must be between 0 and 1\n");
       exit(INVALID_ARGUMENT_ERROR);
     }
   }
/* Define tailoff */
   if((!strncmp(argv[i_arg], "-t", 2)) ||
      (!strcmp(argv[i_arg], "--tailoff")))
   {
     i_arg++;
     ARG_PARSE_DBL(*tailoff);
     if (!(*tailoff > 0.))
     {
       fprintf(stderr, "***error (ftsmooth): tailoff must be positive\n");
       exit(INVALID_ARGUMENT_ERROR);
     }
   }

/* Define mode */
   if((!strncmp(argv[i_arg], "-m", 2)) || 
      (!strcmp(argv[i_arg], "--mode")))
   {
     i_arg++;
     if (i_arg >= argc) 
     {
       fprintf(stderr, "***error (ftsmooth): no mode defined\n");
       exit(1);
     }
     *mode = *argv[i_arg];
     switch (*mode)
     {
      case 'n': case 's':
        break;
      default:
        fprintf(stderr, 
            "***error (ftsmooth): Wrong mode option: \"%c\"\n", *mode);
        exit(1);
     }
   }

/* Define offset */
   if((!strncmp(argv[i_arg], "-y", 2)) ||
	  (!strcmp(argv[i_arg], "--offset")))
   {
     *offset_flag = (i_arg+1 < argc) ? OFFSET_Y_TO_VALUE : OFFSET_Y_TO_ZERO;
	 if (i_arg+1 < argc)
	 {
	   i_arg++;
	   switch (*argv[i_arg])
	   {
	     case '*': case 'z':
		   *offset_flag = OFFSET_Y_TO_ZERO;
	       break;
		 case '-': /* check argument */
		   if (cleed_strnlen(argv[i_arg], 4096) > 1) /* check for command options */
		     if ((isalpha(argv[i_arg][1])) || (argv[i_arg][1] == '-'))
			 {
			    *offset_flag = OFFSET_Y_TO_ZERO;
				i_arg --;               /* this is the next option */
				break;
			 }			 
	     default:
		   *offset = (double)atof(argv[i_arg]);	   
	   }
	 }
   }
/* Define range */
   if((!strncmp(argv[i_arg], "-r", 2)) ||
	  (!strcmp(argv[i_arg], "--range")))
   {
     *range_flag = 1; 
	 
	 /* initialise ranges */
	 *i_r = 1;

     if (i_arg + 1 >= argc)
     {
       fprintf(stderr, "***error (ftsmooth): no argument value for option '%s'\n",
               argv[i_arg]);
       exit(INVALID_ARGUMENT_ERROR);
     }
     i_arg++;
     if (decode_ranges(lbound, ubound, i_r, argv[i_arg]) != 0)
     {
       fprintf(stderr, "***error (ftsmooth): invalid range '%s'\n", argv[i_arg]);
       exit(INVALID_ARGUMENT_ERROR);
     }
   }
/* Define delete */
   if((!strncmp(argv[i_arg], "-d", 2)) ||
	  (!strcmp(argv[i_arg], "--delete")))
   {
     *del_flag = 1;
   }

/* Help */
   if((!strncmp(argv[i_arg], "-h", 2)) ||
	  (!strcmp(argv[i_arg], "--help")))
   {
     ftsmooth_usage(stdout);
     exit(0);
   }
/* Print version information to stdout */
   if(!strcmp(argv[i_arg], "--version") || !strcmp(argv[i_arg], "-V"))
   {
     ftsmooth_info();
	 exit(0);
   }
  } /* else */
 }  /* for i_arg */

 return 0;
}

/********************************************************************
*					DECODE RANGE ARGUMENT							*
*********************************************************************/
/* read one bound; an empty string, '*' or 'i' leave it as it is */
static int decode_bound(const char *str, size_t len, double *bound)
{
  char *end;

  if ((len == 0) || ((len == 1) && (*str == '*' || *str == 'i'))) return 0;

  *bound = strtod(str, &end);
  return (end == str + len) ? 0 : -1;
}

/* subroutine to decode argv range argument into separate ranges.
   lbound and ubound must have STRSZ elements.
   Returns 0 and the number of ranges in i_r, or -1 for an invalid argument */
int decode_ranges(double *lbound, double *ubound, int *i_r, char *argv)
/* 
Encoding as follows: 
  
  '*' = no bound 
  ',' = iterator
  ':' = separator 
  
  i.e. '230:600,*:624.9' will allow any value between 230 to 600, or
        any value <= 624.9
*/
{
  size_t len, len_lower;

  for (*i_r = 0; ; argv += len + 1)
  {
    for (len = 0; (argv[len] != '\0') && (argv[len] != ','); len++) ;
    for (len_lower = 0; (len_lower < len) && (argv[len_lower] != ':'); len_lower++) ;
    if ((len_lower == len) || (*i_r >= STRSZ)) return -1;

    lbound[*i_r] = -DBL_MAX;
    ubound[*i_r] =  DBL_MAX;
    if (decode_bound(argv, len_lower, lbound + *i_r) ||
        decode_bound(argv + len_lower + 1, len - len_lower - 1, ubound + *i_r))
      return -1;

    (*i_r)++;
    if (argv[len] == '\0') return 0;
  }
}
