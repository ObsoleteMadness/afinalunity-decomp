/** @file sosload.c
 *  @brief HMI SOS digital driver: loading and unloading the device and timer drivers of HMIDRV.386.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xc4d72-0xc5313: HMI's SOSLOAD.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

#define _LAST_DRIVER_ID     0xe200
#define _TIMER_BUFFER_BYTES 0x4000      /* room for the mixing buffer after the timer's code */

/** Marks the start of the code that is locked in memory. */
VOID sosDIGILoad_Start(VOID)
{
}

/** @brief Loads a device driver.
 *  @param wDriverID which one to load; hDriver the slot; the other arguments receive its code and data pointers and its linear address
 *  @return an _ERR_ code */
WORD sosDIGILoadDriver(WORD wDriverID, WORD hDriver, LPSTR far *lplpDriverCS, LPSTR far *lplpDriver, WORD *lpLinear)
{
    WORD  hFile;
    WORD  wSize;
    WORD  wFileHeaderSize = sizeof(_FILEHEADER);
    WORD  wDriverHeaderSize = sizeof(_DRIVERHEADER);
    BOOL  wLoaded = _FALSE;
    WORD  wIndex = 0;
    WORD  wUnused;
    WORD  wBytes;
    LPSTR lpBuffer;
    LPSTR lpBufferCS;

    if (hDriver > _SOS_MAX_DRIVERS)
        return _ERR_INVALID_HANDLE;
    if (_wSOSDriverLoaded[hDriver])
        return _ERR_DRIVER_LOADED;
    if (wDriverID < _SOUND_BLASTER_8_MONO || wDriverID > _LAST_DRIVER_ID)
        return _ERR_INVALID_DRIVER_ID;
    crt_strcpy((PSTR)_pSOSTempDriverPath, (PSTR)_pSOSDriverPath);
    crt_strcat((PSTR)_pSOSTempDriverPath, _SOS_DRIVER_FILE);
    hFile = crt_open((PSTR)_pSOSTempDriverPath, _SOS_OPEN_FLAGS);
    if (hFile == _SOS_OPEN_FAILED)
        return _ERR_DRV_FILE_FAIL;
    crt_read(hFile, &sLOADFileHeader, wFileHeaderSize);
    while (wIndex <= sLOADFileHeader.wDrivers && !wLoaded) {
        crt_read(hFile, &sLOADDriverHeader, wDriverHeaderSize);
        wSize = sLOADDriverHeader.wSize;
        if (sLOADDriverHeader.wDeviceID == wDriverID && (sLOADDriverHeader.wExtenderType & _SOS_RATIONAL)) {
            wLoaded = _TRUE;
            lpBuffer = sosAllocateFarMem(wSize, lpLinear);
            lpBufferCS = sosCreateAliasCS(lpBuffer);
            sosLockLinearRegion(lpBuffer, wSize);
            crt_dos_read(hFile, lpBuffer, wSize, &wBytes);
            *lplpDriverCS = lpBufferCS;
            *lplpDriver = lpBuffer;
        }
        else
            crt_lseek(hFile, wSize, _SEEK_CURRENT);
        wIndex++;
    }
    crt_close(hFile);
    _wSOSDriverMemHandle[hDriver] = wSize;
    _wSOSDriverType[hDriver] = sLOADDriverHeader.wDeviceID;
    _wSOSDriverLoaded[hDriver] = _TRUE;
    return _ERR_NO_ERROR;
}

/** @brief Frees a device driver. */
WORD sosDIGIUnLoadDriver(WORD hDriver)
{
    LPSTR lpDriver;

    if (hDriver > _SOS_MAX_DRIVERS)
        return _ERR_INVALID_HANDLE;
    if (!_wSOSDriverLoaded[hDriver])
        return _ERR_INVALID_HANDLE;
    _wSOSDriverLoaded[hDriver] = _FALSE;
    sosUnLockLinearRegion(_lpSOSDriver[hDriver], _wSOSDriverMemHandle[hDriver]);
    sosFreeSelector(_lpSOSDriver[hDriver], _wSOSDriverLinear[hDriver]);
    sosFreeSelector(_lpSOSDriverCS[hDriver], _wSOSDriverLinear[hDriver]);
    return _ERR_NO_ERROR;
}

/** @brief Loads the timer driver that fills a device's buffer.
 *  @param wTimerID which one to load; hDriver the slot; the other arguments receive its code and data pointers and its linear address
 *  @return an _ERR_ code */
WORD sosDIGILoadTimer(WORD wTimerID, WORD hDriver, LPSTR far *lplpTimerCS, LPSTR far *lplpTimer, WORD *lpLinear)
{
    WORD  hFile;
    WORD  wSize;
    WORD  wFileHeaderSize = sizeof(_FILEHEADER);
    WORD  wDriverHeaderSize = sizeof(_DRIVERHEADER);
    BOOL  wLoaded = _FALSE;
    WORD  wIndex = 0;
    WORD  wUnused;
    WORD  wBytes;
    LPSTR lpBuffer;
    LPSTR lpBufferCS;

    if (wTimerID < _TIMER_8_MONO || wTimerID > _TIMER_8_GENERAL_PORT_REC)
        return _ERR_INVALID_DRIVER_ID;
    crt_strcpy((PSTR)_pSOSTempDriverPath, (PSTR)_pSOSDriverPath);
    crt_strcat((PSTR)_pSOSTempDriverPath, _SOS_DRIVER_FILE);
    hFile = crt_open((PSTR)_pSOSTempDriverPath, _SOS_OPEN_FLAGS);
    if (hFile == _SOS_OPEN_FAILED)
        return _ERR_DRV_FILE_FAIL;
    crt_read(hFile, &sLOADFileHeader, wFileHeaderSize);
    while (wIndex <= sLOADFileHeader.wDrivers && !wLoaded) {
        crt_read(hFile, &sLOADDriverHeader, wDriverHeaderSize);
        wSize = sLOADDriverHeader.wSize;
        if (sLOADDriverHeader.wDeviceID == wTimerID && (sLOADDriverHeader.wExtenderType & _SOS_TIMER_FAR)) {
            wLoaded = _TRUE;
            wSize += _TIMER_BUFFER_BYTES;
            lpBuffer = sosAllocateFarMem(wSize, lpLinear);
            lpBufferCS = sosCreateAliasCS(lpBuffer);
            sosLockLinearRegion(lpBuffer, wSize);
            crt_dos_read(hFile, lpBuffer, wSize, &wBytes);
            *lplpTimerCS = lpBufferCS;
            *lplpTimer = lpBuffer;
        }
        else
            crt_lseek(hFile, wSize, _SEEK_CURRENT);
        wIndex++;
    }
    crt_close(hFile);
    _wSOSTimerMemHandle[hDriver] = wSize;
    return _ERR_NO_ERROR;
}

/** @brief Frees a timer driver. */
WORD sosDIGIUnLoadTimer(WORD hDriver)
{
    sosUnLockLinearRegion(_lpSOSTimer[hDriver], _wSOSTimerMemHandle[hDriver]);
    sosFreeSelector(_lpSOSTimer[hDriver], _wSOSTimerLinear[hDriver]);
    sosFreeSelector(_lpSOSTimerCS[hDriver], _wSOSTimerLinear[hDriver]);
    return _ERR_NO_ERROR;
}

/** @brief Does nothing in this version of the library. */
WORD sosDIGISetActiveTimer(WORD hDriver)
{
    return _ERR_NO_ERROR;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGILoad_End(VOID)
{
}
