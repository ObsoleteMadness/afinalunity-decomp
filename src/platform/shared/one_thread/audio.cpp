/** @file audio.cpp
 *  @brief Feeds the sound card of a platform without threads: the clock calls the mixer, and the host takes its blocks. */
#include "platform/shared/one_thread/host.h"

static int has_card, silent;

/** Without a sound card the sound plays unheard, because movies and speech follow it. */
int audio_open(void)
{
    has_card = host_sound_open();
    silent = !has_card;
    return 1;
}
void audio_close(void)
{
    if (has_card) host_sound_close();
    has_card = silent = 0;
}
int audio_is_silent(void) { return silent; }

void audio_poll(void)
{
    static short out[SOUND_FRAMES * SOUND_CHANNELS];
    while (has_card && host_sound_wants_block()) {
        mixer_play(out, SOUND_FRAMES);
        host_sound_play(out);
    }
}

/* one thread: nobody comes between */
void audio_lock(void) {}
void audio_unlock(void) {}
void input_lock(void) {}
void input_unlock(void) {}
