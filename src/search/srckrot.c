/***********************************************************************
 GH/02.10.95

 file contains function:

  int sr_ckrot(struct sratom_str * atoms, 
               struct search_str * search )

 Check rotation symmetry

 Changes:

GH/21.08.95 - Creation (copy from srmkinp.c)
GH/27.09.95 - More comments

***********************************************************************/

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "search.h"

#define ERROR

#undef  GEO_TOLERANCE
#define GEO_TOLERANCE  0.001

/*
  Largest distance in A between an atom and the position where a rotation puts
  its partner. It is large enough for coordinates, axis and lattice vectors with
  two decimals: their rounding moves the two positions against each other by
  0.030 A at most (random structures, partners up to one cell away, 240000 pairs).
*/
#define ROT_TOLERANCE  0.03

/* Distance between two points of the surface plane with the difference (dx, dy), or between two of their
   images in other unit cells if these are closer. b: (b1x, b2x, b1y, b2y), b_inv: the inverse matrix */
static real sr_image_distance(real dx, real dy, const real *b, const real *b_inv)
{
 const real n1 = R_nint(b_inv[1]*dx + b_inv[2]*dy);
 const real n2 = R_nint(b_inv[3]*dx + b_inv[4]*dy);
 real distance = F_END_OF_LIST;
 int i, j;

 dx -= n1*b[1] + n2*b[2];
 dy -= n1*b[3] + n2*b[4];
 for(i = -1; i <= 1; i ++)           /* the neighbours, for a cell with a small angle */
 {
   for(j = -1; j <= 1; j ++)
   {
     const real d = R_hypot(dx + i*b[1] + j*b[2], dy + i*b[3] + j*b[4]);
     if( (distance < 0.) || (d < distance) ) distance = d;
   }
 }
 return(distance);
}

/* Inverse matrix of the lattice vectors */
static void sr_invert_lattice(const real *b, real *b_inv)
{
 const real det = b[1]*b[4] - b[2]*b[3];

 if( !(R_fabs(det) > GEO_TOLERANCE) )
 {
   fprintf(STDERR, "*** error (sr_ckrot): the lattice vectors (%.4f, %.4f) and (%.4f, %.4f) are parallel\n",
           b[1], b[3], b[2], b[4]);
   exit(1);
 }
 b_inv[1] =  b[4] / det;
 b_inv[2] = -b[2] / det;
 b_inv[3] = -b[3] / det;
 b_inv[4] =  b[1] / det;
}

void sr_ckdouble(const struct sratom_str *atoms, const struct search_str *search)

/***********************************************************************
 Stop the program if two atoms of the same type are at the same place, that is
 closer together than twice the tolerance of the rotations. With such atoms a
 missing partner would not be noticed, and there is no such structure.
***********************************************************************/
{
 real b_inv[5];
 int i, j;

 sr_invert_lattice(search->b_lat, b_inv);

 for(i = 0; (atoms + i)->type != I_END_OF_LIST; i ++)
 {
   for(j = i + 1; (atoms + j)->type != I_END_OF_LIST; j ++)
   {
     real distance;

     if( strcmp((atoms + i)->name, (atoms + j)->name) != 0 ) continue;
     distance = sr_image_distance((atoms + i)->x - (atoms + j)->x, (atoms + i)->y - (atoms + j)->y,
                                  search->b_lat, b_inv);
     distance = R_hypot(distance, (atoms + i)->z - (atoms + j)->z);
     if(distance < 2.*ROT_TOLERANCE)
     {
       fprintf(STDERR, "*** error (sr_ckdouble): the atoms %d and %d (\"%s\", counted from 0) are at the same "
               "place (distance %.3f A)\n", i, j, (atoms + i)->name, distance);
       exit(1);
     }
   }
 }
}

int sr_ckrot(struct sratom_str *atoms, 
             struct search_str *search )

/***********************************************************************
 Check for rotation symmetry
 
INPUT:
 struct sratom_str * atoms - (input, output) information about initial
             atom positions, types, etc.; the function will modify the
             following structure elements:
                  *x/y/z_par (conversion between parameter list and
                              atomic coordinates)
                  ref, n_ref (references to symmetry equivalent atoms).

             The following structure elements (for each atom) must be
             assigned before entering the function:
                  x, y, z (initial atom positions)
                  type    (atom type)

 struct search_str * search - (input, output) information about 
             symmetries, etc.; the function will update the structure
             element:
                  n_par (number of parameters)
             input is needed from the following structure elements:
                  b_lat     (lattice vectors)
                  z_only    (0 for xyz search, 1 for z search only)
                  rot_deg   (degree of rot. symmetry)
                  rot_axis  (x,y of rotational axis)
                  mir_point (x,y of point in mirror plane)
                  mir_dir   (x,y of direction of mirror plane)

DESIGN:
 
 Two atoms at positions xi and xj are symmetry equivalent, if 
 
  xi = R_phi * (xj - axis) + axis + b1*n1 + b2*n2

 where 
 b1/2 are the overlayer lattice vectors and n1/2 integer numbers,
 axis is the position of the rotation axis,
 R_phi is the rotation matrix for phi = n*2pi/n_rot.
  ( 1: cos(phi)  2: -sin(phi) )
  ( 3: sin(phi)  4:  cos(phi) )

 The distance between xi and the position on the right side must not be larger
 than ROT_TOLERANCE. For each rotation the nearest atom of the same type and
 height is taken, and each atom only once.

 The rotations which put an atom on its own place form a group: if the
 rotation n is one of them, then all multiples of the greatest common divisor
 of n and n_rot are. So one rotation inside the tolerance is enough. Such an
 atom is on an axis, and only n_rot / (order of the group) atoms are equivalent.
 
 
RETURN VALUE:

 number of parameters (n_par).

***********************************************************************/

{

int i_atoms, j_atoms, n_atoms;
int i_rot;
int i_par, n_par;

int n_orbit;                     /* No of atoms which are equivalent to atom i, with itself */

real R_1[5], R_2[5], R_3[5], R_4[5], R_5[5];
real B_1[5];
real *R_n[7];                    /* max degree of rot. symmetry is 6 */

real xi, yi;                     /* position of atom i relative to the axis */
real xr, yr;                     /* position after the rotation */
real faux;

/***********************************************************************
 Find number of atoms in list atoms
***********************************************************************/

 for(n_atoms = 0; (atoms + n_atoms)->type != I_END_OF_LIST; n_atoms ++)
 { ; }

 sr_ckdouble(atoms, search);

 /***********************************************************************
  Symmetry:
*************************************************************************/

 if(search->rot_deg <= 1)
 {
   for(i_atoms = 0; i_atoms != n_atoms; i_atoms ++)
   {
     if( (atoms + i_atoms)->ref == I_END_OF_LIST )
     {
/* First and only occurence of atom i => reference to itself */
       (atoms + i_atoms)->ref  = i_atoms;
       (atoms + i_atoms)->nref = 1;
     }
   }
 }
 else
 {
   

/* Create B^-1 (used for all rotations) */
   sr_invert_lattice(search->b_lat, B_1);

/* 
   Create rot. matries R_n 
   R_n = ( 1: cos(n*phi)  2: -sin(n*phi) )
         ( 3: sin(n*phi)  4:  cos(n*phi) )
*/

   switch(search->rot_deg)
   {
     case(2):
     {
       R_1[1] = R_1[4] = -1.;
       R_1[2] = R_1[3] = 0.;

       R_n[1] = R_1;
       R_n[2] = NULL;
       break;
     } /* search->rot_deg = 2 */

     case(3):
     {
       faux = 2.*PI / search->rot_deg;

       R_1[1] = R_1[4] = R_cos(faux);
       R_1[2] = - ( R_1[3] = R_sin(faux) );

   /* 2*phi = -phi */
       R_2[1] = R_2[4] = R_1[1];
       R_2[2] = - R_1[2];
       R_2[3] = - R_1[3];

       R_n[1] = R_1;
       R_n[2] = R_2;
       R_n[3] = NULL;
       break;
     } /* search->rot_deg = 3 */
     
     case(4):
     {
   /* 90 deg */
       R_1[1] = R_1[4] = 0.;
       R_1[2] = - ( R_1[3] = 1.);

   /* 180 deg */
       R_2[1] = R_2[4] = -1.;
       R_2[2] = R_2[3] = 0.;

   /* 270 deg = -90 deg */
       R_3[1] = R_3[4] = 0.;
       R_3[2] = - ( R_3[3] = -1.);

       R_n[1] = R_1;
       R_n[2] = R_2;
       R_n[3] = R_3;
       R_n[4] = NULL;
       break;
     }  /* search->rot_deg = 4 */

     case(6):
     {
       faux = 2.*PI / search->rot_deg;

       R_1[1] = R_1[4] = R_cos(faux);
       R_1[2] = - ( R_1[3] = R_sin(faux) );

   /* 5*phi = -phi */
       R_5[1] = R_5[4] = R_1[1];
       R_5[2] = - R_1[2];
       R_5[3] = - R_1[3];

   /* 2*phi */
       faux = 4.*PI / search->rot_deg;
       R_2[1] = R_2[4] = R_cos(faux);
       R_2[2] = - ( R_2[3] = R_sin(faux) );

   /* 4*phi = -2*phi */
       R_4[1] = R_4[4] = R_2[1];
       R_4[2] = - R_2[2];
       R_4[3] = - R_2[3];

   /* 3*phi = 180 deg */
       R_3[1] = R_3[4] = -1.;
       R_3[2] = R_3[3] = 0.;
       

       R_n[1] = R_1;
       R_n[2] = R_2;
       R_n[3] = R_3;
       R_n[4] = R_4;
       R_n[5] = R_5;
       R_n[6] = NULL;
       break;
     } /* search->rot_deg = 6 */

     default:
     {
       fprintf(STDERR, "*** error (sr_ckrot): there is no rotation axis of the degree %d\n", search->rot_deg);
       exit(1);
     }
   }  /* switch */

/* 
   Scan through all rotations and atoms and 
   find symmetry related atoms
*/

   for(i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
   {
     if( (atoms + i_atoms)->ref == I_END_OF_LIST )
     {
/* First occurence of atom i => reference to itself */
       (atoms + i_atoms)->ref  = i_atoms;
       (atoms + i_atoms)->nref = 1;
  
       xi = (atoms + i_atoms)->x - search->rot_axis[1];
       yi = (atoms + i_atoms)->y - search->rot_axis[2];

/* First find the rotations which put atom i on its own place */
       n_orbit = search->rot_deg;
       for(i_rot = 1; R_n[i_rot] != NULL; i_rot ++)
       {
         xr = R_n[i_rot][1]*xi + R_n[i_rot][2]*yi;
         yr = R_n[i_rot][3]*xi + R_n[i_rot][4]*yi;
         if( sr_image_distance(xr - xi, yr - yi, search->b_lat, B_1) <= ROT_TOLERANCE )
         {
           int divisor = i_rot;          /* greatest common divisor */
           while(n_orbit % divisor != 0)
           {
             const int rest = n_orbit % divisor;
             n_orbit = divisor;
             divisor = rest;
           }
           n_orbit = divisor;
         }
       } /* for i_rot */

/* Each of the other rotations needs its own atom */
       for(i_rot = 1; i_rot < n_orbit; i_rot ++)
       {
         int i_same;                     /* rotations with the same result if atom i is on an axis */
         int j_near = I_END_OF_LIST;
         real d_near = ROT_TOLERANCE;

         for(i_same = i_rot; i_same < search->rot_deg; i_same += n_orbit)
         {
           xr = R_n[i_same][1]*xi + R_n[i_same][2]*yi;
           yr = R_n[i_same][3]*xi + R_n[i_same][4]*yi;

           for(j_atoms = i_atoms+1; j_atoms < n_atoms; j_atoms ++)
           {
             if( ( (atoms + j_atoms)->ref == I_END_OF_LIST ) &&
                 ( fabs( (atoms + i_atoms)->z - (atoms + j_atoms)->z )
                   < GEO_TOLERANCE) &&
                 ( strcmp((atoms + i_atoms)->name, (atoms + j_atoms)->name)
                   == 0)  )
             {
               faux = sr_image_distance((atoms + j_atoms)->x - search->rot_axis[1] - xr,
                                        (atoms + j_atoms)->y - search->rot_axis[2] - yr,
                                        search->b_lat, B_1);
               if(faux <= d_near)
               {
                 d_near = faux;
                 j_near = j_atoms;
               }
             } /* if ref ... */
           } /* for j_atoms */
         } /* for i_same */

/* All equivalent atoms must be in the list, also if atom i is on an axis */
         if(j_near == I_END_OF_LIST)
         {
#ifdef ERROR
           xr = search->rot_axis[1] + R_n[i_rot][1]*xi + R_n[i_rot][2]*yi;
           yr = search->rot_axis[2] + R_n[i_rot][3]*xi + R_n[i_rot][4]*yi;
           fprintf(STDERR,
"*** error (sr_ckrot): number of atoms does not match with symmetry (%d): the rotation axis %d puts this atom "
"(counted from 0) at (%.3f, %.3f, %.3f), and there is no other \"%s\" within %.2f A\n",
                   i_atoms, search->rot_deg, xr, yr, (atoms + i_atoms)->z, (atoms + i_atoms)->name, ROT_TOLERANCE);
#endif
           exit(1);
         }

         /*
            Copy reference of atom i into j 
            increment nref(i) (number of atoms which are equivalent to i)
            set nref(j) to i_rot;
         */
         (atoms + j_near)->ref = (atoms + i_atoms)->ref;
         (atoms + j_near)->nref = i_rot;
         (atoms + i_atoms)->nref ++;
       } /* for i_rot */

       if(n_orbit < search->rot_deg) (atoms + i_atoms)->nref = 0;
     } /* if (atoms + i_atoms)->ref == I_END_OF_LIST */
   } /* for i_atoms */
 }  /* search->rot_deg > 1 */

/************************************************************************
  Count search parameters and allocate memory for xyz_par
*************************************************************************/

for(i_atoms = 0, n_par = 0; i_atoms != n_atoms; i_atoms ++)
 {
   if( (atoms + i_atoms)->ref == i_atoms )
   {
     if( (atoms + i_atoms)->nref == 0 )
       n_par += 1;
     else
       n_par += ((search->z_only)? 1 : 3);
   }  /* if ref == i_atoms */
 }  /* for i_atoms */


 for(i_atoms = 0; i_atoms != n_atoms; i_atoms ++)
 {
   if(!search->z_only)
   {
     (atoms+i_atoms)->x_par = (real *)calloc( (n_par+1), sizeof(real) );
     (atoms+i_atoms)->y_par = (real *)calloc( (n_par+1), sizeof(real) );
   }
   (atoms+i_atoms)->z_par = (real *)calloc( (n_par+1), sizeof(real) );
 }

#ifdef CONTROL_X
   fprintf(STDCTR,"(sr_ckrot): No of parameters in search: %d\n", n_par);
#endif

/************************************************************************
  Identify search parameters
*************************************************************************/

for(i_atoms = 0, i_par = 1; i_atoms != n_atoms; i_atoms ++)
 {
   if( (atoms + i_atoms)->ref == i_atoms )
   {

/* 
   x/y variation if atom is not equivalent to itself
   and xy search required
*/
     if( ((atoms + i_atoms)->nref > 0) && (!search->z_only) )
     {
       (atoms+i_atoms)->x_par[i_par] = 1.;
       i_par ++;
       (atoms+i_atoms)->y_par[i_par] = 1.;
       i_par ++;
     }
     (atoms+i_atoms)->z_par[i_par] = 1.;
     i_par ++;

/* Find other atoms which are equivalent to atom i */
     for(j_atoms = i_atoms+1; j_atoms < n_atoms; j_atoms ++)
     {
       if( (atoms + j_atoms)->ref == (atoms + i_atoms)->ref )
       {
         if( ((atoms + i_atoms)->nref > 0) && (!search->z_only) )
         {
           i_rot = (atoms + j_atoms)->nref;
           (atoms+j_atoms)->x_par[i_par - 3] = R_n[i_rot][1];
           (atoms+j_atoms)->x_par[i_par - 2] = R_n[i_rot][2];
           (atoms+j_atoms)->y_par[i_par - 3] = R_n[i_rot][3];
           (atoms+j_atoms)->y_par[i_par - 2] = R_n[i_rot][4];
         }
         (atoms+j_atoms)->z_par[i_par - 1] = 1.;
       }
     }  /* for j_atoms */
   }  /* if ref == i_atoms */
 }  /* for i_atoms */

#ifdef CONTROL_X
   fprintf(STDCTR,"(sr_ckrot): %d parameters, atoms:\n", n_par);
 for(i_atoms = 0; i_atoms != n_atoms; i_atoms ++)
 {
   fprintf(STDCTR,"\n%d \"%s\" (%6.3f, %6.3f, %6.3f) ref: %d nref: %d",
           i_atoms, (atoms + i_atoms)->name,
           (atoms + i_atoms)->x, (atoms + i_atoms)->y, (atoms + i_atoms)->z,
           (atoms + i_atoms)->ref, (atoms + i_atoms)->nref);
   fprintf(STDCTR,"\n\tr_min: %6.3f", (atoms + i_atoms)->r_min);

   if(!search->z_only)
   {
     fprintf(STDCTR,"\n\tx_par: ");
     for(i_par = 1; i_par <= n_par; i_par ++)
     { fprintf(STDCTR,"%6.3f, ", (atoms+i_atoms)->x_par[i_par]); }
     fprintf(STDCTR,"\n\ty_par: ");
     for(i_par = 1; i_par <= n_par; i_par ++)
     { fprintf(STDCTR,"%6.3f, ", (atoms+i_atoms)->y_par[i_par]); }
   }
   fprintf(STDCTR,"\n\tz_par: ");
   for(i_par = 1; i_par <= n_par; i_par ++)
   { fprintf(STDCTR,"%6.3f, ", (atoms+i_atoms)->z_par[i_par]); }
   fprintf(STDCTR,"\n");
 }
#endif

/************************************************************************
  return number of search parameters
*************************************************************************/

 search->n_par = n_par;
 return(n_par);
}
