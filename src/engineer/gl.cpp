/** @file gl.cpp */

#define NOPROTO_gl_damage_reset
#define NOPROTO_gl_71e73
#define NOPROTO_gl_71e84
#define NOPROTO_gl_71e95
#define NOPROTO_gl_71ac8
#define NOPROTO_gl_71af9

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
void gl_damage_reset(void);
void gl_71e73(void);
void gl_71e84(void);
void gl_71e95(void);


int runtime_b0b03(...);
void gl_71ac8(void);
void gl_71af9(void);

extern const byte enterprise_unit_defaults[35 * 0x9c];  /**< DOS 0x162a28 */
extern const byte other_ship_unit_defaults[20 * 0x9c];  /**< DOS 0x163f7c */

/** @brief (not yet identified)
 *  @note DOS VA 0x6fa2b, 164 bytes. */
int gl_6fa2b(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0x510) + *(int *)(local_1c + 0x5ac) + *(int *)(local_1c + 0x648) + *(int *)(local_1c + 0x6e4) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6facf, 116 bytes. */
int gl_6facf(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (*(int *)(*(int *)(param_1 + 0x20) + 0x954) + *(int *)(*(int *)(param_1 + 0x20) + 0x9f0) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

int ship_shield_percent(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0x30) + *(int *)(local_1c + 0x3d8) + *(int *)(local_1c + 0xcc) + *(int *)(local_1c + 0x474) + *(int *)(local_1c + 0x168) + *(int *)(local_1c + 0x2a0) + *(int *)(local_1c + 0x33c) + *(int *)(local_1c + 0x204) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

int ship_power_percent(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0x13b0) + *(int *)(local_1c + 0x144c) + *(int *)(local_1c + 0x14e8) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6fce9, 226 bytes. */
int gl_6fce9(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0x81c) + *(int *)(local_1c + 0x8b8) + *(int *)(local_1c + 0x954) + *(int *)(local_1c + 0x9f0) + *(int *)(local_1c + 0xa8c) + *(int *)(local_1c + 0xb28) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6fdcb, 202 bytes. */
int gl_6fdcb(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0x10a4) + *(int *)(local_1c + 0x1140) + *(int *)(local_1c + 0x11dc) + *(int *)(local_1c + 0x1278) + *(int *)(local_1c + 0x1314) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6fe95, 202 bytes. */
int gl_6fe95(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0x510) + *(int *)(local_1c + 0x5ac) + *(int *)(local_1c + 0x648) + *(int *)(local_1c + 0x6e4) + *(int *)(local_1c + 0x780) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6ff5f, 156 bytes. */
int gl_6ff5f(int param_1)

{
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = 0;
  local_18 = 0;
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  for (local_14 = 0; local_14 < *(int *)(param_1 + 0x24); local_14++) {
    local_1c = local_1c + *(int *)(local_14 * 0x9c + *(int *)(param_1 + 0x20) + 0x30);
  }
  if (local_1c == 0) {
    local_24 = 0;
  }
  else {
    local_24 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_24;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x6fffb, 376 bytes. */
void gl_6fffb(int param_1)

{
  int local_24;
  int local_20;
  int local_1c;
  int iStack_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_20 = *(int *)(param_1 + 0x20);
  for (iStack_18 = 0; iStack_18 < *(int *)(param_1 + 0x24); iStack_18++) {
    local_1c = *(int *)(iStack_18 * 0x9c + local_20 + 0x20);
    if ((local_1c == 3) || (local_1c == 4)) {
      *(undefined4 *)(iStack_18 * 0x9c + local_20 + 0x98) =
           *(undefined4 *)(iStack_18 * 0x9c + local_20 + 0x38);
    }
    else if (local_1c == 5) {
      *(int *)(iStack_18 * 0x9c + local_20 + 0x98) = (int)ROUND(__CHP(g_x87_lost));
      *(undefined4 *)(iStack_18 * 0x9c + local_20 + 0x90) =
           *(undefined4 *)(iStack_18 * 0x9c + local_20 + 0x98);
    }
    else if (local_1c == 6) {
      *(int *)(iStack_18 * 0x9c + local_20 + 0x98) = (int)ROUND(__CHP(g_x87_lost));
      *(undefined4 *)(iStack_18 * 0x9c + local_20 + 0x90) =
           *(undefined4 *)(iStack_18 * 0x9c + local_20 + 0x98);
    }
  }
  return;
}

/** @brief (inferred [inf]) contains the string "\\n\\n\\n\\nDAMAGE RESET\\n\\n\\n\\n"
 *  @note DOS VA 0x70173, 129 bytes. */
void gl_damage_reset(void)

{
#define DAT_001896a8 (*(SHIPUNIT **)&DAT_001896a8)
  if (DAT_001896a8 != 0) {
    memcpy((void *)DAT_001896a8->field32_0x20, enterprise_unit_defaults, DAT_001896a8->field33_0x24 * 0x9c);
  }
  gl_71968(DAT_001896a8);
  gl_71eb4(DAT_001896a8,&DAT_001896a8->field_0x58);
  mono_print("\n\n\n\nDAMAGE RESET\n\n\n\n");
  fx_7a2cc(0);
  DAT_00210e04 = 1;
  return;
}
#undef DAT_001896a8

void gl_70220(SHIPUNIT *self)

{
  int local_28;
  int local_2c;
  int local_14;
  int local_24;
  int local_20;
  uint local_1c;
  uint local_18;
  float10 fVar3;
  
  local_2c = self->field32_0x20;
  if (((uint)(self->field46_0x4c) == (uint)(0)) || ((uint)(self) == (uint)(DAT_001896a8))) {
    for (local_1c = 0; local_1c < self->field33_0x24; local_1c++) {
      if (local_1c <= 7) {
        local_18 = *(uint *)(&DAT_00164bac + local_1c * 4);
      }
      else {
        local_18 = local_1c;
      }
      local_28 = local_1c * 2 + 1;
      *(undefined **)(local_18 * 0x9c + local_2c + 0x88) = &DAT_00161364 + local_28 * 0x30;
      *(undefined **)(local_18 * 0x9c + local_2c + 0x8c) = &DAT_00161364 + local_1c * 0x60;
      fVar3 = __CHP(g_x87_lost);
      *(int *)(&DAT_00161368 + local_28 * 0x30) = (int)ROUND(fVar3);
      fVar3 = __CHP(g_x87_lost);
      *(int *)(&DAT_00161364 + local_28 * 0x30) = (int)ROUND(fVar3);
      fVar3 = __CHP(g_x87_lost);
      *(int *)(&DAT_00161364 + local_1c * 0x60) = (int)ROUND(fVar3);
      fVar3 = __CHP(g_x87_lost);
      *(int *)(&DAT_00161368 + local_1c * 0x60) = (int)ROUND(fVar3);
      *(uint *)(&DAT_00161390 + local_28 * 0x30) = local_2c + local_18 * 0x9c;
      *(uint *)(&DAT_00161390 + local_1c * 0x60) = local_2c + local_18 * 0x9c;
    }
  }
  else {
    for (local_1c = 0; local_1c < self->field33_0x24; local_1c++) {
      *(undefined4 *)(local_1c * 0x9c + local_2c + 0x88) = 0;
      *(undefined4 *)(local_1c * 0x9c + local_2c + 0x8c) = 0;
    }
  }
  gl_70a96(self);
  gl_71968(self);
  return;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x12497c.
 *  @note DOS VA 0x70430, 227 bytes. */
void gl_70430(SHIPUNIT *self)

{
  uint local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = self->field32_0x20;
  if (((uint)(self->field46_0x4c) == (uint)(0)) || ((uint)(self) == (uint)(DAT_001896a8))) {
    for (local_20 = 0; local_20 < self->field33_0x24; local_20++) {
      local_1c = *(int *)(local_20 * 0x9c + local_14 + 0x88);
      local_18 = *(int *)(local_20 * 0x9c + local_14 + 0x8c);
      if (local_1c != 0) {
        *(undefined4 *)(local_1c + 0x2c) = 0;
      }
      if (local_18 != 0) {
        *(undefined4 *)(local_18 + 0x2c) = 0;
      }
      *(undefined4 *)(local_20 * 0x9c + local_14 + 0x88) = 0;
      *(undefined4 *)(local_20 * 0x9c + local_14 + 0x8c) = 0;
    }
    self->field46_0x4c = 0;
    gl_71968(self);
  }
  gl_71750(self);
  return;
}

SHIPUNIT * gl_could_create_global(int param_1)

{
  SHIPUNIT *local_1c;
  bool bVar3;
  void *pvVar2;
  
  bVar3 = true;
  if ((param_1 == 0) || (*(int *)(param_1 + 0x15) >> 0x18 == 2)) {
    bVar3 = (bool)(DAT_001896a8 == 0);
    if (!(bVar3)) {
      local_1c = (SHIPUNIT *)(DAT_001896a8);
    }
    else {
      local_1c = (SHIPUNIT *)(_ncalloc(0xf8,0xf822b));
    }
    if (local_1c == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create global enterprise system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xf2);
      sttng_fatal_error(0,"Could not create global enterprise system.",config_error_exit_code());
    }
    *(undefined4 *)&local_1c->field_0x50 = 2;
    local_1c->field33_0x24 = 0x23;
    if (bVar3) {
      pvVar2 = _ncalloc(0x1554,0xf82d9);
      if (pvVar2 == (void *)0x0) {
        mono_print("%s\n","Could not create system units.");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xfa);
        sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
      }
      memcpy(pvVar2, enterprise_unit_defaults, local_1c->field33_0x24 * 0x9c);
      local_1c->field32_0x20 = (int)pvVar2;
    }
    strcpy((char *)local_1c,"Enterprise");
  }
  else {
    local_1c = (SHIPUNIT *)(_ncalloc(0xf8,0xf8376));
    if (local_1c == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create ship system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x106);
      sttng_fatal_error(0,"Could not create ship system.",config_error_exit_code());
    }
    pvVar2 = _ncalloc(0xc30,0xf840a);
    if (pvVar2 == (void *)0x0) {
      mono_print("%s\n","Could not create system units.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x109);
      sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
    }
    *(int *)&local_1c->field_0x50 = *(int *)(param_1 + 0x15) >> 0x18;
    local_1c->field33_0x24 = 0x14;
    local_1c->field32_0x20 = (int)pvVar2;
    memcpy(pvVar2, other_ship_unit_defaults, local_1c->field33_0x24 * 0x9c);
  }
  if (bVar3) {
    gl_71eb4(local_1c,&local_1c->field_0x58);
    local_1c->field51_0x54 = 0;
    *(undefined4 *)&local_1c->field_0xc0 = 0;
    *(undefined4 *)&local_1c->field_0xc4 = 0;
    *(undefined4 *)&local_1c->field_0xc8 = 0;
    *(undefined4 *)&local_1c->field_0xcc = 0;
    *(undefined4 *)&local_1c->field_0xd0 = 0;
    *(undefined4 *)&local_1c->field_0xd4 = 0;
    *(undefined4 *)&local_1c->field_0xd8 = 0;
    *(undefined4 *)&local_1c->field_0xdc = 0;
    *(undefined4 *)&local_1c->field_0xe0 = 0;
    *(undefined4 *)&local_1c->field_0xe4 = 0;
    *(undefined4 *)&local_1c->field_0xe8 = 0;
    *(undefined4 *)&local_1c->field_0xec = 0;
    *(undefined4 *)&local_1c->field_0xf0 = 0;
    *(undefined4 *)&local_1c->field_0xf4 = 0;
  }
  if (param_1 != 0) {
    *(SHIPUNIT **)(param_1 + 0x564) = local_1c;
    local_1c->field46_0x4c = param_1;
  }
  else {
    local_1c->field46_0x4c = 0;
  }
  ai_76240(local_1c);
  return local_1c;
}

void gl_708ba(int param_1,int param_2,undefined4 param_3)

{
  int extraout_EAX_00;
  int extraout_EAX;
  uint local_1c;
  int local_18;
  int local_14;
  
  for (local_1c = 0; local_1c < *(uint *)(param_1 + 0x24); local_1c = local_1c + 1) {
    local_18 = *(int *)(param_1 + 0x20) + local_1c * 0x9c;
    if ((param_2 == 0x100e) || (*(int *)(local_18 + 0x20) == param_2)) {
      *(int *)(extraout_EAX + 0x30) = (int)ROUND(__CHP(g_x87_lost));
      *(int *)(extraout_EAX_00 + 0x38) = (int)ROUND(__CHP(g_x87_lost));
      *(undefined4 *)(local_18 + 0x98) = *(undefined4 *)(local_18 + 0x38);
      *(undefined4 *)(local_18 + 0x60) = 0;
    }
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x7095c, 112 bytes. */
void gl_7095c(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  uint uStack_18;
  int local_14;
  
  for (uStack_18 = 0; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    local_14 = *(int *)(param_1 + 0x20) + uStack_18 * 0x9c;
    if ((param_2 == 0x100e) || (*(int *)(local_14 + 0x20) == param_2)) {
      *(undefined4 *)(local_14 + 0x30) = param_5;
      *(undefined4 *)(local_14 + 0x38) = param_4;
      *(undefined4 *)(local_14 + 0x3c) = param_3;
    }
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x709cc, 112 bytes. */
void gl_709cc(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  uint uStack_18;
  int local_14;
  
  for (uStack_18 = 0; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    local_14 = *(int *)(param_1 + 0x20) + uStack_18 * 0x9c;
    if ((param_2 == 0x100e) || (*(int *)(local_14 + 0x20) == param_2)) {
      *(undefined4 *)(local_14 + 0x60) = param_5;
      *(undefined4 *)(local_14 + 0x70) = param_4;
      *(undefined4 *)(local_14 + 0x6c) = param_3;
    }
  }
  return;
}

void gl_70a3c(SHIPUNIT *self)

{
  if (self != (SHIPUNIT *)0x0) {
    if (self->field32_0x20 != 0) {
      sprite_free(self->field32_0x20,"..\\engineer\\gl.cpp",0x188);
    }
    self->field32_0x20 = 0;
    sprite_free(self,"..\\engineer\\gl.cpp",0x18c);
  }
  return;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note DOS VA 0x70a96, 3258 bytes. */
void gl_70a96(SHIPUNIT *self)

{
  int iVar1;
  Menu *pMVar2;
  
  iVar1 = self->field32_0x20;
  if ((self->field46_0x4c == 0) || (*(int *)(self->field46_0x4c + 0x15) >> 0x18 == 2)) {
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0xd68);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field34_0x28 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x11ac);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1248);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x12e4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xc30);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field40_0x40 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x9c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xccc);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field35_0x2c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x444);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xc30);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field41_0x44 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x138);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1074);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xea0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    self->field36_0x30 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x270);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1110);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xea0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    self->field38_0x38 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x30c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x6b4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xccc);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xea0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field39_0x3c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x1d4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xc30);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    self->field37_0x34 = pMVar2;
  }
  else {
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x444);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    self->field34_0x28 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x6b4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    self->field39_0x3c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x618);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    self->field38_0x38 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    self->field35_0x2c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    self->field37_0x34 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    self->field36_0x30 = pMVar2;
  }
  return;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125944.
 *  @note DOS VA 0x71750, 536 bytes. */
void gl_71750(SHIPUNIT *self)

{
  if (((uint)(self->field46_0x4c) == (uint)(0)) || ((uint)(self) == (uint)(DAT_001896a8))) {
    if (self->field34_0x28 != (Menu *)0x0) {
      lists_for_each(self->field34_0x28,0);
    }
    self->field34_0x28 = (Menu *)0x0;
    if (self->field40_0x40 != (Menu *)0x0) {
      lists_for_each(self->field40_0x40,0);
    }
    self->field40_0x40 = (Menu *)0x0;
    if (self->field35_0x2c != (Menu *)0x0) {
      lists_for_each(self->field35_0x2c,0);
    }
    self->field35_0x2c = (Menu *)0x0;
    if (self->field41_0x44 != (Menu *)0x0) {
      lists_for_each(self->field41_0x44,0);
    }
    self->field41_0x44 = (Menu *)0x0;
    if (self->field36_0x30 != (Menu *)0x0) {
      lists_for_each(self->field36_0x30,0);
    }
    self->field36_0x30 = (Menu *)0x0;
    if (self->field38_0x38 != (Menu *)0x0) {
      lists_for_each(self->field38_0x38,0);
    }
    self->field38_0x38 = (Menu *)0x0;
    if (self->field39_0x3c != (Menu *)0x0) {
      lists_for_each(self->field39_0x3c,0);
    }
    self->field39_0x3c = (Menu *)0x0;
    if (self->field37_0x34 != (Menu *)0x0) {
      lists_for_each(self->field37_0x34,0);
    }
    self->field37_0x34 = (Menu *)0x0;
  }
  else {
    if (self->field34_0x28 != (Menu *)0x0) {
      lists_for_each(self->field34_0x28,0);
    }
    self->field34_0x28 = (Menu *)0x0;
    if (self->field39_0x3c != (Menu *)0x0) {
      lists_for_each(self->field39_0x3c,0);
    }
    self->field39_0x3c = (Menu *)0x0;
    if (self->field38_0x38 != (Menu *)0x0) {
      lists_for_each(self->field38_0x38,0);
    }
    self->field38_0x38 = (Menu *)0x0;
    if (self->field35_0x2c != (Menu *)0x0) {
      lists_for_each(self->field35_0x2c,0);
    }
    self->field35_0x2c = (Menu *)0x0;
    if (self->field37_0x34 != (Menu *)0x0) {
      lists_for_each(self->field37_0x34,0);
    }
    self->field37_0x34 = (Menu *)0x0;
    if (self->field36_0x30 != (Menu *)0x0) {
      lists_for_each(self->field36_0x30,0);
    }
    self->field36_0x30 = (Menu *)0x0;
  }
  return;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125b84.
 *  @note DOS VA 0x71968, 215 bytes. */
void gl_71968(SHIPUNIT *self)

{
  int iVar1;
  int local_14;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (SHIPUNIT *)(DAT_001896a8);
  }
  if (self != (SHIPUNIT *)0x0) {
    for (local_14 = 0; local_14 < (int)self->field33_0x24; local_14++) {
      iVar1 = self->field32_0x20 + local_14 * 0x9c;
      *(undefined4 *)(iVar1 + 0x58) = 0;
      *(undefined4 *)(iVar1 + 0x5c) = 0;
    }
    for (local_14 = 0; local_14 < 0x46; local_14++) {
      *(undefined4 *)(&DAT_00161388 + local_14 * 0x30) = 0;
    }
    self->field51_0x54 = 0;
    self->field64_0x64 = 0;
    self->field65_0x68 = 0;
    self->field86_0x80 = 0;
    self->field87_0x84 = 0;
    self->field104_0x98 = 0;
  }
  return;
}

#define DAT_00210d38 (*(int **)&DAT_00210d38)
/** @brief (not yet identified)
 *  @note DOS VA 0x71a4c, 124 bytes. */
void gl_71a4c(undefined4 param_1,int param_2,undefined1 *param_3)

{
  undefined1 *puVar1;
  int local_14;
  
  if (DAT_00210d3c == 0) {
    gl_71af9();
  }
  *DAT_00210d38 = *DAT_00210d38 + '\x01';
  puVar1 = (undefined1 *)(DAT_00210d3c);
  DAT_00210d3c++;
  *puVar1 = (undefined1)param_2;
  puVar1 = (undefined1 *)(DAT_00210d3c);
  DAT_00210d3c++;
  *puVar1 = (undefined1)param_1;
  for (local_14 = 0; puVar1 = (undefined1 *)DAT_00210d3c, local_14 < param_2 * 3; local_14++) {
    DAT_00210d3c++;
    *puVar1 = *param_3;
    param_3++;
  }
  return;
}
#undef DAT_00210d38

#define DAT_00210d38 (*(int **)&DAT_00210d38)
/** @brief (not yet identified)
 *  @note DOS VA 0x71ac8, 49 bytes. */
void gl_71ac8(void)

{
  awayteam_33afa(&DAT_00210b38);
  DAT_00210d3c = (undefined4)(&DAT_00210b39);
  *DAT_00210d38 = 0;
  return;
}
#undef DAT_00210d38

/** @brief (not yet identified)
 *  @note DOS VA 0x71af9, 45 bytes. */
void gl_71af9(void)

{
  DAT_00210d38 = (undefined4)(&DAT_00210b38);
  DAT_00210d3c = (undefined4)(&DAT_00210b39);
  DAT_00210b38 = 0;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71b26, 273 bytes. */
void gl_71b26(int param_1,int param_2)

{
  int iVar4;
  size_t n;
  undefined1 uVar3;
  undefined1 uVar2;
  undefined1 uVar1;
  
  iVar4 = param_2;
  n = (param_2 - param_1) * 3;
  uVar1 = (&DAT_0020f6e8)[param_1 * 3];
  uVar2 = (&DAT_0020f6e9)[param_1 * 3];
  uVar3 = (&DAT_0020f6ea)[param_1 * 3];
  if ((int)n > 0) {
    memmove(&DAT_0020f6e8 + param_1 * 3,&DAT_0020f6e8 + (param_1 + 1) * 3,n);
  }
  else {
    memmove(&DAT_0020f6e8 + (param_2 + 1) * 3,&DAT_0020f6e8 + param_2 * 3,(param_2 - param_1) * -3);
  }
  (&DAT_0020f6e8)[param_2 * 3] = uVar1;
  (&DAT_0020f6e9)[param_2 * 3] = uVar2;
  (&DAT_0020f6ea)[param_2 * 3] = uVar3;
  if (param_2 < param_1) {
    param_2 = param_1;
    param_1 = iVar4;
  }
  gl_71a4c(param_1,(param_2 - param_1) + 1,&DAT_0020f6e8 + param_1 * 3);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71c37, 246 bytes. */
void gl_71c37(uint *param_1)

{
  int iVar1;
  uint local_18;
  int local_14;
  
  for (local_18 = 0; local_18 < *param_1; local_18++) {
    if (((*(int *)(param_1[1] + local_18 * 0x54 + 0x1c) == 4) && (iVar1 = *(int *)(param_1[1] + local_18 * 0x54 + 0x20), *(int *)(iVar1 + 0x2c) != 0)) && ((*(unsigned *)(iVar1 + 0x18) & 0x10) != 0)) {
      iVar1 = *(int *)(iVar1 + 0x2c);
      if (*(int *)(iVar1 + 0x60) > 0) {
        local_14 = 0x10;
      }
      else {
        local_14 = 0x23;
      }
      local_14 = local_14 * 3;
      (&DAT_0020f6e8)[*(int *)(iVar1 + 0x2c) * 3] = (&DAT_0020f6e8)[local_14];
      (&DAT_0020f6e9)[*(int *)(iVar1 + 0x2c) * 3] = (&DAT_0020f6e9)[local_14];
      (&DAT_0020f6ea)[*(int *)(iVar1 + 0x2c) * 3] = (&DAT_0020f6ea)[local_14];
    }
  }
  gl_71a4c(1,0xc,&DAT_0020f6eb);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71d2d, 28 bytes. */
void gl_71d2d(undefined4 *param_1,int param_2)

{
  *param_1 = *(undefined4 *)(param_2 + 0x2c);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x71d49, 31 bytes. */
undefined4 gl_71d49(int param_1)

{
  return *(undefined4 *)(param_1 + 0x2c);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71d68, 267 bytes. */
void gl_71d68(int param_1,int param_2)

{
  int iVar1;
  
  if ((0 < param_1) && (param_1 <= 0xc)) {
    iVar1 = param_1 * 3;
    if (iVar1 != DAT_00164bcc) {
      if (((*(int *)(&DAT_00210b31 + iVar1) >> 0x18 != 0x20) || (*(int *)(&DAT_00210b32 + iVar1) >> 0x18 != 0x20))) {
        DAT_00210b34 = (&DAT_0020f6e8)[iVar1];
        DAT_00210b35 = (&DAT_0020f6e9)[iVar1];
        DAT_00210b36 = (&DAT_0020f6ea)[iVar1];
        DAT_00164bcc = iVar1;
      }
      else {
        DAT_00164bcc = -1;
      }
    }
    if (param_2 == 0) {
      (&DAT_0020f6e8)[iVar1] = 0x20;
      (&DAT_0020f6e9)[iVar1] = 0x20;
      (&DAT_0020f6ea)[iVar1] = 0x20;
    }
    else if (DAT_00164bcc != -1) {
      (&DAT_0020f6e8)[iVar1] = DAT_00210b34;
      (&DAT_0020f6e9)[iVar1] = DAT_00210b35;
      (&DAT_0020f6ea)[iVar1] = DAT_00210b36;
    }
    gl_71a4c(param_1,1,&DAT_0020f6e8 + iVar1);
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x71e73, 17 bytes. */
void gl_71e73(void)

{
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x71e84, 17 bytes. */
void gl_71e84(void)

{
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71e95, 17 bytes. */
void gl_71e95(void)

{
  return;
}

void gl_71eb4(SHIPUNIT *self,undefined4 *param_2)

{
  int iVar1;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (SHIPUNIT *)(DAT_001896a8);
  }
  iVar1 = self->field32_0x20;
  for (local_20 = 0; local_20 < (int)self->field33_0x24; local_20++) {
    *(undefined4 *)(local_20 * 0x9c + iVar1 + 0x4c) = 0;
    *(undefined4 *)(local_20 * 0x9c + iVar1 + 0x48) = 0;
  }
  if ((uint)(self) == (uint)(DAT_001896a8)) {
    local_1c = 0x21;
    local_18 = 0x22;
    local_14 = 0x20;
  }
  else {
    local_1c = 0x11;
    local_18 = 0x12;
    local_14 = 0x13;
  }
  *param_2 = 0xffff;
  param_2[1] = 0x14;
  param_2[2] = 0x123;
  param_2[3] = g_game_clock;
  param_2[4] = g_game_clock;
  param_2[5] = 100;
  param_2[6] = iVar1 + local_1c * 0x9c;
  param_2[7] = 0xffff;
  param_2[8] = 0x4b;
  param_2[9] = 0x123;
  param_2[10] = g_game_clock;
  param_2[0xb] = g_game_clock;
  param_2[0xc] = 100;
  param_2[0xd] = iVar1 + local_18 * 0x9c;
  param_2[0xe] = 0x960;
  param_2[0xf] = 0x123;
  param_2[0x10] = g_game_clock;
  param_2[0x12] = 0x113;
  param_2[0x13] = 0;
  param_2[0x14] = 2;
  param_2[0x18] = 0;
  param_2[0x19] = 0;
  param_2[0x11] = iVar1 + local_14 * 0x9c;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7205a, 998 bytes. */
void gl_7205a(int param_1)

{
  undefined *local_28;
  signed char local_20 [8];
  int local_18;
  undefined *local_14;
  
  if (((DAT_00164bd0 != *(int *)(param_1 + 0x60)) || (DAT_00164bd4 != *(int *)(param_1 + 0x38))) || (DAT_00164bd8 != *(int *)(param_1 + 100))) {
    awayteam_save_draw_state();
    awayteam_select_font(0);
    cpputils_fill_rect(0x94,0xee,0xee,0x164,0);
    awayteam_set_text_colors(0xd,0);
    local_18 = *(int *)(param_1 + 0x60);
    if (local_18 < 0) {
      strcpy(local_20,"---");
    }
    else {
      runtime_b0b03(local_20,"%d",(int)ROUND(__CHP(g_x87_lost)));
    }
    local_14 = (undefined *)0x0;
    if (local_18 > 0) {
      if (0x960 < local_18) {
        local_18 = 0x960;
      }
      local_14 = (undefined *)(int)ROUND(__CHP(g_x87_lost));
      for (local_28 = (undefined *)0x0; local_28 < local_14; local_28++) {
        if ((((uint)local_28 & 1) != 0) && (local_28 < (undefined *)0x64)) {
          awayteam_35106(0x163 - (int)local_28,0x9d,0xb1,0xd);
        }
      }
      awayteam_33e04(0xa0,0x159 - (int)local_14,(Menu *)local_20);
    }
    else {
      awayteam_33e04(0xa0,0x159,(Menu *)local_20);
    }
    local_18 = *(int *)(param_1 + 0x38) - *(int *)(param_1 + 0x60);
    if (local_18 > 0x960) {
      runtime_b0b03(local_20,"%d+",0x707);
      local_18 = 0x960;
    }
    else {
      if (local_18 < 0) {
        strcpy(local_20,"---");
      }
      else {
        runtime_b0b03(local_20,"%d",(int)ROUND(__CHP(g_x87_lost)));
      }
    }
    awayteam_set_text_colors(0x10,0);
    local_14 = (undefined *)0x0;
    if (local_18 > 0) {
      local_14 = (undefined *)(int)ROUND(__CHP(g_x87_lost));
      if (0x61 < (int)local_14) {
        local_14 = (undefined *)0x64;
      }
      for (local_28 = (undefined *)0x0; local_28 < local_14; local_28++) {
        if ((((uint)local_28 & 1) != 0) && (local_28 < (undefined *)0x64)) {
          awayteam_35106(0x163 - (int)local_28,0xb4,0xcf,0x10);
        }
      }
      awayteam_33e04(0xb8,0x159 - (int)local_14,(Menu *)local_20);
    }
    else {
      awayteam_33e04(0xb8,0x159,(Menu *)local_20);
    }
    awayteam_set_text_colors(0x23,0);
    if (*(int *)(param_1 + 100) < 0) {
      strcpy(local_20,"---");
    }
    else {
      runtime_b0b03(local_20,"%d",(int)ROUND(__CHP(g_x87_lost)));
    }
    local_14 = (undefined *)0x0;
    if (*(int *)(param_1 + 100) > 0) {
      local_14 = (undefined *)(int)ROUND(__CHP(g_x87_lost));
      for (local_28 = (undefined *)0x0; (local_28 < local_14 && (local_28 < (undefined *)0x64));
          local_28 = local_28 + 1) {
        if (((uint)local_28 & 1) != 0) {
          awayteam_35106(0x163 - (int)local_28,0xd2,0xe6,0x23);
        }
      }
      awayteam_33e04(0xd2,0x159 - (int)local_14,(Menu *)local_20);
    }
    else {
      awayteam_33e04(0xd2,0x159,(Menu *)local_20);
    }
    awayteam_update_span_bounds(0x94,0xee,0xee,0x164);
    awayteam_restore_draw_state();
    DAT_00164bd0 = *(int *)(param_1 + 0x60);
    DAT_00164bd4 = *(int *)(param_1 + 0x38);
    DAT_00164bd8 = *(int *)(param_1 + 100);
  }
  return;
}

void gauge_drag_gl_072440(int param_1,undefined4 param_2,int *param_3)

{
  int iVar2;
  int iVar1;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 == DAT_001896a8) {
    local_34 = 0x20;
  }
  else {
    local_34 = 0x11;
  }
  local_30 = 0;
  if ((*(unsigned *)((char *)param_3 + 0x19) & 8) == 0) {
    iVar2 = param_3[0xb];
    if (*(int *)(param_1 + 0x20) + local_34 * 0x9c == iVar2) {
      local_1c = *(int *)(param_1 + 0x78) + *(int *)(param_1 + 0x5c);
    }
    else {
      local_1c = *(int *)(param_1 + 0x90) - *(int *)(param_1 + 0xb8);
    }
    while (g_mouse_buttons != 0) {
      if (param_3[4] >= DAT_00158384) {
        local_24 = 0;
      }
      else {
        if (param_3[6] == 0x1000) {
          if (DAT_00158384 >= param_3[4] + 100) {
            local_24 = 10;
          }
          else {
            if (DAT_00158384 < param_3[4] + 1) {
              local_24 = 0;
            }
            else if (DAT_00158384 < param_3[4] + 9) {
              local_24 = 1;
            }
            else {
              local_24 = (int)ROUND(__CHP(g_x87_lost));
            }
          }
        }
        else if (DAT_00158384 >= param_3[4] + 0x77) {
          local_24 = 100;
        }
        else {
          local_24 = (int)ROUND(__CHP(g_x87_lost));
        }
      }
      if ((*(unsigned *)(param_3 + 6) & 0xf) != 0) {
        if ((param_3[6] & 0xf0U) == 0x10) {
          iVar1 = (int)ROUND(__CHP(g_x87_lost));
          if (iVar1 - *(int *)(iVar2 + 100) < local_1c) {
            local_1c = local_1c - (iVar1 - *(int *)(iVar2 + 100));
          }
          if (param_3[1] < local_24) {
            local_24 = param_3[1];
          }
          *param_3 = local_24;
          *(int *)(iVar2 + 100) = iVar1;
        }
        else if ((param_3[6] & 0xf0U) == 0x20) {
          if ((*(unsigned *)((char *)param_3 + 0x19) & 2) == 0) {
            iVar1 = (int)ROUND(__CHP(g_x87_lost));
            if (iVar1 - *(int *)(iVar2 + 0x30) < local_1c) {
              local_1c = local_1c - (iVar1 - *(int *)(iVar2 + 0x30));
            }
            *param_3 = local_24;
            *(int *)(iVar2 + 0x34) = iVar1;
          }
          else if (*(int *)(iVar2 + 0x60) == 0) {
            *param_3 = local_24;
            *(int *)(iVar2 + 0x34) = (int)ROUND(__CHP(g_x87_lost));
          }
        }
      }
      if (param_3[6] == 0x1000) {
        if (local_24 <= 0) {
          *param_3 = 0;
        }
        else if (local_24 >= 10) {
          *param_3 = 10;
        }
        else {
          *param_3 = local_24;
        }
        *(int *)(iVar2 + 0x34) = local_24;
      }
      gl_update_ship_power(param_1);
      gl_733b0(param_2);
      gl_7205a(param_1 + 0x58);
      if (local_30 < g_game_clock) {
        gl_71b26(0x77,0x7f);
        gl_71b26(0x72,0x68);
        gl_71b26(0x48,0x52);
        local_30 = g_game_clock + 0x12;
        gl_71ac8();
      }
      mech_6d22c(iVar2,0);
      sprite_2769f();
      audio_756a4();
    }
    param_3[2] = *param_3;
    param_3[3] = param_3[1];
  }
  return;
}

/** Power and condition fields from one 0x9c-byte engineering unit. */
struct EngineeringPowerUnit {
  char reserved_00[0x20];
  unsigned int kind;
  char reserved_24[0xc];
  int current_power;
  int desired_power;
  int maximum_power;
  char reserved_3c[0x24];
  int reserve_power;
  char reserved_64[0xc];
  int available_power;
  char reserved_74[0x28];
};

/** Running ship power totals stored at ship offset 0xc0. */
struct EngineeringPowerTotals {
  char reserved_00[0x1c];
  int reserve_power;
  int available_power;
  int current_power;
  int maximum_power;
};

/** Scratch state for updating ship power and the life-support alarm. */
struct ShipPowerFrame {
  int report_clock_delta;
  unsigned int paused_unit_kind;
  unsigned long *pause_flash_flag;  /**< Saved flag address from the DOS flash branch. */
  EngineeringPowerTotals *totals;
  int *reactor;
  EngineeringPowerUnit *unit;
  unsigned int index;
  int pause_clock_delta;
};

/** Update engineering power totals, ship status, and life-support warnings.
 *  @note DOS VA 0x727c6, 1580 bytes. */
void gl_update_ship_power(int ship)
{
  ShipPowerFrame frame;

  frame.totals = 0;
  frame.reactor = 0;
  frame.unit = 0;
  if ((int)(DAT_00210d48 - g_game_clock) > 0) {
    frame.pause_clock_delta = DAT_00210d48 - g_game_clock;
  }
  else {
    frame.pause_clock_delta = -(DAT_00210d48 - g_game_clock);
  }
  if (frame.pause_clock_delta > 0x110d) {
    DAT_00210d48 = g_game_clock;
  }
  frame.reactor = (int *)(ship + 0x58);
  frame.totals = (EngineeringPowerTotals *)(ship + 0xc0);
  if (DAT_00210ae4 && g_ui_mode == 9) {
    cpputils_fill_rect(0x94, 0xe6, 0xed, 0xf4, 0);
    awayteam_35106(0xe6, 0x94, 0xed, 0x10);
    awayteam_35106(0xf4, 0x94, 0xed, 0x10);
    awayteam_350ce(0x94, 0xe6, 0xf4, 0x10);
    awayteam_350ce(0xed, 0xe6, 0xf4, 0x10);
    if ((int)DAT_00210d48 < (int)g_game_clock) {
      if (DAT_00210d44 == 0) {
        DAT_00210d44 = 1;
        frame.pause_flash_flag = &DAT_00210d44;
      }
      else {
        DAT_00210d44 = 0;
        frame.pause_flash_flag = &DAT_00210d44;
      }
      DAT_00210d48 = g_game_clock + 0x48;
    }
    awayteam_save_draw_state();
    awayteam_select_font(0);
    awayteam_set_text_colors(0xff, 0);
    if (DAT_00210d44 != 0) {
      awayteam_33e04(0xa5, 0xe9, (Menu *)"Time Paused");
    }
    awayteam_update_span_bounds(0x94, 0xe6, 0xed, 0xf4);
    frame.reactor[0x18] = 0;
    for (frame.index = 0; frame.index < *(unsigned int *)(ship + 0x24); frame.index++) {
      frame.unit = (EngineeringPowerUnit *)*(int *)(ship + 0x20) + frame.index;
      frame.paused_unit_kind = frame.unit->kind;
      if (frame.paused_unit_kind < 5) {
        if (frame.paused_unit_kind == 2) {
          continue;
        }
      }
      else if (frame.paused_unit_kind <= 6 || frame.paused_unit_kind == 13) {
        continue;
      }
      frame.reactor[0x18] += frame.unit->desired_power - frame.unit->current_power;
    }
    gl_7205a(frame.reactor);
    return;
  }

  ship_reactor_tick(ship);
  *(int *)(ship + 0xbc) = 0;
  *(int *)(ship + 0xb8) = 0;
  if (*(int *)(ship + 0x54) < (int)g_game_clock) {
    if (ship != DAT_001896a8 || *(byte *)(DAT_001896a0 + 0xac)) {
      if (*(int *)(ship + 0x4c) != 0) {
        ai_entity_pointer_within(ship);
      }
      else {
        ship_status_report(ship, 0);
      }
    }
    else if (ship == DAT_001896a8) {
      ship_status_report(ship, 0);
    }
    *(int *)(ship + 0x54) = g_game_clock + 0x5af;
  }
  else {
    if (*(int *)(ship + 0x54) - (int)g_game_clock > 0) {
      frame.report_clock_delta = *(int *)(ship + 0x54) - g_game_clock;
    }
    else {
      frame.report_clock_delta = -(*(int *)(ship + 0x54) - g_game_clock);
    }
    if (frame.report_clock_delta > 0x110d) {
      *(int *)(ship + 0x54) = g_game_clock;
    }
  }
  frame.totals->available_power = 0;
  frame.totals->reserve_power = 0;
  frame.totals->maximum_power = 0;
  frame.totals->current_power = 0;
  for (frame.index = 0; frame.index < *(unsigned int *)(ship + 0x24); frame.index++) {
    frame.unit = (EngineeringPowerUnit *)*(int *)(ship + 0x20) + frame.index;
    switch (frame.unit->kind) {
    case 2:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      frame.totals->maximum_power += frame.unit->maximum_power;
      frame.totals->current_power += frame.unit->current_power;
      gl_7382e(ship, frame.unit);
      gl_73452(ship, frame.unit);
      break;
    case 5:
    case 6:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      units_73f02(ship, frame.unit);
      gl_73452(ship, frame.unit);
      break;
    case 13:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      frame.totals->maximum_power += frame.unit->maximum_power;
      frame.totals->current_power += frame.unit->current_power;
      gl_73452(ship, frame.unit);
      break;
    default:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      frame.totals->maximum_power += frame.unit->maximum_power;
      frame.totals->current_power += frame.unit->current_power;
      gl_unit_power_step(ship, frame.unit);
      gl_73452(ship, frame.unit);
      break;
    }
  }
  if (ship == DAT_001896a8) {
    frame.unit = (EngineeringPowerUnit *)(*(int *)(ship + 0x20) + 0xe04);
    int life_support_percent = (int)((double)frame.unit->current_power / frame.unit->maximum_power * 100.0);
    if (life_support_percent <= (int)g_life_support_last) {
      g_life_support_last = life_support_percent;
      if (life_support_percent > 0x30 && life_support_percent < 0x34) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5c, 0);
      }
      else if (life_support_percent > 0x17 && life_support_percent < 0x1b) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5d, 0);
      }
      else if (life_support_percent > 0 && life_support_percent < 3) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5e, 0);
      }
      if (frame.unit->current_power <= 0) {
        if (g_life_support_timer == 0) {
          g_life_support_timer = g_game_clock + 0x16bc;
          sound_cue_play(0x6b, 0);
          sound_cue_queue(0x5f, 0);
        }
        else {
          sound_cue_play(0x6b, 0);
          if ((int)g_game_clock > (int)g_life_support_timer) {
            g_space_mode = 0x1fe;
            DAT_00210df8 = 1;
          }
        }
      }
      else {
        g_life_support_timer = 0;
      }
    }
  }
}

/** The ship fields used by the reactor, starting at ship offset 0x58. */
struct ShipReactorState {
  char reserved_00[4];
  int primary_delta;
  char reserved_08[4];
  int primary_tick;
  int primary_wear_tick;
  int primary_override;
  char reserved_18[8];
  int secondary_delta;
  char reserved_24[4];
  int secondary_tick;
  int secondary_wear_tick;
  int secondary_override;
  char reserved_34[4];
  int reserve;
  char reserved_3c[4];
  int repair_tick;
};

/** The percentage field on a reactor's attached gauge record. */
struct ReactorGauge {
  char reserved_00[4];
  int percentage;
};

/** Engineering system table entry used by the two reactor feeds and the reserve. */
struct ReactorSystem {
  char reserved_00[0x30];
  int output;
  char reserved_34[4];
  int max_output;
  char reserved_3c[0x24];
  int damage;
  int repair_remaining;
  char reserved_68[8];
  int damage_capacity;
  char reserved_74[4];
  int condition;
  char reserved_7c[0xc];
  ReactorGauge *gauge;
  char reserved_8c[0x10];
};

/** DOS frame slots for the tick calculation and its x87 scratch values. */
struct ReactorTickFrame {
  int capped_reserve;
  int positive_reserve;
  int tick_delta;
  ReactorSystem *system;
  ReactorGauge *gauge;
  ShipReactorState *state;
  float load;
  float condition;
  float elapsed;
  int wear;
  int efficiency;
  int enterprise;         /**< DOS retains the ship-class selection in this slot. */
  int reserve_index;
  int primary_index;
  int secondary_index;
  int reserve_capacity;
  float damage;
  float damage_capacity;
};

extern const float reactor_primary_tick_min;            /* DOS 0xf8559 */
extern const double reactor_primary_tick_scale;         /* DOS 0xf855d */
extern const double reactor_primary_condition_scale;    /* DOS 0xf8565 */
extern const double reactor_primary_load_threshold;     /* DOS 0xf856d */
extern const double reactor_primary_load_offset;        /* DOS 0xf8575 */
extern const double reactor_primary_load_scale;         /* DOS 0xf857d */
extern const double reactor_primary_delta_scale;        /* DOS 0xf8585 */
extern const float reactor_primary_recovery_threshold;  /* DOS 0xf858d */
extern const double reactor_primary_efficiency_scale;   /* DOS 0xf8591 */
extern const float reactor_secondary_tick_min;          /* DOS 0xf8599 */
extern const double reactor_secondary_tick_scale;       /* DOS 0xf859d */
extern const double reactor_secondary_condition_scale;  /* DOS 0xf85a5 */
extern const double reactor_secondary_load_threshold;   /* DOS 0xf85ad */
extern const double reactor_secondary_load_offset;      /* DOS 0xf85b5 */
extern const double reactor_secondary_load_scale;       /* DOS 0xf85bd */
extern const double reactor_secondary_delta_scale;      /* DOS 0xf85c5 */
extern const double reactor_secondary_wear_base;        /* DOS 0xf85cd */
extern const double reactor_secondary_wear_scale;       /* DOS 0xf85d5 */
extern const float reactor_secondary_recovery_threshold; /* DOS 0xf85dd */
extern const double reactor_secondary_efficiency_scale; /* DOS 0xf85e1 */
extern const double reactor_gauge_scale;                 /* DOS 0xf85e9 */
void reactor_warning(int channel, int efficiency, unsigned int condition);

/** Update the reactor feeds, reserve, and damage from elapsed game ticks.
 *  @note DOS VA 0x72df2, 1470 bytes. */
void ship_reactor_tick(int ship_address)
{
  ReactorTickFrame frame;
  frame.wear = 0;
  frame.enterprise = 0;
  if (ship_address == DAT_001896a8) {
    frame.reserve_index = 0x20;
    frame.primary_index = 0x22;
    frame.secondary_index = 0x21;
    frame.enterprise = 1;
  }
  else {
    frame.reserve_index = 0x11;
    frame.primary_index = 0x13;
    frame.secondary_index = 0x12;
  }

  frame.state = (ShipReactorState *)(ship_address + 0x58);

  /* Integrate the primary feed and adjust its condition under load. */
  frame.tick_delta = (int)g_game_clock - frame.state->primary_tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_primary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_primary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->primary_tick = g_game_clock;
    frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.primary_index;
    frame.load = (float)frame.system->output / (float)frame.system->max_output;
    frame.condition = frame.system->condition / reactor_primary_condition_scale;
    if (frame.load >= reactor_primary_load_threshold) {
      frame.load = (frame.load + reactor_primary_load_offset) * reactor_primary_load_scale + 1.0;
    }
    frame.state->primary_delta = (int)(frame.load * reactor_primary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->primary_wear_tick < (int)g_game_clock) {
        if (frame.state->primary_override == 100) {
          frame.state->primary_override = 99;
          frame.state->primary_wear_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->condition;
          if (frame.system->condition < 0) {
            frame.system->condition = 0;
          }
          frame.state->primary_wear_tick = (int)g_game_clock + 0x5af - (100 - frame.system->condition) * 4;
        }
      }
    }
    else if (frame.load * reactor_primary_recovery_threshold < frame.condition &&
             frame.state->reserve > 25 && frame.state->primary_wear_tick < (int)g_game_clock) {
      ++frame.system->condition;
      if (frame.system->condition > 95) {
        frame.system->condition = 95;
      }
      frame.state->primary_wear_tick = (int)g_game_clock + 0x110d;
    }

    frame.efficiency = (int)(frame.load * frame.condition * reactor_primary_efficiency_scale);
    if (frame.wear && ship_address == DAT_001896a8 && (frame.system->condition <= 0x32 || frame.efficiency < 0x36)) {
      reactor_warning(0, frame.efficiency, frame.system->condition);
    }
  }
  else {
    frame.state->primary_delta = 0;
  }

  /* The secondary feed uses its own scaling and wear curve. */
  frame.tick_delta = (int)g_game_clock - frame.state->secondary_tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_secondary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_secondary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->secondary_tick = g_game_clock;
    frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.secondary_index;
    frame.load = (float)frame.system->output / (float)frame.system->max_output;
    frame.condition = frame.system->condition / reactor_secondary_condition_scale;
    if (frame.load >= reactor_secondary_load_threshold) {
      frame.load = (frame.load + reactor_secondary_load_offset) * reactor_secondary_load_scale + 1.0;
    }
    frame.state->secondary_delta = (int)(frame.load * reactor_secondary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->secondary_wear_tick < (int)g_game_clock) {
        if (frame.state->secondary_override == 100) {
          frame.state->secondary_override = 99;
          frame.state->secondary_wear_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->condition;
          if (frame.system->condition < 0) {
            frame.system->condition = 0;
          }
          frame.tick_delta = (int)((reactor_secondary_wear_base - frame.system->condition) * reactor_secondary_wear_scale);
          frame.state->secondary_wear_tick = (int)g_game_clock + 0x5af - frame.tick_delta;
        }
      }
    }
    else if (frame.load * reactor_secondary_recovery_threshold < frame.condition &&
             frame.state->reserve > 25 && frame.state->secondary_wear_tick < (int)g_game_clock) {
      ++frame.system->condition;
      if (frame.system->condition > 95) {
        frame.system->condition = 95;
      }
      frame.state->secondary_wear_tick = (int)g_game_clock + 0x110d;
    }

    frame.efficiency = (int)(frame.load * frame.condition * reactor_secondary_efficiency_scale);
    if (frame.wear && (frame.system->condition <= 0x32 || frame.efficiency < 0x36) && ship_address == DAT_001896a8) {
      reactor_warning(1, frame.efficiency, frame.system->condition);
    }
  }
  else {
    frame.state->secondary_delta = 0;
  }

  /* Blend the two feeds and cap the reserve by the damage-adjusted capacity. */
  frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.reserve_index;
  frame.damage = (float)frame.system->damage;
  frame.damage_capacity = (float)frame.system->damage_capacity;
  if (frame.system->damage) {
    frame.reserve_capacity = (int)((frame.damage_capacity - frame.damage) / frame.damage_capacity * (float)frame.system->max_output);
  }
  else {
    frame.reserve_capacity = frame.system->max_output;
  }

  frame.state->reserve += (frame.state->secondary_delta + frame.state->primary_delta) >> 1;
  frame.capped_reserve = frame.state->reserve < frame.reserve_capacity ? frame.state->reserve : frame.reserve_capacity;
  frame.state->reserve = frame.capped_reserve;
  frame.positive_reserve = frame.state->reserve > 0 ? frame.state->reserve : 0;
  frame.state->reserve = frame.positive_reserve;

  if (frame.system->damage && frame.system->repair_remaining && (int)g_game_clock > frame.state->repair_tick) {
    if (frame.state->secondary_delta + frame.state->primary_delta > 0 || frame.state->reserve) {
      --frame.system->damage;
      --frame.system->repair_remaining;
    }
    frame.state->repair_tick = (int)g_game_clock + 0x123;
  }

  frame.system->output = frame.state->reserve;
  if (frame.system->gauge) {
    frame.gauge = frame.system->gauge;
    frame.gauge->percentage = (int)((float)frame.system->output / (float)frame.system->max_output * reactor_gauge_scale);
    if (frame.gauge->percentage > 97) {
      frame.gauge->percentage = 100;
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x733b0, 162 bytes. */
void gl_733b0(uint *param_1)

{
  uint local_18;
  int *local_14;
  
  for (local_18 = 0; local_18 < *param_1; local_18++) {
    if (*(int *)(param_1[1] + local_18 * 0x54 + 0x1c) == 4) {
      local_14 = *(int **)(param_1[1] + local_18 * 0x54 + 0x20);
      if (((local_14[2] != *local_14) || (local_14[3] != local_14[1])) || ((*(unsigned *)((char *)local_14 + 0x19) & 2) != 0)) {
        awayteam_3228c(local_14);
      }
      local_14[2] = *local_14;
      local_14[3] = local_14[1];
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x73452, 988 bytes. */
void gl_73452(int param_1,int param_2)

{
  int *extraout_EAX_03;
  int extraout_EAX_02;
  int *extraout_EAX_01;
  int *extraout_EAX_00;
  int extraout_EAX;
  undefined4 local_50;
  undefined4 local_4c;
  undefined4 local_48;
  undefined4 local_44;
  undefined4 local_40;
  int local_3c;
  int local_38;
  undefined4 local_34;
  undefined4 local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = *(int *)(param_2 + 0x8c);
  local_1c = *(int *)(param_2 + 0x88);
  if ((((param_1 != DAT_001896a8)) || (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0')) && (*(int *)(param_2 + 0x94) != *(int *)(param_2 + 0x60))) {
    if (*(int *)(param_2 + 0x94) < *(int *)(param_2 + 100)) {
      *(int *)(param_2 + 100) = *(int *)(param_2 + 100) + -1;
    }
    else if (*(int *)(param_2 + 100) < *(int *)(param_2 + 0x94)) {
      *(int *)(param_2 + 100) = *(int *)(param_2 + 100) + 1;
    }
    if (*(int *)(param_2 + 100) > 0) {
      local_30 = *(undefined4 *)(param_2 + 100);
    }
    else {
      local_30 = 0;
    }
    *(undefined4 *)(param_2 + 100) = local_30;
    if (*(int *)(param_2 + 100) < *(int *)(param_2 + 0x70)) {
      local_34 = *(undefined4 *)(param_2 + 100);
    }
    else {
      local_34 = *(undefined4 *)(param_2 + 0x70);
    }
    *(undefined4 *)(param_2 + 100) = local_34;
  }
  if (*(int *)(param_2 + 0x60) < *(int *)(param_2 + 100)) {
    *(undefined4 *)(param_2 + 100) = *(undefined4 *)(param_2 + 0x60);
  }
  if (*(int *)(param_2 + 0x70) < *(int *)(param_2 + 0x60)) {
    *(undefined4 *)(param_2 + 0x60) = *(undefined4 *)(param_2 + 0x70);
  }
  if ((param_1 != DAT_001896a8)) {
    *(undefined4 *)(param_2 + 100) = *(undefined4 *)(param_2 + 0x60);
  }
  else if ((*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0') && (*(undefined4 *)(param_2 + 100) = *(undefined4 *)(param_2 + 0x60), local_14 != 0)) {
    *(int *)(extraout_EAX + 4) = (int)ROUND(__CHP(g_x87_lost));
    *extraout_EAX_00 = (int)ROUND(__CHP(g_x87_lost));
  }
  if (((0 < *(int *)(param_2 + 100)) && (*(int *)(param_2 + 0x5c) < g_game_clock)) && ((0 < *(int *)(param_1 + 0x90) || ((0 < *(int *)(param_1 + 0x5c) || (0 < *(int *)(param_1 + 0x78))))))) {
    local_3c = (int)ROUND(__CHP(g_x87_lost)) + 1;
    if (4 < local_3c) {
      local_3c = 5;
    }
    *(int *)(param_2 + 100) = *(int *)(param_2 + 100) - local_3c;
    *(int *)(param_2 + 0x60) = *(int *)(param_2 + 0x60) - local_3c;
    if (*(int *)(param_2 + 100) > 0) {
      local_40 = *(undefined4 *)(param_2 + 100);
    }
    else {
      local_40 = 0;
    }
    *(undefined4 *)(param_2 + 100) = local_40;
    if (*(int *)(param_2 + 0x60) > 0) {
      local_44 = *(undefined4 *)(param_2 + 0x60);
    }
    else {
      local_44 = 0;
    }
    *(undefined4 *)(param_2 + 0x60) = local_44;
    if (*(int *)(param_1 + 0x90) != 0) {
      *(int *)(param_1 + 0x90) = *(int *)(param_1 + 0x90) - local_3c;
    }
    else {
      if (*(int *)(param_1 + 0x5c) != 0) {
        *(int *)(param_1 + 0x5c) = *(int *)(param_1 + 0x5c) - local_3c;
      }
      else {
        if (*(int *)(param_1 + 0x78) != 0) {
          *(int *)(param_1 + 0x78) = *(int *)(param_1 + 0x78) - local_3c;
        }
      }
    }
    if (*(int *)(param_1 + 0x90) > 0) {
      local_48 = *(undefined4 *)(param_1 + 0x90);
    }
    else {
      local_48 = 0;
    }
    *(undefined4 *)(param_1 + 0x90) = local_48;
    if (*(int *)(param_1 + 0x5c) > 0) {
      local_4c = *(undefined4 *)(param_1 + 0x5c);
    }
    else {
      local_4c = 0;
    }
    *(undefined4 *)(param_1 + 0x5c) = local_4c;
    if (*(int *)(param_1 + 0x78) > 0) {
      local_50 = *(undefined4 *)(param_1 + 0x78);
    }
    else {
      local_50 = 0;
    }
    *(undefined4 *)(param_1 + 0x78) = local_50;
    if ((*(int *)(param_2 + 0x60) == 0) && (local_1c != 0)) {
      *extraout_EAX_01 = (int)ROUND(__CHP(g_x87_lost));
    }
    *(int *)(param_2 + 0x5c) = g_game_clock + 0x123;
  }
  if (local_14 != 0) {
    *(int *)(extraout_EAX_02 + 4) = (int)ROUND(__CHP(g_x87_lost));
    *extraout_EAX_03 = (int)ROUND(__CHP(g_x87_lost));
  }
  *(int *)(param_1 + 0xbc) = *(int *)(param_1 + 0xbc) + *(int *)(param_2 + 100);
  *(int *)(param_1 + 0xb8) = *(int *)(param_1 + 0xb8) + *(int *)(param_2 + 100);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7382e, 718 bytes. */
void gl_7382e(int param_1,int param_2)

{
  int *extraout_EAX_00;
  int extraout_EAX;
  undefined4 *puVar1;
  int local_2c;
  int local_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  int local_18;
  int local_14;
  
  puVar1 = *(undefined4 **)(param_2 + 0x88);
  if (*(int *)(param_2 + 0x60) <= 0) {
    if ((((param_1 != DAT_001896a8) || (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0')) && (*(int *)(param_2 + 0x58) < g_game_clock)) && (*(int *)(param_2 + 0x98) != *(int *)(param_2 + 0x30))) {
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
      if ((0 < *(int *)(param_1 + 0xa0)) && (*(int *)(param_2 + 0x58) < g_game_clock)) {
        if (*(int *)(param_1 + 0x90) >= 0x19) {
          *(int *)(param_1 + 0xa0) = *(int *)(param_1 + 0xa0) + -1;
          *(int *)(param_1 + 0x90) = *(int *)(param_1 + 0x90) + -0x19;
          *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + 1;
          *(int *)(param_2 + 0x58) = g_game_clock + *(int *)(param_2 + 0x40);
        }
        else {
          if (*(int *)(param_1 + 0x5c) >= 0x19) {
            *(int *)(param_1 + 0xa0) = *(int *)(param_1 + 0xa0) + -1;
            *(int *)(param_1 + 0x5c) = *(int *)(param_1 + 0x5c) + -0x19;
            *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + 1;
            *(int *)(param_2 + 0x58) = g_game_clock + *(int *)(param_2 + 0x40);
          }
          else {
            if (0x18 < *(int *)(param_1 + 0x78)) {
              *(int *)(param_1 + 0xa0) = *(int *)(param_1 + 0xa0) + -1;
              *(int *)(param_1 + 0x78) = *(int *)(param_1 + 0x78) + -0x19;
              *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + 1;
              *(int *)(param_2 + 0x58) = g_game_clock + *(int *)(param_2 + 0x40);
            }
          }
        }
      }
    }
    else if ((*(int *)(param_2 + 0x34) < *(int *)(param_2 + 0x30)) && (*(int *)(param_2 + 0x58) < g_game_clock)) {
      *(int *)(param_1 + 0xa0) = *(int *)(param_1 + 0xa0) + 1;
      *(int *)(param_1 + 0x90) = *(int *)(param_1 + 0x90) + 0x14;
      *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + -1;
      *(int *)(param_2 + 0x58) = g_game_clock + (*(int *)(param_2 + 0x40) >> 1);
    }
    if (puVar1 != (undefined4 *)0x0) {
      *(int *)(extraout_EAX + 4) = (int)ROUND(__CHP(g_x87_lost));
      if (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0') {
        *extraout_EAX_00 = (int)ROUND(__CHP(g_x87_lost));
      }
    }
  }
  else if (puVar1 != (undefined4 *)0x0) {
    *puVar1 = 0;
    puVar1[1] = 0;
  }
  return;
}

void gl_unit_power_step(int param_1,int param_2)

{
  int local_50;
  int local_4c;
  undefined4 local_48;
  undefined4 local_44;
  int local_40;
  int local_3c;
  undefined4 local_38;
  undefined4 local_34;
  double local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  float local_1c;
  int local_18;
  undefined4 *local_14;
  
  local_14 = *(undefined4 **)(param_2 + 0x88);
  if (*(int *)(param_2 + 0x60) <= 0) {
    if (param_1 != DAT_001896a8) {
      *(undefined4 *)(param_2 + 0x34) = *(undefined4 *)(param_2 + 0x38);
    }
    if ((*(int *)(param_2 + 0x4c) != 0) && ((g_ui_mode == 7 || (g_ui_mode == 9)))) {
      if (1.0 <= (float)(g_game_clock - *(int *)(param_2 + 0x48)) / (float)(*(double *)&DAT_000f8625)) {
        local_1c = 1.0;
      }
      local_1c = (float)*(int *)(param_2 + 0x4c) * local_1c;
      if (1.0 <= local_1c) {
        if ((float)*(int *)(param_1 + 0x90) >= local_1c) {
          *(int *)(param_1 + 0x90) = *(int *)(param_1 + 0x90) - (int)ROUND(__CHP(g_x87_lost));
        }
        else {
          *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) - (int)ROUND(__CHP(g_x87_lost));
          if (*(int *)(param_2 + 0x30) > 0) {
            local_34 = *(undefined4 *)(param_2 + 0x30);
          }
          else {
            local_34 = 0;
          }
          *(undefined4 *)(param_2 + 0x30) = local_34;
        }
        *(int *)(param_2 + 0x48) = g_game_clock;
      }
    }
    if (((param_1 != DAT_001896a8) || (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0')) && (*(int *)(param_2 + 0x58) < g_game_clock)) {
      if (*(int *)(param_2 + 0x98) != *(int *)(param_2 + 0x30)) {
        if (*(int *)(param_2 + 0x90) != 0) {
          if (*(int *)(param_2 + 0x98) < *(int *)(param_2 + 0x90)) {
            local_38 = *(undefined4 *)(param_2 + 0x98);
          }
          else {
            local_38 = *(undefined4 *)(param_2 + 0x90);
          }
          *(undefined4 *)(param_2 + 0x98) = local_38;
        }
        if (*(int *)(param_2 + 0x98) < *(int *)(param_2 + 0x34)) {
          *(int *)(param_2 + 0x34) = *(int *)(param_2 + 0x34) + -1;
        }
        else if (*(int *)(param_2 + 0x34) < *(int *)(param_2 + 0x98)) {
          *(int *)(param_2 + 0x34) = *(int *)(param_2 + 0x34) + 1;
        }
        if (*(int *)(param_2 + 0x34) > 0) {
          local_44 = *(undefined4 *)(param_2 + 0x34);
        }
        else {
          local_44 = 0;
        }
        *(undefined4 *)(param_2 + 0x34) = local_44;
        if (*(int *)(param_2 + 0x34) < *(int *)(param_2 + 0x38)) {
          local_48 = *(undefined4 *)(param_2 + 0x34);
        }
        else {
          local_48 = *(undefined4 *)(param_2 + 0x38);
        }
        *(undefined4 *)(param_2 + 0x34) = local_48;
      }
      if (*(int *)(param_2 + 0x88) != 0) {
        units_74703(param_2,*(undefined4 *)(param_2 + 0x88));
      }
    }
    if (*(int *)(param_2 + 0x30) < *(int *)(param_2 + 0x34)) {
      if ((0 < *(int *)(param_1 + 0x90)) && (*(int *)(param_2 + 0x58) < g_game_clock)) {
        local_4c = (int)ROUND(__CHP(g_x87_lost)) + 1;
        if (4 < local_4c) {
          local_4c = 5;
        }
        *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + local_4c;
        *(int *)(param_1 + 0x90) = *(int *)(param_1 + 0x90) - local_4c;
        *(int *)(param_2 + 0x58) = g_game_clock + *(int *)(param_2 + 0x40);
      }
    }
    else if ((*(int *)(param_2 + 0x34) < *(int *)(param_2 + 0x30)) && (*(int *)(param_2 + 0x58) < g_game_clock)) {
      if (*(int *)(param_1 + 0x9c) != 0) {
        local_20 = *(int *)(param_1 + 0x9c);
        if (((*(int *)(local_20 + 0x60) != 0) && (*(int *)(local_20 + 100) != 0))) {
          *(int *)(local_20 + 0x60) = *(int *)(local_20 + 0x60) + -1;
          *(int *)(local_20 + 100) = *(int *)(local_20 + 100) + -1;
          *(int *)(param_1 + 0x98) = g_game_clock + 0x123;
        }
        else {
          *(int *)(param_1 + 0x90) = *(int *)(param_1 + 0x90) + 1;
        }
      }
      else {
        *(int *)(param_1 + 0x90) = *(int *)(param_1 + 0x90) + 1;
      }
      *(int *)(param_2 + 0x30) = *(int *)(param_2 + 0x30) + -1;
      *(int *)(param_2 + 0x58) = g_game_clock + (*(int *)(param_2 + 0x40) >> 1);
    }
    if (local_14 != (undefined4 *)0x0) {
      units_74653(param_2,local_14);
    }
    *(int *)(param_1 + 0xb8) =
         *(int *)(param_1 + 0xb8) + (*(int *)(param_2 + 0x34) - *(int *)(param_2 + 0x30));
    *(int *)(param_1 + 0xbc) = *(int *)(param_1 + 0xbc) + *(int *)(param_2 + 0x30);
  }
  else if (local_14 != (undefined4 *)0x0) {
    *local_14 = 0;
    local_14[1] = 0;
  }
  return;
}
