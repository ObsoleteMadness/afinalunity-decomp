/** @file soserr.c
 *  @brief HMI SOS digital driver: error messages.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xc4457-0xc449d: HMI's SOSERR.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGIErr_Start(VOID)
{
}

/** @brief Returns the message for an _ERR_ code. */
PSTR sosGetErrorString(WORD wError)
{
    return _pSOSErrorStrings[wError];
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGIErr_End(VOID)
{
}
