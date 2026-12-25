/** @file types.h
 *  @brief Fixed-size types used by the decompiled code , valid for Watcom 10.0 (no <stdint.h>), the
 *  Mac compiler and SDL targets.  Sizes: the original is a 32-bit flat model, int/long = 32 bits. */
#ifndef STTNG_TYPES_H
#define STTNG_TYPES_H
typedef unsigned char byte, uint8_t;
typedef unsigned short ushort, uint16_t;
typedef unsigned long ulong, uint32_t;
typedef unsigned int uint;
#include "intptr.h"
#include "file_layout.h"
typedef struct { unsigned long lo; long hi; } longlong;      /* Watcom 10.0 has no 64-bit integer */
typedef struct { unsigned long lo, hi; } ulonglong;
typedef signed char sbyte, int8_t;
#include <stddef.h>                       /* size_t */
#if defined(__WATCOMC__)
typedef unsigned char bool;               /* Watcom 10.0 has no bool */
#endif
typedef unsigned long dword;
typedef unsigned short word;
typedef double float10;

#endif /* STTNG_TYPES_H */
