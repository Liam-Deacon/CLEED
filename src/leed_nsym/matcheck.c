/*********************************************************************
  GH/26.08.94
  
  matcheck
     Check if a pointer points to a matrix type

*********************************************************************/
/**
 * @file matcheck.c
 * @brief Matrix: check a pointer.
 */

#include <stdio.h>
#include "mat.h"

/*======================================================================*/
/*======================================================================*/

/**
 * @brief Check if a pointer points to a matrix.
 *
 * @param[in] M  Pointer to be checked.
 *
 * @retval 1  M points to a matrix structure.
 * @retval 0  M is a NULL pointer.
 * @retval -1 M points to something else.
 *
 * @ingroup matrix_fn_basic
 */
int matcheck(mat M)
{

 if (M == NULL)           
   return(0);
 else 
 {
   if (M->mag_no == MATRIX) 
     return(1);
   else 
     return(-1);
 }
}  /* end of function matcheck */
