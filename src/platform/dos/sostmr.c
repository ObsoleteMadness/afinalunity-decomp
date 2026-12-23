/** @file sostmr.c
 *  @brief HMI SOS digital driver: the timer events (up to 16 callbacks at their own rates from one timer interrupt).
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xc5411-0xc5b99: HMI's SOSTMR.C, reconstructed from the binary with HMI's own structures (include/hmi) and Watcom C 10.0a.
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "sos_lib.h"

#define _TIMER_CLOCK    0x1234dc        /* the timer chip counts 1193180 a second */
#define _TIMER_SLOWEST  0xffff          /* its largest count: 18.2 interrupts a second */
#define _TIMER_ONE      0x10000         /* 1.0 in 16.16: an event is due */
#define _TIMER_DOS_HZ   0x123333        /* 18.2 in 16.16 */
#define _TIMER_DOS_EVENT (_TIMER_MAX_EVENTS - 1)
#define _NO_SONG        ((BYTE)0xff)

/** Marks the start of the code that is locked in memory. */
VOID sosDIGITmr_Start(VOID)
{
}

/** @brief Starts the timer.
 *  @param wTimerRate calls a second, _TIMER_DOS_RATE for the 18.2 of DOS, or 0 to leave the timer chip alone
 *  @param wFlags _SOS_DEBUG_NO_TIMER to install no interrupt, _SOS_TIMER_DPMI to install it through DPMI */
WORD sosTIMERInitSystem(WORD wTimerRate, WORD wFlags)
{
    WORD wUnused;

    if (wFlags & _SOS_TIMER_DPMI)
        _bTIMERDPMI = _TRUE;
    else
        _bTIMERDPMI = _FALSE;
    if (!(wFlags & _SOS_DEBUG_NO_TIMER)) {
        _bTIMERInstalled = _TRUE;
        sosTIMERDRVDisable();
        sosTIMERDRVInit(_TIMER_SLOWEST, sosTIMERHandler);
        sosTIMERDRVEnable();
    }
    else
        _bTIMERInstalled = _FALSE;
    if (wTimerRate != 0 && !(wFlags & _SOS_DEBUG_NO_TIMER)) {
        if (wTimerRate == _TIMER_DOS_RATE) {
            sosTIMERSetRate(_TIMER_SLOWEST);
            _wTIMEREventRate[_TIMER_DOS_EVENT] = _TIMER_DOS_RATE;
        }
        else {
            sosTIMERSetRate(_TIMER_CLOCK / wTimerRate);
            _wTIMEREventRate[_TIMER_DOS_EVENT] = wTimerRate;
        }
        _lpTIMEREvents[_TIMER_DOS_EVENT] = sosTIMEROldHandler;
        _dwTIMEREventFraction[_TIMER_DOS_EVENT] = _TIMER_ONE;
    }
    else
        _wTIMERValue = _TIMER_SLOWEST;
    return _ERR_NO_ERROR;
}

/** @brief Gives the timer interrupt back. */
WORD sosTIMERUnInitSystem(WORD wFlags)
{
    if (_bTIMERInstalled) {
        sosTIMERDRVDisable();
        sosTIMERDRVUnInit();
        sosTIMERDRVEnable();
    }
    return _ERR_NO_ERROR;
}

/** @brief Adds a callback, and speeds the timer up when the callback needs it.
 *  @param wCallRate calls a second, or _TIMER_DOS_RATE
 *  @param lpHandle receives the event's handle */
WORD sosTIMERRegisterEvent(WORD wCallRate, VOID (far *lpEvent)(VOID), WORD far *lpHandle)
{
    WORD  wIndex;
    WORD  hEvent;
    WORD  dwScale;
    WORD  dwCurrent;

    dwScale = 0;
    for (wIndex = 0; wIndex < _TIMER_MAX_EVENTS; wIndex++) {
        if (_lpTIMEREvents[wIndex] == _NULL)
            break;
    }
    if (wIndex >= _TIMER_MAX_EVENTS)
        return _ERR_NO_HANDLES;
    if (_bTIMERInstalled)
        sosTIMERDRVDisable();
    hEvent = wIndex;
    _lpTIMEREvents[wIndex] = lpEvent;
    _wTIMEREventRate[wIndex] = wCallRate;
    if (_TIMER_CLOCK / wCallRate < _wTIMERValue) {
        sosTIMERSetRate(_TIMER_CLOCK / wCallRate);
        dwScale = (_wTIMERValue << 16) / (_TIMER_CLOCK / wCallRate);
    }
    for (wIndex = 0; wIndex < _TIMER_MAX_EVENTS; wIndex++) {
        if (_lpTIMEREvents[wIndex] != _NULL) {
            if (_wTIMEREventRate[wIndex] == _TIMER_DOS_RATE) {
                if (_wTIMERValue == _TIMER_SLOWEST)
                    _dwTIMEREventFraction[wIndex] = _TIMER_ONE;
                else
                    _dwTIMEREventFraction[wIndex] = _TIMER_DOS_HZ / (_TIMER_CLOCK / _wTIMERValue);
            }
            else
                _dwTIMEREventFraction[wIndex] = (_wTIMEREventRate[wIndex] << 16) / (_TIMER_CLOCK / _wTIMERValue);
            if (dwScale) {
                dwCurrent = (_dwTIMEREventFractionCurrent[wIndex] * (dwScale & 0xffff)) >> 16;
                dwCurrent += (_dwTIMEREventFractionCurrent[wIndex] * (dwScale >> 16)) >> 16;
                _dwTIMEREventFractionCurrent[wIndex] = dwCurrent;
            }
        }
    }
    if (_bTIMERInstalled)
        sosTIMERDRVEnable();
    *lpHandle = hEvent;
    return _ERR_NO_ERROR;
}

/** @brief Changes the rate of a callback. */
WORD sosTIMERAlterEventRate(WORD hEvent, WORD wCallRate)
{
    WORD wIndex;

    if (hEvent >= _TIMER_MAX_EVENTS)
        return _ERR_INVALID_HANDLE;
    if (_lpTIMEREvents[hEvent] != _NULL) {
        if (_bTIMERInstalled)
            sosTIMERDRVDisable();
        _wTIMEREventRate[hEvent] = wCallRate;
        if (_TIMER_CLOCK / wCallRate < _wTIMERValue)
            sosTIMERSetRate(_TIMER_CLOCK / wCallRate);
        for (wIndex = 0; wIndex < _TIMER_MAX_EVENTS; wIndex++) {
            if (_lpTIMEREvents[wIndex] != _NULL) {
                if (_wTIMEREventRate[wIndex] == _TIMER_DOS_RATE) {
                    if (_wTIMERValue == _TIMER_SLOWEST)
                        _dwTIMEREventFraction[wIndex] = _TIMER_ONE;
                    else
                        _dwTIMEREventFraction[wIndex] = _TIMER_DOS_HZ / (_TIMER_CLOCK / _wTIMERValue);
                }
                else
                    _dwTIMEREventFraction[wIndex] = (_wTIMEREventRate[wIndex] << 16) / (_TIMER_CLOCK / _wTIMERValue);
                _dwTIMEREventFractionCurrent[wIndex] = 0;
            }
        }
        if (_bTIMERInstalled)
            sosTIMERDRVEnable();
    }
    else
        return _ERR_INVALID_HANDLE;
    return _ERR_NO_ERROR;
}

/** @brief Removes a callback, and slows the timer to what the others need. */
WORD sosTIMERRemoveEvent(WORD hEvent)
{
    WORD wIndex;
    WORD wFastest;

    wFastest = 0;
    _lpTIMEREvents[hEvent] = _NULL;
    for (wIndex = 0; wIndex < _TIMER_MAX_EVENTS; wIndex++) {
        if (_lpTIMEREvents[wIndex] != _NULL) {
            if (_wTIMEREventRate[wIndex] > wFastest && _wTIMEREventRate[wIndex] != _TIMER_DOS_RATE)
                wFastest = _wTIMEREventRate[wIndex];
        }
    }
    if (wFastest)
        sosTIMERSetRate(_TIMER_CLOCK / wFastest);
    else
        sosTIMERSetRate(_TIMER_SLOWEST);
    if (_bTIMERInstalled)
        sosTIMERDRVDisable();
    for (wIndex = 0; wIndex < _TIMER_MAX_EVENTS; wIndex++) {
        if (_lpTIMEREvents[wIndex] != _NULL) {
            if (_wTIMEREventRate[wIndex] == _TIMER_DOS_RATE) {
                if (_wTIMERValue == _TIMER_SLOWEST)
                    _dwTIMEREventFraction[wIndex] = _TIMER_ONE;
                else
                    _dwTIMEREventFraction[wIndex] = _TIMER_DOS_HZ / (_TIMER_CLOCK / _wTIMERValue);
            }
            else
                _dwTIMEREventFraction[wIndex] = (_wTIMEREventRate[wIndex] << 16) / (_TIMER_CLOCK / _wTIMERValue);
            _dwTIMEREventFractionCurrent[wIndex] = 0;
        }
    }
    if (_bTIMERInstalled)
        sosTIMERDRVEnable();
    return _ERR_NO_ERROR;
}

/** @brief Returns the calls a second of a callback. */
WORD sosTIMERGetEventRate(WORD hEvent)
{
    return _wTIMEREventRate[hEvent];
}

/** @brief Sets the count of the timer chip. */
WORD sosTIMERSetRate(WORD wValue)
{
    _wTIMERValue = wValue;
    sosTIMERDRVSetRate(wValue);
    return _ERR_NO_ERROR;
}

/** @brief The timer interrupt: calls every event whose fraction has reached one. */
VOID far sosTIMERHandler(VOID)
{
    _wSOSTimerEntered++;
    for (_wSOSTimerEventIndex = 0; _wSOSTimerEventIndex < _TIMER_MAX_EVENTS; _wSOSTimerEventIndex++) {
        if (_lpTIMEREvents[_wSOSTimerEventIndex] != _NULL) {
            _dwTIMEREventFractionCurrent[_wSOSTimerEventIndex] += _dwTIMEREventFraction[_wSOSTimerEventIndex];
            if (_dwTIMEREventFractionCurrent[_wSOSTimerEventIndex] & _TIMER_ONE) {
                _dwTIMEREventFractionCurrent[_wSOSTimerEventIndex] &= 0xffff;
                if (_bSOSMIDITimerSongHandler[_wSOSTimerEventIndex] != _NO_SONG)
                    _bSOSMIDISongHandle = _bSOSMIDITimerSongHandler[_wSOSTimerEventIndex];
                (*_lpTIMEREvents[_wSOSTimerEventIndex])();
            }
        }
    }
    _wSOSTimerEntered--;
}

/** @brief The event that calls the timer interrupt of DOS. */
VOID far sosTIMEROldHandler(VOID)
{
    sosTIMERDRVRestoreStack();
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGITmr_End(VOID)
{
}
