/*********************************************************************
  Numbers of input files

  sscanf and strtod stop at the first character which they do not know, without an error:
  "1.d-4" from a Fortran program is read as 1. The functions of this file only accept
  complete numbers.
*********************************************************************/
#ifndef READ_NUMBER_H
#define READ_NUMBER_H

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gh_stddef.h"
#include "real.h"

/* Read the number behind the blanks at text. One of the characters of "followers", or the end of the text,
   must follow. Returns the position behind the number, or NULL if there is no such number. */
static inline const char *read_number(const char *text, const char *followers, real *value)
{
 char *end;
 double number;

 text += strspn(text, " \t");
 number = strtod(text, &end);
 if ((end == text) || (strchr(followers, *end) == NULL)) return(NULL);
 /* no hexadecimal numbers, "inf" and "nan" */
 if (strspn(text, "+-.0123456789eE") < (size_t)(end - text)) return(NULL);
 if (!(fabs(number) <= 1.e30)) return(NULL);

 *value = (real)number;
 return(end);
}

/* Does the text begin like a number? */
static inline int begins_like_number(const char *text)
{
 return( isdigit((unsigned char)text[strspn(text, "+-.")]) );
}

/* Read up to n numbers at *text. Returns how many, or -1 if one of them is not complete. */
static inline int count_numbers(const char **text, int n)
{
 int i;
 real value;

 for (i = 0; i < n; i++)
 {
  const char *next = read_number(*text, " \t\r\n+-#", &value);
  if (next == NULL)
  {
   *text += strspn(*text, " \t");
   return( begins_like_number(*text) ? -1 : i );
  }
  *text = next;
 }
 return(n);
}

/* Check the numbers of one line of the input files for the LEED programs and the search, for example
   "ei: 70." or "po: Ni_BVH 0. 0. 1.5 dr1 0.05". Stops the program if a number is missing or not complete. */
static inline void check_input_line(const char *line)
{
 /* keywords which are followed by at most one, two and three numbers */
 static const char *const keys[3] = { "ei ef es ep it ip lm ve vi vr ", "b1 b2 m1 m2 sm zr ", "a1 a2 a3 sr " };
 const char *text = line + strspn(line, " \t");
 char key[4] = "   ";
 int needed, found, most;

 if (strlen(text) < 3) return;
 key[0] = (char)tolower((unsigned char)text[0]);
 key[1] = (char)tolower((unsigned char)text[1]);

 if ( !strcmp(key, "po ") || !strcmp(key, "pb ") )
 {
  text += 3;
  text += strspn(text, " \t");              /* name of the phase shifts */
  text += strcspn(text, " \t\r\n");
  needed = 3;
  found = count_numbers(&text, 3);
  if (found == 3)                           /* vibrations */
  {
   text += strspn(text, " \t");
   if ( !strncmp(text, "dr1", 3) ) needed = 1;
   else if ( !strncmp(text, "dmt", 3) ) needed = 2;     /* and the temperature, if there is one */
   else if ( begins_like_number(text) ) found = -1;     /* a number without keyword */
   else if ( strncmp(text, "dr3", 3) && strncmp(text, "nd3", 3) ) return;
   text += strcspn(text, " \t\r\n");
   if (found == 3) found = count_numbers(&text, (needed == 1) ? 1 : 3);
  }
 }
 else
 {
  if (isalnum((unsigned char)text[2])) return;          /* a word */
  text += 3;
  for (most = 0; (most < 3) && (strstr(keys[most], key) == NULL); most++) { ; }
  if (most == 3) return;
  needed = 1;
  found = count_numbers(&text, most + 1);
 }

 if (found < needed)
 {
#ifdef ERROR
  fprintf(STDERR,
    "*** error: a number is missing or not complete (for example 1.d-4 or 0,1 instead of 1.e-4 or 0.1): %s\n",
    line);
#endif
  exit(1);
 }
}

/* Give a warning for a line like "lx: 8" or "pp: Ni 0. 0. 2." with an unknown keyword. The programs use the
   default value then, or an atom is missing. Keywords of all programs which read these files are known. */
static inline void check_keyword(const char *line, const char *file)
{
 static const char known[] = " a1 a2 a3 b1 b2 m1 m2 pb po vr vi ve ei ef es ep it ip lm sr sm"  /* LEED programs */
                             " rm zr sz sa spn spp rft rfr"                                     /* csearch */
                             " ipt il nl uc ";                                                  /* caoi_leed, latt */
 const char *text = line + strspn(line, " \t");
 const size_t length = strcspn(text, ": \t\r\n");
 char key[6] = " ";
 size_t i;

 /* comments, and lines without a short word and a colon */
 if ( (text[0] == '#') || (tolower((unsigned char)text[0]) == 'c') ) return;
 if ( (length < 1) || (length > 3) || (text[length] != ':') ) return;

 for (i = 0; i < length; i++) key[i+1] = (char)tolower((unsigned char)text[i]);
 key[length+1] = ' ';
#ifdef WARNING
 if (strstr(known, key) == NULL)
  fprintf(STDWAR, "* warning (check_keyword): the keyword \"%.*s:\" in the file \"%s\" is unknown, "
                  "the line is not used\n", (int)length, text, file);
#endif
}

#endif /* READ_NUMBER_H */
