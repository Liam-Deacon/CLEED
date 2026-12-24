/*********************************************************************
LD/24.04.14
                        FTSMOOTH_READ_DATA

  file contains functions:

  read_data (24.04.14)
     read input x,y data
  
Changes:

*********************************************************************/

#include "ftsmooth.h"


/* Read a line of any length without its end into buffer (size *size), which
   is enlarged when necessary. At the end of the file the buffer is released
   and NULL returned. */
static char *read_line(FILE *in_stream, char *buffer, size_t *size)
{
  size_t n = 0;
  int c;

  do
  {
    if (n + 1 > *size)
    {
      *size = 2 * (*size) + STRSZ;
      buffer = (char *) realloc(buffer, *size);
      if (buffer == NULL)
      {
        fprintf(stderr, "***error (ftsmooth): allocation error\n");
        exit(1);
      }
    }
    c = fgetc(in_stream);
    buffer[n] = ((c == EOF) || (c == '\n')) ? '\0' : (char) c;
    n ++;
  }
  while ( (c != EOF) && (c != '\n') );

  if ( (c == EOF) && (n == 1) )
  {
    free(buffer);
    return NULL;
  }
  return buffer;
}

/****************************************************************
*							READ DATA							*
*****************************************************************/
/* subroutine to read input data stream */
int read_data(FILE *in_stream, 
	  FILE *out_stream, double **p_x, double **p_fx)
{
  int i_x;
  int N;     /* array max size */
  char *line = NULL;
  size_t size = 0;
  double *x, *fx;

  N = STRSZ; /* 128 elements is (semi-)sensible amount for LEED-IV datasets */
  x  = (double *) malloc(N * sizeof(double));
  fx = (double *) malloc(N * sizeof(double));
  
  for (i_x = 0; (x != NULL) && (fx != NULL) &&
                ((line = read_line(in_stream, line, &size)) != NULL); )
  {
  
    /* Lines beginning with '#' are interpreted as comments */
    if (line[0] == '#') fprintf(out_stream,"%s\n", line);
    else if (sscanf(line,"%le %le", x+i_x, fx+i_x) == 2)
    {
      i_x ++;
      if(i_x >= N)
      {
        /* efficiently realloc N*2 amount of memory */
        N*=2;
        x =  (double *) realloc(x, N*sizeof(double));
        fx = (double *) realloc(fx, N*sizeof(double));
      }
    }
  }  /* for */

  if ((x == NULL) || (fx == NULL))
  {
    fprintf(stderr, "***error (ftsmooth): allocation error\n");
    exit(1);
  }

  *p_x  = x;
  *p_fx = fx;
  return i_x;
}
