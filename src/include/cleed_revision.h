/**
 * @file cleed_revision.h
 * @brief Revision of the source code (git commit and its date) for the files which the programs write.
 *
 * The build writes the value into cleed_revision_value.h, see
 * CMakeModules/CleedRevision.cmake. Other builds have no value.
 */
#ifndef CLEED_REVISION_H
#define CLEED_REVISION_H

#ifdef CLEED_HAVE_REVISION
#include "cleed_revision_value.h"
#endif

#ifndef CLEED_REVISION
/** Commit and date, for example "0123456789ab 2026-12-27". */
#define CLEED_REVISION "unknown"
#endif

#endif /* CLEED_REVISION_H */
