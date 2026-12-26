#ifndef TREK_DOS_AUDIO_H
#define TREK_DOS_AUDIO_H

#if defined(PLATFORM_DOS)
/** @file dos_audio.h
 *  @brief HMI's Sound Operating System 3.x for the game's C++ sources: HMI's own headers (hmi/), with C linkage.
 *  The library itself is platform/dos/hmisos_*.asm. */
#ifdef __cplusplus
extern "C" {
#endif
#include "hmi/sos.h"
#ifdef __cplusplus
}
#endif
#pragma pack()                          /* sos.h leaves its own packing (4) switched on */

/** The game keeps "no data follows this buffer" in a spare field of the sample record. */
#define sampleIsLast dwSampleTemp2

typedef char CheckSosSampleSize[sizeof(_SOS_START_SAMPLE) == 0x74 ? 1 : -1];
#else
#if defined(PLATFORM_WIN)
#include <dos.h>                       /* first: it undefines __far */
#define __far                          /* one flat address space */
#endif
#include "platform/shared/sos_driver.h"
#include "platform/shared/layer.h"
#define sampleIsLast dwSampleTemp2
#endif

/** Around sosDIGIStartSample where the voice's callback looks for the handle that it returns.  A mixer with its own thread could finish the
 *  first block before the caller has stored the handle; MS-DOS cannot be that late. */
#if defined(PLATFORM_DOS)
#define VOICE_START_BEGIN
#define VOICE_START_END
#else
#define VOICE_START_BEGIN audio_lock();
#define VOICE_START_END audio_unlock();
#endif

#endif
