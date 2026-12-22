#ifndef TREK_VESA_VBE_H
#define TREK_VESA_VBE_H

#if defined(PLATFORM_DOS)
/** @file vesa_vbe.h
 *  @brief SciTech's VBE 2.0 structures (VBE_vgaInfo, VBE_modeInfo) and constants. Its debug.h is replaced by the types below. */
#ifdef __cplusplus
#include "types.h"
#endif
#ifndef __DEBUG_H
#define __DEBUG_H
typedef unsigned char uchar;
#ifndef __cplusplus                     /* types.h is C++ only */
typedef unsigned short ushort;
typedef unsigned long ulong;
typedef unsigned char bool;
#endif
#endif
#include "scitech/vesavbe.h"
#endif

#endif
