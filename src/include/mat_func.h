/*********************************************************************
GH/10.02.94

functions for matrix operations
*********************************************************************/

/**
 * @file mat_func.h
 * @brief Functions for matrices.
 */

/**
 * @defgroup matrix_fn_basic Allocate, Copy and Take Apart
 * @ingroup matrix_ops
 * @brief Memory of matrices, copies, rows, columns and parts of matrices.
 */

/**
 * @defgroup matrix_fn_arith Matrix Arithmetic
 * @ingroup matrix_ops
 * @brief Products, inversion, transposition and similar operations.
 */

/**
 * @defgroup matrix_fn_io Print, Write and Read
 * @ingroup matrix_ops
 * @brief Output of matrices for tests, and binary files.
 */

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

#ifndef MAT_FUNC_H
#define MAT_FUNC_H

#include "real.h"

  /* modulus of a matrix */
real matabs(mat);
  /* allocate matrix memory  in file matalloc.c*/
mat matalloc(mat, int, int, int);
  /* allocate array of matrices in file matarralloc.c*/
mat matarralloc(mat, int);
  /* free array of matrices in file matarrfree.c*/
int matarrfree(mat);
  /* check validity of pointer */
int matcheck(mat); 
  /*  extract a column from a matrix */
mat matcol(mat, mat, int); 
  /* transpose and conjugate a matrix */
mat matconj(mat, mat); 
  /* Copy matrices */
mat matcop(mat, mat);
  /* difference between matrices */
real matdiff(mat, mat);
  /* Extract a submatrix from a larger one */
mat matext(mat , mat , int , int , int , int );
  /* Free memory allocated for a matrix */
int matfree(mat);
  /* matrix inversion in file matcgau.c */
mat matgausinv(mat);
  /* copy one matrix into another */
mat matins(mat, mat, int, int);
  /* matrix inversion in file matinv.c */
mat matinv(mat, mat);
mat matinv_old(mat, mat);
  /* matrix multiplication in file matmul.c */
mat matmul(mat, mat, mat);
  /* convert order */
int matnattovht (mat , int, int );
int matline( mat , int , int , int , int );
  /*  extract a row from a matrix */
mat matrow(mat, mat, int); 
  /* matrix multiplication with complex number in file matscal.c */  
mat matscal(mat, mat, real, real); 
  /* print a matrix in file matshow.c */  
int matshow(mat); 
  /* print the modulus of a matrix in file matshow.c */  
int matshowabs(mat); 
  /* print the parameters of a matrix in file matshowpar.c */  
int matshowpar(mat); 
  /* square modulus of a matrix */
mat matsqmod(mat, mat); 
  /* trace of a matrix */
int mattrace(mat, mat); 
  /* transpose a matrix */
mat mattrans(mat, mat); 

/*********************************************************************
 read and write
 <stdio.h> for type definition of FILE
*********************************************************************/
#include <stdio.h>

int matwrite(mat , FILE *);
mat matread (mat , FILE *);
mat matrdlm (mat , int, const char *);


/*********************************************************************
lower level functions
*********************************************************************/
  /* inverse of a complex matrix by LU decomposition in file matlu.c */
int  mat_inverse( real *, real *, real *, real *, int);
  /* matrix multiplication for square mat. in file matrm.c */
real * r_sqmul( real *, real *, real *, int);

/* End of the program after an error within the energy loop: waits until the
   results of all lower energies are written (file lenergies.c). */
#ifdef _MSC_VER
__declspec(noreturn) void leed_exit(int status);
#else
void leed_exit(int status) __attribute__((noreturn));
#endif

/* Returns memory, or ends the program with leed_exit if it is NULL. */
void *leed_need(void *memory);

#endif /* MAT_FUNC_H */

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
}
#endif
