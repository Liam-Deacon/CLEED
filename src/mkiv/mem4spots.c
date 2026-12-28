/**************************************************************************<
    >
    >         File Name: mem4spots.c
    >
>**************************************************************************/

#include "mkiv.h"
#include <stdlib.h>

/***************************************************************************
  CS/1.9.93

 Purpose:
  mem4spots allocates the struct spot -array for 1000 spots.

 Output:
  spot_max  number of array members which can be used
  return value: pointer to the spot structure array

***************************************************************************/
struct spot *mem4spots(int *spot_max)
{
   struct spot *spot;

   *spot_max = 1000;
   /* calcspotpos writes one more before it notices that there are too many */
   spot = (struct spot *) malloc((size_t)(*spot_max + 1) * sizeof(struct spot));
   if (spot == NULL)
      ERR_EXIT(mem4spots : Not enough memory for spot structure array);
   return(spot);
}
/**************************************************************************/
