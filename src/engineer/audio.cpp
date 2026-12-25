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
#include "string_casts.h"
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
#include "object.h"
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
/** The audio cues of combat and engineering, by AudioCueId (what each says is in cues.h).  A speaker says one thing at a time: the crew by
 *  their ids, then the computer and the sound effects; 9 and 10 let two explosions sound beside the rest [inf].  0x4434 is about a minute, 0x2aabc ten. */
AudioCueDef g_unit_cues[0x84] = {
    /* speaker, file, loaded sample, quiet until, clock units before it may play again */
    {SPEAKER_COMPUTER, "cm_286.VAC"},                      /* 0x00 CUE_GREEN_ALERT */
    {SPEAKER_COMPUTER, "cm_282.VAC"},                      /* 0x01 CUE_ALERT_LEVEL_2 */
    {SPEAKER_COMPUTER, "cm_283.VAC"},                      /* 0x02 CUE_YELLOW_ALERT */
    {SPEAKER_COMPUTER, "cm_284.VAC"},                      /* 0x03 CUE_ALERT_LEVEL_4 */
    {CREW_RIKER,       "FE0102D5.VAC"},                    /* 0x04 CUE_GO_TO_RED_ALERT */
    {CREW_PICARD,      "FE000294.VAC"},                    /* 0x05 CUE_WORF_HAS_TACTICAL */
    {CREW_PICARD,      "FE00029D.VAC"},                    /* 0x06 CUE_LAFORGE_HAS_ENGINEERING */
    {CREW_WORF,        "FE04043F.VAC"},                    /* 0x07 CUE_WORF_HONORED */
    {CREW_WORF,        "FE040235.VAC"},                    /* 0x08 CUE_WORF_YES_SIR */
    {CREW_LA_FORGE,    "FE0602C7.VAC"},                    /* 0x09 CUE_LAFORGE_YES_SIR */
    {CREW_PICARD,      "FE00028C.VAC"},                    /* 0x0a CUE_FULL_STOP */
    {SPEAKER_COMPUTER, "FE090094.VAC"},                    /* 0x0b CUE_MANUAL_CONTROL */
    {SPEAKER_COMPUTER, "FE090055.VAC"},                    /* 0x0c CUE_STARS_ON */
    {SPEAKER_COMPUTER, "FE090057.VAC"},                    /* 0x0d CUE_STARS_OFF */
    {CREW_PICARD,      "FE00027E.VAC"},                    /* 0x0e CUE_ENGAGE_MANEUVER */
    {CREW_PICARD,      "FE00027D.VAC"},                    /* 0x0f CUE_DISENGAGE_MANEUVER */
    {CREW_WORF,        "FE040256.VAC"},                    /* 0x10 CUE_INTERCEPTING */
    {CREW_WORF,        "FE04025B.VAC"},                    /* 0x11 CUE_UNDER_ATTACK */
    {CREW_WORF,        "FE04025A.VAC", 0, 0, SECONDS(20)}, /* 0x12 CUE_WE_ARE_HIT_WORF */
    {CREW_LA_FORGE,    "FE0602D1.VAC", 0, 0, SECONDS(20)}, /* 0x13 CUE_WE_ARE_HIT_LAFORGE */
    {SPEAKER_COMPUTER},                                    /* 0x14 CUE_UNUSED_14 */
    {CREW_WORF,        "FE04029A.VAC"},                    /* 0x15 CUE_ENEMY_RAISING_SHIELDS */
    {CREW_WORF,        "FE04024F.VAC"},                    /* 0x16 CUE_OUT_OF_RANGE */
    {CREW_WORF,        "FE040276.VAC"},                    /* 0x17 CUE_ENEMY_SELF_DESTRUCT */
    {CREW_WORF,        "FE040261.VAC"},                    /* 0x18 CUE_RAISING_SHIELDS */
    {CREW_WORF,        "FE040263.VAC"},                    /* 0x19 CUE_LOWERING_SHIELDS */
    {CREW_WORF,        "FE04027A.VAC", 0, 0, 0x4434},      /* 0x1a CUE_ENEMY_FIRING */
    {CREW_WORF,        "FE040250.VAC"},                    /* 0x1b CUE_LOCKING_WEAPONS */
    {CREW_WORF,        "FE040241.VAC", 0, 0, SECONDS(10)}, /* 0x1c CUE_PHASERS_MISSED */
    {CREW_LA_FORGE,    "FE0602CB.VAC"},                    /* 0x1d CUE_TUBES_EMPTY_LAFORGE */
    {CREW_PICARD,      "FE000281.VAC"},                    /* 0x1e CUE_FIRE */
    {CREW_WORF,        "FE04024B.VAC", 0, 0, SECONDS(20)}, /* 0x1f CUE_TORPEDO_MISSED */
    {CREW_WORF,        "FE040243.VAC"},                    /* 0x20 CUE_TUBES_EMPTY */
    {CREW_WORF,        "FE040258.VAC"},                    /* 0x21 CUE_DIRECT_HIT */
    {CREW_WORF,        "FE040248.VAC", 0, 0, SECONDS(20)}, /* 0x22 CUE_TORPEDO_AWAY */
    {CREW_WORF,        "FE040244.VAC"},                    /* 0x23 CUE_SPREAD_MAXIMUM */
    {CREW_WORF,        "FE040245.VAC"},                    /* 0x24 CUE_SPREAD_MINIMUM */
    {CREW_WORF,        "FE04044A.VAC", 0, 0, 0x4434},      /* 0x25 CUE_TORPEDO_LOCKED */
    {CREW_WORF,        "FE04024E.VAC"},                    /* 0x26 CUE_TORPEDO_REACQUIRED */
    {CREW_WORF,        "FE040259.VAC"},                    /* 0x27 CUE_BLAST_RADIUS */
    {CREW_WORF,        "FE04024F.VAC"},                    /* 0x28 CUE_OUT_OF_RANGE_2 */
    {CREW_LA_FORGE,    "FE0602D9.VAC"},                    /* 0x29 CUE_PHASER_BANKS_DESTROYED */
    {CREW_LA_FORGE,    "FE060204.VAC"},                    /* 0x2a CUE_DAMAGE_POWER_GRID */
    {CREW_LA_FORGE,    "FE060200.VAC"},                    /* 0x2b CUE_DAMAGE_IMPULSE */
    {CREW_LA_FORGE,    "FE060205.VAC"},                    /* 0x2c CUE_DAMAGE_WARP_CORE */
    {CREW_LA_FORGE,    "FE060212.VAC"},                    /* 0x2d CUE_DAMAGE_LONG_RANGE_SENSORS */
    {CREW_WORF,        "FE04022A.VAC", 0, 0, SECONDS(20)}, /* 0x2e CUE_DAMAGE_SENSORS */
    {CREW_WORF,        "FE040227.VAC"},                    /* 0x2f CUE_DAMAGE_TORPEDO_BAY */
    {CREW_WORF,        "FE040222.VAC"},                    /* 0x30 CUE_DAMAGE_WARP_ENGINES */
    {CREW_LA_FORGE,    "FE0603CE.VAC", 0, 0, SECONDS(20)}, /* 0x31 CUE_NO_DAMAGE */
    {CREW_LA_FORGE,    "FE0602DB.VAC"},                    /* 0x32 CUE_SHIELDS_FAILED */
    {CREW_LA_FORGE,    "FE0602BA.VAC"},                    /* 0x33 CUE_DAMAGE_ALL_DECKS */
    {CREW_LA_FORGE,    "FE0602C4.VAC"},                    /* 0x34 CUE_WE_HAVE_EMERGENCY */
    {CREW_LA_FORGE,    "FE0602C3.VAC"},                    /* 0x35 CUE_WE_HAVE_PROBLEM */
    {CREW_WORF,        "FE040278.VAC"},                    /* 0x36 CUE_ENEMY_MAJOR_DAMAGE */
    {CREW_WORF,        "FE040279.VAC"},                    /* 0x37 CUE_ENEMY_SHIELDS_FAILING */
    {CREW_WORF,        "FE04026D.VAC"},                    /* 0x38 CUE_SENSED_CHODAK_PROBE */
    {CREW_WORF,        "FE040268.VAC"},                    /* 0x39 CUE_SENSED_CHODAK */
    {CREW_WORF,        "FE04026A.VAC"},                    /* 0x3a CUE_SENSED_FERENGI */
    {CREW_WORF,        "FE04026B.VAC"},                    /* 0x3b CUE_SENSED_GARIDIAN */
    {CREW_WORF,        "FE04026C.VAC"},                    /* 0x3c CUE_SENSED_KLINGON */
    {CREW_WORF,        "FE040269.VAC"},                    /* 0x3d CUE_SENSED_ROMULAN */
    {CREW_DATA,        "FE0203BE.VAC"},                    /* 0x3e CUE_SHIP_CLOAKING */
    {CREW_DATA,        "FE0203BF.VAC"},                    /* 0x3f CUE_SHIP_DECLOAKING */
    {SPEAKER_COMPUTER, "cm_272.vac"},                      /* 0x40 CUE_TARGETING_CHODAK_DRONE */
    {SPEAKER_COMPUTER, "cm_271.vac"},                      /* 0x41 CUE_TARGETING_CHODAK */
    {SPEAKER_COMPUTER, "cm_273.vac"},                      /* 0x42 CUE_TARGETING_FERENGI */
    {SPEAKER_COMPUTER, "cm_275.vac"},                      /* 0x43 CUE_TARGETING_GARIDIAN */
    {SPEAKER_COMPUTER, "cm_274.vac"},                      /* 0x44 CUE_TARGETING_KLINGON */
    {SPEAKER_COMPUTER, "cm_270.vac"},                      /* 0x45 CUE_TARGETING_ROMULAN */
    {SPEAKER_COMPUTER, "cm_269.vac"},                      /* 0x46 CUE_TARGETING_AREA */
    {SPEAKER_COMPUTER, "FE090093.VAC"},                    /* 0x47 CUE_WARNING */
    {SPEAKER_COMPUTER, "FE09001B.VAC"},                    /* 0x48 CUE_REACTORS_CRITICAL */
    {SPEAKER_COMPUTER, "FE09001A.VAC"},                    /* 0x49 CUE_REACTORS_FAILING */
    {SPEAKER_COMPUTER, "FE09001C.VAC"},                    /* 0x4a CUE_CORE_BREACH_IMMINENT */
    {SPEAKER_COMPUTER, "FE090023.VAC"},                    /* 0x4b CUE_CORE_EJECT_30_SECONDS */
    {SPEAKER_COMPUTER, "FE090021.VAC"},                    /* 0x4c CUE_CORE_EJECT_STARTING */
    {SPEAKER_COMPUTER, "FE090022.VAC"},                    /* 0x4d CUE_SAFETY_INTERLOCKS */
    {SPEAKER_COMPUTER, "FE090026.VAC"},                    /* 0x4e CUE_CORE_EJECT_UNDERWAY */
    {CREW_WORF,        "FE040273.VAC"},                    /* 0x4f CUE_DESTROYED_CHODAK_PROBE */
    {CREW_WORF,        "FE04026E.VAC"},                    /* 0x50 CUE_DESTROYED_CHODAK */
    {CREW_WORF,        "FE040270.VAC"},                    /* 0x51 CUE_DESTROYED_FERENGI */
    {CREW_WORF,        "FE040272.VAC"},                    /* 0x52 CUE_DESTROYED_GARIDIAN */
    {CREW_WORF},                                           /* 0x53 CUE_DESTROYED_KLINGON */
    {CREW_WORF,        "FE04026F.VAC"},                    /* 0x54 CUE_DESTROYED_ROMULAN */
    {SPEAKER_COMPUTER, "FE09002F.VAC"},                    /* 0x55 CUE_SELF_DESTRUCT_STARTED */
    {SPEAKER_COMPUTER, "FE090048.VAC"},                    /* 0x56 CUE_SELF_DESTRUCT_CANCELLED */
    {SPEAKER_COMPUTER, "FE090033.VAC"},                    /* 0x57 CUE_SELF_DESTRUCT_10 */
    {SPEAKER_COMPUTER, "FE090032.VAC"},                    /* 0x58 CUE_SELF_DESTRUCT_15 */
    {SPEAKER_COMPUTER, "FE090042.VAC"},                    /* 0x59 CUE_SELF_DESTRUCT_5 */
    {CREW_WORF,        "FE04019C.VAC"},                    /* 0x5a CUE_BEING_HAILED */
    {CREW_WORF,        "FE0402A8.VAC"},                    /* 0x5b CUE_NO_RESPONSE */
    {SPEAKER_COMPUTER, "cm_183.VAC", 0, 0, SECONDS(20)},   /* 0x5c CUE_LIFE_SUPPORT_50 */
    {SPEAKER_COMPUTER, "cm_184.VAC", 0, 0, SECONDS(20)},   /* 0x5d CUE_LIFE_SUPPORT_25 */
    {SPEAKER_COMPUTER, "cm_185.VAC", 0, 0, SECONDS(20)},   /* 0x5e CUE_LIFE_SUPPORT_FAILING */
    {SPEAKER_COMPUTER, "cm_186.VAC", 0, 0, SECONDS(20)},   /* 0x5f CUE_LIFE_SUPPORT_DOWN */
    {SPEAKER_SOUND,    "shields.MAC"},                     /* 0x60 CUE_SOUND_SHIELDS_UP */
    {SPEAKER_SOUND,    "shieldd.MAC"},                     /* 0x61 CUE_SOUND_SHIELDS_DOWN */
    {SPEAKER_SOUND,    "redalert.MAC"},                    /* 0x62 CUE_SOUND_RED_ALERT */
    {SPEAKER_COMPUTER, "cm_246.VAC", 0, 0, SECONDS(10)},   /* 0x63 CUE_FUSION_50 */
    {SPEAKER_COMPUTER, "cm_247.VAC", 0, 0, SECONDS(10)},   /* 0x64 CUE_FUSION_25 */
    {SPEAKER_COMPUTER, "cm_248.VAC", 0, 0, SECONDS(10)},   /* 0x65 CUE_FUSION_FAILING */
    {SPEAKER_COMPUTER, "cm_249.VAC", 0, 0, SECONDS(10)},   /* 0x66 CUE_FUSION_DOWN */
    {SPEAKER_COMPUTER, "cm_254.VAC", 0, 0, SECONDS(10)},   /* 0x67 CUE_WARP_CORE_50 */
    {SPEAKER_COMPUTER, "cm_255.VAC", 0, 0, SECONDS(10)},   /* 0x68 CUE_WARP_CORE_25 */
    {SPEAKER_COMPUTER, "cm_256.VAC", 0, 0, SECONDS(10)},   /* 0x69 CUE_WARP_CORE_FAILING */
    {SPEAKER_COMPUTER, "cm_258.VAC", 0, 0, SECONDS(10)},   /* 0x6a CUE_WARP_CORE_DOWN */
    {SPEAKER_SOUND,    "breach.MAC"},                      /* 0x6b CUE_SOUND_BREACH */
    {9,                "0_EXPLO.MAC"},                     /* 0x6c CUE_SOUND_EXPLOSION_0 */
    {10,               "1_EXPLO.MAC"},                     /* 0x6d CUE_SOUND_EXPLOSION_1 */
    {SPEAKER_SOUND,    "2_EXPLO.MAC"},                     /* 0x6e CUE_SOUND_EXPLOSION_2 */
    {SPEAKER_SOUND,    "3_EXPLO.MAC"},                     /* 0x6f CUE_SOUND_EXPLOSION_3 */
    {SPEAKER_SOUND,    "4_EXPLO.MAC"},                     /* 0x70 CUE_SOUND_EXPLOSION_4 */
    {CREW_PICARD,      "FE0001E6.VAC"},                    /* 0x71 CUE_GET_US_OUT */
    {CREW_WORF,        "FE040288.VAC", 0, 0, 0x2aabc},     /* 0x72 CUE_CLASS_ROMULAN */
    {CREW_WORF,        "FE040289.VAC", 0, 0, 0x2aabc},     /* 0x73 CUE_CLASS_FERENGI */
    {CREW_WORF,        "FE04028A.VAC", 0, 0, 0x2aabc},     /* 0x74 CUE_CLASS_KLINGON */
    {CREW_WORF,        "FE04028B.VAC", 0, 0, 0x2aabc},     /* 0x75 CUE_CLASS_GARIDIAN */
    {CREW_WORF,        "FE04028C.VAC", 0, 0, 0x2aabc},     /* 0x76 CUE_CLASS_CHODAK */
    {CREW_DATA,        "FE0202c1.VAC"},                    /* 0x77 CUE_UNHEARD_77 */
    {CREW_WORF,        "FE04029f.VAC"},                    /* 0x78 CUE_UNHEARD_78 */
    {CREW_WORF,        "FE040448.VAC"},                    /* 0x79 CUE_ENEMY_LOWERING_SHIELDS */
    {CREW_WORF,        "FE040279.VAC"},                    /* 0x7a CUE_ENEMY_SHIELDS_FAILING_2 */
    {CREW_WORF,        "FE040266.VAC"},                    /* 0x7b CUE_UNHEARD_7B */
    {CREW_LA_FORGE,    "FE0602DD.VAC"},                    /* 0x7c CUE_UNHEARD_7C */
    {CREW_LA_FORGE,    "FE0602DF.VAC"},                    /* 0x7d CUE_UNHEARD_7D */
    {CREW_WORF,        "FE040265.VAC", 0, 0, 0x4434},      /* 0x7e CUE_SHIELDS_HOLDING */
    {CREW_WORF,        "FE040267.VAC"},                    /* 0x7f CUE_VESSEL_SENSED */
    {CREW_WORF,        "FE040276.VAC"},                    /* 0x80 CUE_ENEMY_SELF_DESTRUCT_2 */
    {SPEAKER_COMPUTER, "WARNINGC.MAC"},                    /* 0x81 CUE_SOUND_WARNING_C */
    {CREW_LA_FORGE,    "FE0602C0.VAC"},                    /* 0x82 CUE_NOT_ENOUGH_POWER */
    {SPEAKER_COMPUTER, 0, 0, -1, -1}                       /* 0x83 CUE_LAST */
};
ListNode *g_delayed_cues;
int g_queued_cue_count;
