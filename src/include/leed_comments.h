/*********************************************************************
  leed_comments.h

  Private helper shared by the bulk and overlayer parameter readers.
*********************************************************************/

#ifndef LEED_COMMENTS_H
#define LEED_COMMENTS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*********************************************************************
  Append "(filename): text" to a NULL terminated list of comments.

  INPUT

   p_comments - pointer to the list; (*p_comments)[n_com] must be NULL.
   n_com      - number of comments already stored.
   filename   - name of the input file.
   line       - input line starting at the identifier 'c'. The text
                starts two characters later; it is empty if the line
                is shorter than that.

  RETURN VALUES

    0 if ok.
   -1 if out of memory (the list is still valid and NULL terminated).
*********************************************************************/
static int leed_comment_add(char ***p_comments, int n_com,
                            const char *filename, const char *line)
{
const char *text;
char **list;

 text = (strlen(line) > 2) ? line + 2 : "";

 list = (char **)realloc(*p_comments, ((size_t)n_com + 2) * sizeof(char *));
 if(list == NULL) return(-1);
 *p_comments = list;

/* sizeof("(): ") includes the terminating '\0' */
 list[n_com] = (char *)malloc(strlen(filename) + strlen(text) + sizeof("(): "));
 if(list[n_com] == NULL) return(-1);
 list[n_com+1] = NULL;

 sprintf(list[n_com], "(%s): %s", filename, text);

 return(0);
}

#endif /* LEED_COMMENTS_H */
