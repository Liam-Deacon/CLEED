/*********************************************************************
  GH/02.09.97 
  WB/27.02.98 
  file contains function:

  leed_beam_gen

Changes:

GH/19.08.94 - Creation
GH/01.03.95 - introduce g1, g2;
GH/20.04.95 - include fractional order beams
GH/02.09.97 - return value = number of beam sets
WB/27.02.98 - change eng_max to eng_max - vr when calculating k_max

*********************************************************************/
/**
 * @file lbmgen.c
 * @brief Beams: list of all beams for the energy loop.
 */

#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>
#include <string.h>

#include "leed.h"

#ifndef K_TOLERANCE
#define K_TOLERANCE 0.0001                        /* tolerance of k_par */
#endif

/**
 * @brief Range of the indices in which each beam set of a superstructure is found.
 *
 * The indices n1, n2 belong to the superstructure beam
 *
 * @f[ (k_1, k_2) = (n_1 m^*_{11} + n_2 m^*_{21}, \; n_1 m^*_{12} + n_2 m^*_{22}) @f]
 *
 * in units of the reciprocal lattice vectors of the (1x1) cell. The function gives a
 * range which contains all those for which @f$ k_1 @f$ and @f$ k_2 @f$ are between 0 and
 * 1. In this square, each beam set has exactly one beam. With the superstructure matrix
 * m,
 *
 * @f[ n_1 = k_1 m_{11} + k_2 m_{12}, \quad n_2 = k_1 m_{21} + k_2 m_{22}. @f]
 *
 * For a given n1, the first equation is a line through the square. n2 has its
 * smallest and largest value where the line crosses the sides of the square.
 * Therefore the number of combinations is small even if the vectors of the
 * superstructure are much longer than necessary.
 *
 * The range of n2 is wider by 1 on each side, and N is larger by 1 (rounding errors). So
 * the range also contains beams outside of the square: the caller must check
 * @f$ k_1 @f$ and @f$ k_2 @f$ of each combination.
 *
 * @param[in]  c_par   Crystal parameters. Used: the superstructure matrix
 *                     @c m_super.
 * @param[in]  n1      First index.
 * @param[out] n2_min  Lower limit of n2 for this n1 (greater than *n2_max if there is
 *                     no n2). If it is NULL, no range of n2 is calculated.
 * @param[out] n2_max  Upper limit of n2 for this n1. Not used if @p n2_min is NULL.
 *
 * @return Limit N for n1: it is between -N and +N.
 *
 * @ingroup leed_fn_beams
 */
int leed_beam_set_range(const leed_cryst_t *c_par, int n1, int *n2_min, int *n2_max)
{
const real *m = c_par->m_super;
const real tolerance = 1.e-6;

 if(n2_min != NULL)
 {
   real low = 0., high = -3.;
   int side, found = 0;

   for(side = 0; side < 4; side ++)      /* k_1 = 0, k_1 = 1, k_2 = 0, k_2 = 1 */
   {
     const real fixed = side % 2;
     const real m_fixed = (side < 2) ? m[1] : m[2], m_free = (side < 2) ? m[2] : m[1];
     const real n2_fixed = (side < 2) ? m[3] : m[4], n2_free = (side < 2) ? m[4] : m[3];
     real k, n2;

     if(R_fabs(m_free) < tolerance) continue;       /* parallel to this side */
     k = (n1 - fixed * m_fixed) / m_free;
     if( (k < -tolerance) || (k > 1. + tolerance) ) continue;

     n2 = fixed * n2_fixed + k * n2_free;
     if( !found || (n2 < low) )  low = n2;
     if( !found || (n2 > high) ) high = n2;
     found = 1;
   }
   *n2_min = (int) R_nint(low) - 1;
   *n2_max = (int) R_nint(high) + 1;
 }

 return( (int) R_nint(R_fabs(m[1]) + R_fabs(m[2])) + 1 );
} /* end of function leed_beam_set_range */

/*======================================================================*/

/**
 * @brief Set up the list of all beams which are used within the energy loop.
 *
 * At the energy E (in vacuum), leed_beam_get_selection() uses the beams with
 *
 * @f[ | \mathbf{k}_{in}(E) + \mathbf{g} |^2 \le
 *     \left( \frac{\ln \epsilon}{d_{min}} \right)^2 + 2 (E - V_r) @f]
 *
 * At oblique incidence, @f$ \mathbf{k}_{in} @f$ also increases with E. Therefore a
 * beam can be used at a low and not at the last energy. The right side minus the
 * left side is a convex function of @f$ \sqrt{E} @f$: it is largest at one of the two
 * ends of the range. So each beam which is used at any energy is also used at the last
 * one or would be used at E = 0, where
 * @f$ |\mathbf{g}|^2 \le (\ln \epsilon / d_{min})^2 - 2 V_r @f$. The list contains
 * the beams for which one of these two conditions is true. It also contains the
 * beams with @f$ |\mathbf{g}|^2 \le 2 E @f$ (see leed_output_beam_list()).
 *
 * In a superstructure, the beams form several sets which are not coupled by the
 * bulk. The list contains one set after the other. Within each set the order is:
 * - increasing length of g (smallest first);
 * - increasing first index for the same length;
 * - increasing second index for the same length and first index.
 *
 * Two lengths are the same if their squares differ by less than K_TOLERANCE.
 *
 * These elements of each beam are set: @c ind_1 and @c ind_2 (indices in the (1x1)
 * basis), @c set (number of the beam set), @c k_r[1] and @c k_r[2] (reciprocal
 * lattice vector g, without the incoming beam), @c k_i[1] and @c k_i[2] (0), @c k_par
 * (here the SQUARE of the length of g) and @c Akz_r (1/area of the unit cell). All
 * values are in atomic units.
 *
 * @param[in,out] p_beams  Address of the pointer to the list. If the pointer is NULL, a
 *                         new list is allocated. Otherwise the memory of the old list is
 *                         used again. The caller frees the list with free(). The list
 *                         ends with an element with @c k_par = F_END_OF_LIST.
 * @param[in] c_par        Crystal parameters. Used: the reciprocal unit cell, the
 *                         superstructure and @c dmin, the smallest distance
 *                         between two layers.
 * @param[in] v_par        Parameters of the energy loop. Used: @c vr (real part of
 *                         the optical potential, or its lowest value if it
 *                         depends on the energy), @c theta and @c phi (angles of
 *                         incidence), and @c epsilon (smallest amplitude which can
 *                         propagate between two layers; it determines the largest
 *                         parallel component).
 * @param[in] eng          Energies of the energy loop (Hartree).
 *
 * @return Number of beam sets in the list. The program ends after an error.
 *
 * @ingroup leed_fn_beams
 */
int leed_beam_gen(leed_beam_t ** p_beams, leed_cryst_t *c_par, 
           leed_var_t *v_par, const leed_energy_t *eng)
{
int iaux;
int n1,n2;
int n1_max,n2_max;
int offset;

int i_beams, i_set;
int n_set;

real faux_r, faux_i;
real k_max, k_max_2;
real a1, a2;

real k_in[3];
real eng_max, g_max_2;
real k_r, k_i;

real g1_x, g1_y, g2_x, g2_y;
real k_x, k_y;
real m11, m12, m21, m22;

leed_beam_t *beams, beam_aux;
leed_beam_t *bm_off;

/**********************************************************************
  Allocate storage space
  - Set eng_max to the highest energy - optical potential
  - Determine k_max (square of max k_par) from epsilon and dmin.
  - Determine the max. number of beams within this radius (iaux)
    and allocate memory for the beam list. (The formula given in
    VHT p. 24 is not an upper limit. Every beam occupies one reciprocal
    unit cell which lies inside a circle of radius k_max + |g1| + |g2|.)
**********************************************************************/

 eng_max = leed_energy_last(eng) - v_par->vr;
 faux_r = R_log(v_par->epsilon) / c_par->dmin;
 k_max_2 = faux_r*faux_r + 2*eng_max;
 g_max_2 = faux_r*faux_r - 2*v_par->vr;
 if(g_max_2 < 2*leed_energy_last(eng)) g_max_2 = 2*leed_energy_last(eng);
 k_max = R_sqrt((g_max_2 > k_max_2) ? g_max_2 : k_max_2);

 faux_r = k_max + R_hypot(c_par->a_1[1], c_par->a_1[2]) + R_hypot(c_par->a_1[3], c_par->a_1[4]);
 faux_r = c_par->rel_area_sup * c_par->area * faux_r*faux_r / (4.*PI);
 if( !(faux_r < 1.e6) )             /* also true for nan */
 {
#ifdef ERROR
   fprintf(STDERR," *** error (leed_beam_gen): too many beams (%.1e), check energies and lattice\n",
           faux_r);
#endif
   exit(1);
 }
 iaux =  3 + 2 * (int) faux_r;      /* for k_max_2 and g_max_2 */

 if (*p_beams == NULL)
  *p_beams = (leed_beam_t *)calloc(iaux, sizeof(leed_beam_t));
 else
  *p_beams = (leed_beam_t *)realloc(*p_beams, iaux*sizeof(leed_beam_t));

 if(*p_beams == NULL)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (leed_beam_gen): allocation error.\n");
#endif
   exit(1);
 }
 else
 {
   beams = *p_beams;
 }

#ifdef CONTROL_X
 fprintf(STDCTR,"(leed_beam_gen): eng_max  = %.2f, vr = %.2e\n",
                 eng_max * HART, v_par->vr * HART);
 fprintf(STDCTR,"(leed_beam_gen): dmin  = %.2f, epsilon = %.2e\n",
                 c_par->dmin * BOHR, v_par->epsilon);
 fprintf(STDCTR,"(leed_beam_gen): k_max = %.2f, max. No of beams = %2d\n",
                 k_max, iaux);
#endif


/**********************************************************************
  Some often used values:
  - indices of the basic superstructure vectors (mij)
  - reciprocal (1x1) lattice vectors (g1/2_x/y)
  - k_in at max. energy (k_in)
**********************************************************************/

 m11 = c_par->m_recip[1], m12 = c_par->m_recip[2];
 m21 = c_par->m_recip[3], m22 = c_par->m_recip[4];

 g1_x = c_par->a_1[1]; g1_y = c_par->a_1[2];
 g2_x = c_par->a_1[3]; g2_y = c_par->a_1[4];

/* k_in depends on the energy in vacuum, as in leed_par_update */
 faux_r = R_sin(v_par->theta) * R_sqrt(2*leed_energy_last(eng));
 k_in[0] = R_fabs(faux_r);
 k_in[1] = faux_r * R_cos(v_par->phi);
 k_in[2] = faux_r * R_sin(v_par->phi);

#ifdef CONTROL_X
 fprintf(STDCTR,"(leed_beam_gen): a1 = (%.2f, %.2f)",   g1_x, g1_y);
 fprintf(STDCTR,        "\ta2 = (%.2f, %.2f)\n", g2_x, g2_y);
#endif

/**********************************************************************
  Determine number of beam sets (n_set) 
  and offsets (store in bm_off)
  Each beam set is represented exactly once within the first BZ 
  (i.e. within the diamond: (0,0)(1,0)(0,1)(1,1)) 
  => raster through the first BZ and store all fractional
     order beams in the array bm_off.
**********************************************************************/
 
 n_set = (int) R_nint(c_par->rel_area_sup);
 bm_off = (leed_beam_t *)leed_need(calloc(n_set, sizeof(leed_beam_t)));

 (bm_off+0)->ind_1 = 0.;
 (bm_off+0)->ind_2 = 0.;
 (bm_off+0)->k_r[1] = 0.;
 (bm_off+0)->k_r[2] = 0.;

#ifdef CONTROL_X
     fprintf(STDCTR,"(leed_beam_gen): set %d: %5.2f %5.2f (%5.2f %5.2f)\n", 
             0, (bm_off)->ind_1, (bm_off)->ind_2,
             (bm_off)->k_r[1], (bm_off)->k_r[2]);
#endif

 iaux = leed_beam_set_range(c_par, 0, NULL, NULL);
 for(n1 = -iaux, i_set = 1; n1 <= iaux; n1++)
 for(leed_beam_set_range(c_par, n1, &n2, &n2_max); (n2 <= n2_max) && (i_set < n_set); n2++)
 {
   k_x = n1*m11 + n2*m21;
   k_y = n1*m12 + n2*m22;
/* 0 can be a small negative number */
   if( (k_x < 0.) && (k_x > -K_TOLERANCE) ) k_x = 0.;
   if( (k_y < 0.) && (k_y > -K_TOLERANCE) ) k_y = 0.;
   if( (k_x >= 0.) && (k_x + K_TOLERANCE < 1.) && 
       (k_y >= 0.) && (k_y + K_TOLERANCE < 1.) &&
       (R_hypot(k_x, k_y) > K_TOLERANCE)          )
   {
     (bm_off+i_set)->ind_1 = k_x;
     (bm_off+i_set)->ind_2 = k_y;
     (bm_off+i_set)->k_r[1] = k_x*g1_x + k_y*g2_x;
     (bm_off+i_set)->k_r[2] = k_x*g1_y + k_y*g2_y;

     i_set ++;
   }
 } /* for n1,n2 */
 
 if( i_set != n_set)
 {
#ifdef ERROR
   fprintf(STDERR," *** error (leed_beam_gen): %d beam sets found instead of %d, check superstructure\n",
           i_set, n_set);
#endif
   exit(1);
 }

/*********************************************************
  Find the beams within the radius defined by k_max
  - determine boundaries for beam indices n1 and n2
  - loop over beam indices.
*********************************************************/ 
 
/* a1 = length of g1 */
 a1 = R_hypot(g1_x, g1_y);
/* a2 = length of g2 */
 a2 = R_hypot(g2_x, g2_y);

/* area of the reciprocal unit cell */
 faux_i = R_fabs(g1_x*g2_y - g1_y*g2_x);

/*
  The beams with the index n2 are on a line parallel to g1. The distance between
  two of these lines is area/a1 (n1: area/a2).
*/
 n2_max = 2 + (int)((k_max + k_in[0]) * a1 / faux_i);
 n1_max = 2 + (int)((k_max + k_in[0]) * a2 / faux_i);

#ifdef CONTROL_X
 fprintf(STDCTR,"(leed_beam_gen): n1_max = %2d, n2_max = %2d\n", n1_max, n2_max);
#endif

/*
  k_r, k_i is now defined by the complex energy
*/
 cri_sqrt(&k_r, &k_i, 2.*eng_max, 2.*v_par->eng_i);

/**********************************************************************
  Loop over beam sets
**********************************************************************/

 for(i_set = 0, i_beams = 0, offset = 0; 
     i_set < n_set; 
     i_set ++, offset = i_beams)
 {
  /*********************************************************
    Find the beams within the radius defined by k_max
    (loop over beam indices)
  *********************************************************/ 
   for(n1 = -n1_max; n1 <= n1_max; n1 ++)
   for(n2 = -n2_max; n2 <= n2_max; n2 ++)
   {
     k_x = n1*g1_x + n2*g2_x + (bm_off+i_set)->k_r[1];
     k_y = n1*g1_y + n2*g2_y + (bm_off+i_set)->k_r[2];

     if( (SQUARE(k_x + k_in[1]) + SQUARE(k_y + k_in[2]) <= k_max_2) ||
         (SQUARE(k_x) + SQUARE(k_y) <= g_max_2) )
     {
/*
  indices, k_par, k_x/y
*/
       (beams + i_beams)->ind_1 = (real)n1 + (bm_off+i_set)->ind_1;
       (beams + i_beams)->ind_2 = (real)n2 + (bm_off+i_set)->ind_2;

       (beams + i_beams)->k_r[1] = k_x;
       (beams + i_beams)->k_r[2] = k_y;
       (beams + i_beams)->k_par  = SQUARE(k_x) + SQUARE(k_y);

       (beams + i_beams)->k_i[1] = 0.;
       (beams + i_beams)->k_i[2] = 0.;

       (beams + i_beams)->set = i_set;
/*
  Akz_r = (area of the unit cell)^-1
*/
       (beams + i_beams)->Akz_r = 1./c_par->area;

       i_beams ++;
     } /* if inside k_max */
   } /* for n1/n2 */
  /*********************************************************
    1st pass: Sort the beams according to the parallel component
    (i.e. smallest k_par first)
  *********************************************************/ 
#ifdef CONTROL
 fprintf(STDCTR,"(leed_beam_gen): SORTING %2d beams in set %d:\n", 
                i_beams - offset, i_set);
#endif
   for(n1 = offset; n1 < i_beams; n1 ++)
   {
     for(n2 = n1+1; n2 < i_beams; n2 ++)
     {
       if((beams + n2)->k_par < (beams + n1)->k_par )
       {
         memcpy( & beam_aux, beams + n2, sizeof(leed_beam_t) );
         memcpy( beams + n2, beams + n1, sizeof(leed_beam_t) );
         memcpy( beams + n1, & beam_aux, sizeof(leed_beam_t) );
       }
     } /* n2 */
   }  /* n1 */

  /*********************************************************
    2nd pass: Sort the beams according to the 1st and 2nd index
    (i.e. smallest indices first)
  *********************************************************/ 
   for(n1 = offset; n1 < i_beams; n1 ++)
   {
     for(n2 = n1+1; 
         (n2 < i_beams) &&
         (fabs( (beams + n2)->k_par - (beams + n1)->k_par ) < K_TOLERANCE);
         n2++)
     {
       if((beams + n2)->ind_1 < (beams + n1)->ind_1 )
       {
         memcpy( & beam_aux, beams + n2, sizeof(leed_beam_t) );
         memcpy( beams + n2, beams + n1, sizeof(leed_beam_t) );
         memcpy( beams + n1, & beam_aux, sizeof(leed_beam_t) );
       }
       if( (IS_EQUAL_REAL((beams + n2)->ind_1, (beams + n1)->ind_1 )) &&
           ((beams + n2)->ind_2 < (beams + n1)->ind_2 )  )
       {
         memcpy( & beam_aux, beams + n2, sizeof(leed_beam_t) );
         memcpy( beams + n2, beams + n1, sizeof(leed_beam_t) );
         memcpy( beams + n1, & beam_aux, sizeof(leed_beam_t) );
       }
     } /* n2 */
#ifdef CONTROL
 fprintf(STDCTR,"%2d: (%6.2f, %6.2f):\t",
                n1, (beams + n1)->ind_1, (beams + n1)->ind_2);
 fprintf(STDCTR,"\td_par: %.2f\tk_r: (%5.2f, %5.2f, %5.2f)\n",
                R_sqrt((beams + n1)->k_par),  (beams + n1)->k_r[1],
                (beams + n1)->k_r[2], (beams + n1)->k_r[3]);
#endif
   }  /* n1 */
 } /* for i_set */

/*
  Set k_par of the last element of the list to the terminating value.
*/
 (beams + i_beams)->k_par = F_END_OF_LIST;

 return(n_set);
}  /* end of function leed_beam_gen */
