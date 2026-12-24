/*********************************************************************
  GH/10.06.94
  
  mathead (int cols, int rows, int num_type)
     allocate memory for a cols x rows matrix of type num_type.
     return value: pointer to the matrix (mat) (is successful)
                   NULL else.

*********************************************************************/
/**
 * @file mathead.c
 * @brief Matrix: older function which allocates a matrix (not part of the programs).
 */

#include <stdio.h>
#include "mat.h"


/**
 * @brief Allocate only the header of a matrix (not part of the programs).
 *
 * There is no memory for elements, and the magic number is not set. Use matalloc()
 * instead.
 *
 * @param[in] cols      Number of columns.
 * @param[in] rows      Number of rows.
 * @param[in] num_type  Type of the elements.
 *
 * @return New matrix header.
 */
mat mathead(int cols, int rows, int num_type)
{
mat M;

 M = (mat)malloc(sizeof(struct mat_str));
 
 M->cols = cols;
 M->rows = rows;
 if (M->cols == M->rows) M->mat_type = MAT_SQUARE;
 else                    M->mat_type = MAT_NORMAL;

 M->num_type = num_type;

 M->iel = NULL;
 M->rel = NULL;
 
 
 return(M);
}  /* end of function matalloc */
