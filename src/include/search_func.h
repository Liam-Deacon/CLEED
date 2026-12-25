/*********************************************************************
 *                       SEARCH_FUNC.H
 *
 *  Public function prototypes for SEARCH (csearch).
 *
 *  Historical versions used non-redistributable third-party routines for
 *  optimisation and for vector/matrix helpers. Those implementations
 *  have been removed; the remaining interfaces are provided by
 *  GPL-compatible, in-tree implementations.
 *********************************************************************/

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

#ifndef SEARCH_FUNC_H
#define SEARCH_FUNC_H

#include <stdio.h>
// cppcheck-suppress missingIncludeSystem
#include <stdint.h>

/**
 * @file search_func.h
 * @brief Public function prototypes for SEARCH (csearch).
 *
 * The refactored implementations preserve the historical SEARCH calling
 * conventions, most notably the use of 1-based vectors/matrices:
 * - simplex vertices: `p[1..ndim+1][1..ndim]`
 * - function values:  `y[1..ndim+1]`
 * - vectors:          `v[1..n]`
 *
 * These interfaces are used by the SEARCH driver routines (`sr_sa`,
 * `sr_sx`, `sr_po`, `sr_er`) and utilities.
 *
 * @ingroup search_core
 */

/**
 * @addtogroup search_algos
 * @{
 */

/** @name Optimisers (derivative-free) */
///@{

#define SR_AMOEBA_MAX_EVALS (-2)

/**
 * @brief Nelder–Mead downhill simplex minimiser.
 *
 * @param p Simplex vertices (`[1..ndim+1][1..ndim]`), updated in-place.
 * @param y Function values at `p` (`1..ndim+1`), updated in-place.
 * @param ndim Dimensionality of the parameter vector.
 * @param ftol Termination tolerance (absolute difference between best/worst).
 * @param funk Objective function.
 * @param nfunk In/out evaluation counter (legacy API).
 * @return 0 on success, SR_AMOEBA_MAX_EVALS if it has stopped at the largest number of evaluations,
 *         -1 on failure.
 */
int sr_amoeba(real **p, real *y, int ndim, real ftol,
              real (*funk)(const real *), int *nfunk);

#define SR_POWELL_MAX_EVALS 1
#define SR_POWELL_MAX_ITERS 2

/**
 * @brief Powell direction-set minimiser.
 *
 * It stops after `sr_eval_limit` calls of the function if this is not 0.
 *
 * @param p In/out point vector (`1..n`).
 * @param xi In/out direction matrix (`[1..n][1..n]`), columns are directions.
 * @param n Dimensionality of the parameter vector.
 * @param ftol Termination tolerance of the function. A search along a line ends if the position is known to
 *             sqrt(ftol) of the step (the length of the direction, or the way from p if this is longer), or
 *             if the best three points have the same value.
 * @param iter Output number of iterations.
 * @param fret Output best function value.
 * @param func Objective function.
 * @return 0 if the last iteration has improved the value by less than ftol / 2, SR_POWELL_MAX_EVALS or SR_POWELL_MAX_ITERS if it has stopped
 *         at a limit, or a negative number for an error (also if the function had no value anywhere).
 */
int sr_powell(real *p, real **xi, int n, real ftol, int *iter, real *fret,
              real (*func)(const real *));
///@}

/**
 * @brief Configuration for simulated annealing. Values of 0 mean the default.
 */
typedef struct sr_sa_cfg {
  // cppcheck-suppress unusedStructMember
  int max_evals;  /**< Number of evaluations, all of them are used without max_iters (default: 2000) */
  // cppcheck-suppress unusedStructMember
  int max_iters;  /**< Largest number of evaluations at each of the 30 temperatures (default: 0, no limit). It has no
                       effect if the first temperature is never known, for example if no two points have a value. */
  // cppcheck-suppress unusedStructMember
  real step;      /**< First step of all parameters (default: dpos or 1.0). No step is longer than 5 times this. */
  // cppcheck-suppress unusedStructMember
  real temp_max;  /**< Largest first temperature, in units of the function (default: 0, no limit) */
  // cppcheck-suppress unusedStructMember
  real temp_end;  /**< Last temperature, a difference of function values which does not matter (default: 1e-4). It has
                       the unit of the function: the default is made for R factors, not for other scales. */
  // cppcheck-suppress unusedStructMember
  uint64_t seed;  /**< RNG seed (default: 0, the built-in value) */
} sr_sa_cfg;

/**
 * @brief Initialise the configuration of simulated annealing.
 *
 * @param cfg Configuration, nothing is done if it is NULL.
 * @param dpos First step, 1.0 is used if it is not above 0.
 */
void sr_sa_cfg_init(sr_sa_cfg *cfg, real dpos);

/**
 * @brief Adaptive simulated annealing (Kirkpatrick et al. 1983, Corana et al. 1987).
 *
 * The first temperature follows from the first function values. A point where the function is not a number is
 * worse than any other point.
 *
 * @param cfg Configuration (may be NULL for defaults).
 * @param ndim Dimensionality of the parameter vector.
 * @param func Objective function.
 * @param best Start point on input, the best point of all evaluations on output (`1..ndim`).
 * @param best_val Output function value at `best`, infinite if the function has no value anywhere.
 * @param evals Output number of evaluations (may be NULL).
 * @param temp_start Output first temperature, 0 if there were too few evaluations for it (may be NULL).
 * @return 0 on success, non-zero on failure.
 */
int sr_sa_optimize(const sr_sa_cfg *cfg, int ndim, real (*func)(const real *), real *best, real *best_val,
                   int *evals, real *temp_start);

/**
 * @brief Default configuration values for PSO (Clerc's constriction).
 */
#define SR_PSO_DEFAULT_INERTIA  ((real)0.729)
#define SR_PSO_DEFAULT_C1       ((real)1.49445)
#define SR_PSO_DEFAULT_C2       ((real)1.49445)

/**
 * @brief Configuration for particle swarm optimisation (PSO).
 */
typedef struct sr_pso_cfg {
  // cppcheck-suppress unusedStructMember
  int swarm_size; /**< Number of particles (default: 10*ndim or 10, range: >0) */
  // cppcheck-suppress unusedStructMember
  int max_iters;  /**< Maximum iterations (default: 200, range: >0) */
  // cppcheck-suppress unusedStructMember
  int max_evals;  /**< Maximum evaluations (default: 10000, range: >0) */
  real inertia;   /**< Inertia weight (default: 0.729, range: 0.0-1.0) */
  real c1;        /**< Cognitive coefficient (default: 1.49445, range: >0.0) */
  real c2;        /**< Social coefficient (default: 1.49445, range: >0.0) */
  real v_max;     /**< Maximum velocity (default: dpos or 1.0, range: >0.0) */
  // cppcheck-suppress unusedStructMember
  uint64_t seed;  /**< RNG seed (default: 0/random, range: any) */
} sr_pso_cfg;

/**
 * @brief Initialise PSO defaults based on dimensionality and dpos.
 *
 * This function initializes a configuration structure with default values
 * suitable for most problems. It modifies the `cfg` structure in-place.
 *
 * @param cfg Pointer to the configuration structure to initialise. If NULL,
 *            the function does nothing.
 * @param ndim Dimensionality of the parameter vector (must be > 0).
 * @param dpos Initial search range (step size) for parameters. Defaults to
 *             1.0 if <= 0.0. Used to set `v_max`.
 *
 * Default values set:
 * - swarm_size: max(10, 10 * ndim)
 * - max_iters: 0 (defer to optimiser default)
 * - max_evals: 0 (defer to optimiser default)
 * - inertia: 0.729
 * - c1 (cognitive): 1.49445
 * - c2 (social): 1.49445
 * - v_max: dpos (or 1.0)
 * - seed: 0
 *
 * This function has no return value.
 */
void sr_pso_cfg_init(sr_pso_cfg *cfg, int ndim, real dpos);

/**
 * @brief Particle swarm optimisation (PSO) minimiser.
 *
 * @param cfg Configuration (may be NULL for defaults).
 * @param ndim Dimensionality of the parameter vector.
 * @param func Objective function.
 * @param best Output best point (`1..ndim`).
 * @param best_val Output best function value.
 * @param evals In/out evaluation counter (may be NULL).
 * @return 0 on success, non-zero on failure.
 */
int sr_pso_optimize(const sr_pso_cfg *cfg, int ndim, real (*func)(const real *),
                    real *best, real *best_val, int *evals);

/**
 * @brief Configuration for differential evolution (DE).
 */
typedef enum sr_de_conv_mode {
  SR_DE_CONV_NONE = 0,  /**< Disable convergence-based early stopping. */
  SR_DE_CONV_NONNEG,    /**< Stop when 0 <= best_val <= conv_tol. */
  SR_DE_CONV_ABS        /**< Stop when |best_val| <= conv_tol. */
} sr_de_conv_mode;

typedef struct sr_de_cfg {
  // cppcheck-suppress unusedStructMember
  int population; /**< Population size (default: 10*ndim, min: 20, range: >0) */
  // cppcheck-suppress unusedStructMember
  int max_iters;  /**< Maximum iterations (default: 0/optimiser default, range: >=0) */
  // cppcheck-suppress unusedStructMember
  int max_evals;  /**< Maximum evaluations (default: 0/optimiser default, range: >=0) */
  // cppcheck-suppress unusedStructMember
  real weight;    /**< Differential weight F (default: 0.8, range: (0, 2]) */
  // cppcheck-suppress unusedStructMember
  real crossover; /**< Crossover probability CR (default: 0.9, range: [0, 1]) */
  // cppcheck-suppress unusedStructMember
  real init_span; /**< Initial span per dimension (default: dpos or 1.0, range: >0) */
  // cppcheck-suppress unusedStructMember
  real conv_tol;  /**< Convergence tolerance (default: R_TOLERANCE, range: >0) */
  // cppcheck-suppress unusedStructMember
  sr_de_conv_mode conv_mode; /**< Convergence check mode (default: NONNEG). */
  // cppcheck-suppress unusedStructMember
  uint64_t seed;  /**< RNG seed (0 = use internal default) */
} sr_de_cfg;

/**
 * @brief Initialise DE defaults based on dimensionality and dpos.
 *
 * Weight (F) is clamped to (0, 2] and crossover (CR) to [0, 1].
 */
void sr_de_cfg_init(sr_de_cfg *cfg, int ndim, real dpos);

/**
 * @brief Differential evolution (DE) minimiser.
 *
 * @param cfg Configuration (may be NULL for defaults).
 * @param ndim Dimensionality of the parameter vector.
 * @param func Objective function.
 * @param best Output best point (`1..ndim`).
 * @param best_val Output best function value.
 * @param evals In/out evaluation counter (may be NULL).
 * @return 0 on success, non-zero on failure.
 */
int sr_de_optimize(const sr_de_cfg *cfg, int ndim, real (*func)(const real *),
                   real *best, real *best_val, int *evals);

/** @brief Configuration for the scan with rough calculations. */
typedef struct sr_scan_cfg {
  // cppcheck-suppress unusedStructMember
  int points;       /**< Rough structures inside the limits (default: 100*ndim, at least 200) */
  // cppcheck-suppress unusedStructMember
  real span;        /**< Largest change of each parameter in the scan (default: 0.4) */
  // cppcheck-suppress unusedStructMember
  real step;        /**< First step of the simplex searches (default: dpos) */
  // cppcheck-suppress unusedStructMember
  int max_searches; /**< Largest number of simplex searches (default: MAX_ITER_SCAN) */
  // cppcheck-suppress unusedStructMember
  int max_evals;    /**< Largest number of exact calculations (default: MAX_EVAL_SCAN) */
  // cppcheck-suppress unusedStructMember
  uint64_t seed;    /**< RNG seed (0 = use internal default) */
} sr_scan_cfg;

/** @brief Set the defaults. */
void sr_scan_cfg_init(sr_scan_cfg *cfg, int ndim, real dpos);

/**
 * @brief Scan with a rough function, then simplex searches with the exact one from the best points.
 *
 * The starts of two searches differ by more than a quarter of the span in at least one parameter.
 *
 * @param cfg Configuration.
 * @param ndim Number of parameters.
 * @param rough Function for the scan. HUGE_VAL: the point is outside of the limits and does not count.
 * @param func Function which is minimised.
 * @param log_file One line for each simplex search is added to this file (may be NULL).
 * @param best Output best point (`1..ndim`).
 * @param best_val Output value of @p func at this point.
 * @param evals Output number of calls of @p func.
 * @return 0, or SR_AMOEBA_MAX_EVALS if it has stopped at the largest number of calls, or -1 on failure.
 */
int sr_scan_optimize(const sr_scan_cfg *cfg, int ndim, real (*rough)(const real *), real (*func)(const real *),
                     const char *log_file, real *best, real *best_val, int *evals);

/**
 * @brief Add rough settings (lm, ep, es) to a bulk file, if its own ones are better.
 * @return 0 on success, -1 if the file cannot be read or written.
 */
int sr_scan_rough_bulk(const char *file);

/** @} */ /* end of search_algos group */

/**
 * @defgroup search_eval Evaluation Interface
 * @ingroup search_core
 * @brief R-factor evaluation and geometry checking functions.
 * @{
 */

/* Drivers */

/**
 * @brief Simulated annealing search driver.
 * @param ndim Number of search dimensions.
 * @param dpos First step along each parameter.
 * @param bak_file Vertex file of a simplex search, start from its best vertex. "---": start from the input file.
 * @param log_file Log file path for progress output.
 * @see sr_sa_optimize
 * @note Based on Kirkpatrick et al. (1983) and Corana et al. (1987).
 */
void sr_sa(int ndim, real dpos, const char *bak_file, const char *log_file);

/**
 * @brief Downhill simplex (Nelder-Mead) search driver.
 * @param ndim Number of search dimensions.
 * @param dpos Initial displacement for simplex setup.
 * @param bak_file Backup file path for checkpointing.
 * @param log_file Log file path for progress output.
 * @see sr_amoeba
 * @note Based on Nelder & Mead (1965).
 */
void sr_sx(int ndim, real dpos, const char *bak_file, const char *log_file);

/**
 * @brief Powell's direction-set search driver.
 * @param ndim Number of search dimensions.
 * @param dpos First step along each parameter.
 * @param bak_file Backup file path for checkpointing.
 * @param log_file Log file path for progress output.
 * @see sr_powell
 * @note Based on Powell (1964).
 */
void sr_po(int ndim, real dpos, const char *bak_file, const char *log_file);

/**
 * @brief Particle swarm optimization search driver.
 * @param ndim Number of search dimensions.
 * @param dpos Initial displacement for particle velocity limits.
 * @param bak_file Backup file path for checkpointing.
 * @param log_file Log file path for progress output.
 * @see sr_pso_optimize
 * @note Based on Kennedy & Eberhart (1995).
 */
void sr_pso(int ndim, real dpos, const char *bak_file, const char *log_file);

/**
 * @brief Differential evolution search driver.
 * @param ndim Number of search dimensions.
 * @param dpos Initial displacement for population span.
 * @param bak_file Backup file path for checkpointing.
 * @param log_file Log file path for progress output.
 * @see sr_de_optimize
 * @note Based on Storn & Price (1997).
 */
void sr_de(int ndim, real dpos, const char *bak_file, const char *log_file);

/**
 * @brief Driver of the scan with rough calculations and simplex searches.
 * @param ndim Number of search dimensions.
 * @param dpos First step of the simplex searches.
 * @param bak_file Not used.
 * @param log_file Log file path for progress output.
 * @see sr_scan_optimize
 */
void sr_scan(int ndim, real dpos, const char *bak_file, const char *log_file);

/**
 * @brief Error-estimation search driver.
 * @param ndim Number of search dimensions.
 * @param dpos Initial displacement for error analysis.
 * @param bak_file Backup file path for checkpointing.
 * @param log_file Log file path for progress output.
 */
void sr_er(int ndim, real dpos, const char *bak_file, const char *log_file);

/** @} */ /* end of search_eval group */

/**
 * @defgroup search_io File I/O and Geometry
 * @ingroup search_core
 * @brief Input/output and geometry validation functions.
 * @{
 */

/* file input|output */

/**
 * @brief Check geometry constraints.
 * @param par Parameter vector (1-based indexing).
 * @return R-factor or penalty value.
 */
real sr_ckgeo(const real *);

/**
 * @brief Check rotational symmetry constraints.
 * @param atoms Atom array.
 * @param search Search configuration.
 * @return 0 on success, non-zero on violation.
 */
int  sr_ckrot(struct sratom_str *, struct search_str *);
/* Stop if two atoms of the same type are at the same place */
void sr_ckdouble(const struct sratom_str *, const struct search_str *);
/* Shortest vectors of a lattice, and the shortest difference of two points and their images (srckrot.c) */
void sr_reduce_lattice(const real *, real *);
real sr_nearest_image(real *, real *, const real *);

/**
 * @brief Evaluate R-factor for current geometry.
 *
 * This is the objective function called by all optimizers.
 * It writes the geometry, runs LEED, computes the R-factor.
 *
 * @param par Parameter vector (1-based indexing).
 * @return R-factor value (lower is better).
 * @see Pendry1980
 */
real sr_evalrf(const real *);

/**
 * @brief R factor + penalty with rough settings, for the scan. See sr_scan_rough_bulk.
 * @param par Parameter vector (1-based indexing).
 * @return HUGE_VAL if the geometry is outside of the limits. Nothing is calculated then.
 */
real sr_evalrf_rough(const real *par);

/**
 * @brief Write input file for LEED calculation.
 * @param par Parameter vector.
 * @param i_call Calculation iteration count.
 * @param filename Output filename.
 * @return 0 on success.
 */
int  sr_mkinp(const real *, int, char *);

/**
 * @brief Write input file for LEED calculation with mirror symmetry.
 * @param par Parameter vector.
 * @param i_call Calculation iteration count.
 * @param filename Output filename.
 * @return 0 on success.
 */
int  sr_mkinp_mir(const real *, int, char *);

/**
 * @brief Read search input file.
 * @param inp_file Input filename.
 * @return 0 on success.
 */
int  sr_rdinp(const char *);

/**
 * @brief Read vertex (simplex) from file.
 * @param ver_file Input filename.
 * @param y Function values array.
 * @param p Vertex matrix.
 * @param ndim Number of dimensions.
 * @return Number of vertices read.
 */
int  sr_rdver(const char *, real *, real **, int);

/** @} */ /* end of search_io group */

/* debye temperature */
real leed_inp_debye_temp(real , real , real );

/* help */
void search_usage(FILE * );
void search_info();

#endif /* SEARCH_FUNC_H */

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
}
#endif
