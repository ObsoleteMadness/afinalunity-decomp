/** @file sosdone.c
 *  @brief HMI SOS digital driver: whether a sample has ended.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xb6c5e-0xb6d4f: HMI's SOSDONE.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGIDone_Start(VOID)
{
}

/** @brief Returns whether a sample has ended. */
BOOL sosDIGISampleDone(WORD hDriver, WORD hSample)
{
    if (hSample < _MAX_VOICES) {
        if (!(_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE))
            return _TRUE;
        else
            return _FALSE;
    }
    return _ERR_INVALID_HANDLE;
}

/** @brief Returns whether the driver still copies a sample into its buffer: not once the end was reached, though it is still heard. */
BOOL sosDIGISampleFilling(WORD hDriver, WORD hSample)
{
    if (hSample < _MAX_VOICES) {
        if ((short)(_lpSOSSampleList[hDriver][hSample]->sampleFlags & _PENDING_RELEASE))
            return _FALSE;
        if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
            return _TRUE;
        else
            return _FALSE;
    }
    return _ERR_INVALID_HANDLE;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGIDone_End(VOID)
{
}
