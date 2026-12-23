/** @file sounds.h
 *  @brief Functions of lib/sounds.cpp, lib/sounds_opt.cpp. */
#ifndef TREK_SOUNDS_H
#define TREK_SOUNDS_H
#include "types.h"

/** sounds_enable_ambient. */
enum { AMBIENT_OFF = 0, AMBIENT_ON = 1 };

/** sounds_fade: which way, and what. */
enum { FADE_IN = 1, FADE_OUT = 2 };

enum { FADE_SOUND = 1, FADE_SCREEN = 2 };

/** The sound system's full volume. */
#define FULL_VOLUME 0x7fff

/** How loud the background tracks play: half of the sound system's full volume 0x7fff. */
#define AMBIENT_VOLUME 0x3fff

struct AudioSample;

void sound_free_sample(AudioSample *handle);
char sound_is_playing(AudioSample *handle);
AudioSample *sound_load_sample(char *filename, char decode, signed char loop);
char *sound_name(AudioSample *sample);
AudioSample *sound_open_stream(int cue, char *name, signed char loop, int loop_offset, int volume);
void sound_play(AudioSample *handle, int volume);
void sound_set_pan(AudioSample *handle, uint pan);
void sound_stop(AudioSample *handle);
char sounds_ambient_playing(void);
void sounds_enable_ambient(char enable);
void sounds_fade(int direction, uint what);
int sounds_fade_palette_step(void);
void sounds_fade_volume_step(void);
int sounds_fill_playback_buffer(AudioSample *sample);
char sounds_format_of_name(char *name);
int sounds_init(void);
void sounds_load_ambient_track(char *filename, char repeat, int loop_offset, int volume);
void sounds_lock_streamer(void);
void sounds_lock_timer(void);
void sounds_play_cue_blocking(int cue);
AudioSample *sounds_play_sprite_sound(int *chunk, int size, char *name);
bool sounds_savegame_exists(const char *filename);
void sounds_service(void);
void sounds_set_master_volume(int volume);
void sounds_shutdown(void);
void sounds_start_stream(AudioSample *sample, char state);
void sounds_timer_tick(void);
void sounds_timer_tick_end(void);
void sounds_unlock_streamer(void);
void sounds_unlock_timer(void);

#endif
