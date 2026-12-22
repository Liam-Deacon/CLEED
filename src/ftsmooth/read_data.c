/*********************************************************************
LD/24.04.14
                        FTSMOOTH_READ_DATA

  file contains functions:

  read_data (24.04.14)
     read input x,y data
  
Changes:

*********************************************************************/

#include "ftsmooth.h"


/****************************************************************
*							READ DATA							*
*****************************************************************/
/* subroutine to read input data stream */
int read_data(FILE *in_stream, 
	  FILE *out_stream, double **p_x, double **p_fx)
{
  int i_x;
  int N;     /* array max size */
  double *x, *fx;

  N = STRSZ; /* 128 elements is (semi-)sensible amount for LEED-IV datasets */
  x  = (double *) malloc(N * sizeof(double));
  fx = (double *) malloc(N * sizeof(double));
  
  for (i_x = 0; (x != NULL) && (fx != NULL) &&
                (fgets(line_buffer, STRSZ, in_stream) != NULL); )
  {
  
    /* Lines beginning with '#' are interpreted as comments */
    if (line_buffer[0] == '#') fprintf(out_stream,"%s", line_buffer);
    else if (sscanf(line_buffer,"%le %le", x+i_x, fx+i_x) == 2)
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
