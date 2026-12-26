/** @file version.cpp
 *  @brief The version of the program (version.h).  The build gives TREK_VERSION to this file only; for Watcom, whose command line takes no
 *  quotes, in a file trek_version.h (tools/version.py). */
#include "version.h"

#if defined(TREK_VERSION_FILE)
#include "trek_version.h"
#endif
#if !defined(TREK_VERSION)
#define TREK_VERSION "dev"
#endif
extern const char trek_version[] = TREK_VERSION;
