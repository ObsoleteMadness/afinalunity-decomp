/** @file sosrate.c
 *  @brief HMI SOS digital driver: changing the output rate.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xc5393-0xc5410: HMI's SOSRATE.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGIRate_Start(VOID)
{
}

/** @brief Records a new output rate for a loaded driver.  @note This version of the library does not pass it to the driver. */
WORD sosDIGISetOutputRate(WORD hDriver, WORD wRate)
{
    LPSTR lpDriver;

    if (!_wSOSDriverLoaded[hDriver])
        return _ERR_DRIVER_NOT_LOADED;
    _wSOSOutputRate[hDriver] = wRate;
    lpDriver = _lpSOSDriver[hDriver];
    return _ERR_NO_ERROR;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGIRate_End(VOID)
{
}
