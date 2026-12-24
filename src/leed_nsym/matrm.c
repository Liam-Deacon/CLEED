/*********************************************************************
  GH/05.06.94
*********************************************************************/
/**
 * @file matrm.c
 * @brief Matrix: product of real square matrices in simple arrays.
 */

#include <math.h>
#include "mat.h"

/**
 * @brief Product of two real square matrices which are stored in arrays:
 * res = a1 * a2.
 *
 * The elements are stored by rows. As in the type mat, the first element has the
 * index 1.
 *
 * @param[out] res  Result, n * n + 1 numbers. It must not be the same array as the
 *                  factors.
 * @param[in]  a1   First factor.
 * @param[in]  a2   Second factor.
 * @param[in]  n    Number of rows and columns, at least 2. For n = 1, nothing is
 *                  calculated.
 *
 * @return @p res
 *
 * @ingroup matrix_fn_arith
 */
real * r_sqmul( real * res, real * a1, real * a2, int n)
{
long int nn;
long int i_r1, i_c2;

real *ptrr, *ptr_end;
register real *ptr1, *ptr2;

 nn = n*n;

#ifdef CONTROL
    fprintf(STDCTR," (matmul) entering real loop\n");
#endif
 for(ptrr = res + 1, i_r1 = 1; i_r1 < nn; i_r1 += n)
 for(i_c2 = 1; i_c2 <= n; ptrr ++, i_c2 ++ )
 {

   *ptrr = 0.;
   for(ptr1 = a1 + i_r1, ptr2 = a2 + i_c2, ptr_end = a1 + i_r1 + n;
       ptr1 < ptr_end ; ptr1 ++, ptr2 += n)
     *ptrr += *ptr1 * *ptr2;
 } 
 return(res);
}
