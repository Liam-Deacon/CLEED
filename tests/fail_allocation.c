/* The allocation functions of the programs in run_no_memory.cmake (see fail_malloc.h): the allocation with the
   number in the environment variable CLEED_FAIL_ALLOCATION returns NULL, as if there was not enough memory.
   With the number 0 no allocation fails, and the last line of stderr is their number. */
#include "fail_malloc.h"        /* with FAIL_MALLOC_OWN: the functions here use the real ones */

static long count = 0;

static void write_count(void) { fprintf(stderr, "\nallocations: %ld\n", count); }

static int fails(void)
{
    static long fail_at = -1;

    if (fail_at < 0) {
        const char *value = getenv("CLEED_FAIL_ALLOCATION");
        fail_at = (value != NULL) ? strtol(value, NULL, 10) : 0;
        if (fail_at == 0) atexit(write_count);
    }
    return ++count == fail_at;
}

void *test_malloc(size_t size) { return fails() ? NULL : malloc(size); }
void *test_calloc(size_t n, size_t size) { return fails() ? NULL : calloc(n, size); }
void *test_realloc(void *old, size_t size) { return fails() ? NULL : realloc(old, size); }
void test_free(void *memory) { free(memory); }
