/*********************************************************************
  GH/08.06.94 
  file contains function:

  matinv

Changes
GH/08.06.94 - Creation
GH/20.07.95 - Change call of function c_luinv
LD/24.12.26 - Use mat_inverse (file matlu.c) for real and complex matrices

*********************************************************************/
/**
 * @file matinv.c
 * @brief Matrix: inverse of a real or complex matrix.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "mat.h"

/********************************************************************/

/**
 * @brief Invert a matrix by LU decomposition, see mat_inverse().
 *
 * @param[in,out] A_1  Matrix for the result, or NULL. It can be the same as @p A.
 * @param[in] A        Square matrix, real or complex. It is not changed if @p A_1 is
 *                     another matrix. Diagonal matrices (MAT_DIAG) are not
 *                     implemented.
 *
 * @return Inverse matrix. It is not necessarily equal to the first argument: use the
 *         returned value.
 * @retval NULL after a message if the matrix has the wrong type or is not square; the
 *              program does not end. For MAT_DIAG, @p A_1 is freed. If the matrix is
 *              singular or if there is no memory, the program ends (or @p A_1 is
 *              freed and NULL is returned if EXIT_ON_ERROR is not defined).
 *
 * @ingroup matrix_fn_arith
 */
mat matinv( mat A_1, mat A)
{
int n, ok;
real *im;                 /* imaginary parts of a real matrix and its inverse */

mat Alu;

 Alu = NULL;

/********************************************************************* 
  check input matrix 
*********************************************************************/
/* check type of input matrix */
 if ( (A->mat_type != MAT_SQUARE) && (A->mat_type != MAT_DIAG) &&
      (A->mat_type != MAT_SCALAR) )           /* scalar: one beam or l_max = 1 */
 {
#ifdef ERROR
  fprintf(STDERR," *** error (matinv): improper input type of matrix\n");
#endif
  return(NULL);
 }

/* check dimensions of input matrix A */
 else if (A->cols != A->rows) 
 {
#ifdef ERROR
  fprintf(STDERR,
          " *** error (matinv): dimensions of input matrix do not match\n");
#endif
  return(NULL);
 }
 n = A->cols;
 
/*********************************************************************
  Backup of input matrix A
*********************************************************************/

/* Copy A into temporary storage Alu */

 Alu = matcop(Alu, A);

/* Allocate A_1 (if it does not exist.) */ 

 A_1 = matalloc( A_1, n, n, Alu->num_type);

/*********************************************************************
  DIAGONAL MATRIX
*********************************************************************/

/*
 If the matrix is diagonal, the inversion is trivial 
 (but currently not implemented)
*/

 if (A->mat_type == MAT_DIAG)
 {
#ifdef ERROR
   fprintf(STDERR,
   " *** error (matinv): inversion of diagonal matrices is not implemented \n");
#endif
   matfree(A_1);
   return(NULL);
 }

/*********************************************************************
  NON-DIAGONAL MATRIX
*********************************************************************/

 if(Alu->num_type == NUM_COMPLEX)
   ok = mat_inverse(A_1->rel + 1, A_1->iel + 1, Alu->rel + 1, Alu->iel + 1, n);
 else
 {
   im = (real *)calloc( 2 * (size_t)n * n, sizeof(real) );
   ok = (im != NULL) &&
        mat_inverse(A_1->rel + 1, im, Alu->rel + 1, im + (size_t)n * n, n);
   free(im);
 }
 matfree(Alu);

 if( !ok )
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matinv): singular matrix or allocation error\n");
#endif
#ifdef EXIT_ON_ERROR
   leed_exit(1);      /* the callers use the result without a check */
#else
   matfree(A_1);
   return(NULL);
#endif
 }
 return(A_1);
}
/********************************************************************/
