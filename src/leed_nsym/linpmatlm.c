/**************************************************************
GH/04.05.2000
file contains function:

     leed_inp_mat_lm

read matrix elements which are specified through their (lm) quantum
numbers and store in natural order.

**************************************************************/
/**
 * @file linpmatlm.c
 * @brief Input: read a scattering matrix which is not diagonal.
 */
#include<stdio.h>
#include<string.h>
#include<malloc.h>
#include <stdlib.h>
#include <math.h>

#include <mat.h>

/********************************************************************/

   /**
 * @brief Read matrix elements which are given by their quantum numbers (l,m) and
 * store them in the natural order.
 *
 * This is a scattering matrix of a single atom or a complex of atoms which is not
 * diagonal, for example because the vibrations are anisotropic. Format of the
 * file:
 *
 * @code{.txt}
 * #
 * # (optional leading comment lines)
 * #
 * <l_max> <energy>
 * l1 m1 l2 m2 i1 i2  <real part> <imag. part>
 * l1 m1 l2 m2 i1 i2  <real part> <imag. part>
 *   .
 *   .
 * @endcode
 *
 * The energy is given in Hartree. Each element is multiplied with
 * @f$ \sqrt{2 E} @f$. The element (l1,m1;l2,m2) is stored in row
 * l1*(l1+1) + m1 + 1 and column l2*(l2+1) + m2 + 1.
 *
 * @param[in,out] Mat    Matrix for the result, or NULL.
 * @param[in] l_max      Largest quantum number l of the result. Elements of the
 *                       file with a larger l are not used, missing elements are 0.
 * @param[in] filename   Name of the file.
 *
 * @return Complex square matrix with (l_max+1)^2 rows. It is not necessarily equal
 *         to the first argument: use the returned value.
 *
 * @note The function is only used in lpcmktlnd_read.c, which is not part of the
 *       programs. The program ends if the file cannot be read.
 *
 * @ingroup leed_fn_input
 */
mat leed_inp_mat_lm(mat Mat, int l_max, const char *filename)
{

int iaux, iaux1, iaux2;
int i_str;
int l_max_in;
int l1, l2, m1, m2;
int pos_1, pos_2 ;
real eng;
real r_part, i_part;

char linebuffer[STRSZ];

FILE *inp_stream;

/********************************************************************
 Open input file.
********************************************************************/

 if((inp_stream = fopen(filename,"r")) == NULL)
 {
#ifdef ERROR
   fprintf(STDERR,"\n*** error (leed_inp_mat_lm): could not open file \"%s\"\n",
   filename);
#endif
   exit(1);
 } 

/********************************************************************
  Read the first line of the input file which contains the
  energie and the maximum l quantum number (lmax).
********************************************************************/

 do
 {
   if( fgets(linebuffer, STRSZ, inp_stream) == NULL) *linebuffer = '\0';
 } while( *linebuffer == '#');

 if ( *linebuffer == '\0')     /* EOF found */
 {
#ifdef ERROR
   fprintf(STDERR, "\n*** error (leed_inp_mat_lm): unexpected EOF found while reading file \"%s\"\n", filename);
#endif
   exit(1);
 }
   
#ifdef REAL_IS_DOUBLE
 else if( sscanf(linebuffer, "%d %lf", &l_max_in, &eng) < 2)
#endif
#ifdef REAL_IS_FLOAT
 else if( sscanf(linebuffer, "%d %f",  &l_max_in, &eng) < 2)
#endif
 {
#ifdef ERROR
   fprintf(STDERR, 
   "\n*** error (leed_inp_mat_lm): improper input line in file \"%s\":\n%s", 
   filename, linebuffer);
#endif
     exit(1);
 }

#ifdef WARNING
 if (l_max_in > l_max)
   fprintf(STDWAR,
   " * warning (leed_inp_mat_lm): dataset of input file is greater than specified matrix (l_max: input %d, matrix %d)\n",
   l_max_in, l_max);
#endif

 eng = R_sqrt(2* eng);

#ifdef CONTROL
 fprintf(STDCTR, " (leed_inp_mat_lm): l_max_in: %d, eng %f)\n", l_max_in, eng);
#endif


/**********************************************************************
     allocate memory
**********************************************************************/

    iaux = (l_max + 1)*(l_max + 1);
    Mat = matalloc( Mat, iaux, iaux, NUM_COMPLEX);

/**********************************************************************
 Read the next lines and store each matrix element:
 Design:

  (l1, m1)   (l2,m2)   (real part)   (imaginary part)    

  matrixposition 1: (l1 + 1)l1 + m1 + 1 
  matrixposition 2: (l2 + 2)l2 + m2 + 1

**********************************************************************/

 while(fgets(linebuffer,STRSZ,inp_stream) != NULL)
 {
   i_str = 0;
   while(*(linebuffer+i_str) == ' ')i_str++;
#ifdef REAL_IS_DOUBLE
   iaux = sscanf(linebuffer+i_str,"%d %d %d %d %d %d %lf %lf",
#endif
#ifdef REAL_IS_FLOAT
   iaux = sscanf(linebuffer+i_str,"%d %d %d %d %d %d %f %f",
#endif

    &l1, &m1, &l2, &m2, &iaux1, &iaux2, &r_part, &i_part );

    if (iaux == EOF) continue;                                 /* blank line */
    if ((iaux != 8) || (abs(m1) > l1) || (abs(m2) > l2))
    {
#ifdef ERROR
      fprintf(STDERR, "\n*** error (leed_inp_mat_lm): improper input line in file \"%s\":\n%s", filename, linebuffer);
#endif
      exit(1);
    }

    if ((l1 <= l_max) && (l2 <= l_max))
    {
      pos_1 = (l1 + 1)*l1 + m1 + 1;
      pos_2 = (l2 + 1)*l2 + m2 + 1;

      RMATEL(pos_1,pos_2, Mat) = eng * r_part ;
      IMATEL(pos_1,pos_2, Mat) = eng * i_part ;
    }


 }/* Ende while */

 fclose(inp_stream);
   
 return(Mat);

}/* Ende input */
