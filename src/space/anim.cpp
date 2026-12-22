/** @file anim.cpp */

#define NOPROTO_anim_796c8
#define NOPROTO_anim_796e9
#define NOPROTO_anim_798b1
#define NOPROTO_anim_785e7
#define NOPROTO_anim_7865d
#define NOPROTO_anim_78e8c
#define NOPROTO_anim_79164
#define NOPROTO_anim_79251
#define NOPROTO_anim_792a0
#define NOPROTO_anim_794a0
#define NOPROTO_anim_7970f
#define NOPROTO_anim_797b8
#define NOPROTO_anim_798ce
#define NOPROTO_anim_799fe
#define NOPROTO_anim_79a9b
#define NOPROTO_anim_79b53
#define NOPROTO_anim_79bf4
#define NOPROTO_anim_hail_type_had
#define NOPROTO_anim_79fb9

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "math3d.h"
#include "tactics.h"
void anim_796c8(void);
void anim_796e9(void);
void anim_798b1(void);

int runtime_b0b03(...);
int runtime_b81ec(...);
int runtime_b966c(...);
int runtime_b9744(...);
void anim_785e7(void);
void anim_7865d(void);
uint anim_78e8c(void);
void anim_79164(void);
void anim_79251(void);
void anim_792a0(void);
void anim_794a0(void);
void anim_7970f(void);
void anim_797b8(int param_1);
void anim_798ce(int param_1);
void anim_799fe(void);
void anim_79a9b(void);
void anim_79b53(int param_1);
void anim_79bf4(undefined4 param_1);
void anim_hail_type_had(void);
void anim_79fb9(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x78046, 241 bytes. */
int anim_78046(int param_1)

{
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_18 = 9999;
  local_14 = -1;
  if (param_1 == 0) {
    local_24 = -1;
  }
  else {
    if (param_1 == DAT_001896a8) {
      for (local_1c = 0; local_1c < 8; local_1c++) {
        local_20 = *(int *)(param_1 + 0x20) + local_1c * 0x9c;
        if (*(int *)(local_20 + 0x30) < local_18) {
          local_18 = *(int *)(local_20 + 0x30);
          local_14 = local_1c;
        }
      }
    }
    else {
      for (local_1c = 0; local_1c < 2; local_1c++) {
        local_20 = *(int *)(param_1 + 0x20) + local_1c * 0x9c;
        if (*(int *)(local_20 + 0x30) < local_18) {
          local_18 = *(int *)(local_20 + 0x30);
          local_14 = local_1c;
        }
      }
    }
    mono_print("%s is targeting weak shield %s\n",param_1,*(int *)(param_1 + 0x20) + local_14 * 0x9c );
    local_24 = local_14;
  }
  return local_24;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x78137, 230 bytes. */
void anim_78137(int param_1)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  
  iVar1 = *(int *)(param_1 + 0x548);
  if (((iVar1 != 0) && (*(int *)(iVar1 + 0x24) == 0)) && ((*(unsigned *)(iVar1 + 0x28) & 0x80) == 0)) {
    uVar2 = anim_7821d(*(undefined4 *)(param_1 + 0x564));
    uVar3 = texture_8aac1(param_1,iVar1 + 300);
    uVar2 = uVar2 ^ uVar3;
    if ((uVar2 & 1) != 0) {
      *(undefined4 *)(param_1 + 0x164) = 0x42960000;
    }
    else {
      *(undefined4 *)(param_1 + 0x164) = 0;
    }
    if ((uVar2 & 2) != 0) {
      *(undefined4 *)(param_1 + 0x168) = 0x42960000;
    }
    else {
      *(undefined4 *)(param_1 + 0x168) = 0;
    }
    if ((uVar2 & 4) != 0) {
      *(undefined4 *)(param_1 + 0x160) = 0x42960000;
    }
    else {
      *(undefined4 *)(param_1 + 0x160) = 0;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7821d, 256 bytes. */
int anim_7821d(int param_1)

{
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_18 = 0;
  local_14 = -1;
  if (param_1 == 0) {
    local_24 = -1;
  }
  else {
    if (param_1 == DAT_001896a8) {
      for (local_1c = 0; local_1c < 8; local_1c++) {
        local_20 = *(int *)(param_1 + 0x20) + local_1c * 0x9c;
        if (local_18 < *(int *)(local_20 + 0x30)) {
          local_18 = *(int *)(local_20 + 0x30);
          local_14 = local_1c;
        }
      }
    }
    else {
      for (local_1c = 0; local_1c < 2; local_1c++) {
        local_20 = *(int *)(param_1 + 0x20) + local_1c * 0x9c;
        if (local_18 < *(int *)(local_20 + 0x30)) {
          local_18 = *(int *)(local_20 + 0x30);
          local_14 = local_1c;
        }
      }
    }
    if (local_14 == -1) {
      local_24 = 0;
    }
    else {
      mono_print("%s is projecting strong shield %s\n",param_1, *(int *)(param_1 + 0x20) + local_14 * 0x9c);
      local_24 = local_14;
    }
  }
  return local_24;
}

void anim_7831d(int param_1)

{
  float fVar1;
  
  mono_print("%s performing sudden impact.\n",param_1);
  fVar1 = runtime_b81ec((float *)(param_1 + 300),(float *)(*(int *)(param_1 + 0x548) + 300));
  *(undefined4 *)(param_1 + 0x1b8) = *(undefined4 *)(*(int *)(param_1 + 0x548) + 300);
  *(undefined4 *)(param_1 + 0x1bc) = *(undefined4 *)(*(int *)(param_1 + 0x548) + 0x130);
  *(undefined4 *)(param_1 + 0x1c0) = *(undefined4 *)(*(int *)(param_1 + 0x548) + 0x134);
  *(undefined1 *)(param_1 + 0x1c4) = 1;
  if (fVar1 > (*(float *)&DAT_000f8ff4)) {
    *(undefined4 *)(param_1 + 400) = 0x43fa0000;
    weapons_target_cloaked_no(param_1,1,0);
  }
  else {
    *(undefined4 *)(param_1 + 400) = 0;
    if ((*(unsigned *)(*(int *)(param_1 + 0x548) + 0x2b) & 8) == 0) {
      weapons_target_cloaked_no(param_1,1,0);
      weapons_engaging_auto_defenses(param_1);
    }
  }
  return;
}

/** Pick a new target for a ship (+0x548): the first combat ship (not the ship, not its target) that is visible, within
 *  18000 and accepted by texture_8ac6f, when the ship has none yet or the candidate is more than 0x28 ahead (+0x44).
 *  Ships without flag 4 (+0x28) take none here.  Failing that, with more than one ship, fall back to the last candidate
 *  (type-2 ships) or the player's ship.  Then tell geoload_select_target the target's id.
 *  @note DOS VA 0x78440 [asm]; fx and geoload call it for the player's ship. */
void anim_select_target(int ship)
{
  char *other;
  char *fallback;
  unsigned int i;
  char type2;

  other = 0;
  fallback = 0;
  type2 = 0;
  if (*(signed char *)(ship + 0x18) == 2)
    type2 = 1;
  for (i = 0; i < *(unsigned int *)g_Combat_211380; i++) {
    other = *(char **)(i * 4 + (char *)g_Combat_211380 + 0x10);
    if (other != 0)
    if (other != *(char **)(ship + 0x548))
    if (other != (char *)ship) {
      if (type2)
        fallback = other;
      else
        fallback = *(char **)((char *)g_Combat_211380 + 0xc);
      if (((*(int *)(other + 0x2b) & 8) ? 1 : 0) == 0)
      if (((*(int *)(ship + 0x28) & 4) ? 0 : 1) == 0)
      if (vec_distance((float *)(ship + 0x12c), (float *)(other + 0x12c)) <= 18000.0f)
      if (!texture_8ac6f(other))
      if (*(char **)(ship + 0x548) == 0 || *(int *)(other + 0x44) - *(int *)(*(char **)(ship + 0x548) + 0x44) > 0x28) {
        *(char **)(ship + 0x548) = other;
        break;
      }
    }
  }
  if (*(char **)(ship + 0x548) == 0 && *(unsigned int *)g_Combat_211380 > 1)
    *(char **)(ship + 0x548) = fallback;
  if (*(char **)(ship + 0x548) != 0)
    geoload_select_target(*(int *)(*(char **)(ship + 0x548) + 0x1c));
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x120c7c.
 *  @note DOS VA 0x785e7, 118 bytes. */
void anim_785e7(void)

{
  if ((!(DAT_00210d54)) && (((g_Combat_211380 == (Combat *)0x0 || (*(int *)g_Combat_211380 != 2)) || (*(int *)(*(int *)&g_Combat_211380->field_0x14 + 0x15) >> 0x18 != 8)))) {
    if ((DAT_00210df4 & 4) != 0) {
      space_panels_hide();
    }
    if ((DAT_00210df4 & 1) != 0) {
      mech_panels_hide();
    }
    if (g_ai_active != 0) {
      DAT_00210e04 = 1;
    }
    g_ai_active = 1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x120d48.
 *  @note DOS VA 0x7865d, 80 bytes. */
void anim_7865d(void)

{
  if (!(DAT_00210d54)) {
    if ((DAT_00210df4 & 4) != 0) {
      space_panels_show();
    }
    if ((DAT_00210df4 & 1) != 0) {
      mech_panels_show();
    }
    if (g_ai_active != 0) {
      DAT_00210e04 = 1;
    }
    g_ai_active = 0;
  }
  return;
}

T3DANIM * anim_error_reading_anim(undefined4 param_1)

{
  T3DANIM *self;
  int local_14;
  
  self = (T3DANIM *)(_ncalloc(0x88,"3DANIM","..\\space\\anim.cpp",0x31));
  if (self == (T3DANIM *)0x0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x34);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  self->field115_0x7c = (int *)resmgr_2160c(param_1,(SCRIPT *)&local_14);
  if (self->field115_0x7c == (int *)0x0) {
    mono_print("%s\n","ERROR! Reading Anim failed.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x3a);
    sttng_fatal_error(0,"ERROR! Reading Anim failed.",config_error_exit_code());
  }
  self->field116_0x80 = (uint *)((int)self->field115_0x7c + local_14);
  *(undefined4 *)&self->field_0x10 = 0;
  *(undefined4 *)&self->field_0x8 = 0;
  *(undefined4 *)&self->field_0x4 = 0x1e;
  if (!(anim_too_many_frames(self))) {
    mono_print("%s\n","Parsing Anim failed.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x49);
    sttng_fatal_error(0,"Parsing Anim failed.",config_error_exit_code());
  }
  self->field_0x84 = 1;
  *(undefined4 *)self = 0x53505254;
  return self;
}

undefined1 anim_too_many_frames(T3DANIM *self)

{
  uint uVar1;
  int local_2c;
  uint local_28;
  uint *local_24;
  int local_20;
  int local_1c;
  int local_18;
  undefined1 local_14;
  
  local_18 = 0;
  if (*self->field115_0x7c != 0x53505254) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Not a valid Anim file.\n","..\\space\\anim.cpp", 0x6f);
    local_14 = 0;
  }
  else {
    local_24 = (uint *)(self->field115_0x7c + 3);
    while ((local_24 < self->field116_0x80 && (local_28 != 0))) {
      uVar1 = *local_24;
      local_28 = local_24[1];
      if (uVar1 < 0x434f4d50) {
LAB_000788ff:
        local_24 = (uint *)((int)local_24 + local_28);
      }
      else if (uVar1 > 0x434f4d50) {
        if (uVar1 != 0x4c495354) goto LAB_000788ff;
        local_24 = local_24 + 4;
      }
      else {
        self->field17_0x14 = local_24[2];
        self->field18_0x18 = local_24[3];
        *(uint **)(&self->field_0x1c + local_18 * 4) = local_24 + 4;
        local_24 = (uint *)((int)local_24 + local_28);
        local_18 = local_18 + 1;
      }
    }
    if (0x17 < local_18) {
      mono_print("%s\n","Too many frames in anim.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x92);
      sttng_fatal_error(0,"Too many frames in anim.",config_error_exit_code());
    }
    self->field12_0xc = local_18;
    local_14 = 1;
  }
  return local_14;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x7898b, 41 bytes. */
undefined4 anim_7898b(undefined4 param_1,SCRIPT *param_2)

{
  
  return resmgr_2160c(param_1,param_2);
}

undefined1 anim_tried_delete_nonexistent(int *param_1)

{
  undefined1 local_14;
  
  if ((param_1 == (int *)0x0) || (*param_1 != 0x53505254)) {
    mono_print("%s\n","Tried to delete a nonexistent Anim!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0xbf);
    sttng_fatal_error(0,"Tried to delete a nonexistent Anim!\n",config_error_exit_code());
    local_14 = 0;
  }
  else {
    *param_1 = 0;
    if (param_1[0x1f] == 0) {
      mono_print("%s\n","Anim file buffer seems corrupt!\n");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",199);
      sttng_fatal_error(0,"Anim file buffer seems corrupt!\n",config_error_exit_code());
      local_14 = 0;
    }
    else {
      resmgr_free((Menu *)param_1[0x1f]);
      param_1[0x1f] = 0;
      sprite_free(param_1,"..\\space\\anim.cpp",0xcf);
      local_14 = 1;
    }
  }
  return local_14;
}

extern undefined4 DAT_00159554;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x78ab5, 315 bytes. */
undefined1 anim_78ab5(int *param_1,int param_2,int param_3)

{
  undefined1 uStack_14;
  
  if (((*param_1 != 0x53505254) || (0 >= param_1[3]))) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Bad sprite data!\n","..\\space\\anim.cpp",0xdb);
    uStack_14 = 0;
  }
  else {
    if ((param_1[4] < 0) || (param_1[3] < param_1[4])) {
      param_1[4] = 0;
    }
    if ((signed char)param_1[0x21] != '\0') {
      awayteam_337df(param_2,param_3,param_1[5],param_1[6],param_1[param_1[4] + 7]);
    }
    else {
      awayteam_32b99(param_2,param_3,param_1[param_1[4] + 7]);
    }
    awayteam_update_span_bounds(param_2,param_3,param_2 + param_1[5],param_3 + param_1[6]);
    if (param_1[2] + param_1[1] < DAT_00159554) {
      param_1[4] = param_1[4] + 1;
      param_1[2] = DAT_00159554;
    }
    if (param_1[4] >= param_1[3]) {
      param_1[4] = 0;
      uStack_14 = 0;
    }
    else {
      uStack_14 = 1;
    }
  }
  return uStack_14;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x78bf0, 27 bytes. */
void anim_78bf0(int param_1)

{
  *(undefined4 *)(param_1 + 0x10) = 0;
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x78c0b, 63 bytes. */
undefined4 anim_78c0b(int param_1,int param_2)

{
  undefined4 uStack_14;
  
  if ((param_2 < 0) || (*(int *)(param_1 + 0xc) <= param_2)) {
    uStack_14 = 0;
  }
  else {
    uStack_14 = *(undefined4 *)(param_2 * 4 + param_1 + 0x18);
  }
  return uStack_14;
}

void anim_animation_already_decompressed(int *param_1,size_t param_2)

{
  size_t n;
  Menu *local_1c;
  Menu *local_18;
  int local_14;
  
  if (param_1[0x1f] != 0) {
    if (*param_1 != 0x53505254) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Animation seems corrupt!\n", "..\\space\\anim.cpp",0x121);
    }
    else {
      if ((signed char)param_1[0x21] == '\0') {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Animation is already decompressed.\n", "..\\space\\anim.cpp",0x127);
      }
      else {
        n = (param_1[5] * param_1[6] + 0x10) * param_1[3] + param_1[3] * 4;
        if (param_2 != 0) {
          local_1c = (Menu *)_ncalloc(n,(const char *)param_2,"..\\space\\anim.cpp",0x12e);
        }
        else {
          local_1c = (Menu *)(_ncalloc(n,"DECOMP","..\\space\\anim.cpp",0x130));
        }
        local_18 = local_1c;
        for (local_14 = 0; local_14 < param_1[3]; local_14++) {
          awayteam_333ad(param_1[5],param_1[6],param_1[local_14 + 7],local_18);
          param_1[local_14 + 7] = (int)&local_18->field_0x4;
          local_18 = (Menu *)((int)&local_18->field8_0x10 + param_1[5] * param_1[6]);
        }
        sprite_free(param_1[0x1f],"..\\space\\anim.cpp",0x13b);
        param_1[0x1f] = (int)local_1c;
        param_1[0x20] = (int)(&local_1c->field0_0x0 + n);
        *(undefined1 *)(param_1 + 0x21) = 0;
      }
    }
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x78ddd, 163 bytes. */
void anim_78ddd(int *param_1,void *param_2,int param_3)

{
  if (*param_1 != 0x53505254) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Animation seems corrupt!\n","..\\space\\anim.cpp", 0x149);
  }
  else {
    if ((signed char)param_1[0x21] == '\0') {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Animation must be decompressed.\n", "..\\space\\anim.cpp",0x14f);
    }
    else if ((-1 < param_3) && (param_3 < param_1[3])) {
      memcpy((void *)param_1[param_3 + 7],param_2,param_1[5] * param_1[6]);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x78e8c, 728 bytes. */
uint anim_78e8c(void)

{
  uint uVar1;
  uint local_14;
  
  *(code **)(*(int *)(DAT_001896a4 + 0x18) + 0x9c4) = (code *)(anim_79164);
  *(code **)(*(int *)(DAT_001896a4 + 0x18) + 0xa18) = (code *)(anim_79251);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xb14) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xb68) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xbbc) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xc10) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xc64) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xcb8) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xd0c) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xd60) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xdb4) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x28) + 0xe08) = (code *)(anim_797b8);
  *(code **)(*(int *)(DAT_001896a4 + 0x58) + 0xc64) = (code *)(anim_799fe);
  *(code **)(*(int *)(DAT_001896a4 + 0x58) + 0xcb8) = (code *)(anim_79a9b);
  *(code **)(*(int *)(DAT_001896a4 + 0x58) + 0xd0c) = (code *)(anim_798ce);
  for (local_14 = 0; local_14 < 7; local_14++) {
    *(code **)(*(int *)(DAT_001896a4 + 0x58) + (local_14 + 0x1e) * 0x54 + 0x40) = (code *)(anim_79b53);
  }
  *(code **)(*(int *)(DAT_001896a4 + 0x48) + 0xb14) = (code *)(anim_791b3);
  *(code **)(*(int *)(DAT_001896a4 + 0x48) + 0xa6c) = (code *)(anim_792a0);
  *(code **)(*(int *)(DAT_001896a4 + 0x48) + 0xac0) = (code *)(anim_794a0);
  *(code **)(*(int *)(DAT_001896a4 + 0x48) + 0xbbc) = (code *)(anim_79fb9);
  *(code **)(*(int *)(DAT_001896a4 + 0x48) + 0xc10) = (code *)(anim_79fb9);
  *(code **)(*(int *)(DAT_001896a4 + 0x48) + 0xc64) = (code *)(anim_79fb9);
  *(code **)(*(int *)(DAT_001896a4 + 0x48) + 0xcb8) = (code *)(anim_79fb9);
  *(code **)((*(uint *)(DAT_001896a4 + 0x48)) + 0xd0c) = (code *)(anim_79fb9);
  for (local_14 = 0; local_14 < 6; local_14++) {
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x6d0) = (code *)(anim_79bf4);
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x67c) = (code *)(anim_798b1);
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x628) = (code *)(anim_7970f);
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x5d4) = (code *)(anim_796e9);
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x580) = (code *)(anim_796c8);
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x8c8) = (code *)(texture_grid_zoom_in);
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x91c) = (code *)(texture_grid_zoom_out);
    *(code **)(*(int *)(local_14 * 0x10 + DAT_001896a4 + 0x18) + 0x970) = (code *)(anim_hail_type_had);
    uVar1 = local_14;
  }
  return uVar1;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x13a630.
 *  @note DOS VA 0x79164, 79 bytes. */
void anim_79164(void)

{
  uint local_18;
  int local_14;
  
  for (local_18 = 0x1f; local_18 < 0x25; local_18++) {
    *(undefined4 *)(*(int *)(*(int *)(DAT_001896a4 + 0x18) + local_18 * 0x54 + 0x20) + 4) = 100;
  }
  DAT_00210e04 = 1;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x791b3, 158 bytes. */
void anim_791b3(int param_1)

{
  *(undefined4 *)(param_1 + 4) = 0;
  if (g_countdown_deadline != 0) {
    g_countdown_deadline = 0;
    *(undefined1 *)(param_1 + 1) = 1;
    DAT_00210e04 = 1;
    audio_751e0(0x56);
    audio_7515c(0x56,0x246,1);
  }
  else {
    g_countdown_deadline = g_game_clock + 0x16bc;
    *(undefined1 *)(param_1 + 1) = 0;
    audio_751e0(0x56);
    audio_7515c(0x55,0x246,1);
  }
  util_28d24(param_1);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x79251, 79 bytes. */
void anim_79251(void)

{
  uint local_18;
  int local_14;
  
  for (local_18 = 0x1f; local_18 < 0x25; local_18++) {
    *(undefined4 *)(*(int *)(*(int *)(DAT_001896a4 + 0x18) + local_18 * 0x54 + 0x20) + 4) = 0;
  }
  DAT_00210e04 = 1;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x792a0, 99 bytes. */
void anim_792a0(void)

{
  DAT_00210d61 = DAT_00210d61 != '\x01';
  if ((bool)DAT_00210d61) {
    sound_cue_play(0x18,0);
  }
  anim_79303((uint)DAT_00210d61);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x79303, 413 bytes. */
void anim_79303(undefined4 param_1)

{
  int local_28;
  int local_24;
  byte *local_20;
  bool local_1c;
  int local_18;
  int local_14;
  
  local_14 = *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x564);
  local_18 = *(int *)(*(int *)(DAT_001896a4 + 0x48) + 0xa4c);
  if ((signed char)param_1 != '\0') {
    *(undefined1 *)(local_18 + 1) = 1;
    if ((DAT_00210e18 == 3) && (g_ui_mode == 7)) {
      awayteam_315c7(local_18);
    }
    scanner_92bc8(2,"Shields raised to 100%");
    local_1c = false;
    if (((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x2b) & 4) == 0) && (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0')) {
      local_1c = true;
      local_20 = (byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2b);
      *local_20 = *local_20 | 4;
    }
    for (local_24 = 0; local_24 < *(int *)(local_14 + 0x24); local_24++) {
      local_18 = *(int *)(local_14 + 0x20) + local_24 * 0x9c;
      if ((*(int *)(local_18 + 0x20) == 7) && (*(int *)(local_18 + 0x60) == 0)) {
        *(undefined4 *)(local_18 + 0x34) = *(undefined4 *)(local_18 + 0x38);
        *(undefined4 *)(local_18 + 0x98) = *(undefined4 *)(local_18 + 0x38);
        *(undefined4 *)(local_18 + 0x90) = *(undefined4 *)(local_18 + 0x38);
        if (local_1c) {
          *(undefined4 *)(local_18 + 0x30) = *(undefined4 *)(local_18 + 0x38);
        }
        if (*(int *)(local_18 + 0x88) != 0) {
          **(undefined4 **)(local_18 + 0x88) = 100;
        }
      }
    }
    sound_cue_queue(0x60,0);
  }
  else {
    *(undefined1 *)(local_18 + 1) = 0;
    if ((DAT_00210e18 == 3) && (g_ui_mode == 7)) {
      awayteam_315c7(local_18);
    }
    sound_cue_play(0x61,0);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x794a0, 83 bytes. */
void anim_794a0(void)

{
  DAT_00210d60 = !(DAT_00210d60);
  anim_794f3((uint)(byte)DAT_00210d60);
  DAT_00210e04 = 1;
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x13aa64.
 *  @note DOS VA 0x794f3, 469 bytes. */
void anim_794f3(undefined4 param_1)

{
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  uint local_1c;
  int local_18;
  int local_14;
  
  local_14 = *(int *)(*(int *)(DAT_001896a4 + 0x48) + 0xaa0);
  if ((signed char)param_1 != '\0') {
    *(undefined1 *)(local_14 + 1) = 1;
    if ((DAT_00210e18 == 3) && (g_ui_mode == 7)) {
      awayteam_315c7(local_14);
    }
    local_18 = *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x564);
    local_1c = *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x28);
    if ((((((local_1c & 0x800000) != 0) || ((local_1c & 0x1000000) != 0))) || (1 >= *(uint *)g_Combat_211380))) {
      sound_cue_play(0x6b,0);
      DAT_00210d60 = 0;
      *(undefined1 *)(local_14 + 1) = 0;
      if ((DAT_00210e18 == 3) && (g_ui_mode == 7)) {
        awayteam_315c7(local_14);
      }
    }
    else {
      for (local_28 = 0; local_28 < *(int *)(local_18 + 0x24); local_28++) {
        local_14 = *(int *)(local_18 + 0x20) + local_28 * 0x9c;
        if (((*(int *)(local_14 + 0x20) == 1) || (*(int *)(local_14 + 0x20) == 2)) && (*(int *)(local_14 + 0x60) == 0)) {
          *(undefined4 *)(local_14 + 0x34) = *(undefined4 *)(local_14 + 0x38);
          *(undefined4 *)(local_14 + 0x98) = *(undefined4 *)(local_14 + 0x38);
          *(undefined4 *)(local_14 + 0x90) = *(undefined4 *)(local_14 + 0x38);
        }
      }
      sound_cue_queue(0x1b,0);
      if ((*(int *)&g_Combat_211380->field_0x4 != 0) && (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xd0) != 0)) {
        ai_770b2(*(undefined4 *)&g_Combat_211380->field_0x4,0);
      }
    }
  }
  else {
    *(undefined1 *)(local_14 + 1) = 0;
    if ((DAT_00210e18 == 3) && (g_ui_mode == 7)) {
      awayteam_315c7(local_14);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x796c8, 33 bytes. */
void anim_796c8(void)

{
  weapons_engaging_auto_defenses(*(undefined4 *)&g_Combat_211380->field_0xc);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x796e9, 38 bytes. */
void anim_796e9(void)

{
  weapons_target_cloaked_no(*(undefined4 *)&g_Combat_211380->field_0xc,0,0);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7970f, 169 bytes. */
void anim_7970f(void)

{
  int iVar1;
  int iVar2;
  
  iVar1 = *(int *)(DAT_001896a4 + DAT_00210e18 * 0x10 + 0x18);
  iVar2 = *(int *)(DAT_00210e18 * 0x10 + DAT_001896a4 + 0x18);
  if (*(int *)(iVar1 + 0x578) != 0) {
    (**(code **)(iVar1 + 0x578))(*(undefined4 *)(iVar1 + 0x560));
  }
  if (*(int *)(iVar1 + 0x580) != 0) {
    (**(code **)(iVar1 + 0x580))(*(undefined4 *)(iVar1 + 0x560));
  }
  if (*(int *)(iVar2 + 0x5cc) != 0) {
    (**(code **)(iVar2 + 0x5cc))(*(undefined4 *)(iVar2 + 0x5b4));
  }
  if (*(int *)(iVar2 + 0x5d4) != 0) {
    (**(code **)(iVar2 + 0x5d4))(*(undefined4 *)(iVar2 + 0x5b4));
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x797b8, 249 bytes. */
void anim_797b8(int param_1)

{
  undefined4 *puVar1;
  uint local_18;
  int local_14;
  
  if (*(signed char *)(param_1 + 1) == (signed char)'\0') {
    *(undefined4 *)(param_1 + 4) = 0;
    *(undefined1 *)(param_1 + 1) = 0;
    util_28d24(param_1);
  }
  local_18 = 0x21;
  do {
    if (0x2a < local_18) {
LAB_00079825:
      puVar1 = *(undefined4 **)(*(int *)(DAT_001896a4 + 0x28) + 0x9f8);
      cpputils_fill_rect(*puVar1,puVar1[1],puVar1[2],puVar1[3],0);
      runtime_b0b03(puVar1[4],"%-2d",local_14);
      DAT_00210e94 = local_14 * 0x2e;
      awayteam_318a5(puVar1);
      if (local_14 == 0) {
        sound_cue_play(0x24,0);
      }
      if (local_14 == 0x2d) {
        sound_cue_play(0x23,0);
      }
      return;
    }
    if (*(int *)(*(int *)(DAT_001896a4 + 0x28) + local_18 * 0x54 + 0x20) == param_1) {
      local_14 = (local_18 - 0x21) * 5;
      goto LAB_00079825;
    }
    local_18 = local_18 + 1;
  } while( true );
}

/** @brief (not yet identified)
 *  @note DOS VA 0x798b1, 29 bytes. */
void anim_798b1(void)

{
  camera_8f924();
  DAT_00210e04 = 1;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x798ce, 304 bytes. */
void anim_798ce(int param_1)

{
  uint local_1c;
  int local_18;
  uint *local_14;
  
  if (DAT_001680f0 == -1) {
    exit_error_unknown_engage(0);
  }
  else if (*(signed char *)(param_1 + 1) == (signed char)'\0') {
    exit_error_unknown_engage(0);
    sound_cue_play(0xf,0);
  }
  else {
    sound_cue_play(0xe,0);
    local_18 = *(int *)(*(int *)(DAT_001896a4 + 0x58) + (DAT_001680f0 + 0x1e) * 0x54 + 0x20);
    local_14 = *(uint **)(local_18 + 0x40);
    if (local_14 != (uint *)0x0) {
      local_1c = *local_14;
      if (local_1c != 0) {
        if (local_1c < 2) {
          mono_print("Branch %s\n",*(undefined4 *)(local_18 + 0x4c));
          exit_error_unknown_engage(1);
          tactics_tactic_user_branch(*(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x550),local_14[2]);
          *(undefined1 *)(*(int *)&g_Combat_211380->field_0xc + 0x554) = 1;
        }
        else if (local_1c == 2) {
          if (local_14[1] != 0) {
            menu_96ea7(local_14);
          }
          else {
            menu_96e6e(local_14);
          }
        }
      }
    }
    else {
      exit_error_unknown_engage(0);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x799fe, 157 bytes. */
void anim_799fe(void)

{
  int local_18;
  int local_14;
  
  if (DAT_002113d4 > 0) {
    DAT_002113d4--;
  }
  else {
    if (DAT_001680f0 > 0) {
      DAT_001680f0--;
    }
    else {
      DAT_001680f0 = 0;
    }
  }
  for (local_14 = 0; local_14 < 7; local_14++) {
    *(undefined1 *)(*(int *)(*(int *)(DAT_001896a4 + 0x58) + (local_14 + 0x1e) * 0x54 + 0x20) + 1) =
         0;
  }
  *(undefined1 *)(*(int *)(*(int *)(DAT_001896a4 + 0x58) + (DAT_001680f0 + 0x1e) * 0x54 + 0x20) + 1)
       = 1;
  menu_unknown_menu_item();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x79a9b, 184 bytes. */
void anim_79a9b(void)

{
  int local_18;
  int local_14;
  
  if ((DAT_002113d4 + 7) < lists_2b6da(DAT_002113d0)) {
    DAT_002113d4++;
  }
  else if (DAT_001680f0 < 6) {
    DAT_001680f0++;
  }
  else if (DAT_001680f0 == -1) {
    DAT_001680f0 = 6;
  }
  for (local_14 = 0; local_14 < 7; local_14++) {
    *(undefined1 *)(*(int *)(*(int *)(DAT_001896a4 + 0x58) + (local_14 + 0x1e) * 0x54 + 0x20) + 1) =
         0;
  }
  *(undefined1 *)(*(int *)(*(int *)(DAT_001896a4 + 0x58) + (DAT_001680f0 + 0x1e) * 0x54 + 0x20) + 1)
       = 1;
  menu_unknown_menu_item();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x79b53, 161 bytes. */
void anim_79b53(int param_1)

{
  int iVar1;
  int local_18;
  int local_14;
  
  local_14 = -1;
  for (local_18 = 0; local_18 < 7; local_18++) {
    iVar1 = *(int *)(*(int *)(DAT_001896a4 + 0x58) + (local_18 + 0x1e) * 0x54 + 0x20);
    if (param_1 == iVar1) {
      local_14 = local_18;
      *(undefined1 *)(iVar1 + 1) = 1;
      awayteam_31649(iVar1);
    }
    else if (*(signed char *)(iVar1 + 1) != (signed char)'\0') {
      *(undefined1 *)(iVar1 + 1) = 0;
      awayteam_31649(iVar1);
    }
  }
  if (local_14 != -1) {
    exit_error_unknown_engage(0);
    DAT_001680f0 = local_14;
  }
  return;
}

void anim_79bf4(undefined4 param_1)

{
  uint local_14;
  
  if (*(signed char *)(DAT_001896a4 + 0x74) != (signed char)'\0') {
    *(undefined1 *)(DAT_001896a4 + 0x74) = 0;
    DAT_0016838c = 0;
    DAT_00168390 = 0x13;
    DAT_00168394 = 0x280;
    DAT_00168398 = 0x128;
    DAT_0016839c = 0x281;
    DAT_001683a0 = 0x116;
    DAT_001683a4 = 0x2f80;
    for (local_14 = 0; local_14 < 6; local_14++) {
      *(undefined1 *)(*(int *)(DAT_001896a4 + local_14 * 0x10 + 0x18) + 0x888) = 0;
      *(undefined1 *)(*(int *)(DAT_001896a4 + local_14 * 0x10 + 0x18) + 0x8dc) = 0;
    }
    help_9a6cf();
    runtime_b966c(DAT_00210e08);
    runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
  }
  else {
    *(undefined1 *)(DAT_001896a4 + 0x74) = 1;
    DAT_0016838c = 0x13f;
    DAT_00168390 = 0x17;
    DAT_00168394 = 0x27f;
    DAT_00168398 = 0xf3;
    DAT_0016839c = 0x140;
    DAT_001683a0 = 0xdc;
    DAT_001683a4 = 0x3abf;
    cpputils_fill_rect(0,0,0x27f,0x1df,0);
    help_9a6cf();
    runtime_b966c(DAT_00210e08);
    runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
    fx_load_space_background("spc00a.pic");
    cpputils_fill_rect(0x7d,0x12e,0x1dd,0x1da,0);
    awayteam_update_span_bounds(0x7d,0x12e,0x1dd,0x1da);
    for (local_14 = 0; local_14 < 6; local_14++) {
      *(undefined1 *)(*(int *)(DAT_001896a4 + local_14 * 0x10 + 0x18) + 0x888) = 1;
      *(undefined1 *)(*(int *)(DAT_001896a4 + local_14 * 0x10 + 0x18) + 0x8dc) = 1;
    }
    for (local_14 = 0; local_14 < *(uint *)g_Combat_211380; local_14++) {
      *(undefined1 *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x711) = 0;
    }
    awayteam_undefined_type_item(DAT_001896a4 + 0x14 + DAT_00210e18 * 0x10);
    awayteam_update_span_bounds(0,0,0x27f,0x1df);
  }
  DAT_00210e04 = 1;
  return;
}

void anim_hail_type_had(void)

{
  undefined4 local_1c;
  int local_18;
  signed char local_14;
  
  local_14 = '\0';
  if (((*(int *)&g_Combat_211380->field_0x4 == 0) || (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0)) || ((*(unsigned *)(*(int *)&g_Combat_211380->field_0x4 + 0x28) & 0x80) != 0)) {
    sound_cue_play(0x5b,0);
  }
  else {
    local_18 = (*(undefined4 *)((char *)&DAT_00211580 + 1)) >> 0x18;
    if (local_18 == -1) {
      if (((*(int *)&g_Combat_211380->field_0x4 != 0) && (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) != 0)) && (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) + 0xd8) != 0)) {
        mono_print("Hail type had been previously set\n");
        local_1c = ai_768b7(*(undefined4 *)&g_Combat_211380->field_0x4);
        local_1c = ai_769ad(*(undefined4 *)&g_Combat_211380->field_0x4,local_1c);
        local_14 = (signed char)local_1c;
      }
    }
    else if (((local_18 == 7) || (local_18 == 8)) || (local_18 == 0xe)) {
      (*(undefined1 *)((char *)&DAT_00211580 + 4)) = 7;
      mono_print("Hail type had been previously set\n");
      local_14 = ai_76ca6();
    }
    if (!(local_14)) {
      sound_cue_play(0x5b,0);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x79fb9, 108 bytes. */
void anim_79fb9(void)

{
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = -1;
  local_18 = 0;
  do {
    if (4 < local_18) {
LAB_0007a00c:
      if (local_14 != -1) {
        fx_7a025(local_14);
      }
      return;
    }
    if (**(char **)(*(int *)(DAT_001896a4 + 0x48) + (local_18 + 0x23) * 0x54 + 0x20) != '\0') {
      local_14 = local_18;
      goto LAB_0007a00c;
    }
    local_18 = local_18 + 1;
  } while( true );
}
