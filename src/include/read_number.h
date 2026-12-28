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
#include <strings.h>

#include "gh_stddef.h"
#include "mixed_site.h"
#include "real.h"
#include "same_file.h"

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

/* Text behind the word of "vr: rundgren c0 c1 c2 c3", the potential which depends on the energy, or NULL */
static inline const char *vr_formula(const char *text)
{
 static const char word[] = "rundgren";
 const size_t length = sizeof(word) - 1;

 text += strspn(text, " \t");
 if ( (strncasecmp(text, word, length) != 0) || ((text[length] != ' ') && (text[length] != '\t')) ) return(NULL);
 return(text + length);
}

/* Check the numbers of one line of the input files for the LEED programs and the search, for example
   "ei: 70." or "po: Ni_BVH 0. 0. 1.5 dr1 0.05". Stops the program if the colon or a number is missing, or if a number
   is not complete. */
static inline void check_input_line(const char *line)
{
 /* keywords which are followed by at most one, two and three numbers */
 static const char *const keys[3] = { "ei ef es ep it ip lm ve vi vr ", "b1 b2 m1 m2 sm zr ", "a1 a2 a3 sr " };
 const char *text = line + strspn(line, " \t");
 char key[4] = "   ";
 int needed, found, most, atom;

 if (strlen(text) < 2) return;
 key[0] = (char)tolower((unsigned char)text[0]);
 key[1] = (char)tolower((unsigned char)text[1]);

 for (most = 0; (most < 3) && (strstr(keys[most], key) == NULL); most++) { ; }
 atom = !strcmp(key, "po ") || !strcmp(key, "pb ");
 if ( isalnum((unsigned char)text[2]) || (!atom && (most == 3)) ) return;       /* a word, or another keyword */

 if (text[2] != ':')
 {
  fprintf(STDERR, "*** error: the colon behind the keyword \"%.2s\" is missing: %s\n", text, line);
  exit(1);
 }
 text += 3;

 if (atom)
 {
  text += strspn(text, " \t");              /* name of the phase shifts */
  if (is_mixed_site(text))                  /* each element must have a correct line of its own */
  {
   const int n = count_elements(text, line);
   char single[1024] = "po: ";
   int k;

   for (k = 0; k < n; k++)
   {
    if ( (strlen(text) + 5 > sizeof(single)) || !write_element_line(text, n, k, single + 4, sizeof(single) - 4) )
    {
     fprintf(STDERR, "*** error: %d numbers with \"/\" and no blanks between them are needed, one for each element: %s\n", n, line);
     exit(1);
    }
    check_input_line(single);
   }
   return;
  }
  text += strcspn(text, " \t\r\n");
  needed = 3;
  found = count_numbers(&text, 3);
  if (found == 3)                           /* vibrations */
  {
   text += strspn(text, " \t");
   if ( strncmp(text, "dr1", 3) == 0 ) needed = 1;
   else if ( strncmp(text, "dmt", 3) == 0 ) needed = 2;     /* and the temperature, if there is one */
   else if ( begins_like_number(text) ) found = -1;     /* a number without keyword */
   else if ( (strncmp(text, "dr3", 3) != 0) && (strncmp(text, "nd3", 3) != 0) ) return;
   text += strcspn(text, " \t\r\n");
   if (found == 3) found = count_numbers(&text, (needed == 1) ? 1 : 3);
  }
 }
 else
 {
  const int potential = !strcmp(key, "vr ");
  const char *formula = potential ? vr_formula(text) : NULL;

  if (formula != NULL) text = formula;
  needed = (formula != NULL) ? 4 : 1;
  found = count_numbers(&text, (formula != NULL) ? 4 : most + 1);
  if ( potential && (found == needed) && begins_like_number(text + strspn(text, " \t")) )
  {
   fprintf(STDERR, "*** error: the potential is one number, or the word \"rundgren\" and four numbers. "
                   "Here is one more number: %s\n", line);
   exit(1);
  }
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

/* Does the line begin with one of the known keywords and a colon, or is it a comment ("c: ...")? */
static inline int begins_with_keyword(const char *line, const char *known)
{
 const size_t length = strcspn(line, ": \t\r\n");
 char key[6] = " ";
 size_t i;

 if ( (length < 1) || (length > 3) || (line[length] != ':') )
  return( (tolower((unsigned char)line[0]) == 'c') );     /* a comment without colon, or with a longer word */

 for (i = 0; i < length; i++) key[i+1] = (char)tolower((unsigned char)line[i]);
 key[length+1] = ' ';
 return( strstr(known, key) != NULL );
}

/* The same for the keywords of the LEED programs */
static inline int has_leed_keyword(const char *line)
{
 return( begins_with_keyword(line, " c a1 a2 a3 b1 b2 m1 m2 pb po vr vi ve ei ef es ep it ip lm sr sm ") );
}

/* The same for the keywords of all programs which read these files. "lx: 8", "po; Ni 0. 0. 2." and other text have no
   keyword. */
static inline int has_keyword(const char *line)
{
 return( has_leed_keyword(line) ||
         begins_with_keyword(line, " rm zr sz sa spn spp rft rfr"         /* csearch */
                                   " ipt il nl uc ") );                   /* caoi_leed, latt */
}

/* Read one line without the blanks in front of it. Returns NULL at the end of the file. The program stops if the line
   is too long. Only blanks and comments at the end are cut, and "spp:", which only csearch uses (with longer lines). */
static inline char *read_input_line(char *line, int size, FILE *file)
{
 size_t length;
 int c;

 do { c = getc(file); } while ( (c == ' ') || (c == '\t') );
 if (c == EOF) return(NULL);
 ungetc(c, file);
 if (fgets(line, size, file) == NULL) return(NULL);

 length = strlen(line);
 if ( (length + 1 == (size_t)size) && (line[length-1] != '\n') )
 {
  int first = ' ';                          /* first character of the rest which is no blank */

  while ( ((c = getc(file)) != EOF) && (c != '\n') ) { if (isspace(first)) first = c; }
  const char *comment = strncasecmp(line, "spp:", 4) ? "#" : "#!;";

  if ( !isspace(first) && (strchr(comment, first) == NULL) && (strpbrk(line, comment) == NULL) &&
       (tolower((unsigned char)line[0]) != 'c') &&
       ((size > 256) || (strncasecmp(line, "spp:", 4) != 0)) )
  {
   fprintf(STDERR, "*** error (read_input_line): a line has more than %d characters: %s\n", size - 1, line);
   exit(1);
  }
 }
 return(line);
}

/* Give a warning if no program uses this line because of its keyword. */
static inline void check_keyword(const char *line, const char *name)
{
 const int length = (int)strcspn(line, "\r\n");

 if ( (length > 0) && (line[0] != '#') && !has_keyword(line) )
  fprintf(STDWAR, "* warning (check_input_files): unknown keyword in the file \"%s\", "
                  "the line is not used: %.*s\n", name, length, line);
}

/* Can check_input_files() read this file before the programs do it? A pipe can only be read once, and all programs
   which read "/dev/stdin" can share one position in the file. */
static inline int can_read_twice(const char *name)
{
 struct stat about;

 return( (strncmp(name, "/dev/", 5) != 0) && (stat(name, &about) == 0) && ((about.st_mode & S_IFMT) == S_IFREG) );
}

/* Read the next line with a keyword, see has_keyword(), and check its numbers. */
static inline char *next_input_line(char *line, int size, FILE *file, const char *name)
{
 const int warn = !can_read_twice(name);

 while (read_input_line(line, size, file) != NULL)
 {
  check_input_line(line);
  if (has_keyword(line)) return(line);
  if (warn) check_keyword(line, name);
 }
 return(NULL);
}

/* Does no program use this keyword in the bulk file (overlayer = 0) or in the overlayer file (1), because all of them
   read it from the other one? "a3:" is not in the list, because latt needs it in the overlayer file. */
static inline int is_in_wrong_file(const char *line, int overlayer)
{
 static const char *const keys[2] = { " po ", " pb ei ef es ep lm ve vi vr " };
 char key[5] = "    ";

 if ( (strlen(line) < 3) || (line[2] != ':') ) return(0);
 key[1] = (char)tolower((unsigned char)line[0]);
 key[2] = (char)tolower((unsigned char)line[1]);
 return( strstr(keys[overlayer], key) != NULL );
}

/* Give a warning for each line which no program uses because of its keyword, or because it is in the wrong file:
   the programs use default values then, or an atom is missing. Both files can be the same.
   size: of the buffer for one line in the program, at most 1024 */
static inline void check_input_files(const char *bulk, const char *overlayer, int size)
{
 const char *const names[2] = { bulk, overlayer };
 const int n_files = (!strcmp(bulk, overlayer) || same_file(bulk, overlayer)) ? 1 : 2;
 char line[1024];
 int i;

 for (i = 0; i < n_files; i++)
 {
  FILE *file = can_read_twice(names[i]) ? fopen(names[i], "r") : NULL;

  if (file == NULL) continue;               /* there is an error message when the program reads the file */
  while (read_input_line(line, size, file) != NULL)
  {
   check_keyword(line, names[i]);
   if ( (n_files == 2) && is_in_wrong_file(line, i) )
    fprintf(STDWAR, "* warning (check_input_files): %s \"%.2s:\" in the file \"%s\" of the %s "
                    "is not used: %.*s\n",
            (tolower((unsigned char)line[0]) == 'p') ? "an atom" : "the keyword", line, names[i],
            i ? "overlayer" : "bulk", (int)strcspn(line, "\r\n"), line);
  }
  fclose(file);
 }
}

#endif /* READ_NUMBER_H */
