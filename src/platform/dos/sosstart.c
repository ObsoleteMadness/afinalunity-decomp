/** @file sosstart.c
 *  @brief HMI SOS digital driver: starting, stopping and refilling samples.
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xb379b-0xb41e5: HMI's SOSSTART.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGIStart_Start(VOID)
{
}

/** @brief Starts a sample in the first free voice of a driver.
 *  @note Drivers of type _YAMAHA_8_MONO and above play nothing here: the original only copies the arguments and returns.
 *  @return the voice (the handle for the other calls), or _ERR_NO_SLOTS */
WORD sosDIGIStartSample(WORD hDriver, _SOS_START_SAMPLE far *lpStart)
{
    WORD  wIndex;
    LPSTR lpSample;
    WORD  dwLength;
    LPSTR lpDriver;

    lpDriver = _lpSOSDriver[hDriver];
    if (_wSOSDriverType[hDriver] >= _YAMAHA_8_MONO) {
        lpSample = lpStart->lpSamplePtr;
        dwLength = lpStart->dwSampleSize;
    }
    else {
        for (wIndex = 0; wIndex < _MAX_VOICES; wIndex++) {
            if (!(_lpSOSSampleList[hDriver][wIndex]->sampleFlags & _ACTIVE)) {
                _lpSOSSampleList[hDriver][wIndex]->samplePtr = lpStart->lpSamplePtr;
                _lpSOSSampleList[hDriver][wIndex]->sampleData = lpStart->lpSamplePtr;
                _lpSOSSampleList[hDriver][wIndex]->sampleLoopPtr = (LPSTR)((HPSTR)lpStart->lpSamplePtr + lpStart->dwSampleLoopPoint);
                if (lpStart->wSampleFlags & _STAGE_LOOP) {
                    _lpSOSSampleList[hDriver][wIndex]->sampleLength = lpStart->dwSampleLoopPoint;
                    _lpSOSSampleList[hDriver][wIndex]->sampleIndex = lpStart->dwSampleLoopPoint;
                    _lpSOSSampleList[hDriver][wIndex]->sampleLoopLength = lpStart->dwSampleLoopLength;
                    _lpSOSSampleList[hDriver][wIndex]->sampleLoopEndLength =
                        lpStart->dwSampleByteLength - (lpStart->dwSampleLoopPoint + lpStart->dwSampleLoopLength);
                }
                else {
                    _lpSOSSampleList[hDriver][wIndex]->sampleLength = lpStart->dwSampleSize;
                    _lpSOSSampleList[hDriver][wIndex]->sampleIndex = lpStart->dwSampleSize;
                }
                _lpSOSSampleList[hDriver][wIndex]->sampleVolume = lpStart->wVolume;
                _lpSOSSampleList[hDriver][wIndex]->sampleID = lpStart->wSampleID;
                _lpSOSSampleList[hDriver][wIndex]->sampleFlags = lpStart->wSampleFlags | (_ACTIVE | _FIRST_TIME);
                _lpSOSSampleList[hDriver][wIndex]->sampleChannel = lpStart->wChannel;
                _lpSOSSampleList[hDriver][wIndex]->sampleCallback = lpStart->lpCallback;
                _lpSOSSampleList[hDriver][wIndex]->sampleLoopCount = lpStart->wLoopCount;
                _lpSOSSampleList[hDriver][wIndex]->samplePort = lpStart->wSamplePort;
                _lpSOSSampleList[hDriver][wIndex]->sampleLastFill = 0;
                _lpSOSSampleList[hDriver][wIndex]->samplePitchAdd = lpStart->dwSamplePitchAdd;
                _lpSOSSampleList[hDriver][wIndex]->samplePitchFraction = 0;
                _lpSOSSampleList[hDriver][wIndex]->sampleTotalBytes = 0;
                _lpSOSSampleList[hDriver][wIndex]->sampleByteLength = lpStart->dwSampleSize;
                _lpSOSSampleList[hDriver][wIndex]->samplePanLocation = lpStart->wSamplePanLocation;
                _lpSOSSampleList[hDriver][wIndex]->samplePanSpeed = lpStart->wSamplePanSpeed;
                _lpSOSSampleList[hDriver][wIndex]->samplePanDirection = lpStart->wSamplePanDirection;
                _lpSOSSampleList[hDriver][wIndex]->samplePanStart = lpStart->wSamplePanStart;
                _lpSOSSampleList[hDriver][wIndex]->samplePanEnd = lpStart->wSamplePanEnd;
                _lpSOSSampleList[hDriver][wIndex]->sampleDelayBytes = lpStart->wSampleDelayBytes;
                _lpSOSSampleList[hDriver][wIndex]->sampleDelayRepeat = lpStart->wSampleDelayRepeat;
                _lpSOSSampleList[hDriver][wIndex]->sampleADPCMPredicted = 0;
                _lpSOSSampleList[hDriver][wIndex]->sampleADPCMIndex = 0;
                return wIndex;
            }
        }
        return _ERR_NO_SLOTS;
    }
    return _ERR_NO_ERROR;
}

/** @brief Stops a sample at once, without its callback.  @return _ERR_INVALID_HANDLE for a bad voice */
WORD sosDIGIStopSample(WORD hDriver, WORD hSample)
{
    if (hSample < _MAX_VOICES) {
        if ((_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE) &&
            !(short)(_lpSOSSampleList[hDriver][hSample]->sampleFlags & _PENDING_RELEASE)) {
            sosDisableInterrupts();
            _lpSOSSampleList[hDriver][hSample]->sampleFlags &= ~_ACTIVE;
            _lpSOSSampleList[hDriver][hSample]->sampleID = 0;
            sosEnableInterrupts();
            return _ERR_NO_ERROR;
        }
        return _ERR_NO_ERROR;
    }
    return _ERR_INVALID_HANDLE;
}

/** @brief Gives a playing voice its next block of data (streamed sound: called from the sample's callback). */
WORD sosDIGIContinueSample(WORD hDriver, WORD hSample, _SOS_START_SAMPLE far *lpStart)
{
    LPSTR lpSample;
    WORD  dwLength;
    LPSTR lpDriver;

    lpDriver = _lpSOSDriver[hDriver];
    if (_wSOSDriverType[hDriver] >= _YAMAHA_8_MONO) {
        lpSample = lpStart->lpSamplePtr;
        dwLength = lpStart->dwSampleSize;
    }
    else {
        _lpSOSSampleList[hDriver][hSample]->samplePtr = lpStart->lpSamplePtr;
        _lpSOSSampleList[hDriver][hSample]->sampleData = lpStart->lpSamplePtr;
        _lpSOSSampleList[hDriver][hSample]->sampleLoopPtr = (LPSTR)((HPSTR)lpStart->lpSamplePtr + lpStart->dwSampleLoopPoint);
        _lpSOSSampleList[hDriver][hSample]->sampleByteLength = lpStart->dwSampleSize;
        if (lpStart->wSampleFlags & _STAGE_LOOP) {
            _lpSOSSampleList[hDriver][hSample]->sampleLength = lpStart->dwSampleLoopPoint;
            _lpSOSSampleList[hDriver][hSample]->sampleIndex = lpStart->dwSampleLoopPoint;
            _lpSOSSampleList[hDriver][hSample]->sampleLoopLength = lpStart->dwSampleLoopLength;
            _lpSOSSampleList[hDriver][hSample]->sampleLoopEndLength =
                lpStart->dwSampleByteLength - (lpStart->dwSampleLoopPoint + lpStart->dwSampleLoopLength);
        }
        else {
            _lpSOSSampleList[hDriver][hSample]->sampleLength = lpStart->dwSampleSize;
            _lpSOSSampleList[hDriver][hSample]->sampleIndex = lpStart->dwSampleSize;
        }
        _lpSOSSampleList[hDriver][hSample]->sampleID = lpStart->wSampleID;
        _lpSOSSampleList[hDriver][hSample]->sampleFlags = lpStart->wSampleFlags | (_ACTIVE | _CONTINUE_BLOCK);
        _lpSOSSampleList[hDriver][hSample]->sampleCallback = lpStart->lpCallback;
        _lpSOSSampleList[hDriver][hSample]->sampleLoopCount = lpStart->wLoopCount;
        _lpSOSSampleList[hDriver][hSample]->samplePort = lpStart->wSamplePort;
        return _ERR_NO_ERROR;
    }
    return _ERR_NO_ERROR;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGIStart_End(VOID)
{
}
