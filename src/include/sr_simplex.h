/*********************************************************************
 *                       SR_SIMPLEX.H
 *
 *  GPL-3.0-or-later
 *********************************************************************/

/**
 * @file sr_simplex.h
 * @brief Shared helpers for SEARCH simplex data structures and drivers.
 *
 * SEARCH uses a historical convention of 1-based indexing for vectors and
 * matrices. These helpers preserve that contract and provide small reusable
 * building blocks used by multiple optimiser implementations and driver
 * routines.
 */

#ifndef SR_SIMPLEX_H
#define SR_SIMPLEX_H

#include "search.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Copy one 1-based point vector into another.
 *
 * @param dst Destination vector (1..ndim).
 * @param src Source vector (1..ndim).
 * @param ndim Dimensionality of the point.
 */
void sr_simplex_copy_point(real *dst, const real *src, int ndim);

/**
 * @brief Compute the centroid of all simplex vertices excluding one.
 *
 * @param p Simplex vertices `p[1..ndim+1][1..ndim]`.
 * @param centroid Output vector `centroid[1..ndim]`.
 * @param ndim Dimensionality of the problem.
 * @param exclude_index Index of the vertex to exclude (1..ndim+1).
 */
void sr_simplex_centroid_excluding(const real **p, real *centroid, int ndim, int exclude_index);

/**
 * @brief Find the lowest/highest/2nd-highest vertices by objective value.
 *
 * @param y Objective values `y[1..ndim+1]`.
 * @param ndim Dimensionality of the problem.
 * @param ilo Out index of lowest value.
 * @param ihi Out index of highest value.
 * @param inhi Out index of second-highest value.
 */
void sr_simplex_extremes(const real *y, int ndim, int *ilo, int *ihi, int *inhi);

/**
 * @brief Working buffers for simplex drivers.
 *
 * The buffers are allocated with @ref sr_alloc_vector and @ref sr_alloc_matrix
 * and are suitable for SEARCH optimiser APIs that require 1-based arrays.
 */
typedef struct sr_simplex_buffers {
  // cppcheck-suppress unusedStructMember
  int ndim;
  // cppcheck-suppress unusedStructMember
  int mpar;
  // cppcheck-suppress unusedStructMember
  real *x;    /**< scratch vector (1..ndim) */
  // cppcheck-suppress unusedStructMember
  real *y;    /**< objective values (1..mpar) */
  // cppcheck-suppress unusedStructMember
  real **p;   /**< simplex vertices (1..mpar, 1..ndim) */
} sr_simplex_buffers;

/**
 * @brief Allocate buffers for a simplex driver.
 *
 * @param b Buffer struct to fill.
 * @param ndim Dimensionality of the problem.
 * @return 0 on success, non-zero on allocation failure.
 */
int sr_simplex_buffers_alloc(sr_simplex_buffers *b, int ndim);

/**
 * @brief Free buffers allocated by @ref sr_simplex_buffers_alloc.
 *
 * @param b Buffer struct to free (fields are reset to NULL/0).
 */
void sr_simplex_buffers_free(sr_simplex_buffers *b);

/**
 * @brief Build an axis-aligned initial simplex around the origin.
 *
 * The simplex is:
 * - vertex 1: all zeros
 * - vertex (j+1): coordinate j displaced by @p dpos
 *
 * @param b Allocated simplex buffers.
 * @param dpos Initial displacement for axis-aligned vertices.
 * @param func Objective function to evaluate at each vertex.
 * @return 0 on success, non-zero on invalid inputs.
 */
int sr_simplex_build_initial(sr_simplex_buffers *b, real dpos,
                             real (*func)(const real *));

/** @brief The same with vertex 1 at @p start (NULL: all zeros). */
int sr_simplex_build_at(sr_simplex_buffers *b, const real *start, real dpos,
                        real (*func)(const real *));

/**
 * @brief Populate simplex buffers by reading a vertex file via sr_rdver().
 *
 * The function values are calculated again. They may be from other data, and
 * the files of the best geometry must exist also if a vertex stays the best.
 *
 * @param b Allocated simplex buffers.
 * @param bak_file Vertex file path.
 * @param func Function to evaluate each vertex.
 * @return 0 on success, non-zero on failure.
 */
int sr_simplex_read_vertex(sr_simplex_buffers *b, const char *bak_file,
                           real (*func)(const real *));

/** @brief Write the simplex to `${sr_project}.ver`, and the old file to `${sr_project}.vbk` (sr_amoeba.c). */
int sr_write_vertex_file(const real **p, const real *y, int ndim);

/** sr_sx_repeat(): no two new simplices in a row ended at the same structure. */
#define SR_SX_MOVES 1

/**
 * @brief Repeat a finished simplex search with new simplices around its result, until the result stays.
 *
 * The simplex method stops when the values of all corners are nearly equal, also in a flat valley far from the minimum.
 * A new, large simplex at the same place goes on from there.
 * @param b Last simplex, with calculated values. At the end the last one.
 * @param dpos First step along each parameter. Its sign changes from simplex to simplex, the first one has -dpos.
 * @param repeats Largest number of new simplices.
 * @param func Function which is minimised.
 * @param limit Largest number of calls of @p func, with those which are already in @p evals.
 * @param log_file Log file, lines are added to it.
 * @param evals Number of calls until now.
 * @return 0 if the result stays, SR_SX_MOVES, SR_AMOEBA_MAX_EVALS if no calculations are left, or -1 on failure.
 */
int sr_sx_repeat(sr_simplex_buffers *b, real dpos, int repeats, real (*func)(const real *), int limit,
                 const char *log_file, int *evals);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
