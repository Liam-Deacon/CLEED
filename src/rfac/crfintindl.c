/********************************************************************
GH/30.08.97

Changes:
GH/29.09.92 - Creation
GH/30.08.95 - Adaption to CRFAC
GH/30.08.97 - type = void
********************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "crfac.h"       /* rf specific definitions */

/* read a number behind blanks. Returns 0 if there is none. */
static int read_number(const char **text, real *value)
{
 const char *start = *text;
 char *end;

 while (*start == ' ') start++;
 *value = (real)strtod(start, &end);
 /* no "inf", "nan" and hexadecimal numbers */
 if ((end == start) || (strspn(start, "+-.0123456789eE") < (size_t)(end - start))) return(0);
 *text = end;
 return(1);
}

/* skip blanks and the character c. Returns 0 if there is another character. */
static int read_char(const char **text, char c)
{
 while (**text == ' ') (*text)++;
 if (**text != c) return(0);
 (*text)++;
 return(1);
}

int cr_intindl( char *command_line, struct rfspot *beam, int n_beam)

/********************************************************************

interpreter for averaging different beams from theoretical input
file.
A scaling factor will be assigned to beams which should be averaged 
(scaling factor : beam.f_val1).

Syntax:
   {<scale>*}(<index1>,<index2>){*<scale>} {+/- ... }

Blanks are allowed everywhere except in numbers.

input: command_line,
       *beam list of beam indices from input file
       n_beams  number of beams

output: beam.f_val1: scaling factor for averging over beams.
	Can be 0 (ignore) or a number.

return value: number of beams of the command line which are in the list,
              -1 if the command line does not have this syntax.

********************************************************************/
{
int j,k;
int n_found = 0;
const char *text = command_line;

real index1, index2;
real scale, factor;
real distance, nearest;

/*
 reset all scaling factors in list beam
*/
 for (j=0; j < n_beam; j++)
 {
  (beam+j)->f_val1 = 0.;
 }

/* sign of the first beam */
 scale = 1.0;
 if (read_char(&text, '-')) scale = -1.0;
 else read_char(&text, '+');

 for (;;)
 {
/* scale factor in front of the beam, indices, scale factor behind the beam */
  if (read_number(&text, &factor))
  {
   scale *= factor;
   if (!read_char(&text, '*')) return(-1);
  }
  if (!read_char(&text, '(') || !read_number(&text, &index1) ||
      !read_char(&text, ',') || !read_number(&text, &index2) ||
      !read_char(&text, ')')) return(-1);
  if (read_char(&text, '*'))
  {
   if (!read_number(&text, &factor)) return(-1);
   scale *= factor;
  }

/* the nearest beam within the tolerance */
  j = n_beam;
  nearest = IND_TOLERANCE;
  for (k=0; k < n_beam; k++)
  {
   distance = R_fabs( (beam+k)->index1 - index1) + R_fabs( (beam+k)->index2 - index2);
   if( (distance < nearest) || ((distance <= nearest) && (j == n_beam)) )
   {
    nearest = distance;
    j = k;
   }
  }

  if (j < n_beam)
  {
   (beam+j)->f_val1 += scale;
   n_found ++;
#ifdef PRINT  /* control output, if required */
   printf(">rf_intindl: beam:(%5.2f,%5.2f) scale: %5.2f\n",
	  (beam+j)->index1, (beam+j)->index2, (beam+j)->f_val1);
#endif
  }
  else
   printf(">rf_intindl: Could not find (%5.2f,%5.2f) in input file\n",
	     index1, index2);

/* sign of the next beam, or the end */
  if (read_char(&text, '+')) scale = 1.0;
  else if (read_char(&text, '-')) scale = -1.0;
  else break;
 }

 return( (*text == '\0') ? n_found : -1 );   /* read_char has skipped the blanks */
}
