/*********************************************************************
  GH/02.03.95
  
  matalloc 
     Allocate memory for a cols x rows matrix.
     all matrix elements are set to zero.

  Changes:
  
  GH/11.08.94 - Diagonal matrices
  GH/15.08.94 - set all matrix elements to zero.
  GH/26.08.94 - num_type has a different meaning: num_type + mat_type.
  GH/20.01.95 - default blk_type = BLK_SINGLE

*********************************************************************/
/**
 * @file matalloc.c
 * @brief Matrix: allocate memory for one matrix.
 */

#include <stdio.h>
#include <malloc.h>
#include <stdlib.h>
#include "mat.h"


/*======================================================================*/
/*======================================================================*/

/**
 * @brief Create a matrix with all elements equal to zero.
 *
 * If @p M already has the same dimensions and types, only its elements are set to
 * zero. Otherwise the memory of its elements is freed and allocated again.
 *
 * @param[in,out] M     Matrix to be used again, or NULL for a new one. It must not
 *                      be a pointer without a value.
 * @param[in] rows      Number of rows (largest first index).
 * @param[in] cols      Number of columns (largest second index).
 * @param[in] num_type  Type of the elements (NUM_REAL or NUM_COMPLEX) and, if
 *                      needed, type of the matrix (MAT_NORMAL, MAT_SQUARE,
 *                      MAT_SCALAR, MAT_DIAG) as "mat_type | num_type". Without a
 *                      type of the matrix, it is selected from the dimensions. For
 *                      a diagonal matrix it must be given; then only the diagonal
 *                      is stored.
 *
 * @return The matrix. It is not necessarily equal to the first argument: use the
 *         returned value. The caller frees it with matfree().
 * @retval NULL if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *              program ends).
 *
 * @ingroup matrix_fn_basic
 */
mat matalloc(mat M, int rows, int cols, int num_type)
{
int mat_type;
size_t no_of_elts;
real *ptr, *ptr_end;

#ifdef CONTROL
 fprintf(STDCTR,"(matalloc): enter function rows: %d cols: %d num_type: %d\n", 
         rows, cols, num_type);
#endif

/*********************************************************************
  Check the validity of the pointer M and cols/rows first
*********************************************************************/

 if(matcheck(M) < 0) 
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matalloc): Invalid pointer \n");
#endif
#ifdef EXIT_ON_ERROR
   leed_exit(1);
#else
   return(NULL);
#endif
 }

 if( (cols < 1) || (rows < 1) )
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matalloc): Invalid number of cols/rows \n");
#endif
#ifdef EXIT_ON_ERROR
   leed_exit(1);
#else
   return(NULL);
#endif
 }

/*********************************************************************
  Find the correct matrix type (high byte of num_type) and number 
  types (low byte of num_type).
*********************************************************************/

 mat_type = num_type & MAT_MASK;

 if(mat_type == 0)
 {
   if(cols != rows) mat_type = MAT_NORMAL;
   else
     if(cols != 1)  mat_type = MAT_SQUARE;
     else           mat_type = MAT_SCALAR;
 }
 else if( (mat_type == MAT_DIAG) && (cols != rows) )
 {
#ifdef ERROR
   fprintf(STDERR," *** error (matalloc): different numbers of cols ");
   fprintf(STDERR,"and rows are incompatible with diagonal matrix type\n");
#endif
#ifdef EXIT_ON_ERROR
   leed_exit(1);
#else
   return(NULL);
#endif
 }

 num_type = num_type & NUM_MASK;

#ifdef CONTROL_X
 fprintf(STDCTR,"(matalloc): num_type: %x mat_type: %x \n", num_type, mat_type);
#endif

/*********************************************************************
  If M points to the right matrix type already, only reset all matrix 
  elements.
*********************************************************************/

 if( (matcheck(M) > 0) &&
     (M->cols == cols) && 
     (M->rows == rows) &&
     (M->num_type == num_type) &&
     (M->mat_type == mat_type) )
 {
   if(M->num_type == NUM_COMPLEX)
   {
   /*
     M->mat_type < MAT_DIAG means square, normal or scalar
   */
     if(M->mat_type < MAT_DIAG)
     {
       ptr_end = M->rel + M->rows*M->cols;
       for(ptr = M->rel; ptr <= ptr_end; ptr ++) *ptr = 0.; 

       ptr_end = M->iel + M->rows*M->cols;
       for(ptr = M->iel; ptr <= ptr_end; ptr ++) *ptr = 0.; 
     }
     if(M->mat_type == MAT_DIAG)
     {
       ptr_end = M->rel + M->cols;
       for(ptr = M->rel; ptr <= ptr_end; ptr ++) *ptr = 0.; 

       ptr_end = M->iel + M->cols;
       for(ptr = M->iel; ptr <= ptr_end; ptr ++) *ptr = 0.; 
     }
   } /* NUM_COMPLEX */

   if(M->num_type == NUM_REAL)
   {
     if(M->mat_type < MAT_DIAG)
     {
       ptr_end = M->rel + M->rows*M->cols;
       for(ptr = M->rel; ptr <= ptr_end; ptr ++) *ptr = 0.; 
     }
     if(M->mat_type == MAT_DIAG)
     {
       ptr_end = M->rel + M->cols;
       for(ptr = M->rel; ptr <= ptr_end; ptr ++) *ptr = 0.; 
     }
   } /* NUM_REAL */
 /*
   Set magic number and return
 */
   M->mag_no = MATRIX; 
   return(M);
 }  /* reset existing matrix */

/*********************************************************************
  If not: allocate new memory
  
  - if M == NULL: allocate a new matrix header, blk_type = BLK_SINGLE
  - if M != NULL: update the old header, use former blk_type.
*********************************************************************/

 if( M == NULL)
 {
#ifdef CONTROL_X
   fprintf(STDCTR,"(matalloc): create new matrix structure\n");
#endif
   M = ( mat )leed_need(malloc(sizeof(struct mat_str)));
   M->blk_type = BLK_SINGLE;
 }
 else  /* M != NULL */
 {
#ifdef CONTROL_X
   fprintf(STDCTR,"(matalloc): reuse old matrix structure\n");
#endif
   if (M->iel != NULL) free(M->iel);
   if (M->rel != NULL) free(M->rel);
 } 

 M->cols = cols;
 M->rows = rows;
 M->num_type = num_type;
 M->mat_type = mat_type;

 if (M->mat_type == MAT_DIAG) no_of_elts = M->cols+1;
 else                         no_of_elts = M->rows * M->cols + 1;

 switch(num_type)
 {
  case(NUM_REAL):
  {
#ifdef CONTROL_X
    fprintf(STDCTR,"(matalloc): allocate %lu real matrix elements\n", (unsigned long)no_of_elts);
#endif
    M->iel = NULL;
    M->rel = (real*)calloc( no_of_elts, sizeof(real));

    if (M->rel == NULL)
    {
      free(M);
#ifdef ERROR
     fprintf(STDERR,"*** error (matalloc) allocation error\n");
#endif
#ifdef EXIT_ON_ERROR
     leed_exit(1);
#else
     return(NULL);
#endif
    }
    break;
  }  /* NUM_REAL */

  case(NUM_COMPLEX):
  {
#ifdef CONTROL_X
    fprintf(STDCTR,"(matalloc): allocate 2 * %lu complex matrix elements\n",
            (unsigned long)no_of_elts);
#endif
    M->rel = (real*)calloc( no_of_elts, sizeof(real));
    M->iel = (real*)calloc( no_of_elts, sizeof(real));

    if( (M->rel == NULL) || (M->iel == NULL) )
    {
      if (M->rel != NULL) free(M->rel);
      if (M->iel != NULL) free(M->iel);
      free(M);
#ifdef ERROR
      fprintf(STDERR,"*** error (matalloc) allocation error\n");
#endif
#ifdef EXIT_ON_ERROR
      leed_exit(1);
#else
      return(NULL);
#endif
    }
    break;
  }  /* NUM_COMPLEX */

  default:   /* unknown number type */
  {
#ifdef ERROR
    fprintf(STDERR, 
            " *** error (matalloc) wrong number type: %d\n", num_type);
#endif
#ifdef EXIT_ON_ERROR
     leed_exit(1);
#else
     return(NULL);
#endif
  }
 } /* switch */
/*
  Set magic number and return
*/
#ifdef CONTROL_X
    fprintf(STDCTR,"(matalloc): set magic number and return\n\n");
#endif
 M->mag_no = MATRIX; 
 return(M);
}  /* end of function matalloc */
