/*********************************************************************
  matrows.c

  Inner loops of the complex matrix product, LU decomposition and
  inversion: add multiples of the rows of one matrix to a row of
  another one.

  All matrices are stored by rows. The elements of a row are next to
  each other, so that the compiler can use SIMD instructions. Each
  element of the result is still summed up in the order of the rows,
  therefore the results do not depend on the number of rows which are
  added in one step.
*********************************************************************/
/**
 * @file matrows.c
 * @brief Matrix: inner loops of matrix product, LU decomposition and inversion.
 */

#include "mat.h"
#include "matrows.h"

#if defined(_MSC_VER)
#define RESTRICT __restrict
#else
#define RESTRICT __restrict__
#endif

/* real and imaginary part of the product of a(k) and element j of row k */
#define RE(k) (a##k##r*b##k##r[j] - a##k##i*b##k##i[j])
#define IM(k) (a##k##r*b##k##i[j] + a##k##i*b##k##r[j])

#define ROW(k) \
  const real a##k##r = a_r[k], a##k##i = a_i[k]; \
  const real * RESTRICT b##k##r = b_r + (k)*(size_t)cols; \
  const real * RESTRICT b##k##i = b_i + (k)*(size_t)cols

/**
 * @brief Add multiples of the rows of a matrix to a row:
 * @f$ c_j = c_j + \sum_k a_k b_{kj} @f$.
 *
 * All numbers are complex, all indices start with 0.
 *
 * @param[in,out] c_r  Real part of the row c with n elements.
 * @param[in,out] c_i  Imaginary part of the row c.
 * @param[in] a_r      Real part of the factors, one for each row of b.
 * @param[in] a_i      Imaginary part of the factors.
 * @param[in] b_r      Real part of the matrix b, stored by rows.
 * @param[in] b_i      Imaginary part of the matrix b.
 * @param[in] rows     Number of rows of b which are used.
 * @param[in] cols     Length of the rows of b (distance between them in the memory).
 * @param[in] n        Number of columns which are used.
 *
 * @ingroup matrix_fn_arith
 */
void mat_add_rows(real *c_r, real *c_i, const real *a_r, const real *a_i,
                  const real *b_r, const real *b_i, int rows, int cols, int n)
{
  real * RESTRICT cr = c_r;
  real * RESTRICT ci = c_i;
  int j;

  for( ; rows >= 4; rows -= 4, a_r += 4, a_i += 4, b_r += 4*(size_t)cols, b_i += 4*(size_t)cols)
  {
    ROW(0); ROW(1); ROW(2); ROW(3);
    for(j = 0; j < n; j ++)
    {
      cr[j] = (((cr[j] + RE(0)) + RE(1)) + RE(2)) + RE(3);
      ci[j] = (((ci[j] + IM(0)) + IM(1)) + IM(2)) + IM(3);
    }
  }
  for( ; rows > 0; rows --, a_r ++, a_i ++, b_r += cols, b_i += cols)
  {
    ROW(0);
    for(j = 0; j < n; j ++)
    {
      cr[j] += RE(0);
      ci[j] += IM(0);
    }
  }
}

/**
 * @brief Subtract multiples of the rows of a matrix from a row:
 * @f$ c_j = c_j - \sum_k a_k b_{kj} @f$.
 *
 * All numbers are complex, all indices start with 0.
 *
 * @param[in,out] c_r  Real part of the row c with n elements.
 * @param[in,out] c_i  Imaginary part of the row c.
 * @param[in] a_r      Real part of the factors, one for each row of b.
 * @param[in] a_i      Imaginary part of the factors.
 * @param[in] b_r      Real part of the matrix b, stored by rows.
 * @param[in] b_i      Imaginary part of the matrix b.
 * @param[in] rows     Number of rows of b which are used.
 * @param[in] cols     Length of the rows of b (distance between them in the memory).
 * @param[in] n        Number of columns which are used.
 *
 * @ingroup matrix_fn_arith
 */
void mat_subtract_rows(real *c_r, real *c_i, const real *a_r, const real *a_i,
                       const real *b_r, const real *b_i, int rows, int cols, int n)
{
  real * RESTRICT cr = c_r;
  real * RESTRICT ci = c_i;
  int j;

  for( ; rows >= 4; rows -= 4, a_r += 4, a_i += 4, b_r += 4*(size_t)cols, b_i += 4*(size_t)cols)
  {
    ROW(0); ROW(1); ROW(2); ROW(3);
    for(j = 0; j < n; j ++)
    {
      cr[j] = (((cr[j] - RE(0)) - RE(1)) - RE(2)) - RE(3);
      ci[j] = (((ci[j] - IM(0)) - IM(1)) - IM(2)) - IM(3);
    }
  }
  for( ; rows > 0; rows --, a_r ++, a_i ++, b_r += cols, b_i += cols)
  {
    ROW(0);
    for(j = 0; j < n; j ++)
    {
      cr[j] -= RE(0);
      ci[j] -= IM(0);
    }
  }
}
