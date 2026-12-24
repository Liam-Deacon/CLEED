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

typedef struct leed_energies_str
{
/* input: not changed in the energy loop */
 leed_cryst_t *bulk, *over;
 leed_phs_t *phs_shifts;
 leed_beam_t *beams_all, *beams_out;
 const leed_var_t *v_par;
 int n_set;
 int ctr_flag;            /* cleed_sym: read or write bulk matrices */
 FILE *pro_stream;

/* used by the functions below */
 struct leed_energies_state *state;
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

/* Number of threads from CLEED_THREADS */
int leed_energies_threads(void);

#endif /* LEED_ENERGIES_H */
