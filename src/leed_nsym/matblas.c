/*********************************************************************
  matblas.c

  Products of complex matrices with a BLAS library, for example Accelerate or
  OpenBLAS. Only used with the CMake option WITH_BLAS.

  This is the C interface (CBLAS). The one of Fortran (dgemm_) has two more
  arguments in some libraries, the lengths of the strings. WebAssembly stops if
  the arguments of a call and of the function are not the same.

  Matrices are inverted by mat_inverse (matlu.c), also with a library: it uses
  mat_blas_subtract. It selects the pivots with the size of the rows, LAPACK does
  not and fails for some matrices without a message.
*********************************************************************/
/**
 * @file matblas.c
 * @brief Matrix: products of complex matrices with a BLAS library.
 *
 * Only used with the CMake option WITH_BLAS.
 */
#if ! defined(_WIN32) && ! defined(__EMSCRIPTEN__)
#define FIND_BLAS_FUNCTIONS
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                       /* RTLD_DEFAULT */
#endif
#include <dlfcn.h>
#endif
#include <stdlib.h>

#include "matblas.h"

/* The name of the header depends on the library, the function does not. */
enum { ROW_MAJOR = 101, NO_TRANS = 111 };                  /* values of CBLAS */
void cblas_dgemm(int, int, int, int, int, int, double, const double *, int,
                 const double *, int, double, double *, int);

/**
 * @brief Use only one thread within the BLAS library.
 *
 * The threads of the energy loop are enough, and the last digits do not depend on
 * the number of threads. The main thread has to call the function first, then each
 * other thread (Accelerate has a separate setting for each of them).
 *
 * @return 1 if o.k., 0 if this is not possible for this library.
 *
 * @ingroup matrix_fn_arith
 */
int mat_blas_one_thread(void)
{
 int found = 0;
#if defined(__EMSCRIPTEN__) && ! defined(__EMSCRIPTEN_PTHREADS__)
 found = 1;                                      /* there are no other threads */
#endif
#ifdef FIND_BLAS_FUNCTIONS
 /* The library is known only at run time (for example libblas.so on Debian), and
    both can be loaded. */
 union { void *address; int (*set)(unsigned int); } accelerate;
 union { void *address; int (*get)(void); } openblas;
 union { void *address; void (*set)(int); } set_openblas;

 accelerate.address = dlsym(RTLD_DEFAULT, "BLASSetThreading");         /* macOS 15 */
 if( (accelerate.address != NULL) && (accelerate.set(1) == 0) ) found = 1;

 openblas.address = dlsym(RTLD_DEFAULT, "openblas_get_num_threads");
 set_openblas.address = dlsym(RTLD_DEFAULT, "openblas_set_num_threads");
 if( (openblas.address != NULL) && (set_openblas.address != NULL) )
 {
   if(openblas.get() != 1) set_openblas.set(1);
   found = 1;
 }
#endif
 return(found);
}

/**
 * @brief Matrix product C = A * B with the BLAS library.
 *
 * The elements are stored by rows, the first index is 0. C must be another matrix
 * than A and B. matmul() calls this function if each dimension is at least
 * MAT_BLAS_MIN.
 *
 * @param[out] c_r  Real part of C (rows x cols).
 * @param[out] c_i  Imaginary part of C.
 * @param[in] a_r   Real part of A (rows x len).
 * @param[in] a_i   Imaginary part of A.
 * @param[in] b_r   Real part of B (len x cols).
 * @param[in] b_i   Imaginary part of B.
 * @param[in] rows  Number of rows of A and C.
 * @param[in] len   Number of columns of A and rows of B.
 * @param[in] cols  Number of columns of B and C.
 *
 * @ingroup matrix_fn_arith
 */
void mat_blas_product(real *c_r, real *c_i, const real *a_r, const real *a_i,
                      const real *b_r, const real *b_i, int rows, int len, int cols)
{
#define DGEMM(f, a, b, c_f, c) \
 cblas_dgemm(ROW_MAJOR, NO_TRANS, NO_TRANS, rows, cols, len, f, a, len, b, cols, \
             c_f, c, cols)

 DGEMM( 1., a_r, b_r, 0., c_r);
 DGEMM(-1., a_i, b_i, 1., c_r);
 DGEMM( 1., a_r, b_i, 0., c_i);
 DGEMM( 1., a_i, b_r, 1., c_i);
#undef DGEMM
}

/**
 * @brief C = C - A * B with the BLAS library, for parts of larger matrices.
 *
 * mat_inverse() calls this function if each dimension is at least MAT_BLAS_MIN. The
 * elements are stored by rows. C must not overlap with A and B. The library adds the
 * products in another order than the loops of mat_inverse(), so the last digits differ.
 *
 * @param[in,out] c_r    Real part of C (rows x cols).
 * @param[in,out] c_i    Imaginary part of C.
 * @param[in] c_length   Elements from one row of C to the next one.
 * @param[in] a_r        Real part of A (rows x len).
 * @param[in] a_i        Imaginary part of A.
 * @param[in] a_length   Elements from one row of A to the next one.
 * @param[in] b_r        Real part of B (len x cols).
 * @param[in] b_i        Imaginary part of B.
 * @param[in] b_length   Elements from one row of B to the next one.
 * @param[in] rows       Number of rows of A and C.
 * @param[in] len        Number of columns of A and rows of B.
 * @param[in] cols       Number of columns of B and C.
 *
 * @ingroup matrix_fn_arith
 */
void mat_blas_subtract(real *c_r, real *c_i, int c_length, const real *a_r, const real *a_i, int a_length,
                       const real *b_r, const real *b_i, int b_length, int rows, int len, int cols)
{
#define DGEMM(f, a, b, c) \
 cblas_dgemm(ROW_MAJOR, NO_TRANS, NO_TRANS, rows, cols, len, f, a, a_length, b, b_length, \
             1., c, c_length)

 DGEMM(-1., a_r, b_r, c_r);
 DGEMM( 1., a_i, b_i, c_r);
 DGEMM(-1., a_r, b_i, c_i);
 DGEMM(-1., a_i, b_r, c_i);
#undef DGEMM
}
