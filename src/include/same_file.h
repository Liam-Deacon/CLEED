/*********************************************************************
  Compare the names of two files, for programs which must not write over their input.
*********************************************************************/
#ifndef SAME_FILE_H
#define SAME_FILE_H

#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

/* Are both names the same existing file? Other spellings and links count, too. */
static inline int same_file(const char *a, const char *b)
{
#ifdef _WIN32
  char full_a[_MAX_PATH], full_b[_MAX_PATH];
  return _fullpath(full_a, a, _MAX_PATH) != NULL && _fullpath(full_b, b, _MAX_PATH) != NULL &&
         _stricmp(full_a, full_b) == 0;
#else
  struct stat file_a, file_b;
  return stat(a, &file_a) == 0 && stat(b, &file_b) == 0 && S_ISREG(file_a.st_mode) &&
         file_a.st_dev == file_b.st_dev && file_a.st_ino == file_b.st_ino;
#endif
}

#endif /* SAME_FILE_H */
