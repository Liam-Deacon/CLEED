/**
 * @file cleed_core.h
 * @brief The R factor of CLEED as a library, for programs in C, C++, Python and others.
 *
 * All data are in memory. The functions do not stop the program, print nothing and have no global data, so several
 * threads can use them at the same time. They return CLEED_OK or one of the errors below.
 */
/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef CLEED_CORE_H
#define CLEED_CORE_H

#include <stddef.h>

#if defined(_WIN32) && defined(CLEED_CORE_BUILD)
#define CLEED_API __declspec(dllexport)
#elif defined(__GNUC__) && defined(CLEED_CORE_BUILD)
#define CLEED_API __attribute__((visibility("default")))
#else
#define CLEED_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @name Return values */
/**@{*/
#define CLEED_OK 0
#define CLEED_ERROR_ARGUMENT (-1) /**< a missing pointer or a value out of its range */
#define CLEED_ERROR_CURVE (-2)    /**< less than two points, energies which do not increase, or a number which is not finite */
#define CLEED_ERROR_OVERLAP (-3)  /**< the curves have no common energies, or they have no structure */
#define CLEED_ERROR_MEMORY (-4)   /**< not enough memory */
#define CLEED_ERROR_FILE (-5)     /**< the file cannot be read, or a line does not have two numbers */
/**@}*/

/** @brief A short text for a return value, never NULL. */
CLEED_API const char *cleed_error_text(int error);

/** @brief The version of CLEED, for example "0.1.0". */
CLEED_API const char *cleed_core_version(void);

/** @brief One I(V) curve: n energies in eV, in increasing order, with their intensities (in any unit). */
typedef struct cleed_curve {
  size_t n;
  double *energy;
  double *intensity;
} cleed_curve;

/** @brief Memory for n points, all 0. The old content of the structure is not used and not freed. */
CLEED_API int cleed_curve_alloc(cleed_curve *curve, size_t n);

/** @brief Free the memory of cleed_curve_alloc, cleed_curve_copy or cleed_curve_read. The curve is empty afterwards. */
CLEED_API void cleed_curve_free(cleed_curve *curve);

/** @brief A copy with its own memory. Like cleed_curve_alloc, it does not free the old content of `copy`. */
CLEED_API int cleed_curve_copy(cleed_curve *copy, const cleed_curve *curve);

/**
 * @brief Read a file with two columns, energy and intensity, like the experimental files of crfac.
 *
 * Text behind the two numbers, empty lines, and lines beginning with "#" are ignored. The points are sorted. Like
 * cleed_curve_alloc, the function does not free the old content of `curve`, which is empty after an error.
 */
CLEED_API int cleed_curve_read(cleed_curve *curve, const char *file);

/**
 * @brief The intensity at an energy, on the straight line between the neighbouring points.
 *
 * Outside the curve it is the intensity of the first or last point. NaN if the curve has no points.
 */
CLEED_API double cleed_curve_interp(const cleed_curve *curve, double energy);

/** @brief The R factors, see the documentation of crfac. */
typedef enum cleed_rfactor_type {
  CLEED_RP = 1, /**< Pendry */
  CLEED_R1 = 2, /**< mean difference */
  CLEED_R2 = 3, /**< mean square difference */
  CLEED_RB = 4, /**< Rb1 */
  CLEED_RS = 5  /**< smooth variant of Pendry's R factor */
} cleed_rfactor_type;

typedef struct cleed_rfactor_options {
  int type;           /**< one of cleed_rfactor_type */
  double vi;          /**< imaginary part of the potential in eV, larger than 0. The curves are smoothed with vi/2, but
                           not below 0.2 eV */
  double shift_first; /**< the energies of the theory are moved by first, first + step, ... last (eV) */
  double shift_last;
  double shift_step;  /**< larger than 0. This is also the energy step for the comparison of the curves */
} cleed_rfactor_options;

/** @brief The values which crfac uses without options: Rp, vi = 4 eV, shifts from -10 to 10 eV in steps of 0.5 eV. */
CLEED_API void cleed_rfactor_defaults(cleed_rfactor_options *options);

/** @brief The two curves of one beam. The weight is multiplied by the length of the common energy range. */
typedef struct cleed_curve_pair {
  const cleed_curve *experiment;
  const cleed_curve *theory;
  double weight; /**< larger than 0, normally 1 */
} cleed_curve_pair;

typedef struct cleed_rfactor_result {
  double value;  /**< the smallest R factor of all shifts */
  double error;  /**< its relative error RR = sqrt(8 vi / range) */
  double shift;  /**< the shift for this R factor in eV */
  double range;  /**< sum of the compared energy ranges in eV */
  size_t curves; /**< how many of the pairs were compared at this shift */
} cleed_rfactor_result;

/**
 * @brief Compare calculated with measured curves. The result is the same as that of crfac.
 *
 * Intensities of 0 at the beginning of a theoretical curve, where the beam does not exist yet, are left out. Pairs
 * without common energies or without structure are left out too, so compare `result->curves` with n.
 *
 * @param pairs one pair for each beam
 * @param n number of pairs
 * @param options NULL for the default values
 * @param result not changed if there is an error
 */
CLEED_API int cleed_rfactor(const cleed_curve_pair *pairs, size_t n, const cleed_rfactor_options *options,
                            cleed_rfactor_result *result);

#ifdef __cplusplus
}
#endif

#endif /* CLEED_CORE_H */
