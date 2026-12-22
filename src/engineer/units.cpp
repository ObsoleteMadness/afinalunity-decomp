/** @file units.cpp */

#define NOPROTO_sound_open_stream
#define NOPROTO_sounds_load_ambient_track

#include "platform.h"
#include "audio_channel.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern undefined4 g_engineering_env;  /**< DOS 0x1896a0 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern undefined4 g_player_ship;  /**< DOS 0x1896a8 */

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] (DOS 0x102ac0) */
extern undefined4 g_music_volume;  /**< DOS 0x102ac0 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern undefined4 g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] (DOS 0x189558) */
extern undefined1 g_sound_enabled;  /**< DOS 0x189558 */

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] (DOS 0x189559) */
extern undefined1 g_ambient_enabled;  /**< DOS 0x189559 */

/** Head of the list of DelayedAudioCue nodes waiting for their play_time. [asm] (DOS 0x210d4c) */
extern undefined4 g_delayed_cues;  /**< DOS 0x210d4c */


/** @brief Moves a reactor unit's power one step towards its target and updates its gauge.
 *  @note DOS VA 0x73f02, 658 bytes. */
void units_update_reactor(int ship, int unit)
{
  int *gauge;
  int step;

  gauge = *(int **)(unit + 0x88);
  if (*(int *)(unit + 0x60) > 0) {
    if (gauge != 0) {
      gauge[0] = 0;
      gauge[1] = 0;
    }
    return;
  }
  if (ship != g_player_ship || *(char *)(g_engineering_env + 0xac) != (char)0)
  if ((int)g_game_clock > *(int *)(unit + 0x58)) {
    if (*(int *)(unit + 0x98) != 0 && *(int *)(unit + 0x98) != *(int *)(unit + 0x30)) {
      if (*(int *)(unit + 0x90) != 0)
        *(int *)(unit + 0x98) = *(int *)(unit + 0x98) < *(int *)(unit + 0x90) ? *(int *)(unit + 0x98) : *(int *)(unit + 0x90);
      *(int *)(unit + 0x34) > *(int *)(unit + 0x98) ? (*(int *)(unit + 0x34))-- :
        *(int *)(unit + 0x34) < *(int *)(unit + 0x98) ? (*(int *)(unit + 0x34))++ : *(int *)(unit + 0x34);
      *(int *)(unit + 0x34) = *(int *)(unit + 0x34) > 0 ? *(int *)(unit + 0x34) : 0;
      *(int *)(unit + 0x34) = *(int *)(unit + 0x34) < *(int *)(unit + 0x38) ? *(int *)(unit + 0x34) : *(int *)(unit + 0x38);
    }
  }
  if (*(int *)(unit + 0x34) > *(int *)(unit + 0x30)) {
    if ((int)g_game_clock > *(int *)(unit + 0x58)) {
    if (*(int *)(unit + 0x30) < *(int *)(unit + 0x38)) {
      step = (int)((double)((int)g_game_clock - *(int *)(unit + 0x58)) / (double)*(int *)(unit + 0x40) + 0.5);
      ++step;
      step = step < 5 ? step : 5;
      *(int *)(unit + 0x30) += step;
      *(int *)(unit + 0x58) = g_game_clock + *(int *)(unit + 0x40);
    }
    }
  } else if (*(int *)(unit + 0x34) < *(int *)(unit + 0x30)) {
    if ((int)g_game_clock > *(int *)(unit + 0x58)) {
      (*(int *)(unit + 0x30))--;
      *(int *)(unit + 0x58) = g_game_clock + *(int *)(unit + 0x40);
    }
  }
  if (gauge != 0) {
    gauge[1] = (int)((double)*(int *)(unit + 0x30) / (double)*(int *)(unit + 0x38) * 100.0);
    if (*(char *)(g_engineering_env + 0xac) != (char)0)
      gauge[0] = (int)((double)*(int *)(unit + 0x34) / (double)*(int *)(unit + 0x38) * 100.0);
  }
}

/** @brief Sets the commanded power of all undamaged units of a type to a percentage of their maximum, at most the reserved level.
 *  @note DOS VA 0x74194, 239 bytes. */
struct PoweredUnit { char reserved_00[0x20]; int type; char reserved_24[0x14]; int max_power; char reserved_3c[0x24]; int damage; char reserved_64[0xc]; int repair_total; char reserved_74[0x1c]; int power_limit; int repair_target; int requested_power; };
struct ShipUnitTable { char reserved_00[0x20]; PoweredUnit *units; int count; };
/** @brief Sets the commanded power of all undamaged units of a type to a percentage of their maximum, at most the reserved level. */
void units_command_power_by_type(ShipUnitTable *sys, int key, int amount)
{
  PoweredUnit *u;
  int v;
  int i;
  float f;
  f = (float)(double)amount / 100.0;
  for (i = 0; i < sys->count; i++) {
    u = &sys->units[i];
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
        u = &sys->units[i];
      } while (u->type == key);
      break;
    }
  }
}

/** @brief Sets the target power of all units of a type to a percentage of their maximum.
 *  @note DOS VA 0x74283, 216 bytes. */
void units_set_target_by_type(ShipUnitTable *sys, int key, int amount)
{
  PoweredUnit *u;
  int t;
  int i;
  float f;
  int v;
  f = (float)(double)amount / 100.0;
  for (i = 0; i < sys->count; i++) {
    u = &sys->units[i];
    if (u->type == key) {
      do {
        if (u->damage != 0) {
          t = (int)(u->repair_total * f);
          if (u->repair_target < t)
            v = u->repair_target;
          else
            v = (int)(u->repair_total * f);
          u->repair_target = v;
        }
        ++i;
        u = &sys->units[i];
      } while (u->type == key);
      break;
    }
  }
}

/** One unit voice cue (0x14 bytes). */
struct UnitCue {
  int id;                  /**< speaker / sample id */
  char *file;              /**< +4: voice file played by name */
  char *sample;            /**< +8: a loaded sample, or 0 */
  int next_time;           /**< +0xc: quiet until this game clock */
  int gap;                 /**< +0x10: extra quiet time after it plays */
};

extern UnitCue g_unit_cues[0x84];     /**< DOS 0x164c4c */
extern char g_unit_audio_enabled;     /**< DOS 0x189558 */
void sound_cue_play(int cue, unsigned char flags);

/** Announce the warp-core breach countdown: the stage (seconds left) picks the warning voices, and stage 1 ends the
 *  game (g_space_mode = 0x1fe); the countdown value adds the "time to breach" line for side 1 or the other side.  Two of
 *  the countdown ranges can never match (as the original).
 *  @note DOS VA 0x7435b [asm]. */
void reactor_warning(int side, int countdown, unsigned int stage)
{
  switch (stage) {
  case 0x1d:
  case 0x1e:
  case 0x1f:
    sound_cue_play(0x6b, 0);
    sound_cue_queue(0x47, 0);
    if (side == 1)
      sound_cue_queue(0x4a, 0);
    break;
  case 0x13:
  case 0x14:
  case 0x15:
    sound_cue_play(0x6b, 0);
    sound_cue_queue(0x47, 0);
    sound_cue_queue(0x49, 0);
    break;
  case 0xe:
  case 0xf:
  case 0x10:
    sound_cue_play(0x6b, 0);
    sound_cue_queue(0x47, 0);
    sound_cue_queue(0x4b, 0);
    break;
  case 9:
  case 0xa:
  case 0xb:
    sound_cue_play(0x6b, 0);
    sound_cue_queue(0x47, 0);
    sound_cue_queue(0x48, 0);
    break;
  case 5:
  case 6:
    sound_cue_play(0x6b, 0);
    sound_cue_queue(0x47, 0);
    sound_cue_queue(0x4c, 0);
    break;
  case 3:
    sound_cue_play(0x47, 0);
    sound_cue_queue(0x4d, 0);
    break;
  case 1:
    sound_cue_play(0x6b, 0);
    sound_cue_queue(0x47, 0);
    sound_cue_queue(0x4e, 0);
    g_space_mode = 0x1fe;
    g_reactor_warning_active = 1;
    break;
  default:
    break;
  }
  if (countdown <= 0x34 && countdown > 0x2f) {
    sound_cue_play(0x6b, 1);
    if (side == 1)
      sound_cue_play(0x63, 1);
    else
      sound_cue_play(0x67, 1);
  } else if (countdown < 0x17 && countdown > 0x1b) {
    sound_cue_play(0x6b, 1);
    if (side == 1)
      sound_cue_play(0x64, 1);
    else
      sound_cue_play(0x68, 1);
  } else if (countdown < 0xe && countdown > 0xa) {
    sound_cue_play(0x6b, 1);
    if (side == 1)
      sound_cue_play(0x65, 1);
    else
      sound_cue_play(0x69, 1);
  } else if (countdown <= 0) {
    sound_cue_play(0x6b, 1);
    if (side == 1)
      sound_cue_play(0x66, 1);
    else
      sound_cue_play(0x6a, 1);
  }
}

/** @brief Updates a unit's actual power gauge (+4) from its current power level (+0x30).
 *  @note [asm] DOS VA 0x74653, 176 bytes. */
void units_update_power_gauge(int unit, int *gauge)
{
  int diff;
  int cur;
  int limit;

  limit = (int)(1.0 / (double)*(int *)(unit + 0x38) * 100.0);
  cur = (int)((double)*(int *)(unit + 0x30) / (double)*(int *)(unit + 0x38) * 100.0);
  diff = gauge[0] - cur;
  if (diff != 0) {
    if (((diff > 0) ? diff : -diff) < limit) {
      cur += (diff > 0) ? 1 : ((diff < 0) ? -1 : 0);
    }
  }
  gauge[1] = cur;
}

/** @brief Updates a unit's requested power gauge (+0) from its target power level (+0x34).
 *  @note [asm] DOS VA 0x74703, 176 bytes. */
void units_update_request_gauge(int unit, int *gauge)
{
  int diff;
  int cur;
  int limit;

  limit = (int)(1.0 / (double)*(int *)(unit + 0x38) * 100.0);
  cur = (int)((double)*(int *)(unit + 0x34) / (double)*(int *)(unit + 0x38) * 100.0);
  diff = gauge[1] - cur;
  if (diff != 0) {
    if (((diff > 0) ? diff : -diff) < limit) {
      cur += (diff > 0) ? 1 : ((diff < 0) ? -1 : 0);
    }
  }
  gauge[0] = cur;
}

int units_clear_damage(...);
/** @brief Allocates and initializes an array of system unit records.
 *  @note [asm] DOS VA 0x747c0, 133 bytes. */
void * units_create(int count)
{
  void *units;
  int bytes;

  units = (void *)0;
  bytes = count * 0x9c;
  units = mem_alloc(bytes, "SYSUNIT", "..\\engineer\\units.cpp", 0x2b);
  if (units == (void *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "MALLOC of System Units failed!", "..\\engineer\\units.cpp", 0x2f);
    return (void *)0;
  }
  units_clear_damage(units, count);
  return units;
}

/** @brief Frees a ship's unit array; 0 is the player's ship.
 *  @note DOS VA 0x74845, 82 bytes. */
void units_free(int self)

{
  if (self == 0) {
    self = g_player_ship;
  }
  if (*(int *)(self + 0x20) != 0) {
    mem_free(*(undefined4 *)(self + 0x20),"..\\engineer\\units.cpp",0x42);
    *(undefined4 *)(self + 0x20) = 0;
    *(undefined4 *)(self + 0x24) = 0;
  }
  return;
}

/** @brief Picks a random undamaged unit from a linked list weighted by unit size (+0x84), or 0 on a dud roll.
 *  @note [asm] DOS VA 0x74897, 275 bytes. */
int units_pick_random_target(Menu *self)
{
  int hi;
  uint roll;
  int lo;
  int intact_weight;
  int total_weight;
  Menu *node;
  int unit;
  int chosen;

  hi = 0;
  intact_weight = 0;
  total_weight = 0;
  for (node = self; node != (Menu *)0; node = node->next) {
    unit = *(int *)node;
    total_weight += *(int *)(unit + 0x84);
    if (*(int *)(unit + 0x60) == 0) {
      intact_weight += *(int *)(unit + 0x84);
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
  for (node = self; node != (Menu *)0; node = node->next) {
    unit = *(int *)node;
    if (*(int *)(unit + 0x60) == 0) {
      hi += *(int *)(unit + 0x84);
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
void units_clear_damage(int units,uint count)

{
  uint i;
  
  for (i = 0; i < count; i++) {
    *(undefined4 *)(i * 0x9c + units + 0x60) = 0;
  }
  return;
}

/** @brief Filters a linked list of system units, returning a new list of units matching deck/zone zone.
 *  @note [asm] Mac TrekGame.ppc: 0x12ca68; DOS VA 0x749e7, 98 bytes. */
int * units_filter_by_zone(int *units,int zone)
{
  int unit;
  int *node;
  Menu *result;

  result = (Menu *)0;
  for (node = units; node != (int *)0; node = (int *)node[2]) {
    unit = *node;
    if (*(int *)(unit + 0x28) == zone) {
      result = (Menu *)lists_push_front(result, unit);
    }
  }
  return (int *)result;
}

/** @brief Clears the damage of all units but the first; 0 is the player's ship.
 *  @note DOS VA 0x74a49, 87 bytes. */
void units_repair_all(int self)

{
  uint i;
  int units;
  
  if (self == 0) {
    self = g_player_ship;
  }
  units = *(int *)(self + 0x20);
  for (i = 1; i < *(uint *)(self + 0x24); i++) {
    *(undefined4 *)(i * 0x9c + units + 0x60) = 0;
  }
  return;
}

/** @brief Fires up to two phaser banks on a ship, optionally draining bank energy, and returns total damage / 4.
 *  @note [asm] DOS VA 0x74aa0, 263 bytes. */
int units_fire_phaser_banks(int self,float fraction,int distance,char drain)
{
  int i;
  float need;
  int total;
  int fired;
  int u;

  u = 0;
  fired = 0;
  total = 0;
  need = 0;
  i = 0;
  for (; (uint)i < *(uint *)(self + 0x24); i++) {
    u = *(int *)(self + 0x20) + i * 0x9c;
    if (*(int *)(u + 0x20) == 1) {
      need = *(int *)(u + 0x44) * fraction;
      if (*(int *)(u + 0x30) < need) {
        need = *(int *)(u + 0x30);
      }
      total += weapons_beam_damage(distance,(int)need);
      if (drain != (char)0) {
        *(int *)(u + 0x30) -= need;
      }
      fired++;
      mono_print("Phaser bank %s delivered %d energy\n",u,*(undefined4 *)(u + 0x30));
      if (fired >= 2) break;
    }
  }
  return total >> 2;
}

/** The 3 voice channels (sample, speaker, state, start time, queue). [asm] (DOS 0x164be4) */
extern AudioChannel g_unit_audio_slots[];  /**< DOS 0x164be4 */
/** Per-speaker volume table. [asm] (DOS 0x164c20) */
extern unsigned int g_unit_speaker_volumes[];  /**< DOS 0x164c20 */
/** Index (0..2) of the channel new queued cues chain onto. [asm] (DOS 0x164be0) */
extern undefined4 g_last_unit_audio_slot;  /**< DOS 0x164be0 */

void *sound_open_stream(int slot, char *res, unsigned char loop, int flags, unsigned long volume);
void sounds_load_ambient_track(char *res, unsigned char loop, int flags, unsigned long volume);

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
  case 5:
    if (resource == 0) {
      return 0;
    }
    slot = audio_channel_find_free(priority);
    if (slot == -1) {
      g_last_unit_audio_slot = -1;
      return 0;
    }
    sound_set_pan(0, g_unit_speaker_volumes[speaker]);
    g_unit_audio_slots[slot].sample = sound_open_stream(0, resource, 1, 0, volume);
    g_unit_audio_slots[slot].state = mode;
    g_unit_audio_slots[slot].start_time = g_game_clock;
    g_unit_audio_slots[slot].speaker_id = speaker;
    g_last_unit_audio_slot = slot;
    return (char *)g_unit_audio_slots[slot].sample;
  case 6:
    if (resource == 0) {
      return 0;
    }
    for (slot = 0; slot < 3; slot++) {
      if (g_unit_audio_slots[slot].sample == resource) {
        sound_stop(g_unit_audio_slots[slot].sample);
        if (g_unit_audio_slots[slot].state == 2 || g_unit_audio_slots[slot].state == 5) {
          sound_free_sample(g_unit_audio_slots[slot].sample);
        }
        g_unit_audio_slots[slot].speaker_id = -1;
        g_unit_audio_slots[slot].state = -1;
        if (g_unit_audio_slots[slot].queue != 0) {
          lists_free(g_unit_audio_slots[slot].queue, mem_free);
        }
        g_unit_audio_slots[slot].queue = 0;
        g_unit_audio_slots[slot].sample = 0;
        return 0;
      }
    }
    break;
  case 0:
    if (resource == 0 || !*resource) {
      return 0;
    }
    sounds_load_ambient_track(resource, 1, 0, g_music_volume);
    g_last_unit_audio_slot = -1;
    return 0;
  case 1:
    if (resource == 0) {
      return 0;
    }
    slot = audio_channel_find_free(priority);
    if (slot == -1) {
      g_last_unit_audio_slot = -1;
      return 0;
    }
    sound_set_pan(0, g_unit_speaker_volumes[speaker]);
    sound_play(resource, volume);
    g_unit_audio_slots[slot].sample = resource;
    g_unit_audio_slots[slot].state = 1;
    g_unit_audio_slots[slot].start_time = g_game_clock;
    g_unit_audio_slots[slot].speaker_id = speaker;
    g_last_unit_audio_slot = slot;
    return resource;
  case 2:
  case 4:
    if (resource == 0) {
      return 0;
    }
    slot = audio_channel_find_free(priority);
    if (slot == -1) {
      g_last_unit_audio_slot = -1;
      return 0;
    }
    sound_set_pan(0, g_unit_speaker_volumes[speaker]);
    g_unit_audio_slots[slot].sample = sound_open_stream(0, resource, 0, 0, volume);
    g_unit_audio_slots[slot].state = mode;
    g_unit_audio_slots[slot].start_time = g_game_clock;
    g_unit_audio_slots[slot].speaker_id = speaker;
    g_last_unit_audio_slot = slot;
    return (char *)g_unit_audio_slots[slot].sample;
  case 3:
    for (slot = 0; slot < 3; slot++) {
      if (g_unit_audio_slots[slot].sample != 0) {
        sound_stop(g_unit_audio_slots[slot].sample);
        if (g_unit_audio_slots[slot].state == 2 || g_unit_audio_slots[slot].state == 5) {
          sound_free_sample(g_unit_audio_slots[slot].sample);
        }
        g_unit_audio_slots[slot].sample = 0;
      }
      g_unit_audio_slots[slot].speaker_id = -1;
      g_unit_audio_slots[slot].state = -1;
      if (g_unit_audio_slots[slot].queue != 0) {
        lists_free(g_unit_audio_slots[slot].queue, mem_free);
      }
      g_unit_audio_slots[slot].queue = 0;
    }
    lists_free(g_delayed_cues, mem_free);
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
  UnitCue *c;

  if (g_unit_audio_enabled)
    if (cue >= 0 && cue <= 0x83) {
      c = (UnitCue *)((char *)g_unit_cues + cue * 0x14);
      if (c->next_time <= (int)g_game_clock)
        if (!audio_speaker_is_busy(c->id)) {
          if (c->sample != 0)
            units_control_audio(c->sample, 1, c->id, flags, shiploop_get_sound_volume());
          else
            units_control_audio(c->file, 2, c->id, flags, shiploop_get_sound_volume());
          c->next_time = g_game_clock + 0x5af + c->gap;
        }
    }
}
