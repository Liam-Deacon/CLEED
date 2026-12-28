/* cppcheck-suppress-file unusedStructMember ; used in the source files, see docs/static-analysis.md */
/*********************************************************************
  leed_energies.h

  Energy loop of cleed_sym and cleed_nsym for one or more threads.
  The environment variable CLEED_THREADS gives the number of threads
  (default: 1).
*********************************************************************/
#ifndef LEED_ENERGIES_H
#define LEED_ENERGIES_H

#include <stdio.h>
#include "leed_def.h"

/* static work space which must not be shared by threads */
#ifdef _MSC_VER
#define LEED_THREAD_LOCAL __declspec(thread)
#else
#define LEED_THREAD_LOCAL __thread
#endif

/**
 * @brief Data of the energy loop which are shared by all threads.
 * @ingroup leed_fn_program
 */
typedef struct leed_energies_str
{
/* input: not changed in the energy loop */
 leed_cryst_t *bulk, *over;    /**< bulk and overlayer */
 leed_phs_t *phs_shifts;       /**< phase shifts */
 leed_beam_t *beams_all, *beams_out;  /**< all beams, beams for the output */
 const leed_var_t *v_par;      /**< start values: each thread needs its own copy */
 int n_set;                    /**< number of beam sets */
 int part;                     /**< part of the energies which is calculated, or 0 */
 int n_parts;                  /**< number of parts, 0 for all energies */
 int ctr_flag;            /**< cleed_sym: read or write bulk matrices */
 FILE *pro_stream;        /**< cleed_sym: file with the bulk matrices */

/* used by the functions below */
 struct leed_energies_state *state;   /**< progress of the energy loop */
} leed_energies_t;

/* Call loop(run) in n_threads threads; the results are written to
   res_stream in the order of the energies. */
void leed_energies_run(leed_energies_t *run, void (*loop)(leed_energies_t *),
                       const leed_energy_t *eng, int n_eng, FILE *res_stream,
                       int n_threads);

/* Next energy to be calculated by this thread. Returns 0 if there are no more
   energies. */
int leed_energies_next(leed_energies_t *run, real *energy);

/* Wait for the results of all lower energies. The results of this energy are
   written to the returned stream before leed_energies_end_output. */
FILE *leed_energies_begin_output(leed_energies_t *run);
void leed_energies_end_output(leed_energies_t *run);

/* Part of the energies from the option -p, for example "2/8" */
void leed_energies_part(const char *value, int *part, int *n_parts);

/* Number of threads from CLEED_THREADS */
int leed_energies_threads(void);

#endif /* LEED_ENERGIES_H */
