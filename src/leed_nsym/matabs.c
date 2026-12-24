/*********************************************************************
  GH/18.01.95
  
  real matabs(mat M)
  
  Calculate the modulus of a matrix (sum of moduli of elements)

  Changes:
  GH/18.01.95 - diagonal matrices are not implemented!

*********************************************************************/
/**
 * @file matabs.c
 * @brief Matrix: sum of the moduli of all elements.
 */
#include <math.h>  
#include <stdio.h>
#include <stdlib.h>

#include "mat.h"

/**
 * @brief Sum of the moduli of all elements of a square matrix.
 *
 * @param[in] M  Matrix; for a diagonal matrix (MAT_DIAG) only the diagonal is stored
 *               and used.
 *
 * @return Sum of the moduli.
 * @retval -1 if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *            program ends).
 *
 * @note The number of elements is calculated as cols * cols. Therefore the result is
 *       only correct for square matrices.
 *
 * @ingroup matrix_fn_arith
 */
real matabs(mat M)
{
real mabs;
real *ptr_r, *ptr_i, *ptr_end;
long int nn;
  
/********************************************************************* 
  Check input matrix
*********************************************************************/

/* check validity of the input matrices M */
 if (matcheck(M) < 0)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matabs): invalid input matrix\n");
#endif
#ifdef EXIT_ON_ERROR
   leed_exit(1);
#else
   return(-1.);
#endif
 }

/********************************************************************* 
  Calculate modulus for valid matrix types
*********************************************************************/

 mabs = 0.;

 if ( (M->mat_type == MAT_NORMAL) || (M->mat_type == MAT_SQUARE) ||
      (M->mat_type == MAT_SCALAR) )                            /* one beam */
 {
   nn = M->cols * M->cols;
   switch(M->num_type)
   {
     case(NUM_REAL):
     {
       for (ptr_r = M->rel + 1, ptr_end = M->rel + nn;
            ptr_r <= ptr_end; ptr_r ++)
       {
         mabs += R_fabs(*ptr_r);
       } 
       break;
     } /* case REAL */

     case(NUM_COMPLEX):
     {
       for (ptr_r = M->rel + 1, ptr_i = M->iel + 1, ptr_end = M->rel + nn;
            ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
       {
         mabs += R_cabs(*ptr_r, *ptr_i);
       }
       break;
     } /* case COMPLEX */
   }  /* switch */
 }     /* matrix type is not diagonal */
 
 else  if (M->mat_type == MAT_DIAG)
 {
   nn = M->cols;
   switch(M->num_type)
   {
     case(NUM_REAL):
     {
       for (ptr_r = M->rel + 1, ptr_end = M->rel + nn;
            ptr_r <= ptr_end; ptr_r ++)
       {
         mabs += R_fabs(*ptr_r);
       }
       break;
     } /* case REAL */

     case(NUM_COMPLEX):
     {
       for (ptr_r = M->rel + 1, ptr_i = M->iel + 1, ptr_end = M->rel + nn;
            ptr_r <= ptr_end; ptr_r ++, ptr_i ++)
       {
         mabs += R_cabs(*ptr_r, *ptr_i);
       }
       break;
     } /* case COMPLEX */
   }  /* switch */
 }  /* diag. matrix */

 else /* not a valid matrix type */
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matabs): %d not a valid matrix type\n", 
           M->mat_type);
#endif
#ifdef EXIT_ON_ERROR
   leed_exit(1);
#else
   return(-1.);
#endif
 }
 return(mabs);
}  /* end of function matabs */
