/** @file sosdetec.c
 *  @brief HMI SOS digital driver: finding the sound card with the detection drivers of HMIDET.386.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xc5b9a-0xc686f: HMI's SOSDETEC.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

#define _LAST_DRIVER_ID       0xe200
#define _NO_DRIVER_ID         ((WORD)-1)
#define _DETECT_BUFFER_BYTES  0x1000    /* the largest detection driver */
#define _DETECT_LIST_END      ((short)-1)       /* ends the lists of _SOS_CAPABILITIES */

/** Marks the start of the code that is locked in memory. */
VOID sosDIGIDetec_Start(VOID)
{
}

/** @brief Opens HMIDET.386 and allocates the buffer its drivers run in.
 *  @param lpDriverPath its folder, or NULL for the current one */
WORD sosDIGIDetectInit(LPSTR lpDriverPath)
{
    WORD wFileSize;
    WORD wFileHeaderSize;

    if (_wDETInitialized)
        return _ERR_DETECT_INITIALIZED;
    wFileHeaderSize = sizeof(_FILEHEADER);
    if (lpDriverPath != _NULL) {
        crt_strcpy((PSTR)_pSOSTempDriverPath, (PSTR)lpDriverPath);
        crt_strcat((PSTR)_pSOSTempDriverPath, _SOS_DETECT_FILE);
    }
    else
        crt_strcpy((PSTR)_pSOSTempDriverPath, _SOS_DETECT_FILE);
    _hDETFile = crt_open((PSTR)_pSOSTempDriverPath, _SOS_OPEN_FLAGS);
    if (_hDETFile == _SOS_OPEN_FAILED)
        return _ERR_DRV_FILE_FAIL;
    crt_read(_hDETFile, &_sDETFileHeader, wFileHeaderSize);
    wFileSize = _sDETFileHeader.lFileSize;
    _lpDETDriverBufferCS = sosAllocateFarMem(_DETECT_BUFFER_BYTES, &_wDETMemHandle);
    _lpDETDriverBuffer = sosCreateAliasCS(_lpDETDriverBufferCS);
    crt_lseek(_hDETFile, 0, _SEEK_START);
    _wDETLinear = 0;
    _wDETInitialized = _TRUE;
    return _ERR_NO_ERROR;
}

/** @brief Closes the file and frees the buffer. */
WORD sosDIGIDetectUnInit(VOID)
{
    _wDETInitialized = _FALSE;
    crt_close(_hDETFile);
    sosFreeSelector(_lpDETDriverBufferCS, _wDETMemHandle);
    sosFreeSelector(_lpDETDriverBuffer, _wDETMemHandle);
    return _ERR_NO_ERROR;
}

/** @brief Looks for one kind of device.
 *  @return an _ERR_ code */
WORD sosDIGIDetectFindHardware(WORD wDriverID, _SOS_CAPABILITIES far *lpCaps, WORD far *lpPort)
{
    WORD  wSize;
    WORD  wIndex = 0;
    BOOL  wLoaded;
    WORD  wPort;
    WORD  wDriverHeaderSize = sizeof(_DRIVERHEADER);
    WORD  dwOffset;
    WORD  wBytes;
    WORD  wString = 0;
    PSTR  pString = _NULL;

    if (lpCaps == _NULL)
        return _ERR_INVALID_POINTER;
    if (wDriverID < _SOUND_BLASTER_8_MONO || wDriverID > _LAST_DRIVER_ID)
        return _ERR_INVALID_DRIVER_ID;
    wLoaded = _FALSE;
    wPort = 0;
    crt_lseek(_hDETFile, 0, _SEEK_START);
    crt_read(_hDETFile, &_sDETFileHeader, sizeof(_FILEHEADER));
    while (wIndex <= _sDETFileHeader.wDrivers && !wLoaded) {
        dwOffset = crt_lseek(_hDETFile, 0, _SEEK_CURRENT);
        crt_read(_hDETFile, &_sDETDriverHeader, wDriverHeaderSize);
        wSize = _sDETDriverHeader.wSize;
        if (_sDETDriverHeader.wDeviceID == wDriverID && (_sDETDriverHeader.wExtenderType & _SOS_RATIONAL)) {
            wLoaded = _TRUE;
            crt_dos_read(_hDETFile, _lpDETDriverBufferCS, wSize, &wBytes);
        }
        else
            crt_lseek(_hDETFile, wSize, _SEEK_CURRENT);
        wIndex++;
    }
    if (wLoaded == _TRUE) {
        sosDetDRVGetCapsInfo(_lpDETDriverBuffer, _lpDETDriverBufferCS, &_sDETCaps);
        if (_sDETCaps.wFlags & _SOS_DCAPS_ENV_NEEDED) {
            sosDetDRVEnvStringInit(_lpDETDriverBuffer, _lpDETDriverBufferCS);
            wString = 0;
            while (sosDetDRVGetEnvString(wString) != _NULL) {
                pString = crt_getenv(sosDetDRVGetEnvString(wString));
                sosDetDRVSetEnvString(wString, pString);
                wString++;
            }
        }
        wPort = sosDetDRVExist(_lpDETDriverBuffer, _lpDETDriverBufferCS);
        if (wPort) {
            sosDetDRVGetCapsInfo(_lpDETDriverBuffer, _lpDETDriverBufferCS, lpCaps);
            _lpDETDeviceCaps = lpCaps;
            *lpPort = wPort;
            _dwDETDriverIndex = dwOffset;
            return _ERR_NO_ERROR;
        }
        return _ERR_DETECTION_FAILURE;
    }
    return _ERR_NO_DRIVER_FOUND;
}

/** @brief Reads what a kind of device can do, without looking for it.
 *  @return an _ERR_ code */
WORD sosDIGIDetectGetCaps(WORD wDriverID, _SOS_CAPABILITIES far *lpCaps)
{
    WORD  wSize;
    WORD  wIndex = 0;
    BOOL  wLoaded;
    WORD  wPort;
    WORD  wDriverHeaderSize = sizeof(_DRIVERHEADER);
    WORD  dwOffset;
    WORD  wBytes;

    if (lpCaps == _NULL)
        return _ERR_INVALID_POINTER;
    if (wDriverID < _SOUND_BLASTER_8_MONO || wDriverID > _LAST_DRIVER_ID)
        return _ERR_INVALID_DRIVER_ID;
    wLoaded = _FALSE;
    wPort = 0;
    crt_lseek(_hDETFile, 0, _SEEK_START);
    crt_read(_hDETFile, &_sDETFileHeader, sizeof(_FILEHEADER));
    while (wIndex <= _sDETFileHeader.wDrivers && !wLoaded) {
        dwOffset = crt_lseek(_hDETFile, 0, _SEEK_CURRENT);
        crt_read(_hDETFile, &_sDETDriverHeader, wDriverHeaderSize);
        wSize = _sDETDriverHeader.wSize;
        if (_sDETDriverHeader.wDeviceID == wDriverID && (_sDETDriverHeader.wExtenderType & _SOS_RATIONAL)) {
            wLoaded = _TRUE;
            crt_dos_read(_hDETFile, _lpDETDriverBufferCS, wSize, &wBytes);
        }
        else
            crt_lseek(_hDETFile, wSize, _SEEK_CURRENT);
        wIndex++;
    }
    if (wLoaded == _TRUE) {
        sosDetDRVGetCapsInfo(_lpDETDriverBuffer, _lpDETDriverBufferCS, lpCaps);
        _lpDETDeviceCaps = lpCaps;
        _dwDETDriverIndex = dwOffset;
        return _ERR_NO_ERROR;
    }
    return _ERR_NO_DRIVER_FOUND;
}

/** @brief Looks for the first device of the file that is present.
 *  @param lpCaps receives what the device can do
 *  @param lpPort receives the port it was found at
 *  @return an _ERR_ code; _ERR_NO_DRIVER_FOUND after the last one */
WORD sosDIGIDetectFindFirst(_SOS_CAPABILITIES far *lpCaps, WORD far *lpPort)
{
    WORD  wSize;
    WORD  wDriverID = _NO_DRIVER_ID;
    BOOL  wFound;
    WORD  wPort;
    WORD  wDriverHeaderSize = sizeof(_DRIVERHEADER);
    PSTR  pString;
    WORD  dwOffset;
    WORD  wBytes;
    WORD  wString = 0;
    _DRIVERHEADER sDriverHeader;

    pString = _NULL;
    if (lpCaps == _NULL)
        return _ERR_INVALID_POINTER;
    wFound = _FALSE;
    wPort = 0;
    _wDETDriverIndexCur = 0;
    crt_lseek(_hDETFile, 0, _SEEK_START);
    crt_read(_hDETFile, &_sDETFileHeader, sizeof(_FILEHEADER));
    while (_wDETDriverIndexCur <= _sDETFileHeader.wDrivers && !wFound) {
        dwOffset = crt_lseek(_hDETFile, 0, _SEEK_CURRENT);
        crt_read(_hDETFile, &sDriverHeader, wDriverHeaderSize);
        wSize = sDriverHeader.wSize;
        wDriverID = sDriverHeader.wDeviceID;
        if (sDriverHeader.wExtenderType & _SOS_RATIONAL) {
            crt_dos_read(_hDETFile, _lpDETDriverBufferCS, wSize, &wBytes);
            sosDetDRVGetCapsInfo(_lpDETDriverBuffer, _lpDETDriverBufferCS, &_sDETCaps);
            if (_sDETCaps.wFlags & _SOS_DCAPS_ENV_NEEDED) {
                sosDetDRVEnvStringInit(_lpDETDriverBuffer, _lpDETDriverBufferCS);
                wString = 0;
                while (sosDetDRVGetEnvString(wString) != _NULL) {
                    pString = crt_getenv(sosDetDRVGetEnvString(wString));
                    sosDetDRVSetEnvString(wString, pString);
                    wString++;
                }
            }
            wPort = sosDetDRVExist(_lpDETDriverBuffer, _lpDETDriverBufferCS);
            if (wPort) {
                _dwDETDriverIndex = dwOffset;
                sosDetDRVGetCapsInfo(_lpDETDriverBuffer, _lpDETDriverBufferCS, lpCaps);
                _lpDETDeviceCaps = lpCaps;
                *lpPort = wPort;
                return _ERR_NO_ERROR;
            }
        }
        else
            crt_lseek(_hDETFile, wSize, _SEEK_CURRENT);
        _wDETDriverIndexCur++;
    }
    return _ERR_NO_DRIVER_FOUND;
}

/** @brief Looks for the next device after sosDIGIDetectFindFirst.
 *  @param lpCaps receives what the device can do
 *  @param lpPort receives the port it was found at
 *  @return an _ERR_ code; _ERR_NO_DRIVER_FOUND after the last one */
WORD sosDIGIDetectFindNext(_SOS_CAPABILITIES far *lpCaps, WORD far *lpPort)
{
    WORD  wSize;
    WORD  wDriverID = _NO_DRIVER_ID;
    BOOL  wFound;
    WORD  wPort;
    WORD  wDriverHeaderSize = sizeof(_DRIVERHEADER);
    PSTR  pString;
    WORD  dwOffset;
    WORD  wBytes;
    WORD  wString = 0;
    _DRIVERHEADER sDriverHeader;

    pString = _NULL;
    if (lpCaps == _NULL)
        return _ERR_INVALID_POINTER;
    wFound = _FALSE;
    wPort = 0;
    while (_wDETDriverIndexCur <= _sDETFileHeader.wDrivers && !wFound) {
        dwOffset = crt_lseek(_hDETFile, 0, _SEEK_CURRENT);
        crt_read(_hDETFile, &sDriverHeader, wDriverHeaderSize);
        wSize = sDriverHeader.wSize;
        wDriverID = sDriverHeader.wDeviceID;
        if (sDriverHeader.wExtenderType & _SOS_RATIONAL) {
            crt_dos_read(_hDETFile, _lpDETDriverBufferCS, wSize, &wBytes);
            sosDetDRVGetCapsInfo(_lpDETDriverBuffer, _lpDETDriverBufferCS, &_sDETCaps);
            if (_sDETCaps.wFlags & _SOS_DCAPS_ENV_NEEDED) {
                sosDetDRVEnvStringInit(_lpDETDriverBuffer, _lpDETDriverBufferCS);
                wString = 0;
                while (sosDetDRVGetEnvString(wString) != _NULL) {
                    pString = crt_getenv(sosDetDRVGetEnvString(wString));
                    sosDetDRVSetEnvString(wString, pString);
                    wString++;
                }
            }
            wPort = sosDetDRVExist(_lpDETDriverBuffer, _lpDETDriverBufferCS);
            if (wPort) {
                _dwDETDriverIndex = dwOffset;
                sosDetDRVGetCapsInfo(_lpDETDriverBuffer, _lpDETDriverBufferCS, lpCaps);
                _lpDETDeviceCaps = lpCaps;
                *lpPort = wPort;
                return _ERR_NO_ERROR;
            }
        }
        else
            crt_lseek(_hDETFile, wSize, _SEEK_CURRENT);
        _wDETDriverIndexCur++;
    }
    return _ERR_NO_DRIVER_FOUND;
}

/** @brief Works out the port, interrupt and DMA channel of the device that was found.
 *  @return _ERR_INVALID_IRQ when a device with an interrupt gives none of 2 to 15 */
WORD sosDIGIDetectGetSettings(_SOS_HARDWARE far *lpHardware)
{
    WORD wUnused1;
    WORD wUnused2;
    WORD wUnused3;
    WORD wUnused4;
    WORD wUnused5;
    WORD wDriverHeaderSize = sizeof(_DRIVERHEADER);
    WORD wIndex;
    WORD wUnused6;

    if (lpHardware == _NULL)
        return _ERR_INVALID_POINTER;
    crt_lseek(_hDETFile, _dwDETDriverIndex, _SEEK_START);
    wIndex = 0;
    while (_lpDETDeviceCaps->lpDMAList[wIndex] != _DETECT_LIST_END) {
        sosDIGIInitForWindows(_lpDETDeviceCaps->lpDMAList[wIndex]);
        wIndex++;
    }
    sosDetDRVGetSettings(_lpDETDriverBuffer, _lpDETDriverBufferCS);
    wIndex = 0;
    while (_lpDETDeviceCaps->lpDMAList[wIndex] != _DETECT_LIST_END) {
        sosDIGIUnInitForWindows(_lpDETDeviceCaps->lpDMAList[wIndex]);
        wIndex++;
    }
    lpHardware->wPort = wDetectPort;
    lpHardware->wDMA = wDetectDMA;
    lpHardware->wIRQ = wDetectIRQ;
    lpHardware->wParam = wDetectParam;
    if (!(_sDETCaps.wFlags & _SOS_DCAPS_AUTO_REINIT)) {
        if (wDetectIRQ > 1 && wDetectIRQ < 16)
            return _ERR_NO_ERROR;
        else
            return _ERR_INVALID_IRQ;
    }
    return _ERR_NO_ERROR;
}

/** @brief Checks a port, interrupt and DMA channel with the device's own driver. */
WORD sosDIGIDetectVerifySettings(_SOS_HARDWARE far *lpHardware)
{
    WORD wPort;
    WORD wIRQ;
    WORD wDMA;
    WORD wUnused1;
    WORD wDriverHeaderSize = sizeof(_DRIVERHEADER);
    WORD wUnused2;
    WORD wError;

    if (lpHardware == _NULL)
        return _ERR_INVALID_POINTER;
    wPort = lpHardware->wPort;
    wDMA = lpHardware->wDMA;
    wIRQ = lpHardware->wIRQ;
    if (!(_sDETCaps.wFlags & _SOS_DCAPS_AUTO_REINIT)) {
        if (wIRQ < 2 || wIRQ > 15)
            return _ERR_INVALID_IRQ;
    }
    sosDIGIInitForWindows(lpHardware->wDMA);
    wError = sosDetDRVVerifySettings(_lpDETDriverBuffer, wPort, wIRQ, wDMA, _lpDETDriverBufferCS);
    sosDIGIUnInitForWindows(lpHardware->wDMA);
    return wError;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGIDetec_End(VOID)
{
}
