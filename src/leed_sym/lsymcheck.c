/*********************************************************************
  WB/16.09.98
  file contains function:

  leed_check_rotation_sym
  leed_check_mirror_sym

Changes:
*********************************************************************/

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include "leed.h"
#include "leed_def.h"

#ifndef EPSILON
#define EPSILON 0.001
#endif

/**************************************************************************
 Does the matrix R (rotation or mirror plane) move every atom of a composite
 layer to an atom of the same type? a1, a2: lattice vectors.
**************************************************************************/
static int layer_is_symmetric(const leed_layer_t *layer, const real *R,
                              real a1x, real a1y, real a2x, real a2y)
{
int i, j;
real x, y, n1, n2;
real det = a1x * a2y - a1y * a2x;

 for(i = 0; i < layer->natoms; i ++)
 {
   const leed_atom_t *from = layer->atoms + i;

   for(j = 0; j < layer->natoms; j ++)
   {
     const leed_atom_t *to = layer->atoms + j;

     x = R[1]*from->pos[1] + R[2]*from->pos[2] - to->pos[1];
     y = R[3]*from->pos[1] + R[4]*from->pos[2] - to->pos[2];
     n1 = (x*a2y - y*a2x) / det;
     n2 = (y*a1x - x*a1y) / det;
     if( (from->type == to->type) &&
         (R_fabs(from->pos[3] - to->pos[3]) < GEO_TOLERANCE) &&
         (R_fabs(n1 - R_nint(n1)) < EPSILON) &&
         (R_fabs(n2 - R_nint(n2)) < EPSILON) ) break;
   }
   if(j == layer->natoms) return(0);
 }
 return(1);
}


/*======================================================================*/

int leed_check_rotation_sym(leed_cryst_t *p_cryst)

{
int i; 
int n_rot,i_rot;
int ctrol,nsize;

real a1x,a1y,a2x,a2y;    /* 2-dim lattice shifttors: 1=x, 2=y 0 is not used */
real det;                /* Determinante */
                          
real **R_n;              /* Rot.-matrix */
real *vecrot;            
real *integ;             /* in case of rot.sym., it must be an integer */

real faux;
             

 if(p_cryst->layers[0].bulk_over == OVER)
 {
   a1x = p_cryst->b[1];
   a1y = p_cryst->b[3];
   a2x = p_cryst->b[2];
   a2y = p_cryst->b[4];
 
   nsize = 2*p_cryst->nlayers + 4;
   det = (a1x * a2y - a1y * a2x);
 }

 else
 {
   a1x = p_cryst->a[1];
   a1y = p_cryst->a[3];
   a2x = p_cryst->a[2];
   a2y = p_cryst->a[4];

   det = (a1x * a2y - a1y * a2x);
   nsize = 2*p_cryst->nlayers + 4;
 }
 
#ifdef CONTROL
 if(p_cryst->layers[0].bulk_over == OVER)
   fprintf(STDCTR,"(leed_check_rotation_sym) test the overlayers\n");
 else if(p_cryst->layers[0].bulk_over == BULK)
   fprintf(STDCTR,"(leed_check_rotation_sym) test the bulklayers\n");
 else
   fprintf(STDCTR,"(leed_check_rotation_sym)can not test rotationsymmetry,cause the nature of the layer is unknown!\n");
#endif

  /***** Allocate ************/

vecrot = (real *) malloc(nsize  * sizeof(real));
integ = (real *) malloc(nsize  * sizeof(real));
n_rot = p_cryst->n_rot;

  /*** calculate rot.matrix ***/
   R_n = leed_beam_get_rotation_matrices(n_rot);
   ctrol = 0;

#ifdef CONTROL_X
 for(i_rot = 1; i_rot < n_rot; i_rot ++)
 {
   fprintf(STDCTR,"%d: (%6.3f %6.3f)\n", i_rot, R_n[i_rot][1], R_n[i_rot][2]);
   fprintf(STDCTR,"    (%6.3f %6.3f)\n",        R_n[i_rot][3], R_n[i_rot][4]);
 }
#endif

  /************** TEST ROTATION ********************/

 for(i_rot = 1; i_rot < n_rot; i_rot ++)
 {
   if(ctrol == 0)
   {

    /*** rotate lattice vec ****/
     vecrot[0]= a1x * R_n[i_rot][1] + a1y * R_n[i_rot][2];
     vecrot[1]= a1x * R_n[i_rot][3] + a1y * R_n[i_rot][4]; 
     vecrot[2]= a2x * R_n[i_rot][1] + a2y * R_n[i_rot][2];
     vecrot[3]= a2x * R_n[i_rot][3] + a2y * R_n[i_rot][4];

   /*** rotate reg_shifts *****/
     for(i = 0 ;i < p_cryst->nlayers; i++)
     {
      vecrot[2*i+4] = p_cryst->layers[i].reg_shift[1] * R_n[i_rot][1]
                     +p_cryst->layers[i].reg_shift[2] * R_n[i_rot][2];
      vecrot[2*i+5] = p_cryst->layers[i].reg_shift[1] * R_n[i_rot][3]
                     +p_cryst->layers[i].reg_shift[2] * R_n[i_rot][4];
     }
   /*** build the difference ***/
     for(i = 0 ;i < p_cryst->nlayers; i++)
     {
      vecrot[2*i+4] -= p_cryst->layers[i].reg_shift[1];
      vecrot[2*i+5] -= p_cryst->layers[i].reg_shift[2];
     }

   /**** formula for ...  of lattice vec *************************/
     integ[0] = R_fabs((vecrot[1] * a1x - vecrot[0] * a1y)/det) ;
     integ[1] = R_fabs((vecrot[1] * a2x - vecrot[0] * a2y)/(-det));
     integ[2] = R_fabs((vecrot[3] * a1x - vecrot[2] * a1y)/det) ;
     integ[3] = R_fabs((vecrot[3] * a2x - vecrot[2] * a2y)/(-det));

     for(i = 0;i < p_cryst->nlayers;i++)
     {
      integ[4 + 2 * i] =
      R_fabs((vecrot[2*i+5] * a1x - vecrot[2*i+4] * a1y)/det) ;
      integ[5 + 2 * i] =
      R_fabs((vecrot[2*i+5] * a2x - vecrot[2*i+4] * a2y)/(-det));
     }

   /**** test for integer ****/
     for(i = 0;i < nsize ;i++)
     {
     faux = integ[i] - R_nint(integ[i]);
       if(R_fabs(faux) > EPSILON)
       {
       ctrol = 1;

#ifdef CONTROL
  if(i < 4)  
    fprintf(STDCTR,"(leed_check_rotation_sym): no rotsymmetrie of latticvec ,difn = %e\n",faux);
  else
  {
  if((i % 2) != 0)
    fprintf(STDCTR,"(leed_check_rotation_sym):layer%d have no rotationsymmetry,difn = %e\n"
                                           ,((i-5)/2),faux);
  else
    fprintf(STDCTR,"(leed_check_rotation_sym):layer%d have no rotationsymmetry,difn = %e\n"
                                           ,((i-4)/2),faux);  
  }/* end else */
#endif
   
       }/* if R_fabs ...*/
     }/*for i */
   
   /*** when all o.k. ,reset p_cryst->n_rot ***/
     if(ctrol != 0)
     {   
     p_cryst->n_rot = 1;
     n_rot = 1;
     }
     
   }/* if */
 }/* for */ 


/***********************************************************************
  test rot.symmetry for composite layer.
  therefor rotate all atoms in the layer
  check if you reach this position .......
************************************************************************/
 for(i = 0 ;i < p_cryst->nlayers ; i++)
   for(i_rot = 1 ; i_rot < n_rot ; i_rot++)
     if( (p_cryst->layers[i].natoms > 1) &&
         ! layer_is_symmetric(p_cryst->layers + i, R_n[i_rot], a1x, a1y, a2x, a2y) )
     {
#ifdef CONTROL
       fprintf(STDCTR,"(leed_check_rotation_sym): no rot.symmetry for the atoms in layer%d\n",i);
#endif
       ctrol = 1;
     }

/*** free rot.matrix ***/
  leed_beam_rotation_matrix_free(R_n);

/*** when all o.k. ,reset p_cryst->n_rot ***/
 if(ctrol == 0)
  p_cryst->n_rot = n_rot;
 else
  p_cryst->n_rot = 1;

/******WARNING if no rot.symmetry ************/
if(p_cryst->n_rot == 1)
  {
#ifdef WARNING
 fprintf(STDWAR,"(leed_check_rotation_sym):******WARNING NO ROTATIONSYMMETRIE\n");
#endif
  }

 free(vecrot);
 free(integ);

 return(p_cryst->n_rot);

} /* end of function leed_check_rotation_sym */
/*======================================================================*/

/**************************************************************************
 WB/17.09.98
 Function : leed_check_mirror_sym

 test the mirrorsymmetry
 INPUT: struct BULK or OVER
 OUTPUT: n_mir i.e. the number of mirrorplanes

**************************************************************************/

int leed_check_mirror_sym(leed_cryst_t *p_cryst)

{
int i;
int n_mir,i_mir;
int ctrol,nsize;

real a1x,a1y,a2x,a2y;    /* 2-dim lattice shifttors: 1=x, 2=y 0 is not used */
real det;                /* Determinante */

real R_m[5];             /* mirror -matrix*/
real *vecrot;
real *integ;             /* in case of rot.sym., it must be an integer */
/*real *vec;                intermediate storage for inter layer vectors */

real faux;

R_m[1] = R_m[2] = R_m[3] = R_m[4] = 1.0;


 if(p_cryst->layers[0].bulk_over == OVER)
 {
   a1x = p_cryst->b[1];
   a1y = p_cryst->b[3];
   a2x = p_cryst->b[2];
   a2y = p_cryst->b[4];

   nsize = 2*p_cryst->nlayers + 4;
   det = (a1x * a2y - a1y * a2x);
 }

 else
 {
   a1x = p_cryst->a[1];
   a1y = p_cryst->a[3];
   a2x = p_cryst->a[2];
   a2y = p_cryst->a[4];

   det = (a1x * a2y - a1y * a2x);
   nsize = 2*p_cryst->nlayers + 4;
 }

#ifdef CONTROL
 if((p_cryst->layers + 0)->bulk_over == OVER)
   fprintf(STDCTR,"(leed_check_mirror_sym) test the overlayers\n");
 else if((p_cryst->layers + 0)->bulk_over == BULK)
   fprintf(STDCTR,"(leed_check_mirror_sym) test the bulklayers\n");
 else
   fprintf(STDCTR,"(leed_check_mirror_sym)can not test mirrorsymmetry,cause the nature of the layer is unknown!\n");
#endif

  /***** Allocate ************/

vecrot = (real *) malloc(nsize  * sizeof(real));
integ = (real *) malloc(nsize  * sizeof(real));
n_mir = p_cryst->n_mir;
ctrol = 0;

  /************** TEST REFLECTION ******************/

 for(i_mir = 0; i_mir < n_mir; i_mir ++)
 {
   if(ctrol == 0)
   {
     R_m[1] = R_cos(2* p_cryst->alpha[i_mir]);
     R_m[2] = R_sin(2* p_cryst->alpha[i_mir]);
     R_m[3] = R_m[2];
     R_m[4] = - R_m[1];

#ifdef CONTROL_X
   fprintf(STDCTR,"%d: (%6.3f %6.3f)\n", i_mir, R_m[1], R_m[2]);
   fprintf(STDCTR,"    (%6.3f %6.3f)\n",        R_m[3], R_m[4]);
#endif  

    
    /*** reflect lattice vec ****/
     vecrot[0]= a1x * R_m[1] + a1y * R_m[2];
     vecrot[1]= a1x * R_m[3] + a1y * R_m[4];
     vecrot[2]= a2x * R_m[1] + a2y * R_m[2];
     vecrot[3]= a2x * R_m[3] + a2y * R_m[4];

   /*** reflect reg_shifts *****/
     for(i = 0 ;i < p_cryst->nlayers; i++)
     {
      vecrot[2*i+4] = p_cryst->layers[i].reg_shift[1] * R_m[1]
                     +p_cryst->layers[i].reg_shift[2] * R_m[2];
      vecrot[2*i+5] = p_cryst->layers[i].reg_shift[1] * R_m[3]
                     +p_cryst->layers[i].reg_shift[2] * R_m[4];
     }
   /*** build the difference ***/
     for(i = 0 ;i < p_cryst->nlayers; i++)
     {
      vecrot[2*i+4] -= p_cryst->layers[i].reg_shift[1];
      vecrot[2*i+5] -= p_cryst->layers[i].reg_shift[2];
     }

   /**** formula for ...  of lattice vec *************************/
     integ[0] = R_fabs((vecrot[1] * a1x - vecrot[0] * a1y)/det) ;
     integ[1] = R_fabs((vecrot[1] * a2x - vecrot[0] * a2y)/(-det));
     integ[2] = R_fabs((vecrot[3] * a1x - vecrot[2] * a1y)/det) ;
     integ[3] = R_fabs((vecrot[3] * a2x - vecrot[2] * a2y)/(-det));

     for(i = 0;i < p_cryst->nlayers;i++)
     {
      integ[4 + 2 * i] =
      R_fabs((vecrot[2*i+5] * a1x - vecrot[2*i+4] * a1y)/det) ;
      integ[5 + 2 * i] =
      R_fabs((vecrot[2*i+5] * a2x - vecrot[2*i+4] * a2y)/(-det));
     }

   /**** test for integer ****/
     for(i = 0;i < nsize ;i++)
     {
     faux = integ[i] - R_nint(integ[i]);
       if(R_fabs(faux) > EPSILON)
       {
       ctrol = 1;

#ifdef CONTROL
  if(i < 4)
    fprintf(STDCTR,"(leed_check_mirror_sym): no mirrorsymmetry for latticvec in case of mirrorplane%d alpha%f  ,difn = %e\n",i_mir+1,p_cryst->alpha[i_mir]*RAD_TO_DEG,faux);
  else
  {
  if((i % 2) != 0)
    fprintf(STDCTR,"(leed_check_mirror_sym):layer%d have no mirrorsymmetry for mirrorplane%d alpha%f  ,difn = %e\n",((i-5)/2),n_mir+1,p_cryst->alpha[i_mir]*RAD_TO_DEG,faux);
  else
    fprintf(STDCTR,"(leed_check_mirror_sym):layer%d have no mirrorsymmetry for mirrorplane%d alpha%f  ,difn = %e\n",((i-4)/2),n_mir+1,p_cryst->alpha[i_mir]*RAD_TO_DEG,faux);
  }/* end else */
#endif

       }/* if R_fabs ...*/
     }/*for i */

   /*** when something wrong ,reset p_cryst->n_mir and exit***/
     if(ctrol != 0)
     {
     p_cryst->n_mir = 0;
     n_mir = 0;
#ifdef ERROR
     fprintf(STDERR, "*** error (leed_check_mirror_sym): the lattice does not have mirror plane %d\n", i_mir+1);
#endif
     exit(1);
     }

   }/* if */
 }/* for */

/***********************************************************************
  test mir.symmetry for composite layer.
  therefor reflect all atoms in the layer
  check if you reach this position .......
************************************************************************/
 for(i_mir = 0 ; i_mir < n_mir ; i_mir++)
 {
   R_m[1] = R_cos(2* p_cryst->alpha[i_mir]);
   R_m[2] = R_sin(2* p_cryst->alpha[i_mir]);
   R_m[3] = R_m[2];
   R_m[4] = - R_m[1];

   for(i = 0 ;i < p_cryst->nlayers ; i++)
     if( (p_cryst->layers[i].natoms > 1) &&
         ! layer_is_symmetric(p_cryst->layers + i, R_m, a1x, a1y, a2x, a2y) )
     {
#ifdef ERROR
       fprintf(STDERR, "*** error (leed_check_mirror_sym): the atoms in layer %d do not have mirror plane %d\n", i, i_mir+1);
#endif
       exit(1);
     }
 }

 p_cryst->n_mir = n_mir;

 free(vecrot);
 free(integ);

 return(p_cryst->n_mir);

} /* end of function leed_check_mirror_sym */
/*======================================================================*/

