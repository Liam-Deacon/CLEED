/**************************************************************************
   
             File Name: file_functs.c
    
**************************************************************************/

#include <time.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>

#include "cleed_string.h"
#include <ctype.h>
#include <sys/stat.h>

/************************************************************************ 
   LD/02.03.14

  Purpose:
   provide simple cross-platform file functions to replace system calls.

************************************************************************/

/* print an error message, like printf, and stop */
void mkiv_error(const char *format, ...)
{
    va_list arguments;

    fprintf(stderr, "*** error (mkiv): ");
    va_start(arguments, format);
    vfprintf(stderr, format, arguments);
    va_end(arguments);
    fprintf(stderr, "\n");
    exit(1);
}

/* return timestamp in format YYYY-mm-dd_HHMM */
const char *timestamp()
{
    time_t rawtime;
    struct tm *timeinfo;
    char* buffer = malloc(80);
    
    time (&rawtime);
    timeinfo = localtime (&rawtime);
    strftime(buffer,80,"%Y-%m-%d_%H%M",timeinfo);
    
    return buffer;
}

/* test whether file exists */
int file_exists(const char *filename)
{
    struct stat buffer;   
    return (stat (filename, &buffer) == 0);
}

/* copy contents of src file into dst file */
int file_copy(const char *src_path, const char *dst_path)
{
    FILE *p,*q;
    /* char src_path, dst_path; */
    int ch, failed;

    p=fopen(src_path,"rb");
    if(p==NULL){
      fprintf(stderr, "cannot open: %s\n", src_path);
      return (-1);
    }
    
    q=fopen(dst_path,"wb");
    if(q==NULL){
      fprintf(stderr, "cannot open: %s\n", dst_path);
      fclose(p);
      return (-1);
    }
    while((ch=getc(p))!=EOF)
        putc(ch,q);
    
    /* tidy up */
    failed = ferror(p) || ferror(q);
    fclose(p);
    if (fclose(q) != 0) failed = 1;
    
    return failed ? -1 : 0;
} 

/* convenience function for moving files */
int file_move(const char *src_path, const char *dst_path)
{
    int ret;
    ret = file_copy(src_path, dst_path);
    return abs(ret) + abs(remove(src_path));
}

/* Copy an existing file (not a device) to <file>.bak_<date>_<time>, before the file is overwritten.
   A former backup of the same minute is kept, the next one gets a number. */
int file_backup(const char *filepath)
{
    struct stat status;

    if (stat(filepath, &status) == 0 && (status.st_mode & S_IFMT) == S_IFREG) {
        const char *stamp = timestamp();
        size_t size = strlen(filepath) + strlen(stamp) + 32;
        char *backup = (char *)malloc(size);
        int n;

        if (backup == NULL) mkiv_error("no memory for the backup of '%s'", filepath);
        snprintf(backup, size, "%s.bak_%s", filepath, stamp);
        for (n = 2; file_exists(backup); n++)
            snprintf(backup, size, "%s.bak_%s_%d", filepath, stamp, n);
        if (file_copy(filepath, backup) != 0)
            mkiv_error("cannot make a backup of '%s'", filepath);
        free(backup);
        free((char *)stamp);
    }
    
    return 0;
}

/* get the content of the file (like 'cat' command) */
char* file_content(const char* filename)
{
    FILE* file = fopen(filename,"r");
    if(file == NULL)
    {
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long int size = ftell(file);
    rewind(file);

    char* content = calloc(size + 1, 1);

    fread(content,1,size,file);
    fclose(file);

    return content;
}

/***************************************************************************** 
remove_ext: 
   
   removes the "extension" from a file specified
   str is the string to process.
   dot is the extension separator.
   sep is the path separator (0 means to ignore).
   
   Returns an allocated string identical to the original but
   with the extension removed. It must be freed when you're finished with it.
   If you pass in NULL or the new string can't be allocated,
   it returns NULL 
******************************************************************************/
char *remove_ext(char* str, char dot, char sep) {
    char *retstr, *lastdot, *lastsep;

    /* Error checks and allocate string */
    if (str == NULL)
        return NULL;
    if ((retstr = (char*)malloc(cleed_strnlen(str, 4096)+1*sizeof(char))) == NULL)
        return NULL;

    /* Make a copy and find the relevant characters */
    strcpy (retstr, str);
    lastdot = strrchr (retstr, dot);
    lastsep = (sep == 0) ? NULL : strrchr (retstr, sep);

    /* If it has an extension separator */
    if (lastdot != NULL) {
        /* and it's before the extension separator */
        if (lastsep != NULL) {
            if (lastsep < lastdot) {
                /* then remove it */
                *lastdot = '\0';
            }
        } else {
            /* It has extension separator with no path separator */
            *lastdot = '\0';
        }
    }

    /* Return the modified string */
    return retstr;
}
