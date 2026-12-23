/** @file sosplyng.c
 *  @brief HMI SOS digital driver: how many samples are playing.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xc5314-0xc5392: HMI's SOSPLYNG.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGIPlyng_Start(VOID)
{
}

/** @brief Counts the active voices of a driver. */
WORD sosDIGISamplesPlaying(WORD hDriver)
{
    WORD wIndex;
    WORD wPlaying;

    wPlaying = 0;
    for (wIndex = 0; wIndex < _MAX_VOICES; wIndex++) {
        if (_lpSOSSampleList[hDriver][wIndex]->sampleFlags & _ACTIVE)
            wPlaying++;
    }
    return wPlaying;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGIPlyng_End(VOID)
{
}
