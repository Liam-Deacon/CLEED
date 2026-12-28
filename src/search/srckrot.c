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

#include "cleed_memory.h"
#include "search.h"

#define ERROR

#undef  GEO_TOLERANCE
#define GEO_TOLERANCE  0.001

/*
  Largest distance in A between an atom and the position where a rotation puts
  its partner. It is large enough for coordinates, axis and lattice vectors with
  three decimals, and for most (1x1) structures with two decimals.
*/
#define ROT_TOLERANCE  0.03
#define ROUND_ERROR    1.e-9             /* so that a distance of exactly 0.03 A is allowed */

/*
  Largest error of a lattice vector after a rotation, relative to its length. Lattice vectors a1 and a2 with two
  decimals have errors of up to 0.9 % (2.46 A, sixfold axis), also if the superstructure is large.
*/
#define LATTICE_TOLERANCE 0.01

void sr_reduce_lattice(const real *b, real *b_red)

/***********************************************************************
 Find the shortest vectors b_red of the lattice b, both (b1x, b2x, b1y, b2y).
***********************************************************************/
{
 int i, i_step;

 if( !(R_fabs(b[1]*b[4] - b[2]*b[3]) > GEO_TOLERANCE) )
 {
   fprintf(STDERR, "*** error (sr_reduce_lattice): the lattice vectors (%.4f, %.4f) and (%.4f, %.4f) are parallel\n",
           b[1], b[3], b[2], b[4]);
   exit(1);
 }
 for(i = 1; i <= 4; i ++) b_red[i] = b[i];

/* Subtract the shorter vector from the longer one, until this does not help any more. */
 for(i_step = 0; i_step < 100; i_step ++)
 {
   const int i_short = (SQUARE(b_red[1]) + SQUARE(b_red[3]) > SQUARE(b_red[2]) + SQUARE(b_red[4])) ? 2 : 1;
   const int i_long = 3 - i_short;
   const real n = R_nint( (b_red[1]*b_red[2] + b_red[3]*b_red[4]) /
                          (SQUARE(b_red[i_short]) + SQUARE(b_red[i_short + 2])) );
   if(R_fabs(n) < 0.5) break;
   b_red[i_long]     -= n * b_red[i_short];
   b_red[i_long + 2] -= n * b_red[i_short + 2];
 }
}

real sr_nearest_image(real *dx, real *dy, const real *b_red)

/***********************************************************************
 Move the difference (dx, dy) of two points by lattice vectors, so that it is
 as short as possible. b_red: vectors from sr_reduce_lattice.
 Return value: the length.
***********************************************************************/
{
 const real det = b_red[1]*b_red[4] - b_red[2]*b_red[3];
 const real n1 = R_nint( (b_red[4]*(*dx) - b_red[2]*(*dy)) / det );
 const real n2 = R_nint( (b_red[1]*(*dy) - b_red[3]*(*dx)) / det );
 const real x = *dx - n1*b_red[1] - n2*b_red[2];
 const real y = *dy - n1*b_red[3] - n2*b_red[4];
 real length = R_hypot(x, y);
 int i1, i2;

 *dx = x;
 *dy = y;
 for(i1 = -1; i1 <= 1; i1 ++)
 for(i2 = -1; i2 <= 1; i2 ++)
 {
   const real x_i = x + i1*b_red[1] + i2*b_red[2];
   const real y_i = y + i1*b_red[3] + i2*b_red[4];
   if(R_hypot(x_i, y_i) < length)
   {
     length = R_hypot(x_i, y_i);
     *dx = x_i;
     *dy = y_i;
   }
 }
 return(length);
}

/* The atom with the name and the height of atom i which is not further away from (x, y) than the tolerance, or
   I_END_OF_LIST. There is only one, because sr_ckdouble has refused atoms which are closer together. */
static int sr_atom_at(const struct sratom_str *atoms, int i, real x, real y, const real *b_red)
{
 int j;

 for(j = 0; (atoms + j)->type != I_END_OF_LIST; j ++)
 {
   real dx = (atoms + j)->x - x, dy = (atoms + j)->y - y;

   if( (fabs( (atoms + i)->z - (atoms + j)->z ) < GEO_TOLERANCE) &&
       (strcmp((atoms + i)->name, (atoms + j)->name) == 0) &&
       (sr_nearest_image(&dx, &dy, b_red) <= ROT_TOLERANCE + ROUND_ERROR) ) return(j);
 }
 return(I_END_OF_LIST);
}

/* The atom which is equivalent to atom i by the rotation R about the axis of the search, or I_END_OF_LIST. (*xr, *yr) is
   the position where it should be. move: rotate the image of the atom which is next to the axis. */
static int sr_partner(const struct sratom_str *atoms, int i, const real *R, const real *axis, const real *b_red, int move,
                      real *xr, real *yr)
{
 real x = (atoms + i)->x - axis[1], y = (atoms + i)->y - axis[2];

 if(move) (void)sr_nearest_image(&x, &y, b_red);
 *xr = axis[1] + R[1]*x + R[2]*y;
 *yr = axis[2] + R[3]*x + R[4]*y;
 return( sr_atom_at(atoms, i, *xr, *yr, b_red) );
}

/* The atoms which are equivalent to atom i: partner[1], partner[2], ... for the rotations R_n[1], R_n[2], ... They are only
   a group if each rotation puts each of them on another one of them. Returns 0 if they are not. Then the rotation puts
   atom *i_missing at (*xr, *yr), where no atom of the group is. */
static int sr_find_group(const struct sratom_str *atoms, int i, real *const *R_n, const real *axis, const real *b_red,
                         int move, int *partner, int *i_missing, real *xr, real *yr)
{
 int i_rot, j_rot, k_rot, n_rot;

 partner[0] = i;
 for(i_rot = 1; R_n[i_rot] != NULL; i_rot ++)
 {
   *i_missing = i;
   partner[i_rot] = sr_partner(atoms, i, R_n[i_rot], axis, b_red, move, xr, yr);
   if( (partner[i_rot] == I_END_OF_LIST) || ((atoms + partner[i_rot])->ref != I_END_OF_LIST) ) return(0);
 }
 n_rot = i_rot - 1;

 for(i_rot = 1; i_rot <= n_rot; i_rot ++)
 for(j_rot = 1; j_rot <= n_rot; j_rot ++)
 {
   const int j = sr_partner(atoms, partner[i_rot], R_n[j_rot], axis, b_red, move, xr, yr);

   *i_missing = partner[i_rot];
   for(k_rot = 0; (k_rot <= n_rot) && (partner[k_rot] != j); k_rot ++) { ; }
   if(k_rot > n_rot) return(0);
 }
 return(1);
}

/* Stop if the rotation R does not put the lattice on itself */
static void sr_cklattice(const real *R, int rot_deg, const real *b_red)
{
 int i;

 for(i = 1; i <= 2; i ++)
 {
   const real x = b_red[i], y = b_red[i + 2], length = R_hypot(x, y);
   const real limit = MAX(ROT_TOLERANCE, LATTICE_TOLERANCE * length);
   real dx = R[1]*x + R[2]*y, dy = R[3]*x + R[4]*y;

   if( sr_nearest_image(&dx, &dy, b_red) > limit + ROUND_ERROR )
   {
     fprintf(STDERR, "*** error (sr_ckrot): the lattice of the superstructure has no rotation axis %d: it puts the "
             "vector (%.3f, %.3f) at (%.3f, %.3f), which is no lattice vector. Are there at least three decimals "
             "for a1 and a2?\n", rot_deg, x, y, R[1]*x + R[2]*y, R[3]*x + R[4]*y);
     exit(1);
   }
 }
}

void sr_ckdouble(const struct sratom_str *atoms, const struct search_str *search)

/***********************************************************************
 Stop the program if two atoms of the same type are at the same place, that is
 closer together than three times the tolerance of the rotations. Then one
 rotation after another always leads to the same atom as both together. There
 is no such structure, usually an atom was written twice.
***********************************************************************/
{
 real b_red[5];
 int i, j;

 sr_reduce_lattice(search->b_lat, b_red);

 for(i = 0; (atoms + i)->type != I_END_OF_LIST; i ++)
 {
   for(j = i + 1; (atoms + j)->type != I_END_OF_LIST; j ++)
   {
     real dx = (atoms + i)->x - (atoms + j)->x, dy = (atoms + i)->y - (atoms + j)->y;
     real distance;

     if( strcmp((atoms + i)->name, (atoms + j)->name) != 0 ) continue;
     distance = R_hypot(sr_nearest_image(&dx, &dy, b_red), (atoms + i)->z - (atoms + j)->z);
     if(distance < 3.*ROT_TOLERANCE - ROUND_ERROR)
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
 than ROT_TOLERANCE. This is checked for each atom and each rotation, so the
 sequence of the atoms does not matter. The rotation must also put the lattice
 on itself.

 If one of the rotations puts an atom on its own place, the atom is on an axis
 and only moves along z.
 
 
RETURN VALUE:

 number of parameters (n_par).

***********************************************************************/

{

int i_atoms, j_atoms, n_atoms;
int partner[7];                  /* equivalent atoms, for each rotation */
int move;                        /* first try: atoms as written (0), or their images next to the axis (1) */
int i_rot;
int i_par, n_par;

real R_1[5], R_2[5], R_3[5], R_4[5], R_5[5];
real b_red[5];                   /* shortest lattice vectors */
real *R_n[7];                    /* max degree of rot. symmetry is 6 */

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

   sr_reduce_lattice(search->b_lat, b_red);
   sr_cklattice(R_1, search->rot_deg, b_red);

/* If an atom is written many cells away from the axis, the small error of a lattice vector with three decimals is
   multiplied by the number of cells. Then the images next to the axis can fit where the atoms as written do not. Use the
   atoms as written if this is possible for all of them. If not, try the images first, for each group. */
   for(i_atoms = 0, move = 0; (i_atoms < n_atoms) && !move; i_atoms ++)
     move = !sr_find_group(atoms, i_atoms, R_n, search->rot_axis, b_red, 0, partner, &j_atoms, &xr, &yr);

   for(i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
   {
     int on_axis = 0;

     if( (atoms + i_atoms)->ref != I_END_OF_LIST ) continue;     /* found by an atom before */

     if( !sr_find_group(atoms, i_atoms, R_n, search->rot_axis, b_red, move, partner, &j_atoms, &xr, &yr) &&
         !sr_find_group(atoms, i_atoms, R_n, search->rot_axis, b_red, !move, partner, &j_atoms, &xr, &yr) )
     {
#ifdef ERROR
       (void)sr_find_group(atoms, i_atoms, R_n, search->rot_axis, b_red, 0, partner, &j_atoms, &xr, &yr);
       fprintf(STDERR,
"*** error (sr_ckrot): number of atoms does not match with symmetry (%d): the rotation axis %d puts this atom "
"(counted from 0) at (%.3f, %.3f, %.3f), and there is no equivalent \"%s\" within %.2f A. Is an atom missing, or are "
"there less than three decimals for a1, a2 and the positions?\n",
               j_atoms, search->rot_deg, xr, yr, (atoms + j_atoms)->z, (atoms + j_atoms)->name, ROT_TOLERANCE);
#endif
       exit(1);
     }

/* First occurence of atom i => reference to itself */
     (atoms + i_atoms)->ref  = i_atoms;
     (atoms + i_atoms)->nref = 1;

     for(i_rot = 1; R_n[i_rot] != NULL; i_rot ++)
     {
       j_atoms = partner[i_rot];
       if(j_atoms == i_atoms) on_axis = 1;
       else if( (atoms + j_atoms)->ref == I_END_OF_LIST )
       {
         /*
            Copy reference of atom i into j 
            increment nref(i) (number of atoms which are equivalent to i)
            set nref(j) to i_rot;
         */
         (atoms + j_atoms)->ref = i_atoms;
         (atoms + j_atoms)->nref = i_rot;
         (atoms + i_atoms)->nref ++;
       }
     } /* for i_rot */

     if(on_axis) (atoms + i_atoms)->nref = 0;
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
     (atoms+i_atoms)->x_par = (real *)cleed_need(calloc( (n_par+1), sizeof(real) ));
     (atoms+i_atoms)->y_par = (real *)cleed_need(calloc( (n_par+1), sizeof(real) ));
   }
   (atoms+i_atoms)->z_par = (real *)cleed_need(calloc( (n_par+1), sizeof(real) ));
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
