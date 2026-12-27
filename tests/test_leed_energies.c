/*
 * test_leed_energies.c
 *
 * Order of the results and end of the program in leed_energies_run, without a
 * LEED calculation. Lower energies take longer, therefore the threads finish in
 * the wrong order.
 *
 * test_leed_energies THREADS [FAIL]
 *   prints one line for each energy. The energies from number FAIL on end with
 *   leed_exit(3).
 *
 * Without FAIL, every thread keeps its first energy until all THREADS threads
 * have one. This never ends if the energies are calculated one after another.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#define ADD(x, n) (InterlockedExchangeAdd(&(x), (n)) + (n))
#define PAUSE()   Sleep(1)
#else
#include <unistd.h>
#define ADD(x, n) __sync_add_and_fetch(&(x), (n))
#define PAUSE()   usleep(1000)
#endif

#include "leed.h"
#include "leed_energies.h"

#define N_ENG 40

static int fail = N_ENG, n_threads;
static volatile long started = 0;

static void loop(leed_energies_t *run)
{
    real energy;
    FILE *out;
    int first = 1;

    while (leed_energies_next(run, &energy)) {
        int i, index = (int)floor(energy + 0.5);
        volatile double work = 0.0;

        if (first && fail == N_ENG) {
            ADD(started, 1);
            for (i = 0; ADD(started, 0) < n_threads; i++) {
                if (i > 20000) {
                    fprintf(stderr, "%ld threads instead of %d\n", ADD(started, 0), n_threads);
                    exit(4);
                }
                PAUSE();
            }
        }
        first = 0;
        for (i = 0; i < (N_ENG - index) * 100000; i++) work += sqrt((double)i);
        if (index >= fail) leed_exit(3);
        out = leed_energies_begin_output(run);
        fprintf(out, "%d ", index);
        fprintf(out, "%d\n", index * index);
        leed_energies_end_output(run);
    }
}

int main(int argc, char *argv[])
{
    leed_energies_t run = {0};
    leed_energy_t eng = {0};

    n_threads = atoi(argv[1]);
    if (n_threads > N_ENG) n_threads = N_ENG;
    if (argc > 2) fail = atoi(argv[2]);
    eng.ini = 0.0;
    eng.stp = 1.0;
    eng.fin = N_ENG - 1.0;
    run.part = run.n_parts = 1;
    leed_energies_run(&run, loop, &eng, N_ENG, stdout, atoi(argv[1]));
    return 0;
}
