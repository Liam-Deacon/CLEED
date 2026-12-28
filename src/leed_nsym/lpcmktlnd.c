/*********************************************************************
GH/16.09.00 
  file contains function:

  leed_par_average_tl(mat tl, const mat *p_tl, const leed_phs_t *site, int l_max)
  leed_par_mktl_nd(mat *p_tl, leed_phs_t *phs_shifts, int l_max, real energy)

 Calculate atomic scattering factors for a given energy.

CHANGES:
GH/20.08.94 - Creation
GH/18.07.95 - temperature dependent phase shifts.
GH/03.05.00 - read non-diagonal t-matrix
GH/16.09.00 - calculate non-diagonal t-matrix.

*********************************************************************/
/**
 * @file lpcmktlnd.c
 * @brief Parameters: atomic scattering matrices for one energy.
 */

#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "leed.h"


/**
 * @brief Scattering matrix of a mixed site: the average of those of its elements.
 *
 * @f[ t = \sum_k c_k \, t_k @f]
 *
 * with the concentrations @f$ c_k @f$ and the scattering matrices @f$ t_k @f$, in which
 * each element already has its own thermal vibrations. The scattering matrix of a vacancy
 * is 0. This is the average t matrix approximation (ATA): it is exact for the mean
 * amplitude if each electron is scattered only once. The intensity between the spots is
 * lost, so the energy is not conserved.
 *
 * @param[in,out] tl  Memory for the result, or NULL.
 * @param[in] p_tl    Scattering matrices of the elements, see leed_par_mktl_nd().
 * @param[in] site    The mixed site.
 * @param[in] l_max   Largest quantum number l of all matrices.
 *
 * @return The average: a column for T_DIAG, a square matrix for T_NOND.
 *
 * @ingroup leed_fn_param
 */
mat leed_par_average_tl(mat tl, const mat *p_tl, const leed_phs_t *site, int l_max)
{
const int rows = (site->t_type == T_NOND) ? (l_max + 1) * (l_max + 1) : l_max + 1;
const int cols = (site->t_type == T_NOND) ? rows : 1;
int i, k;

 tl = matalloc(tl, rows, cols, NUM_COMPLEX);
 for(i = 1; i <= rows * cols; i ++) tl->rel[i] = tl->iel[i] = 0.;

 for(k = 0; k < site->n_mix; k ++)
 {
   const struct mat_str *element = p_tl[site->mix[k].set];

   for(i = 1; i <= rows * cols; i ++)
   {
     tl->rel[i] += site->mix[k].part * element->rel[i];
     tl->iel[i] += site->mix[k].part * element->iel[i];
   }
 }
 return(tl);
}  /* end of function leed_par_average_tl */

/**
 * @brief Calculate the atomic scattering matrices of all types of atoms for a new
 * energy.
 *
 * For each set of phase shifts, the values @f$ \delta_l @f$ are interpolated
 * between the energies of the file (above the last energy they are extrapolated with
 * a warning), and
 *
 * @f[ t_l = \sin \delta_l \; e^{i \delta_l} @f]
 *
 * is calculated. Then the thermal vibrations are included:
 *
 * - @c t_type = T_DIAG: leed_par_temp_tl() gives a column with (l_max+1) elements.
 *   The element for l has the index l + 1;
 * - @c t_type = T_NOND: leed_par_cumulative_tl() gives a square matrix with
 *   (l_max+1)^2 rows in the natural order of (l,m).
 *
 * A mixed site gets the average of the matrices of its elements, which are in front of it
 * in the list, see leed_par_average_tl().
 *
 * @param[in,out] p_tl    Array of matrices, one for each set of phase shifts. If it
 *                        is NULL, the array is allocated.
 * @param[in] phs_shifts  List of phase shifts. It ends with
 *                        @c lmax = I_END_OF_LIST.
 * @param[in] l_max       Largest quantum number l of the result.
 * @param[in] energy      Energy in the crystal, real part (Hartree).
 *
 * @return The array of the matrices.
 * @retval NULL if failed (only if EXIT_ON_ERROR is not defined; otherwise the
 *              program ends). An energy below the first energy of the file is an
 *              error.
 *
 * @ingroup leed_fn_param
 */
mat * leed_par_mktl_nd(mat *p_tl, leed_phs_t *phs_shifts, int l_max, real energy)
{

int l, l_set_1;
int i_set, n_set;
int i_eng, iaux;

real delta;
real faux_r, faux_i;

leed_phs_t *ptr;

/*********************************************************
   Search through list "phs_shifts". 
   - Find number of sets (n_set) and 
   - max. number of l (l_max: > input value if there is one larger 
     set of phase shifts);
   - call mkcg_coeff to ensure all C.G. coefficients are available. 
   - allocate p_tl.
*********************************************************/

 for(n_set = 0; (phs_shifts + n_set)->lmax != I_END_OF_LIST; n_set ++)
 { ; }

#ifdef CONTROL
 fprintf(STDCTR,"(leed_par_mktl_nd): energy = %.2f H, n_set = %d, l_max = %d\n", 
                energy /*HART*/, n_set, l_max);
#endif

 if(p_tl == NULL)
 {
   p_tl = (mat *)leed_need(malloc(n_set * sizeof(mat)));
   for(i_set = 0; i_set < n_set; i_set ++) p_tl[i_set] = NULL;
 }
 
/*********************************************************
   Calculate tl (diagonal or non-diagonal scattering matrix
   for each set of phase shifts.
*********************************************************/

 for(i_set = 0; i_set < n_set; i_set ++)
 {

   ptr = phs_shifts + i_set;
   l_set_1 = ptr->lmax + 1;

   if(ptr->mix != NULL)                                         /* a mixed site */
   {
     p_tl[i_set] = leed_par_average_tl(p_tl[i_set], p_tl, ptr, l_max);
     continue;
   }

  /*********************************************************
  check for unknown t_type
  *********************************************************/

   if( (ptr->t_type != T_DIAG) && (ptr->t_type != T_NOND) )
   {
#ifdef ERROR
     fprintf(STDERR,
      "*** error (leed_par_mktl_nd): t_type %d has no valid value for set No. %d\n",
      ptr->t_type, i_set);
     fprintf(STDERR,"\t => exit\n");
#endif
#ifdef EXIT_ON_ERROR
     leed_exit(1);
#else
     free(p_tl);
     return(NULL);
#endif
   } /* neither T_DIAG nor T_NOND */

#ifdef CONTROL_X
   fprintf(STDCTR,
           "(leed_par_mktl_nd):i_set = %d, lmax(set) = %d, neng = %d, t_type = %d\n", 
           i_set, l_set_1 - 1, ptr->neng, ptr->t_type);
#endif

#ifdef CONTROL
   fprintf(STDCTR,"(leed_par_mktl_nd):  d %d: (%s)\n", i_set, ptr->input_file);
#endif

   p_tl[i_set] = matalloc(p_tl[i_set], l_set_1, 1, NUM_COMPLEX);


/* Check if energy is inside the energy range, exit if too small */

   if(energy < ptr->eng_min)
   {

  /*********************************************************
    Abort for too low energies
  *********************************************************/

#ifdef ERROR
     fprintf(STDERR,
"*** error (leed_par_mktl_nd): %.1f H is lower than the min. energy for set No. %d\n",
     energy, i_set);
     fprintf(STDERR,"\t => exit\n");
#endif
#ifdef EXIT_ON_ERROR
     leed_exit(1);
#else
     free(p_tl);
     return(NULL);
#endif
   } /* if (energy too low) */

   else if(energy >= ptr->eng_max)
   {

  /*********************************************************
    Extrapolate for too high energies
  *********************************************************/

#ifdef WARNING
     fprintf(STDWAR,
"* warning (leed_par_mktl_nd): %.2f H is higher than max. energy for set No. %d\n",
       energy, i_set);
     fprintf(STDWAR,"\t => calculate extrapolated phase shift values\n");
#endif

     i_eng = ptr->neng-1;
     for(l = 0; l < l_set_1; l ++)
     {
       delta =  ptr->pshift[i_eng*l_set_1 + l];
       if (i_eng > 0) delta -=
       ( ( ptr->pshift[i_eng*l_set_1 + l] - 
           ptr->pshift[(i_eng - 1)*l_set_1 + l] )
       / ( ptr->energy[i_eng] - ptr->energy[i_eng - 1] ) ) *
         ( ptr->energy[i_eng] - energy);

       iaux = 1 + l;
       faux_r = R_cos(delta);
       faux_i = R_sin(delta);
       cri_mul(p_tl[i_set]->rel+iaux, p_tl[i_set]->iel+iaux, 
             faux_r, faux_i, faux_i, 0.);
     }

   /*
      Include temperature in atomic scattering factors.
   */
     if(ptr->t_type == T_DIAG)
     {
       leed_par_temp_tl(p_tl[i_set], p_tl[i_set], ptr->dr[0], energy, l_max, ptr->lmax);
#ifdef CONTROL_X
       fprintf(STDCTR, "(leed_par_mktl_nd): after leed_par_temp_tl, dr[0] = %.3f A^2:\n", 
               ptr->dr[0]*BOHR*BOHR);
       matshowabs(p_tl[i_set]);
#endif
     } /* T_DIAG */
     else if(ptr->t_type == T_NOND)
     {
       leed_par_cumulative_tl(p_tl[i_set], p_tl[i_set], 
                ptr->dr[1], ptr->dr[2], ptr->dr[3], energy, l_max, ptr->lmax);
#ifdef CONTROL_X
       fprintf(STDCTR, "(leed_par_mktl_nd): non-diag. Tlm for set %d:\n", i_set);
       matshowabs(p_tl[i_set]);
#endif
     } /* T_NOND */

   } /* else if (energy too high) */
   else
   {

  /*********************************************************
    If the energy is within the range of phase shifts:
    scan through the energy list and find the right values to 
    interpolate:

    dl(E) = dl(i) - (dl(i) - dl(i-1))/(E(i) - E(i-1)) * ((E(i) - E)
  *********************************************************/
     for(i_eng = 1; ptr->energy[i_eng] < energy; i_eng ++)
       ;
   
     for(l = 0; l < l_set_1; l ++)
     {
       delta =  ptr->pshift[i_eng*l_set_1 + l] - 
       ( ( ptr->pshift[i_eng*l_set_1+l] - ptr->pshift[(i_eng - 1)*l_set_1+l] ) 
       / ( ptr->energy[i_eng] - ptr->energy[i_eng - 1] ) ) *
         ( ptr->energy[i_eng] - energy);

       iaux = 1 + l;
       faux_r = R_cos(delta);
       faux_i = R_sin(delta);
       cri_mul(p_tl[i_set]->rel+iaux, p_tl[i_set]->iel+iaux, 
               faux_r, faux_i, faux_i, 0.);
     }

   /*
      Include temperature in atomic scattering factors.
   */
     if(ptr->t_type == T_DIAG)
     {
       leed_par_temp_tl(p_tl[i_set], p_tl[i_set], ptr->dr[0], energy, l_max, ptr->lmax);
#ifdef CONTROL_X
       fprintf(STDCTR, "(leed_par_mktl_nd): after leed_par_temp_tl, dr[0] = %.3f A^2:\n", 
             ptr->dr[0]*BOHR*BOHR);
       matshowabs(p_tl[i_set]);
#endif
     } /* T_DIAG */
     else if(ptr->t_type == T_NOND)
     {
       leed_par_cumulative_tl(p_tl[i_set], p_tl[i_set], 
                ptr->dr[1], ptr->dr[2], ptr->dr[3], energy, l_max, ptr->lmax);

#ifdef CONTROL_X
       fprintf(STDCTR, "(leed_par_mktl_nd): non-diag. Tlm for set %d:\n", i_set);
       matshowabs(p_tl[i_set]);
#endif
     } /* T_NOND */

   } /* else (in the right energy range) */

 }   /* for i_set */

 return(p_tl);

}  /* end of function leed_par_mktl_nd */
