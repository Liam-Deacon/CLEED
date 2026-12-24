#include <stdio.h>
#include <string.h>
#include "mkiv_funcs.h"

/* Name of the LEED image with the number n: the ending of the name of the reference
   image is replaced by the number. Zeros are added in front, until the number has as
   many digits as the ending had characters. */
char *filename(char *name, size_t size, const char *ref_name, int n)
{
    const char *ending = strrchr(ref_name, '.') + 1;

    if (snprintf(name, size, "%.*s%0*d", (int)(ending - ref_name), ref_name,
                 (int)strlen(ending), n) >= (int)size)
        mkiv_error("name of the image %d is too long", n);
    return name;
}
