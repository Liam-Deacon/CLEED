/*
 * test_leed_energies.c
 *
 * Order of the results and end of the program in leed_energies_run, without a
 * LEED calculation. Lower energies take longer, therefore the threads finish in
 * the wrong order.
 *
 * test_leed_energies parts
 *   compares the energies of all parts (option -p of the programs) with those of the
 *   complete calculation. They must be the same to the last bit.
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
#include <string.h>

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

#define N_FINE 1000

static real fine[N_FINE + 1];
static int n_fine;

static void collect(leed_energies_t *run)
{
    real energy;

    while (leed_energies_next(run, &energy)) {
        leed_energies_begin_output(run);
        if (n_fine <= N_FINE) fine[n_fine++] = energy;
        leed_energies_end_output(run);
    }
}

static real all[N_FINE];

static int compare_part(leed_energies_t *run, const leed_energy_t *eng)
{
    int expected = (N_FINE - run->part) / run->n_parts + 1;
    int i;

    n_fine = 0;
    leed_energies_run(run, collect, eng, N_FINE, stdout, 1);
    for (i = 0; i < expected && i < n_fine; i++)
        if (fine[i] != all[run->part - 1 + i * run->n_parts]) break;
    if (i == expected && n_fine == expected) return 0;
    printf("part %d/%d: %d energies, another energy number %d\n", run->part, run->n_parts, n_fine, i);
    return 1;
}

static int compare_parts(void)
{
    leed_energies_t run = {0};
    leed_energy_t eng = {0};
    int i;

    eng.ini = 40.004 / HART;
    eng.stp = 0.011 / HART;
    eng.fin = eng.ini + (N_FINE - 1) * eng.stp;
    leed_energies_run(&run, collect, &eng, N_FINE, stdout, 1);
    if (n_fine != N_FINE) return printf("%d energies\n", n_fine), 1;
    for (i = 0; i < N_FINE; i++) all[i] = fine[i];
    for (run.n_parts = 1; run.n_parts < 60; run.n_parts++) {
        for (run.part = 1; run.part <= run.n_parts; run.part++)
            if (compare_part(&run, &eng)) return 1;
    }
    printf("all parts have the same energies\n");
    return 0;
}

int main(int argc, char *argv[])
{
    leed_energies_t run = {0};
    leed_energy_t eng = {0};

    if (strcmp(argv[1], "parts") == 0) return compare_parts();
    n_threads = atoi(argv[1]);
    if (n_threads > N_ENG) n_threads = N_ENG;
    if (argc > 2) fail = atoi(argv[2]);
    eng.ini = 0.0;
    eng.stp = 1.0;
    eng.fin = N_ENG - 1.0;
    leed_energies_run(&run, loop, &eng, N_ENG, stdout, atoi(argv[1]));
    return 0;
}
