/**************************************************************************
     
              File Name: sortspots.c
     
 **************************************************************************/

/***************************************************************************/
#include "mkiv.h"
#include <stdlib.h>
/***************************************************************************/

/* Order of two spots for qsort: increasing kp_len. Spots with the same length are
   ordered by their indices, so that the result is the same with every C library. */
static int compare_spots(const void *p, const void *q)
{
    const struct spot *a = (const struct spot *)p;
    const struct spot *b = (const struct spot *)q;

    if (a->kp_len < b->kp_len) return -1;
    if (a->kp_len > b->kp_len) return 1;
    if (a->lind1 < b->lind1) return -1;
    if (a->lind1 > b->lind1) return 1;
    return (a->lind2 > b->lind2) - (a->lind2 < b->lind2);
}

/* sort the list of spots in increasing order of kp_len */
void sort_spots(struct spot spot[], int nspot)
{
    qsort(spot, (size_t)nspot, sizeof(struct spot), compare_spots);
}
/***************************************************************************/
