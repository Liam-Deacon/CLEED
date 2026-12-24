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
#include <sys/stat.h>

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

 if (strlen(text) < 2) return;
 key[0] = (char)tolower((unsigned char)text[0]);
 key[1] = (char)tolower((unsigned char)text[1]);

 if ( !strcmp(key, "po ") || !strcmp(key, "pb ") )
 {
  text += (text[2] == '\0') ? 2 : 3;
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
  text += (text[2] == '\0') ? 2 : 3;        /* the last line can end behind the keyword */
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

/* Does the line begin with a keyword and a colon, or is it a comment for the result file ("c: ...")? Keywords of
   all programs which read these files are known. "lx: 8", "po; Ni 0. 0. 2." and other text have no keyword. */
static inline int has_keyword(const char *line)
{
 static const char known[] = " c a1 a2 a3 b1 b2 m1 m2 pb po vr vi ve ei ef es ep it ip lm sr sm"  /* LEED programs */
                             " rm zr sz sa spn spp rft rfr"                                       /* csearch */
                             " ipt il nl uc ";                                                    /* caoi_leed, latt */
 const size_t length = strcspn(line, ": \t\r\n");
 char key[6] = " ";
 size_t i;

 if ( (length < 1) || (length > 3) || (line[length] != ':') )
  return( (tolower((unsigned char)line[0]) == 'c') );     /* a comment without colon, or with a longer word */

 for (i = 0; i < length; i++) key[i+1] = (char)tolower((unsigned char)line[i]);
 key[length+1] = ' ';
 return( strstr(known, key) != NULL );
}

/* Read one line without the blanks in front of it. Returns NULL at the end of the file. The program stops if the line
   is too long, except for comments, which are cut. */
static inline char *read_input_line(char *line, int size, FILE *file)
{
 size_t length;
 int c;

 if (fgets(line, size, file) == NULL) return(NULL);

 length = strlen(line);
 if ( (length + 1 == (size_t)size) && (line[length-1] != '\n') )
 {
  int more = 0;

  while ( ((c = getc(file)) != EOF) && (c != '\n') ) { more |= (c != '\r'); }
  if ( more && (strchr(line, '#') == NULL) && (tolower((unsigned char)line[strspn(line, " \t")]) != 'c') )
  {
   fprintf(STDERR, "*** error (read_input_line): a line has more than %d characters: %s\n", size - 1, line);
   exit(1);
  }
 }
 memmove(line, line + strspn(line, " \t"), strlen(line + strspn(line, " \t")) + 1);
 return(line);
}

/* Read the next line with a keyword, see has_keyword(), and check its numbers. */
static inline char *next_input_line(char *line, int size, FILE *file)
{
 while (read_input_line(line, size, file) != NULL)
 {
  check_input_line(line);
  if (has_keyword(line)) return(line);
 }
 return(NULL);
}

/* Give a warning for each line which no program uses because of its keyword, and for atoms in the wrong file:
   the programs use default values then, or an atom is missing. Both files can be the same. */
static inline void check_input_files(const char *bulk, const char *overlayer)
{
 const char *const names[2] = { bulk, overlayer };
 const int n_files = strcmp(bulk, overlayer) ? 2 : 1;
 char line[1024];
 int i;

 for (i = 0; i < n_files; i++)
 {
  struct stat about;
  FILE *file;

  /* a pipe can only be read once. For errors there is a message when the file is really read. */
  if ( (stat(names[i], &about) != 0) || ((about.st_mode & S_IFMT) != S_IFREG) ) continue;
  if ( (file = fopen(names[i], "r")) == NULL ) continue;
  while (read_input_line(line, (int)sizeof(line), file) != NULL)
  {
   line[strcspn(line, "\r\n")] = '\0';
   if ( (line[0] == '\0') || (line[0] == '#') ) continue;
   if (!has_keyword(line))
    fprintf(STDWAR, "* warning (check_input_files): unknown keyword in the file \"%s\", "
                    "the line is not used: %s\n", names[i], line);
   else if ( (n_files == 2) && (tolower((unsigned char)line[0]) == 'p') &&
             (tolower((unsigned char)line[1]) == (i ? 'b' : 'o')) )
    fprintf(STDWAR, "* warning (check_input_files): an atom \"%.2s:\" in the file \"%s\" of the %s "
                    "is not used: %s\n", line, names[i], i ? "overlayer" : "bulk", line);
  }
  fclose(file);
 }
}

#endif /* READ_NUMBER_H */
