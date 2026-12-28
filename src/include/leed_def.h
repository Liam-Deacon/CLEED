/* cppcheck-suppress-file unusedStructMember ; used in the source files, see docs/static-analysis.md */
/**
 * @file leed_def.h
 * @brief Type definitions and constants for LEED calculations.
 *
 * This file provides:
 * - Physical constants and conversion factors
 * - Tolerance values and program parameters
 * - Core data structures for atoms, layers, crystals, beams
 *
 * @ingroup leed_core
 *
 * Changes:
 * GH/20.09.95 
 * ST/16.07.97
 * GH/02.09.97 - change beam_str and cryst_str (add. elements),
 *               define S0, SX, SY, SXY.
 * WB/07.08.98 - add k_rsym (symmetry related beams) to beam_str.
 * WB/27.08.98 - include symmetry flags in crystal struct
 * GH/03.05.00 - include t_type in atom_str.
 *             - include t_type in phs_str.
 * LD/28.07.14 - added struct typedefs and doxygen compatible comments
 *
 * version SYM 1.1 + TEMP 0.5
 * GH/27.09.00 - same include file for version SYM 1.1 + TEMP 0.5
 */

#ifndef LEED_DEF_H
#define LEED_DEF_H

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

#include "leed_ver.h"
#include "real.h"
#include "mat_def.h"

/**
 * @defgroup leed_constants Physical Constants
 * @ingroup leed_core
 * @brief Fundamental constants and conversion factors.
 *
 * Source: CRC Handbook, 73rd Edition
 * @{
 */

#define HART  27.2113962       /**< Hartree in eV */
#define BOHR  0.529177249      /**< Bohr radius in Angstroms */
#define MEL_U 5.48579903e-4    /**< Electron mass in amu (atomic mass units) */
#define U_MEL 1822.88850636    /**< 1 amu in multiples of the electron mass */
#define KB    3.16682941e-6    /**< Boltzmann constant in Hartree/K */

/** @} */ /* end of leed_constants group */

/**
 * @defgroup leed_tolerances Tolerances and Thresholds
 * @ingroup leed_core
 * @brief Program parameters for convergence and precision.
 * @{
 */

/* Defaults */

/*! \def PHASE_PATH 
 *
 * default path name for phase shift input relative to HOME directory */
#define PHASE_PATH "phase"
                               
/*! \def DEF_TEMP 
 *
 * default temperature for calculating thermal vibrations */
#define DEF_TEMP 300.

/*! \def R_FOR_LMAX
 *
 * default muffin-tin-radius (in BOHR) used to calculate l_max (if not given) */
#define R_FOR_LMAX 2.0         

/* Threshold values */
/*! \def MIN_DIST
 *
 * Minimum distance for Layer Doubling in BOHR (0.8 A). A crystal without a larger
 * distance between its layers cannot be calculated. */
#define MIN_DIST 1.5

/*! \def LAYER_DIST
 *
 * Atoms with a smaller vertical distance in BOHR (1.5 A) are put into one composite layer.
 * Layer doubling describes the waves between two layers by a limited number of beams. This
 * is inaccurate for small distances, whereas a composite layer is not, but it takes more
 * time if it has many atoms. */
#define LAYER_DIST 2.835

/*! \def NARROW_DIST
 *
 * There is a warning if no distance in the bulk is larger than this value in BOHR (1.1 A).
 * Then the intensities can be wrong by 10 % and more, and a smaller ep does not help. */
#define NARROW_DIST 2.079

/*! \def VI_START
 * 
 * start value for variable imag. opt. potential (100. eV/HART) */
#define VI_START 3.67493 

/* Tolerances */
/*! \def E_TOLERANCE
 *  \brief tolerance for energies in HARTREE (0.027eV) */
#define E_TOLERANCE    1.e-3   
#define GEO_TOLERANCE  1.e-3   /**< tolerance for geometrical parameters in BOHR */
#define ANGLE_TOLERANCE 1.e-3  /**< tolerance for a right angle (radian) */
#define INT_TOLERANCE  1.e-10  /**< minimum intensity > 0. */
#define K_TOLERANCE    1.e-4   /**< tolerance for k_par in (BOHR)^-1 */
#define LD_TOLERANCE   1.e-4   /**< convergence criterion for layer doubling */
#define WAVE_TOLERANCE 1.e-4   /**< tolerance for wave amplitudes */

/** @} */ /* end of leed_tolerances group */

/**
 * @defgroup leed_symmetry Symmetry Flags
 * @ingroup leed_core
 * @brief Flags for mirror planes and symmetry operations.
 * @{
 */

/* Flags for mirror planes etc. */

#define BULK 0
#define OVER 1

#define T_DIAG  0
#define T_NOND  1

#define S0  0
#define SX  1
#define SY  2
#define SXY 3

/** @} */ /* end of leed_symmetry group */

/* current version No. now in file leed_ver.h */

/**
 * @defgroup leed_crystal Crystal Structure
 * @ingroup leed_core
 * @brief Data structures for atoms, layers, and crystal parameters.
 * @{
 */

/*********************************************************************
 structures and types 
*********************************************************************/

/*********************************************************************
  struct atom_str contains all properties of a single atom
*********************************************************************/
/**
 * @brief Contains all properties of a single atom.
 */
typedef struct atom_str
{
 int  layer;      /*!< number of layer where the atom belongs to */
 int  type;       /*!< type of atom (i. e. set of phase shifts to be used) */
 int  t_type;     /*!< type of t matrix (T_DIAG or T_NOND) */
 real pos[4];     /*!< relative position inside the unit cell in BOHR: x = 1,
                   *   y = 2, z = 3 */
 real dwf;        /*!< Debye-Waller factor (not used: see dr in leed_phs_t) */
} leed_atom_t;

/*********************************************************************
  struct layer_str contains all properties of a single layer
*********************************************************************/
/**
 * @brief Contains all properties of a single layer.
 */
typedef struct layer_str
{
 int  no_of_layer;       /*!< number of layer in array */
 int  bulk_over;         /*!< BULK (0) or OVER */
 int  periodic;          /*!< 1: layer is part of the periodically repeated bulk
                          *      unit cell
                          * 0: layer is only used once 
                          */
 int  natoms;            /*!< number of atoms in the layer */
 real a_lat[5];          /*!< basis vectors of the real 2-dim unit cell stored as
                          *  standard matrix (a1,a2): 
                          *    a1x = a_lat[1], a2x = a_lat[2]
                          *    a1y = a_lat[3], a2y = a_lat[4] 
                          */
 real rel_area;          /*!< area of the unit cell relative to 1x1 */
 real reg_shift[4];      /*!< 2-dim vector pointing to the axis 
                          *   of rot. symmetry/mirror plane 
                          */
 real vec_from_last[4];  /*!< vector from the origin of layer (n-1) */
 real vec_to_next[4];    /*!< vector to the origin of layer (n+1) */
 leed_atom_t *atoms; /*!< properties of the atoms within the composite 
                          * (or Bravais) layers */
} leed_layer_t;

/**
 * @brief Real part of the optical potential which depends on the energy, see leed_vr().
 */
typedef struct vr_str
{
 int lines;       /*!< number of lines "vr:" in the bulk file */
 int used;        /*!< 0: the potential is constant */
 real c[4];       /*!< c0 to c3 of the input line "vr: rundgren c0 c1 c2 c3" (eV) */
} leed_vr_t;

/*********************************************************************
  struct cryst_str contains all crystal specific program parameters
*********************************************************************/
/**
 * @brief Contains all crystal specific program parameters.
 */
typedef struct cryst_str
{

/* general parameters */
 real vr;         /*!< real part of the optical potential (Hartree, negative) */
 leed_vr_t vr_energy; /*!< used instead of vr if it depends on the energy */
 real vi;         /*!< imaginary part optical potential (Hartree, positive) */
 real temp;       /*!< crystal temperature (K) */

/* symmetries */
 int n_rot;       /*!< degree of rotational symmetry */
 real rot_axis[4];/*!< axis of rotational symmetry */
 int n_mir;       /*!< number of mirror plane */
 real *m_plane;   /*!< points define mirror plane */
 real *alpha;     /*!< angle of the mirror plane (radian) */

/* 1x1 unit cell */
 real a[5];       /*!< basis vectors of the real 2-dim unit cell stored as
                   *   standard matrix (a1,a2): 
                   *     a1x = a[1], a2x = a[2]
                   *     a1y = a[3], a2y = a[4] 
                   */
 real a_1[5];     /*!< inverse of a (= 2PI * (a^-1)) 
                   *   => the rows are the basis vectors of the reciprocal 
                   *   2-dim unit cell: 
                   *     a*1x = a_1[1], a*1y = a_1[2]
                   *     a*2x = a_1[3], a*2y = a_1[4] 
                   */
 real area;       /*!< Area of the real 2-dim (1x1) unit cell */
                              
 real m_trans[5]; /*!< 2x2 transformation matrix: unit cell used in the programs
                   *   with respect to the input: a_inp = m_trans * a_prg 
                   */

/* superstructure */
 real m_super[5]; /*!< 2x2 superstructure matrix: b = m_super * a */
 real m_recip[5]; /*!< reciprocal 2x2 superstructure matrix: Mt^-1 */

 real b[5];       /*!< basis vectors of the real 2-dim superstructure unit cell stored as
                   *  standard matrix (b1,b2): 
                   *    b1x = b[1], b2x = b[2]
                   *    b1y = b[3], b2y = b[4]
                   */
 real b_1[5];     /*!< inverse of b (= 2PI * (b^-1))
                   *   => the rows are the basis vectors of the reciprocal 2-dim super
                   *   structure unit cell: 
                   *     b*1x = b_1[1], b*1y = b_1[2]
                   *     b*2x = b_1[3], b*2y = b_1[4] 
                   */
 real rel_area_sup; /*!< Area of the real 2-dim superstructure unit cell 
                     *   relative to (1x1) 
                     */
                     
/* stacking of layers */
 int  nlayers;    /*!< number of layers in array layers */
 leed_layer_t *layers;
                  /*!< information concerning the atomic layers */
 real dmin;       /*!< minimum interlayer distance (BOHR) */

 int  natoms;     /*!< total number of atoms */
 int  ntypes;     /*!< total number atom types */

 char **comments; /*!< comments */
} leed_cryst_t;

/** @} */ /* end of leed_crystal group */

/**
 * @defgroup leed_scattering Scattering Theory
 * @ingroup leed_core
 * @brief Phase shifts and scattering matrices.
 * @{
 */

/*********************************************************************
  struct phs_str contains all parameters concerning the phase shifts
*********************************************************************/
/**
 * @brief One element of a mixed site.
 */
typedef struct
{
 int  set;            /*!< number of the set of phase shifts of this element */
 real part;           /*!< its concentration */
} leed_mix_t;

/**
 * @brief Contains the phase shifts and the thermal vibrations of one type of atoms.
 *
 * A mixed site is also a set. It has no phase shifts of its own, but the numbers of the
 * sets of its elements, which are in front of it in the list.
 */
typedef struct phs_str
{
 int  lmax;           /*!< maximum angular momentum quantum number */
 int  neng;           /*!< number of energies in phase shift file */
 int  t_type;         /*!< type of scattering matrix: T_DIAG or T_NOND */
 real eng_max;        /*!< maximum energy (Hartree, inside the crystal) */
 real eng_min;        /*!< minimum energy (Hartree, inside the crystal) */
 real *energy;        /*!< array of energy values (Hartree) */
 real *pshift;        /*!< array of phase shift values (radian): the value for the
                       *   quantum number l and the energy No. i (from 0) has the
                       *   index i * (lmax + 1) + l */
 
 real dr[4];          /*!< thermal vibrations: dr[0] = mean square displacement
                       *   <x^2> + <y^2> + <z^2> (BOHR^2), used for T_DIAG;
                       *   dr[1], dr[2], dr[3] = root mean square displacements
                       *   in x, y, z (BOHR), used for T_NOND and to find a set
                       *   which is already in the list */
 char *input_file;    /*!< name of input file, for a mixed site the text of the input */
 int n_mix;           /*!< number of the elements of a mixed site, without vacancies */
 leed_mix_t *mix;     /*!< the elements of a mixed site, NULL for ordinary atoms */
} leed_phs_t;

/** @} */ /* end of leed_scattering group */

/**
 * @defgroup leed_beams Beam Handling
 * @ingroup leed_core
 * @brief Reciprocal space beam structures and symmetry relations.
 * @{
 */

/*********************************************************************
  struct beam_str contains all parameters of a specific beam in k-space.
*********************************************************************/
/**
 * @brief Contains all parameters of a specific beam in k-space.
 */
typedef struct beam_str 
{
 real ind_1;     /*!< h beam index in (1x1) basis A (real) */
 real ind_2;     /*!< k beam index in (1x1) basis A (real) */
 int  b_ind_1;   /*!< h beam index in super-structure basis B (integer) */
 int  b_ind_2;   /*!< k beam index in super-structure basis B (integer) */
 real k_par;     /*!< k_vector length of the parallel components (in the list of
                  *   leed_beam_gen(): square of the length without k_in) */
 real k_r[4];    /*!< real part of the k vector (1/BOHR): k_r[0] = |k|,
                  *   k_r[i] = kx,ky,kz */
 real k_i[4];    /*!< imaginary part of k vector */
 real cth_r;     /*!< real part of cos (theta(k)) */
 real cth_i;     /*!< imaginary part of cos (theta(k)) */
 real phi;       /*!< phi(k) */
 real Akz_r;     /*!< factor 1/(Akz), needed to calculate the scattering matrix */
 real Akz_i;     /*!< factor 1/(Akz), needed to calculate the scattering matrix */

/* symmetry related phase factors */
 real k_p_sym[13]; /*!< angular difference (phi) between all symmetry-related beams and the representant beam (max. 12 beams and the end of the list) */
 real k_x_sym[13]; /*!< x component of all symmetry-related beams represented by this beam (0) (max. 12 beams and the end of the list) */
 real k_y_sym[13]; /*!< y component of all symmetry-related beams represented by this beam (0) (max. 12 beams and the end of the list) */
 int  n_eqb_b;     /*!< number of equivalent beams represented by this beam (bulk layers) */
 int  n_eqb_s;     /*!< number of equivalent beams represented by this beam (superstructure) */
 real *eout_b_r;   /*!< phase factor for the outgoing beam sqrt(n_rot) S exp(+is*g')), */
 real *eout_b_i;   /*!< needed to calculate the scattering matrix, length = n_layer*/
 real *eout_s_r;   /*!< b: bulk layers, s: superstructure */
 real *eout_s_i;
 real *ein_b_r;    /*!< phase factor for the incoming beam 1/sqrt(n_rot) S exp(-i(m*phi + s*g)), */
 real *ein_b_i;    /*!< needed to calculate the scattering matrix, length = (2*l_max + 1) * n_layer*/
 real *ein_s_r;    /*!< b: bulk layers, s: superstructure */
 real *ein_s_i;

 int  set;         /*!< beam set, where the beam belongs to */
} leed_beam_t;

/** @} */ /* end of leed_beams group */

/**
 * @defgroup leed_energy Energy Loop Control
 * @ingroup leed_core
 * @brief Structures for energy-dependent calculations.
 * @{
 */

/*********************************************************************
  struct var_str contains all parameters that change during the energy 
  loop and the parameters controlling them.
*********************************************************************/
/**
 * @brief Contains all parameters that change during the energy
 *        loop and the parameters controlling them.
 */
typedef struct var_str 
{
 real eng_r;    /*!< current energy in crystal (real  part, Hartree) */
 real eng_i;    /*!< current energy in crystal (imag. part, Hartree) */
 real eng_v;    /*!< current vacuum energy (Hartree) */
 real vr;       /*!< real part of the optical potential at the current energy
                 *   (Hartree). Before the first energy: the lowest value of all
                 *   energies, for the list of beams */
 leed_vr_t vr_energy; /*!< how vr depends on the energy */
 real vi_pre;   /*!< prefactor: imag. part of the optical potential (Hartree) */
 real vi_exp;   /*!< exponent: imag. part of the optical potential */

 real theta;    /*!< polar angle of incidence (radian) */
 real phi;      /*!< azimuth angle of incidence (radian) */
 real k_in[4];  /*!< incident beam (1/BOHR):
                 *   k[0] = |k_par| k[1/2] = k_par_x/y */

 real epsilon;  /*!< smallest amplitude of the waves which is considered */
 int  l_max;    /*!< max. l quantum number used in the calculation */
 mat  *p_tl;    /*!< array of atomic scattering matrices, one for each type of
                 *   atoms: T_DIAG: (l_max + 1) x 1,
                 *   T_NOND: (l_max + 1)^2 x (l_max + 1)^2 */
} leed_var_t;

/*********************************************************************
  struct eng_str contains the parameters that control the energy loop.
*********************************************************************/
/**
 * @brief Contains the parameters that control the energy loop.
 */
typedef struct eng_str
{
 real ini;      /*!< initial energy (Hartree) */
 real fin;      /*!< final energy (Hartree) */
 real stp;      /*!< energy step (Hartree) */
} leed_eng_t;

/* Backwards-compatible alias used by several headers/sources. */
typedef leed_eng_t leed_energy_t;

/** @} */ /* end of leed_energy group */

#endif /* LEED_DEF_H */

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
}
#endif
