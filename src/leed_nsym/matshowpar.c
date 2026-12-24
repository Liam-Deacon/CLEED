/*********************************************************************
  GH/20.01.95
  matshow
    Show the elements of a matrix:

  Changes:
  
  GH/20.01.95 - Creation
  
*********************************************************************/
/**
 * @file matshowpar.c
 * @brief Matrix: print the parameters.
 */
#include <math.h>  
#include <stdio.h>

#include "mat.h"


/*======================================================================*/

/**
 * @brief Print the parameters in the header of a matrix to STDOUT (for tests).
 *
 * @param[in] M  Matrix.
 *
 * @return 1 if o.k., 0 if failed.
 *
 * @ingroup matrix_fn_io
 */
int matshowpar(mat M)
{
  
 if (matcheck(M) < 1)
 {
#ifdef ERROR
  fprintf(STDOUT," *** error (matshowpar): matrix does not exist \n");
#endif
  return(0);
 }

 fprintf(STDOUT,"(matshowpar):\n");
 fprintf(STDOUT,"\t(int) mag_no   = 0x%4x\n", M->mag_no);
 fprintf(STDOUT,"\t(int) blk_type = 0x%4x\n", M->blk_type);
 fprintf(STDOUT,"\t(int) mat_type = 0x%4x\n", M->mat_type);
 fprintf(STDOUT,"\t(int) num_type = 0x%4x\n", M->num_type);
 fprintf(STDOUT,"\t(int) rows     =   %4d\n", M->rows);
 fprintf(STDOUT,"\t(int) cols     =   %4d\n", M->cols);
 fprintf(STDOUT,"\t(real *) rel   = 0x%x\n",  (unsigned int)M->rel);
 fprintf(STDOUT,"\t(real *) iel   = 0x%x\n",  (unsigned int)M->iel);

 return(1);
}  /* end of function matshowpar */
/*======================================================================*/
