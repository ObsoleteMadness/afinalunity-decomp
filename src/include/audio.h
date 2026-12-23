/** @file audio.h
 *  @brief Functions of engineer/audio.cpp. */
#ifndef TREK_AUDIO_H
#define TREK_AUDIO_H
#include "types.h"

int audio_channel_find_free(unsigned char force);
void audio_channels_advance(void);
void audio_cue_schedule(int cue_id, int delay_ticks, unsigned char flags);
void audio_cue_stop_speaker(int cue_id);
void audio_delayed_cues_poll(void);
void audio_init_stub(void);
void audio_shutdown_stub(void);
bool audio_speaker_is_busy(int speaker_id);
void audio_speaker_stop(int speaker_id);
void audio_update(void);
void sound_cue_queue(int cue_id, unsigned char flags);

#endif
