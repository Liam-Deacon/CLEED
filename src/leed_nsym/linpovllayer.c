/*********************************************************************
  GH/03.05.00 
  file contains function:

  leed_inp_overlayer

Changes:
  GH/25.07.95 - Creation (copy from leed_inp_bul_layer)
  GH/03.05.00 - include copying of t_type.
  LD/28.03.14 - removed MIN_DIST redefinition
  
*********************************************************************/
/**
 * @file linpovllayer.c
 * @brief Input: put the overlayer atoms into layers.
 */

#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>

#include "stddef.h"
#include "leed.h"
#include "leed_def.h"


/**
 * @brief Decide which overlayer atoms belong to which layer.
 *
 * The function
 * - puts atoms into a composite layer if the vertical distance to the previous atom of
 *   the list is too small for layer doubling (less than LAYER_DIST in
 *   leed_def.h), and
 * - determines the vectors between the layers.
 *
 * The layers are stored in par->layers, the lowest one first (index 0). They have
 * the unit cell @c b of the superstructure and are not periodic
 * (@c periodic = 0). For the lowest layer, @c vec_from_last is its position
 * relative to the origin of the coordinates; for the topmost layer,
 * @c vec_to_next is 0.
 *
 * In a layer with one atom, the position of the atom is 0. In a composite layer, the
 * atoms keep x and y, and z is relative to the first (lowest) atom. A lattice vector
 * with the coefficients -1, 0 or 1 is added to each vector between the layers if this
 * makes it shorter.
 *
 * @param[in,out] par    Overlayer parameters. Used: the number of atoms @c natoms in
 *                       the list (at least 1), the unit cell @c b and
 *                       @c rel_area_sup. Set: @c nlayers and @c layers. The layers
 *                       and their lists of atoms are allocated here.
 * @param[in,out] atom_list  Atoms to be grouped, ordered by z with the SMALLEST z
 *                       first (positions in Bohr). The list must have space for
 *                       one more element. It is modified.
 *
 * @return Number of layers.
 * @retval -1 if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *            program ends).
 *
 * @see leed_inp_bul_layer()
 *
 * @ingroup leed_fn_input
 */
int leed_inp_overlayer(leed_cryst_t *par, leed_atom_t * atom_list)
{
int i; 
int i_c, i_d;
int n_atoms, i_atoms;
int i_layer;
//int end_per;             /* indicates end of vertical periodicity */

real b1[3], b2[3];       /* lattice vectors: 1=x, 2=y 0 is not used */
real orig[4];            /* keeps trac of the position relative to the
                            origin of the coordinate system */

real *vec;               /* intermediate storage for inter layer vectors */
int *no_of_atoms;        /* intermediate storage for number of atoms in layer */

real faux;
real vaux[4];

#ifdef CONTROL
 fprintf(STDCTR,
  "(leed_inp_overlayer): entering leed_inp_overlayer LAYER_DIST= %.3f, n_atoms = %d\n", 
  LAYER_DIST*BOHR, par->natoms);
#endif
/************************************************************************
  predefine some often used variables
*************************************************************************/

 n_atoms = par->natoms;
 b1[1] = par->b[1]; b1[2] = par->b[3];
 b2[1] = par->b[2]; b2[2] = par->b[4];

/* 
  Allocate memory for intermediate storage vectors vec and no_of_atoms:
  max. number of layers = number of atoms 
*/
 vec = (real *) leed_need(malloc( (3*(n_atoms+1) + 1) * sizeof(real) ));
 no_of_atoms = (int *) leed_need(malloc(n_atoms * sizeof(int) ));
 
/************************************************************************
  i_layer indicates the layer which an atom belongs to; it will eventually 
          be the total number of layers.
  orig  keeps track of the position of the first atom with respect 
          to the overall coordinate system.
  vaux    is used to store the z-position of the topmost atom in the layer.
*************************************************************************/

 i_layer = 0;
 no_of_atoms[i_layer] = 1;
 atom_list[0].layer = i_layer;

 orig[3] = atom_list[0].pos[3];
 orig[1] = orig[2] = 0.;

 vaux[3] = atom_list[0].pos[3];
 vaux[1] = vaux[2] = 0.;

 for(i_c=1; i_c<=3; i_c++) 
   *(vec + 3*i_layer + i_c) = 0.;

 atom_list[0].pos[3] = 0.;
 
 for(i_atoms=1; i_atoms<n_atoms; i_atoms++)
 {

#ifdef CONTROL
   fprintf(STDCTR,"(leed_inp_overlayer): pos: %.4f %.4f %.4f dist: %.4f\n", 
   atom_list[i_atoms].pos[1]*BOHR, atom_list[i_atoms].pos[2]*BOHR, 
   atom_list[i_atoms].pos[3]*BOHR,
   R_fabs(atom_list[i_atoms-1].pos[3]+vaux[3]-atom_list[i_atoms].pos[3])*BOHR);
#endif

   if( leed_inp_is_split(atom_list[i_atoms-1].pos[3]+vaux[3] - atom_list[i_atoms].pos[3], LAYER_DIST) )
   {
/*********************************************************************
   New layer:
   - check, whether the previous layer contains only one atom 
     (no_of_atoms[i_layer] == 1). 
     If so, reset vec and atom_list[i_atoms-1].pos.
   - set up new inter layer vector (vec[3*i_layer + i_c]);
   - set up new origin of the layer (vaux);
   - increase i_layer;
**********************************************************************/
#ifdef CONTROL
     fprintf(STDCTR,"(leed_inp_overlayer): new layer, no_of_atoms[%d] = %d\n", 
                     i_layer, no_of_atoms[i_layer]);
#endif

/* set up new inter layer vector (vec) */
     *(vec + 3*i_layer + 1) = 0.;
     *(vec + 3*i_layer + 2) = 0.;
     *(vec + 3*i_layer + 3) = 
        atom_list[i_atoms].pos[3] - atom_list[i_atoms-1].pos[3] - vaux[3];

/* set up new origin of the layer (vaux) */
     vaux[3] = atom_list[i_atoms].pos[3];

/* check, whether the previous layer contains only one atom */
     if(no_of_atoms[i_layer] == 1)
     {
       if(i_layer == 0)
       {
         orig[1] = atom_list[i_atoms-1].pos[1];
         orig[2] = atom_list[i_atoms-1].pos[2];
       }
       else
       {
         *(vec + 3*(i_layer-1) + 1) += atom_list[i_atoms-1].pos[1];
         *(vec + 3*(i_layer-1) + 2) += atom_list[i_atoms-1].pos[2];
       }
       
       *(vec + 3*i_layer + 1) = - (atom_list[i_atoms-1].pos[1]);
       *(vec + 3*i_layer + 2) = - (atom_list[i_atoms-1].pos[2]);

       atom_list[i_atoms-1].pos[1] = 0.;
       atom_list[i_atoms-1].pos[2] = 0.;
     }

     i_layer ++; 
     no_of_atoms[i_layer] = 0;
   }  /* if R_fabs ... */

   atom_list[i_atoms].layer = i_layer;
   no_of_atoms[i_layer] ++;

   atom_list[i_atoms].pos[3] -= vaux[3];

 }  /* for i_atoms (loop through atoms) */

/*********************************************************************
 Check the last layer
 weather it contains only one atom (no_of_atoms[i_layer] == 1). 
 - If so, reset vec and atom_list[n_atoms-1].pos. 
**********************************************************************/

#ifdef CONTROL_X
 fprintf(STDCTR,"(leed_inp_overlayer): no_of_atoms[%d] = %d\n", 
                     i_layer, no_of_atoms[i_layer]);
#endif
 if(no_of_atoms[i_layer] == 1)
 {
   if(i_layer == 0)
   {
     orig[1] = atom_list[n_atoms-1].pos[1];
     orig[2] = atom_list[n_atoms-1].pos[2];
   }
   else
   {
     *(vec + 3*(i_layer-1) + 1) += atom_list[n_atoms-1].pos[1];
     *(vec + 3*(i_layer-1) + 2) += atom_list[n_atoms-1].pos[2];
   }

   atom_list[n_atoms-1].pos[1] = 0.;
   atom_list[n_atoms-1].pos[2] = 0.;
 }
/*********************************************************************
 - set the last interlayer vector (points nowhere)
 - update several parameters
**********************************************************************/

 vec[3*i_layer + 1] = vec[3*i_layer + 2] = vec[3*i_layer + 3] = 0.;

 atom_list[n_atoms].type = I_END_OF_LIST;

 i_layer ++;
 par->nlayers = i_layer;

/************************************************************************
  Make shure that all inter layer vectors are the shortest possible.
*************************************************************************/

#ifdef CONTROL_X
 for(i=0; i< i_layer; i++)
 fprintf(STDCTR,"(leed_inp_overlayer): vec_org: %.4f %.4f %.4f \n", 
                 *(vec+3*i+1) *BOHR, 
                 *(vec+3*i+2) *BOHR, 
                 *(vec+3*i+3) *BOHR);
#endif

 for(i=0; i< i_layer; i++)
 {
   vaux[1] = *(vec+3*i + 1);
   vaux[2] = *(vec+3*i + 2);
   faux = SQUARE(vaux[1]) + SQUARE(vaux[2]);

   for(i_c = -1; i_c <= 1; i_c ++)
   for(i_d = -1; i_d <= 1; i_d ++) 
   {
     if( ( SQUARE(vaux[1] + i_c*b1[1] + i_d*b2[1]) +
           SQUARE(vaux[2] + i_c*b1[2] + i_d*b2[2]) ) < faux )
     {
       *(vec+3*i+1) = vaux[1] + i_c*b1[1] + i_d*b2[1];
       *(vec+3*i+2) = vaux[2] + i_c*b1[2] + i_d*b2[2];
     }
   } /* for i_c, i_d */
 } /* for i */

#ifdef CONTROL_X
 for(i=0; i< i_layer; i++)
 fprintf(STDCTR,"(leed_inp_overlayer): vec_mod: %.4f %.4f %.4f \n", 
                 *(vec+3*i+1) *BOHR, 
                 *(vec+3*i+2) *BOHR, 
                 *(vec+3*i+3) *BOHR);
#endif

/************************************************************************
  Allocate array "layers" and copy all relevant information from
  atom_list, vec and no_of_atoms.

  The z order of layers will be the same as the order of atom_list
  (smallest z, i.e. deepest layer, first)
*************************************************************************/

/* Allocate */
 
#ifdef CONTROL
 fprintf(STDCTR,"(leed_inp_overlayer): overlayer atoms split up into %d layers\n", 
         i_layer);
#endif

 if( (par->layers = (leed_layer_t *) 
      malloc( i_layer * sizeof(leed_layer_t) ) ) == NULL)
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (leed_inp_overlayer): unable to allocate memory for overlayer\n");
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(-1);
#endif
 }

/* Copy */

 for(i=0; i< i_layer; i++)
 {
/* 
   i refers to index in vec, no_of_atoms, and atom_list
*/

/* 
   Write to par->layers[i]:
   - number of atoms (from no_of_atoms), 
   - periodicity indicator (always zero for overlayer)
   - lattice vectors (from par->b) and area of unit cell (superstructure)
*/
   par->layers[i].natoms = no_of_atoms[i];
   par->layers[i].periodic = 0;


   for(i_c = 1; i_c < 5; i_c ++)
     par->layers[i].a_lat[i_c] = par->b[i_c];

   par->layers[i].rel_area = par->rel_area_sup;

/*
   vec_to_next points to the next layer (i+1) except for the topmost
   layer (i_layer) where it points nowhere (already taken care of in
   vec[]
*/
   for(i_c = 1; i_c <= 3; i_c ++)
     par->layers[i].vec_to_next[i_c] = vec[3*i + i_c];


/*
   vec_from_last points from the last layer (i-1) to the current layer
   except for the bottom-most layer (0) where it points from the origin 
   of the coordinate system to the layer (= orig[i_c])
*/
   if(i == 0)
     for(i_c = 1; i_c <= 3; i_c ++)
       par->layers[i].vec_from_last[i_c] = orig[i_c];
   else
     for(i_c = 1; i_c <= 3; i_c ++)
       par->layers[i].vec_from_last[i_c] = vec[3*(i-1) + i_c];

/* 
   Allocate structure element atoms in layer and copy the appropriate 
   entries from list atom_list into par->layers[i].atoms
*/
#ifdef CONTROL_X
   fprintf(STDCTR,"(leed_inp_overlayer): no_of_atoms[%d] = %d\n", i, no_of_atoms[i]);
   fprintf(STDCTR,"(leed_inp_overlayer): par->layers[%d].natoms = %d\n", 
                  i, par->layers[i].natoms);
#endif

   par->layers[i].atoms =
     (leed_atom_t *) leed_need(malloc( no_of_atoms[i] * sizeof(leed_atom_t) ));

   for( i_d = 0, i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
   {
     if(atom_list[i_atoms].layer == i)
     {
#ifdef CONTROL_X
       fprintf(STDCTR,"(leed_inp_overlayer): i_d = %d, i_atoms = %d\n", 
       i_d, i_atoms);
#endif
       par->layers[i].atoms[i_d].layer = i;
       par->layers[i].atoms[i_d].type = atom_list[i_atoms].type;
       par->layers[i].atoms[i_d].t_type = atom_list[i_atoms].t_type;
       
       par->layers[i].atoms[i_d].pos[1] = atom_list[i_atoms].pos[1];
       par->layers[i].atoms[i_d].pos[2] = atom_list[i_atoms].pos[2];
       par->layers[i].atoms[i_d].pos[3] = atom_list[i_atoms].pos[3];

       par->layers[i].atoms[i_d].dwf = atom_list[i_atoms].dwf;

       i_d ++;
     }
   } /* for i_atoms */

   if(i_d != par->layers[i].natoms)
   {
#ifdef ERROR
     fprintf(STDERR,
"*** error (leed_inp_overlayer): the numbers of atoms in layer %d do not match\n", i);
#endif
#ifdef EXIT_ON_ERROR
       exit(1);
#else
       return(-1);
#endif
   }
 } /* for i (loop over layers) */

 free(vec);
 free(no_of_atoms);

#ifdef CONTROL
 fprintf(STDCTR,
  "(leed_inp_overlayer): leaving leed_inp_overlayer, return value = %d\n", i_layer);
#endif

 return(i_layer);
} /* end of function leed_inp_overlayer */
/*======================================================================*/
