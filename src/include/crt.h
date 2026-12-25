/** @file crt.h
 *  @brief The C runtime.  MS-DOS: Watcom's own headers and libraries.  Elsewhere platform/shared/modern/compat.h, which is read ahead of every file, gives
 *  the names below that must behave as on DOS (DOS paths, 32-bit long, Watcom's random numbers) to platform/shared/modern/crt.cpp. */
#ifndef TREK_CRT_H
#define TREK_CRT_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#if defined(PLATFORM_DOS) || defined(PLATFORM_WIN)
#include <conio.h>
#include <dos.h>
#include <io.h>
#include <process.h>
#endif
#include "types.h"

#endif
