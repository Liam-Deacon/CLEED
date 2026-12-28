/*********************************************************************
  Mixed sites: several elements in a random arrangement on the sites of one structure

  The name of the atoms has the elements and their concentrations, for example

    po: Cu_BVH*0.3+Ni_BVH*0.7 0. 0. 6.09 dr1 0.05/0.06

  The numbers behind the keyword of the vibrations can be different for each element, with "/" between them (a comma would
  look like the decimal comma of some languages). "vacancy" is an empty site.
*********************************************************************/
#ifndef MIXED_SITE_H
#define MIXED_SITE_H

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gh_stddef.h"
#include "real.h"

#define VACANCY "vacancy"

typedef struct
{
 const char *name;           /* begin of the name in the line */
 int length;                 /* length of the name */
 double part;                /* concentration */
} mixed_element_t;

/* Does the name at text describe a mixed site? */
static inline int is_mixed_site(const char *text)
{
 return( text[strcspn(text, "* \t\r\n")] == '*' );
}

static inline int is_vacancy(const mixed_element_t *element)
{
 return( (element->length == (int)strlen(VACANCY)) && !strncmp(element->name, VACANCY, strlen(VACANCY)) );
}

/* Read one element of a mixed site. Returns the position behind it ("+", a blank, or the end), or NULL if the text is
   wrong. */
static inline const char *read_element(const char *text, mixed_element_t *element)
{
 const size_t length = strcspn(text, "* \t\r\n");
 const char *number = text + length + 1;
 char *end;

 if ( (length == 0) || (text[length] != '*') ) return(NULL);
 if ( strspn(number, "0123456789.") == 0 ) return(NULL);         /* also no sign and no blank */
 element->name = text;
 element->length = (int)length;
 element->part = strtod(number, &end);
 if ( (end == number) || (strchr("+ \t\r\n", *end) == NULL) ) return(NULL);
 return(end);
}

/* Number of the elements of a mixed site. Stops the program if the text or the sum of the concentrations is wrong.
   text: begin of the name, line: for the message */
static inline int count_elements(const char *text, const char *line)
{
 mixed_element_t element;
 double sum = 0.;
 int n = 0;

 do
 {
  text = read_element(text, &element);
  if (text == NULL)
  {
   fprintf(STDERR, "*** error: a mixed site needs its elements and concentrations in the form Cu_BVH*0.3+Ni_BVH*0.7, "
                   "without blanks: %s\n", line);
   exit(1);
  }
  sum += element.part;
  n++;
 } while (*text++ == '+');

 if ( !(fabs(sum - 1.) <= 1.000001e-6) )                          /* 3 * 0.333333 is allowed */
 {
  fprintf(STDERR, "*** error: the concentrations of a mixed site must have the sum 1, not %.8g: %s\n", sum, line);
  exit(1);
 }
 return(n);
}

/* Write the line of an ordinary atom which only has element number k (from 0) of a mixed site with n elements, for
   example "Cu_BVH 0. 0. 6.09 dr1 0.05". text: the line from the name on, size: of the memory for the new line, more than
   the length of text. Returns 0 if there are numbers with "/" between them, but not n. */
static inline int write_element_line(const char *text, int n, int k, char *single, size_t size)
{
 mixed_element_t element = { text, 0, 0. };
 const char *next = text;
 size_t used;
 int i, vibrations = 0;

 for (i = 0; i <= k; i++) next = read_element((i == 0) ? text : next + 1, &element);
 used = (size_t)snprintf(single, size, "%.*s", element.length, element.name);

 for (text += strcspn(text, " \t\r\n#"); ; )
 {
  size_t length;

  text += strspn(text, " \t\r\n");
  length = strcspn(text, " \t\r\n#");
  next = text + length;
  if (length == 0) return(1);                                    /* the end, or a comment */
  if (vibrations)
  {
   int slashes = 0;

   if ( (*text != '/') && !isdigit((unsigned char)text[strspn(text, "+-.")]) ) return(1);
   for (i = 0; i < (int)length; i++) slashes += (text[i] == '/');
   if ( (slashes != 0) && (slashes != n - 1) ) return(0);
   for (i = 0; (slashes != 0) && (i < k); i++) text += strcspn(text, "/") + 1;
   length = strcspn(text, "/ \t\r\n#");
   if (length == 0) return(0);                                   /* a blank beside "/" */
  }
  else if (isalpha((unsigned char)*text)) vibrations = 1;        /* dr1, dr3, nd3 or dmt */
  used += (size_t)snprintf(single + used, size - used, " %.*s", (int)length, text);
  text = next;
 }
}

#endif /* MIXED_SITE_H */
