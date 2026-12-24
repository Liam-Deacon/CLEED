/*********************************************************************
  GH/20.01.95
  
  matarrfree 
     free a complete array of matrices.

  Changes:
  
  GH/20.01.95 - Create

*********************************************************************/
/**
 * @file matarrfree.c
 * @brief Matrix: free an array of matrices.
 */

#include <stdio.h>
#include <stdlib.h>
#include "mat.h"


/*======================================================================*/
/*======================================================================*/

/**
 * @brief Free an array of matrices which was created by matarralloc().
 *
 * @param[in] M  Array of matrices. Its last element has the block type BLK_END.
 *
 * @return 1 if o.k., 0 if @p M is not a matrix.
 *
 * @warning Not used by the programs. The function calls matfree() for each matrix of
 *          the array, which also frees the header. But only the first header is the
 *          start of a block of memory.
 *
 * @ingroup matrix_fn_basic
 */
int matarrfree(mat M)
{
int i_mat;

/*********************************************************************
  Check the validity of the pointer M
*********************************************************************/
 
 if ( matcheck(M) < 1)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matarrfree): improper input \n");
#endif
   return(0);
 }

/*********************************************************************
  If pointer M is valid, go through the existing array and free memory
  allocated for the single matrices.
  Finally free the array itself.
*********************************************************************/
 
 for(i_mat = 0; 
     ( (M+i_mat)->mag_no == MATRIX) && ( (M+i_mat)->blk_type == BLK_ARRAY);
     i_mat ++)
   matfree(M+i_mat);

 free(M);
 return(1);
}  /* end of function matarrfree */
