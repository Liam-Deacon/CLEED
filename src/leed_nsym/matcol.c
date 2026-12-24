/*********************************************************************
  GH/23.01.95
  
  mat matcol(mat col, mat M, int col_num)
  
  Extract a single column from a matrix M

  Changes:
  GH/23.01.95 - diagonal matrices are implemented.

*********************************************************************/
/**
 * @file matcol.c
 * @brief Matrix: extract one column.
 */
#include <math.h>  
#include <stdio.h>
#include <stdlib.h>
#include "mat.h"

/**
 * @brief Copy one column of a matrix.
 *
 * @param[in,out] col  Matrix for the result, or NULL. It must not be the same as
 *                     @p M.
 * @param[in] M        Matrix of the type MAT_NORMAL or MAT_SQUARE. A matrix with only
 *                     one element (MAT_SCALAR) is an error.
 * @param[in] col_num  Number of the column, from 1 to M->cols.
 *
 * @return Column with M->rows rows. It is not necessarily equal to the first
 *         argument: use the returned value.
 * @retval NULL if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *              program ends).
 *
 * @warning Do not use the function for diagonal matrices (MAT_DIAG): it sets one
 *          element behind the end of the column to 0.
 *
 * @ingroup matrix_fn_basic
 */
mat matcol(mat col, mat M, int col_num)
{
real *ptr_r, *ptr_M, *ptr_end;
  
/********************************************************************* 
  Check input matrix and column number
*********************************************************************/

/* check validity of the input matrices M1 and M2 */
 if (matcheck(M) < 1)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matcol): invalid input matrix\n");
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(NULL);
#endif
 }

 if ( (col_num > M->cols) || (col_num < 1) )
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matcol): invalid column number\n");
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(NULL);
#endif
 }

/********************************************************************* 
  Extract column
*********************************************************************/

 col = matalloc(col, M->rows, 1, M->num_type);

 if ( (M->mat_type == MAT_NORMAL) || (M->mat_type == MAT_SQUARE) )
 {
   switch(M->num_type)
   {
     case(NUM_REAL):
     {
       for (ptr_M = M->rel + col_num, 
            ptr_r = col->rel + 1, ptr_end = M->rel + M->rows*M->cols; 
            ptr_M <= ptr_end; ptr_r ++, ptr_M += M->cols)
       { *ptr_r = *ptr_M; } 

       break;
     } /* case REAL */

     case(NUM_COMPLEX):
     {
     /* first real part */
       for (ptr_M = M->rel + col_num,
            ptr_r = col->rel + 1, ptr_end = M->rel + M->rows*M->cols;
            ptr_M <= ptr_end; ptr_r ++, ptr_M += M->cols)
       { *ptr_r = *ptr_M; }

    /* now imaginary part */
       for (ptr_M = M->iel + col_num,
            ptr_r = col->iel + 1, ptr_end = M->iel + M->rows*M->cols;
            ptr_M <= ptr_end; ptr_r ++, ptr_M += M->cols)
       { *ptr_r = *ptr_M; }

       break;
     } /* case COMPLEX */
   }   /* switch */
 }     /* matrix type is not diagonal */
 
 else if (M->mat_type == MAT_DIAG)
 {
   switch(M->num_type)
   {
     case(NUM_REAL):
     {
       for ( ptr_r = col->rel + 1, ptr_end = ptr_r + M->rows;
             ptr_r <= ptr_end; ptr_r ++)
       { *ptr_r = 0.; }

       *(col->rel + col_num) = *(M->rel + col_num);
       break;
     } /* case REAL */

     case(NUM_COMPLEX):
     {
     /* first real part */
       for ( ptr_r = col->rel + 1, ptr_end = ptr_r + M->rows;
             ptr_r <= ptr_end; ptr_r ++)
       { *ptr_r = 0.; }

       *(col->rel + col_num) = *(M->rel + col_num);

    /* now imaginary part */
       for ( ptr_r = col->iel + 1, ptr_end = ptr_r + M->rows;
             ptr_r <= ptr_end; ptr_r ++)
       { *ptr_r = 0.; }

       *(col->iel + col_num) = *(M->iel + col_num);

       break;
     } /* case COMPLEX */
   }   /* switch */
 }     /* matrix type is diagonal */

 else /* neither square nor normal, nor diagonal matrix */
 {
/********************************************************************* 
  matrix type is not implemented!
*********************************************************************/

#ifdef ERROR
   fprintf(STDERR," *** error (matcol): matrix type 0x%x not implemented\n",
           M->mat_type);
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   matfree(col);
   return(NULL);
#endif
 }
 return(col);
}  /* end of function matcol */
