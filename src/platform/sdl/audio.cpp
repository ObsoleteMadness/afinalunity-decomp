/** @file audio.cpp
 *  @brief The digital sound driver (sos_driver.h) on an SDL audio stream.
 *
 *  SDL asks for data on its own thread; `mix` adds up the voices and calls their callbacks at the end of each block, where the DOS driver
 *  calls them from the timer interrupt. */
#if defined(PLATFORM_SDL)
#include "sdl_platform.h"
#include "sos_driver.h"

namespace {

enum { SAMPLE_RATE = 22050, VOICES = 32, CHANNELS = 2, FULL_VOLUME = 0x7fff, MIX_FRAMES = 256, NO_VOICE = -1 };
enum { SOS_NO_ERROR = 0, SOS_ERROR = 10 };
enum { PAN_LEFT_LIMIT = 0, PAN_CENTRE = 0x8000, PAN_RIGHT_LIMIT = 0xffff };

struct Voice {
    bool active, continued;
    _SOS_START_SAMPLE block;        /**< the block that plays */
    unsigned at;                    /**< bytes of it played */
    unsigned played;                /**< bytes played over all blocks */
    int pan;
};

SDL_Mutex *guard;
SDL_AudioStream *stream;
Voice voices[VOICES];
int master_volume = FULL_VOLUME;

struct Lock {
    Lock() { SDL_LockMutex(guard); }
    ~Lock() { SDL_UnlockMutex(guard); }
};

/** At the end of a block: the callback may give the next one; a looping block without one starts again. */
void end_block(int number) {
    Voice &voice = voices[number];
    bool looping = (voice.block.wSampleFlags & _LOOPING) && voice.block.wLoopCount != 0;
    voice.continued = false;
    if (voice.block.lpCallback) voice.block.lpCallback(0, looping ? _SAMPLE_LOOPING : _SAMPLE_PROCESSED, number);
    if (voice.continued || !voice.active) return;
    if (looping) {
        if (voice.block.wLoopCount != (WORD)-1) voice.block.wLoopCount--;
        voice.at = 0;
        return;
    }
    voice.active = false;
    if (voice.block.lpCallback) voice.block.lpCallback(0, _SAMPLE_DONE, number);
}

void mix_voice(int number, int *sum, int frames) {
    Voice &voice = voices[number];
    for (int i = 0; i < frames && voice.active; i++) {
        bool stereo = voice.block.wChannel == _INTERLEAVED;
        unsigned bytes = stereo ? 4 : 2;
        int turns = 0;
        while (voice.active && voice.at + bytes > voice.block.dwSampleSize) {
            end_block(number);
            if (++turns > 4) return;            /* empty blocks: try again with the next buffer */
        }
        if (!voice.active) return;
        const short *from = (const short *)(voice.block.lpSamplePtr + voice.at);
        int left = from[0], right = stereo ? from[1] : from[0];
        if (voice.block.wSampleFlags & _VOLUME) {
            int volume = std::min<int>(voice.block.wVolume & 0xffff, FULL_VOLUME);
            left = left * volume / FULL_VOLUME;
            right = right * volume / FULL_VOLUME;
        }
        if (voice.block.wSampleFlags & _PANNING) {
            left = left * std::min(PAN_RIGHT_LIMIT - voice.pan, (int)PAN_CENTRE) / PAN_CENTRE;
            right = right * std::min(voice.pan, (int)PAN_CENTRE) / PAN_CENTRE;
        }
        sum[i * CHANNELS] += left;
        sum[i * CHANNELS + 1] += right;
        voice.at += bytes;
        voice.played += bytes;
    }
}

/** Adds up the voices, and lets those that have played a block to its end ask for the next. */
void mix_block(int *sum) {
    Lock lock;
    for (int i = 0; i < VOICES; i++) if (voices[i].active) mix_voice(i, sum, MIX_FRAMES);
}

void SDLCALL mix(void *, SDL_AudioStream *to, int more, int) {
    while (more > 0) {
        int sum[MIX_FRAMES * CHANNELS] = {};
        short out[MIX_FRAMES * CHANNELS];
        if (clock_speed() == 1) mix_block(sum);
        for (int i = 0; i < MIX_FRAMES * CHANNELS; i++) {
            int value = (int)((int64_t)sum[i] * master_volume / FULL_VOLUME);
            out[i] = (short)std::max(-32768, std::min(32767, value));
        }
        SDL_PutAudioStreamData(to, out, sizeof out);
        more -= (int)sizeof out;
    }
}

/** SDL calls the mixer itself: the timer has nothing to do. */
void fill_handler(void) {}

}  // namespace

void audio_lock(void) { if (guard) SDL_LockMutex(guard); }
void audio_unlock(void) { if (guard) SDL_UnlockMutex(guard); }

void audio_play_unheard(uint64_t nanoseconds) {
    const uint64_t block = (uint64_t)MIX_FRAMES * NANOSECONDS / SAMPLE_RATE;
    static uint64_t owed;
    if (!stream) return;
    for (owed += nanoseconds; owed >= block; owed -= block) {
        int sum[MIX_FRAMES * CHANNELS] = {};
        mix_block(sum);
    }
}

/* ---- the driver ---- */

WORD sosDIGIInitSystem(LPSTR, WORD) { if (!guard) guard = SDL_CreateMutex(); return SOS_NO_ERROR; }
WORD sosDIGIUnInitSystem(void) { return SOS_NO_ERROR; }
WORD sosDIGIInitDriver(WORD, _SOS_HARDWARE *, _SOS_INIT_DRIVER *init, LPWORD driver) {
    SDL_AudioSpec spec = {SDL_AUDIO_S16, CHANNELS, SAMPLE_RATE};
    init->lpFillHandler = fill_handler;
    *driver = 0;
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, 0);
    if (!stream) {      /* no sound card: a silent clock keeps the movies going, which follow the sound */
        fprintf(stderr, "No sound: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
        SDL_InitSubSystem(SDL_INIT_AUDIO);
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, 0);
    }
    if (!stream) return SOS_ERROR;
    SDL_ResumeAudioStreamDevice(stream);
    return SOS_NO_ERROR;
}
WORD sosDIGIUnInitDriver(WORD, WORD, WORD) {
    SDL_DestroyAudioStream(stream);
    stream = 0;
    return SOS_NO_ERROR;
}
WORD sosDIGIGetDeviceCaps(WORD, LPSOSDEVICECAPS caps) {
    caps->wBitsPerSample = 16;
    caps->wChannels = CHANNELS;
    return SOS_NO_ERROR;
}
WORD sosDIGILockMemory(void) { return SOS_NO_ERROR; }
WORD sosDIGIUnLockMemory(void) { return SOS_NO_ERROR; }

WORD sosDIGIStartSample(WORD, _SOS_START_SAMPLE *sample) {
    Lock lock;
    for (int i = 0; i < VOICES; i++) {
        Voice &voice = voices[i];
        if (voice.active) continue;
        voice.block = *sample;
        voice.at = voice.played = 0;
        voice.pan = sample->wSampleFlags & _PANNING ? sample->wSamplePanLocation & 0xffff : PAN_CENTRE;
        voice.active = true;
        return i;
    }
    return (WORD)NO_VOICE;
}
WORD sosDIGIContinueSample(WORD, WORD handle, _SOS_START_SAMPLE *sample) {
    if (handle >= VOICES) return SOS_ERROR;
    Lock lock;
    voices[handle].block = *sample;
    voices[handle].at = 0;
    voices[handle].continued = true;
    return SOS_NO_ERROR;
}
WORD sosDIGIStopSample(WORD, WORD handle) {
    if (handle >= VOICES) return SOS_ERROR;
    Lock lock;
    voices[handle].active = false;
    return SOS_NO_ERROR;
}
WORD sosDIGISampleDone(WORD, WORD handle) {
    Lock lock;
    return handle >= VOICES || !voices[handle].active;
}
WORD sosDIGIGetBytesProcessed(WORD, WORD handle) {
    Lock lock;
    return handle < VOICES ? voices[handle].played : 0;
}
WORD sosDIGISetMasterVolume(WORD, WORD volume) {
    master_volume = std::min<int>(volume & 0xffff, FULL_VOLUME);
    return SOS_NO_ERROR;
}
WORD sosDIGISetPanLocation(WORD, WORD handle, WORD location) {
    if (handle >= VOICES) return SOS_ERROR;
    Lock lock;
    voices[handle].pan = location & 0xffff;
    voices[handle].block.wSampleFlags |= _PANNING;
    return SOS_NO_ERROR;
}
#endif
