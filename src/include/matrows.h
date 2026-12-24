/*********************************************************************
  matrows.h

  Inner loops for complex matrices which are stored by rows (matrows.c)
*********************************************************************/
#ifndef MATROWS_H
#define MATROWS_H

#include "real.h"

/* rows of the second matrix which are used in one go: they must fit into the
   cache */
#define MAT_BLOCK 48

/* c(j) += Sum(k) a(k) * b(k,j) and c(j) -= Sum(k) a(k) * b(k,j) for
   k = 0 ... rows-1 and j = 0 ... n-1. cols is the length of the rows of b;
   all indices start with 0. */
void mat_add_rows(real *c_r, real *c_i, const real *a_r, const real *a_i,
                  const real *b_r, const real *b_i, int rows, int cols, int n);
void mat_subtract_rows(real *c_r, real *c_i, const real *a_r, const real *a_i,
                       const real *b_r, const real *b_i, int rows, int cols, int n);

#endif /* MATROWS_H */
