#ifndef _mkiv_h_
#define _mkiv_h_

#include <stdio.h>
#include <math.h>
#include <tiffio.h>
#include "mkiv_def.h"
#include "mkiv_funcs.h"

#include <time.h>

/* POSIX-only headers */
#if !defined(_WIN32) && !defined(WIN32)
#include <sys/file.h>
#include <sys/time.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>

#include <setjmp.h>
#include <signal.h>
#include "strings.h"
#include <ctype.h>

void mkiv_usage(FILE *output);

void mkiv_info();

#endif
