/**************************************************************************
   
             File Name: file_functs.c
    
**************************************************************************/

#include <time.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>

#include "cleed_memory.h"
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
    char* buffer = cleed_need(malloc(80));
    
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

void file_written(FILE *file, const char *path)
{
    const int failed = ferror(file);

    if (fclose(file) != 0 || failed) mkiv_error("cannot write '%s'", path);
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

/* true if both names are the same file. Devices, such as /dev/null, can be used twice. */
static int same_file(const char *a, const char *b)
{
    struct stat file_a, file_b;
    int exists = (stat(a, &file_a) == 0);

    if (exists && (file_a.st_mode & S_IFMT) != S_IFREG) return 0;
#ifdef _WIN32
    {
        char full_a[_MAX_PATH], full_b[_MAX_PATH];
        return _stricmp(a, "NUL") != 0 &&
               _fullpath(full_a, a, _MAX_PATH) != NULL && _fullpath(full_b, b, _MAX_PATH) != NULL &&
               _stricmp(full_a, full_b) == 0;
    }
#else
    while (strncmp(a, "./", 2) == 0) a += 2;
    while (strncmp(b, "./", 2) == 0) b += 2;
    if (strcmp(a, b) == 0) return 1;
    return exists && stat(b, &file_b) == 0 &&
           file_a.st_dev == file_b.st_dev && file_a.st_ino == file_b.st_ino;
#endif
}

/* Call this for each file before the program writes anything. The program stops if a file has two
   different purposes and one of them is output: it would destroy the input or another result. */
void use_file(const char *path, const char *purpose, int output)
{
    static struct { char *path; const char *purpose; int output; } *files = NULL;
    static size_t n_files = 0;
    size_t i;

    for (i = 0; i < n_files; i++) {
        if (strcmp(files[i].purpose, purpose) == 0) {
            if (files[i].output == output && strcmp(files[i].path, path) == 0) return;
        }
        else if ((output || files[i].output) && same_file(files[i].path, path))
            mkiv_error("'%s' cannot be the %s and the %s at the same time", path, files[i].purpose, purpose);
    }

    if (n_files % 64 == 0) files = cleed_need(realloc(files, (n_files + 64) * sizeof(*files)));
    files[n_files].path = (char *)cleed_need(malloc(strlen(path) + 1));
    strcpy(files[n_files].path, path);
    files[n_files].purpose = purpose;
    files[n_files++].output = output;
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
    if (size < 0) { fclose(file); return NULL; }        /* a pipe */

    char* content = (char *)cleed_need(calloc((size_t)size + 1, 1));

    if (fread(content, 1, (size_t)size, file) != (size_t)size && ferror(file))
        mkiv_error("cannot read '%s'", filename);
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
    if ((retstr = (char*)malloc(strlen(str) + 1)) == NULL)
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
