/*********************************************************************
  GH/12.04.95
mat matscal( mat Mr, mat Mi, real num_r, real num_i )
  Multiply a matrix with a complex number.

Changes:
  GH/12.04.95 - Creation

*********************************************************************/
/**
 * @file matscal.c
 * @brief Matrix: product with a number.
 */
#include <math.h>   
#include <stdio.h>
#include <stdlib.h>

#include "mat.h"

/**
 * @brief Multiply a matrix with a complex number: Mr = (num_r + i num_i) * Mi.
 *
 * @param[in,out] Mr  Matrix for the result, or NULL. It can be the same as @p Mi.
 * @param[in] Mi      Matrix of any type. The product of a real matrix with a complex
 *                    number is a complex matrix.
 * @param[in] num_r   Real part of the factor.
 * @param[in] num_i   Imaginary part of the factor.
 *
 * @return Result. It is not necessarily equal to the first argument: use the
 *         returned value.
 * @retval NULL if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *              program ends).
 *
 * @ingroup matrix_fn_arith
 */
mat matscal( mat Mr, mat Mi, real num_r, real num_i )
{
size_t n_elts;              /* number of elements which are stored */

/********************************************************************* 
  check input matrix 
*********************************************************************/

/* check validity of the input matrices */
 if (matcheck(Mi) < 1)
 {
#ifdef ERROR
  fprintf(STDERR," *** error (matscal): ivalid input matrix\n");
#endif
#ifdef EXIT_ON_ERROR
  exit(1);
#else
  return(NULL);
#endif
 }

/*********************************************************************
  copy Mi to Mr
*********************************************************************/

 Mr = matcop(Mr, Mi);
 n_elts = (Mr->mat_type == MAT_DIAG) ? (size_t)Mr->cols : (size_t)Mr->cols * Mr->rows;

/********************************************************************* 
  Perform multiplication 
*********************************************************************/
#ifdef CONTROL
  fprintf(STDCTR," (matscal) start multiplication \n");
#endif
  switch(Mr->num_type)
  {
/*
 real matrix
*/
   case (NUM_REAL):
   { 
    if( IS_EQUAL_REAL(num_i, 0.))         /* num is real */
    {
      register real *ptr_end;
      register real *ptrr;

#ifdef CONTROL
      fprintf(STDCTR," (matscal) entering real loop\n");
#endif
      for( ptrr = Mr->rel + 1, ptr_end = Mr->rel + n_elts;
           ptrr <= ptr_end; ptrr ++)
      { *ptrr *= num_r; }
    } /* if num_i == 0. */

    else                    /* num is complex */
    {
      register real *ptr_end;
      register real *ptrr, *ptri;

      Mr->iel = (real*)calloc( n_elts + 1, sizeof(real));
      if (Mr->iel == NULL)
      {
#ifdef ERROR
        fprintf(STDERR," *** error (matscal): allocation error\n");
#endif
#ifdef EXIT_ON_ERROR
        exit(1);
#else
        matfree(Mr);
        return(NULL);
#endif
      }
      Mr->num_type = NUM_COMPLEX;

      for( ptrr = Mr->rel + 1, ptri = Mr->iel + 1,
           ptr_end = Mr->rel + n_elts;
           ptrr <= ptr_end; ptrr ++, ptri ++)
      {
        *ptri = *ptrr * num_i;   /* imaginary part */
        *ptrr = *ptrr * num_r;   /* real part */
      }
    }
    break;
   }  /* case REAL */

/*
 complex matrix
*/
   case (NUM_COMPLEX):
   {
#ifdef CONTROL
     fprintf(STDCTR,"(matscal): entering complex loop\n");
#endif
    register real faux;
    register real *ptr_end;
    register real *ptrr, *ptri;

#ifdef CONTROL
    fprintf(STDCTR," (matscal) entering real loop\n");
#endif
    for( ptrr = Mr->rel + 1, ptri = Mr->iel + 1,
         ptr_end = Mr->rel + n_elts;
         ptrr <= ptr_end; ptrr ++, ptri ++)
    { 
      faux  = *ptrr * num_r - *ptri * num_i;   /* real part */
      *ptri = *ptrr * num_i + *ptri * num_r;   /* imaginary part */
      *ptrr = faux;
    }
    break;
   }  /* case COMPLEX */
  }   /* switch */

  return(Mr);

}  /* end of function matscal */
