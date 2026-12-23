/** @file runtime.h
 *  @brief Compiler-runtime and Ghidra-intrinsic names the decompiled code uses. */
#ifndef STTNG_RUNTIME_H
#define STTNG_RUNTIME_H
#include "types.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#define true  1
#define false 0
#define ROUND(x) ((int)((x) + 0.5))   /* Ghidra's name for the x87 round-to-nearest (frndint) */
extern "C" void mono_print(const char *fmt, ...);    /* writes to the mono debug monitor (tools/re/patch_ovl.py debug-menu) */
#define CONCAT11(a, b) ((unsigned short)(((unsigned char)(a) << 8) | (unsigned char)(b)))      /* Ghidra pseudo-ops: concatenation */
#define CONCAT22(a, b) ((unsigned long)(((unsigned long)(unsigned short)(a) << 16) | (unsigned short)(b)))
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern "C" long __CHP(double x);                    /* Watcom: truncate a double to int (fistp with chop rounding) */
extern "C" void *_ncalloc(size_t n, size_t size);

#endif /* STTNG_RUNTIME_H */
