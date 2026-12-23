/*********************************************************************
  lenergies.c

  Energy loop of cleed_sym and cleed_nsym for one or more threads.

  Every energy is independent of the others. Each thread takes the next
  energy, calculates it with its own matrices, waits until the results of
  all lower energies are written, and writes its own. A thread which finds
  an error also waits for its turn before it ends the program. Therefore
  the output does not depend on the number of threads.
*********************************************************************/
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
typedef HANDLE thread_t;
typedef CRITICAL_SECTION lock_t;
typedef CONDITION_VARIABLE signal_t;
#define LOCK(l)    EnterCriticalSection(l)
#define UNLOCK(l)  LeaveCriticalSection(l)
#define WAIT(c, l) SleepConditionVariableCS(c, l, INFINITE)
#define WAKE(c)    WakeAllConditionVariable(c)
#else
#include <pthread.h>
typedef pthread_t thread_t;
typedef pthread_mutex_t lock_t;
typedef pthread_cond_t signal_t;
#define LOCK(l)    pthread_mutex_lock(l)
#define UNLOCK(l)  pthread_mutex_unlock(l)
#define WAIT(c, l) (pthread_cond_wait(c, l) == 0)
#define WAKE(c)    pthread_cond_broadcast(c)
#endif

#include "leed.h"
#include "leed_energies.h"
#ifdef USE_BLAS
#include "matblas.h"
#endif

#define MAX_THREADS 256
#define STACK_SIZE  (8 * 1024 * 1024)      /* as for the main thread */

struct leed_energies_state
{
 lock_t lock;
 signal_t written;
 void (*loop)(leed_energies_t *);
 real energy, step;
 int i_next, i_write, n_eng;    /* next energy to calculate and to write */
 FILE *res_stream;
};

/* energy which is calculated by this thread */
static LEED_THREAD_LOCAL struct leed_energies_state *my_state = NULL;
static LEED_THREAD_LOCAL int my_index = -1;

static void failed(const char *what)
{
#ifdef ERROR
 fprintf(STDERR, "*** error (leed_energies): %s\n", what);
#endif
 leed_exit(1);
}

/* wait until all lower energies are written */
static void wait_for_turn(void)
{
 LOCK(&my_state->lock);
 while(my_state->i_write < my_index)
   if( ! WAIT(&my_state->written, &my_state->lock) )
   {
#ifdef ERROR
     fprintf(STDERR, "*** error (leed_energies): waiting for another thread failed\n");
#endif
     exit(1);
   }
 UNLOCK(&my_state->lock);
}

void leed_exit(int status)
{
 if(my_index >= 0) wait_for_turn();
 exit(status);
}

int leed_energies_threads(void)
{
 const char *value = getenv("CLEED_THREADS");
 char *end;
 long n;

 if( (value == NULL) || (*value == '\0') ) return(1);
 n = strtol(value, &end, 10);
 if( (*end != '\0') || (n < 1) || (n > MAX_THREADS) )
   failed("CLEED_THREADS must be a number between 1 and 256");
 return((int)n);
}

int leed_energies_next(leed_energies_t *run, real *energy)
{
 struct leed_energies_state *s = run->state;

 LOCK(&s->lock);
 my_state = s;
 my_index = (s->i_next < s->n_eng) ? s->i_next ++ : -1;
 *energy = s->energy;
 s->energy += s->step;
 UNLOCK(&s->lock);
 return(my_index >= 0);
}

FILE *leed_energies_begin_output(leed_energies_t *run)
{
 wait_for_turn();
 return(run->state->res_stream);
}

void leed_energies_end_output(leed_energies_t *run)
{
 struct leed_energies_state *s = run->state;

 if( (fflush(s->res_stream) != 0) || ferror(s->res_stream) )
   failed("could not write the results");
 LOCK(&s->lock);
 s->i_write ++;
 WAKE(&s->written);
 UNLOCK(&s->lock);
}

#ifdef _WIN32
static unsigned __stdcall start(void *run)
#else
static void *start(void *run)
#endif
{
#ifdef USE_BLAS
 mat_blas_one_thread();
#endif
 ((leed_energies_t *)run)->state->loop((leed_energies_t *)run);
 return(0);
}

void leed_energies_run(leed_energies_t *run, void (*loop)(leed_energies_t *),
                       const leed_energy_t *eng, int n_eng, FILE *res_stream,
                       int n_threads)
{
 struct leed_energies_state s;
 thread_t thread[MAX_THREADS];
 int i;

 s.loop = loop;
 s.energy = eng->ini;
 s.step = eng->stp;
 s.i_next = s.i_write = 0;
 s.n_eng = n_eng;
 s.res_stream = res_stream;
 run->state = &s;

#ifdef USE_BLAS
 if( ! mat_blas_one_thread() )
   fprintf(STDWAR, "* warning (leed_energies_run): cannot set the number of threads of the "
                   "BLAS library. Use one, for example with OPENBLAS_NUM_THREADS=1, "
                   "OMP_NUM_THREADS=1 or VECLIB_MAXIMUM_THREADS=1.\n");
#endif

 if(n_threads > n_eng) n_threads = n_eng;
 if(n_threads > MAX_THREADS) n_threads = MAX_THREADS;

/* If a thread cannot be started, the others do its work. */
#ifdef _WIN32
 InitializeCriticalSection(&s.lock);
 InitializeConditionVariable(&s.written);
 for(i = 1; i < n_threads; i ++)
   if( (thread[i] = (HANDLE)_beginthreadex(NULL, STACK_SIZE, start, run,
                            STACK_SIZE_PARAM_IS_A_RESERVATION, NULL)) == 0 ) break;
 n_threads = i;
 if(n_threads > 1)
   fprintf(STDWAR, "(leed_energies): calculating %d energies at the same time\n", n_threads);
 loop(run);
 for(i = 1; i < n_threads; i ++)
 {
   WaitForSingleObject(thread[i], INFINITE);
   CloseHandle(thread[i]);
 }
 DeleteCriticalSection(&s.lock);
#else
 if( (pthread_mutex_init(&s.lock, NULL) != 0) || (pthread_cond_init(&s.written, NULL) != 0) )
   failed("could not prepare the threads");
 {
   pthread_attr_t attr;
   pthread_attr_init(&attr);
   pthread_attr_setstacksize(&attr, STACK_SIZE);
   for(i = 1; i < n_threads; i ++)
     if(pthread_create(thread + i, &attr, start, run) != 0) break;
   n_threads = i;
   pthread_attr_destroy(&attr);
 }
 if(n_threads > 1)
   fprintf(STDWAR, "(leed_energies): calculating %d energies at the same time\n", n_threads);
 loop(run);
 for(i = 1; i < n_threads; i ++) pthread_join(thread[i], NULL);
 pthread_cond_destroy(&s.written);
 pthread_mutex_destroy(&s.lock);
#endif

 run->state = NULL;
 if(s.i_write != n_eng) failed("results are incomplete");
}
