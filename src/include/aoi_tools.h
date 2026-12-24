/**
 * @file aoi_tools.h
 * @brief Helper functions of caoi_leed and caoi_rfac, which start a program once for each angle of incidence.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef AOI_TOOLS_H
#define AOI_TOOLS_H

#include <stdio.h>

#define AOI_SIZE 4096   /* names, lines and commands */

/** @brief Print "*** error (program): message" and stop with exit status 1. */
void aoi_fail(const char *format, ...);

/** @brief The name for the messages. */
extern const char *aoi_program;

/** @brief The value of the option argv[*i], or an error if there is none. */
const char *aoi_value(int argc, char *argv[], int *i);

/** @brief Write "<file without its ending><text>" to name (AOI_SIZE characters). */
void aoi_name(char *name, const char *file, const char *text);

/** @brief The same with the number of the angle (from 1): "<file without its ending>ia_<number><ending>". */
void aoi_name_of_angle(char *name, const char *file, int number, const char *ending);

/** @brief Open a file or stop. */
FILE *aoi_open(const char *name, const char *mode);

/** @brief Close a file which was written, or stop if the disk is full. */
void aoi_close(FILE *file, const char *name);

/** @brief The text behind the key at the beginning of the line (blanks are allowed before it), or NULL. */
const char *aoi_key(const char *line, const char *key);

/** @brief The number of angles (sa:) of a bulk file. */
int aoi_number_of_angles(const char *name);

/** @brief The program for one angle, which is named by an environment variable, or stop if it is not set. */
const char *aoi_single(const char *variable);

/** @brief Start a program with these arguments, or stop if it fails. */
void aoi_run(const char *program, const char *arguments);

#endif
