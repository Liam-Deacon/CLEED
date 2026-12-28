/*********************************************************************
  WB/06.10.00 
  file contains function:
  (copy from inpbullayer.c additional test symmetry and create the 
                           registry shifts)

  leed_leed_inp_bul_layer_sym

Changes:
                              
  WB/13.01.99   change the sign of the origin (orig)
                to set the last interlayer vector.
*********************************************************************/

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <string.h>
#include "leed.h"
#include "leed_def.h"


#define LAT_TOLERANCE 0.001          /* in units of the lattice vectors */

static int is_lattice_vector(real x, real y, const real *lat)
/************************************************************************
 lat: a or b of leed_cryst_t, i.e. vectors (lat[1],lat[3]) and (lat[2],lat[4])
*************************************************************************/
{
real det, n1, n2;

 det = lat[1]*lat[4] - lat[3]*lat[2];
 n1 = (x*lat[4] - y*lat[2]) / det;
 n2 = (y*lat[1] - x*lat[3]) / det;

 return( (R_fabs(n1 - R_nint(n1)) < LAT_TOLERANCE) &&
         (R_fabs(n2 - R_nint(n2)) < LAT_TOLERANCE) );
}

static int stacking_has_symmetry(const leed_cryst_t *par, real x, real y)
/************************************************************************
 Beams related by a rotation or reflection S have the same phase factor
 for the shift (x,y) from one bulk unit cell to the next one if
 S(x,y) - (x,y) is a vector of the superstructure lattice.

 RETURN VALUE: 1 if this is true for all symmetry operations, 0 otherwise.
*************************************************************************/
{
int i;
real c, s;

 for(i = 1; i < par->n_rot; i ++)
 {
   c = R_cos(i * 2.*PI / par->n_rot);
   s = R_sin(i * 2.*PI / par->n_rot);
   if( ! is_lattice_vector(c*x - s*y - x, s*x + c*y - y, par->b) ) return(0);
 }

 for(i = 0; i < par->n_mir; i ++)
 {
   c = R_cos(2.*par->alpha[i]);
   s = R_sin(2.*par->alpha[i]);
   if( ! is_lattice_vector(c*x + s*y - x, s*x - c*y - y, par->b) ) return(0);
 }

 return(1);
}

/*======================================================================*/

int leed_leed_inp_bul_layer_sym(leed_cryst_t *par, 
                  leed_atom_t * atom_list, real *a3)

/************************************************************************

 Decide which atoms belong to which layer:
 - group atoms to composite layers if necessary;
 - determine inter layer vectors;

 
 INPUT PARAMETERS:

 leed_cryst_t *par (input, output)
     structure that contains all geometrical and non-geometrical 
     parameters of the bulk except atom positions and types.
     Output will be written to structure element layers.

 leed_atom_t *atom_list (input)
     structure that contains all geometrical and non-geometrical
     parameters of the atoms to be grouped (see "leed_def.h").
     (The list of atoms must be ordered according to their z coordinate,
     LARGEST z first.) It will be modified during the execution
     of this function.

 real *a3
     3rd basis vector of the bulk unit cell.
       
 return value:
     number of layers (i_layer)   if o.k.

 DESIGN:


 NOTE:
 Atoms are in the same layer if their distance is less than the value of
 leed_inp_bul_layer_dist(). The function cannot handle the case when all layer
 distances are smaller than MIN_DIST.
 
*************************************************************************/
{
leed_atom_t *atoms_new = NULL;
int i,j;
int i_c,i_d;
int n_shift;
real a3_x = 0., a3_y = 0.;
int n_rot,n_mir;
int n_atoms, i_atoms;
int i_layer;
int end_per;             /* indicates end of vertical periodicity */

real a1x,a1y,a2x,a2y;    /* 2-dim lattice shift to rs: 1=x, 2=y 0 is not used */
real orig;              
                          
real *vec;               /* intermediate storage for inter layer vectors */
real *shift;             /* intermediate storage for registry-shifts */
int *no_of_atoms;        /* intermediate storage for number of atoms in layer */

real faux;
real vaux[4];
real min_dist;           /* atoms with a smaller distance are in one layer */

 min_dist = leed_inp_bul_layer_dist(atom_list, par->natoms, a3[3]);
#ifdef CONTROL
 fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): entering leed_leed_inp_bul_layer_sym min_dist= %.3f\n", 
         min_dist*BOHR);
#endif
/************************************************************************
  predefine some often used variables
*************************************************************************/

 n_atoms = par->natoms;
 n_mir = par->n_mir;
 n_rot = par->n_rot;

 a1x = par->a[1];
 a1y = par->a[3];
 a2x = par->a[2];
 a2y = par->a[4];

#ifdef CONTROL
 fprintf(STDCTR,
 "(leed_leed_inp_bul_layer_sym): n_atoms = %d, a1 = (%.3f,%.3f), a2 = (%.3f,%.3f)\n",
         n_atoms, a1x*BOHR, a1y*BOHR, a2x*BOHR, a2y*BOHR);
#endif


/* 
  Allocate memory for intermediate storage vectors vec, shift and no_of_atoms:
  max. number of layers = number of atoms 
*/
   vec = (real *) leed_need(calloc( (4*(n_atoms) + 1), sizeof(real) )); 
 shift = (real *) leed_need(calloc( (2*(n_atoms) + 1), sizeof(real) ));
 no_of_atoms = (int *) leed_need(calloc(n_atoms, sizeof(int) ));
 
/************************************************************************
  i_layer indicates the layer which an atom belongs to; it will eventually 
          be the total number of layers.
  vaux  is used to store the z-position of the topmost atom in the layer.
*************************************************************************/

 i_layer = 0;
 no_of_atoms[i_layer] = 1;
 atom_list[0].layer = i_layer;

 orig = atom_list[0].pos[3];

 vaux[3] = atom_list[0].pos[3];
 atom_list[0].pos[3] = 0.;
 
#ifdef CONTROL
  fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): old atomlist, atom%d (%f %f %f (now %f))\n",0,
          atom_list[0].pos[1]*BOHR,atom_list[0].pos[2]*BOHR,vaux[3]*BOHR,atom_list[0].pos[3]*BOHR);
 for(i_atoms = 1;i_atoms < n_atoms; i_atoms++)
  fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): old atomlist, atom%d (%f %f %f)\n",
         i_atoms, atom_list[i_atoms].pos[1]*BOHR,atom_list[i_atoms].pos[2]*BOHR,atom_list[i_atoms].pos[3]*BOHR);
#endif

 for(i_atoms=1; i_atoms<n_atoms; i_atoms++)
 {

#ifdef CONTROL
   fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym):for i_atom = %d \n",i_atoms);
   fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): pos: %.4f %.4f %.4f dist: %.4f\n", 
   atom_list[i_atoms].pos[1]*BOHR, atom_list[i_atoms].pos[2]*BOHR, 
   atom_list[i_atoms].pos[3]*BOHR,
   R_fabs(atom_list[(i_atoms - 1)].pos[3]+vaux[3]-atom_list[i_atoms].pos[3])*BOHR);
#endif

  if( leed_inp_is_split(atom_list[i_atoms-1].pos[3]+vaux[3] - atom_list[i_atoms].pos[3], min_dist) )
  {
/*********************************************************************
   New layer:
   - check, weather the previous layer contains only one atom 
     (no_of_atoms[i_layer] == 1). 
   - set up new inter layer vector (vec[3*i_layer + i_c]);
   - increase i_layer;
   - set up new origin of the layer;
**********************************************************************/
#ifdef CONTROL
     fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): new layer, no_of_atoms[%d] = %d\n", 
                     i_layer, no_of_atoms[i_layer]);
#endif
 
   if(no_of_atoms[i_layer] != 1)
   {
    *(shift + 2*i_layer + 0) = 0;
    *(shift + 2*i_layer + 1) = 0;

/* set up new inter layer vector  */
    *(vec + 4*i_layer + 1) = 0.;
    *(vec + 4*i_layer + 2) = 0.;
    *(vec + 4*i_layer + 3) =
    atom_list[i_atoms].pos[3] - atom_list[(i_atoms-1)].pos[3] - vaux[3];
     
   }
   else
   {
    *(shift + 2*i_layer + 0) = -(atom_list[i_atoms -1].pos[1]);
    *(shift + 2*i_layer + 1) = -(atom_list[i_atoms -1].pos[2]);

/* set up new inter layer vector  */
    *(vec + 4*i_layer + 1) = 0.;
    *(vec + 4*i_layer + 2) = 0.;
    *(vec + 4*i_layer + 3) =
        atom_list[i_atoms].pos[3] - atom_list[i_atoms-1].pos[3] - vaux[3];

   }

     i_layer ++;
     no_of_atoms[i_layer] = 0;
     vaux[3] = atom_list[i_atoms].pos[3];
     atom_list[i_atoms].pos[3] = 0.;

  }  /* if R_fabs ... */

  /***********************************************************************
   set up new atom position.
   in case of composite layer keep track of the new origin.
  ***********************************************************************/

   no_of_atoms[i_layer]++;
   atom_list[i_atoms].layer = i_layer;
   if(no_of_atoms[i_layer] > 1)
   { 
     atom_list[i_atoms].pos[3] -= vaux[3];
   }
 }  /* for i_atoms (loop through atoms) */

/************************************************************************
  BULK:
  Set up the last inter layer vector to point from the last layer to the
  first one of the next unit cell.
*************************************************************************/


/*
  The origin (rot. axis) of the next unit cell is shifted by the parallel
  component of a3. Lattice vectors of the (1x1) cell make no difference to
  the bulk, therefore use a shift which has the symmetry of the
  superstructure if there is one (this is tested below).
*/
 n_shift = R_nint(par->rel_area_sup);
 for(i = 0; i < n_shift * n_shift; i ++)
 {
   const int i_1 = i % n_shift, i_2 = i / n_shift;             /* 0 ... n_shift-1 */

   a3_x = a3[1] + i_1 * a1x + i_2 * a2x;
   a3_y = a3[2] + i_1 * a1y + i_2 * a2y;
   if( stacking_has_symmetry(par, a3_x, a3_y) ) break;
 }
 if(i == n_shift * n_shift) { a3_x = a3[1]; a3_y = a3[2]; }

 if(no_of_atoms[i_layer] > 1)
 {
/******************************************************************************
 now we set the shift to the rotational axis (must be zero for composite layer)
 and the vector showing from one layer to another.
 for the last point it is important that this vector is showing from the topmost
 atom of the one composite layer to the bottom-most in the next composite layer
 (the coordinate of the last layer is stored in vaux[3])
********************************************************************************/        
   *(shift + 2*i_layer + 0) = 0;
   *(shift + 2*i_layer + 1) = 0;


   *(vec+4*i_layer + 1) = a3_x;
   *(vec+4*i_layer + 2) = a3_y;
   *(vec+4*i_layer + 3) = a3[3] - atom_list[n_atoms-1].pos[3] - vaux[3] + orig;

 }
 else
 {
/**********************************************************************************
 set the shift to the rotational layer for a bravais layer   
 and set the interlayer vectors (showing to the next layer)
 vaux = the coordinate of to topmost atom in the layer above
 orig = the z-shift of the top most bulk atom to zero
***********************************************************************************/
   *(shift + 2*i_layer + 0) = -atom_list[n_atoms -1].pos[1];
   *(shift + 2*i_layer + 1) = -atom_list[n_atoms -1].pos[2];

   *(vec+4*i_layer + 1) = a3_x;
   *(vec+4*i_layer + 2) = a3_y;
   *(vec+4*i_layer + 3) = a3[3] - vaux[3] - atom_list[n_atoms-1].pos[3] + orig;
 }

/************************************************************************
 TEST the DISTANCE between the last atom of unit cell and
 the first atom of the next unit cell
*************************************************************************/
 if( ! leed_inp_is_split(*(vec + 4*i_layer + 3), min_dist) )
 {
   if(i_layer == 0)
   {
#ifdef ERROR
     fprintf(STDERR," *** error (leed_leed_inp_bul_layer_sym): bulk atoms are too close ");
     fprintf(STDERR," (cannot be split into layers).\n");
#endif
#ifdef EXIT_ON_ERROR
     exit(1);
#else
     return(-1);
#endif
   }
   else /* i_layer != 0 ,but R_abs too small */
   {
#ifdef CONTROL
     fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): inter layer distance is too short\n");
#endif
/************************************************************************
 If the inter layer distance is too short and the bulk layers can be split
 into layers for layer doubling, merge the last layer with the first one:
  - count number of atoms in incomplete first layer, copy atom_list
    to a larger list.
  - copy the atoms of the first layer into the last layer;
  - set up the new inter layer vector.
*************************************************************************/

     for (j=0; atom_list[j].layer == 0; j++);

/* the caller keeps (and frees) the original list */
     atoms_new = (leed_atom_t *)malloc( (n_atoms+j+2) * sizeof(leed_atom_t) );
     if(atoms_new == NULL)
     {
#ifdef ERROR
       fprintf(STDERR," *** error (leed_inp_bul_layer): allocation error\n");
#endif
       exit(1);
     }
     memcpy(atoms_new, atom_list, n_atoms * sizeof(leed_atom_t));
     atom_list = atoms_new;

   /*******************************************************
    Reset atom_list:
     - add the atoms of the first layer to the last one
     - choose the coordinates relative to the origin in
       the last layer 
   *******************************************************/ 
    /* vector from the first atom in the last layer (origin of the z
       coordinates in this layer) to the first atom translated by a3 */
     *(vec + 4*i_layer + 3) += atom_list[n_atoms-1].pos[3];

     for (j=0 ; atom_list[j].layer == 0; j++)
     {
       atom_list[n_atoms + j] = atom_list[j];
       atom_list[n_atoms + j].layer = i_layer;

       for(i_c=1; i_c<=3; i_c++)
       {
         atom_list[n_atoms + j].pos[i_c] = 
         atom_list[j].pos[i_c] + *(vec+4*i_layer + i_c);
       }
       no_of_atoms[i_layer] ++;
     } /* for j */

    /*********************************************************************
      The next unit cell starts with its second layer. The distance is
      therefore the same as between the first and the second layer.
    **********************************************************************/
     *(vec + 4*i_layer + 3) = *(vec + 3);

    /*********************************************
      Reset registry-shift:
      In this case the layer is a composite layer,
      wherefor the shift becomes zero. 
    **********************************************/ 
     *(shift + 2*i_layer + 0) = 0; 
     *(shift + 2*i_layer + 1) = 0; 

   /*** update n_atoms and start of periodic stacking ***/
     n_atoms += j;
     end_per = 1;

   } /* else (i_layer != 0) */
 } /* if < min_dist */

 else /** means that all distances are o.k. **/
 {
   /*** update start of periodic stacking ***/
   end_per = 0;

 }  /* else (> min_dist) */

/****** update several parameters ******/
 par->natoms = n_atoms;
 atom_list[n_atoms].type = I_END_OF_LIST;

 i_layer ++;
 par->nlayers = i_layer;

#ifdef CONTROL_X
 for(i=0; i< i_layer; i++)
   fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): shift_orig: %.4f %.4f \n",
                 *(shift+2*i+0) *BOHR,
                 *(shift+2*i+1) *BOHR);
 fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym):i_layer = %d\n", i_layer);
#endif

/************************************************************************
  Make shure that all registry shifts are the shortest possible.
*************************************************************************/
 for(i=0; i< i_layer; i++)
 {
   vaux[0] = *(shift+2*i + 0);
   vaux[1] = *(shift+2*i + 1);
   faux = SQUARE(vaux[0]) + SQUARE(vaux[1]);

   for(i_c = -1; i_c <= 1; i_c ++)
   for(i_d = -1; i_d <= 1; i_d ++)
   {
     if( ( SQUARE(vaux[0] + i_c*a1x + i_d*a2x) +
           SQUARE(vaux[1] + i_c*a1y + i_d*a2y) ) < faux )
     {
       *(shift+2*i+0) = vaux[0] + i_c*a1x + i_d*a2x;
       *(shift+2*i+1) = vaux[1] + i_c*a1y + i_d*a2y;
     }
   } 
 } 
 
#ifdef CONTROL_X
 for(i=0; i< i_layer; i++)
   fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): shift_mod: %.4f %.4f \n",
                 *(shift+2*i+0) *BOHR,
                 *(shift+2*i+1) *BOHR);
 fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym):i_layer = %d\n", i_layer);
#endif

/************************************************************************
  Allocate array "layers" and copy all relevant information from
  atom_list, shift and no_of_atoms.
  The z order of layers will be the reverse of the order of atom_list
  (smallest z, i.e. deepest layer, first)
*************************************************************************/

 
 par->layers =
       (leed_layer_t *) leed_need(malloc( (i_layer+1) * sizeof(leed_layer_t) ));


 for(i = 0 ; i < i_layer ; i++)
 {
   j = i_layer - i - 1; 
   par->layers[j].no_of_layer = j; 
   par->layers[j].bulk_over = BULK;
   par->layers[j].reg_shift[1] = *(shift+2*i+0); 
   par->layers[j].reg_shift[2] = *(shift+2*i+1);
 }

 for(i=0; i< i_layer; i++)
 {
/********************************************************************* 
   i refers to index in shift, no_of_atoms, and atom_list
   j refers to index of layers
*********************************************************************/
   j = i_layer - i - 1;

/********************************************************************* 
   Write to par->layers[j]:
   - number of atoms (from no_of_atoms), 
   - periodicity indicator 
   - lattice vectors (from par->a)
   - interlayer vectors 
*********************************************************************/
   par->layers[j].natoms = no_of_atoms[i];

   if( (i == 0) && (end_per == 1) )
       par->layers[j].periodic = 0;
   else
       par->layers[j].periodic = 1;

   for(i_c = 1; i_c < 5; i_c ++)
     par->layers[j].a_lat[i_c] = par->a[i_c];

     par->layers[j].a_lat[0] = 0;

/* for bulk layers 1x1 periodicity is assumed */
     par->layers[j].rel_area = 1.;

   for(i_c = 1; i_c <= 3; i_c ++)
     par->layers[j].vec_from_last[i_c] =  - vec[4 * i + i_c];

/************************************************************************
   vec_to_next points to the next layer (j+1) except for the topmost
   layer (i_layer) where it points to the origin of the coordinate 
   system (the new origin is the rot.axis ,set to 0/0/0).
*************************************************************************/
   if(i == 0)
   {
     par->layers[j].vec_to_next[1] = 0;  
     par->layers[j].vec_to_next[2] = 0;
     par->layers[j].vec_to_next[3] = - orig;
   }
   else
   {
     for(i_c = 1; i_c <= 3; i_c ++)
       par->layers[j].vec_to_next[i_c] =  - vec[4*(i-1) + i_c];
   }
  
/************************************************************************* 
   Allocate structure element atoms in layer 
   and copy the appropriate entries from list atom_list into 
   par->layers[j].atoms
**************************************************************************/
   par->layers[j].atoms =
     (leed_atom_t *) leed_need(malloc(no_of_atoms[i] * sizeof(leed_atom_t) ));

   for( i_c = 0, i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
   {
     if(atom_list[i_atoms].layer == i)
     {
       par->layers[j].atoms[i_c].layer = j;
       par->layers[j].atoms[i_c].type = atom_list[i_atoms].type;
       
       par->layers[j].atoms[i_c].pos[1] = atom_list[i_atoms].pos[1];
       par->layers[j].atoms[i_c].pos[2] = atom_list[i_atoms].pos[2];
       par->layers[j].atoms[i_c].pos[3] = atom_list[i_atoms].pos[3];

       par->layers[j].atoms[i_c].dwf = atom_list[i_atoms].dwf;

       i_c ++;
     }
   } /* for i_atoms */
   if(i_c != par->layers[j].natoms)
   {
#ifdef ERROR
     fprintf(STDERR,
"*** error (leed_leed_inp_bul_layer_sym): the numbers of atoms in layer %d do not match\n", j);
#endif
#ifdef EXIT_ON_ERROR
       exit(1);
#else
       return(-1);
#endif
   }
 } /* for i (loop over layers) */

/***********************************************************************
  test rot.symmetry for composite layer.
  therefor rotate all atoms in the layer
  check if you reach this position .......
************************************************************************/
 if(n_rot > 1)
    n_rot = leed_check_rotation_sym(par);
 if(n_mir > 0)
    n_mir = leed_check_mirror_sym(par);

 if( ! stacking_has_symmetry(par, a3_x, a3_y) )
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (leed_leed_inp_bul_layer_sym): the shift between bulk unit cells,\n"
   "    a3 = (%.4f, %.4f, %.4f), does not have the symmetry of the superstructure\n"
   "    given by sr/sm. Use a unit cell with a3 perpendicular to the surface or a\n"
   "    lower symmetry.\n", a3[1]*BOHR, a3[2]*BOHR, a3[3]*BOHR);
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(-1);
#endif
 }

/**************************************************************************
  and now,
  the useful control of all variables.
**************************************************************************/
#ifdef CONTROL
fprintf(STDCTR,"ROT = %d  MIRRORPLANES %d \n",n_rot,n_mir);
for(i_c = 0 ; i_c < i_layer ; i_c++)
{
  fprintf(STDCTR,"\n*****************************************\n");
  fprintf(STDCTR,"bulklayer%d:\n",i_c);
  fprintf(STDCTR,"=============\n");    
  fprintf(STDCTR,"regshift (%.3f %.3f)\n",
                    par->layers[i_c].reg_shift[1]*BOHR,
                    par->layers[i_c].reg_shift[2]*BOHR);
  fprintf(STDCTR,"vec_from_last (%.3f %.3f %.3f)\n",
                    par->layers[i_c].vec_from_last[1]*BOHR,
                    par->layers[i_c].vec_from_last[2]*BOHR,
                    par->layers[i_c].vec_from_last[3]*BOHR);
  fprintf(STDCTR,"vec_to_next (%.3f %.3f %.3f)\n",
                    par->layers[i_c].vec_to_next[1]*BOHR,
                    par->layers[i_c].vec_to_next[2]*BOHR,
                    par->layers[i_c].vec_to_next[3]*BOHR);
  fprintf(STDCTR,"periodic: %d \n",par->layers[i_c].periodic);
  fprintf(STDCTR,"a_lat( %.3f %.3f %.3f %.3f)\n",
                    par->layers[i_c].a_lat[1]*BOHR,par->layers[i_c].a_lat[2]*BOHR,
                    par->layers[i_c].a_lat[3]*BOHR,par->layers[i_c].a_lat[4]*BOHR);
  fprintf(STDCTR,"atom_position: \n");

  for(i = 0 ; i < par->layers[i_c].natoms ; i++)
        fprintf(STDCTR,"\t atom%d :(%.3f %.3f %.3f) type%d \n\n",i+1,
                                 par->layers[i_c].atoms[i].pos[1]*BOHR,
                                 par->layers[i_c].atoms[i].pos[2]*BOHR,
                                 par->layers[i_c].atoms[i].pos[3]*BOHR,
                                 par->layers[i_c].atoms[i].type);
  fprintf(STDCTR,"*****************************************\n");    
}
#endif

/***************************************************************************/

 free(shift);
 free(vec);
 free(atoms_new);
 free(no_of_atoms);


#ifdef EXIT
 fprintf(STDCTR,
  "(leed_leed_inp_bul_layer_sym): leaving inp_layer, return value = %d\n", i_layer);
 fprintf(STDERR, "********* (LEED): exit now\n");
 fprintf(STDCTR,"(leed_leed_inp_bul_layer_sym): at the end of program");
 exit(0);
#endif

 return(i_layer);
} /* end of function leed_leed_inp_bul_layer_sym */
/*======================================================================*/
