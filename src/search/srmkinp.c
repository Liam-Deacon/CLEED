/***********************************************************************
 GH/02.04.03

 file contains function:

  int sr_mkinp(real *pos, int i_call, char *filename)

 Prepare (par)input file for CLEED program

 Changes:

GH/22.08.95 - Creation (copy from srmkinp.c)
SRP/31.03.03 - Added a section for the angle search
GH/09.08.04 - Copy bulk parameters (except angles from *.bul and write to *.bsr

***********************************************************************/

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cleed_string.h"
#include "search.h"

#ifndef FAC_THETA
#define FAC_THETA 5.
#endif

#ifndef FAC_PHI
#define FAC_PHI   50.
#endif

extern struct sratom_str *sr_atoms;
extern struct search_str *sr_search;

/* The program must not go on with an old or incomplete file: the R factor would belong to another structure. */
static FILE *open_file(const char *name, const char *mode)
{
 FILE *stream = fopen(name, mode);

 if (stream == NULL) { OPEN_ERROR(name); exit(1); }
 return stream;
}

static void close_written(FILE *stream, const char *name)
{
 const int failed = ferror(stream);

 if ( (fclose(stream) != 0) || failed )
 {
   fprintf(STDERR, "*** error (sr_mkinp): could not write \"%s\"\n", name);
   exit(1);
 }
}

int sr_mkinp(const real *par, int i_call, char *filename)

/***********************************************************************
 - Set up inputfile for IV program
 
INPUT:
 filename: name of IV input file
***********************************************************************/

{
int i_atoms, i_par;
int c;
int new_line = 1;            /* does the buffer contain the beginning of a line? */

real x, y, z;
real theta, phi; /* Added for the angle search (SRP 31.03.03) */

FILE *iv_par;
FILE *iv_bul_in;
FILE *iv_bul_out;

char line_buffer[STRSZ];
char bul_file[STRSZ], bsr_file[STRSZ];
const int i_str = (int)cleed_strnlen(filename, STRSZ) - 3;        /* without "par" */

/* Open IV parameter file */
 iv_par = open_file(filename, "w");

/**********************************************************************/
/* Open IV bulk file for read and write */
 (void)snprintf(bul_file, sizeof(bul_file), "%.*sbul", i_str, filename);
 iv_bul_in = open_file(bul_file, "r");

 (void)snprintf(bsr_file, sizeof(bsr_file), "%.*sbsr", i_str, filename);
 iv_bul_out = open_file(bsr_file, "w");
/**********************************************************************/

/* 
 Write comment lines to IV parameter file
*/
 fprintf(iv_par,"# overlayer (SEARCH No: %d)\n", i_call);

/* 
 Write all other lines to iv_input
*/

 for( i_atoms = 0; (sr_atoms + i_atoms)->type != I_END_OF_LIST; i_atoms ++)
 {
   x = (sr_atoms + i_atoms)->x;
   y = (sr_atoms + i_atoms)->y;
   z = (sr_atoms + i_atoms)->z;

   for(i_par = 1; i_par <= (sr_search->n_par_geo); i_par ++) 
   {
     if(!sr_search->z_only)
     {
       x += par[i_par] * (sr_atoms + i_atoms)->x_par[i_par];
       y += par[i_par] * (sr_atoms + i_atoms)->y_par[i_par];
     }
     z += par[i_par] * (sr_atoms + i_atoms)->z_par[i_par];
   }

   fprintf(iv_par,"po: %s %f %f %f %s\n",
                  (sr_atoms + i_atoms)->name,
                  x, y, z, 
                  (sr_atoms + i_atoms)->vibration);
 } /* for i_atoms */


/* angle search */

 if(sr_search->sr_angle)
 {
   phi =   sr_search->phi_0   + par[sr_search->i_par_phi]   * FAC_PHI;
   theta = sr_search->theta_0 + par[sr_search->i_par_theta] * FAC_THETA;
 }
 else
 {
   phi =   sr_search->phi_0;
   theta = sr_search->theta_0;
 }


 /* No negative theta angles are allowed, instead change phi by 180 degrees: */  
 if(theta < 0.)
 {
   theta = theta*(-1.);
   phi = phi+180.;
 }
 

/*  Confine the phi angle between 0 and 360 degrees: */
 if( (phi > 360.) || (phi < 0.) ) phi -= 360. * floor(phi / 360.);


/**********************************************************************/

 for( ; ; )
 {
   /* blanks in front of a line have no meaning, and there can be more of them than the buffer has space */
   if(new_line)
   {
     do { c = getc(iv_bul_in); } while( (c == ' ') || (c == '\t') );
     if(c != EOF) ungetc(c, iv_bul_in);
   }
   if( fgets(line_buffer, STRSZ, iv_bul_in) == NULL ) break;
#ifdef CONTROL_X
   fprintf(STDCTR,"%s", line_buffer);
#endif
   if( new_line && (!strncasecmp(line_buffer,"ip:",3) || !strncasecmp(line_buffer,"it:",3)) )
   {
     if( tolower((unsigned char)line_buffer[1]) == 'p' ) fprintf(iv_bul_out,"ip: %.6f\n", phi);
     else                                                      fprintf(iv_bul_out,"it: %.6f\n", theta);

     /* the rest of a line which is longer than the buffer must not become a line of its own */
     if( strchr(line_buffer, '\n') == NULL )
       while( ((c = getc(iv_bul_in)) != EOF) && (c != '\n') ) { ; }
   }
   else
   {
     fprintf(iv_bul_out,"%s", line_buffer);
     new_line = (strchr(line_buffer, '\n') != NULL);
   }
    
 }

 if (ferror(iv_bul_in)) { fprintf(STDERR, "*** error (sr_mkinp): could not read \"%s\"\n", bul_file); exit(1); }
 fclose(iv_bul_in);
 close_written(iv_bul_out, bsr_file);
 close_written(iv_par, filename);
 return(1);
}
