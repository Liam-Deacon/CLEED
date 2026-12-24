/*********************************************************************
GH/05.07.03

  file contains functions:

  leed_ms_nd         (20.07.95)
     Calculate scattering matrix for Bravais layer.

 Changes:
 GH/20.07.95 - Creation (leed_ms)
 GH/31.07.95 - include matrix multiplication Y * Tii *Y (i.e. make
               msltok obsolete).
 GH/03.09.97 - set return value to 1
 GH/23.09.00 - extension for non-diagonal atomic scattering matrix.
 GH/05.07.03 - bug fix: update all "old" values at the end of function.

*********************************************************************/
/**
 * @file lmsbravlnd.c
 * @brief Multiple scattering: diffraction matrices of a Bravais layer.
 */

#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>

#include "leed.h"
#include "leed_energies.h"


/*======================================================================*/

/*======================================================================*/

/**
 * @brief Calculate the diffraction matrices of a layer with one atom per unit cell
 * (Bravais layer).
 *
 * The elements for the scattering of the beam k (column) into the beam k' (row) are
 *
 * @f[ M_{\mathbf{k}'\mathbf{k}} = \frac{8 \pi^2 i}{k A k'_z}
 *     \sum_{lm, l'm'} Y_{lm}(\mathbf{k}') \, \tau_{lm,l'm'} \,
 *     Y^*_{l'm'}(\mathbf{k}) \; + \; \delta_{\mathbf{k}'\mathbf{k}}
 *     \;\; (\delta \mbox{ only for transmission}) @f]
 *
 * where @f$ \tau @f$ is the matrix for the scattering within the layer, A the area of
 * the unit cell and @f$ k = \sqrt{2 (E_r + i E_i)} @f$. For T_DIAG, @f$ \tau @f$ is the
 * TRANSPOSED matrix of leed_ms_tmat_ii(); for T_NOND it is the matrix of
 * leed_ms_tmat_nd_ii(). The origin is the centre of the atom.
 *
 * | Matrix | Incoming beam | Outgoing beam |              |
 * |--------|---------------|---------------|--------------|
 * | Tpp    | k(+)          | k(+)          | transmission |
 * | Tmm    | k(-)          | k(-)          | transmission |
 * | Rpm    | k(-)          | k(+)          | reflection   |
 * | Rmp    | k(+)          | k(-)          | reflection   |
 *
 * "+" is a wave in the direction of +z (out of the crystal), "-" a wave in the
 * direction of -z (into the crystal).
 *
 * The lattice sum, @f$ \tau @f$ and the spherical harmonics are kept until the next
 * call (separately for each thread). They are used again if @c eng_v, @c eng_r,
 * @c eng_i, the beam set, the number of beams and l_max are exactly the same as in the
 * last call. If then the type of the atom is another one, only @f$ \tau @f$ is
 * calculated again.
 *
 * @note Other changes are not noticed as long as these values are the same: @c a_lat,
 *       @c rel_area, @c epsilon, the direction of the beams and the values in @c p_tl.
 *
 * @param[in,out] p_Tpp  Matrix Tpp (n x n for n beams). Each of the four pointers can
 *                       point to NULL for a new matrix, or to an old matrix. The
 *                       caller frees them with matfree().
 * @param[in,out] p_Tmm  Matrix Tmm.
 * @param[in,out] p_Rpm  Matrix Rpm.
 * @param[in,out] p_Rmp  Matrix Rmp.
 * @param[in] v_par      Parameters which change during the energy loop. Used:
 *                       @c eng_v, @c eng_r, @c eng_i, @c l_max (largest l),
 *                       @c p_tl (atomic scattering matrices, either diagonal or not)
 *                       and @c epsilon (smallest amplitude for the lattice sum).
 * @param[in] layer      Layer. Used: type and @c t_type (T_DIAG or T_NOND) of the
 *                       first atom, @c a_lat (lattice vectors
 *                       a1_x, a2_x, a1_y, a2_y with the index 1 to 4, in Bohr) and
 *                       @c rel_area (area of the unit cell relative to 1x1).
 * @param[in] beams      Beams of the current beam set, from
 *                       leed_beam_get_selection() or leed_beam_set().
 *
 * @retval 1  if o.k.
 * @retval 0  if @c t_type is wrong (only if EXIT_ON_ERROR is not defined; otherwise
 *            the program ends).
 *
 * @see leed_ms_compl_nd() for layers with several atoms per unit cell.
 *
 * @ingroup leed_fn_scatter
 */
int leed_ms_nd ( mat *p_Tpp, mat *p_Tmm, mat *p_Rpm, mat *p_Rmp,
                 leed_var_t *v_par,
                 leed_layer_t * layer,
                 leed_beam_t * beams)
{

static LEED_THREAD_LOCAL int old_set  = I_END_OF_LIST;
static LEED_THREAD_LOCAL int old_n_beams  = I_END_OF_LIST;
static LEED_THREAD_LOCAL int old_type = I_END_OF_LIST;
static LEED_THREAD_LOCAL int old_l_max = I_END_OF_LIST;

static LEED_THREAD_LOCAL real old_eng_v = F_END_OF_LIST, old_eng_r = F_END_OF_LIST,
                               old_eng_i = F_END_OF_LIST;

static LEED_THREAD_LOCAL mat Llm = NULL, Tii = NULL;
static LEED_THREAD_LOCAL mat Yin_p = NULL, Yin_m = NULL, Yout_p = NULL, Yout_m = NULL;

int n_beams, i_beams;
int l_max;
int i_type, t_type;
int iaux, i_c;

real pref_r, pref_i, faux_r, faux_i;
real *ptr_r, *ptr_i;

mat Maux;


/*************************************************************************
 Preset often used values: i_type, l_max, n_beams
*************************************************************************/
 
 Maux = NULL;

 t_type = (layer->atoms)->t_type;
 i_type = (layer->atoms)->type;
 l_max = v_par->l_max;

 for(n_beams = 0; 
    ! IS_EQUAL_REAL((beams + n_beams)->k_par, F_END_OF_LIST); 
    n_beams ++);

#ifdef CONTROL
 fprintf(STDCTR,"(leed_ms_nd): l_max = %d, "
            "No of beams = %d, atom type = %d\n", l_max, n_beams, i_type);
#endif

/*************************************************************************
 Check if t_type has the right value
*************************************************************************/

 if( (t_type != T_DIAG) && (t_type != T_NOND) )
 {
#ifdef ERROR
    fprintf(STDERR,
            "*** error (leed_ms_nd): unknown matrix type of t-matrix.\n");
#endif
#ifdef EXIT_ON_ERROR
   leed_exit(1);
#else
   return(0);
#endif
 }

/*************************************************************************
 Check if the current beam set was used in the previous call. The
 energies must be exactly equal: a thread may have calculated any other energy
 before.
 - if not, recalculate lattice sum, scattering matrix, and spherical 
   harmonics.
 - if yes, reuse lattice sum, scattering matrix, and spherical
   harmonics and recalculate the (lm) scattering matrix only if the
   atom type has changed.
*************************************************************************/

 if( (old_eng_v   != v_par->eng_v) ||
        (old_eng_r   != v_par->eng_r) ||
        (old_eng_i   != v_par->eng_i) ||
        (old_set     != beams->set)   ||
        (old_n_beams != n_beams)      ||
        (old_l_max   != l_max)           )
 {
#ifdef CONTROL
 fprintf(STDCTR,"(leed_ms_nd): recalculate lattice sum etc.\n");
#endif

/* calculate lattice sum */
   Llm = leed_ms_lsum_ii ( Llm, beams->k_r[0], beams->k_i[0], beams->k_r,
                      layer->a_lat, 2*l_max, v_par->epsilon );
/* calculate scattering matrix */
   if(t_type == T_DIAG)
   {
     Tii = leed_ms_tmat_ii( Tii, Llm, v_par->p_tl[i_type], l_max);
     Tii = mattrans(Tii, Tii);
   }
   else if(t_type == T_NOND)
   {
     Tii = leed_ms_tmat_nd_ii( Tii, Llm, v_par->p_tl[i_type], l_max);
   }

/* Yout_p = Y(k+) */
   Yout_p = leed_ms_ymat(Yout_p, l_max, beams, n_beams);
/* Yout_m = Y(k-) */
   Yout_m = leed_ms_yp_ym(Yout_m, Yout_p);


/* Yin_p: Y*(k+) for transmission matrix. */
   Yin_p = leed_ms_yp_yxp(Yin_p, Yout_p);
/* Yin_m: Y*(k-) for reflection matrix. */
   Yin_m = leed_ms_yp_yxm(Yin_m, Yout_p);

  /********************************************************************** 
   Loop over k' (exit beams: rows of Yout_p): 
    - Multiply with factor i 8 PI^2 / (|k|*A*k'_z) 
    - i_beams is (row number - 1) and equal to the index of exit beams 
  **********************************************************************/

   /* i 8 PI^2 / (k A), k is complex as in the lattice sum */
   cri_div(&pref_r, &pref_i, 0., 8.*PI*PI / layer->rel_area, beams->k_r[0], beams->k_i[0]);

   ptr_r = Yout_p->rel + 1;
   ptr_i = Yout_p->iel + 1;
   for(i_beams = 0; i_beams < Yout_p->rows; i_beams ++)
   {
     cri_mul(&faux_r, &faux_i, pref_r, pref_i, 
             (beams+i_beams)->Akz_r, (beams+i_beams)->Akz_i);
     for(i_c = 0; i_c < Yout_p->cols; i_c ++, ptr_r ++, ptr_i ++ )
     {
       cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i); 
     }
   }  /* i_beams */

   ptr_r = Yout_m->rel + 1;
   ptr_i = Yout_m->iel + 1; 
   for(i_beams = 0; i_beams < Yout_m->rows; i_beams ++)
   { 
     cri_mul(&faux_r, &faux_i, pref_r, pref_i, 
             (beams+i_beams)->Akz_r, (beams+i_beams)->Akz_i); 
     for(i_c = 0; i_c < Yout_m->cols; i_c ++, ptr_r ++, ptr_i ++ )
     { 
       cri_mul(ptr_r, ptr_i, *ptr_r, *ptr_i, faux_r, faux_i);
     }
   }  /* i_beams */

 }
 else 
 {
  /*************************************************************************
   The current beam set was used already in the previous call: only
   the scattering matrix has to be recalculated if atom type is different.
  *************************************************************************/

   if( old_type != i_type )
   {
#ifdef CONTROL
 fprintf(STDCTR,"(leed_ms_nd): recalculate scattering matrix.\n");
#endif

  /* calculate scattering matrix */
     if(t_type == T_DIAG)
     {
       Tii = leed_ms_tmat_ii( Tii, Llm, v_par->p_tl[i_type], l_max);
       Tii = mattrans(Tii, Tii);
     }
     else if(t_type == T_NOND)
     {
       Tii = leed_ms_tmat_nd_ii( Tii, Llm, v_par->p_tl[i_type], l_max);
#ifdef CONTROL
 fprintf(STDCTR,"(leed_ms_nd): T_NOND \n");
#endif
     }

   } /* if i_type */
 }
 

/**********************************************************************
 Matrix product Yout (exit beams) * Tii * Yin (inc. beams)
**********************************************************************/
 Maux = matmul(Maux, Yout_p, Tii);

 *p_Rpm = matmul(*p_Rpm, Maux, Yin_m);
 *p_Tpp = matmul(*p_Tpp, Maux, Yin_p);

 Maux = matmul(Maux, Yout_m, Tii);

 *p_Tmm = matmul(*p_Tmm, Maux, Yin_m);
 *p_Rmp = matmul(*p_Rmp, Maux, Yin_p);


/**********************************************************************
  Add unscattered wave (identity) to transmission matrices Tpp and Tmm
**********************************************************************/

 iaux = (*p_Tpp)->rows * (*p_Tpp)->cols;
 for(i_c = 1; i_c <= iaux; i_c += (*p_Tpp)->cols + 1)
 {
   (*p_Tpp)->rel[i_c] += 1.;
   (*p_Tmm)->rel[i_c] += 1.;
 }
 
/**********************************************************************
  Update energy, beam_set, and beam_num, l_max, i_type 
**********************************************************************/
   old_eng_v = v_par->eng_v;
   old_eng_r = v_par->eng_r;
   old_eng_i = v_par->eng_i;
   old_set = beams->set;
   old_n_beams = n_beams;
   old_l_max = l_max;
   old_type = i_type;
   
 return(1);
} /* end of function leed_ms_nd */
/*======================================================================*/
