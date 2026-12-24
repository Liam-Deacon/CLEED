/*********************************************************************
  GH/03.06.94
mat matmul( mat Mr, mat M1, mat M2 )
  Matrix multiplication.

Changes:
  GH/16.08.94 - Mr can be equal to  M1 or M2
                (Diagonal matrices are not included)
  GH/26.08.94 - Error in the multiplication for complex matrices
                corrected.
  LD/02.04.14 - First attempt at OpenCL version of matmul code
                (removed again: it was incomplete and crashed)
  
*********************************************************************/
/**
 * @file matmul.c
 * @brief Matrix: product of two matrices.
 */
#include <math.h>   
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mat.h"
#include "matrows.h"
#ifdef USE_BLAS
#include "matblas.h"
#endif


/**
 * @brief Matrix product Mr = M1 * M2.
 *
 * The result is real if both matrices are real, otherwise complex. For the product
 * of two complex matrices, the function uses mat_add_rows() or, with the CMake option
 * WITH_BLAS, mat_blas_product() if each dimension is at least MAT_BLAS_MIN.
 *
 * @param[in,out] Mr  Matrix for the result, or NULL. It can be the same as @p M1 or
 *                    @p M2.
 * @param[in] M1      First matrix.
 * @param[in] M2      Second matrix with as many rows as @p M1 has columns.
 *
 * @return Product. It is not necessarily equal to the first argument: use the
 *         returned value.
 * @retval NULL if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *              program ends).
 *
 * @warning Diagonal matrices (MAT_DIAG) are not implemented and not checked. The
 *          function would read memory outside of such a matrix.
 *
 * @ingroup matrix_fn_arith
 */
mat matmul( mat Mr, mat M1, mat M2 )
{

long int i_c2, i_r1;
long int i_cr1, i_cr2;

mat Maux;

Maux = NULL;

/********************************************************************* 
  check input matrices 
*********************************************************************/

/* check validity of the input matrices */
 if ((matcheck(M1) < 1) || (matcheck(M2) < 1))
 {
#ifdef ERROR
  fprintf(STDERR,"*** error (matmul): ivalid input matrices\n");
#endif
#ifdef EXIT_ON_ERROR
  leed_exit(1);
#else
  return(NULL);
#endif
 }

/* check dimensions of input matrices */
 if (M1->cols != M2->rows)
 {
#ifdef ERROR
  fprintf(STDERR,
  "*** error (matmul): dimensions of input matrices do not match\n");
#endif
#ifdef EXIT_ON_ERROR
  leed_exit(1);
#else
  return(NULL);
#endif
 }

/*********************************************************************
  Create matrix Maux
*********************************************************************/

 if((M1->num_type ==  NUM_REAL) && (M2->num_type ==  NUM_REAL) )
 {
   Maux = matalloc(Maux, M1->rows, M2->cols, NUM_REAL);
 }
 else
   Maux = matalloc(Maux, M1->rows, M2->cols, NUM_COMPLEX);

/********************************************************************* 
  Perform the multiplication (CPU only)
*********************************************************************/
#ifdef CONTROL
  fprintf(STDCTR," (matmul) start multiplication \n");
#endif
  switch(Maux->num_type)
  {
/*
 real matrix
*/
   case (NUM_REAL):
   { 
    register real rsum;
    register real *ptr1, *ptr2, *ptr_end;
    register real *ptrr;

    i_cr1 = M1->rows * M1->cols;
    i_cr2 = M2->rows * M2->cols;
  
#ifdef CONTROL
    fprintf(STDCTR," (matmul) entering real loop\n");
#endif
    /* 
       i_r1 is the offset in M1 (current row), 
       i_c2 is the offset in M2 (current column)
    */
    for( ptrr = Maux->rel + 1, i_r1 = 1; i_r1 <= i_cr1; i_r1 += M1->cols)
    for( i_c2 = 1; i_c2 <= M2->cols; i_c2 ++, ptrr ++)
    {

      rsum = 0;

      for (ptr1 = M1->rel + i_r1, ptr2 = M2->rel + i_c2, 
           ptr_end = M1->rel + i_r1 + M1->cols;
           ptr1 < ptr_end; ptr1 ++, ptr2 += M2->cols)
        rsum += *ptr1 * *ptr2;

      *ptrr = rsum;
    } /* for ptrr */
    break;
   }  /* case REAL */

/*
 complex matrix
*/
   case (NUM_COMPLEX):
   {
     i_cr1 = M1->rows * M1->cols;
     i_cr2 = M2->rows * M2->cols;
 
#ifdef CONTROL
     fprintf(STDCTR,"(matmul): entering complex loop\n");
#endif

     /*  
      M1 and M2 are complex 
     */

     if((M1->num_type ==  NUM_COMPLEX) && (M2->num_type ==  NUM_COMPLEX) )
     {
     int rows = M1->rows, len = M1->cols, cols = M2->cols;
     int i, k;
     size_t pos;

#ifdef CONTROL
     fprintf(STDCTR,"(matmul): M1 and M2 are complex \n");
#endif

#ifdef USE_BLAS
     if( (rows >= MAT_BLAS_MIN) && (len >= MAT_BLAS_MIN) && (cols >= MAT_BLAS_MIN) )
     {
       mat_blas_product(Maux->rel + 1, Maux->iel + 1, M1->rel + 1, M1->iel + 1,
                        M2->rel + 1, M2->iel + 1, rows, len, cols);
       break;
     }
#endif

     for(pos = 1; pos <= (size_t)rows*cols; pos ++) Maux->rel[pos] = Maux->iel[pos] = 0.;

     for(k = 0; k < len; k += MAT_BLOCK)
       for(i = 0; i < rows; i ++)
         mat_add_rows(Maux->rel + 1 + (size_t)i*cols, Maux->iel + 1 + (size_t)i*cols,
                      M1->rel + 1 + (size_t)i*len + k, M1->iel + 1 + (size_t)i*len + k,
                      M2->rel + 1 + (size_t)k*cols, M2->iel + 1 + (size_t)k*cols,
                      MIN(MAT_BLOCK, len - k), cols, cols);
    }  /* both are complex */

    /*  
     Only M1 is complex 
    */

    else if (M1->num_type ==  NUM_COMPLEX)
    {
     register real rsum, isum;
     register real *ptri1, *ptr_end;
     register real *ptrr1, *ptrr2;
     register real *ptrr, *ptri;

#ifdef CONTROL
    fprintf(STDCTR,"(matmul): only M1 is complex \n");
#endif

     for( ptrr = Maux->rel + 1, ptri = Maux->iel + 1, i_r1 = 1; 
                    i_r1 <= i_cr1; i_r1 += M1->cols)
     for( i_c2 = 1; i_c2 <= M2->cols; i_c2 ++, ptrr ++, ptri ++)
     {
       rsum = 0;
       isum = 0;

       for (ptrr1 = M1->rel + i_r1, ptri1 = M1->iel + i_r1,
            ptrr2 = M2->rel + i_c2, ptr_end = M1->rel + i_r1 + M1->cols;
            ptrr1 < ptr_end; 
            ptrr1 ++, ptrr2 += M2->cols, ptri1 ++)
       {
         rsum += *ptrr1 * *ptrr2; 
         isum += *ptri1 * *ptrr2;
       }
 
       *ptrr = rsum;
       *ptri = isum;
     } /* for ptrr */
    }  /* M1 is complex */

    /*  
     Only M2 is complex
    */

    else
    {
     register real rsum, isum;
     register real *ptrr1, *ptr_end;
     register real *ptri2, *ptrr2;
     register real *ptrr, *ptri;

#ifdef CONTROL
     fprintf(STDCTR,"(matmul) only M2 is complex \n");
#endif

     for( ptrr = Maux->rel + 1, ptri = Maux->iel + 1, i_r1 = 1; 
                    i_r1 <= i_cr1; i_r1 += M1->cols)
     for( i_c2 = 1; i_c2 <= M2->cols; i_c2 ++, ptrr ++, ptri ++)
     {
       rsum = 0;
       isum = 0;

       for (ptrr1 = M1->rel + i_r1, ptrr2 = M2->rel + i_c2, 
            ptri2 = M2->iel + i_c2, ptr_end = M1->rel + i_r1 + M1->cols;
            ptrr1 < ptr_end; 
            ptrr1 ++, ptrr2 += M2->cols, ptri2 += M2->cols)
       {
         rsum += *ptrr1 * *ptrr2;
         isum += *ptrr1 * *ptri2;
       }
 
       *ptrr = rsum;
       *ptri = isum;
     } /* for ptrr */
    }  /* M2 is complex */

    break;
   }  /* case COMPLEX */
  }   /* switch */

/*
  Copy Maux into Mr
*/
  Mr = matcop(Mr, Maux);
  matfree(Maux);
  return(Mr);
  
  i_cr2 = i_cr2 * 1;
}  /* end of function matmul */
