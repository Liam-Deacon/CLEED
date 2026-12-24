/*********************************************************************
  GH/11.08.95 
  file contains function:

  int leed_output_beam_list(leed_beam_t ** p_beams_out, 
                 leed_beam_t *beams_all,
                 sruct eng_str *eng, 
                 FILE * outfile)

 Write header information to output file.

 Changes:
 
 GH/20.07.95 - Creation
 GH/11.08.95 - write only non-evanescent beams to output. Return value
               is a list of nonevanescent beams at eng->fin.

*********************************************************************/
/**
 * @file loutbmlist.c
 * @brief Output: energies and list of beams.
 */

#include <malloc.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "leed.h"


/**
 * @brief Number of energies in the energy loop.
 *
 * These are eng->ini, eng->ini + eng->stp, ... up to eng->fin + E_TOLERANCE. If the range
 * is not a multiple of the step, the last energy is lower than eng->fin.
 *
 * @param[in] eng  Parameters of the energy loop (Hartree).
 *
 * @return Number of energies. It is 0 if eng->fin is lower than eng->ini by more than
 *         E_TOLERANCE. If eng->stp is not greater than 0, it is 1 if both energies are
 *         the same (within E_TOLERANCE), otherwise 0.
 *
 * @ingroup leed_fn_output
 */
int leed_energy_count(const leed_energy_t *eng)
{
real range;

 range = eng->fin - eng->ini + E_TOLERANCE;

 if(range < 0.) return(0);
 if(eng->stp <= 0.) return( (range <= 2.*E_TOLERANCE) ? 1 : 0 );

 range = floor(range / eng->stp) + 1.;
 return( (range < INT_MAX) ? (int)range : INT_MAX );
} /* end of function leed_energy_count */

/*======================================================================*/

/**
 * @brief Highest energy for which the list of beams must be sufficient.
 *
 * @param[in] eng  Parameters of the energy loop (Hartree).
 *
 * @return The last energy which is calculated or eng->fin, whichever is higher. The
 *         last energy can be above eng->fin by up to E_TOLERANCE, or below it, see
 *         leed_energy_count().
 *
 * @ingroup leed_fn_output
 */
real leed_energy_last(const leed_energy_t *eng)
{
int i, n_eng;
real last;

/* sum as in leed_energies_next, otherwise the last digit can be different */
 n_eng = leed_energy_count(eng);
 for(i = 1, last = eng->ini; i < n_eng; i ++) last += eng->stp;

 return( (last > eng->fin) ? last : eng->fin );
} /* end of function leed_energy_last */

/*======================================================================*/

/**
 * @brief Select the beams for the output and write their list to the results file.
 *
 * <b>Selection of the beams:</b> All beams with
 * @f$ |\mathbf{k}_{in} + \mathbf{g}|^2 \le 2 E @f$ are included, where g is the
 * reciprocal lattice vector, E = leed_energy_last(eng), and
 * @f$ \mathbf{k}_{in} @f$ the parallel component of the incoming wave vector at E.
 * If a beam is not evanescent at any lower energy, this is also true at E.
 *
 * Beams with @f$ |\mathbf{g}|^2 \le 2 E @f$ are included as well, for which this is
 * only true at normal incidence. Their intensities are 0. A search for the angle
 * of incidence needs them, because the beams must not disappear while the angle
 * changes.
 *
 * <b>Lines of the output:</b>
 *
 * | Line    | Contents                                                          |
 * |---------|-------------------------------------------------------------------|
 * | @c \#en | number of energies, eng->ini, eng->fin, energy step (eV)          |
 * | @c \#bn | number of beams                                                   |
 * | @c \#bi | number of the beam (from 0), first index, second index, beam set  |
 *
 * @param[in,out] p_beams_out  Address of the pointer to the list of the beams for the
 *                          output. If the pointer is NULL, a new list is allocated.
 *                          Otherwise the memory of the old list is used again. The
 *                          caller frees the list with free(). The list ends with an
 *                          element with @c k_par = F_END_OF_LIST. The beams are copied
 *                          with all their elements.
 * @param[in] beams_all     List of all beams as created by leed_beam_gen(): the
 *                          elements @c k_r[1] and @c k_r[2] contain the reciprocal
 *                          lattice vector and @c k_par the square of its length.
 * @param[in] eng           Parameters of the energy loop (Hartree).
 * @param[in] v_par         Angles of incidence @c theta and @c phi (radian).
 * @param[in] outfile       Results file.
 *
 * @return Number of beams in the output list.
 * @retval -1 if there is no memory (only if EXIT_ON_ERROR is not defined;
 *            otherwise the program ends).
 *
 * @ingroup leed_fn_output
 */
int leed_output_beam_list(leed_beam_t ** p_beams_out, 
               leed_beam_t *beams_all, 
               leed_energy_t *eng, 
               leed_var_t *v_par,
               FILE * outfile)
{

int n_beams, n_eng;
int i_bm_all, i_bm_out;

real k_max, k_in, k_x, k_y;

leed_beam_t *beams_out;

/************************************************************************
  Find number of beams in list beams_all (n_beams) and 
  allocate *p_beams_out = beams_out of the same size.
************************************************************************/

 for(n_beams = 0; 
     ! IS_EQUAL_REAL((beams_all + n_beams)->k_par, F_END_OF_LIST); 
     n_beams ++) { ; }

#ifdef CONTROL
 fprintf(STDCTR,"(leed_output_beam_list): \tTotal No. of beams %.f eV = %d\n",
                 eng->fin*HART, n_beams);
#endif

 if (*p_beams_out == NULL)
   *p_beams_out = beams_out = (leed_beam_t *)
                 calloc(n_beams + 1, sizeof(leed_beam_t));
 else
   *p_beams_out = beams_out = (leed_beam_t *)
                 realloc(*p_beams_out, (n_beams+1) * sizeof(leed_beam_t));

 if(beams_out == NULL)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (leed_output_beam_list): allocation error.\n");
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(-1);
#endif
 }

/************************************************************************
  Write appropriate beams to beams_out
  
  k_max is the square of the maximum parallel vector component of 
        non-evanescent wave vectors at the last energy.
  k_in  is the parallel component of the incoming wave vector at this energy.
  n_beams is set to number of output beams afterwards.
************************************************************************/

 k_max =  2. * leed_energy_last(eng);
 k_in = R_sin(v_par->theta) * R_sqrt(k_max);

 for(i_bm_all = 0, i_bm_out = 0; i_bm_all < n_beams; i_bm_all ++)
 {
   k_x = (beams_all + i_bm_all)->k_r[1] + k_in * R_cos(v_par->phi);
   k_y = (beams_all + i_bm_all)->k_r[2] + k_in * R_sin(v_par->phi);
   if( (SQUARE(k_x) + SQUARE(k_y) <= k_max) || ((beams_all + i_bm_all)->k_par <= k_max) )
   {
     memcpy( beams_out + i_bm_out, 
             beams_all + i_bm_all, 
             sizeof(leed_beam_t) );
     i_bm_out ++;
   }
 }

/* terminate list beams_out */
 (beams_out + i_bm_out)->k_par = F_END_OF_LIST;
 n_beams = i_bm_out;

#ifdef CONTROL
 fprintf(STDCTR,"(leed_output_beam_list): \tNo. of non_evanescent beams = %d\n",
                  n_beams);
#endif


/************************************************************************
  Write energies, number of beams, and beams to output

  "#en" energies: 
        number of energies, initial energy, final energy, energy step.
  "#bn" number of beams
  "#bi" beam indices: 
        number (starting from zero), 1st index, 2nd index, beam set.

  - The number of energy points comes from leed_energy_count, which also
    controls the energy loops of the main programs.
  - 
************************************************************************/

/* energies */
 n_eng = leed_energy_count(eng);

 fprintf(outfile, "#en %d %f %f %f\n", 
                   n_eng,
                   eng->ini*HART, 
                   eng->fin*HART, 
                   eng->stp*HART);

/* number of beams */
 fprintf(outfile, "#bn %d\n", n_beams);

/* beam indices */
 for(i_bm_out = 0; i_bm_out < n_beams; i_bm_out ++)
 {
   fprintf(outfile, "#bi %d %f %f %d\n", 
                     i_bm_out, 
                     (beams_out+i_bm_out)->ind_1, 
                     (beams_out+i_bm_out)->ind_2,
                     (beams_out+i_bm_out)->set);
 }
/* flush output file */
 fflush(outfile);

/* write beams_out back to pointer */
 *p_beams_out = beams_out;

 return(n_beams);
}  /* end of function leed_output_beam_list */
/************************************************************************/
