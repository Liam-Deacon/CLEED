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

#define MIRROR_TOLERANCE 0.01  /* for the direction of a mirror plane */
#define N_AVERAGE 240          /* enough for the mirror planes of a hexagonal lattice */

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


/**************************************************************************
 Integer matrix M with R A = A M for a rotation or mirror plane R. A: lattice
 vectors as in p_cryst->a. Return 0 if one element is not nearly integer.
**************************************************************************/
static int lattice_matrix(const real *A, const real *R, real tolerance, real *M)
{
int i;
real B[5];
real det = A[1]*A[4] - A[2]*A[3];

 if(R_fabs(det) < GEO_TOLERANCE) return(0);    /* refused later: no unit cell */

 B[1] = R[1]*A[1] + R[2]*A[3]; B[2] = R[1]*A[2] + R[2]*A[4];
 B[3] = R[3]*A[1] + R[4]*A[3]; B[4] = R[3]*A[2] + R[4]*A[4];
 M[1] = (A[4]*B[1] - A[2]*B[3]) / det; M[2] = (A[4]*B[2] - A[2]*B[4]) / det;
 M[3] = (A[1]*B[3] - A[3]*B[1]) / det; M[4] = (A[1]*B[4] - A[3]*B[2]) / det;

 for(i = 1; i <= 4; i ++)
 {
   if( ! (R_fabs(M[i] - R_nint(M[i])) < tolerance) ) return(0);
   M[i] = R_nint(M[i]);
 }
 return(1);
}

static void mirror_matrix(real alpha, real *R)
{
 R[1] = R_cos(2.*alpha); R[2] =  R_sin(2.*alpha);
 R[3] = R[2];            R[4] = -R[1];
}

/* sum += R A M^-1, the same lattice vectors if A has the symmetry */
static void add_image(real *sum, const real *A, const real *R, const real *M)
{
real B[5];
real det = M[1]*M[4] - M[2]*M[3];

 B[1] = R[1]*A[1] + R[2]*A[3]; B[2] = R[1]*A[2] + R[2]*A[4];
 B[3] = R[3]*A[1] + R[4]*A[3]; B[4] = R[3]*A[2] + R[4]*A[4];
 sum[1] += (B[1]*M[4] - B[2]*M[3]) / det; sum[2] += (B[2]*M[1] - B[1]*M[2]) / det;
 sum[3] += (B[3]*M[4] - B[4]*M[3]) / det; sum[4] += (B[4]*M[1] - B[3]*M[2]) / det;
}

/**************************************************************************
 Exact direction of the mirror plane which is near to alpha. M is the integer
 matrix of the plane. (1 + M) moves every lattice vector onto the mirror plane
 and (1 - M) to the direction perpendicular to it. For rounded lattice vectors
 these directions are not exactly perpendicular, therefore use the average.
**************************************************************************/
static real plane_direction(const real *A, const real *M, real alpha)
{
int sign;
real x, y, angle, sum = 0.;

 for(sign = 1; sign >= -1; sign -= 2)
 {
   if( (sign*M[1] != -1.) || (M[3] != 0.) ) { x = 1. + sign*M[1]; y = sign*M[3]; }
   else                                     { x = sign*M[2]; y = 1. + sign*M[4]; }
   angle = R_atan2(A[3]*x + A[4]*y, A[1]*x + A[2]*y) - alpha;
   if(sign < 0) angle -= PI/2.;
   sum += angle - PI * R_nint(angle/PI);
 }
 return(alpha + sum/2.);
}

/* Average of the lattice vectors with those which are equivalent through R */
static void average_with(real *A, const real *R, int n)
{
int i, k;
real M[5], B[5], next[5], sum[5];
real det;

 for(i = 1; i <= 4; i ++) sum[i] = B[i] = A[i];
 if( ! lattice_matrix(A, R, MIRROR_TOLERANCE, M) ) return;
 det = M[1]*M[4] - M[2]*M[3];

/* add R A M^-1, R^2 A M^-2, ... */
 for(k = 1; k < n; k ++)
 {
   next[1] = R[1]*B[1] + R[2]*B[3]; next[2] = R[1]*B[2] + R[2]*B[4];
   next[3] = R[3]*B[1] + R[4]*B[3]; next[4] = R[3]*B[2] + R[4]*B[4];
   B[1] = (next[1]*M[4] - next[2]*M[3]) / det;
   B[2] = (next[2]*M[1] - next[1]*M[2]) / det;
   B[3] = (next[3]*M[4] - next[4]*M[3]) / det;
   B[4] = (next[4]*M[1] - next[3]*M[2]) / det;
   for(i = 1; i <= 4; i ++) sum[i] += B[i];
 }
 for(i = 1; i <= 4; i ++) A[i] = sum[i]/n;
}

/* Do the mirror planes fit to the lattice? The average of the vectors is only
   calculated for lattices which leed_check_mirror_sym accepts afterwards. */
static int planes_fit(const leed_cryst_t *p_cryst, real tolerance)
{
int i;
real R[5], M[5];

 for(i = 0; i < p_cryst->n_mir; i ++)
 {
   mirror_matrix(p_cryst->alpha[i], R);
   if( ! lattice_matrix(p_cryst->a, R, tolerance, M) ) return(0);
 }
 return(1);
}

/* Exact and sorted directions of the mirror planes, which are multiples of 30 or
   45 degrees apart */
static void make_directions_exact(leed_cryst_t *p_cryst)
{
int i, n;
int n_mir = p_cryst->n_mir;
real R[5], M[5];
real *alpha = p_cryst->alpha;
real shift = 0.;

 for(i = 0; i < n_mir; i ++)
 {
   mirror_matrix(alpha[i], R);
   if(lattice_matrix(p_cryst->a, R, MIRROR_TOLERANCE, M))
     alpha[i] = plane_direction(p_cryst->a, M, alpha[i]);
 }
 for(i = 1; i < n_mir; i ++)
 {
   n = (int) R_nint((alpha[i] - alpha[0]) / (PI/12.));
   shift += (alpha[i] - alpha[0] - n*(PI/12.)) / n_mir;
   alpha[i] = alpha[0] + ((n % 12 + 12) % 12) * (PI/12.);
   for(n = i; (n > 1) && (alpha[n] < alpha[n-1]); n --)
   {
     real angle = alpha[n];
     alpha[n] = alpha[n-1]; alpha[n-1] = angle;
   }
 }
 for(i = 0; i < n_mir; i ++) alpha[i] += shift;
}

/**************************************************************************
 Lattice vectors and directions of mirror planes have few digits in the input
 file, e.g. "sm: 1.245 -0.7188" for -30 degrees. The beams on a mirror plane
 and the equivalent beams are only found if both fit exactly:
 - the mirror planes get the directions given by the lattice, sorted, each one
   180/n_mir degrees after the last one,
 - the lattice vectors become the average of all equivalent ones.
 A lattice without the symmetry is not changed. leed_check_rotation_sym or
 leed_check_mirror_sym refuse it afterwards.
**************************************************************************/
void leed_make_lattice_symmetric(leed_cryst_t *p_cryst)
{
int i, n;
int n_mir = p_cryst->n_mir, n_rot = p_cryst->n_rot;
real R[5], M[5];

 if( (n_mir > 0) && planes_fit(p_cryst, MIRROR_TOLERANCE) )
 {
   int as_given = planes_fit(p_cryst, EPSILON);
   real *given = (real *) malloc(n_mir * sizeof(real));

   if(given == NULL) return;
   for(i = 0; i < n_mir; i ++) given[i] = p_cryst->alpha[i];
   make_directions_exact(p_cryst);

   if(as_given || planes_fit(p_cryst, EPSILON))
     for(n = 0; n < N_AVERAGE; n ++)
     {
       mirror_matrix(p_cryst->alpha[n % n_mir], R);
       average_with(p_cryst->a, R, 2);
     }
   else
     for(i = 0; i < n_mir; i ++) p_cryst->alpha[i] = given[i];
   free(given);
 }

 if(n_rot > 1)
 {
   real angle = 2.*PI / n_rot;

   R[1] = R_cos(angle); R[2] = -R_sin(angle);
   R[3] = -R[2];        R[4] = R[1];
   if(lattice_matrix(p_cryst->a, R, EPSILON, M)) average_with(p_cryst->a, R, n_rot);
 }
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

vecrot = (real *) leed_need(malloc(nsize  * sizeof(real)));
integ = (real *) leed_need(malloc(nsize  * sizeof(real)));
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

vecrot = (real *) leed_need(malloc(nsize  * sizeof(real)));
integ = (real *) leed_need(malloc(nsize  * sizeof(real)));
n_mir = p_cryst->n_mir;
ctrol = 0;

/* e.g. planes at 0 and 45 degrees also need those at 90 and 135 degrees */
 for(i = 1; i < n_mir; i ++)
   if( ! (R_fabs(p_cryst->alpha[i] - p_cryst->alpha[0] - i*PI/n_mir) < EPSILON) )
   {
#ifdef ERROR
     fprintf(STDERR, "*** error (leed_check_mirror_sym): %d mirror planes must be %.0f degrees apart\n",
             n_mir, 180./n_mir);
#endif
     exit(1);
   }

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

