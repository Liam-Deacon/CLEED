/*********************************************************************
GH/22.09.00
  file contains functions:

  c_ludcmp
  c_luinv
  c_lubksb

  (modified program from numerical recipes(NR))

Changes:
GH/20.07.97 - include output (inv_r/i) in the parameter list in order
            to avoid unfreed memory allocation.
GH/22.09.00 - include malloc.h at the top of file

*********************************************************************/

#include <math.h>
#include <stdio.h>
#include <malloc.h>

#include "mat.h"
#include "matrows.h"

/********************************************************************/

#define TINY 1.0e-20;

#define CAB2RI(a,b)  (a)*(a) + (b)*(b)

static int smaller(int a, int b) { return (a < b) ? a : b; }

int c_ludcmp( real *ar, real *ai, int * indx, int n )

/*
  Perform LU decomposition (first step of matrix inversion) for a 
  complex matrix Ar + i Ai. 

  parameters:
  ar, ai - input: pointers to the real and imaginary part of the matrix 
       to be inverted.
  indx - output: int vector which records the row permutation effected 
       by the partial pivoting (must be allocated with the right size).
  n  - input: dimension of matrix

  return value:
       +/- 1 depending on whether the number of row interchanges was
       even or odd, respectively.
       0     if failed.
      
  Given a NxN matrix A this routine replaces it by the LU decomposition 
  of a row-wise permutation of itself. A is output in LU arrangement 
  (NR eq. 2.3.14 ); 
  indx is an output vector which records the row permutation effected by 
  the partial pivoting. 
  The return value is +/- 1 depending on whether the number of row 
  interchanges was even or odd, respectively. This routine is used in 
  combination with "lubksb" to solve linear equations.
*/

{
int d = 1;
int i, j, c, first, last;       /* row, column, pivot, columns of a block */
int i_max;

real big, dum, inv_r, inv_i;
real *vv;                       /* implicit scaling of each row */

/* element (row, column), starting with 0 */
#define AR(row, col) ar[1 + (size_t)(row)*n + (col)]
#define AI(row, col) ai[1 + (size_t)(row)*n + (col)]

 vv = (real *)malloc( n * sizeof(real) );
 if(vv == NULL) return(0);

/* get implicit scaling information */
 for(i = 0; i < n; i ++)
 {
   big = 0.0;
   for(j = 0; j < n; j ++)
     if((dum = R_cabs(AR(i,j), AI(i,j))) > big) big = dum;
   if (IS_EQUAL_REAL(big, 0.0)) 
   {
#ifdef ERROR
     fprintf(STDERR," *** error (ludcmp): Singular matrix \n");
#endif
     free(vv);
     return(0);
   }
   vv[i] = 1.0/big;
 }

/* Blocks of columns: first decompose the block, then subtract its
   contribution from the columns on the right */
 for(first = 0; first < n; first = last)
 {
   last = smaller(first + MAT_BLOCK, n);

   for(c = first; c < last; c ++)
   {
/* search for the largest pivot element */
     big = 0.0;
     i_max = c;
     for(i = c; i < n; i ++)
       if( (dum = vv[i] * R_cabs(AR(i,c), AI(i,c))) >= big )
       {
         big = dum;
         i_max = i;
       }

     if(i_max != c)         /* interchange rows */
     {
       for(j = 0; j < n; j ++)
       {
         dum = AR(i_max,j); AR(i_max,j) = AR(c,j); AR(c,j) = dum;
         dum = AI(i_max,j); AI(i_max,j) = AI(c,j); AI(c,j) = dum;
       }
       d = -d;
       vv[i_max] = vv[c];
     }
     indx[c + 1] = i_max + 1;

/* 
  If the pivot element is zero the matrix is singular (at least to the 
  precision of the algorithm). For some applications on singular matrices 
  it is desirable to substitute TINY to zero.
*/
     if( IS_EQUAL_REAL(AR(c,c), 0.0) && IS_EQUAL_REAL(AI(c,c), 0.0) )
       AR(c,c) = TINY;     /* set only a small real part */

/* divide by the pivot element and subtract row c within the block */
     dum = CAB2RI(AR(c,c), AI(c,c));
     inv_r =   AR(c,c) / dum;
     inv_i = - AI(c,c) / dum;
     for(i = c + 1; i < n; i ++)
     {
       dum     = (AR(i,c) * inv_r) - (AI(i,c) * inv_i);
       AI(i,c) = (AR(i,c) * inv_i) + (AI(i,c) * inv_r);
       AR(i,c) = dum;
       mat_subtract_rows(&AR(i,c+1), &AI(i,c+1), &AR(i,c), &AI(i,c),
                         &AR(c,c+1), &AI(c,c+1), 1, n, last - c - 1);
     }
   }

/* columns on the right of the block */
   if(last < n)
     for(i = first + 1; i < n; i ++)
       mat_subtract_rows(&AR(i,last), &AI(i,last), &AR(i,first), &AI(i,first),
                         &AR(first,last), &AI(first,last), smaller(i, last) - first, n, n - last);
 }

#undef AR
#undef AI
 free(vv);
 return(d);
}    /* end of function c_ludcmp */

#undef TINY

/********************************************************************/

int c_luinv(real * inv_r, real * inv_i, 
            real * lu_r,  real * lu_i, int * indx, int n)

/*
 Solves the set of n linear equations A*X = b for a complex matrix A. 

 parameters:
 
  real * inv_r, * inv_i - (output) pointer to the result of the matrix
       inversion. The pointers must arlready be allocated with enough
       memory (n*n + 1) (not tested).
  real * lu_i, * lu_r - (input) pointer to the matrix to be inverted (as 
       LU decomposition as returned by c_ludcmp).
  indx - input: int vector which records the row permutation (as returned 
       by ludcmp)
  n  - input: dimension of matrix

  return value:
       1 if o.k.
       0 if failed (not implemented).

 Here A is input but not as the matrix A but rather as its LU decomposition
 lu_r + i*lu_i determined by the routine ludcmp. 
 indx is input as the permutation vector returned by ludcmp. 
 lu_r and lu_iu are not modified by this routine and can be reused for 
 successive calls for solutions of the equation system for with different 
 right-hand sides b. 
*/

{
int i, j, k, last;
int *col;                       /* columns of the unit matrix */
real norm, sumr, sumi;
real *x_r, *x_i;

/* element (row, column), starting with 0 */
#define X(x, row, col) x[(size_t)(row)*n + (col)]
#define LU(lu, row, col) lu[1 + (size_t)(row)*n + (col)]

 x_r = (real *)calloc( (size_t)n*n + 1, sizeof(real) );
 x_i = (real *)calloc( (size_t)n*n + 1, sizeof(real) );
 col = (int *)malloc( n * sizeof(int) );
 if( (x_r == NULL) || (x_i == NULL) || (col == NULL) )
 {
   free(x_r); free(x_i); free(col);
   return(0);
 }

/* Column i of X is column col[i] of the inverse matrix. In this order, the
   elements on the right of the diagonal are 0 in the first step. */
 for(i = 0; i < n; i ++)
 {
   col[i] = i;
   X(x_r,i,i) = 1.;
 }
 for(i = 0; i < n; i ++)
 {
   j = indx[i + 1] - 1;
   k = col[i]; col[i] = col[j]; col[j] = k;
 }

/* forward substitution (eq. 2.3.6 in NR) */
 for(k = 0; k < n; k = last)
 {
   last = smaller(k + MAT_BLOCK, n);
   for(i = k + 1; i < n; i ++)
     mat_subtract_rows(&X(x_r,i,0), &X(x_i,i,0), &LU(lu_r,i,k), &LU(lu_i,i,k),
                       &X(x_r,k,0), &X(x_i,k,0), smaller(i, last) - k, n, smaller(i, last));
 }

/* back-substitution (eq. 2.3.7 in NR) */
 for(i = n - 1; i >= 0; i --)
 {
   if(i < n - 1)
     mat_subtract_rows(&X(x_r,i,0), &X(x_i,i,0), &LU(lu_r,i,i+1), &LU(lu_i,i,i+1),
                       &X(x_r,i+1,0), &X(x_i,i+1,0), n - i - 1, n, n);
   norm = CAB2RI(LU(lu_r,i,i), LU(lu_i,i,i));
   for(j = 0; j < n; j ++)
   {
     sumr = X(x_r,i,j);
     sumi = X(x_i,i,j);
     X(x_r,i,j) = (sumr*LU(lu_r,i,i) + sumi*LU(lu_i,i,i)) / norm;
     X(x_i,i,j) = (sumi*LU(lu_r,i,i) - sumr*LU(lu_i,i,i)) / norm;
   }
 }

 for(i = 0; i < n; i ++)
   for(j = 0; j < n; j ++)
   {
     LU(inv_r,i,col[j]) = X(x_r,i,j);
     LU(inv_i,i,col[j]) = X(x_i,i,j);
   }

#undef X
#undef LU
 free(x_r); free(x_i); free(col);
 return(1);
}    /* end of function c_luinv */

/********************************************************************/

int c_lubksb (real * lur, real * lui, int * indx, 
              real * br,  real * bi, 
              int n)

/*
 (GH/20.06.94)
 Solves the set of n linear equations A*x = b for a complex matrix A. 

 parameters:
 
  lui, lur - input: pointer to the matrix to be inverted (as LU 
       decomposition as returned by c_ludcmp).
  indx - input: int vector which records the row permutation (as returned 
       by ludcmp)
  br, bi - input: pointer to the vector (length n) to be multiplied from the
       left side with the inverted matrix. 
     
  n  - input: dimension of matrix

  return value:
       1
       0, if failed.

 Here A is input but not as the matrix A but rather as its LU decomposition
 determined by the routine ludcmp. indx is input as the permutation vector
 returned by ludcmp. b is input as the right hand side vector b, and will be
 overwritten by the  solution vector X. 
 A and index are not modified by this routine 
 and can be left in place for successive calls with different right-hand 
 sides b. This routine takes into account the possibility that b will begin
 with many zero elements, so it is efficient for the use in matrix inversion.
*/

{
int i_i, i_r;

real sumr, sumi, dum;
real *ptrr1, *ptrr2, *ptr_end;  /* pointers used in innermost loops */
real *ptri1, *ptri2;            /* pointers used in innermost loops */

 i_i = 0;
 /* 
   When i_i is set to a positive value, it will become the index of the first
   nonvanishing element of b. We now do the forward substitution (eq. 2.3.6
   in NR). The only new wrinkle is to unscramble the permutation as we go.
 */

 for (i_r = 1; i_r <= n; i_r ++)   
 /* loop through b */
 {
   sumr = *(br + (indx[i_r] - 1)*n + 1);
   sumi = *(bi + (indx[i_r] - 1)*n + 1);

   *(br + (indx[i_r] - 1)*n + 1) = *(br + (i_r - 1)*n + 1);
   *(bi + (indx[i_r] - 1)*n + 1) = *(bi + (i_r - 1)*n + 1);

   if (i_i)
   {
     for (ptrr1 = lur  + (i_r - 1)*n + i_i, ptri1 = lui  + (i_r - 1)*n + i_i,
          ptrr2 = br + (i_i - 1)*n + 1, ptri2 = bi + (i_i - 1)*n + 1,
          ptr_end = lur + (i_r - 1)*n + i_r;
          ptrr1 < ptr_end; ptrr1 ++, ptrr2 += n, ptri1 ++, ptri2 += n)
     {
       sumr -= (*ptrr1 * *ptrr2) - (*ptri1 * *ptri2);
       sumi -= (*ptrr1 * *ptri2) + (*ptri1 * *ptrr2);
     }
   }
   else if( ! IS_EQUAL_REAL(sumr, 0.0) || 
            ! IS_EQUAL_REAL(sumi, 0.0) ) 
     i_i = i_r;
   /* 
     A non-zero element was encountered, from now on we will have to do the
     sums in the loop above.
   */

   *(br + (i_r - 1)*n + 1) = sumr;
   *(bi + (i_r - 1)*n + 1) = sumi;
 }

 /* back-substitution (eq. 2.3.7 in NR) */

 for (i_r = n; i_r >= 1; i_r --) 
 {
   sumr = *(br + (i_r - 1)*n + 1);
   sumi = *(bi + (i_r - 1)*n + 1);

   for (ptrr1 = lur  + (i_r - 1)*n + i_r + 1, 
        ptri1 = lui  + (i_r - 1)*n + i_r + 1,
        ptrr2 = br + i_r*n + 1, ptri2 = bi + i_r*n + 1,
        ptr_end = lur + (i_r - 1)*n + n;
        ptrr1 <= ptr_end; ptrr1 ++, ptrr2 += n, ptri1 ++, ptri2 += n )
   {
     sumr -= (*ptrr1 * *ptrr2) - (*ptri1 * *ptri2);
     sumi -= (*ptrr1 * *ptri2) + (*ptri1 * *ptrr2);
   }


   /* 
     Store a component of the solution vector x: b = sum/a(i,i)
   */
   dum = CAB2RI(*(lur + (i_r - 1)*n + i_r), *(lui + (i_r - 1)*n + i_r));
   *(br + (i_r - 1)*n + 1) =   
    (sumr* *(lur + (i_r-1)*n + i_r) + sumi* *(lui + (i_r-1)*n + i_r))/dum;
   *(bi + (i_r - 1)*n + 1) = 
    (sumi* *(lur + (i_r-1)*n + i_r) - sumr* *(lui + (i_r-1)*n + i_r))/dum;
 }
return(1);
}
/* end of function c_lubksb */

/********************************************************************/
