/** @file soscaps.c
 *  @brief HMI SOS digital driver: what a loaded driver can do.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xb6b8e-0xb6c5d: HMI's SOSCAPS.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGICaps_Start(VOID)
{
}

/** @brief Copies a loaded driver's capabilities.  @return an _ERR_ code */
WORD sosDIGIGetDeviceCaps(WORD hDriver, LPSOSDEVICECAPS lpCaps)
{
    LPSTR lpDriver;
    LPSTR lpDriverCS;

    if (_lpSOSDriver[hDriver] == _NULL)
        return _ERR_DRIVER_NOT_LOADED;
    lpDriver = _lpSOSDriver[hDriver];
    lpDriverCS = _lpSOSDriverCS[hDriver];
    if (lpCaps != _NULL)
        sosDRVGetCapsPtr(lpDriverCS, lpDriver, lpCaps);
    else
        return _ERR_INVALID_POINTER;
    return _ERR_NO_ERROR;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGICaps_End(VOID)
{
}
