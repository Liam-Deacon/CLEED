/*********************************************************************
  matblas.c

  Product of complex matrices with a BLAS library, for example Accelerate or
  OpenBLAS. Only used with the CMake option WITH_BLAS.

  Matrices are still inverted by c_ludcmp and c_luinv. They select the pivots
  with the size of the rows, LAPACK does not and fails for some matrices without
  a message.
*********************************************************************/
#ifndef _WIN32
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                       /* RTLD_DEFAULT */
#endif
#include <dlfcn.h>
#endif
#include <stddef.h>
#include <stdlib.h>

#include "matblas.h"

/* The last two arguments are the lengths of the strings, for Fortran. */
void dgemm_(const char *, const char *, const int *, const int *, const int *,
            const double *, const double *, const int *, const double *, const int *,
            const double *, double *, const int *, size_t, size_t);

int mat_blas_one_thread(void)
{
 int found = 0;
#ifndef _WIN32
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
 const double zero = 0., one = 1., minus = -1.;

/* The library expects matrices which are stored by columns. It sees the
   transposed matrices: C^T = B^T * A^T. */
#define DGEMM(f, b, a, c_f, c) \
 dgemm_("N", "N", &cols, &rows, &len, f, b, &cols, a, &len, c_f, c, &cols, 1, 1)

 DGEMM(&one,   b_r, a_r, &zero, c_r);
 DGEMM(&minus, b_i, a_i, &one,  c_r);
 DGEMM(&one,   b_i, a_r, &zero, c_i);
 DGEMM(&one,   b_r, a_i, &one,  c_i);
#undef DGEMM
}
