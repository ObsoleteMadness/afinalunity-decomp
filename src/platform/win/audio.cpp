/** @file audio.cpp
 *  @brief The digital sound driver (platform/sdl/sos_driver.h) of the Windows builds.  The mixer is that of platform/sdl/audio.cpp; the
 *  clock calls it, and host.cpp hands its blocks to the sound card. */
#if defined(PLATFORM_WIN) || defined(PLATFORM_SCUMMVM)
#include <string.h>
#include "host.h"
#include "platform/sdl/sos_driver.h"

enum { VOICES = 32, CHANNELS = 2, FULL_VOLUME = 0x7fff, PAN_CENTRE = 0x8000, PAN_RIGHT_LIMIT = 0xffff };
enum { SOS_NO_ERROR = 0, SOS_ERROR = 10, NO_VOICE = -1, MOST_EMPTY_BLOCKS = 4, MIX_FRAMES = 256 };

struct Voice {
    int active, continued;
    _SOS_START_SAMPLE block;        /**< the block that plays */
    unsigned at;                    /**< bytes of it played */
    unsigned played;                /**< bytes played over all blocks */
    int pan;
};

static Voice voices[VOICES];
static int master_volume = FULL_VOLUME, opened, has_card;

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
            left = (left * (least(PAN_RIGHT_LIMIT - voice->pan, PAN_CENTRE) >> 1)) / (PAN_CENTRE >> 1);
            right = (right * (least(voice->pan, PAN_CENTRE) >> 1)) / (PAN_CENTRE >> 1);
        }
        sum[i * CHANNELS] += left;
        sum[i * CHANNELS + 1] += right;
        voice->at += bytes;
        voice->played += bytes;
    }
}

/** Adds up the voices, and lets those that have played a block to its end ask for the next. */
static void mix_block(int *sum, int frames)
{
    memset(sum, 0, frames * CHANNELS * sizeof *sum);
    for (int i = 0; i < VOICES; i++) if (voices[i].active) mix_voice(i, sum, frames);
}

void audio_poll(void)
{
    static int sum[SOUND_FRAMES * CHANNELS];
    static short out[SOUND_FRAMES * CHANNELS];
    while (has_card && host_sound_wants_block()) {
        mix_block(sum, SOUND_FRAMES);
        for (int i = 0; i < SOUND_FRAMES * CHANNELS; i++) {
            int value = (sum[i] >> 4) * (master_volume >> 3) >> 8;      /* 32 loud voices fit in an int */
            out[i] = (short)(value < -32768 ? -32768 : value > 32767 ? 32767 : value);
        }
        host_sound_play(out);
    }
}

int audio_is_silent(void) { return opened && !has_card; }

void audio_play_unheard(double milliseconds)
{
    static int sum[MIX_FRAMES * CHANNELS];
    static double owed;
    const double block = MIX_FRAMES * 1000.0 / SOUND_RATE;
    if (!opened) return;
    for (owed += milliseconds; owed >= block; owed -= block) mix_block(sum, MIX_FRAMES);
}

/* ---- the driver ---- */

static void fill_handler(void) {}

WORD sosDIGIInitSystem(LPSTR, WORD) { return SOS_NO_ERROR; }
WORD sosDIGIUnInitSystem(void) { return SOS_NO_ERROR; }
/** Without a sound card the sound plays unheard, because movies and speech follow it. */
WORD sosDIGIInitDriver(WORD, _SOS_HARDWARE *, _SOS_INIT_DRIVER *init, LPWORD driver)
{
    init->lpFillHandler = fill_handler;
    *driver = 0;
    has_card = host_sound_open();
    opened = 1;
    return SOS_NO_ERROR;
}
WORD sosDIGIUnInitDriver(WORD, WORD, WORD)
{
    if (has_card) host_sound_close();
    has_card = opened = 0;
    return SOS_NO_ERROR;
}
WORD sosDIGIGetDeviceCaps(WORD, LPSOSDEVICECAPS caps)
{
    caps->wBitsPerSample = 16;
    caps->wChannels = CHANNELS;
    return SOS_NO_ERROR;
}
WORD sosDIGILockMemory(void) { return SOS_NO_ERROR; }
WORD sosDIGIUnLockMemory(void) { return SOS_NO_ERROR; }

WORD sosDIGIStartSample(WORD, _SOS_START_SAMPLE *sample)
{
    for (int i = 0; i < VOICES; i++) {
        Voice *voice = &voices[i];
        if (voice->active) continue;
        voice->block = *sample;
        voice->at = voice->played = 0;
        voice->pan = sample->wSampleFlags & _PANNING ? sample->wSamplePanLocation & 0xffff : PAN_CENTRE;
        voice->active = 1;
        return i;
    }
    return (WORD)NO_VOICE;
}
WORD sosDIGIContinueSample(WORD, WORD handle, _SOS_START_SAMPLE *sample)
{
    if (handle >= VOICES) return SOS_ERROR;
    voices[handle].block = *sample;
    voices[handle].at = 0;
    voices[handle].continued = 1;
    return SOS_NO_ERROR;
}
WORD sosDIGIStopSample(WORD, WORD handle)
{
    if (handle >= VOICES) return SOS_ERROR;
    voices[handle].active = 0;
    return SOS_NO_ERROR;
}
WORD sosDIGISampleDone(WORD, WORD handle)
{
    clock_poll();
    return handle >= VOICES || !voices[handle].active;
}
WORD sosDIGIGetBytesProcessed(WORD, WORD handle)
{
    clock_poll();
    return handle < VOICES ? voices[handle].played : 0;
}
WORD sosDIGISetMasterVolume(WORD, WORD volume)
{
    master_volume = least(volume & 0xffff, FULL_VOLUME);
    return SOS_NO_ERROR;
}
WORD sosDIGISetPanLocation(WORD, WORD handle, WORD location)
{
    if (handle >= VOICES) return SOS_ERROR;
    voices[handle].pan = location & 0xffff;
    voices[handle].block.wSampleFlags |= _PANNING;
    return SOS_NO_ERROR;
}
#endif
