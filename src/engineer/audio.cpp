/** @file audio.cpp
 *  @brief Engineering/bridge audio cue scheduling, channel queuing, and voice management.
 */

#include "platform.h"
#include "codes.h"
#include "audio_channel.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "audio.h"
#include "damage.h"
#include "diff.h"
#include "sounds.h"
#include "units.h"
#include "util.h"
#include "draft_compat.h"
#include "cues.h"
#define UNIT_CHANNELS 3                 /**< sounds that combat and engineering play at once */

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


/** Master flag: non-zero when the sound driver is up and cues may be scheduled. DOS 0x189558 (g_sound_enabled). */
extern char g_sound_enabled;  /**< DOS 0x189558 */
/** Head of the list of DelayedAudioCue nodes waiting for their play_time. DOS 0x210d4c (g_delayed_cues). */
extern ListNode *g_delayed_cues;  /**< DOS 0x210d4c */
/** Total cues sitting in the per-channel "chain" queues; 0 lets the per-frame update skip them. DOS 0x210d50 (g_queued_cue_count). */
extern int g_queued_cue_count;  /**< DOS 0x210d50 */
/** Index (0..2) of the channel whose speech new queued cues chain onto; <0 or >=3 = none. DOS 0x164be0 (g_last_unit_audio_slot). */
extern int g_last_unit_audio_slot;  /**< DOS 0x164be0 */
/** The 3 voice channels (sample, speaker, state, start time, chained queue). DOS 0x164be4 (g_unit_audio_slots). */
extern AudioChannel g_unit_audio_slots[];  /**< DOS 0x164be4 */
/** Per-speaker volume passed to sound_set_pan before playback. DOS 0x164c20 (g_unit_speaker_volumes). */
extern int g_unit_speaker_volumes[];  /**< DOS 0x164c20 */
#include "audio_cue.h"
/** Current sound volume used for streamed cues (also read via sound_get_volume). DOS 0x102ac4 (g_sound_volume).
 *  Lives in the admin-menu/sound-settings area, not engineering audio proper. */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

#define COMBAT_IS_PAUSED() \
  (((g_combat_state->player->flags & SHIP_BLOWN_UP) != 0) ? 1 : 0)


/** @brief Schedule an audio cue to play after a delay in game clock ticks.
 *  @note [asm] DOS VA 0x7515c, 132 bytes. */
void audio_cue_schedule(int cue_id, int delay_ticks, unsigned char flags)
{
  DelayedAudioCue *cue;

  if (g_sound_enabled) {
    if (cue_id >= 0 && cue_id <= CUE_LAST) {
      cue = (DelayedAudioCue *)mem_alloc(sizeof(DelayedAudioCue), "delay", "..\\engineer\\audio.cpp", 0x2b8);
      cue->cue_id = cue_id;
      cue->play_time = delay_ticks + g_game_clock;
      cue->flags = flags;
      g_delayed_cues = lists_append(g_delayed_cues, cue);
    }
  }
}

/** @brief Stop any active or queued audio belonging to the speaker of the given cue.
 *  @note [asm] DOS VA 0x751e0, 55 bytes. */
void audio_cue_stop_speaker(int cue_id)
{
  AudioCueDef *cue;

  if (g_sound_enabled) {
    cue = &g_unit_cues[cue_id];
    audio_speaker_stop(cue->speaker_id);
  }
}

/** @brief Stop and clear all channels currently assigned to a given speaker ID.
 *  @note [asm] DOS VA 0x75217, 201 bytes. */
void audio_speaker_stop(int speaker_id)
{
  unsigned int ch;

  if (g_sound_enabled) {
    for (ch = 0; ch < UNIT_CHANNELS; ch++) {
      if (g_unit_audio_slots[ch].sample != 0 && g_unit_audio_slots[ch].speaker_id == speaker_id) {
        if (g_unit_audio_slots[ch].state == CHANNEL_STREAM || g_unit_audio_slots[ch].state == CHANNEL_STREAM_B) {
          sound_free_sample(g_unit_audio_slots[ch].sample);
        }
        g_unit_audio_slots[ch].sample = 0;
        if (g_unit_audio_slots[ch].queue != 0) {
          lists_free(g_unit_audio_slots[ch].queue, (ListRelease)mem_free);
        }
        g_unit_audio_slots[ch].queue = 0;
      }
    }
  }
}

/** @brief Poll the delayed audio cue list and trigger any cues whose time has elapsed.
 *  @note [asm] DOS VA 0x752e0, 163 bytes. */
void audio_delayed_cues_poll(void)
{
  DelayedAudioCue *cue;
  ListNode *node;

  for (node = g_delayed_cues; node != 0; node = node->next) {
  retry:
    cue = (DelayedAudioCue *)node->data;
    if (cue->play_time < g_game_clock) {
      sound_cue_play(cue->cue_id, cue->flags);
      node = node->next;
      g_delayed_cues = lists_remove(g_delayed_cues, cue);
      mem_free(cue, "..\\engineer\\audio.cpp", 0x31a);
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

  if (g_sound_enabled) {
    if (cue_id >= 0 && cue_id <= CUE_LAST) {
      if (g_last_unit_audio_slot < 0 || g_last_unit_audio_slot >= UNIT_CHANNELS) {
        sound_cue_play(cue_id, flags);
      } else {
        g_queued_cue_count++;
        cue = (QueuedAudioCue *)mem_alloc(sizeof(QueuedAudioCue), "chain", "..\\engineer\\audio.cpp", 0x340);
        cue->flags = flags;
        cue->cue_id = cue_id;
        cue->expire_time = g_game_clock + SECONDS(5);
        g_unit_audio_slots[g_last_unit_audio_slot].queue = lists_append(g_unit_audio_slots[g_last_unit_audio_slot].queue, cue);
      }
    }
  }
}

/** @brief Advance queued audio cues across all 3 channels when a channel finishes playing.
 *  @note [asm] DOS VA 0x75451, 561 bytes. */
void audio_channels_advance(void)
{
  AudioCueDef *def;
  QueuedAudioCue *cue;
  int ch;
  int speaker_id;

  for (ch = 0; ch < UNIT_CHANNELS; ch++) {
    if (g_unit_audio_slots[ch].queue != 0) {
      if (g_unit_audio_slots[ch].sample != 0) {
        if (sound_is_playing(g_unit_audio_slots[ch].sample)) continue;
        if (g_unit_audio_slots[ch].state == CHANNEL_STREAM || g_unit_audio_slots[ch].state == CHANNEL_STREAM_B) {
          sound_free_sample(g_unit_audio_slots[ch].sample);
        }
      }
      g_unit_audio_slots[ch].sample = 0;
      g_unit_audio_slots[ch].speaker_id = -1;
      g_unit_audio_slots[ch].state = CHANNEL_FREE;
      if (g_unit_audio_slots[ch].queue != 0) {
        cue = (QueuedAudioCue *)g_unit_audio_slots[ch].queue->data;
        g_unit_audio_slots[ch].queue = lists_remove(g_unit_audio_slots[ch].queue, cue);
        g_queued_cue_count--;
        def = &g_unit_cues[cue->cue_id];
        speaker_id = g_unit_cues[cue->cue_id].speaker_id;
        mem_free(cue, "..\\engineer\\audio.cpp", 0x381);
        if (def->cooldown_until <= g_game_clock) {
          if (!audio_speaker_is_busy(def->speaker_id)) {
            if (def->preloaded_sample != 0) {
              sound_set_pan(def->preloaded_sample, g_unit_speaker_volumes[speaker_id]);
              sound_play(def->preloaded_sample, sound_get_volume());
              g_unit_audio_slots[ch].sample = def->preloaded_sample;
              g_unit_audio_slots[ch].state = CHANNEL_SAMPLE;
            } else {
              sound_set_pan(0, g_unit_speaker_volumes[speaker_id]);
              g_unit_audio_slots[ch].sample = sound_open_stream(0, def->filename, 0, 0, g_sound_volume);
              g_unit_audio_slots[ch].state = CHANNEL_STREAM;
            }
            g_unit_audio_slots[ch].speaker_id = speaker_id;
            g_unit_audio_slots[ch].start_time = g_game_clock;
            def->cooldown_until = g_game_clock + SECONDS(5);
          }
        }
      }
    }
  }
}

/** @brief No-op audio lifecycle stub.
 *  @note [asm] DOS VA 0x75682, 17 bytes. */
void audio_init_stub(void)
{
}

/** @brief No-op audio lifecycle stub.
 *  @note [asm] DOS VA 0x75693, 17 bytes. */
void audio_shutdown_stub(void)
{
}

/** @brief Per-frame audio update: services sound driver, channel queues, and delayed cues.
 *  @note Mac TrekGame.ppc: 0x121ac8.
 *  @note [asm] DOS VA 0x756a4, 117 bytes. */
void audio_update(void)
{
  if (g_sound_enabled) {
    sounds_service();
    if (g_combat_state != 0) {
      if (g_combat_state->player != 0) {
        if (COMBAT_IS_PAUSED()) {
          return;
        }
      }
    }
    if (g_queued_cue_count != 0) {
      audio_channels_advance();
    }
    if (g_delayed_cues != 0) {
      audio_delayed_cues_poll();
    }
  }
}

/** @brief Find a free audio channel, optionally evicting the most recently started non-queued channel.
 *  @note [asm] DOS VA 0x75719, 704 bytes. */
int audio_channel_find_free(unsigned char force)
{
  int ch;

  for (ch = 0; ch < UNIT_CHANNELS; ch++) {
    if (g_unit_audio_slots[ch].sample != 0) {
      if (!sound_is_playing(g_unit_audio_slots[ch].sample)) {
        if (g_unit_audio_slots[ch].queue != 0) continue;
        if (g_unit_audio_slots[ch].state == CHANNEL_STREAM || g_unit_audio_slots[ch].state == CHANNEL_STREAM_B) {
          sound_free_sample(g_unit_audio_slots[ch].sample);
        }
        g_unit_audio_slots[ch].sample = 0;
        g_unit_audio_slots[ch].speaker_id = -1;
        g_unit_audio_slots[ch].state = CHANNEL_FREE;
        return ch;
      }
    } else {
      g_unit_audio_slots[ch].speaker_id = -1;
      g_unit_audio_slots[ch].state = CHANNEL_FREE;
      if (g_unit_audio_slots[ch].queue != 0) {
        lists_free(g_unit_audio_slots[ch].queue, (ListRelease)mem_free);
      }
      g_unit_audio_slots[ch].queue = 0;
      return ch;
    }
  }
  if (force) {
    int best_ch;
    unsigned int best_age;

    best_age = -1;
    best_ch = -1;
    for (ch = 0; ch < UNIT_CHANNELS; ch++) {
      if (g_unit_audio_slots[ch].sample != 0 && g_unit_audio_slots[ch].queue == 0) {
        unsigned int age = g_game_clock - g_unit_audio_slots[ch].start_time;
        if (age < best_age) {
          best_age = age;
          best_ch = ch;
        }
      }
    }
    if (best_ch == -1) {
      best_ch = 0;
    }
    if (g_unit_audio_slots[best_ch].state == CHANNEL_STREAM || g_unit_audio_slots[best_ch].state == CHANNEL_STREAM_B) {
      sound_free_sample(g_unit_audio_slots[best_ch].sample);
      g_unit_audio_slots[best_ch].sample = 0;
    }
    if (g_unit_audio_slots[best_ch].state == CHANNEL_SAMPLE || g_unit_audio_slots[best_ch].state == CHANNEL_SAMPLE_B) {
      sound_stop(g_unit_audio_slots[best_ch].sample);
      g_unit_audio_slots[best_ch].sample = 0;
    }
    if (g_unit_audio_slots[best_ch].queue != 0) {
      lists_free(g_unit_audio_slots[best_ch].queue, (ListRelease)mem_free);
      g_unit_audio_slots[best_ch].queue = 0;
    }
    if (g_unit_audio_slots[best_ch].state == CHANNEL_STREAM || g_unit_audio_slots[best_ch].state == CHANNEL_STREAM_B) {
      if (g_unit_audio_slots[best_ch].sample != 0) {
        sound_free_sample(g_unit_audio_slots[best_ch].sample);
      }
    }
    g_unit_audio_slots[best_ch].speaker_id = -1;
    g_unit_audio_slots[best_ch].state = CHANNEL_FREE;
    g_unit_audio_slots[best_ch].sample = 0;
    return best_ch;
  }
  return -1;
}

/** @brief Check whether a given speaker is suppressed or already speaking on an active channel.
 *  @note [asm] DOS VA 0x759d9, 245 bytes. */
bool audio_speaker_is_busy(int speaker_id)
{
  unsigned int ch;

  if (speaker_id == SPEAKER_SOUND) {
    return 0;
  }
  if (g_combat_state == 0 || g_combat_state->player == 0) {
    return 0;
  }
  if (COMBAT_IS_PAUSED() || g_combat_state->player->destroyed != 0) {
    return 1;
  }
  if (speaker_id == SPEAKER_COMPUTER && (ch = damage_best_computer_core(0)) == 0) {
    return 1;
  }
  for (ch = 0; ch < UNIT_CHANNELS; ch++) {
    if (g_unit_audio_slots[ch].sample != 0 &&
        sound_is_playing(g_unit_audio_slots[ch].sample) &&
        g_unit_audio_slots[ch].speaker_id == speaker_id) {
      return 1;
    }
  }
  return 0;
}

/* ---- the globals that this module owns ---- */
int g_last_unit_audio_slot = -1;
AudioChannel g_unit_audio_slots[3] = {{0, -1, 0, -1}, {0, -1, 0, -1}, {0, -1, 0, -1}};
int g_unit_speaker_volumes[11] = {0x5fff, 8192, 0xf000, 0xa000, 0x9fff, 0x9fff, 0x3fff, 0x9fff, 0x7fff, 0x3000, 0xa000};
AudioCueDef g_unit_cues[0x84] = {{7, "cm_286.VAC"}, {7, "cm_282.VAC"}, {7, "cm_283.VAC"}, {7, "cm_284.VAC"}, {1, "FE0102D5.VAC"}, {0,
    "FE000294.VAC"}, {0, "FE00029D.VAC"}, {4, "FE04043F.VAC"}, {4, "FE040235.VAC"}, {6, "FE0602C7.VAC"}, {0, "FE00028C.VAC"}, {7,
    "FE090094.VAC"}, {7, "FE090055.VAC"}, {7, "FE090057.VAC"}, {0, "FE00027E.VAC"}, {0, "FE00027D.VAC"}, {4, "FE040256.VAC"}, {4,
    "FE04025B.VAC"}, {4, "FE04025A.VAC", 0, 0, 5820}, {6, "FE0602D1.VAC", 0, 0, 5820}, {7}, {4, "FE04029A.VAC"}, {4, "FE04024F.VAC"},
    {4, "FE040276.VAC"}, {4, "FE040261.VAC"}, {4, "FE040263.VAC"}, {4, "FE04027A.VAC", 0, 0, 0x4434}, {4, "FE040250.VAC"}, {4,
    "FE040241.VAC", 0, 0, 2910}, {6, "FE0602CB.VAC"}, {0, "FE000281.VAC"}, {4, "FE04024B.VAC", 0, 0, 5820}, {4, "FE040243.VAC"}, {4,
    "FE040258.VAC"}, {4, "FE040248.VAC", 0, 0, 5820}, {4, "FE040244.VAC"}, {4, "FE040245.VAC"}, {4, "FE04044A.VAC", 0, 0, 0x4434}, {4,
    "FE04024E.VAC"}, {4, "FE040259.VAC"}, {4, "FE04024F.VAC"}, {6, "FE0602D9.VAC"}, {6, "FE060204.VAC"}, {6, "FE060200.VAC"}, {6,
    "FE060205.VAC"}, {6, "FE060212.VAC"}, {4, "FE04022A.VAC", 0, 0, 5820}, {4, "FE040227.VAC"}, {4, "FE040222.VAC"}, {6, "FE0603CE.VAC",
    0, 0, 5820}, {6, "FE0602DB.VAC"}, {6, "FE0602BA.VAC"}, {6, "FE0602C4.VAC"}, {6, "FE0602C3.VAC"}, {4, "FE040278.VAC"}, {4,
    "FE040279.VAC"}, {4, "FE04026D.VAC"}, {4, "FE040268.VAC"}, {4, "FE04026A.VAC"}, {4, "FE04026B.VAC"}, {4, "FE04026C.VAC"}, {4,
    "FE040269.VAC"}, {2, "FE0203BE.VAC"}, {2, "FE0203BF.VAC"}, {7, "cm_272.vac"}, {7, "cm_271.vac"}, {7, "cm_273.vac"}, {7,
    "cm_275.vac"}, {7, "cm_274.vac"}, {7, "cm_270.vac"}, {7, "cm_269.vac"}, {7, "FE090093.VAC"}, {7, "FE09001B.VAC"}, {7,
    "FE09001A.VAC"}, {7, "FE09001C.VAC"}, {7, "FE090023.VAC"}, {7, "FE090021.VAC"}, {7, "FE090022.VAC"}, {7, "FE090026.VAC"}, {4,
    "FE040273.VAC"}, {4, "FE04026E.VAC"}, {4, "FE040270.VAC"}, {4, "FE040272.VAC"}, {4}, {4, "FE04026F.VAC"}, {7, "FE09002F.VAC"}, {7,
    "FE090048.VAC"}, {7, "FE090033.VAC"}, {7, "FE090032.VAC"}, {7, "FE090042.VAC"}, {4, "FE04019C.VAC"}, {4, "FE0402A8.VAC"}, {7,
    "cm_183.VAC", 0, 0, 5820}, {7, "cm_184.VAC", 0, 0, 5820}, {7, "cm_185.VAC", 0, 0, 5820}, {7, "cm_186.VAC", 0, 0, 5820}, {8,
    "shields.MAC"}, {8, "shieldd.MAC"}, {8, "redalert.MAC"}, {7, "cm_246.VAC", 0, 0, 2910}, {7, "cm_247.VAC", 0, 0, 2910}, {7,
    "cm_248.VAC", 0, 0, 2910}, {7, "cm_249.VAC", 0, 0, 2910}, {7, "cm_254.VAC", 0, 0, 2910}, {7, "cm_255.VAC", 0, 0, 2910}, {7,
    "cm_256.VAC", 0, 0, 2910}, {7, "cm_258.VAC", 0, 0, 2910}, {8, "breach.MAC"}, {9, "0_EXPLO.MAC"}, {10, "1_EXPLO.MAC"}, {8,
    "2_EXPLO.MAC"}, {8, "3_EXPLO.MAC"}, {8, "4_EXPLO.MAC"}, {0, "FE0001E6.VAC"}, {4, "FE040288.VAC", 0, 0, 0x2aabc}, {4, "FE040289.VAC",
    0, 0, 0x2aabc}, {4, "FE04028A.VAC", 0, 0, 0x2aabc}, {4, "FE04028B.VAC", 0, 0, 0x2aabc}, {4, "FE04028C.VAC", 0, 0, 0x2aabc}, {2,
    "FE0202c1.VAC"}, {4, "FE04029f.VAC"}, {4, "FE040448.VAC"}, {4, "FE040279.VAC"}, {4, "FE040266.VAC"}, {6, "FE0602DD.VAC"}, {6,
    "FE0602DF.VAC"}, {4, "FE040265.VAC", 0, 0, 0x4434}, {4, "FE040267.VAC"}, {4, "FE040276.VAC"}, {7, "WARNINGC.MAC"}, {6,
    "FE0602C0.VAC"}, {7, 0, 0, -1, -1}};
ListNode *g_delayed_cues;
int g_queued_cue_count;
