/** @file audio.cpp
 *  @brief Engineering/bridge audio cue scheduling, channel queuing, and voice management.
 */

#include "platform.h"
#include "audio_channel.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_audio_7515c
#define NOPROTO_audio_751e0
#define NOPROTO_audio_75217
#define NOPROTO_audio_752e0
#define NOPROTO_audio_75451
#define NOPROTO_audio_75682
#define NOPROTO_audio_75693
#define NOPROTO_audio_756a4
#define NOPROTO_audio_75719
#define NOPROTO_audio_759d9
#define NOPROTO_sound_cue_queue
#include "protos_loose.h"
#include "draft_compat.h"

struct AudioListNode {
  void *data;
  AudioListNode *prev;
  AudioListNode *next;
};

struct DelayedAudioCue {
  int play_time;
  int cue_id;
  unsigned char flags;
  unsigned char pad[3];
};

struct QueuedAudioCue {
  unsigned int flags;
  int cue_id;
  int expire_time;
};

struct AudioCueDef {
  int speaker_id;
  char *filename;
  void *preloaded_sample;
  int cooldown_until;
  int reserved;
};

/** Master flag: non-zero when the sound driver is up and cues may be scheduled. DOS 0x189558 (DAT_00189558). */
#define g_audio_enabled    (DAT_00189558)
/** Head of the list of DelayedAudioCue nodes waiting for their play_time. DOS 0x210d4c (DAT_00210d4c). */
#define g_delayed_cues     (*(AudioListNode **)&DAT_00210d4c)
/** Total cues sitting in the per-channel "chain" queues; 0 lets the per-frame update skip them. DOS 0x210d50 (DAT_00210d50). */
#define g_queued_cue_count (DAT_00210d50)
/** Index (0..2) of the channel whose speech new queued cues chain onto; <0 or >=3 = none. DOS 0x164be0 (DAT_00164be0). */
#define g_current_channel  (*(int *)&DAT_00164be0)
/** The 3 voice channels (sample, speaker, state, start time, chained queue). DOS 0x164be4 (DAT_00164be4). */
#define g_audio_channels   ((AudioChannel *)&DAT_00164be4)
/** Per-speaker volume passed to sounds_226b0 before playback. DOS 0x164c20 (DAT_00164c20). */
#define g_speaker_vols     ((int *)&DAT_00164c20)
/** Cue table, 0x84 entries of AudioCueDef (speaker, wav name, preload, cooldown). DOS 0x164c4c (DAT_00164c4c). */
#define g_audio_cues       ((AudioCueDef *)&DAT_00164c4c)
/** Current sound volume used for streamed cues (also read via adminmnu_get_dat_102ac4). DOS 0x102ac4 (DAT_00102ac4).
 *  Lives in the admin-menu/sound-settings area, not engineering audio proper. */
#define g_sound_volume     (DAT_00102ac4)

#define COMBAT_IS_PAUSED() \
  (((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x28) & 0x80) != 0) ? 1 : 0)

undefined4 *sound_play_sample(int, char *, unsigned char, int, int);

void audio_7515c(int cue_id, int delay_ticks, unsigned char flags);
void audio_751e0(int cue_id);
void audio_75217(int speaker_id);
void audio_752e0(void);
void sound_cue_queue(int cue_id, unsigned char flags);
void audio_75451(void);
void audio_75682(void);
void audio_75693(void);
void audio_756a4(void);
int audio_75719(unsigned char force);
unsigned char audio_759d9(int speaker_id);

/** @brief Schedule an audio cue to play after a delay in game clock ticks.
 *  @note [asm] DOS VA 0x7515c, 132 bytes. */
void audio_7515c(int cue_id, int delay_ticks, unsigned char flags)
{
  DelayedAudioCue *cue;

  if (g_audio_enabled) {
    if (cue_id >= 0 && cue_id <= 0x83) {
      cue = (DelayedAudioCue *)_ncalloc(sizeof(DelayedAudioCue), "delay", "..\\engineer\\audio.cpp", 0x2b8);
      cue->cue_id = cue_id;
      cue->play_time = delay_ticks + g_game_clock;
      cue->flags = flags;
      g_delayed_cues = (AudioListNode *)lists_append(g_delayed_cues, cue);
    }
  }
}

/** @brief Stop any active or queued audio belonging to the speaker of the given cue.
 *  @note [asm] DOS VA 0x751e0, 55 bytes. */
void audio_751e0(int cue_id)
{
  AudioCueDef *cue;

  if (g_audio_enabled) {
    cue = &g_audio_cues[cue_id];
    audio_75217(cue->speaker_id);
  }
}

/** @brief Stop and clear all channels currently assigned to a given speaker ID.
 *  @note [asm] DOS VA 0x75217, 201 bytes. */
void audio_75217(int speaker_id)
{
  unsigned int ch;

  if (g_audio_enabled) {
    for (ch = 0; ch < 3; ch++) {
      if (g_audio_channels[ch].sample != 0 && g_audio_channels[ch].speaker_id == speaker_id) {
        if (g_audio_channels[ch].state == 2 || g_audio_channels[ch].state == 5) {
          sound_free_sample(g_audio_channels[ch].sample);
        }
        g_audio_channels[ch].sample = 0;
        if (g_audio_channels[ch].queue != 0) {
          lists_for_each(g_audio_channels[ch].queue, sprite_free);
        }
        g_audio_channels[ch].queue = 0;
      }
    }
  }
}

/** @brief Poll the delayed audio cue list and trigger any cues whose time has elapsed.
 *  @note [asm] DOS VA 0x752e0, 163 bytes. */
void audio_752e0(void)
{
  DelayedAudioCue *cue;
  AudioListNode *node;

  for (node = g_delayed_cues; node != 0; node = node->next) {
  retry:
    cue = (DelayedAudioCue *)node->data;
    if (cue->play_time < (int)g_game_clock) {
      sound_cue_play(cue->cue_id, cue->flags);
      node = node->next;
      g_delayed_cues = (AudioListNode *)lists_find_prev(g_delayed_cues, cue);
      sprite_free(cue, "..\\engineer\\audio.cpp", 0x31a);
      if (node != 0) goto retry;
      break;
    }
  }
}

/** @brief Queue an audio cue on the active channel, or play it immediately if no channel is active.
 *  @note [asm] DOS VA 0x75383, 206 bytes. */
void sound_cue_queue(int cue_id, unsigned char flags)
{
  QueuedAudioCue *cue;
  int unused = 0;

  if (g_audio_enabled) {
    if (cue_id >= 0 && cue_id <= 0x83) {
      if (g_current_channel < 0 || g_current_channel >= 3) {
        sound_cue_play(cue_id, flags);
      } else {
        g_queued_cue_count++;
        cue = (QueuedAudioCue *)_ncalloc(sizeof(QueuedAudioCue), "chain", "..\\engineer\\audio.cpp", 0x340);
        cue->flags = flags;
        cue->cue_id = cue_id;
        cue->expire_time = g_game_clock + 0x5af;
        g_audio_channels[g_current_channel].queue = (AudioListNode *)lists_append(g_audio_channels[g_current_channel].queue, cue);
      }
    }
  }
}

/** @brief Advance queued audio cues across all 3 channels when a channel finishes playing.
 *  @note [asm] DOS VA 0x75451, 561 bytes. */
void audio_75451(void)
{
  AudioCueDef *def;
  QueuedAudioCue *cue;
  int ch;
  int speaker_id;

  for (ch = 0; ch < 3; ch++) {
    if (g_audio_channels[ch].queue != 0) {
      if (g_audio_channels[ch].sample != 0) {
        if (sound_is_playing(g_audio_channels[ch].sample)) continue;
        if (g_audio_channels[ch].state == 2 || g_audio_channels[ch].state == 5) {
          sound_free_sample(g_audio_channels[ch].sample);
        }
      }
      g_audio_channels[ch].sample = 0;
      g_audio_channels[ch].speaker_id = -1;
      g_audio_channels[ch].state = -1;
      if (g_audio_channels[ch].queue != 0) {
        cue = (QueuedAudioCue *)g_audio_channels[ch].queue->data;
        g_audio_channels[ch].queue = (AudioListNode *)lists_find_prev(g_audio_channels[ch].queue, cue);
        g_queued_cue_count--;
        def = &g_audio_cues[cue->cue_id];
        speaker_id = g_audio_cues[cue->cue_id].speaker_id;
        sprite_free(cue, "..\\engineer\\audio.cpp", 0x381);
        if (def->cooldown_until <= (int)g_game_clock) {
          if (!audio_759d9(def->speaker_id)) {
            if (def->preloaded_sample != 0) {
              sounds_226b0(def->preloaded_sample, g_speaker_vols[speaker_id]);
              sounds_play_sample(def->preloaded_sample, adminmnu_get_dat_102ac4());
              g_audio_channels[ch].sample = def->preloaded_sample;
              g_audio_channels[ch].state = 1;
            } else {
              sounds_226b0(0, g_speaker_vols[speaker_id]);
              g_audio_channels[ch].sample = sound_play_sample(0, def->filename, (unsigned char)0, 0, g_sound_volume);
              g_audio_channels[ch].state = 2;
            }
            g_audio_channels[ch].speaker_id = speaker_id;
            g_audio_channels[ch].start_time = g_game_clock;
            def->cooldown_until = g_game_clock + 0x5af;
          }
        }
      }
    }
  }
}

/** @brief No-op audio lifecycle stub.
 *  @note [asm] DOS VA 0x75682, 17 bytes. */
void audio_75682(void)
{
}

/** @brief No-op audio lifecycle stub.
 *  @note [asm] DOS VA 0x75693, 17 bytes. */
void audio_75693(void)
{
}

/** @brief Per-frame audio update: services sound driver, channel queues, and delayed cues.
 *  @note Mac TrekGame.ppc: 0x121ac8.
 *  @note [asm] DOS VA 0x756a4, 117 bytes. */
void audio_756a4(void)
{
  if (g_audio_enabled) {
    sounds_sound_confused();
    if (g_Combat_211380 != (Combat *)0) {
      if (*(int *)&g_Combat_211380->field_0xc != 0) {
        if (COMBAT_IS_PAUSED()) {
          return;
        }
      }
    }
    if (g_queued_cue_count != 0) {
      audio_75451();
    }
    if (g_delayed_cues != 0) {
      audio_752e0();
    }
  }
}

/** @brief Find a free audio channel, optionally evicting the most recently started non-queued channel.
 *  @note [asm] DOS VA 0x75719, 704 bytes. */
int audio_75719(unsigned char force)
{
  int ch;

  for (ch = 0; ch < 3; ch++) {
    if (g_audio_channels[ch].sample != 0) {
      if (!sound_is_playing(g_audio_channels[ch].sample)) {
        if (g_audio_channels[ch].queue != 0) continue;
        if (g_audio_channels[ch].state == 2 || g_audio_channels[ch].state == 5) {
          sound_free_sample(g_audio_channels[ch].sample);
        }
        g_audio_channels[ch].sample = 0;
        g_audio_channels[ch].speaker_id = -1;
        g_audio_channels[ch].state = -1;
        return ch;
      }
    } else {
      g_audio_channels[ch].speaker_id = -1;
      g_audio_channels[ch].state = -1;
      if (g_audio_channels[ch].queue != 0) {
        lists_for_each(g_audio_channels[ch].queue, sprite_free);
      }
      g_audio_channels[ch].queue = 0;
      return ch;
    }
  }
  if (force) {
    int best_ch;
    unsigned int best_age;

    best_age = 0xffffffff;
    best_ch = -1;
    for (ch = 0; ch < 3; ch++) {
      if (g_audio_channels[ch].sample != 0 && g_audio_channels[ch].queue == 0) {
        unsigned int age = g_game_clock - g_audio_channels[ch].start_time;
        if (age < best_age) {
          best_age = age;
          best_ch = ch;
        }
      }
    }
    if (best_ch == -1) {
      best_ch = 0;
    }
    if (g_audio_channels[best_ch].state == 2 || g_audio_channels[best_ch].state == 5) {
      sound_free_sample(g_audio_channels[best_ch].sample);
      g_audio_channels[best_ch].sample = 0;
    }
    if (g_audio_channels[best_ch].state == 1 || g_audio_channels[best_ch].state == 4) {
      sounds_tried_stop_null(g_audio_channels[best_ch].sample);
      g_audio_channels[best_ch].sample = 0;
    }
    if (g_audio_channels[best_ch].queue != 0) {
      lists_for_each(g_audio_channels[best_ch].queue, sprite_free);
      g_audio_channels[best_ch].queue = 0;
    }
    if (g_audio_channels[best_ch].state == 2 || g_audio_channels[best_ch].state == 5) {
      if (g_audio_channels[best_ch].sample != 0) {
        sound_free_sample(g_audio_channels[best_ch].sample);
      }
    }
    g_audio_channels[best_ch].speaker_id = -1;
    g_audio_channels[best_ch].state = -1;
    g_audio_channels[best_ch].sample = 0;
    return best_ch;
  }
  return -1;
}

/** @brief Check whether a given speaker is suppressed or already speaking on an active channel.
 *  @note [asm] DOS VA 0x759d9, 245 bytes. */
unsigned char audio_759d9(int speaker_id)
{
  unsigned int ch;

  if (speaker_id == 8) {
    return 0;
  }
  if (g_Combat_211380 == (Combat *)0 || *(int *)&g_Combat_211380->field_0xc == 0) {
    return 0;
  }
  if (COMBAT_IS_PAUSED() || *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0) {
    return 1;
  }
  if (speaker_id == 7 && (ch = damage_6f508(0)) == 0) {
    return 1;
  }
  for (ch = 0; ch < 3; ch++) {
    if (g_audio_channels[ch].sample != 0 &&
        sound_is_playing(g_audio_channels[ch].sample) &&
        g_audio_channels[ch].speaker_id == speaker_id) {
      return 1;
    }
  }
  return 0;
}
