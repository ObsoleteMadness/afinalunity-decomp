/** @file audio.cpp
 *  @brief The sound card as an SDL audio stream.  SDL asks for data on its own thread, and platform/shared/mixer.cpp makes it. */
#include "sdl_platform.h"

namespace {

enum { MIX_FRAMES = 256 };

SDL_Mutex *guard;
SDL_AudioStream *stream;

void SDLCALL mix(void *, SDL_AudioStream *to, int more, int) {
    while (more > 0) {
        short out[MIX_FRAMES * SOUND_CHANNELS] = {};
        if (clock_speed() == 1) mixer_play(out, MIX_FRAMES);        /* else the clock plays the sound, unheard */
        SDL_PutAudioStreamData(to, out, sizeof out);
        more -= (int)sizeof out;
    }
}

}  // namespace

void audio_lock(void) { if (guard) SDL_LockMutex(guard); }
void audio_unlock(void) { if (guard) SDL_UnlockMutex(guard); }

int audio_open(void) {
    SDL_AudioSpec spec = {SDL_AUDIO_S16, SOUND_CHANNELS, SOUND_RATE};
    if (!guard) guard = SDL_CreateMutex();
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, 0);
    if (!stream) {      /* no sound card: a silent clock keeps the movies going, which follow the sound */
        fprintf(stderr, "No sound: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
        SDL_InitSubSystem(SDL_INIT_AUDIO);
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, 0);
    }
    if (!stream) return 0;
    SDL_ResumeAudioStreamDevice(stream);
    return 1;
}
void audio_close(void) {
    SDL_DestroyAudioStream(stream);
    stream = 0;
}
