/*********************************************************************
  matblas.c

  Product of complex matrices with a BLAS library, for example Accelerate or
  OpenBLAS. Only used with the CMake option WITH_BLAS.

  This is the C interface (CBLAS). The one of Fortran (dgemm_) has two more
  arguments in some libraries, the lengths of the strings. WebAssembly stops if
  the arguments of a call and of the function are not the same.

  Matrices are still inverted by mat_inverse (matlu.c). It selects the pivots
  with the size of the rows, LAPACK does not and fails for some matrices without
  a message.
*********************************************************************/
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
