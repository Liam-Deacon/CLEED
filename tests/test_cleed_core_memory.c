/* The library cleed_core if there is not enough memory: each allocation fails once. The functions must return
   CLEED_ERROR_MEMORY, print nothing, free everything, and leave the result as it was. */
#include "fail_malloc.h"        /* with FAIL_MALLOC_OWN: the functions here use the real ones */

#include <math.h>

#include "cleed_core.h"
#include "test_support.h"

static long count, fail_at, in_use;

static int fails(void) { return ++count == fail_at; }

void *test_malloc(size_t size)
{
    void *memory = fails() ? NULL : malloc(size);
    if (memory != NULL) in_use++;
    return memory;
}

void *test_calloc(size_t n, size_t size)
{
    void *memory = fails() ? NULL : calloc(n, size);
    if (memory != NULL) in_use++;
    return memory;
}

void *test_realloc(void *old, size_t size)
{
    void *memory = fails() ? NULL : realloc(old, size);
    if (memory != NULL && old == NULL) in_use++;
    return memory;
}

void test_free(void *memory)
{
    if (memory != NULL) in_use--;
    free(memory);
}

static int test_reading(void)
{
    cleed_curve curve;
    int rc = CLEED_ERROR_MEMORY;

    CLEED_TEST_ASSERT(cleed_test_write_text_file("memory.txt", "1 2\n2 3\n3 4\n") == 0);
    for (fail_at = 1; rc != CLEED_OK; fail_at++) {
        count = 0;
        rc = cleed_curve_read(&curve, "memory.txt");
        CLEED_TEST_ASSERT(rc == ((count < fail_at) ? CLEED_OK : CLEED_ERROR_MEMORY));
        CLEED_TEST_ASSERT(in_use == ((rc == CLEED_OK) ? 2 : 0));
    }
    CLEED_TEST_ASSERT(fail_at > 4 && curve.n == 3);
    cleed_curve_free(&curve);
    CLEED_TEST_ASSERT(in_use == 0);
    remove("memory.txt");
    return 0;
}

static int test_comparison(int type)
{
    double energy[40], intensity[3][40];
    cleed_curve curves[3];
    cleed_curve_pair pairs[3] = {{&curves[0], &curves[1], 1.}, {&curves[0], &curves[2], 1.}, {&curves[1], &curves[0], 2.}};
    cleed_rfactor_options options;
    cleed_rfactor_result good, result;
    int rc = CLEED_ERROR_MEMORY;

    for (int i = 0; i < 40; i++) {
        energy[i] = 50. + 2. * i;
        intensity[0][i] = 2. + sin(0.2 * i);
        intensity[1][i] = 2. + sin(0.22 * i + 0.3);
        intensity[2][i] = 0.;                   /* a beam which does not exist */
    }
    for (int i = 0; i < 3; i++) {
        curves[i].n = 40;
        curves[i].energy = energy;
        curves[i].intensity = intensity[i];
    }
    cleed_rfactor_defaults(&options);
    options.type = type;
    options.shift_step = 5.;
    fail_at = 0;
    CLEED_TEST_ASSERT(cleed_rfactor(pairs, 3, &options, &good) == CLEED_OK && good.curves == 2);

    for (fail_at = 1; rc != CLEED_OK; fail_at++) {
        memset(&result, 0, sizeof(result));
        count = 0;
        rc = cleed_rfactor(pairs, 3, &options, &result);
        CLEED_TEST_ASSERT(rc == ((count < fail_at) ? CLEED_OK : CLEED_ERROR_MEMORY));
        CLEED_TEST_ASSERT(in_use == 0);
        CLEED_TEST_ASSERT(rc == CLEED_OK || (result.value == 0. && result.curves == 0));
    }
    printf("R factor %d: %ld allocations\n", type, fail_at - 2);
    CLEED_TEST_ASSERT(fail_at > 10 && result.value == good.value && result.curves == 2);
    return 0;
}

int main(void)
{
    if (test_reading() != 0) return 1;
    for (int type = CLEED_RP; type <= CLEED_RS; type++) {
        if (test_comparison(type) != 0) return 1;
    }
    return 0;
}
