/*********************************************************************
GH/15.08.95

 file contains function:

  struct crivcur *cr_input( char *ctr_file, char *the_file, const char *out_file,
                            const char *iv_file)

 Read all inputs from theoretical and experimental data files

Changes:

 GH/25.09.92
 GH/26.10.92 - change control output
 GH/16.12.92 - allocaton of cur_list by calloc instead of malloc
 GH/11.08.95 - Creation (copy from rfinput.c)
 GH/15.08.95 - Include the_file in parameter list.
 WB/05.10.98 - cur_list[i_cur -1].group_id = I_END_OF_LIST;
 
*********************************************************************/

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cleed_string.h"
#include "crfac.h"
#include "read_number.h"
#include "same_file.h"

/*
#define CONTROL
#define CONTROL_X
*/

#define ERROR

static void check_one_output(const char *out_file, const char *in_file)
{
 if((out_file == NULL) || !same_file(out_file, in_file)) return;
#ifdef ERROR
 fprintf(STDERR,"*** error (cr_input): the output file \"%s\" is also the input file \"%s\"\n", out_file, in_file);
#endif
 exit(1);
}

/* Stop if the file for the output, or one of the files of the option -w for n_cur curves, is also this input file */
static void check_output(const char *out_file, const char *iv_file, int n_cur, const char *in_file)
{
 char name[STRSZ];
 int i;

 check_one_output(out_file, in_file);
 for(i = 0; (iv_file != NULL) && (i < n_cur); i++)
 {
   cr_format_iv_filename(name, sizeof(name), iv_file, i, 't');
   check_one_output(name, in_file);
   cr_format_iv_filename(name, sizeof(name), iv_file, i, 'e');
   check_one_output(name, in_file);
 }
}

struct crivcur *cr_input( char *ctr_file, char *the_file, const char *out_file, const char *iv_file, int keep_lost)

/*

General input routine:

Read all inputs from theoretical and experimental data files according
to commands given in the control file (input, see command line).
The program stops if out_file, the file for the output (or NULL), or one of
the files iv_file.01e, iv_file.01t, ... for the curves (or NULL) is one of them.
The following symbols can be used to specify the files to be read
from:
	e0: energy of beam appearance.
	ef: experimental input file (format: <energy> <intensity>).
       (ei: spots used from current experimental input file.)
        ti: spots used from current theoretical input file.
	id: group ID
	wt: relative weight in R factor calculation.

A sample control file is shown below. Three experimental files
(Ru001cl.iv1-3) are compared with the corresponding beams from the
theoretical input file (rucl3.res) specified by their beam indices.

--- Begin of File ---
#  Clean Ru(001) surface
# (control file for R factor program RFAC)
#
#  ef=<experimental input file>
#  ti=<corresponding indices in theoretical input file>
#  id=<group ID>
#  : = separator
ef=/usr/leed/RU001/Ru001cl.iv1:ti=(-1.,1.)+(1.,-1.):id=11:wt=1.
ef=/usr/leed/RU001/Ru001cl.iv2:ti=(-1.,2.)         :id=12:wt=1.
ef=/usr/leed/RU001/Ru001cl.iv3:ti=(-2.,2.)+(2.,-2.):id=11:wt=1.
--- End of File ---

If a beam has no calculated intensities, its curve is left out with a warning. If it is
not in the_file at all, the program stops. With keep_lost both are curves without
theoretical points (the_leng = 0).

return value: pointer to a list of IV curves (struct crivcur *cur_list).
              This list is terminated by the value I_END_OF_LIST in 
	      cur_list[i+1].group_id.
*/

{

int i, j, len;
int n_cur, i_cur;
long offs;

struct crivcur *cur_list;   /* list of IV curves */
char *ctr_buffer;           /* buffer for control file */
char *the_buffer;           /* buffer for theoretical input file */
char line_buffer[STRSZ],    /* buffer for a single command line */
     exp_file[STRSZ],       /* name of experimental input file */ 
     index_list[STRSZ];     /* command line for averaging theoretical
			       indices */

/*********************************************************************
 Copy theoretical input file to the_buffer
 first free previously allocated memory.
*********************************************************************/

#ifdef CONTROL
 fprintf(STDCTR,"(cr_input): read theoretical data from \"%s\"\n", the_file);
#endif
 the_buffer = file2buffer(the_file);
 

/*********************************************************************
 Copy control file to ctr_buffer
 count lines without comments (i.e. number of IV curves to compare)
 allocate memory for IV curves
*********************************************************************/

#ifdef CONTROL
 fprintf(STDCTR,"(cr_input): read control data from \"%s\"\n", ctr_file);
#endif
 ctr_buffer = file2buffer(ctr_file);
 if ((the_buffer == NULL) || (ctr_buffer == NULL))
 {
#ifdef ERROR
   fprintf(STDERR,"*** error (cr_input): could not read \"%s\"\n",
           (ctr_buffer == NULL) ? ctr_file : the_file);
#endif
   exit(1);
 }

 n_cur = rf_nclines(ctr_buffer) ;
#ifdef CONTROL_X
 fprintf(STDCTR,"(cr_input): n_cur = %d\n", n_cur);
#endif
 if (n_cur < 1)
 {
#ifdef ERROR
   fprintf(STDERR,"*** error (cr_input): no IV curves in \"%s\"\n", ctr_file);
#endif
   exit(1);
 }
 check_output(out_file, iv_file, n_cur, the_file);
 check_output(out_file, iv_file, n_cur, ctr_file);

 /* one more element for the termination */
 cur_list = (struct crivcur *) calloc(n_cur + 1, sizeof(struct crivcur));
 if (cur_list == NULL)
 {
#ifdef ERROR
   fprintf(STDERR,"*** error (cr_input): allocation error (cur_list)\n");
#endif
   exit(1);
 }

/*********************************************************************
 Scan through control file.
 read IV curves.
*********************************************************************/

 i_cur = 0;
 offs = 0;
 cur_list[i_cur].exp_list = NULL;
 cur_list[i_cur].the_list = NULL;

 while ((len = bgets(ctr_buffer, offs, STRSZ, line_buffer)) > -1)
 {
   /* initialise variables */
   exp_file[0] = '\0';
   index_list[0] = '\0';
   cur_list[i_cur].eng_0 = 0.;
   cur_list[i_cur].group_id = DEFAULT_GROUP_ID;
   cur_list[i_cur].weight = 1.;

   /* exclude comments and blank lines */
   if ((line_buffer[0] != '#') && !rf_blank(line_buffer))
   {
     /* has bgets cut off the end of the line? */
     i = offs + (long)cleed_strnlen(line_buffer, STRSZ);
     if ((ctr_buffer[i] != '\n') && (ctr_buffer[i] != '\r') && (ctr_buffer[i] != '\0'))
     {
       #ifdef ERROR
       fprintf(STDERR,
         "*** error (cr_input): control file line is too long (max. %d): %s\n",
         STRSZ-1, line_buffer);
       #endif
       exit(1);
     }
     for (i=0; i < (long)cleed_strnlen(line_buffer, STRSZ); i++)
     {
       if (line_buffer[i] == '#') break;     /* comment */

/* ef: experimental input file */
       if ( !strncmp("ef=", line_buffer+i, 3) )
       {
         i+=3;
         while(line_buffer[i] == ' ') i++;
         for(j=0; (line_buffer[i] != '\0') && /* note the ' ' removed */
                   (line_buffer[i] != ':'); j++, i++) 
         { exp_file[j] = line_buffer[i]; }
         exp_file[j] = '\0';
         check_output(out_file, iv_file, n_cur, exp_file);
         
  /* 
     Read experimental IV curve from file and store to exp_list.  
  */
         cur_list[i_cur].exp_list = cr_rdexpt(cur_list+i_cur, exp_file); 
         free(cur_list[i_cur].exp_file);
         cur_list[i_cur].exp_file = (char *)malloc(strlen(exp_file) + 1);
         if (cur_list[i_cur].exp_file == NULL)
         {
#ifdef ERROR
           fprintf(STDERR,"*** error (cr_input): allocation error (exp_file)\n");
#endif
           exit(1);
         }
         strcpy(cur_list[i_cur].exp_file, exp_file);
         
       }/* if "ef=" */

/* ti: index list (read theoretical data from file) */
       if ( !strncmp("ti=", line_buffer+i, 3) )
       {
         i+=3;
         for(j=0; (line_buffer[i] != '\0') && (line_buffer[i] != ':'); j++, i++)
         {
           /* the list goes on behind blanks, but not with a comment or the next keyword, e.g. "wt=" */
           if (strchr(" \t#", line_buffer[i]) &&
               (line_buffer[i + strspn(line_buffer+i, " \t")] == '#' ||
                (strlen(line_buffer+i) > 3 && line_buffer[i+3] == '='))) break;
           index_list[j] = line_buffer[i];
         }
         index_list[j] = '\0';
  
         cur_list[i_cur].the_list =
             cr_rdcleed(cur_list+i_cur, /* IV curve structure */
                        the_buffer,     /* theoretical input */
                        index_list,     /* control list for beam average */
                        keep_lost);
    /*
       If the energy of appearance is not specified, use first energy
       in the theoretical file.
    */
         if ( IS_EQUAL_REAL(cur_list[i_cur].eng_0, 0.))
         {  cur_list[i_cur].eng_0 = cur_list[i_cur].the_first_eng; }
         if (line_buffer[i] == '#') break;
       }/* if "ti=" */

/* id: group ID */
       if ( !strncmp("id=", line_buffer+i, 3) )
       {
         i+=3;
         long id;
         char *end;
         errno = 0;                          /* the range of int, without the end mark of the list */
         id = strtol(line_buffer+i, &end, 10);
         if ((end == line_buffer+i) || (strchr(" \t:#", *end) == NULL) || (errno == ERANGE) ||
             (id < INT_MIN) || (id > INT_MAX) || (id == I_END_OF_LIST))
         {
#ifdef ERROR
           fprintf(STDERR, "*** error (cr_input): an integer number is expected behind \"id=\": %s\n", line_buffer);
#endif
           exit(1);
         }
         cur_list[i_cur].group_id = (int)id;
       }/* if "id=" */

/* wt: relative weight in R-factor average */
       if ( !strncmp("wt=", line_buffer+i, 3) )
       {
         i+=3;
         if ((read_number(line_buffer+i, " \t:#", &(cur_list[i_cur].weight)) == NULL) || (cur_list[i_cur].weight < 0.))
         {
#ifdef ERROR
           fprintf(STDERR, "*** error (cr_input): a number is expected behind \"wt=\", not a negative one: %s\n", line_buffer);
#endif
           exit(1);
         }
       }/* if "id=" */

/* e0: energy of beam appearence */
       if ( !strncmp("e0=", line_buffer+i, 3) )
       {
         i+=3;
         if (read_number(line_buffer+i, " \t:#", &(cur_list[i_cur].eng_0)) == NULL)
         {
#ifdef ERROR
           fprintf(STDERR, "*** error (cr_input): a number is expected behind \"e0=\": %s\n", line_buffer);
#endif
           exit(1);
         }
       }/* if "e0=" */


     } /* for i: scan through line_buffer */

/*
  END OF LINE:
  increment i_cur and reset lists;
*/
#ifdef CONTROL
     fprintf(STDCTR,
     "(cr_input) %d: ti: %s, ef: %s, e0: %.1f id: %d, wt: %.1f, \n", 
      i_cur, index_list, exp_file,
      cur_list[i_cur].eng_0, cur_list[i_cur].group_id,
      cur_list[i_cur].weight);
#endif
     if ((cur_list[i_cur].the_list == NULL) && (index_list[0] != '\0'))
     {
#ifdef WARNING
       fprintf(STDWAR,"* warning (cr_input): curve is ignored: %s\n", line_buffer);
#endif
       free(cur_list[i_cur].exp_list);
       cur_list[i_cur].exp_list = NULL;
       offs += (long)len;
       continue;
     }
     if ((cur_list[i_cur].exp_list == NULL) || (cur_list[i_cur].the_list == NULL))
     {
#ifdef ERROR
       fprintf(STDERR,"*** error (cr_input): \"ef=\" or \"ti=\" missing in \"%s\"\n",
               line_buffer);
#endif
       exit(1);
     }
     i_cur ++;
     cur_list[i_cur].exp_list = NULL;
     cur_list[i_cur].the_list = NULL;

   } /* if != '#' (no comment) */

/* increment offset in ctr_buffer */
   offs += (long)len;
 }  /* while: scan through control file */


 if (i_cur < 1)
 {
#ifdef ERROR
   fprintf(STDERR,"*** error (cr_input): no IV curve in \"%s\" can be used\n", ctr_file);
#endif
   exit(1);
 }

 cur_list[i_cur].group_id = I_END_OF_LIST;

/*
 free previously allocated memory.
 return.
*/
 free(the_buffer);
 free(ctr_buffer);
 return(cur_list);
}   /* end of function */
