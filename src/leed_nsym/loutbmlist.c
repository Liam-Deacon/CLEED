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

#include <malloc.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "leed.h"


int leed_energy_count(const leed_energy_t *eng)

/************************************************************************

 Number of energies eng->ini, eng->ini + eng->stp, ... up to and including
 eng->fin (within E_TOLERANCE).

 RETURN VALUE:

  number of energies; 0 if eng->fin cannot be reached from eng->ini.

*************************************************************************/
{
real range;

 range = eng->fin - eng->ini + E_TOLERANCE;

 if(range < 0.) return(0);
 if(eng->stp <= 0.) return( (range <= 2.*E_TOLERANCE) ? 1 : 0 );

 range = floor(range / eng->stp) + 1.;
 return( (range < INT_MAX) ? (int)range : INT_MAX );
} /* end of function leed_energy_count */

/*======================================================================*/

real leed_energy_last(const leed_energy_t *eng)

/************************************************************************

 RETURN VALUE:

  the last energy or eng->fin, whichever is higher (the last energy can be
  above eng->fin by E_TOLERANCE).

*************************************************************************/
{
int i, n_eng;
real last;

/* sum as in leed_energies_next, otherwise the last digit can be different */
 n_eng = leed_energy_count(eng);
 for(i = 1, last = eng->ini; i < n_eng; i ++) last += eng->stp;

 return( (last > eng->fin) ? last : eng->fin );
} /* end of function leed_energy_last */

/*======================================================================*/

int leed_output_beam_list(leed_beam_t ** p_beams_out, 
               leed_beam_t *beams_all, 
               leed_energy_t *eng, 
               leed_var_t *v_par,
               FILE * outfile)

/************************************************************************

 write header information to output file.
 
 INPUT:

  leed_beam_t ** p_beams_out  - (input) Pointer to output list (can 
            be NULL to indicate that list should be allocated).
            The list will be terminated by "F_END_OF_LIST" in the 
            structure element "k_par".

  leed_beam_t *beams_all  - (input) 
            List of all beams used throughout the energy
            loop. The list must be terminated by "F_END_OF_LIST" in the 
            structure element "k_par".
            
            NOTE:

            All structure elements of this list will be copied if they
            are non-evanescent at the last energy.
            It is assumed, that the elements beams_all->k_r[1/2] contain the
            reciprocal lattice vector and k_par the square of its length, as
            created in function leed_beam_gen.

  sruct eng_str *eng - (input) control parameters for energy loop:
            eng->ini = first energy,
            eng->fin = last energy,
            eng->stp = energy step.

  leed_var_t *v_par - (input) angles of incidence v_par->theta and v_par->phi.
        
  FILE * outfile - (input) pointer to the output file were the intensities 
            are written to.

 DESIGN:

 *Create list beams_out*

  All beams with |k_in + g|^2 < 2 * E are included in list beams_out, where g is
  the reciprocal lattice vector, E = leed_energy_last(eng), and k_in the parallel
  component of the incoming wave vector at E. If a beam is not evanescent at any
  lower energy, this is also true at E.

  Beams with |g|^2 < 2 * E are included as well, for which this is only true at
  normal incidence. Their intensities are 0. A search for the angle of incidence
  needs them, because the beams must not disappear while the angle changes.

  n_beams is then set to number of output beams.

 *Output to file*
 
  "#en" energies: 
        initial energy, final energy, energy step
  "#bn" number of beams
  "#bi" beam indices: 
        number (starting from zero), 1st index, 2nd index, beam set.

 RETURN VALUES:

  int n_beams  number of output beams.
  -1           if failed (not implemented).

*************************************************************************/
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
