/** @file sos_lib.h
 *  @brief What the reconstructed HMI SOS sources (platform/dos/sos*.c) need beyond HMI's own headers (include/hmi).
 *  The game links a slightly newer SOS than the headers: loading a driver or a timer takes no file names any more, and the driver
 *  helpers of sosdrv.asm have gained some entry points.  MS-DOS target only. */
#ifndef TREK_SOS_LIB_H
#define TREK_SOS_LIB_H

#include <dos.h>
#include <i86.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#define sosDIGILoadDriver sosDIGILoadDriver_hmi     /* HMI's header declares the older versions */
#define sosDIGILoadTimer  sosDIGILoadTimer_hmi
#define sosAllocateFarMem sosAllocateFarMem_hmi
#include "hmi/sos.h"
#undef sosAllocateFarMem
#undef sosDIGILoadDriver
#undef sosDIGILoadTimer

WORD sosDIGILoadDriver(WORD wDriverID, WORD hDriver, LPSTR far *lplpDriverCS, LPSTR far *lplpDriver, WORD *lpLinear);
WORD sosDIGILoadTimer(WORD wTimerID, WORD hDriver, LPSTR far *lplpTimerCS, LPSTR far *lplpTimer, WORD *lpLinear);

LPSTR cdecl sosAllocateFarMem(WORD wSize, WORD *lpLinear);
VOID cdecl sosTIMERDRVRestoreStack(VOID);

WORD cdecl sosLockLinearRegion(LPSTR lpRegion, WORD wLength);
WORD cdecl sosUnLockLinearRegion(LPSTR lpRegion, WORD wLength);

/** The driver files on the CD, and how the library opens and seeks in them. */
#define _SOS_DRIVER_FILE "hmidrv.386"
#define _SOS_DETECT_FILE "hmidet.386"
#define _SOS_OPEN_FLAGS  0x200      /* O_RDONLY | O_BINARY */
#define _SOS_OPEN_FAILED -1
#define _SEEK_START      0
#define _SEEK_CURRENT    1

/** Interrupts off and on, in line. */
VOID sosDisableInterrupts(VOID);
#pragma aux sosDisableInterrupts = "cli";
VOID sosEnableInterrupts(VOID);
#pragma aux sosEnableInterrupts = "sti";

/** _SOS_CAPABILITIES::wFlags: the driver needs the call functions of its timer. [asm 0xb62d3] */
#define _CAPS_CALL_FUNCTIONS 0x0200

#endif
