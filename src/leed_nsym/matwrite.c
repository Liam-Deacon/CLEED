/*********************************************************************
  GH/07.08.95
  
  matwrite
     write matrix to a file.

  Changes:
GH/07.08.95 - Creation (copy from matext)
  
*********************************************************************/
/**
 * @file matwrite.c
 * @brief Matrix: write to a binary file.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mat.h"


/*======================================================================*/
/*======================================================================*/

/**
 * @brief Write a matrix to a binary file.
 *
 * The file contains the header, the real and, for a complex matrix, the imaginary
 * parts of the elements as they are stored in the memory. It can only be read with
 * matread() on the same type of computer.
 *
 * @param[in] M     Matrix. Diagonal matrices (MAT_DIAG) are not implemented.
 * @param[in] file  File, open for writing in binary mode.
 *
 * @return Total number of bytes.
 * @retval -1 if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *            program ends).
 *
 * @ingroup matrix_fn_io
 */
int matwrite(mat M, FILE *file)
{
unsigned int n_el;
int tot_size;

/********************************************************************
  Check the input matrix
********************************************************************/

 if (matcheck(M) < 1)
 {
#ifdef ERROR
  fprintf(STDERR," *** error (matwrite): input matrix does not exist \n");
#endif
#ifdef EXIT_ON_ERROR
  exit(1);
#else
  return(-1);
#endif
 }
 
/********************************************************************
 Diagonal Matrix:
********************************************************************/
 if (M->mat_type == MAT_DIAG) 
 {
#ifdef ERROR
  fprintf(STDERR,
   " *** error (matwrite): diagonal input matrix not implemented.\n");
#endif
#ifdef EXIT_ON_ERROR
  exit(1);
#else
  return(-1);
#endif
 }     /* if diagonal */

/********************************************************************
 Other matrix types:
********************************************************************/
 else
 {
/*
  First write matrix header
*/
   if( fwrite(M, sizeof(struct mat_str), 1, file) != 1 )
   {
#ifdef ERROR
 fprintf(STDERR,"*** error (matwrite): output error while writing header\n");
#endif
#ifdef EXIT_ON_ERROR
     exit(1);
#else
     return(-1);
#endif
   }

   tot_size = sizeof(struct mat_str);
   
/*
  Write real parts first (for real and complex matrices)
*/
   n_el = M->cols * M->rows;
   if( fwrite(M->rel+1, sizeof(real), n_el, file) != n_el )
   {
#ifdef ERROR
 fprintf(STDERR,"*** error (matwrite): output error while writing reals\n");
#endif
#ifdef EXIT_ON_ERROR
     exit(1);
#else
     return(-1);
#endif
   }
   tot_size += n_el * sizeof(real);

/*
  For complex matrix copy also imag. parts.
*/
   if(M->num_type == NUM_COMPLEX)
   {
     if( fwrite(M->iel+1, sizeof(real), n_el, file) != n_el )
     {
#ifdef ERROR
 fprintf(STDERR,"*** error (matwrite): output error while writing imags\n");
#endif
#ifdef EXIT_ON_ERROR
       exit(1);
#else
       return(-1);
#endif
     }
     tot_size += n_el * sizeof(real);
   } /* NUM_COMPLEX */
 }     /* else */

#ifdef CONTROL
 fprintf(STDCTR,"(matwrite): %d bytes written\n", tot_size);
#endif

 return(tot_size);
} /* end of function matwrite */
