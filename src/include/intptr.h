/** @file intptr.h
 *  @brief Integers that can hold a pointer.  With Watcom they are the 32-bit int; int stays 32 bits where pointers have 64. */
#ifndef TREK_INTPTR_H
#define TREK_INTPTR_H

#if defined(__WATCOMC__)
typedef int intptr;
typedef unsigned uintptr;
#else
#include <stdint.h>
typedef intptr_t intptr;
typedef uintptr_t uintptr;
#endif

/** Whether a structure has the size of the original's; true where pointers are not the PC's 4 bytes, because it is larger there. */
#define DOS_SIZE(type, bytes) (sizeof(type) == (bytes) || sizeof(void *) != 4)

#endif
