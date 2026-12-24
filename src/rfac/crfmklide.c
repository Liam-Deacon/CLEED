/********************************************************************
GH/29.08.95
file contains function:

  int cr_mklide(real *eng, real *e_int, real *t_int, 
                read de, real shift,
                struct crelist *exp_list, int exp_leng,
                struct crelist *the_list, int the_leng)

 Prepare R factor calculations

 Changes:

 GH/29.08.95 - Creation.

********************************************************************/
#include <math.h>
#include "crfac.h"

/*
#define CONTROL
#define WRITE
*/

#define ERROR


int cr_mklide(real *eng, real *e_int, real *t_int, 
              real de, real shift,
              struct crelist *exp_list, int exp_leng,
              struct crelist *the_list, int the_leng)

/********************************************************************
 First stage of cubic spline

INPUT:
 
 real *eng - (output) energy values within the overlapping energy
              range. If there is a non-zero shift between the energy
              axes, the energy value will correspond to the expt.
              energy axis.
 real *e_int - (output) experimental intensity values corresponding
              to eng.
 real *t_int - (output) theoretical intensity values corresponding
              to eng.

 real de - (input) largest step for energy axis.
 real shift - (input) offset between experimental and theoretical 
              energy axes (Et = Ee - shift).
 struct crelist *exp_list - (input) list of energy/intensity/deriv2
          values to be interpolated by cubic spline.
 int exp_leng - (input) number of elements in exp_list.

 struct crelist *the_list - (input) list of energy/intensity/deriv2
          values to be interpolated by cubic spline.
 int the_leng - (input) number of elements in exp_list.

DESIGN:

NOTE:
 The lists exp_list and the_list must be prepared for a cubic spline;
 i.e. the structure elements deriv2 must exist.
 
 Enough memory for eng, e_int, and t_int must be allocated.

RETURN VALUE:
 
 Number of energy points in lists.
********************************************************************/
{
int n_eng, n_step;
real e_lo, e_hi;
real e_max = 0., t_max = 0.;

#ifdef WRITE
FILE *str_e_int, *str_t_int;
#endif

/* Common energy range on the experimental axis */
 e_lo = MAX(exp_list->energy, the_list->energy + shift);
 e_hi = (exp_list+exp_leng-1)->energy;
 if(e_hi > (the_list+the_leng-1)->energy + shift)
   e_hi = (the_list+the_leng-1)->energy + shift;

/* Equal steps between both ends of the range. They are smaller than de if the
   range is not a multiple of de. */
 n_step = -1;                                     /* no overlap */
 if(e_hi - e_lo > E_ROUND)
 {
   n_step = (int)ceil((e_hi - e_lo)/de - E_ROUND);
   if(n_step < 1) n_step = 1;                     /* a very large step */
   de = (e_hi - e_lo) / n_step;
 }

/* Write lists eng, e_int, t_int */
 for(n_eng = 0; n_eng <= n_step; n_eng ++)
 {
   eng[n_eng]  = e_lo + n_eng*de;
   e_int[n_eng] = cr_splint(eng[n_eng],         exp_list, exp_leng);
   t_int[n_eng] = cr_splint(eng[n_eng] - shift, the_list, the_leng);
   e_max = MAX(e_int[n_eng], e_max);
   t_max = MAX(t_int[n_eng], t_max);
 }
/* terminate lists */
 eng[n_eng]  = F_END_OF_LIST;
 e_int[n_eng] = F_END_OF_LIST;
 t_int[n_eng] = F_END_OF_LIST;

#ifdef CONTROL
 fprintf(STDCTR,"(cr_mklist): (exp) n_eng: %d\n", n_eng);
#endif
 
#ifdef WRITE
 str_e_int = fopen("rfmklist.exp","w");
 str_t_int = fopen("rfmklist.the","w");

 for(i_eng = 0; i_eng < n_eng; i_eng++)
 {
   fprintf(str_e_int,"%f %e\n", eng[i_eng], e_int[i_eng]/e_max);
   fprintf(str_t_int,"%f %e\n", eng[i_eng], t_int[i_eng]/t_max);
 }
#endif

 return(n_eng);
}  /* end of function cr_mklist */
/********************************************************************/
