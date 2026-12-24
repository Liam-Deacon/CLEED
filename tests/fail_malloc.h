/* Included before the sources of test_cleed_core_memory: the allocation number fail_after fails */
#ifndef FAIL_MALLOC_H
#define FAIL_MALLOC_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void *test_malloc(size_t size);
void *test_calloc(size_t n, size_t size);
void *test_realloc(void *old, size_t size);
void test_free(void *memory);
#ifndef FAIL_MALLOC_OWN
#define malloc(size) test_malloc(size)
#define calloc(n, size) test_calloc(n, size)
#define realloc(old, size) test_realloc(old, size)
#define free(memory) test_free(memory)
#endif
#endif
