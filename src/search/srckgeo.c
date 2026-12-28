/***********************************************************************
 GH/01.04.03
  file contains function:

  real sr_ckgeo(void)

 Check geometry

 Changes:

GH/24.08.95 - Creation (copy from srevalrf.c)
SRP/01.04.03 - Modified the code for the angle search (n_par_geo)

***********************************************************************/
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#include "cleed_memory.h"
#include "search.h"

#define GEO_PREF 10.                 /* rgeo is 1 if the actual distance 
                                        between two atoms is by 1/GEO_PREF
                                        smaller than the sum of their min.
                                        radii */
#define MIN_LIMIT 0.01               /* smaller limits of z (in A) are no scale
                                        for the penalty, then it is 1 A */

#define MAX_CELLS 1000.              /* only a limit for the time with absurd radii */

/***********************************************************************/

extern struct sratom_str *sr_atoms;
extern struct search_str *sr_search;
extern char *sr_project;

static real z_scale(real limit)
{
 return( (R_fabs(limit) < MIN_LIMIT) ? 1. : limit );
}

/* How many cells n1 and n2 in the directions of the lattice vectors b_red (see sr_reduce_lattice) can have a point
   which is closer than d_min to the origin, if one point has the distance length? */
static void cells_within(real d_min, real length, const real *b_red, int *n1, int *n2)
{
 const real area = R_fabs(b_red[1]*b_red[4] - b_red[2]*b_red[3]);
 const real reach = MAX(d_min, 0.) + length;

 *n1 = (int)MIN( reach * R_hypot(b_red[2], b_red[4]) / area, MAX_CELLS );
 *n2 = (int)MIN( reach * R_hypot(b_red[1], b_red[3]) / area, MAX_CELLS );
}

real sr_ckgeo(const real *par)

/***********************************************************************

  Geometry assesment

***********************************************************************/
{
int i_atoms, j_atoms, n_atoms;
int i_par;
int i1, i2;
int n1, n2;

real b_red[5];
real dx, dy, length;
real rgeo;

real faux;
real *x, *y, *z;
real d_min, d_min2;
real d_x, d_y, d_z;

/***********************************************************************
  Set initial values
  - n_atoms
  - arrays x, y, and z
***********************************************************************/

 for(n_atoms = 0; (sr_atoms + n_atoms)->type != I_END_OF_LIST; n_atoms ++)
 { ; }

 x = (real *)cleed_need(malloc( n_atoms * sizeof(real) ));
 y = (real *)cleed_need(malloc( n_atoms * sizeof(real) ));
 z = (real *)cleed_need(malloc( n_atoms * sizeof(real) ));

 for(i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
 {
   x[i_atoms] = (sr_atoms + i_atoms)->x;
   y[i_atoms] = (sr_atoms + i_atoms)->y;
   z[i_atoms] = (sr_atoms + i_atoms)->z;

   for(i_par = 1; i_par <= sr_search->n_par_geo; i_par ++)
   {
     if(!sr_search->z_only)
     {
       x[i_atoms] += par[i_par] * (sr_atoms + i_atoms)->x_par[i_par];
       y[i_atoms] += par[i_par] * (sr_atoms + i_atoms)->y_par[i_par];
     }
     z[i_atoms] += par[i_par] * (sr_atoms + i_atoms)->z_par[i_par];
   }
 } /* for i_atoms */

/***********************************************************************
  Geometry assesment
***********************************************************************/

 rgeo = 0.;
 sr_reduce_lattice(sr_search->b_lat, b_red);

 for(i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
 {

/*
   Check wether this atom is within the vertical limits (z_min/z_max)
*/
   if(z[i_atoms] > sr_search->z_max)
   {
     faux = GEO_PREF * (sr_search->z_max - z[i_atoms] ) / z_scale(sr_search->z_max);
     rgeo += (SQUARE(faux));
   }
   if(z[i_atoms] < sr_search->z_min)
   {
     faux = GEO_PREF * (sr_search->z_min - z[i_atoms] ) / z_scale(sr_search->z_min);
     rgeo += (SQUARE(faux));
   }

/*
   Loop over all other atoms:
   Check whether the distances between the atoms are within the given
   limits (r_min)
*/

   for(j_atoms = i_atoms + 1; j_atoms < n_atoms; j_atoms ++)
   {
     d_min = (sr_atoms + i_atoms)->r_min + (sr_atoms + j_atoms)->r_min;
     d_min2 = SQUARE(d_min);
     
     d_z = z[j_atoms] - z[i_atoms];
     d_z *= d_z;
     d_min2 -= d_z;
     
/* 
   Loop over all unit cells which can have a close atom, beginning from the
   shortest distance (add lattice vectors to the atom positions). It does not
   matter then in which cell an atom is written, and which lattice vectors
   are used.
*/
     dx = x[j_atoms] - x[i_atoms];
     dy = y[j_atoms] - y[i_atoms];
     length = sr_nearest_image(&dx, &dy, b_red);
     cells_within(d_min, length, b_red, &n1, &n2);

     for(i1 = -n1; i1 <= n1; i1 ++)
     for(i2 = -n2; i2 <= n2; i2 ++)
     {
       d_x = dx + i1 * b_red[1] + i2 * b_red[2];
       d_x *= d_x;
       d_y = dy + i1 * b_red[3] + i2 * b_red[4];
       d_y *= d_y;
       
       if(d_min2 - d_x - d_y > 0.) 
       {
         faux = GEO_PREF * (d_min - sqrt(d_x + d_y + d_z) ) / d_min;
         rgeo += (SQUARE(faux));
       }
     }  /* for i1, i2 */
   }  /* for j_atoms */
 }  /* for i_atoms */

 free(x);
 free(y);
 free(z);

 rgeo /= n_atoms;
 return (rgeo);
}
