/*********************************************************************
  GH/08.06.94

 int matfree( mat M )
     Free the memory allocated for a matrix

 Changes:
  
 GH/26.08.94 - Remove MAT_ERROR
*********************************************************************/
/**
 * @file matfree.c
 * @brief Matrix: free the memory.
 */
#include <malloc.h>
#include "mat.h"

/**
 * @brief Free the memory of a matrix (elements and header).
 *
 * The pointer has no valid value afterwards.
 *
 * @param[in] M  Matrix.
 *
 * @return 1 if o.k., 0 if @p M is NULL or not a matrix.
 *
 * @ingroup matrix_fn_basic
 */
int matfree( mat M )
{
/* 
  check input matrix
*/
 if ( matcheck(M) < 1)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matfree): improper input \n");
#endif
   return(0);
 }

 if (M->rel != NULL) free(M->rel);
 if (M->iel != NULL) free(M->iel);

 free(M);
 return(1);

}  /* end of function matfree */
