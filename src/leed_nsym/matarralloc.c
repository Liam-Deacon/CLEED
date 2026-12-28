/*********************************************************************
  GH/20.01.95
  
  matarralloc 
     Allocate an array of matrices memory for a cols x rows matrix.

  Changes:
  
  GH/20.01.95 - Create (copy from matalloc)

*********************************************************************/
/**
 * @file matarralloc.c
 * @brief Matrix: allocate memory for an array of matrices.
 */

#include <stdio.h>
#include <stdlib.h>

#include "mat.h"

/*======================================================================*/
/*======================================================================*/

/**
 * @brief Allocate the headers for an array of matrices.
 *
 * Only the magic number and the block type of the matrices are set: BLK_ARRAY, and
 * BLK_END for one additional element at the end. All other parameters have to be set
 * afterwards, for example with matalloc() for each matrix.
 *
 * @param[in,out] M   NULL for a new array, or an old array with the same length: this
 *                    is returned without a change.
 * @param[in] length  Number of matrices in the array.
 *
 * @return Pointer to the first matrix.
 * @retval NULL if @p M is not valid (only if EXIT_ON_ERROR is not defined;
 *              otherwise the program ends).
 *
 * @warning Do not use an old array with another length. The function then calls
 *          matfree() for each matrix of the array, which also frees the header. But
 *          only the first header is the start of a block of memory.
 *
 * @ingroup matrix_fn_basic
 */
mat matarralloc(mat M, int length)
{
int mat_ch, i_mat;

 if( (mat_ch = matcheck(M)) < 0) 
 {

/*********************************************************************
  Check the validity of the pointer M and abort if not valid
*********************************************************************/
 
#ifdef ERROR
   fprintf(STDERR," *** error (matarralloc): Invalid pointer \n");
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(NULL);
#endif
 }
 else if(mat_ch > 0)
 {

/*********************************************************************
  If pointer M is valid, check if the existing array matches with
  the input parameter length.
*********************************************************************/
 
   for(i_mat = 0; 
       ( (M+i_mat)->mag_no == MATRIX) && 
       ( (M+i_mat)->blk_type == BLK_ARRAY);
       i_mat ++)
     ;
   if ( (i_mat == length)  &&  ( (M+i_mat)->mag_no == MATRIX) && 
        ((M+i_mat)->blk_type  == BLK_END) 
      )
/* return M, if matching */
     return(M);
   else
   {
/* free attached memory (including terminator), if M is not matching */
     for(i_mat = 0; 
         ( (M+i_mat)->mag_no == MATRIX) && 
         ( (M+i_mat)->blk_type == BLK_ARRAY);
         i_mat ++)
       matfree(M+i_mat);
     matfree(M+i_mat);
   }
 }   /* else if mat_ch > 0 */

/*********************************************************************
  If pointer M is NULL (mat_ch = 0) or valid but the array length did
  not match, allocate new array.
*********************************************************************/

#ifdef CONTROL
   fprintf(STDCTR,"(matarralloc): create new matrix array of length %d\n",
           length);
#endif

 M = ( mat )leed_need(malloc( (length+1) * sizeof(struct mat_str)));

/* Set magic numbers and blk_type for the array elements (and reset r/iel) */

 for(i_mat = 0; i_mat < length; i_mat ++)
 {
   (M+i_mat)->mag_no = MATRIX;
   (M+i_mat)->blk_type = BLK_ARRAY;
   (M+i_mat)->rel = (M+i_mat)->iel = NULL;
 }
 
/* Set magic numbers and blk_type for the terminator */
 (M+length)->mag_no = MATRIX; 
 (M+length)->blk_type = BLK_END; 
 (M+i_mat)->rel = (M+i_mat)->iel = NULL;

 return(M);

}  /* end of function matarralloc */
