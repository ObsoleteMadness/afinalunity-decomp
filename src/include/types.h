/** @file types.h
 *  @brief Fixed-size types used by the decompiled code (Ghidra's names), valid for Watcom 10.0a (no <stdint.h>), the
 *  Mac compiler and SDL targets.  Sizes: the original is a 32-bit flat model, int/long = 32 bits. */
#ifndef STTNG_TYPES_H
#define STTNG_TYPES_H
typedef unsigned char undefined1, byte, uint8_t, undefined;
typedef unsigned short undefined2, ushort, uint16_t;
typedef unsigned long undefined4, ulong, uint32_t;
typedef struct { unsigned char b[3]; } undefined3;
typedef unsigned int uint;
typedef struct { unsigned long lo; long hi; } longlong;      /* Watcom 10.0a has no 64-bit integer */
typedef struct { unsigned long lo, hi; } ulonglong;
typedef signed char sbyte, int8_t;
#include <stddef.h>                       /* size_t */
#if defined(__WATCOMC__)
typedef unsigned char bool;               /* Watcom 10.0a has no bool */
#endif
typedef struct { unsigned char b[5]; } undefined5;
typedef struct { unsigned char b[6]; } undefined6;
typedef struct { unsigned char b[7]; } undefined7;
typedef struct { unsigned long lo, hi; } undefined8;
typedef unsigned long dword;
typedef unsigned short word;
typedef int code(...);                 /* Ghidra's `code`: a function type (`code *` is a code pointer); any arguments, result in eax */
typedef double float10;

#endif /* STTNG_TYPES_H */
