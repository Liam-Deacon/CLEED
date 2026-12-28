#ifndef CLEED_MEMORY_H
#define CLEED_MEMORY_H

#include <stdio.h>
#include <stdlib.h>

/**
 * @brief End the program if an allocation failed.
 *
 * Example: p = (double *)cleed_need(malloc(n * sizeof(double)));
 * The programs for LEED use leed_need() instead, which keeps the results of lower energies.
 */
static inline void *cleed_need(void *memory)
{
  if (memory == NULL)
  {
    fputs("*** error: not enough memory\n", stderr);
    exit(1);
  }
  return memory;
}

#endif /* CLEED_MEMORY_H */
