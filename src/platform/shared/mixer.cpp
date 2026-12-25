/** @file audio.cpp
 *  @brief The digital sound driver (sos_driver.h): it adds up the voices and calls their callbacks at the end of each block, where the DOS
 *  driver calls them from the timer interrupt.  The platform opens the sound card and asks for the samples (layer.h). */
#include <string.h>
#include "platform/shared/layer.h"
#include "platform/shared/sos_driver.h"

enum { VOICES = 32, FULL_VOLUME = 0x7fff, PAN_CENTRE = 0x8000, PAN_RIGHT_LIMIT = 0xffff };
enum { SOS_NO_ERROR = 0, SOS_ERROR = 10, NO_VOICE = -1, MOST_EMPTY_BLOCKS = 4, UNHEARD_FRAMES = 256 };

struct Voice {
    int active, continued;
    _SOS_START_SAMPLE block;        /**< the block that plays */
    unsigned at;                    /**< bytes of it played */
    unsigned played;                /**< bytes played over all blocks */
    int pan;
};

static Voice voices[VOICES];
static int master_volume = FULL_VOLUME, opened;

static int least(int a, int b) { return a < b ? a : b; }

/** At the end of a block: the callback may give the next one; a looping block without one starts again. */
static void end_block(int number)
{
    Voice *voice = &voices[number];
    int looping = (voice->block.wSampleFlags & _LOOPING) && voice->block.wLoopCount != 0;
    voice->continued = 0;
    if (voice->block.lpCallback) voice->block.lpCallback(0, looping ? _SAMPLE_LOOPING : _SAMPLE_PROCESSED, number);
    if (voice->continued || !voice->active) return;
    if (looping) {
        if (voice->block.wLoopCount != (WORD)-1) voice->block.wLoopCount--;
        voice->at = 0;
        return;
    }
    voice->active = 0;
    if (voice->block.lpCallback) voice->block.lpCallback(0, _SAMPLE_DONE, number);
}

static void mix_voice(int number, int *sum, int frames)
{
    Voice *voice = &voices[number];
    for (int i = 0; i < frames && voice->active; i++) {
        int stereo = voice->block.wChannel == _INTERLEAVED, turns = 0;
        unsigned bytes = stereo ? 4 : 2;
        while (voice->active && voice->at + bytes > voice->block.dwSampleSize) {
            end_block(number);
            if (++turns > MOST_EMPTY_BLOCKS) return;            /* empty blocks: try again with the next buffer */
        }
        if (!voice->active) return;
        const short *from = (const short *)(voice->block.lpSamplePtr + voice->at);
        int left = from[0], right = stereo ? from[1] : from[0];
        if (voice->block.wSampleFlags & _VOLUME) {
            int volume = least(voice->block.wVolume & 0xffff, FULL_VOLUME);
            left = left * volume / FULL_VOLUME;
            right = right * volume / FULL_VOLUME;
        }
        if (voice->block.wSampleFlags & _PANNING) {
            left = left * least(PAN_RIGHT_LIMIT - voice->pan, PAN_CENTRE) / PAN_CENTRE;
            right = right * least(voice->pan, PAN_CENTRE) / PAN_CENTRE;
        }
        sum[i * SOUND_CHANNELS] += left;
        sum[i * SOUND_CHANNELS + 1] += right;
        voice->at += bytes;
        voice->played += bytes;
    }
}

/** At the volume of all voices.  In two steps, because 32 loud voices times the volume do not fit in an int. */
static short sample_of(int sum)
{
    int value = sum;
    if (master_volume != FULL_VOLUME) value = sum / FULL_VOLUME * master_volume + sum % FULL_VOLUME * master_volume / FULL_VOLUME;
    return (short)(value < -32768 ? -32768 : value > 32767 ? 32767 : value);
}

void mixer_play(short *out, int frames)
{
    int sum[MIXER_MOST_FRAMES * SOUND_CHANNELS], number, i;
    memset(sum, 0, frames * SOUND_CHANNELS * sizeof sum[0]);
    audio_lock();
    for (number = 0; number < VOICES; number++) if (voices[number].active) mix_voice(number, sum, frames);
    audio_unlock();
    if (out) for (i = 0; i < frames * SOUND_CHANNELS; i++) out[i] = sample_of(sum[i]);
}

void mixer_play_unheard(double milliseconds)
{
    static double owed;
    const double block = UNHEARD_FRAMES * 1000.0 / SOUND_RATE;
    if (!opened) return;
    for (owed += milliseconds; owed >= block; owed -= block) mixer_play(0, UNHEARD_FRAMES);
}

/* ---- the driver ---- */

/** The platform calls the mixer itself: the timer has nothing to do. */
static void fill_handler(void) {}

WORD sosDIGIInitSystem(LPSTR, WORD) { return SOS_NO_ERROR; }
WORD sosDIGIUnInitSystem(void) { return SOS_NO_ERROR; }
WORD sosDIGIInitDriver(WORD, _SOS_HARDWARE *, _SOS_INIT_DRIVER *init, LPWORD driver)
{
    init->lpFillHandler = fill_handler;
    *driver = 0;
    opened = audio_open();
    return opened ? SOS_NO_ERROR : SOS_ERROR;
}
WORD sosDIGIUnInitDriver(WORD, WORD, WORD)
{
    audio_close();
    opened = 0;
    return SOS_NO_ERROR;
}
WORD sosDIGIGetDeviceCaps(WORD, LPSOSDEVICECAPS caps)
{
    caps->wBitsPerSample = 16;
    caps->wChannels = SOUND_CHANNELS;
    return SOS_NO_ERROR;
}
WORD sosDIGILockMemory(void) { return SOS_NO_ERROR; }
WORD sosDIGIUnLockMemory(void) { return SOS_NO_ERROR; }

WORD sosDIGIStartSample(WORD, _SOS_START_SAMPLE *sample)
{
    int number;
    audio_lock();
    for (number = 0; number < VOICES && voices[number].active; number++) {}
    if (number < VOICES) {
        Voice *voice = &voices[number];
        voice->block = *sample;
        voice->at = voice->played = 0;
        voice->pan = sample->wSampleFlags & _PANNING ? sample->wSamplePanLocation & 0xffff : PAN_CENTRE;
        voice->active = 1;
    }
    audio_unlock();
    return number < VOICES ? (WORD)number : (WORD)NO_VOICE;
}
WORD sosDIGIContinueSample(WORD, WORD handle, _SOS_START_SAMPLE *sample)
{
    if (handle >= VOICES) return SOS_ERROR;
    audio_lock();
    voices[handle].block = *sample;
    voices[handle].at = 0;
    voices[handle].continued = 1;
    audio_unlock();
    return SOS_NO_ERROR;
}
WORD sosDIGIStopSample(WORD, WORD handle)
{
    if (handle >= VOICES) return SOS_ERROR;
    audio_lock();
    voices[handle].active = 0;
    audio_unlock();
    return SOS_NO_ERROR;
}
WORD sosDIGISampleDone(WORD, WORD handle)
{
    int done;
    clock_poll();
    audio_lock();
    done = handle >= VOICES || !voices[handle].active;
    audio_unlock();
    return done;
}
WORD sosDIGIGetBytesProcessed(WORD, WORD handle)
{
    unsigned played;
    clock_poll();
    audio_lock();
    played = handle < VOICES ? voices[handle].played : 0;
    audio_unlock();
    return played;
}
WORD sosDIGISetMasterVolume(WORD, WORD volume)
{
    master_volume = least(volume & 0xffff, FULL_VOLUME);
    return SOS_NO_ERROR;
}
WORD sosDIGISetPanLocation(WORD, WORD handle, WORD location)
{
    if (handle >= VOICES) return SOS_ERROR;
    audio_lock();
    voices[handle].pan = location & 0xffff;
    voices[handle].block.wSampleFlags |= _PANNING;
    audio_unlock();
    return SOS_NO_ERROR;
}
