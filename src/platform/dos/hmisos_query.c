/** @file hmisos_query.c
 *  @brief HMI SOS digital driver: reading and changing a playing sample (volume, channel, pan, pitch, loops).
 *  @cflags -5s -od -s
 *
 *  DOS VA 0xb4f5b-0xb55b7: HMI's SOSCNTL.C, reconstructed from the binary with HMI's own structures (include/hmi/sos.h).
 *  MS-DOS target only: the SDL target implements these entry points in its platform layer. */
#include "hmi/sos.h"

/** Marks the start of the code that is locked in memory. */
VOID sosDIGICntl_Start(VOID)
{
}

/** @brief Returns how far the driver's DMA buffer has been filled. */
WORD sosDIGIGetDMAPosition(WORD hDriver)
{
    WORD wUnused;

    return *_lpSOSDMAFillCount[hDriver];
}

/** @brief Sets the volume of a playing sample.  @return the value before, 0 when the sample is not playing */
WORD sosDIGISetSampleVolume(WORD hDriver, WORD hSample, WORD wValue)
{
    WORD wOld;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE) {
        wOld = _lpSOSSampleList[hDriver][hSample]->sampleVolume;
        _lpSOSSampleList[hDriver][hSample]->sampleVolume = wValue;
    }
    else
        return 0;
    return wOld;
}

/** @brief Returns the volume of a playing sample, 0 when it is not playing. */
WORD sosDIGIGetSampleVolume(WORD hDriver, WORD hSample)
{
    WORD wValue;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
        wValue = _lpSOSSampleList[hDriver][hSample]->sampleVolume;
    else
        return 0;
    return wValue;
}

/** @brief Sets the channel (left, right, centre) of a playing sample.  @return the value before, 0 when the sample is not playing */
WORD sosDIGISetChannel(WORD hDriver, WORD hSample, WORD wValue)
{
    WORD wOld;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE) {
        wOld = _lpSOSSampleList[hDriver][hSample]->sampleChannel;
        _lpSOSSampleList[hDriver][hSample]->sampleChannel = wValue;
    }
    else
        return 0;
    return wOld;
}

/** @brief Returns the channel (left, right, centre) of a playing sample, 0 when it is not playing. */
WORD sosDIGIGetChannel(WORD hDriver, WORD hSample)
{
    WORD wValue;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
        wValue = _lpSOSSampleList[hDriver][hSample]->sampleChannel;
    else
        return 0;
    return wValue;
}

/** @brief Returns the number of bytes played of a playing sample, 0 when it is not playing. */
WORD sosDIGIGetBytesProcessed(WORD hDriver, WORD hSample)
{
    WORD wValue;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
        wValue = _lpSOSSampleList[hDriver][hSample]->sampleTotalBytes;
    else
        return 0;
    return wValue;
}

/** @brief Returns the loops left of a playing sample, 0 when it is not playing. */
WORD sosDIGIGetLoopCount(WORD hDriver, WORD hSample)
{
    WORD wValue;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
        wValue = _lpSOSSampleList[hDriver][hSample]->sampleLoopCount;
    else
        return 0;
    return wValue;
}

/** @brief Sets the pan position of a playing sample.  @return the value before, 0 when the sample is not playing */
WORD sosDIGISetPanLocation(WORD hDriver, WORD hSample, WORD wValue)
{
    WORD wOld;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE) {
        wOld = _lpSOSSampleList[hDriver][hSample]->samplePanLocation;
        _lpSOSSampleList[hDriver][hSample]->samplePanLocation = wValue;
    }
    else
        return 0;
    return wOld;
}

/** @brief Returns the pan position of a playing sample, 0 when it is not playing. */
WORD sosDIGIGetPanLocation(WORD hDriver, WORD hSample)
{
    WORD wValue;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
        wValue = _lpSOSSampleList[hDriver][hSample]->samplePanLocation;
    else
        return 0;
    return wValue;
}

/** @brief Sets the pan speed of a playing sample.  @return the value before, 0 when the sample is not playing */
WORD sosDIGISetPanSpeed(WORD hDriver, WORD hSample, WORD wValue)
{
    WORD wOld;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE) {
        wOld = _lpSOSSampleList[hDriver][hSample]->samplePanSpeed;
        _lpSOSSampleList[hDriver][hSample]->samplePanSpeed = wValue;
    }
    else
        return 0;
    return wOld;
}

/** @brief Returns the pan speed of a playing sample, 0 when it is not playing. */
WORD sosDIGIGetPanSpeed(WORD hDriver, WORD hSample)
{
    WORD wValue;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
        wValue = _lpSOSSampleList[hDriver][hSample]->samplePanSpeed;
    else
        return 0;
    return wValue;
}

/** @brief Sets the pitch step (16.16) of a playing sample.  @return the value before, 0 when the sample is not playing */
DWORD sosDIGISetPitch(WORD hDriver, WORD hSample, DWORD wValue)
{
    DWORD wOld;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE) {
        wOld = _lpSOSSampleList[hDriver][hSample]->samplePitchAdd;
        _lpSOSSampleList[hDriver][hSample]->samplePitchAdd = wValue;
    }
    else
        return 0;
    return wOld;
}

/** @brief Returns the pitch step (16.16) of a playing sample, 0 when it is not playing. */
DWORD sosDIGIGetPitch(WORD hDriver, WORD hSample)
{
    DWORD wValue;

    if (_lpSOSSampleList[hDriver][hSample]->sampleFlags & _ACTIVE)
        wValue = _lpSOSSampleList[hDriver][hSample]->samplePitchAdd;
    else
        return 0;
    return wValue;
}

/** @brief Returns the id the caller gave a sample. */
WORD sosDIGIGetSampleID(WORD hDriver, WORD hSample)
{
    return _lpSOSSampleList[hDriver][hSample]->sampleID;
}

/** @brief Finds the sample with an id.  @return its handle, or -1 */
WORD sosDIGIGetSampleHandle(WORD hDriver, WORD wID)
{
    WORD hSample;

    for (hSample = 0; hSample < _MAX_VOICES; hSample++) {
        if (_lpSOSSampleList[hDriver][hSample]->sampleID == wID)
            return hSample;
    }
    return (WORD)-1;
}

/** @brief Sets the volume of the whole driver, in the word after its fill count. */
WORD sosDIGISetMasterVolume(WORD hDriver, WORD wVolume)
{
    *(short far *)(_lpSOSDMAFillCount[hDriver] + 1) = wVolume;
    return _ERR_NO_ERROR;
}

/** Marks the end of the code that is locked in memory. */
VOID sosDIGICntl_End(VOID)
{
}
