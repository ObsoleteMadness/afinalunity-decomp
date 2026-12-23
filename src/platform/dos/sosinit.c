/** @file sosinit.c
 *  @brief HMI SOS digital driver: starting and stopping the system and its drivers, and their DMA buffers.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xb5a1c-0xb6b8d: HMI's SOSINIT.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGIInit_Start(VOID)
{
}

/** @brief Locks the code and data of SOS in memory (DPMI 0600h), as they run in interrupts. */
WORD sosDIGILockMemory(VOID)
{
    sosDRVLockMemory((DWORD)sosDIGIErr_Start, (DWORD)sosDIGIErr_End - (DWORD)sosDIGIErr_Start);
    sosDRVLockMemory((DWORD)sosDIGICaps_Start, (DWORD)sosDIGICaps_End - (DWORD)sosDIGICaps_Start);
    sosDRVLockMemory((DWORD)sosDIGIDone_Start, (DWORD)sosDIGIDone_End - (DWORD)sosDIGIDone_Start);
    sosDRVLockMemory((DWORD)sosDIGIInit_Start, (DWORD)sosDIGIInit_End - (DWORD)sosDIGIInit_Start);
    sosDRVLockMemory((DWORD)sosDIGILoad_Start, (DWORD)sosDIGILoad_End - (DWORD)sosDIGILoad_Start);
    sosDRVLockMemory((DWORD)sosDIGIPlyng_Start, (DWORD)sosDIGIPlyng_End - (DWORD)sosDIGIPlyng_Start);
    sosDRVLockMemory((DWORD)sosDIGIRate_Start, (DWORD)sosDIGIRate_End - (DWORD)sosDIGIRate_Start);
    sosDRVLockMemory((DWORD)sosDIGIStart_Start, (DWORD)sosDIGIStart_End - (DWORD)sosDIGIStart_Start);
    sosDRVLockMemory((DWORD)sosDIGITmr_Start, (DWORD)sosDIGITmr_End - (DWORD)sosDIGITmr_Start);
    sosDRVLockMemory((DWORD)sosDIGICntl_Start, (DWORD)sosDIGICntl_End - (DWORD)sosDIGICntl_Start);
    sosDRVLockMemory((DWORD)sosDIGIDetec_Start, (DWORD)sosDIGIDetec_End - (DWORD)sosDIGIDetec_Start);
    sosDRVLockMemory((DWORD)sosDIGITimer_Start, (DWORD)sosDIGITimer_End - (DWORD)sosDIGITimer_Start);
    sosDRVLockMemory((DWORD)sosDIGIDrv_Start, (DWORD)sosDIGIDrv_End - (DWORD)sosDIGIDrv_Start);
    sosDRVLockMemory((DWORD)&_sosDIGIData_Start, (DWORD)&_sosDIGIData_End - (DWORD)&_sosDIGIData_Start);
    sosDRVLockMemory((DWORD)&_sosDIGIData1_Start, (DWORD)&_sosDIGIData1_End - (DWORD)&_sosDIGIData1_Start);
}

/** @brief Unlocks what sosDIGILockMemory locked. */
WORD sosDIGIUnLockMemory(VOID)
{
    sosDRVUnLockMemory((DWORD)sosDIGIErr_Start, (DWORD)sosDIGIErr_End - (DWORD)sosDIGIErr_Start);
    sosDRVUnLockMemory((DWORD)sosDIGICaps_Start, (DWORD)sosDIGICaps_End - (DWORD)sosDIGICaps_Start);
    sosDRVUnLockMemory((DWORD)sosDIGIDone_Start, (DWORD)sosDIGIDone_End - (DWORD)sosDIGIDone_Start);
    sosDRVUnLockMemory((DWORD)sosDIGIInit_Start, (DWORD)sosDIGIInit_End - (DWORD)sosDIGIInit_Start);
    sosDRVUnLockMemory((DWORD)sosDIGILoad_Start, (DWORD)sosDIGILoad_End - (DWORD)sosDIGILoad_Start);
    sosDRVUnLockMemory((DWORD)sosDIGIPlyng_Start, (DWORD)sosDIGIPlyng_End - (DWORD)sosDIGIPlyng_Start);
    sosDRVUnLockMemory((DWORD)sosDIGIRate_Start, (DWORD)sosDIGIRate_End - (DWORD)sosDIGIRate_Start);
    sosDRVUnLockMemory((DWORD)sosDIGIStart_Start, (DWORD)sosDIGIStart_End - (DWORD)sosDIGIStart_Start);
    sosDRVUnLockMemory((DWORD)sosDIGITmr_Start, (DWORD)sosDIGITmr_End - (DWORD)sosDIGITmr_Start);
    sosDRVUnLockMemory((DWORD)sosDIGICntl_Start, (DWORD)sosDIGICntl_End - (DWORD)sosDIGICntl_Start);
    sosDRVUnLockMemory((DWORD)sosDIGIDetec_Start, (DWORD)sosDIGIDetec_End - (DWORD)sosDIGIDetec_Start);
    sosDRVUnLockMemory((DWORD)sosDIGITimer_Start, (DWORD)sosDIGITimer_End - (DWORD)sosDIGITimer_Start);
    sosDRVUnLockMemory((DWORD)sosDIGIDrv_Start, (DWORD)sosDIGIDrv_End - (DWORD)sosDIGIDrv_Start);
    sosDRVUnLockMemory((DWORD)&_sosDIGIData_Start, (DWORD)&_sosDIGIData_End - (DWORD)&_sosDIGIData_Start);
    sosDRVUnLockMemory((DWORD)&_sosDIGIData1_Start, (DWORD)&_sosDIGIData1_End - (DWORD)&_sosDIGIData1_Start);
}

/** @brief Starts SOS.  @param lpDriverPath where the driver files are, or null for the current directory */
WORD sosDIGIInitSystem(LPSTR lpDriverPath, WORD wParam)
{
    sosDIGILockMemory();
    _wSOSSystemInitialized = _TRUE;
    _wSOSTimerEntered = 0;
    if (lpDriverPath != _NULL)
        crt_fstrcpy((char far *)_pSOSDriverPath, (char far *)lpDriverPath);
    else
        _pSOSDriverPath[0] = 0;
    return _ERR_NO_ERROR;
}

/** @brief Stops SOS. */
WORD sosDIGIUnInitSystem(VOID)
{
    sosDIGIUnLockMemory();
    _wSOSSystemInitialized = _FALSE;
    return _ERR_NO_ERROR;
}

/** @brief Loads and starts a driver: its code and timer (unless the caller has them), its DMA buffer, then the card itself.
 *  @param lpHardware the card's port, IRQ and DMA channel
 *  @param lpInit     buffer size and rate; receives the addresses of everything that was loaded
 *  @param lphDriver  receives the driver's handle
 *  @return an _ERR_ code */
WORD sosDIGIInitDriver(WORD wDriverID, _SOS_HARDWARE far *lpHardware, _SOS_INIT_DRIVER far *lpInit, WORD far *lphDriver)
{
    WORD  wBufferSize;
    WORD  wRate;
    WORD  wDMA;
    WORD  wAllocateBuffer;
    WORD  wSampleRate;
    WORD  wParam;
    LONG  dwParam;
    LPSTR lpDriver;
    LPSTR lpNull;
    LPSTR lpBuffer;
    LPSTR lpDriverCS;
    WORD  wError;
    WORD  wPort;
    WORD  wHardwareParam;
    LPSTR lpSampleList;
    LPSTR lpTimer;
    WORD  wIRQ;
    WORD  wIndex;
    WORD  hDriver;
    LPSTR lpTimerCS;
    WORD  wPhysical;
    WORD  wByte;


    wBufferSize = lpInit->wBufferSize;
    wRate = lpInit->wSampleRate;
    lpBuffer = lpInit->lpBuffer;
    wAllocateBuffer = lpInit->wAllocateBuffer;
    wSampleRate = lpInit->wSampleRate;
    wParam = lpInit->wParam;
    dwParam = lpInit->dwParam;

    hDriver = _SOS_MAX_DRIVERS + 1;
    for (wIndex = 0; wIndex < _SOS_MAX_DRIVERS; wIndex++) {
        if (_wSOSDriverID[wIndex] == 0) {
            hDriver = wIndex;
            break;
        }
    }
    if (hDriver == _SOS_MAX_DRIVERS + 1)
        return _ERR_NO_HANDLES;
    _wSOSDriverID[hDriver] = wDriverID;

    if (lpInit->lpDriverMemory != _NULL) {
        lpDriver = lpInit->lpDriverMemory;
        lpDriverCS = lpInit->lpDriverMemoryCS;
        _lpSOSDriver[hDriver] = lpDriver;
        _lpSOSDriverCS[hDriver] = lpDriverCS;
    }
    else {
        wError = sosDIGILoadDriver(wDriverID, hDriver, &lpDriverCS, &lpDriver, &_wSOSDriverLinear[hDriver]);
        if (wError != _ERR_NO_ERROR)
            return wError;
        lpInit->lpDriverMemory = lpDriver;
        lpInit->lpDriverMemoryCS = lpDriverCS;
        _lpSOSDriver[hDriver] = lpDriver;
        _lpSOSDriverCS[hDriver] = lpDriverCS;
    }
    wError = sosDIGIGetDeviceCaps(hDriver, &_sSOSDriverCaps[hDriver]);
    if (wError != _ERR_NO_ERROR)
        return wError;

    if (_wSOSDriverID[hDriver] < _YAMAHA_8_MONO) {
        _wSOSDMABuffersize[hDriver] = wBufferSize;
        if (wAllocateBuffer != _FALSE) {
            _wSOSBufferAllocated[hDriver] = _TRUE;
            lpNull = _NULL;
            lpBuffer = sosDIGIAllocateBuffer(wBufferSize, &wPhysical, &_wSOSRealSeg[hDriver]);
            if (lpBuffer == lpNull) {
                sosDIGIUnLoadDriver(hDriver);
                _wSOSDriverID[hDriver] = 0;
                return _ERR_MEMORY_FAIL;
            }
            sosLockLinearRegion(lpBuffer, wBufferSize);
            _lpSOSDMABuffer[hDriver] = lpBuffer;
            /* silence: 0 for signed samples, 0x80 for unsigned bytes */
            if (_sSOSDriverCaps[hDriver].wBitsPerSample == 8) {
                if (_sSOSDriverCaps[hDriver].wFlags & _FLAGS_SIGNED) {
                    for (wByte = 0; wByte < wBufferSize; wByte++)
                        *(lpBuffer + wByte) = 0;
                }
                else {
                    for (wByte = 0; wByte < wBufferSize; wByte++)
                        *(lpBuffer + wByte) = 0x80;
                }
            }
            else {
                for (wByte = 0; wByte < wBufferSize; wByte++)
                    *(lpBuffer + wByte) = 0;
            }
        }
        else {
            _lpSOSDMABuffer[hDriver] = lpBuffer;
            wPhysical = lpInit->wPhysical;
            _wSOSBufferAllocated[hDriver] = _FALSE;
        }
        lpInit->lpBuffer = lpBuffer;
        lpInit->wPhysical = wPhysical;

        if (lpInit->lpTimerMemory == _NULL) {
            if (lpInit->wTimerID != 0) {
                wError = sosDIGILoadTimer(lpInit->wTimerID, hDriver, &lpTimerCS, &lpTimer, &_wSOSTimerLinear[hDriver]);
                if (wError != _ERR_NO_ERROR)
                    return wError;
            }
            else {
                wError = sosDIGILoadTimer(_sSOSDriverCaps[hDriver].wTimerID, hDriver, &lpTimerCS, &lpTimer, &_wSOSTimerLinear[hDriver]);
                if (wError != _ERR_NO_ERROR)
                    return wError;
            }
        }
        else {
            lpTimer = lpInit->lpTimerMemory;
            lpTimerCS = lpInit->lpTimerMemoryCS;
        }
        if (_sSOSDriverCaps[hDriver].wFlags & _CAPS_CALL_FUNCTIONS)
            sosDRVSetupCallFunctions(lpTimerCS, lpTimer, lpDriverCS, lpDriver);
        lpInit->lpTimerMemory = lpTimer;
        lpInit->lpTimerMemoryCS = lpTimerCS;
        _lpSOSTimer[hDriver] = lpTimer;
        _lpSOSTimerCS[hDriver] = lpTimerCS;
        _wSOSTimerLoaded[hDriver] = _TRUE;

        wDMA = lpHardware->wDMA;
        wDMA = _wSOSDMAPortList[wDMA];
        sosDRVGetFillInfo(lpTimerCS, lpTimer, lpBuffer, wBufferSize, wDMA, hDriver, &_sSOSFillInfo);
        _lpSOSFillHandler[hDriver] = (VOID (far *)(VOID))_sSOSFillInfo.lpFillHandler;
        _lpSOSDMAFillCount[hDriver] = _sSOSFillInfo.lpDMAFillCount;
        lpSampleList = _sSOSFillInfo.lpSampleList;
        sosFillSampleStructs((PSTR)&_lpSOSSampleList[hDriver][0], lpSampleList);
    }
    else
        _lpSOSFillHandler[hDriver] = _NULL;
    lpInit->lpFillHandler = _lpSOSFillHandler[hDriver];

    sosDIGIInitForWindows(lpHardware->wDMA);
    _dwSOSDMABufferPhysical[hDriver] = wPhysical;
    wPort = lpHardware->wPort;
    wIRQ = lpHardware->wIRQ;
    wDMA = lpHardware->wDMA;
    wHardwareParam = lpHardware->wParam;
    _bSOSDMAChannel[hDriver] = (BYTE)wDMA;
    sosDRVInit(lpDriverCS, lpDriver, wPort, wIRQ, wDMA, wParam, dwParam, wHardwareParam);
    sosDRVSetAction(lpDriverCS, lpDriver);
    sosDRVSetRate(lpDriverCS, lpDriver, wSampleRate);
    wPhysical = _dwSOSDMABufferPhysical[hDriver];
    sosDRVStart(lpDriverCS, lpDriver, wPhysical, wBufferSize);
    _wSOSDriverLoaded[hDriver] = _TRUE;
    _wSOSDriverInitialized[hDriver] = _TRUE;

    _sSOSDIGIInitDriver[hDriver].wBufferSize = lpInit->wBufferSize;
    _sSOSDIGIInitDriver[hDriver].lpBuffer = lpInit->lpBuffer;
    _sSOSDIGIInitDriver[hDriver].wAllocateBuffer = lpInit->wAllocateBuffer;
    _sSOSDIGIInitDriver[hDriver].wSampleRate = lpInit->wSampleRate;
    _sSOSDIGIInitDriver[hDriver].wParam = wDriverID;
    _sSOSDIGIInitDriver[hDriver].dwParam = lpInit->dwParam;
    _sSOSDIGIInitDriver[hDriver].lpFillHandler = lpInit->lpFillHandler;
    _sSOSDIGIInitDriver[hDriver].lpDriverMemory = lpInit->lpDriverMemory;
    _sSOSDIGIInitDriver[hDriver].lpTimerMemory = lpInit->lpTimerMemory;
    _sSOSDIGIInitDriver[hDriver].lpDriverMemoryCS = lpInit->lpDriverMemoryCS;
    _sSOSDIGIInitDriver[hDriver].lpTimerMemoryCS = lpInit->lpTimerMemoryCS;
    _sSOSDIGIInitDriver[hDriver].wTimerID = lpInit->wTimerID;
    *lphDriver = hDriver;
    return _ERR_NO_ERROR;
}

/** @brief Stops a driver.  @param wFreeBuffer also free its DMA buffer  @param wFreeDriver also unload its code and timer */
WORD sosDIGIUnInitDriver(WORD hDriver, BOOL wFreeBuffer, BOOL wFreeDriver)
{
    LPSTR lpDriver;
    LPSTR lpDriverCS;
    LPSTR lpBuffer;

    if (!_wSOSDriverLoaded[hDriver])
        return _ERR_DRIVER_NOT_LOADED;
    _wSOSDriverInitialized[hDriver] = _FALSE;
    if (_wSOSDriverType[hDriver] < _YAMAHA_8_MONO) {
        if (_wSOSBufferAllocated[hDriver] && wFreeBuffer) {
            lpBuffer = _lpSOSDMABuffer[hDriver];
            sosUnLockLinearRegion(lpBuffer, _wSOSDMABuffersize[hDriver]);
            if ((sosDRVIsWindowsActive() & 0xff) == 3)   /* Windows enhanced mode */
                sosFreeVDSPage(FP_SEG(lpBuffer), _wSOSRealSeg[hDriver], _dwSOSDMABufferPhysical[hDriver]);
            else
                sosRealFree(FP_SEG(lpBuffer));
            _wSOSBufferAllocated[hDriver] = _FALSE;
        }
    }
    lpDriver = _lpSOSDriver[hDriver];
    lpDriverCS = _lpSOSDriverCS[hDriver];
    sosDRVStop(lpDriverCS, lpDriver);
    sosDRVUnInit(lpDriverCS, lpDriver);
    sosDIGIUnInitForWindows(_bSOSDMAChannel[hDriver]);
    if (wFreeDriver) {
        sosDIGIUnLoadDriver(hDriver);
        sosDIGIUnLoadTimer(hDriver);
    }
    _lpSOSDriver[hDriver] = _NULL;
    _lpSOSDriverCS[hDriver] = _NULL;
    _lpSOSFillHandler[hDriver] = _NULL;
    _lpSOSTimer[hDriver] = _NULL;
    _lpSOSTimerCS[hDriver] = _NULL;
    _wSOSDriverID[hDriver] = 0;
    _wSOSDriverLoaded[hDriver] = _FALSE;
    return _ERR_NO_ERROR;
}

/** @brief Allocates a DMA buffer: a page from Windows' DMA services, or DOS memory that does not cross a 64 KB boundary.
 *  @param lpPhysical receives its physical address  @param lpRealSeg receives what sosFreeVDSPage needs  @return the buffer, or null */
LPSTR sosDIGIAllocateBuffer(WORD wSize, WORD *lpPhysical, WORD *lpRealSeg)
{
    WORD  wLinear, wUnused, wSelector, wRealSeg, wPhysical;
    LPSTR lpBuffer;

    if ((sosDRVIsWindowsActive() & 0xff) == 3)   /* Windows enhanced mode */ {
        if (sosAllocVDSPage(&lpBuffer, &wRealSeg, &wPhysical))
            return _NULL;
        *lpPhysical = wPhysical;
        *lpRealSeg = wRealSeg;
        return lpBuffer;
    }
    sosRealAlloc((wSize >> 4) + 4, (int *)&wLinear, (int *)&wSelector);
    *lpPhysical = wLinear;
    while ((wLinear & 0xffff) > 0xffff - wSize) {
        sosRealAlloc((wSize >> 4) + 4, (int *)&wLinear, (int *)&wSelector);
        *lpPhysical = wLinear;
    }
    return MK_FP(wSelector, 0);
}

/** @brief Asks the Virtual DMA Services for one 4 KB page and makes a selector for it.  @return an _ERR_ code */
WORD sosAllocVDSPage(LPSTR *lplpBuffer, WORD *lpRealSeg, WORD *lpPhysical)
{
    WORD wRealSeg, wUnused, wSelector, wPhysical, wError;
    VDS_STRUCT far *lpVDS;

    wPhysical = 0;
    wError = 0;
    *lplpBuffer = _NULL;
    *lpRealSeg = 0;
    *lpPhysical = 0;
    wRealSeg = 0;
    if (sosDRVAllocVDSStruct(2 * sizeof(VDS_STRUCT), &wSelector, &wRealSeg))
        return _ERR_NO_ERROR;
    lpVDS = MK_FP(wSelector, 0);
    lpVDS->region_size = 0x1000;
    wError = sosDRVVDSGetBuffer(wRealSeg);
    crt_fmemcpy(&_sSOSVDSInfo, lpVDS, sizeof(VDS_STRUCT));
    sosDRVFreeVDSStruct(wSelector, wRealSeg);
    if (wError == 0) {
        _sSOSVDSInfo.physical &= 0xfffff000;
        wSelector = sosDRVMakeDMASelector(_sSOSVDSInfo.physical);
        wPhysical = _sSOSVDSInfo.physical;
        *lplpBuffer = MK_FP(wSelector, 0);
        *lpPhysical = wPhysical;
        return _ERR_NO_ERROR;
    }
    return _ERR_MEMORY_FAIL;
}

/** @brief Gives the page of sosAllocVDSPage back. */
VOID sosFreeVDSPage(WORD wSelector, WORD wRealSeg, LONG dwPhysical)
{
    WORD wVDSSelector, wVDSRealSeg;
    VDS_STRUCT far *lpVDS;

    sosDRVFreeDMASelector(wSelector);
    sosDRVAllocVDSStruct(2 * sizeof(VDS_STRUCT), &wVDSSelector, &wVDSRealSeg);
    lpVDS = MK_FP(wVDSSelector, 0);
    crt_fmemcpy(lpVDS, &_sSOSVDSInfo, sizeof(VDS_STRUCT));
    sosDRVVDSFreeBuffer(wVDSRealSeg);
    sosDRVFreeVDSStruct(wVDSSelector, wVDSRealSeg);
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGIInit_End(VOID)
{
}
