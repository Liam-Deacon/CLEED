/*********************************************************************
 *                       PATT_TEXT.C
 *
 *  Copyright 2013-2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *********************************************************************/

/*! \file
 *  Characters in the texts of a figure: names like ${SQRT} and UTF-8.
 */

#include "patt_func.h"
#include <stdlib.h>
#include <string.h>

/* names for ${NAME} and the character in UTF-8 */
static const char *const names[][2] = {
  { "SQRT", "\342\210\232" },
  { "DEGREES", "\302\260" },
  { "MUL", "\303\227" },
  { "PLUSMINUS", "\302\261" },
  { "PROPORTIONAL", "\342\210\235" },
  { "NOTEQ", "\342\211\240" },
  { "!=", "\342\211\240" },
  { "APPROXEQ", "\342\211\210" },
  { "~=", "\342\211\210" },
  { "ALPHA", "\316\261" },
  { "BETA", "\316\262" },
  { "GAMMA", "\316\263" },
  { "ALT-GAMMA", "\316\223" },      /* capital letter */
  { "DELTA", "\316\224" },          /* capital letter */
  { "ALT-DELTA", "\316\264" },
  { "THETA", "\316\270" },
  { "ALT-THETA", "\317\221" },      /* other form of the small letter */
  { "PHI", "\317\206" },
  { "ALT-PHI", "\317\225" },        /* other form of the small letter */
  { "LAMBDA", "\316\273" },
  { "KAPPA", "\316\272" },
  { "OMEGA", "\316\251" },          /* capital letter */
  { "ALT-OMEGA", "\317\211" },
  { "MU", "\316\274" },
  { "NU", "\316\275" },
  { "PI", "\317\200" },
  { "PSI", "\316\250" },            /* capital letter */
  { "ALT-PSI", "\317\210" }
};

#define N_NAMES (sizeof(names) / sizeof(names[0]))

char *patt_substitute(const char *text)
{
  /* no name is shorter than its character */
  char *result = (char *) malloc(strlen(text) + 1);
  char *out = result;

  if (result == NULL) return(NULL);
  while (*text != '\0')
  {
    const char *end = (strncmp(text, "${", 2) == 0) ? strchr(text, '}') : NULL;

    if (end != NULL)
    {
      const size_t length = (size_t)(end - text) - 2;
      size_t i;

      for (i = 0; i < N_NAMES; i++)
        if (strlen(names[i][0]) == length && strncmp(text + 2, names[i][0], length) == 0) break;
      if (i < N_NAMES)
      {
        strcpy(out, names[i][1]);
        out += strlen(out);
        text = end + 1;
        continue;
      }
      if (length > 0 && (unsigned char)text[2] >= 0x80)       /* ${character} */
      {
        memcpy(out, text + 2, length);
        out += length;
        text = end + 1;
        continue;
      }
    }
    *out++ = *text++;
  }
  *out = '\0';
  return(result);
}

unsigned long patt_next_character(const char **text)
{
  const unsigned char *byte = (const unsigned char *) *text;
  unsigned long c = byte[0];
  int n = 0, i;

  if (c == 0) return(0);
  if (c >= 0xC2 && c < 0xE0) { n = 1; c &= 0x1F; }
  else if (c >= 0xE0 && c < 0xF0) { n = 2; c &= 0x0F; }
  else if (c >= 0xF0 && c < 0xF5) { n = 3; c &= 0x07; }

  for (i = 1; i <= n; i++)
  {
    if ((byte[i] & 0xC0) != 0x80)       /* no UTF-8 */
    {
      n = 0;
      c = byte[0];
      break;
    }
    c = (c << 6) | (byte[i] & 0x3F);
  }
  /* no UTF-8 either: longer than necessary, surrogates, beyond the last character. U+FFFE and U+FFFF are no
     characters, XML does not allow them. */
  if ((n == 2 && c < 0x800) || (n == 3 && c < 0x10000) || (c >= 0xD800 && c < 0xE000) || c > 0x10FFFF ||
      c == 0xFFFE || c == 0xFFFF)
  {
    n = 0;
    c = byte[0];
  }
  *text += n + 1;
  return( (c < 0x20 || (c >= 0x7F && c < 0xA0)) ? ' ' : c );
}
