/*********************************************************************
  matlu.c

  Inverse of a complex matrix by Gaussian elimination.

  With a permutation P of the rows, A is the product of a lower and an
  upper triangular matrix: P A = L U, where the diagonal elements of L
  are 1. Then U X = L^-1 gives the inverse A^-1 = X P.

  Both steps split the matrix into halves until a few columns or rows are
  left (S. Toledo, SIAM J. Matrix Anal. Appl. 18 (1997) 1065). Nearly all
  operations are therefore products of matrices, for which matrows.c has
  fast loops. With the CMake option WITH_BLAS, a library calculates the
  large ones.

  The pivot of a column is the largest element compared with the size of
  its row in A. In LEED, the size of the rows differs by many orders of
  magnitude. Without this comparison, as in the libraries LAPACK and GSL,
  the inverse can be completely wrong.
*********************************************************************/
/**
 * @file matlu.c
 * @brief Matrix: LU decomposition and inversion of a complex matrix.
 */

#include <float.h>
#include <math.h>
#include <stdlib.h>

#include "mat.h"
#include "matrows.h"
/* In WebAssembly, the loops of matrows.c are faster than a library (OpenBLAS 0.3.34:
   factor 1.6 for products, 2.7 for the inverse). */
#if defined(USE_BLAS) && ! defined(__EMSCRIPTEN__)
#define BLAS_PRODUCTS
#include "matblas.h"
#endif

/* columns or rows which are not split any more */
#define SMALL 8

/* a part of a matrix which is stored by rows of the length cols */
typedef struct
{
  real *r, *i;
  int cols;
} part;

static part at(part m, int row, int col)
{
  m.r += (size_t)row * m.cols + col;
  m.i += (size_t)row * m.cols + col;
  return m;
}

/* Modulus of a complex number. With |re| + |im| instead, elements of L could be
   larger than 1, and rounding errors would grow faster. */
static real size(real re, real im) { return R_hypot(re, im); }

/* C -= A B for C(rows,n), A(rows,len) and B(len,n) */
static void subtract_product(part c, part a, part b, int rows, int len, int n)
{
  int row, k;

#ifdef BLAS_PRODUCTS
  if( (rows >= MAT_BLAS_MIN) && (len >= MAT_BLAS_MIN) && (n >= MAT_BLAS_MIN) )
  {
    mat_blas_subtract(c.r, c.i, c.cols, a.r, a.i, a.cols, b.r, b.i, b.cols, rows, len, n);
    return;
  }
#endif

  for(k = 0; k < len; k += MAT_BLOCK)
  {
    const part a_k = at(a, 0, k), b_k = at(b, k, 0);
    const int block = (len - k < MAT_BLOCK) ? len - k : MAT_BLOCK;

    for(row = 0; row < rows; row ++)
    {
      const part to = at(c, row, 0), factors = at(a_k, row, 0);
      mat_subtract_rows(to.r, to.i, factors.r, factors.i, b_k.r, b_k.i, block, b_k.cols, n);
    }
  }
}

/* multiply n numbers by 1/(re + i im) */
static void divide(part x, int n, real re, real im)
{
  const real scale = 1. / size(re, im);          /* no overflow of the square */
  const real s_r = re * scale, s_i = im * scale;
  const real norm = scale / (s_r * s_r + s_i * s_i);
  const real inv_r = s_r * norm, inv_i = - s_i * norm;
  int j;

  for(j = 0; j < n; j ++)
  {
    const real x_r = x.r[j];
    x.r[j] = x_r * inv_r - x.i[j] * inv_i;
    x.i[j] = x_r * inv_i + x.i[j] * inv_r;
  }
}

static void exchange(real *x, real *y, int n)
{
  int j;

  for(j = 0; j < n; j ++)
  {
    const real old = x[j];
    x[j] = y[j];
    y[j] = old;
  }
}

/* X = L^-1 X for the lower triangle of l without its diagonal (1), n rows.
   The columns of X from "zero" on are 0 in the first row, those from "zero" + 1
   on in the second one etc.; zero = m if this is not the case. */
static void solve_lower(part l, part x, int n, int zero, int m)
{
  int row;

  if(n <= SMALL)
  {
    for(row = 1; row < n; row ++)
      subtract_product(at(x, row, 0), at(l, row, 0), x, 1, row, (zero + row < m) ? zero + row : m);
  }
  else
  {
    const int half = n / 2;

    solve_lower(l, x, half, zero, m);
    subtract_product(at(x, half, 0), at(l, half, 0), x, n - half, half, (zero + half < m) ? zero + half : m);
    solve_lower(at(l, half, half), at(x, half, 0), n - half, (zero + half < m) ? zero + half : m, m);
  }
}

/* X = U^-1 X for the upper triangle of u with its diagonal, n rows, m columns */
static void solve_upper(part u, part x, int n, int m)
{
  int row;

  if(n <= SMALL)
  {
    for(row = n - 1; row >= 0; row --)
    {
      const part diagonal = at(u, row, row), x_row = at(x, row, 0);
      subtract_product(x_row, at(diagonal, 0, 1), at(x_row, 1, 0), 1, n - 1 - row, m);
      divide(x_row, m, *diagonal.r, *diagonal.i);
    }
  }
  else
  {
    const int half = n / 2;

    solve_upper(at(u, half, half), at(x, half, 0), n - half, m);
    subtract_product(x, at(u, 0, half), at(x, half, 0), half, n - half, m);
    solve_upper(u, x, half, m);
  }
}

/* Decomposition of n columns of a from the row and column "first" on.

   a:     the whole matrix. Its rows from "first" on have the final L on the left
          of the column "first".
   total: number of rows of a
   scale: 1/size of the rows
   order: rows of the original matrix in their new order

   Return value: 1 if o.k., 0 if the matrix is singular. */
static int decompose(part a, int total, int first, int n, real *scale, int *order)
{
  if(n == 1)
  {
    const part column = at(a, 0, first);
    real largest = 0.;
    int row, pivot = first;

    for(row = first; row < total; row ++)
    {
      const part x = at(column, row, 0);
      const real relative = size(*x.r, *x.i) * scale[row];
      if( !(relative <= largest) )            /* also for NaN, which stays visible */
      {
        largest = relative;
        pivot = row;
      }
    }
    if(largest == 0.) return(0);

    if(pivot != first)
    {
      const part x = at(a, first, 0), y = at(a, pivot, 0);
      const int number = order[first];

      exchange(x.r, y.r, total);
      exchange(x.i, y.i, total);
      order[first] = order[pivot];
      order[pivot] = number;
      exchange(scale + first, scale + pivot, 1);
    }

    {
      const part diagonal = at(column, first, 0);
      for(row = first + 1; row < total; row ++)
        divide(at(column, row, 0), 1, *diagonal.r, *diagonal.i);
    }
    return(1);
  }
  else
  {
    const int half = n / 2, middle = first + half;

    if( !decompose(a, total, first, half, scale, order) ) return(0);

    /* the columns on the right: first the rows of U, then the rest */
    solve_lower(at(a, first, first), at(a, first, middle), half, n - half, n - half);
    subtract_product(at(a, middle, middle), at(a, middle, first), at(a, first, middle),
                     total - middle, half, n - half);

    return( decompose(a, total, middle, n - half, scale, order) );
  }
}

/**
 * @brief Inverse of the complex matrix a_r + i a_i.
 *
 * With a permutation P of the rows, A is the product of a lower and an upper
 * triangular matrix: P A = L U, where the diagonal elements of L are 1. Then
 * U X = L^-1 gives the inverse A^-1 = X P. Both steps split the matrix into halves
 * until a few columns or rows are left (S. Toledo, SIAM J. Matrix Anal. Appl. 18
 * (1997) 1065).
 *
 * The pivot of a column is the largest element compared with the size of its row in
 * A. This is necessary because the size of the rows differs by many orders of
 * magnitude in LEED.
 *
 * @param[out] inv_r    Real part of the inverse, stored in the same way as a. It is not
 *                      changed if the function fails.
 * @param[out] inv_i    Imaginary part of the inverse.
 * @param[in,out] a_r   Real part of the matrix with n rows and columns, stored by
 *                      rows (the first index is 0). It is overwritten.
 * @param[in,out] a_i   Imaginary part of the matrix. It is overwritten.
 * @param[in] n         Number of rows and columns.
 *
 * @retval 1 if o.k. (also for n = 0).
 * @retval 0 if a pivot or a row is 0 (or below about 1e-308), or if there is not enough
 *           memory. Rounding can hide that a matrix is singular, then the numbers of the
 *           inverse are very large.
 *
 * @ingroup matrix_fn_arith
 */
int mat_inverse(real *inv_r, real *inv_i, real *a_r, real *a_i, int n)
{
  part a, x;
  real *scale = (real *)malloc((size_t)n * sizeof(real));
  int *order = (int *)malloc((size_t)n * sizeof(int));
  real *work = (real *)calloc(2 * (size_t)n * n, sizeof(real));
  int row, col, ok = (n > 0) && (scale != NULL) && (order != NULL) && (work != NULL);

  a.r = a_r;  a.i = a_i;                             a.cols = n;
  x.r = work; x.i = ok ? work + (size_t)n * n : NULL; x.cols = n;

  for(row = 0; ok && row < n; row ++)
  {
    const part a_row = at(a, row, 0);
    real largest = 0.;

    for(col = 0; col < n; col ++)
    {
      const real element = size(a_row.r[col], a_row.i[col]);
      if(element > largest) largest = element;
    }
    order[row] = row;
    if(largest < 1. / DBL_MAX) ok = 0;      /* 0, or too small to divide by it */
    else scale[row] = 1. / largest;
  }

  if(ok) ok = decompose(a, n, 0, n, scale, order);

  if(ok)
  {
    for(row = 0; row < n; row ++) *at(x, row, row).r = 1.;
    solve_lower(a, x, n, 1, n);
    solve_upper(a, x, n, n);

    for(row = 0; row < n; row ++)
      for(col = 0; col < n; col ++)
      {
        const size_t to = (size_t)row * n + order[col], from = (size_t)row * n + col;
        inv_r[to] = x.r[from];
        inv_i[to] = x.i[from];
      }
  }

  free(scale);
  free(order);
  free(work);
  return(ok || (n == 0));
}
