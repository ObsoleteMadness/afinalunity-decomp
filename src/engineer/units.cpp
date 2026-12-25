/** @file units.cpp */


#include "minmax.h"
#include "codes.h"
#include "platform.h"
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
#include "audio.h"
#include "diff.h"
#include "shiploop.h"
#include "sounds.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "weapons.h"
#include "string_casts.h"
#include "engineering_env.h"
#include "cues.h"
#define UNIT_CHANNELS 3                 /**< as in audio.cpp */

/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] (DOS 0x102ac0) */
extern int g_music_volume;  /**< DOS 0x102ac0 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] (DOS 0x189558) */
extern char g_sound_enabled;  /**< DOS 0x189558 */

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] (DOS 0x189559) */
extern char g_ambient_enabled;  /**< DOS 0x189559 */

/** Head of the list of DelayedAudioCue nodes waiting for their play_time. [asm] (DOS 0x210d4c) */
extern struct ListNode *g_delayed_cues;  /**< DOS 0x210d4c */


/** @brief Moves a reactor unit's power one step towards its target and updates its gauge.
 *  @note DOS VA 0x73f02, 658 bytes. */
void SHIPUNIT::update_reactor(EngineeringUnit *unit)
{
  Gauge *gauge;
  int step;

  gauge = unit->power_gauge;
  if (unit->damage > 0) {
    if (gauge != 0) {
      gauge->marker = 0;
      gauge->value = 0;
    }
    return;
  }
  if (this != g_player_systems || (char)g_engineering_env->delegate_on != (char)0)
  if (g_game_clock > unit->next_tick) {
    if (unit->requested_power != 0 && unit->requested_power != unit->power) {
      if (unit->power_limit != 0)
        unit->requested_power = MIN(unit->requested_power, unit->power_limit);
      unit->power_setting > unit->requested_power ? unit->power_setting-- :
        unit->power_setting < unit->requested_power ? unit->power_setting++ : unit->power_setting;
      unit->power_setting = MAX(unit->power_setting, 0);
      unit->power_setting = MIN(unit->power_setting, unit->max_power);
    }
  }
  if (unit->power_setting > unit->power) {
    if (g_game_clock > unit->next_tick) {
    if (unit->power < unit->max_power) {
      step = (int)((g_game_clock - unit->next_tick) / (double)unit->charge_interval + 0.5);
      ++step;
      step = MIN(step, MOST_POWER_STEP);
      unit->power += step;
      unit->next_tick = g_game_clock + unit->charge_interval;
    }
    }
  } else if (unit->power_setting < unit->power) {
    if (g_game_clock > unit->next_tick) {
      unit->power--;
      unit->next_tick = g_game_clock + unit->charge_interval;
    }
  }
  if (gauge != 0) {
    gauge->value = (int)(unit->power / (double)unit->max_power * 100.0);
    if ((char)g_engineering_env->delegate_on != (char)0)
      gauge->marker = (int)(unit->power_setting / (double)unit->max_power * 100.0);
  }
}

void SHIPUNIT::command_power_by_type(int key, int amount)
{
  EngineeringUnit *u;
  int v;
  int i;
  float f;
  f = (float)(double)amount / 100.0;
  for (i = 0; i < (int)this->unit_count; i++) {
    u = &this->units[i];
    if (u->type == key) {
      do {
        if (u->damage == 0)
          u->requested_power = (int)(u->max_power * f);
        if (u->power_limit != 0) {
          if (u->requested_power < u->power_limit)
            v = u->requested_power;
          else
            v = u->power_limit;
          u->requested_power = v;
        }
        ++i;
        u = &this->units[i];
      } while (u->type == key);
      break;
    }
  }
}

/** @brief Sets the target power of all units of a type to a percentage of their maximum.
 *  @note DOS VA 0x74283, 216 bytes. */
void SHIPUNIT::set_target_by_type(int key, int amount)
{
  EngineeringUnit *u;
  int t;
  int i;
  float f;
  int v;
  f = (float)(double)amount / 100.0;
  for (i = 0; i < (int)this->unit_count; i++) {
    u = &this->units[i];
    if (u->type == key) {
      do {
        if (u->damage != 0) {
          t = (int)(u->damage_capacity * f);
          if (u->repair_target < t)
            v = u->repair_target;
          else
            v = (int)(u->damage_capacity * f);
          u->repair_target = v;
        }
        ++i;
        u = &this->units[i];
      } while (u->type == key);
      break;
    }
  }
}


#include "audio_cue.h"
/** Seconds left before the core breaches, when the computer speaks. */
enum BreachStage {
    BREACH_FIRST_WARNING = 30, BREACH_REACTORS_FAILING = 20, BREACH_EJECT_SOON = 15, BREACH_REACTORS_CRITICAL = 10,
    BREACH_EJECT_STARTS = 5, BREACH_INTERLOCKS = 3, BREACH_EJECT_UNDERWAY = 1
};
/** The labels of a second and its two neighbours, so that a late check still speaks [inf]. */
#define CASE_ABOUT(second) case (second) - 1: case second: case (second) + 1

/* Reactor levels in percent at which the computer names them: a band around 50, one around 25, and one near the end. */
enum { LEVEL_50_TOP = 52, LEVEL_50_BOTTOM = 47, LEVEL_25_TOP = 27, LEVEL_25_BOTTOM = 23, LEVEL_FAILING_TOP = 14, LEVEL_FAILING_BOTTOM = 10 };

/** Announce the warp-core breach countdown: the stage (seconds left) picks the warning voices, and stage 1 ends the
 *  game (g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1)); the countdown value adds the "time to breach" line for side 1 or the other side.  Two of
 *  the countdown ranges can never match (as the original).
 *  @note DOS VA 0x7435b [asm]. */
void reactor_warning(int side, int countdown, unsigned int stage)
{
  switch (stage) {
  CASE_ABOUT(BREACH_FIRST_WARNING):
    sound_cue_play(CUE_SOUND_BREACH, 0);
    sound_cue_queue(CUE_WARNING, 0);
    if (side == 1)
      sound_cue_queue(CUE_CORE_BREACH_IMMINENT, 0);
    break;
  CASE_ABOUT(BREACH_REACTORS_FAILING):
    sound_cue_play(CUE_SOUND_BREACH, 0);
    sound_cue_queue(CUE_WARNING, 0);
    sound_cue_queue(CUE_REACTORS_FAILING, 0);
    break;
  CASE_ABOUT(BREACH_EJECT_SOON):
    sound_cue_play(CUE_SOUND_BREACH, 0);
    sound_cue_queue(CUE_WARNING, 0);
    sound_cue_queue(CUE_CORE_EJECT_30_SECONDS, 0);
    break;
  CASE_ABOUT(BREACH_REACTORS_CRITICAL):
    sound_cue_play(CUE_SOUND_BREACH, 0);
    sound_cue_queue(CUE_WARNING, 0);
    sound_cue_queue(CUE_REACTORS_CRITICAL, 0);
    break;
  case BREACH_EJECT_STARTS:
  case BREACH_EJECT_STARTS + 1:
    sound_cue_play(CUE_SOUND_BREACH, 0);
    sound_cue_queue(CUE_WARNING, 0);
    sound_cue_queue(CUE_CORE_EJECT_STARTING, 0);
    break;
  case BREACH_INTERLOCKS:
    sound_cue_play(CUE_WARNING, 0);
    sound_cue_queue(CUE_SAFETY_INTERLOCKS, 0);
    break;
  case BREACH_EJECT_UNDERWAY:
    sound_cue_play(CUE_SOUND_BREACH, 0);
    sound_cue_queue(CUE_WARNING, 0);
    sound_cue_queue(CUE_CORE_EJECT_UNDERWAY, 0);
    g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
    g_reactor_warning_active = 1;
    break;
  default:
    break;
  }
  if (countdown <= LEVEL_50_TOP && countdown > LEVEL_50_BOTTOM) {
    sound_cue_play(CUE_SOUND_BREACH, 1);
    if (side == 1)
      sound_cue_play(CUE_FUSION_50, 1);
    else
      sound_cue_play(CUE_WARP_CORE_50, 1);
  } else if (countdown < LEVEL_25_BOTTOM && countdown > LEVEL_25_TOP) {   /* never true: a bug of the original, so the 25% warnings are never heard */
    sound_cue_play(CUE_SOUND_BREACH, 1);
    if (side == 1)
      sound_cue_play(CUE_FUSION_25, 1);
    else
      sound_cue_play(CUE_WARP_CORE_25, 1);
  } else if (countdown < LEVEL_FAILING_TOP && countdown > LEVEL_FAILING_BOTTOM) {
    sound_cue_play(CUE_SOUND_BREACH, 1);
    if (side == 1)
      sound_cue_play(CUE_FUSION_FAILING, 1);
    else
      sound_cue_play(CUE_WARP_CORE_FAILING, 1);
  } else if (countdown <= 0) {
    sound_cue_play(CUE_SOUND_BREACH, 1);
    if (side == 1)
      sound_cue_play(CUE_FUSION_DOWN, 1);
    else
      sound_cue_play(CUE_WARP_CORE_DOWN, 1);
  }
}

/** @brief Updates a unit's actual power gauge (+4) from its current power level (+0x30).
 *  @note [asm] DOS VA 0x74653, 176 bytes. */
void units_update_power_gauge(EngineeringUnit *unit, Gauge *gauge)
{
  int diff;
  int cur;
  int limit;

  limit = (int)(1.0 / unit->max_power * 100.0);
  cur = (int)(unit->power / (double)unit->max_power * 100.0);
  diff = gauge->marker - cur;
  if (diff != 0) {
    if (((diff > 0) ? diff : -diff) < limit) {
      cur += (diff > 0) ? 1 : ((diff < 0) ? -1 : 0);
    }
  }
  gauge->value = cur;
}

/** @brief Updates a unit's requested power gauge (+0) from its target power level (+0x34).
 *  @note [asm] DOS VA 0x74703, 176 bytes. */
void units_update_request_gauge(EngineeringUnit *unit, Gauge *gauge)
{
  int diff;
  int cur;
  int limit;

  limit = (int)(1.0 / unit->max_power * 100.0);
  cur = (int)(unit->power_setting / (double)unit->max_power * 100.0);
  diff = gauge->value - cur;
  if (diff != 0) {
    if (((diff > 0) ? diff : -diff) < limit) {
      cur += (diff > 0) ? 1 : ((diff < 0) ? -1 : 0);
    }
  }
  gauge->marker = cur;
}

void units_clear_damage(EngineeringUnit *units,uint count);
/** @brief Allocates and initializes an array of system unit records.
 *  @note [asm] DOS VA 0x747c0, 133 bytes. */
void * units_create(int count)
{
  void *units;
  int bytes;

  units = 0;
  bytes = count * sizeof(EngineeringUnit);
  units = mem_alloc(bytes, "SYSUNIT", "..\\engineer\\units.cpp", 0x2b);
  if (units == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "MALLOC of System Units failed!", "..\\engineer\\units.cpp", 0x2f);
    return 0;
  }
  units_clear_damage((EngineeringUnit *)units, count);
  return units;
}

/** @brief Frees a ship's unit array; 0 is the player's ship.
 *  @note DOS VA 0x74845, 82 bytes. */
void units_free(SHIPUNIT *self)

{
  DEFAULT_SHIP(self);
  if (self->units != 0) {
    mem_free(self->units,"..\\engineer\\units.cpp",0x42);
    self->units = 0;
    self->unit_count = 0;
  }
  return;
}

/** @brief Picks a random undamaged unit from a linked list weighted by unit size (+0x84), or 0 on a dud roll.
 *  @note [asm] DOS VA 0x74897, 275 bytes. */
EngineeringUnit *units_pick_random_target(ListNode *self)
{
  int hi;
  uint roll;
  int lo;
  int intact_weight;
  int total_weight;
  ListNode *node;
  EngineeringUnit *unit;
  EngineeringUnit *chosen;

  hi = 0;
  intact_weight = 0;
  total_weight = 0;
  for (node = self; node != 0; node = node->next) {
    unit = (EngineeringUnit *)node->data;
    total_weight += unit->weight;
    if (unit->damage == 0) {
      intact_weight += unit->weight;
    }
  }
  roll = util_random_below((intact_weight >> 1) + intact_weight);
  if ((int)roll > total_weight) {
    mono_print("Dud.\n");
    return 0;
  }
  chosen = 0;
  lo = 0;
  hi = lo;
  for (node = self; node != 0; node = node->next) {
    unit = (EngineeringUnit *)node->data;
    if (unit->damage == 0) {
      hi += unit->weight;
    }
    if ((int)roll < hi && (int)roll > lo) {
      chosen = unit;
      break;
    }
    lo = hi;
  }
  return chosen;
}

/** @brief Clears the damage of the first n units of an array.
 *  @note DOS VA 0x749aa, 61 bytes. */
void units_clear_damage(EngineeringUnit *units,uint count)

{
  uint i;
  
  for (i = 0; i < count; i++) {
    units[i].damage = 0;
  }
  return;
}

/** @brief Filters a linked list of system units, returning a new list of units matching deck/zone zone.
 *  @note [asm] Mac TrekGame.ppc: 0x12ca68; DOS VA 0x749e7, 98 bytes. */
ListNode *units_filter_by_zone(ListNode *units,int zone)
{
  EngineeringUnit *unit;
  ListNode *node;
  ListNode *result;

  result = 0;
  for (node = units; node != 0; node = node->next) {
    unit = (EngineeringUnit *)node->data;
    if (unit->zone == zone) {
      result = lists_push_front(result, unit);
    }
  }
  return result;
}

/** @brief Clears the damage of all units but the first; 0 is the player's ship.
 *  @note DOS VA 0x74a49, 87 bytes. */
void units_repair_all(SHIPUNIT *self)

{
  uint i;
  EngineeringUnit *units;
  
  DEFAULT_SHIP(self);
  units = self->units;
  for (i = 1; i < self->unit_count; i++) {
    units[i].damage = 0;
  }
  return;
}

/** @brief Fires up to two phaser banks on a ship, optionally draining bank energy, and returns total damage / 4.
 *  @note [asm] DOS VA 0x74aa0, 263 bytes. */
int SHIPUNIT::fire_phaser_banks(float fraction,int distance,char drain)
{
  int i;
  float need;
  int total;
  int fired;
  EngineeringUnit *u;

  u = 0;
  fired = 0;
  total = 0;
  need = 0;
  i = 0;
  for (; i < this->unit_count; i++) {
    u = (EngineeringUnit *)this->units[i].name;
    if (u->type == UNIT_PHASER) {
      need = u->discharge_interval * fraction;
      if (u->power < need) {
        need = u->power;
      }
      total += weapons_beam_damage(distance,need);
      if (drain != (char)0) {
        u->power -= need;
      }
      fired++;
      mono_print("Phaser bank %s delivered %d energy\n",u,u->power);
      if (fired >= 2) break;
    }
  }
  return total >> 2;
}

/** units_control_audio: marks a channel as free and drops its queue. */
#define FREE_CHANNEL() \
  g_unit_audio_slots[slot].speaker_id = -1; \
  g_unit_audio_slots[slot].state = CHANNEL_FREE; \
  if (g_unit_audio_slots[slot].queue != 0) { \
    lists_free(g_unit_audio_slots[slot].queue, (ListRelease)mem_free); \
  } \
  g_unit_audio_slots[slot].queue = 0

/** units_control_audio: stops the sound of a channel; a stream is freed too. */
#define STOP_CHANNEL_SOUND() \
  sound_stop((AudioSample *)(g_unit_audio_slots[slot].sample)); \
  if (g_unit_audio_slots[slot].state == CHANNEL_STREAM || g_unit_audio_slots[slot].state == CHANNEL_STREAM_B) { \
    sound_free_sample((AudioSample *)(g_unit_audio_slots[slot].sample)); \
  }

/** units_control_audio: notes what the channel plays. */
#define CHANNEL_STARTED(new_state) \
  g_unit_audio_slots[slot].state = new_state; \
  g_unit_audio_slots[slot].start_time = g_game_clock; \
  g_unit_audio_slots[slot].speaker_id = speaker; \
  g_last_unit_audio_slot = slot

/** units_control_audio: finds a free channel and sets the volume of the speaker, or returns 0. */
#define TAKE_CHANNEL() \
  if (resource == 0) { \
    return 0; \
  } \
  slot = audio_channel_find_free(priority); \
  if (slot == -1) { \
    g_last_unit_audio_slot = -1; \
    return 0; \
  } \
  sound_set_pan(0, g_unit_speaker_volumes[speaker])

/** The 3 voice channels (sample, speaker, state, start time, queue). [asm] (DOS 0x164be4) */
extern AudioChannel g_unit_audio_slots[];  /**< DOS 0x164be4 */
/** Per-speaker volume table. [asm] (DOS 0x164c20) */
extern int g_unit_speaker_volumes[];  /**< DOS 0x164c20 */
/** Index (0..2) of the channel new queued cues chain onto. [asm] (DOS 0x164be0) */
extern int g_last_unit_audio_slot;  /**< DOS 0x164be0 */


/** Play, replace, or release audio in the shared unit sound slots.
 *  @note DOS VA 0x74bb4, 1244 bytes. */
char *units_control_audio(char *resource, int mode, int speaker, unsigned char priority, unsigned long volume)
{
  if (mode == 0 && !g_ambient_enabled) {
    return 0;
  }
  if (!g_sound_enabled) {
    return 0;
  }

  switch (mode) {
    int slot;  /* Shared by the playback and cleanup branches. */
  case UNIT_AUDIO_STREAM_LOOP:
    TAKE_CHANNEL();
    g_unit_audio_slots[slot].sample = sound_open_stream(0, resource, 1, 0, volume);
    CHANNEL_STARTED(mode);
    return (char *)g_unit_audio_slots[slot].sample;
  case UNIT_AUDIO_STOP_ONE:
    if (resource == 0) {
      return 0;
    }
    for (slot = 0; slot < UNIT_CHANNELS; slot++) {
      if (g_unit_audio_slots[slot].sample == (AudioSample *)resource) {
        STOP_CHANNEL_SOUND();
        FREE_CHANNEL();
        g_unit_audio_slots[slot].sample = 0;
        return 0;
      }
    }
    break;
  case UNIT_AUDIO_AMBIENT:
    if (resource == 0 || !*resource) {
      return 0;
    }
    sounds_load_ambient_track(resource, 1, 0, g_music_volume);
    g_last_unit_audio_slot = -1;
    return 0;
  case UNIT_AUDIO_SAMPLE:
    TAKE_CHANNEL();
    sound_play((AudioSample *)resource, volume);
    g_unit_audio_slots[slot].sample = (AudioSample *)resource;
    CHANNEL_STARTED(CHANNEL_SAMPLE);
    return resource;
  case UNIT_AUDIO_STREAM:
  case UNIT_AUDIO_STREAM_KEPT:
    TAKE_CHANNEL();
    g_unit_audio_slots[slot].sample = sound_open_stream(0, resource, 0, 0, volume);
    CHANNEL_STARTED(mode);
    return (char *)g_unit_audio_slots[slot].sample;
  case UNIT_AUDIO_STOP_ALL:
    for (slot = 0; slot < UNIT_CHANNELS; slot++) {
      if (g_unit_audio_slots[slot].sample != 0) {
        STOP_CHANNEL_SOUND();
        g_unit_audio_slots[slot].sample = 0;
      }
      FREE_CHANNEL();
    }
    lists_free(g_delayed_cues, (ListRelease)mem_free);
    g_delayed_cues = 0;
    g_last_unit_audio_slot = -1;
    break;
  }
  return 0;
}

/** Play a unit voice cue now (1) or by its file name (2) unless it is still in its quiet time or already playing; the
 *  cue then stays quiet for 5 s (0x5af) plus its own gap.
 *  @note DOS VA 0x75090 [asm]. */
void sound_cue_play(int cue, unsigned char flags)
{
  AudioCueDef *c;

  if (g_sound_enabled)
    if (cue >= 0 && cue <= CUE_LAST) {
      c = &g_unit_cues[cue];
      if (c->cooldown_until <= g_game_clock)
        if (!audio_speaker_is_busy(c->speaker_id)) {
          if (c->preloaded_sample != 0)
            units_control_audio((char *)c->preloaded_sample, UNIT_AUDIO_SAMPLE, c->speaker_id, flags, shiploop_get_sound_volume());
          else
            units_control_audio(c->filename, UNIT_AUDIO_STREAM, c->speaker_id, flags, shiploop_get_sound_volume());
          c->cooldown_until = g_game_clock + SECONDS(5) + c->cooldown;
        }
    }
}
