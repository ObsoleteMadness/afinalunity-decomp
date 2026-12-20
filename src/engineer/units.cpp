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

void reactor_warning(int param_1,int param_2,uint param_3)

{
  if (param_3 < 9) {
    if (param_3 < 3) {
      if (param_3 == 1) {
        sound_cue_play(0x6b,0);
        sound_cue_queue(0x47,0);
        sound_cue_queue(0x4e,0);
        g_space_mode = 0x1fe;
        DAT_00210df8 = 1;
      }
    }
    else if (param_3 <= 3) {
      sound_cue_play(0x47,0);
      sound_cue_queue(0x4d,0);
    }
    else if ((4 < param_3) && (param_3 <= 6)) {
      sound_cue_play(0x6b,0);
      sound_cue_queue(0x47,0);
      sound_cue_queue(0x4c,0);
    }
  }
  else if (param_3 <= 0xb) {
    sound_cue_play(0x6b,0);
    sound_cue_queue(0x47,0);
    sound_cue_queue(0x48,0);
  }
  else if (param_3 < 0x13) {
    if ((0xd < param_3) && (param_3 <= 0x10)) {
      sound_cue_play(0x6b,0);
      sound_cue_queue(0x47,0);
      sound_cue_queue(0x4b,0);
    }
  }
  else if (param_3 <= 0x15) {
    sound_cue_play(0x6b,0);
    sound_cue_queue(0x47,0);
    sound_cue_queue(0x49,0);
  }
  else if ((0x1c < param_3) && (param_3 <= 0x1f)) {
    sound_cue_play(0x6b,0);
    sound_cue_queue(0x47,0);
    if (param_1 == 1) {
      sound_cue_queue(0x4a,0);
    }
  }
  if ((param_2 <= 0x34) && (0x2f < param_2)) {
    sound_cue_play(0x6b,1);
    if (param_1 == 1) {
      sound_cue_play(99,1);
    }
    else {
      sound_cue_play(0x67,1);
    }
  }
  else if ((param_2 < 0x17) && (0x1b < param_2)) {
    sound_cue_play(0x6b,1);
    if (param_1 == 1) {
      sound_cue_play(100,1);
    }
    else {
      sound_cue_play(0x68,1);
    }
  }
  else if ((param_2 < 0xe) && (10 < param_2)) {
    sound_cue_play(0x6b,1);
    if (param_1 == 1) {
      sound_cue_play(0x65,1);
    }
    else {
      sound_cue_play(0x69,1);
    }
  }
  else if (param_2 < 1) {
    sound_cue_play(0x6b,1);
    if (param_1 == 1) {
      sound_cue_play(0x66,1);
    }
    else {
      sound_cue_play(0x6a,1);
    }
  }
  return;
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
  pvStack_1c = _ncalloc(param_1 * 0x9c,0xf8686);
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
int units_74aa0(int param_1,undefined4 param_2,undefined4 param_3,char param_4)

{
  int extraout_EAX;
  int iVar1;
  int local_2c;
  int local_28;
  uint uStack_24;
  int local_20;
  int iStack_1c;
  int iStack_18;
  int local_14;
  
  local_14 = 0;
  iStack_18 = 0;
  iStack_1c = 0;
  local_20 = 0;
  for (uStack_24 = 0; uStack_24 < *(uint *)(param_1 + 0x24); uStack_24++) {
    iVar1 = *(int *)(param_1 + 0x20) + uStack_24 * 0x9c;
    if (*(int *)(iVar1 + 0x20) == 1) {
      iStack_1c = iStack_1c + weapons_88b7d(param_3,(int)ROUND(__CHP(g_x87_lost)));
      if (!!(param_4)) {
        *(int *)(extraout_EAX + 0x30) = (int)ROUND(__CHP(g_x87_lost));
      }
      iStack_18++;
      mono_print("Phaser bank %s delivered %d energy\n",iVar1,*(undefined4 *)(iVar1 + 0x30));
      if (1 < iStack_18) break;
    }
  }
  return iStack_1c >> 2;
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
void sound_cue_play(int param_1,uint param_2)

{
  undefined4 *puVar4;
  int local_14;
  
  if (((!!(DAT_00189558)) && (-1 < param_1)) && (param_1 <= 0x83)) {
    local_14 = param_1 * 0x14;
    puVar4 = (undefined4 *)(&DAT_00164c4c + local_14);
    if ((*(int *)(&DAT_00164c58 + local_14) <= g_game_clock) && (!(audio_759d9(*puVar4)))) {
      if (*(int *)(&DAT_00164c54 + local_14) != 0) {
        units_control_audio(*(undefined4 *)(&DAT_00164c54 + local_14),1,*puVar4,param_2 & 0xff,shiploop_get_dat_102ac4());
      }
      else {
        units_control_audio((&PTR_s_cm_286_VAC_00164c50)[param_1 * 5],2,*puVar4,param_2 & 0xff,shiploop_get_dat_102ac4());
      }
      *(int *)(&DAT_00164c58 + local_14) = g_game_clock + 0x5af + *(int *)(&DAT_00164c5c + local_14);
    }
  }
  return;
}
