/*********************************************************************
  GH/24.08.94 
  file contains functions:

  leed_ms_yp_yxp            (22.08.94)
     Create the transformation matrix from angular momentum space 
     into k-space: Y*lm(k+).

  leed_ms_yp_yxm            (22.08.94)
     Create the transformation matrix from angular momentum space 
     into k-space: Y*lm(k-).

  leed_ms_yp_ym             (10.04.95)
     Create the transformation matrix from k-space into angular
     momentum space for negative k_z: Ylm(k-).

Changes:
GH/22-24.08.94 - Creation
GH/10.04.95 - correction in leed_ms_yp_ym (remove offm)

*********************************************************************/
/**
 * @file lmsypy.c
 * @brief Multiple scattering: transposed and conjugated matrices of the spherical harmonics.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "leed.h"


/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the matrix which transforms plane waves in the direction of +z into
 * spherical waves: @f$ Y^*_{lm}(\mathbf{k}^+) @f$.
 *
 * The function uses
 *
 * @f[ Y^*_{lm}(\mathbf{k}^+) = (-1)^m Y_{l,-m}(\mathbf{k}^+) @f]
 *
 * instead of a real conjugation. So @f$ \cos \theta @f$ is not conjugated, which is
 * complex because of the damping.
 *
 * Each row belongs to a pair (l,m) in the natural order, each column to a beam:
 *
 * | (l,m) / k | k1         | k2         | ... |
 * |-----------|------------|------------|-----|
 * | (0,0)     | Y*00(k1)   | Y*00(k2)   | ... |
 * | (1,-1)    | Y*1-1(k1)  | Y*1-1(k2)  | ... |
 * | (1,0)     | Y*10(k1)   | Y*10(k2)   | ... |
 * | ...       |            |            |     |
 *
 * @param[in,out] Yxmat  Matrix for the result, or NULL.
 * @param[in] Ymat       Matrix @f$ Y_{lm}(\mathbf{k}^+) @f$ from leed_ms_ymat().
 *
 * @return Matrix with (l_max+1)^2 rows and one column for each beam. It is not
 *         necessarily equal to the first argument: use the returned value.
 *
 * @ingroup leed_fn_scatter
 */
mat leed_ms_yp_yxp ( mat Yxmat, mat Ymat)
{
int l,m;                       /* l,m quantum numbers */
int l_max;
int offl, offm;                /* offsets in the arrays Ymat and Yxmat */
int size;

real *buffer;

real *ptr, *ptr_end;

/*
  Check arguments:
*/

/*
  Copy transposed of Ymat into Yxmat
  - the rows of Yxmat have now the same (l,m) quantum numbers.
    Yxmat->cols = number of k values.
    Yxmat->rows = number of (l,m) pairs.
  - allocate a buffer of the size of one row.
  - find l_max;
*/

 Yxmat = mattrans( Yxmat, Ymat);

 size = Yxmat->cols * sizeof(real);
 buffer = (real*)leed_need(malloc(size));
 
 l_max = (int)(R_sqrt((real) Yxmat->rows ) + 0.1) - 1;
#ifdef CONTROL
 fprintf(STDCTR,"(leed_ms_yp_yxp): l_max = %2d\n", l_max);
#endif

/*
  Loop over l,m (l>0, m>0):
  - exchange rows of m with -m
*/

 for( l = 1, offl =  2*Yxmat->cols + 1; l <= l_max; 
      l ++,  offl += 2*l* Yxmat->cols)
 {
   for( m = 1, offm = Yxmat->cols; m <= l; m++, offm += Yxmat->cols)
   {
   /* 
     Exchange row m with row -m 
     Change sign, if m is odd.
   */
     memcpy(buffer,               Yxmat->rel+offl+offm, size);
     memcpy(Yxmat->rel+offl+offm, Yxmat->rel+offl-offm, size);
     memcpy(Yxmat->rel+offl-offm, buffer              , size);
    
     memcpy(buffer,               Yxmat->iel+offl+offm, size);
     memcpy(Yxmat->iel+offl+offm, Yxmat->iel+offl-offm, size);
     memcpy(Yxmat->iel+offl-offm, buffer              , size);

     if (ODD(m))
     {
       for( ptr = Yxmat->rel+offl+offm, ptr_end = ptr + Yxmat->cols; 
            ptr < ptr_end; ptr ++) *ptr = -*ptr;
       for( ptr = Yxmat->rel+offl-offm, ptr_end = ptr + Yxmat->cols; 
            ptr < ptr_end; ptr ++) *ptr = -*ptr;

       for( ptr = Yxmat->iel+offl+offm, ptr_end = ptr + Yxmat->cols; 
            ptr < ptr_end; ptr ++) *ptr = -*ptr;
       for( ptr = Yxmat->iel+offl-offm, ptr_end = ptr + Yxmat->cols; 
            ptr < ptr_end; ptr ++) *ptr = -*ptr;
     }
   }  /* m */
 }  /* l */

 free(buffer);
 return(Yxmat);
}
 
/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the matrix which transforms plane waves in the direction of -z into
 * spherical waves: @f$ Y^*_{lm}(\mathbf{k}^-) @f$.
 *
 * As leed_ms_yp_yxp(), but with
 *
 * @f[ Y^*_{lm}(\mathbf{k}^-) = (-1)^l Y_{l,-m}(\mathbf{k}^+) @f]
 *
 * @param[in,out] Yxmat  Matrix for the result, or NULL.
 * @param[in] Ymat       Matrix @f$ Y_{lm}(\mathbf{k}^+) @f$ from leed_ms_ymat().
 *
 * @return Matrix with (l_max+1)^2 rows and one column for each beam. It is not
 *         necessarily equal to the first argument: use the returned value.
 *
 * @ingroup leed_fn_scatter
 */
mat leed_ms_yp_yxm ( mat Yxmat, mat Ymat)
{
int l,m;                       /* l,m quantum numbers */
int l_max;
int offl, offm;                /* offsets in the arrays Ymat and Yxmat */
int size;

real *buffer;

real *ptr, *ptr_end;

/*
  Check arguments:
*/

/*
  Copy transposed of Ymat into Yxmat
  - the rows of Yxmat have now the same (l,m) quantum numbers.
    Yxmat->cols = number of k values.
    Yxmat->rows = number of (l,m) pairs.
  - allocate a buffer of the size of one row.
  - find l_max;
*/
 Yxmat = mattrans( Yxmat, Ymat);

 size = Yxmat->cols * sizeof(real);
 buffer = (real*)leed_need(malloc(size));
 
 l_max = (int)(R_sqrt((real) Yxmat->rows ) + 0.1) - 1;

#ifdef CONTROL
 fprintf(STDCTR,"(leed_ms_yp_yxm): l_max = %2d\n", l_max);
#endif

/*
  Loop over l,m (l>0, m>0):
  - exchange rows of m with -m
*/

 for( l = 1, offl =  2*Yxmat->cols + 1; l <= l_max; 
      l ++,  offl += 2*l* Yxmat->cols)
 {
   for( m = 1, offm = Yxmat->cols; m <= l; m++, offm += Yxmat->cols)
   {
 /* 
   Exchange row m with row -m 
 */
     memcpy(buffer,               Yxmat->rel+offl+offm, size);
     memcpy(Yxmat->rel+offl+offm, Yxmat->rel+offl-offm, size);
     memcpy(Yxmat->rel+offl-offm, buffer              , size);
    
     memcpy(buffer,               Yxmat->iel+offl+offm, size);
     memcpy(Yxmat->iel+offl+offm, Yxmat->iel+offl-offm, size);
     memcpy(Yxmat->iel+offl-offm, buffer              , size);
   }  /* m */

 /* 
   Change the sign of all rows with the same l, if this is odd.
 */
   if (ODD(l))
   {
     for( ptr = Yxmat->rel+offl-(l*Yxmat->cols), 
          ptr_end = ptr + (2*l + 1)*Yxmat->cols; 
          ptr < ptr_end; ptr ++) 
       *ptr = -*ptr;
     for( ptr = Yxmat->iel+offl-(l*Yxmat->cols), 
          ptr_end = ptr + (2*l + 1)*Yxmat->cols; 
          ptr < ptr_end; ptr ++) 
       *ptr = -*ptr;
   }
 }  /* l */

 free(buffer);
 return(Yxmat);
}
 
/*======================================================================*/
/*======================================================================*/

/**
 * @brief Calculate the matrix which transforms spherical waves into plane waves in the
 * direction of -z: @f$ Y_{lm}(\mathbf{k}^-) @f$.
 *
 * @f[ Y_{lm}(\mathbf{k}^-) = (-1)^{l+m} \, Y_{lm}(\mathbf{k}^+) @f]
 *
 * @param[in,out] Ymmat  Matrix for the result, or NULL.
 * @param[in] Ypmat      Matrix @f$ Y_{lm}(\mathbf{k}^+) @f$ from leed_ms_ymat().
 *
 * @return Matrix with one row for each beam and (l_max+1)^2 columns, see
 *         leed_ms_ymat(). It is not necessarily equal to the first argument: use the
 *         returned value.
 *
 * @ingroup leed_fn_scatter
 */
mat leed_ms_yp_ym ( mat Ymmat, mat Ypmat)
{
int l,m;                       /* l,m quantum numbers */
int l_max;
int offl;                      /* offsets in the arrays Ymmat and Ypmat */

real *ptr, *ptr_end;

/*
  Check arguments:
*/

/*
  Copy Ypmat into Ymmat
  - the columns of Ymmat have the same (l,m) quantum numbers.
    Ymmat->rows = number of k values.
    Ymmat->cols = number of (l,m) pairs.
  - find l_max;
*/

 Ymmat = matcop( Ymmat, Ypmat);

 l_max = (int)(R_sqrt((real) Ymmat->cols ) + 0.1) - 1;
#ifdef CONTROL
 fprintf(STDCTR,"(leed_ms_yp_ym): l_max = %2d\n", l_max);
#endif

/*
  Loop over l,m (l>0, m>0):
*/

 for( l = 1, offl = 3; l <= l_max; l ++, offl += 2*l )
 {
   /*
     Special treatment for m = 0
   */
   if(ODD(l))
   {
     ptr_end = Ymmat->rel + Ymmat->cols*Ymmat->rows;
     for( ptr = Ymmat->rel+offl; ptr <= ptr_end; ptr +=Ymmat->cols) 
       *ptr = -*ptr;

     ptr_end = Ymmat->iel + Ymmat->cols*Ymmat->rows;
     for( ptr = Ymmat->iel+offl; ptr <= ptr_end; ptr +=Ymmat->cols) 
       *ptr = -*ptr;
   }

   for( m = 1; m <= l; m++)
   {
   /* 
     Change sign, if (l+m) is odd.
   */
     if(ODD(l+m))
     {
     ptr_end = Ymmat->rel + Ymmat->cols*Ymmat->rows;
     for( ptr = Ymmat->rel+offl+m; ptr <= ptr_end; ptr +=Ymmat->cols) 
       *ptr = -*ptr;
     for( ptr = Ymmat->rel+offl-m; ptr <= ptr_end; ptr +=Ymmat->cols) 
       *ptr = -*ptr;

     ptr_end = Ymmat->iel + Ymmat->cols*Ymmat->rows;
     for( ptr = Ymmat->iel+offl+m; ptr <= ptr_end; ptr +=Ymmat->cols) 
       *ptr = -*ptr;
     for( ptr = Ymmat->iel+offl-m; ptr <= ptr_end; ptr +=Ymmat->cols) 
       *ptr = -*ptr;
     }
   }  /* odd (l+m)'s */
 }  /* l */

 return(Ymmat);
}
 
/*======================================================================*/
/*======================================================================*/
