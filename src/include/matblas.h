/*********************************************************************
  matblas.h

  Products of complex matrices with a BLAS library (matblas.c, only with the
  CMake option WITH_BLAS)
*********************************************************************/
#ifndef MATBLAS_H
#define MATBLAS_H

#include "real.h"

/* The library is only used if each dimension has at least this size. For smaller
   matrices the loops of CLEED are faster, in WebAssembly for larger ones too. */
#ifdef __EMSCRIPTEN__
#define MAT_BLAS_MIN 32
#else
#define MAT_BLAS_MIN 16
#endif

/* Use one thread within the library: the threads of the energy loop are
   enough, and the last digits do not depend on the number of threads. To be
   called at first by the main thread, then by each other thread (Accelerate has
   a separate setting for each of them).
   Return value: 1 if o.k., 0 if this is not possible for this library. */
int mat_blas_one_thread(void);

/* C = A * B for C(rows,cols), A(rows,len), B(len,cols), which are stored by rows.
   The first index is 0; C must be another matrix than A and B. */
void mat_blas_product(real *c_r, real *c_i, const real *a_r, const real *a_i,
                      const real *b_r, const real *b_i, int rows, int len, int cols);

/* C = C - A * B for parts of larger matrices: *_length is the number of elements
   from one row to the next one. C must not overlap with A and B. */
void mat_blas_subtract(real *c_r, real *c_i, int c_length, const real *a_r, const real *a_i, int a_length,
                       const real *b_r, const real *b_i, int b_length, int rows, int len, int cols);

#endif /* MATBLAS_H */
