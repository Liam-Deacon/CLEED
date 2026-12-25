#include <stdio.h>
#include "copy_file.h"

/* Returns 0, or -1 if a file cannot be opened, read or written, for example because the disk is full */
int copy_file(char *old_filename, char *new_filename)
{
    FILE *ptr_old, *ptr_new;
    int a, failed;

    ptr_old = fopen(old_filename, "rb");
    if(ptr_old == NULL) return -1;

    ptr_new = fopen(new_filename, "wb");
    if(ptr_new == NULL)
    {
        fclose(ptr_old);
        return -1;
    }

    while((a = fgetc(ptr_old)) != EOF) fputc(a, ptr_new);

    failed = ferror(ptr_old) || ferror(ptr_new);
    fclose(ptr_old);
    if(fclose(ptr_new) != 0) failed = 1;      /* the last part is written here */
    return failed ? -1 : 0;
}
