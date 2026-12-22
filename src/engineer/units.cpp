/** @file units.cpp */


#include "platform.h"
#include "audio_channel.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"


/** @brief (not yet identified)
 *  @note DOS VA 0x73f02, 658 bytes. */
void units_73f02(int param_1,int param_2)

{
  int *extraout_EAX_00;
  int extraout_EAX;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 *local_18;
  int local_14;
  
  local_18 = *(undefined4 **)(param_2 + 0x88);
  if (*(int *)(param_2 + 0x60) <= 0) {
    if ((((param_1 != DAT_001896a8) || (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0')) && (*(int *)(param_2 + 0x58) < g_game_clock)) && ((*(int *)(param_2 + 0x98) != 0 && (*(int *)(param_2 + 0x98) != *(int *)(param_2 + 0x30))))) {
      if (*(int *)(param_2 + 0x90) != 0) {
        if (*(int *)(param_2 + 0x98) < *(int *)(param_2 + 0x90)) {
          local_1c = *(undefined4 *)(param_2 + 0x98);
        }
        else {
          local_1c = *(undefined4 *)(param_2 + 0x90);
        }
        *(undefined4 *)(param_2 + 0x98) = local_1c;
      }
      if (*(int *)(param_2 + 0x98) < *(int *)(param_2 + 0x34)) {
        *(int *)(param_2 + 0x34) = *(int *)(param_2 + 0x34) + -1;
      }
      else if (*(int *)(param_2 + 0x34) < *(int *)(param_2 + 0x98)) {
        *(int *)(param_2 + 0x34) = *(int *)(param_2 + 0x34) + 1;
      }
      if (*(int *)(param_2 + 0x34) > 0) {
        local_24 = *(undefined4 *)(param_2 + 0x34);
      }
      else {
        local_24 = 0;
      }
      *(undefined4 *)(param_2 + 0x34) = local_24;
      if (*(int *)(param_2 + 0x34) < *(int *)(param_2 + 0x38)) {
        local_20 = *(undefined4 *)(param_2 + 0x34);
      }
      else {
        local_20 = *(undefined4 *)(param_2 + 0x38);
      }
      *(undefined4 *)(param_2 + 0x34) = local_20;
    }
    if (*(int *)(param_2 + 0x30) < *(int *)(param_2 + 0x34)) {
      if ((*(int *)(param_2 + 0x58) < g_game_clock) && (*(int *)(param_2 + 0x30) < *(int *)(param_2 + 0x38))) {
        local_30 = (int)ROUND(__CHP(g_x87_lost)) + 1;
        if (4 < local_30) {
          local_30 = 5;
        }
        *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + local_30;
        *(int *)(param_2 + 0x58) = g_game_clock + *(int *)(param_2 + 0x40);
      }
    }
    else if ((*(int *)(param_2 + 0x34) < *(int *)(param_2 + 0x30)) && (*(int *)(param_2 + 0x58) < g_game_clock)) {
      *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + -1;
      *(int *)(param_2 + 0x58) = g_game_clock + *(int *)(param_2 + 0x40);
    }
    if (local_18 != (undefined4 *)0x0) {
      *(int *)(extraout_EAX + 4) = (int)ROUND(__CHP(g_x87_lost));
      if (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0') {
        *extraout_EAX_00 = (int)ROUND(__CHP(g_x87_lost));
      }
    }
  }
  else if (local_18 != (undefined4 *)0x0) {
    *local_18 = 0;
    local_18[1] = 0;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74194, 239 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
void units_74194(int param_1,int param_2)

{
  int extraout_EAX;
  undefined4 uStack_20;
  int iStack_1c;
  int iStack_18;
  int local_14;
  
  iStack_18 = 0;
  while( true ) {
    if (*(int *)(param_1 + 0x24) <= iStack_18) {
      return;
    }
    iStack_1c = *(int *)(param_1 + 0x20) + iStack_18 * 0x9c;
    if (*(int *)(iStack_1c + 0x20) == param_2) break;
    iStack_18 = iStack_18 + 1;
  }
  do {
    if (*(int *)(iStack_1c + 0x60) == 0) {
      *(int *)(extraout_EAX + 0x98) = (int)ROUND(__CHP(g_x87_lost));
    }
    if (*(int *)(iStack_1c + 0x90) != 0) {
      if (*(int *)(iStack_1c + 0x98) < *(int *)(iStack_1c + 0x90)) {
        uStack_20 = *(undefined4 *)(iStack_1c + 0x98);
      }
      else {
        uStack_20 = *(undefined4 *)(iStack_1c + 0x90);
      }
      *(undefined4 *)(iStack_1c + 0x98) = uStack_20;
    }
    iStack_18 = iStack_18 + 1;
    iStack_1c = *(int *)(param_1 + 0x20) + iStack_18 * 0x9c;
  } while (*(int *)(iStack_1c + 0x20) == param_2);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74283, 216 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
void units_74283(int param_1,int param_2)

{
  int local_24;
  int iStack_20;
  int iStack_1c;
  int iStack_18;
  int local_14;
  
  iStack_18 = 0;
  while( true ) {
    if (*(int *)(param_1 + 0x24) <= iStack_18) {
      return;
    }
    iStack_1c = *(int *)(param_1 + 0x20) + iStack_18 * 0x9c;
    if (*(int *)(iStack_1c + 0x20) == param_2) break;
    iStack_18 = iStack_18 + 1;
  }
  do {
    if (*(int *)(iStack_1c + 0x60) != 0) {
      if (*(int *)(iStack_1c + 0x94) < (int)ROUND(__CHP(g_x87_lost))) {
        iStack_20 = *(int *)(iStack_1c + 0x94);
      }
      else {
        iStack_20 = (int)ROUND(__CHP(g_x87_lost));
      }
      *(int *)(iStack_1c + 0x94) = iStack_20;
    }
    iStack_18 = iStack_18 + 1;
    iStack_1c = *(int *)(param_1 + 0x20) + iStack_18 * 0x9c;
  } while (*(int *)(iStack_1c + 0x20) == param_2);
  return;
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
    DAT_00210df8 = 1;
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

/** @brief (not yet identified)
 *  @note DOS VA 0x74653, 176 bytes. */
void units_74653(undefined4 param_1,int *param_2)

{
  int iVar1;
  float10 fVar2;
  float10 fVar3;
  int local_28;
  int local_24;
  int local_20;
  int local_18;
  
  fVar2 = __CHP(g_x87_lost);
  fVar3 = __CHP(g_x87_lost);
  local_18 = (int)ROUND(fVar3);
  iVar1 = *param_2 - local_18;
  if (iVar1 != 0) {
    if (iVar1 <= 0) {
      local_20 = -iVar1;
    }
    else {
      local_20 = iVar1;
    }
    if (local_20 < (int)ROUND(fVar2)) {
      if (iVar1 > 0) {
        local_28 = 1;
      }
      else {
        if (iVar1 < 0) {
          local_24 = -1;
        }
        else {
          local_24 = 0;
        }
        local_28 = local_24;
      }
      local_18 = local_18 + local_28;
    }
  }
  param_2[1] = local_18;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x74703, 176 bytes. */
void units_74703(undefined4 param_1,int *param_2)

{
  int iVar1;
  float10 fVar2;
  float10 fVar3;
  int local_28;
  int local_24;
  int local_20;
  int local_18;
  
  fVar2 = __CHP(g_x87_lost);
  fVar3 = __CHP(g_x87_lost);
  local_18 = (int)ROUND(fVar3);
  iVar1 = param_2[1] - local_18;
  if (iVar1 != 0) {
    if (iVar1 <= 0) {
      local_20 = -iVar1;
    }
    else {
      local_20 = iVar1;
    }
    if (local_20 < (int)ROUND(fVar2)) {
      if (iVar1 > 0) {
        local_28 = 1;
      }
      else {
        if (iVar1 < 0) {
          local_24 = -1;
        }
        else {
          local_24 = 0;
        }
        local_28 = local_24;
      }
      local_18 = local_18 + local_28;
    }
  }
  *param_2 = local_18;
  return;
}

int units_749aa(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x747c0, 133 bytes. */
void * units_747c0(int param_1)

{
  void *pvStack_1c;
  int local_18;
  int local_14;
  
  local_18 = 0;
  pvStack_1c = _ncalloc(param_1 * 0x9c,"SYSUNIT","..\\engineer\\units.cpp",0x2b);
  if (pvStack_1c == (void *)0x0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","MALLOC of System Units failed!", "..\\engineer\\units.cpp",0x2f);
    pvStack_1c = (void *)0x0;
  }
  else {
    units_749aa(pvStack_1c,param_1);
  }
  return pvStack_1c;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74845, 82 bytes. */
void units_74845(int param_1)

{
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  if (*(int *)(param_1 + 0x20) != 0) {
    sprite_free(*(undefined4 *)(param_1 + 0x20),"..\\engineer\\units.cpp",0x42);
    *(undefined4 *)(param_1 + 0x20) = 0;
    *(undefined4 *)(param_1 + 0x24) = 0;
  }
  return;
}

int units_74897(Menu *self)

{
  int local_34;
  int local_30;
  uint local_2c;
  int local_28;
  int local_24;
  int local_20;
  Menu *local_1c;
  int local_18;
  int local_14;
  
  local_24 = 0;
  local_20 = 0;
  for (local_1c = self; local_1c != (Menu *)0x0;
      local_1c = *(Menu **)((int)&local_1c->field5_0x6 + 2)) {
    local_18 = *(int *)local_1c;
    local_20 = local_20 + *(int *)(local_18 + 0x84);
    if (*(int *)(local_18 + 0x60) == 0) {
      local_24 = local_24 + *(int *)(local_18 + 0x84);
    }
  }
  local_2c = util_random_below((local_24 >> 1) + local_24);
  if (local_20 < (int)local_2c) {
    mono_print("Dud.\n");
    local_34 = 0;
  }
  else {
    local_14 = 0;
    local_28 = 0;
    for (local_1c = self; local_1c != (Menu *)0x0;
        local_1c = *(Menu **)((int)&local_1c->field5_0x6 + 2)) {
      local_18 = *(int *)local_1c;
      local_30 = local_28;
      if (*(int *)(local_18 + 0x60) == 0) {
        local_30 = local_28 + *(int *)(local_18 + 0x84);
      }
      if (((int)local_2c < local_30) && (local_28 < (int)local_2c)) {
        local_14 = local_18;
        break;
      }
      local_28 = local_30;
    }
    local_34 = local_14;
  }
  return local_34;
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

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x12ca68.
 *  @note DOS VA 0x749e7, 98 bytes. */
int * units_749e7(int *param_1,int param_2)

{
  int *local_18;
  Menu *local_14;
  
  local_14 = (Menu *)0x0;
  for (local_18 = param_1; local_18 != (int *)0x0; local_18 = (int *)local_18[2]) {
    if (*(int *)(*local_18 + 0x28) == param_2) {
      local_14 = (Menu *)lists_push_front(local_14,*local_18);
    }
  }
  return (int *)local_14;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74a49, 87 bytes. */
void units_74a49(int param_1)

{
  uint uStack_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_14 = *(int *)(param_1 + 0x20);
  for (uStack_18 = 1; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    *(undefined4 *)(uStack_18 * 0x9c + local_14 + 0x60) = 0;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x74aa0, 263 bytes. */
int units_fire_phaser_banks(int param_1,float param_2,int param_3,char param_4)

{
  float left;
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

#define g_unit_audio_slots ((AudioChannel *)&DAT_00164be4)
#define g_unit_speaker_volumes ((unsigned int *)&DAT_00164c20)
#define g_last_unit_audio_slot DAT_00164be0

/** Play, replace, or release audio in the shared unit sound slots.
 *  @note DOS VA 0x74bb4, 1244 bytes. */
char *units_control_audio(char *resource, int mode, int speaker, unsigned int priority, unsigned long volume)
{
  if (mode == 0 && !DAT_00189559) {
    return 0;
  }
  if (!DAT_00189558) {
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
    sounds_226b0(0, g_unit_speaker_volumes[speaker]);
    g_unit_audio_slots[slot].sample = sound_play_sample(0, resource, 1, 0, volume);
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
          lists_for_each(g_unit_audio_slots[slot].queue, sprite_free);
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
    sounds_load_ambient_track(resource, 1, 0, DAT_00102ac0);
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
    sounds_226b0(0, g_unit_speaker_volumes[speaker]);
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
    sounds_226b0(0, g_unit_speaker_volumes[speaker]);
    g_unit_audio_slots[slot].sample = sound_play_sample(0, resource, 0, 0, volume);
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
        lists_for_each(g_unit_audio_slots[slot].queue, sprite_free);
      }
      g_unit_audio_slots[slot].queue = 0;
    }
    lists_for_each(DAT_00210d4c, sprite_free);
    DAT_00210d4c = 0;
    g_last_unit_audio_slot = -1;
    break;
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
