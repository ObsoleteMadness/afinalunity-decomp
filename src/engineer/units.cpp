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

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra DAT_001896a0 (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] Was Ghidra DAT_00102ac0 (DOS 0x102ac0). */
#define g_music_volume (DAT_00102ac0)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] Was Ghidra DAT_00189558 (DOS 0x189558). */
#define g_audio_enabled (DAT_00189558)

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] Was Ghidra DAT_00189559 (DOS 0x189559). */
#define g_ambient_audio_enabled (DAT_00189559)

/** Head of the list of DelayedAudioCue nodes waiting for their play_time. [asm] Was Ghidra DAT_00210d4c (DOS 0x210d4c). */
#define g_delayed_cues (DAT_00210d4c)


/** @brief (not yet identified)
 *  @note DOS VA 0x73f02, 658 bytes. */
void units_73f02(int ship, int unit)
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

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74194, 239 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
struct UnitRec74 { char p0[0x20]; int k20; char p24[0x14]; int f38; char p3c[0x24]; int f60; char p64[0xc]; int f70; char p74[0x1c]; int f90; int f94; int f98; };
struct UnitSys74 { char p0[0x20]; UnitRec74 *units; int count; };
void units_74194(UnitSys74 *sys, int key, int amount)
{
  UnitRec74 *u;
  int v;
  int i;
  float f;
  f = (float)(double)amount / 100.0;
  for (i = 0; i < sys->count; i++) {
    u = &sys->units[i];
    if (u->k20 == key) {
      do {
        if (u->f60 == 0)
          u->f98 = (int)(u->f38 * f);
        if (u->f90 != 0) {
          if (u->f98 < u->f90)
            v = u->f98;
          else
            v = u->f90;
          u->f98 = v;
        }
        ++i;
        u = &sys->units[i];
      } while (u->k20 == key);
      break;
    }
  }
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74283, 216 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
void units_74283(UnitSys74 *sys, int key, int amount)
{
  UnitRec74 *u;
  int t;
  int i;
  float f;
  int v;
  f = (float)(double)amount / 100.0;
  for (i = 0; i < sys->count; i++) {
    u = &sys->units[i];
    if (u->k20 == key) {
      do {
        if (u->f60 != 0) {
          t = (int)(u->f70 * f);
          if (u->f94 < t)
            v = u->f94;
          else
            v = (int)(u->f70 * f);
          u->f94 = v;
        }
        ++i;
        u = &sys->units[i];
      } while (u->k20 == key);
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
void units_74653(int unit, int *gauge)
{
  int step;
  int t;
  int diff;
  int cur;
  int limit;

  limit = (int)(1.0 / (double)*(int *)(unit + 0x38) * 100.0);
  cur = (int)((double)*(int *)(unit + 0x30) / (double)*(int *)(unit + 0x38) * 100.0);
  diff = gauge[0] - cur;
  if (diff != 0) {
    if (((diff > 0) ? diff : -diff) < limit) {
      if (diff <= 0) {
        if (diff < 0) {
          t = -1;
        }
        else {
          t = 0;
        }
        step = t;
      }
      else {
        step = 1;
      }
      cur += step;
    }
  }
  gauge[1] = cur;
}

/** @brief Updates a unit's requested power gauge (+0) from its target power level (+0x34).
 *  @note [asm] DOS VA 0x74703, 176 bytes. */
void units_74703(int unit, int *gauge)
{
  int step;
  int t;
  int diff;
  int cur;
  int limit;

  limit = (int)(1.0 / (double)*(int *)(unit + 0x38) * 100.0);
  cur = (int)((double)*(int *)(unit + 0x34) / (double)*(int *)(unit + 0x38) * 100.0);
  diff = gauge[1] - cur;
  if (diff != 0) {
    if (((diff > 0) ? diff : -diff) < limit) {
      if (diff <= 0) {
        if (diff < 0) {
          t = -1;
        }
        else {
          t = 0;
        }
        step = t;
      }
      else {
        step = 1;
      }
      cur += step;
    }
  }
  gauge[0] = cur;
}

int units_749aa(...);
/** @brief Allocates and initializes an array of system unit records.
 *  @note [asm] DOS VA 0x747c0, 133 bytes. */
void * units_747c0(int count)
{
  void *units;
  int bytes;

  units = (void *)0;
  bytes = count * 0x9c;
  units = _ncalloc(bytes, "SYSUNIT", "..\\engineer\\units.cpp", 0x2b);
  if (units == (void *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "MALLOC of System Units failed!", "..\\engineer\\units.cpp", 0x2f);
    return (void *)0;
  }
  units_749aa(units, count);
  return units;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74845, 82 bytes. */
void units_74845(int param_1)

{
  if (param_1 == 0) {
    param_1 = g_player_ship;
  }
  if (*(int *)(param_1 + 0x20) != 0) {
    sprite_free(*(undefined4 *)(param_1 + 0x20),"..\\engineer\\units.cpp",0x42);
    *(undefined4 *)(param_1 + 0x20) = 0;
    *(undefined4 *)(param_1 + 0x24) = 0;
  }
  return;
}

/** @brief Picks a random undamaged unit from a linked list weighted by unit size (+0x84), or 0 on a dud roll.
 *  @note [asm] DOS VA 0x74897, 275 bytes. */
int units_74897(Menu *self)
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
  for (node = self; node != (Menu *)0; node = *(Menu **)((int)&node->field5_0x6 + 2)) {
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
  for (node = self; node != (Menu *)0; node = *(Menu **)((int)&node->field5_0x6 + 2)) {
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

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x749aa, 61 bytes. */
void units_749aa(int param_1,uint param_2)

{
  uint uStack_14;
  
  for (uStack_14 = 0; uStack_14 < param_2; uStack_14++) {
    *(undefined4 *)(uStack_14 * 0x9c + param_1 + 0x60) = 0;
  }
  return;
}

/** @brief Filters a linked list of system units, returning a new list of units matching deck/zone param_2.
 *  @note [asm] Mac TrekGame.ppc: 0x12ca68; DOS VA 0x749e7, 98 bytes. */
int * units_749e7(int *param_1,int param_2)
{
  int unit;
  int *node;
  Menu *result;

  result = (Menu *)0;
  for (node = param_1; node != (int *)0; node = (int *)node[2]) {
    unit = *node;
    if (*(int *)(unit + 0x28) == param_2) {
      result = (Menu *)lists_push_front(result, unit);
    }
  }
  return (int *)result;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74a49, 87 bytes. */
void units_74a49(int param_1)

{
  uint uStack_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = g_player_ship;
  }
  local_14 = *(int *)(param_1 + 0x20);
  for (uStack_18 = 1; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    *(undefined4 *)(uStack_18 * 0x9c + local_14 + 0x60) = 0;
  }
  return;
}

/** @brief Fires up to two phaser banks on a ship, optionally draining bank energy, and returns total damage / 4.
 *  @note [asm] DOS VA 0x74aa0, 263 bytes. */
int units_fire_phaser_banks(int param_1,float param_2,int param_3,char param_4)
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
  for (; (uint)i < *(uint *)(param_1 + 0x24); i++) {
    u = *(int *)(param_1 + 0x20) + i * 0x9c;
    if (*(int *)(u + 0x20) == 1) {
      need = *(int *)(u + 0x44) * param_2;
      if (*(int *)(u + 0x30) < need) {
        need = *(int *)(u + 0x30);
      }
      total += weapons_beam_damage(param_3,(int)need);
      if (param_4 != (char)0) {
        float left;
        left = *(int *)(u + 0x30);
        left = left - need;
        *(int *)(u + 0x30) = (int)left;
      }
      fired++;
      mono_print("Phaser bank %s delivered %d energy\n",u,*(undefined4 *)(u + 0x30));
      if (fired >= 2) break;
    }
  }
  return total >> 2;
}

/** The 3 voice channels (sample, speaker, state, start time, queue). [asm] Was Ghidra DAT_00164be4 (DOS 0x164be4). */
#define g_unit_audio_slots ((AudioChannel *)&DAT_00164be4)
/** Per-speaker volume table. [asm] Was Ghidra DAT_00164c20 (DOS 0x164c20). */
#define g_unit_speaker_volumes ((unsigned int *)&DAT_00164c20)
/** Index (0..2) of the channel new queued cues chain onto. [asm] Was Ghidra DAT_00164be0 (DOS 0x164be0). */
#define g_last_unit_audio_slot DAT_00164be0

void *sound_open_stream(int slot, char *res, unsigned char loop, int flags, unsigned long volume);
void sounds_load_ambient_track(char *res, unsigned char loop, int flags, unsigned long volume);

/** Play, replace, or release audio in the shared unit sound slots.
 *  @note DOS VA 0x74bb4, 1244 bytes. */
char *units_control_audio(char *resource, int mode, int speaker, unsigned int priority, unsigned long volume)
{
  if (mode == 0 && !g_ambient_audio_enabled) {
    return 0;
  }
  if (!g_audio_enabled) {
    return 0;
  }

  switch (mode) {
    int slot;  /* Shared by the playback and cleanup branches. */
  case 5:
    if (resource == 0) {
      return 0;
    }
    slot = audio_75719((unsigned char)priority);
    if (slot == -1) {
      g_last_unit_audio_slot = -1;
      return 0;
    }
    sound_set_volume(0, g_unit_speaker_volumes[speaker]);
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
        sounds_tried_stop_null(g_unit_audio_slots[slot].sample);
        if (g_unit_audio_slots[slot].state == 2 || g_unit_audio_slots[slot].state == 5) {
          sound_free_sample(g_unit_audio_slots[slot].sample);
        }
        g_unit_audio_slots[slot].speaker_id = -1;
        g_unit_audio_slots[slot].state = -1;
        if (g_unit_audio_slots[slot].queue != 0) {
          lists_free(g_unit_audio_slots[slot].queue, sprite_free);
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
    slot = audio_75719((unsigned char)priority);
    if (slot == -1) {
      g_last_unit_audio_slot = -1;
      return 0;
    }
    sound_set_volume(0, g_unit_speaker_volumes[speaker]);
    sounds_play_sample(resource, volume);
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
    slot = audio_75719((unsigned char)priority);
    if (slot == -1) {
      g_last_unit_audio_slot = -1;
      return 0;
    }
    sound_set_volume(0, g_unit_speaker_volumes[speaker]);
    g_unit_audio_slots[slot].sample = sound_open_stream(0, resource, 0, 0, volume);
    g_unit_audio_slots[slot].state = mode;
    g_unit_audio_slots[slot].start_time = g_game_clock;
    g_unit_audio_slots[slot].speaker_id = speaker;
    g_last_unit_audio_slot = slot;
    return (char *)g_unit_audio_slots[slot].sample;
  case 3:
    for (slot = 0; slot < 3; slot++) {
      if (g_unit_audio_slots[slot].sample != 0) {
        sounds_tried_stop_null(g_unit_audio_slots[slot].sample);
        if (g_unit_audio_slots[slot].state == 2 || g_unit_audio_slots[slot].state == 5) {
          sound_free_sample(g_unit_audio_slots[slot].sample);
        }
        g_unit_audio_slots[slot].sample = 0;
      }
      g_unit_audio_slots[slot].speaker_id = -1;
      g_unit_audio_slots[slot].state = -1;
      if (g_unit_audio_slots[slot].queue != 0) {
        lists_free(g_unit_audio_slots[slot].queue, sprite_free);
      }
      g_unit_audio_slots[slot].queue = 0;
    }
    lists_free(g_delayed_cues, sprite_free);
    g_delayed_cues = 0;
    g_last_unit_audio_slot = -1;
    return 0;
  }
  return 0;
}

extern char * PTR_s_cm_286_VAC_00164c50;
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
        if (!audio_759d9(c->id)) {
          if (c->sample != 0)
            units_control_audio(c->sample, 1, c->id, flags, shiploop_get_dat_102ac4());
          else
            units_control_audio(c->file, 2, c->id, flags, shiploop_get_dat_102ac4());
          c->next_time = g_game_clock + 0x5af + c->gap;
        }
    }
}
