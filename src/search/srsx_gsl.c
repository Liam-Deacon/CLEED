/***********************************************************************
GH/29.12.95
 File contains:

  sr_sx(int ndim, real dpos, char *bak_file, char *log_file)
 Perform a search according to the SIMPLEX METHOD
 (using the GNU Scientific Library)

 NOT PART OF ANY BUILD, AND NOT FINISHED: sr_amoeba_gsl (sramoeba_gsl.c)
 does not use the start simplex, and does not return the last one.
 csearch uses srsx.c.

 Modified:
GH/23.08.95
GH/29.12.95 - insert dpos in parameter list: initial displacement
              can be specified through a command line option.
LD/01.07.2014 - modified for compatibility with GSL.
LD/25.12.2026 - loops for the start and the final simplex written again,
                size of the arrays: ndim+1 corners.

***********************************************************************/

#include <stdio.h>
#include <strings.h>
#include <math.h>
#include <stdlib.h>
#include <gsl/gsl_vector.h>
#include <gsl/gsl_matrix.h>
#include "search.h"

/**********************************************************************/

/* One line of the log file: the parameters and the function value */
static void write_values(FILE *log_stream, const gsl_vector *par, real value)
{
 size_t i;

 for (i = 0; i < par->size; i++) fprintf(log_stream, "%7.4f ", gsl_vector_get(par, i));
 fprintf(log_stream, "%7.4f\n", value);
}

/**********************************************************************/

void sr_sx_gsl(size_t ndim, real dpos, char *bak_file, char *log_file)

/***********************************************************************
  SIMPLEX METHOD
***********************************************************************/
{

size_t i_par;
size_t mpar, nfunc=0;
real faux;

gsl_vector *x = gsl_vector_alloc(ndim);
gsl_vector *y = gsl_vector_alloc(ndim+1);
gsl_matrix *p = gsl_matrix_alloc(ndim+1, ndim);

FILE *log_stream;

/***********************************************************************
  SIMPLEX METHOD
***********************************************************************/

 if( (log_stream = fopen(log_file, "a")) == NULL) { OPEN_ERROR(log_file); }
 fprintf(log_stream,"=> SIMPLEX SEARCH:\n\n");

/***********************************************************************
  Set up vertex if no vertex file was specified, read vertex otherwise.
***********************************************************************/

 mpar = ndim + 1;

 if(strncmp(bak_file, "---", 3) == 0)
 {
   fprintf(log_stream,"=> Set up vertex:\n");
   fclose(log_stream);

   /* first corner: all parameters are zero. Each other corner has one parameter which is dpos. */
   for (i_par = 0; i_par < mpar; i_par++)
   {
     gsl_vector_set_zero(x);
     if (i_par > 0) gsl_vector_set(x, i_par-1, dpos);
     gsl_matrix_set_row(p, i_par, x);

     #ifdef CONTROL
       fprintf(STDCTR,"(sr_sx): Calculate function for vertex(%zu)\n", i_par);
     #endif

     gsl_vector_set(y, i_par, sr_evalrf_gsl(x));
   }
 }
 else
 {
   fprintf(log_stream, "=> Read vertex from \"%s\":\n", bak_file);
   sr_rdver_gsl(bak_file, y, p);
   fclose(log_stream);
 }

/***********************************************************************
  Enter amoeba
***********************************************************************/

 #ifdef CONTROL
   fprintf(STDCTR, "(sr_sx_gsl): Enter amoeba\n");
 #endif

 if( (log_stream = fopen(log_file, "a")) == NULL) { OPEN_ERROR(log_file); }
 fprintf(log_stream, "=> Start search (abs. tolerance = %.3e)\n", R_TOLERANCE);
 fclose(log_stream);

 sr_amoeba_gsl(p, y, R_TOLERANCE, &nfunc);

/***********************************************************************
  Write final results to log file
***********************************************************************/

 #ifdef CONTROL
   fprintf(STDCTR, "(sr_sx_gsl): %zu function evaluations in sr_amoeba_gsl\n",
           nfunc);
 #endif

 if( (log_stream = fopen(log_file, "a")) == NULL) { OPEN_ERROR(log_file); }

 fprintf(log_stream, "\n=> No. of function evaluations in sr_amoeba_gsl: %3zu\n",
         nfunc);
 fprintf(log_stream, "=> Corners of the last simplex, with R factor + penalty:\n");

/* x and faux collect the sums for the mean values */
 gsl_vector_set_zero(x);
 faux = 0.;
 for (i_par = 0; i_par < mpar; i_par++)
 {
   gsl_vector_const_view corner = gsl_matrix_const_row(p, i_par);

   fprintf(log_stream, "%3zu%c", i_par+1, (i_par == 0) ? ':' : ' ');
   write_values(log_stream, &corner.vector, gsl_vector_get(y, i_par));
   gsl_vector_add(x, &corner.vector);
   faux += gsl_vector_get(y, i_par);
 }

 gsl_vector_scale(x, 1./mpar);
 fprintf(log_stream, "\navg:");
 write_values(log_stream, x, faux/mpar);

 fclose(log_stream);

 /* free memory */
 gsl_matrix_free(p);
 gsl_vector_free(x);
 gsl_vector_free(y);

} /* end of function sr_sx */

/***********************************************************************/

