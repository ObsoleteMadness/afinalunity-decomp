/** @file camera.cpp */

#define NOPROTO_camera_8f36d
#define NOPROTO_camera_8f5ed
#define NOPROTO_camera_8f86e
#define NOPROTO_camera_906a2
#define NOPROTO_camera_91c78
#define NOPROTO_camera_8f210
#define NOPROTO_camera_out_memory
#define NOPROTO_camera_8f692
#define NOPROTO_camera_8f7cc
#define NOPROTO_camera_8f924
#define NOPROTO_camera_ship_in_range
#define NOPROTO_camera_8faf8
#define NOPROTO_camera_8fc4d
#define NOPROTO_camera_8fe04
#define NOPROTO_camera_8fe75
#define NOPROTO_camera_8fef1
#define NOPROTO_camera_8ff60
#define NOPROTO_camera_8ffdb
#define NOPROTO_camera_90059
#define NOPROTO_camera_900d1
#define NOPROTO_camera_9031e
#define NOPROTO_camera_90537
#define NOPROTO_camera_907ae
#define NOPROTO_camera_90a80
#define NOPROTO_camera_90b67
#define NOPROTO_camera_90c4b
#define NOPROTO_camera_90e5f
#define NOPROTO_camera_90eaa
#define NOPROTO_camera_910df
#define NOPROTO_camera_9112a
#define NOPROTO_camera_91175

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Upper 128 colours of g_palette (g_palette + 0x180). [asm] Was Ghidra DAT_0020f868 (DOS 0x20f868). */
#define g_palette_upper_half (DAT_0020f868)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Space combat state flags (bit 0 and bit 1 tested in space_80e90). [inf] Was Ghidra DAT_00210df4 (DOS 0x210df4). */
#define g_space_flags (DAT_00210df4)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Non-zero while ship explosions need updating. [inf] Was Ghidra DAT_00167f90 (DOS 0x167f90). */
#define g_ship_explosion_active (DAT_00167f90)

/** Non-zero once the computer rectangle has been set. [inf] Was Ghidra DAT_00210350 (DOS 0x210350). */
#define g_computer_rect_valid (DAT_00210350)

/** Scanner ship pointer A (texture/AI info tested before drawing). [inf] Was Ghidra DAT_00211378 (DOS 0x211378). */
#define g_scanner_ship_a (DAT_00211378)

/** Scanner ship pointer B. [inf] Was Ghidra DAT_00211374 (DOS 0x211374). */
#define g_scanner_ship_b (DAT_00211374)

/** Default value 0x2da stored by camera_8ef28. [inf] Was Ghidra DAT_00210354 (DOS 0x210354). */
#define g_camera_default_angle (DAT_00210354)

/** Per-camera-mode game-clock deadlines (dword array) before it may be chosen again. [inf] Was Ghidra DAT_002112e8 (DOS 0x2112e8). */
#define g_camera_cooldowns (DAT_002112e8)

/** Per-camera-mode priority values (dword array) compared with param_3. [inf] Was Ghidra DAT_002112c8 (DOS 0x2112c8). */
#define g_camera_priorities (DAT_002112c8)

/** Per-camera-mode parameter table (dword per mode). [inf] Was Ghidra DAT_00167da4 (DOS 0x167da4). */
#define g_camera_mode_params (DAT_00167da4)

/** Float scale applied to a ship's radius (+0x2c) for camera distance. [inf] Was Ghidra DAT_00167ee4 (DOS 0x167ee4). */
#define g_camera_radius_scale (DAT_00167ee4)

/** Game-clock deadline before the next camera cut. [inf] Was Ghidra DAT_00211308 (DOS 0x211308). */
#define g_camera_cut_deadline (DAT_00211308)

/** Counter incremented per camera update. [inf] Was Ghidra DAT_0021130c (DOS 0x21130c). */
#define g_camera_cut_counter_a (DAT_0021130c)

/** Second counter incremented per camera update. [inf] Was Ghidra DAT_00211310 (DOS 0x211310). */
#define g_camera_cut_counter_b (DAT_00211310)

/** Divisor of a ship's radius (field 0x2c) when testing whether it is in range of the camera focus. [dec] Was Ghidra DAT_000fc6c4 (DOS 0xfc6c4). */
#define g_camera_radius_divisor (DAT_000fc6c4)

/** Game-clock deadline until which the camera keeps its current ship. [inf] Was Ghidra DAT_00211318 (DOS 0x211318). */
#define g_camera_hold_deadline (DAT_00211318)

/** Ship the camera is currently holding. [inf] Was Ghidra DAT_00211314 (DOS 0x211314). */
#define g_camera_held_ship (DAT_00211314)

/** Accumulated camera time (adds param_1 each call). [inf] Was Ghidra DAT_0021133c (DOS 0x21133c). */
#define g_camera_time_accum (DAT_0021133c)

/** Double upper bound of the camera distance test in camera_8fc4d. [inf] Was Ghidra DAT_000fc6cc (DOS 0xfc6cc). */
#define g_camera_dist_max (DAT_000fc6cc)

/** Double lower bound of the camera distance test. [inf] Was Ghidra DAT_000fc6d4 (DOS 0xfc6d4). */
#define g_camera_dist_min (DAT_000fc6d4)

/** Float scale of the radius for the camera offset in camera_8fe04. [inf] Was Ghidra DAT_000fc6dc (DOS 0xfc6dc). */
#define g_camera_offset_scale_a (DAT_000fc6dc)

/** Double scale of the radius for the camera offset in camera_9031e. [inf] Was Ghidra DAT_000fc6e0 (DOS 0xfc6e0). */
#define g_camera_offset_scale_b (DAT_000fc6e0)

/** Float minimum distance in camera_90537. [inf] Was Ghidra DAT_000fc6e8 (DOS 0xfc6e8). */
#define g_camera_min_distance (DAT_000fc6e8)

/** Cleared by camera_907ae before recomputing the distance. [inf] Was Ghidra DAT_00211320 (DOS 0x211320). */
#define g_camera_dist_valid (DAT_00211320)

/** Float distance from the camera to the focus ship (runtime_b81ec = vector length). [inf] Was Ghidra DAT_0021131c (DOS 0x21131c). */
#define g_camera_distance (DAT_0021131c)

/** Double lower distance bound in camera_907ae. [inf] Was Ghidra DAT_000fc6ec (DOS 0xfc6ec). */
#define g_camera_dist_lower (DAT_000fc6ec)

/** Float factor applied in camera_907ae. [inf] Was Ghidra DAT_000fc6f4 (DOS 0xfc6f4). */
#define g_camera_scale_a (DAT_000fc6f4)

/** Float factor applied in camera_907ae. [inf] Was Ghidra DAT_000fc6f8 (DOS 0xfc6f8). */
#define g_camera_scale_b (DAT_000fc6f8)

/** Float factor applied in camera_907ae. [inf] Was Ghidra DAT_000fc6fc (DOS 0xfc6fc). */
#define g_camera_scale_c (DAT_000fc6fc)

/** Camera state value cleared by camera_90a80. [inf] Was Ghidra DAT_00211328 (DOS 0x211328). */
#define g_camera_state_a (DAT_00211328)

/** Scaled radius of the first focus ship. [inf] Was Ghidra DAT_0021132c (DOS 0x21132c). */
#define g_camera_scaled_radius_a (DAT_0021132c)

/** Camera state value cleared by camera_90a80. [inf] Was Ghidra DAT_00211324 (DOS 0x211324). */
#define g_camera_state_b (DAT_00211324)

/** Camera state value cleared by camera_90b67. [inf] Was Ghidra DAT_00211338 (DOS 0x211338). */
#define g_camera_state_c (DAT_00211338)

/** Scaled radius of the second focus ship. [inf] Was Ghidra DAT_00211330 (DOS 0x211330). */
#define g_camera_scaled_radius_b (DAT_00211330)

/** Camera state value cleared by camera_90b67. [inf] Was Ghidra DAT_00211334 (DOS 0x211334). */
#define g_camera_state_d (DAT_00211334)

/** Float blend factor in camera_91175. [inf] Was Ghidra DAT_000fc700 (DOS 0xfc700). */
#define g_camera_blend_a (DAT_000fc700)

/** Float blend factor in camera_91175. [inf] Was Ghidra DAT_000fc704 (DOS 0xfc704). */
#define g_camera_blend_b (DAT_000fc704)

/** Float blend factor in camera_91175. [inf] Was Ghidra DAT_000fc708 (DOS 0xfc708). */
#define g_camera_blend_c (DAT_000fc708)
int runtime_b79a8(...);
int runtime_b7bf0(...);
int runtime_b94d0(...);
int runtime_b94d8(...);
int runtime_b96b0(...);
int runtime_b96f8(...);
int runtime_bb638(...);
void camera_8f36d(void);
void camera_8f5ed(void);
void camera_8f86e(void);
bool camera_906a2(void);
void camera_91c78(void);

int runtime_b77d0(...);
int runtime_b8190(...);
float runtime_b81ec(float *position, float *target);
int runtime_b8228(...);
int runtime_b82c0(...);
int runtime_b84b8(...);
int runtime_b8510(...);
int runtime_b968c(...);
undefined4 camera_8f210(float *param_1,float *param_2,float param_3);
void camera_out_memory(void);
void camera_8f692(void);
void camera_8f7cc(void);
uint camera_8f924(void);
uint camera_ship_in_range(void);
void camera_8faf8(void);
void camera_8fc4d(void);
uint camera_8fe04(void);
uint camera_8fe75(void);
uint camera_8fef1(void);
uint camera_8ff60(void);
uint camera_8ffdb(void);
uint camera_90059(void);
uint camera_900d1(void);
uint camera_9031e(void);
undefined1 camera_90537(void);
undefined4 camera_907ae(void);
undefined4 camera_90a80(void);
undefined4 camera_90b67(void);
uint camera_90c4b(void);
uint camera_90e5f(void);
undefined1 camera_90eaa(void);
uint camera_910df(void);
uint camera_9112a(void);
void camera_91175(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x8ef28, 716 bytes. */
void camera_8ef28(int param_1)

{
  bool local_14;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX;
  Menu *self;
  SCRIPT *pSVar3;
  undefined4 extraout_EAX_00;
  undefined4 extraout_EAX;
  int iVar2;
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 0x564);
  local_14 = *(int *)(param_1 + 0x15) >> 0x18 != 2 || g_ai_active != 0;
  if (*(int *)(param_1 + 0x24) != 0) {
    local_14 = true;
  }
  if ((*(unsigned *)(param_1 + 0x2a) & 0x10) != 0) {
    local_14 = true;
  }
  iVar2 = damage_6f99f(iVar1);
  if (iVar2 < 0x4b) {
    local_14 = true;
  }
  iVar2 = ship_units15_16_percent(iVar1);
  if (iVar2 < 0x32) {
    local_14 = true;
  }
  if ((*(int *)(*(int *)(iVar1 + 0x20) + 0x10a4) < 0x2ee) || (*(int *)(*(int *)(iVar1 + 0x20) + 0x1140) < 0x2ee)) {
    local_14 = true;
  }
  if (local_14) {
    scanner_92bc8(*(undefined4 *)(param_1 + 0x1c),"Warp engage failed.");
    audio_7515c(0x81,0x123,0);
    audio_7515c(0x82,0x246,1);
  }
  else {
    sqrt((double)((*(int *)(g_ast_stat + 0x14) + -0x26) * (*(int *)(g_ast_stat + 0x14) + -0x26) + (*(int *)(g_ast_stat + 0x18) + -0x3f) * (*(int *)(g_ast_stat + 0x18) + -0x3f) + (*(int *)(g_ast_stat + 0x1c) + -0x19) * (*(int *)(g_ast_stat + 0x1c) + -0x19))) ;
    if ((float)(double)sqrt((double)((*(int *)(g_ast_stat + 0x14) + -3) * (*(int *)(g_ast_stat + 0x14) + -3) + (*(int *)(g_ast_stat + 0x18) + -0x5a) * (*(int *)(g_ast_stat + 0x18) + -0x5a) + (*(int *)(g_ast_stat + 0x1c) + -0x6e) * (*(int *)(g_ast_stat + 0x1c) + -0x6e) )) > (float)(double)CONCAT44(extraout_EDX_00,extraout_EAX_00)) {
      astro_4f7ec(1);
    }
    else {
      astro_4f7ec(0);
    }
    if (*(int *)&g_Combat_211380->field_0x38 != 0) {
      g_vmstate->teamLead = *(Object **)&g_Combat_211380->field_0x38;
    }
    cpputils_14964(0);
    pSVar3 = (SCRIPT *)fvfaudio_16894();
    self = (Menu *)resmgr_2160c("STANDARD.PAL",pSVar3);
    memcpy(&g_palette_upper_half,self,0x180);
    resmgr_free(self);
    cpputils_148f8();
    g_computer_rect_valid = 1;
    g_camera_default_angle = 0x2da;
    if ((g_space_flags & 4) != 0) {
      space_panels_show();
    }
    if ((g_space_flags & 1) != 0) {
      mech_panels_show();
    }
    g_space_mode = 0x104;
    g_reactor_warning_active = 1;
    g_ai_active = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8f210, 62 bytes. */
undefined4 camera_8f210(float *param_1,float *param_2,float param_3)

{
  
  return (int)(runtime_b81ec(param_1,param_2) < param_3 != 0);
}

void camera_out_memory(void)

{
  
  if (DAT_00211340 != 0) {
    camera_8f36d();
  }
  DAT_00211340 = (undefined4)(_ncalloc(0x4b0,"Cameras","..\\space\\camera.cpp",0x134));
  if (DAT_00211340 == 0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\camera.cpp",0x135);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  g_Camera_211344 = (Camera *)(_ncalloc(0x2c,"Camera","..\\space\\camera.cpp",0x137));
  if (g_Camera_211344 == (Camera *)0x0) {
    mono_print("%s\n","Out of memory");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\camera.cpp",0x138);
    sttng_fatal_error(0,"Out of memory",config_error_exit_code());
  }
  *(undefined4 *)&g_Camera_211344->field_0x28 = 0;
  memset(g_Camera_211344,0,0x2c);
  camera_8f5ed();
  return;
}

void camera_8f36d(void)

{
  if (DAT_00211340 != 0) {
    sprite_free(DAT_00211340,"..\\space\\camera.cpp",0x14e);
    DAT_00211340 = 0;
    if (g_Camera_211344 != (Camera *)0x0) {
      sprite_free(g_Camera_211344,"..\\space\\camera.cpp",0x154);
      g_Camera_211344 = (Camera *)0x0;
    }
  }
  return;
}

extern undefined * PTR_FUN_00167e98;
#define DAT_00211340 (*(int **)&DAT_00211340)
void camera_8f3d6(int param_1,int param_2)

{
  undefined4 *puVar1;
  
  if ((((-1 < param_2) && (param_2 < 0x13)) && (param_1 != 0)) && (*(int *)(param_1 + 0x24) == 0)) {
    camera_8f5ed();
    puVar1 = (undefined4 *)(DAT_00211340);
    DAT_00211340[4] = g_game_clock + 0x16bc;
    puVar1[1] = param_1;
    puVar1[2] = param_2;
    puVar1[3] = 0xffffff;
    puVar1[5] = 0;
    *puVar1 = (undefined4)((&PTR_FUN_00167e98)[param_2]);
  }
  return;
}
#undef DAT_00211340

extern undefined * PTR_FUN_00167e98;
void camera_try_increasing_camera(int param_1,int param_2,int param_3)

{
  undefined4 *local_28;
  undefined4 *local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_24 = (undefined4 *)0x0;
  if (((((*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') && (param_1 != 0)) && (*(int *)(param_1 + 0x24) == 0)) && ((-1 < param_2 && (param_2 < 0x13))))) {
    local_14 = *(int *)(param_1 + 0x1c);
    if ((*(int *)(&g_camera_cooldowns + local_14 * 4) <= g_game_clock || (param_3 <= *(int *)(&g_camera_priorities + local_14 * 4)))) {
      for (local_20 = 0; local_20 < 0x32; local_20 = local_20 + 1) {
        local_28 = (undefined4 *)(DAT_00211340 + local_20 * 0x18);
        if ((int)local_28[4] < g_game_clock) {
          local_24 = local_28;
          break;
        }
      }
      if (local_24 == (undefined4 *)0x0) {
        mono_print("Try increasing camera stack size.\n");
      }
      else {
        local_24[4] = g_game_clock + 0x6d2;
        local_24[1] = param_1;
        local_24[2] = *(undefined4 *)(&g_camera_mode_params + param_2 * 4);
        local_24[3] = param_3;
        local_24[5] = 0;
        if (((int)local_24[2] < 0) || (0x12 < (int)local_24[2])) {
          *local_24 = (undefined4)(PTR_FUN_00167e98);
        }
        else {
          *local_24 = (undefined4)((&PTR_FUN_00167e98)[local_24[2]]);
        }
        *(undefined4 *)(&g_camera_cooldowns + local_14 * 4) = local_24[4];
        *(int *)(&g_camera_priorities + local_14 * 4) = param_3;
      }
      }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8f5ed, 44 bytes. */
void camera_8f5ed(void)

{
  if (DAT_00211340 != 0) {
    memset(DAT_00211340,0,4);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8f619, 121 bytes. */
void camera_8f619(int param_1)

{
  undefined4 *puVar1;
  int local_14;
  
  if (DAT_00211340 != 0) {
    for (local_14 = 0; local_14 < 0x32; local_14++) {
      puVar1 = (undefined4 *)(DAT_00211340 + local_14 * 0x18);
      if (puVar1[1] == param_1) {
        puVar1[4] = 0;
        puVar1[1] = 0;
        *puVar1 = 0;
        puVar1[3] = 0;
      }
    }
    camera_8f692();
  }
  return;
}

extern undefined * PTR_FUN_00167e98;
#define DAT_00211340 (*(int **)&DAT_00211340)
/** @brief (not yet identified)
 *  @note DOS VA 0x8f692, 314 bytes. */
void camera_8f692(void)

{
  int local_24;
  undefined4 *local_20;
  undefined4 *local_1c;
  int local_18;
  int local_14;
  
  local_1c = (undefined4 *)0x0;
  local_18 = -1;
  for (local_14 = 0; local_20 = (undefined4 *)DAT_00211340, local_14 < 0x32; local_14++) {
    local_20 = (undefined4 *)(DAT_00211340 + local_14 * 6);
    if (local_20[4] - g_game_clock <= 0) {
      local_24 = -(local_20[4] - g_game_clock);
    }
    else {
      local_24 = local_20[4] - g_game_clock;
    }
    if (0x4434 < local_24) {
      local_20[4] = g_game_clock;
    }
    if ((g_game_clock < (int)local_20[4]) && (local_18 < (int)local_20[3])) {
      local_18 = local_20[3];
      local_1c = local_20;
    }
  }
  if ((local_1c == (undefined4 *)0x0) || (local_18 == -1)) {
    local_1c = (undefined4 *)(DAT_00211340);
    DAT_00211340[4] = g_game_clock + 0x369;
    local_20[1] = *(undefined4 *)&g_Combat_211380->field_0xc;
    local_20[2] = 0;
    local_20[3] = 1;
    local_20[5] = 0;
    *local_20 = (undefined4)(PTR_FUN_00167e98);
  }
  *(undefined4 **)&g_Camera_211344->field_0x28 = local_1c;
  if (local_1c != (undefined4 *)0x0) {
    *(undefined4 *)g_Camera_211344 = local_1c[2];
  }
  return;
}
#undef DAT_00211340

/** @brief (not yet identified)
 *  @note DOS VA 0x8f7cc, 162 bytes. */
void camera_8f7cc(void)

{
  int *piVar1;
  
  piVar1 = *(int **)&g_Camera_211344->field_0x28;
  if (piVar1 == (int *)0x0) {
    if (*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') {
      camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc,0);
    }
    else {
      camera_8fc4d();
    }
    camera_8f692();
  }
  else if (*piVar1 != 0) {
    (*(code *)*piVar1)();
    if (*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') {
      if (camera_ship_in_range() != 0) {
        piVar1[4] = 0;
        piVar1[3] = 0;
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc,0);
      }
      camera_8f692();
    }
  }
  else {
    camera_8f692();
  }
  return;
}

void camera_8f86e(void)

{
  undefined4 local_24;
  float local_20;
  undefined4 local_1c;
  float local_18;
  int local_14;
  
  if (*(int *)&g_Combat_211380->field_0x4 != 0) {
    local_14 = *(int *)&g_Combat_211380->field_0x4;
  }
  else {
    local_14 = *(int *)&g_Combat_211380->field_0xc;
  }
  runtime_bb638(*(undefined4 *)(local_14 + 0xc4),&local_24);
  local_18 = (*(float *)&g_camera_radius_scale) * *(float *)(local_14 + 0x2c);
  *(undefined4 *)&g_Camera_211344->field_0x1c = local_24;
  *(float *)&g_Camera_211344->field_0x20 = local_20 - local_18;
  *(undefined4 *)&g_Camera_211344->field_0x24 = local_1c;
  camera_8faf8();
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  runtime_b96f8(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8f924, 288 bytes. */
uint camera_8f924(void)

{
  uint uVar1;
  uint local_1c;
  int local_18;
  uint local_14;
  
  local_14 = 0;
  if ((int)g_game_clock < (int)g_camera_cut_deadline) {
    if ((int)(g_camera_cut_deadline - g_game_clock) > 0) {
      local_1c = g_camera_cut_deadline - g_game_clock;
    }
    else {
      local_1c = -(g_camera_cut_deadline - g_game_clock);
    }
    if (0x110d < (int)local_1c) {
      g_camera_cut_deadline = g_game_clock;
      local_1c = g_game_clock;
    }
  }
  else {
    g_camera_cut_deadline = g_game_clock + 0x48;
    do {
      g_camera_cut_counter_a = g_camera_cut_counter_a + 1;
      if (*(uint *)g_Combat_211380 <= g_camera_cut_counter_a) {
        g_camera_cut_counter_b = g_camera_cut_counter_b + 1;
        if (0x13 < g_camera_cut_counter_b) {
          g_camera_cut_counter_b = 0;
        }
        g_camera_cut_counter_a = 0;
      }
      local_18 = *(int *)(&g_Combat_211380->field_0x10 + g_camera_cut_counter_a * 4);
      if ((local_18 != 0) && (*(int *)(local_18 + 0x24) != 0)) {
        local_18 = 0;
      }
      uVar1 = local_14 + 1;
      local_1c = local_14;
    } while ((local_18 == 0) && (local_1c = uVar1, local_14 = uVar1, uVar1 <= *(uint *)g_Combat_211380));
    if (local_18 != 0) {
      camera_8f3d6(local_18,g_camera_cut_counter_b);
    }
  }
  return local_1c;
}

/** @brief Return the first combat ship whose position lies within its own range
 *  (radius = field 0x2c / g_camera_radius_divisor) of the camera focus, or 0 when none is.
 *  @note DOS VA 0x8fa44 [asm]. */
uint camera_ship_in_range(void)
{
  uint i;
  uint count;
  int ship_pos;
  float *focus;
  float radius;

  focus = (float *)&g_Camera_211344->field_0x1c;
  count = *(uint *)g_Combat_211380;
  for (i = 0; i < count; i++) {
    ship_pos = *(int *)(&g_Combat_211380->field_0x10 + i * 4) + 300;
    radius = *(float *)(*(int *)(&g_Combat_211380->field_0x10 + i * 4) + 0x2c) / *(double *)&g_camera_radius_divisor;
    if (runtime_b81ec((float *)ship_pos, focus) < radius)
      return *(uint *)(&g_Combat_211380->field_0x10 + i * 4);
  }
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8faf8, 154 bytes. */
void camera_8faf8(void)

{
  float local_20;
  float local_1c;
  float local_18;
  uint local_14;
  
  local_14 = camera_ship_in_range();
  if (local_14 != 0) {
    local_20 = *(float *)&g_Camera_211344->field_0x1c;
    local_1c = *(float *)&g_Camera_211344->field_0x20;
    local_18 = *(float *)&g_Camera_211344->field_0x24;
    runtime_b8190(&local_20,*(float *)(local_14 + 0x2c),*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8);
    *(float *)&g_Camera_211344->field_0x1c += local_20;
    *(float *)&g_Camera_211344->field_0x20 += local_1c;
    *(float *)&g_Camera_211344->field_0x24 += local_18;
    runtime_b96b0(&local_20);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8fb92, 152 bytes. */
void camera_8fb92(int param_1)

{
  int local_14;
  
  if (g_camera_hold_deadline - g_game_clock < 1) {
    local_14 = -(g_camera_hold_deadline - g_game_clock);
  }
  else {
    local_14 = g_camera_hold_deadline - g_game_clock;
  }
  if (0x110d < local_14) {
    g_camera_hold_deadline = g_game_clock;
  }
  if ((g_camera_held_ship != param_1) || (g_camera_hold_deadline <= g_game_clock)) {
    g_camera_time_accum = g_camera_time_accum + param_1;
    g_camera_time_accum = g_camera_time_accum & 0x3fff;
    g_camera_hold_deadline = g_game_clock + 0x12;
    g_camera_held_ship = param_1;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x8fc2a, 35 bytes. */
void camera_8fc2a(uint param_1)

{
  g_camera_time_accum = param_1 & 0x3fff;
  return;
}

void camera_8fc4d(void)

{
  float local_24;
  float local_20;
  float local_1c;
  undefined *local_18;
  int local_14;
  
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  if (*(int *)&g_Camera_211344->field_0x28 != 0) {
    local_14 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
    local_24 = *(float *)(local_14 + 300) - *(float *)&g_Camera_211344->field_0x1c;
    local_20 = *(float *)&g_Camera_211344->field_0x24 - *(float *)(local_14 + 0x134);
    local_1c = *(float *)(local_14 + 0x130) - *(float *)&g_Camera_211344->field_0x20;
  }
  else {
    local_24 = -*(float *)&g_Camera_211344->field_0x1c;
    local_20 = *(float *)&g_Camera_211344->field_0x24;
    local_1c = -*(float *)&g_Camera_211344->field_0x20;
  }
  if ((((local_24 < (float)(*(double *)&g_camera_dist_max)) && ((float)(*(double *)&g_camera_dist_min) < local_24)) && (local_20 < (float)(*(double *)&g_camera_dist_max))) && ((((float)(*(double *)&g_camera_dist_min) < local_20 && (local_1c < (float)(*(double *)&g_camera_dist_max))) && ((float)(*(double *)&g_camera_dist_min) < local_1c)))) {
    local_20 = 1.0;
  }
  local_18 = (undefined *)(runtime_b94d0());
  runtime_b77d0(&local_24,local_18);
  runtime_b79a8(local_18,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  runtime_b96f8(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  return;
}

uint camera_8fe04(void)

{
  int iVar1;
  
  iVar1 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(iVar1 + 0x150) &= 0x3fff;
  *(uint *)(iVar1 + 0x154) &= 0x3fff;
  *(uint *)(iVar1 + 0x158) &= 0x3fff;
  return camera_90c97(iVar1,0,-(*(float *)(iVar1 + 0x2c) * (*(float *)&g_camera_offset_scale_a))) & 0xffffff00;
}

extern undefined * PTR_FUN_00167ed8;
#define DAT_00211340 (*(int **)&DAT_00211340)
/** @brief (not yet identified)
 *  @note DOS VA 0x8fe75, 124 bytes. */
uint camera_8fe75(void)

{
  undefined4 *local_1c;
  undefined4 local_18;
  int local_14;
  
  local_18 = *(undefined4 *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  camera_9031e();
  camera_8f5ed();
  local_1c = (undefined4 *)(DAT_00211340);
  DAT_00211340[4] = g_game_clock + 0x16bc;
  local_1c[1] = local_18;
  local_1c[2] = 0x10;
  local_1c[3] = 0xffffff;
  local_1c[5] = 0;
  *local_1c = (undefined4)(PTR_FUN_00167ed8);
  return (uint)local_1c & 0xffffff00;
}
#undef DAT_00211340

uint camera_8fef1(void)

{
  uint uVar2;
  int iVar1;
  
  iVar1 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(iVar1 + 0x150) &= 0x3fff;
  *(uint *)(iVar1 + 0x154) &= 0x3fff;
  *(uint *)(iVar1 + 0x158) &= 0x3fff;
  uVar2 = camera_90c97(iVar1,0,(*(float *)&g_camera_radius_scale) * *(float *)(iVar1 + 0x2c));
  return uVar2 & 0xffffff00;
}

uint camera_8ff60(void)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(iVar1 + 0x150) &= 0x3fff;
  *(uint *)(iVar1 + 0x154) &= 0x3fff;
  *(uint *)(iVar1 + 0x158) &= 0x3fff;
  uVar2 = camera_9014c(iVar1,0x1000,(*(float *)&g_camera_radius_scale) * *(float *)(iVar1 + 0x2c),'\0');
  return uVar2 & 0xffffff00;
}

uint camera_8ffdb(void)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(iVar1 + 0x150) &= 0x3fff;
  *(uint *)(iVar1 + 0x154) &= 0x3fff;
  *(uint *)(iVar1 + 0x158) &= 0x3fff;
  uVar2 = camera_9014c(iVar1,0x3000,(*(float *)&g_camera_radius_scale) * *(float *)(iVar1 + 0x2c),'\x01');
  return uVar2 & 0xffffff00;
}

uint camera_90059(void)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(iVar1 + 0x150) &= 0x3fff;
  *(uint *)(iVar1 + 0x154) &= 0x3fff;
  *(uint *)(iVar1 + 0x158) &= 0x3fff;
  uVar2 = camera_9014c(iVar1,0,(*(float *)&g_camera_radius_scale) * *(float *)(iVar1 + 0x2c),'\0');
  return uVar2 & 0xffffff00;
}

uint camera_900d1(void)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(iVar1 + 0x150) &= 0x3fff;
  *(uint *)(iVar1 + 0x154) &= 0x3fff;
  *(uint *)(iVar1 + 0x158) &= 0x3fff;
  uVar2 = camera_9014c(iVar1,0x2000,(*(float *)&g_camera_radius_scale) * *(float *)(iVar1 + 0x2c),'\0');
  return uVar2 & 0xffffff00;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x9014c, 466 bytes. */
void camera_9014c(int param_1,uint param_2,float param_3,char param_4)

{
  undefined1 local_a4 [12];
  undefined1 local_98 [12];
  float local_8c;
  float local_88;
  float local_84;
  undefined4 local_80;
  float local_7c;
  undefined4 local_78;
  undefined1 local_74 [48];
  undefined1 local_44 [48];
  undefined *local_14;
  
  local_14 = (undefined *)(runtime_b94d0());
  runtime_b82c0(0,0,param_2 & 0x3fff,local_44);
  runtime_b82c0(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_74);
  runtime_b8510(local_14,local_44,local_74);
  local_80 = 0;
  local_7c = -param_3;
  local_78 = 0;
  runtime_b84b8(&local_8c,&local_80,local_14);
  *(float *)&g_Camera_211344->field_0x1c = *(float *)(param_1 + 300) + local_8c;
  *(float *)&g_Camera_211344->field_0x20 = *(float *)(param_1 + 0x130) + local_84;
  *(float *)&g_Camera_211344->field_0x24 = *(float *)(param_1 + 0x134) - local_88;
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  local_80 = 0;
  local_7c = 1.0;
  local_78 = 0;
  runtime_b84b8(local_98,&local_80,local_14);
  local_80 = 0x3f800000;
  local_7c = 0.0;
  local_78 = 0;
  if (!!(param_4)) {
    local_80 = 0xbf800000;
  }
  runtime_b84b8(local_a4,&local_80,local_14);
  runtime_b7bf0(local_98,local_a4,local_14);
  runtime_b79a8(local_14,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  return;
}

uint camera_9031e(void)

{
  undefined1 local_c4 [48];
  undefined1 local_94 [48];
  undefined4 local_64;
  undefined4 local_60;
  float local_5c;
  undefined1 local_58 [12];
  undefined1 local_4c [12];
  float local_40;
  float local_3c;
  float local_38;
  uint local_34;
  int local_30;
  uint local_2c;
  uint local_28;
  float local_24;
  float local_20;
  float local_1c;
  undefined *local_18;
  int local_14;
  
  local_30 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  local_20 = *(float *)(local_30 + 0x498);
  local_1c = *(float *)(local_30 + 0x49c);
  local_24 = *(float *)(local_30 + 0x4a0);
  local_34 = *(uint *)(local_30 + 0x4a4) & 0x3fff;
  local_2c = *(uint *)(local_30 + 0x4a8) & 0x3fff;
  local_28 = *(uint *)(local_30 + 0x4ac) & 0x3fff;
  runtime_b82c0(0,0xfffffe90,0,local_94);
  runtime_b82c0(local_34,local_2c,local_28,local_c4);
  local_18 = (undefined *)(runtime_b94d0());
  runtime_b8510(local_18,local_94,local_c4);
  local_64 = 0;
  local_60 = 0;
  local_5c = -(*(float *)(local_30 + 0x2c) * (float)(*(double *)&g_camera_offset_scale_b));
  runtime_b84b8(&local_40,&local_64,local_18);
  *(float *)&g_Camera_211344->field_0x1c = local_20 + local_40;
  *(float *)&g_Camera_211344->field_0x20 = local_1c + local_38;
  *(float *)&g_Camera_211344->field_0x24 = local_24 - local_3c;
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  local_64 = 0;
  local_60 = 0;
  local_5c = 1.0;
  runtime_b84b8(local_58,&local_64,local_18);
  local_64 = 0;
  local_60 = 0x3f800000;
  local_5c = 0.0;
  runtime_b84b8(local_4c,&local_64,local_18);
  runtime_b7bf0(local_58,local_4c,local_18);
  runtime_b79a8(local_18,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  return runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc) & 0xffffff00;
}

undefined1 camera_90537(void)

{
  float local_44;
  float local_40;
  float local_3c;
  float local_38;
  float local_34;
  float local_30;
  float local_2c;
  float local_28;
  float local_24;
  undefined *local_20;
  float local_1c;
  int local_18;
  undefined1 local_14;
  
  local_18 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  if (*(signed char *)(local_18 + 0x1c4) == (signed char)'\0') {
    local_14 = 1;
  }
  else {
    runtime_b96b0(local_18 + 0x1b8);
    runtime_b968c(&local_38);
    runtime_bb638(*(undefined4 *)(local_18 + 0xc4),&local_2c);
    local_44 = local_2c - local_38;
    local_40 = local_30 - local_24;
    local_3c = local_28 - local_34;
    if (((local_44 == 0.0) && (local_40 == 0.0)) && (local_3c == 0.0)) {
      local_40 = 1.0;
    }
    local_20 = (undefined *)(runtime_b94d0());
    runtime_b77d0(&local_44,local_20);
    runtime_b79a8(local_20,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
    runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
    *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
    *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
    *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
    local_1c = runtime_b8228(&local_44);
    if (local_1c < (*(float *)&g_camera_min_distance)) {
      runtime_b96b0(&local_2c);
    }
    local_14 = 0;
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x906a2, 268 bytes. */
bool camera_906a2(void)

{
  undefined4 local_38;
  undefined4 local_34;
  undefined4 local_30;
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  undefined *local_20;
  int *local_1c;
  
  local_1c = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  camera_91175();
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  *local_1c = 1;
  local_2c = 0;
  local_28 = 0x3f800000;
  local_24 = 0;
  local_38 = 0;
  local_34 = 0;
  local_30 = 0xbf800000;
  local_20 = (undefined *)(runtime_b94d0());
  runtime_b7bf0(&local_2c,&local_38,local_20);
  runtime_b79a8(local_20,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  return *local_1c == 0;
}

undefined4 camera_907ae(void)

{
  int iVar1;
  uint uVar2;
  float local_34;
  float local_30;
  float local_2c;
  int local_28;
  undefined *local_24;
  float local_20;
  int *local_1c;
  float local_18;
  bool local_14;
  
  local_28 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  local_1c = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  if (*local_1c == 0) {
    *local_1c = 1;
    g_camera_dist_valid = 0;
    camera_91175();
    g_camera_distance = runtime_b81ec((float *)&g_Camera_211344->field_0x1c,(float *)(local_28 + 300));
  }
  local_20 = runtime_b81ec((float *)&g_Camera_211344->field_0x1c,(float *)(local_28 + 300));
  if (((*(float *)&g_camera_distance) < local_20) || (local_20 < (float)(*(double *)&g_camera_dist_lower))) {
    *local_1c = 0;
    camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc,0x10);
    iVar1 = *local_1c;
    uVar2 = (uint)((uint)local_1c >> 8);
  }
  else {
    g_camera_distance = local_20;
    runtime_b96b0(&g_Camera_211344->field_0x1c);
    local_34 = *(float *)(local_28 + 300) - *(float *)&g_Camera_211344->field_0x1c;
    local_30 = *(float *)&g_Camera_211344->field_0x24 - *(float *)(local_28 + 0x134);
    local_2c = *(float *)(local_28 + 0x130) - *(float *)&g_Camera_211344->field_0x20;
    if (((local_34 == 0.0) && (local_30 == 0.0)) && (local_2c == 0.0)) {
      local_30 = 1.0;
    }
    local_24 = (undefined *)(runtime_b94d0());
    runtime_b77d0(&local_34,local_24);
    runtime_b79a8(local_24,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
    runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
    *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
    *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
    *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
    g_camera_dist_valid += 1;
    if (g_camera_dist_valid < 300) {
      local_18 = runtime_b8228(&local_34);
      if (g_camera_dist_valid > 0xc8) {
        local_18 = local_18 * (*(float *)&g_camera_scale_a);
      }
      else {
        if (g_camera_dist_valid > 0x64) {
          local_18 = local_18 * (*(float *)&g_camera_scale_b);
        }
        else {
          local_18 = local_18 * (*(float *)&g_camera_scale_c);
        }
      }
      runtime_b8190(&local_34,local_18,*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8);
      *(float *)&g_Camera_211344->field_0x1c += local_34;
      *(float *)&g_Camera_211344->field_0x20 += local_30;
      *(float *)&g_Camera_211344->field_0x24 += local_2c;
    }
    else {
      *local_1c = 0;
    }
    iVar1 = *local_1c;
    uVar2 = (uint)((uint)local_1c >> 8);
  }
  local_14 = iVar1 == 0;
  return CONCAT31(uVar2,local_14);
}

undefined4 camera_90a80(void)

{
  int local_20;
  int local_1c;
  int *local_18;
  int local_14;
  
  local_1c = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(local_1c + 0x150) &= 0x3fff;
  *(uint *)(local_1c + 0x154) &= 0x3fff;
  *(uint *)(local_1c + 0x158) &= 0x3fff;
  local_18 = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  if (*local_18 == 0) {
    g_camera_state_a = 0;
    *local_18 = 1;
    g_camera_scaled_radius_a = (*(float *)&g_camera_radius_scale) * *(float *)(local_1c + 0x2c);
    g_camera_state_b = 0;
  }
  else {
    g_camera_state_b = g_camera_state_b + 0x100;
    g_camera_state_a = g_camera_state_a + 1;
    if (0x3e < g_camera_state_a) {
      *local_18 = 0;
    }
  }
  camera_9014c(local_1c,g_camera_state_b,(*(float *)&g_camera_scaled_radius_a),'\0');
  return (int)(*local_18 == 0);
}

undefined4 camera_90b67(void)

{
  int local_20;
  int local_1c;
  int *local_18;
  int local_14;
  
  local_1c = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(local_1c + 0x150) &= 0x3fff;
  *(uint *)(local_1c + 0x154) &= 0x3fff;
  *(uint *)(local_1c + 0x158) &= 0x3fff;
  local_18 = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  if (*local_18 == 0) {
    g_camera_state_c = 0;
    *local_18 = 1;
    g_camera_scaled_radius_b = (*(float *)&g_camera_radius_scale) * *(float *)(local_1c + 0x2c);
    g_camera_state_d = 0;
  }
  else {
    g_camera_state_d = g_camera_state_d + 0x100;
    g_camera_state_c = g_camera_state_c + 1;
    if (0x3e < g_camera_state_c) {
      *local_18 = 0;
    }
  }
  camera_90c97(local_1c,g_camera_state_d,(*(float *)&g_camera_scaled_radius_b));
  return (int)(*local_18 == 0);
}

uint camera_90c4b(void)

{
  uint uVar2;
  int iVar1;
  
  iVar1 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  uVar2 = camera_90c97(iVar1,g_camera_time_accum,(*(float *)&g_camera_radius_scale) * *(float *)(iVar1 + 0x2c));
  return uVar2 & 0xffffff00;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x90c97, 456 bytes. */
void camera_90c97(int param_1,uint param_2,float param_3)

{
  undefined1 local_a4 [12];
  undefined1 local_98 [12];
  float local_8c;
  float local_88;
  float local_84;
  undefined4 local_80;
  undefined4 local_7c;
  float local_78;
  undefined *local_74;
  undefined1 local_70 [48];
  undefined1 local_40 [48];
  
  runtime_b82c0(param_2 & 0x3fff,0xfffffe90,0,local_40);
  runtime_b82c0(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_70);
  local_74 = (undefined *)(runtime_b94d0());
  runtime_b8510(local_74,local_40,local_70);
  local_80 = 0;
  local_7c = 0;
  local_78 = -param_3;
  runtime_b84b8(&local_8c,&local_80,local_74);
  *(float *)&g_Camera_211344->field_0x1c = *(float *)(param_1 + 300) + local_8c;
  *(float *)&g_Camera_211344->field_0x20 = *(float *)(param_1 + 0x130) + local_84;
  *(float *)&g_Camera_211344->field_0x24 = *(float *)(param_1 + 0x134) - local_88;
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  local_80 = 0;
  local_7c = 0;
  local_78 = 1.0;
  runtime_b84b8(local_98,&local_80,local_74);
  local_80 = 0;
  local_7c = 0x3f800000;
  local_78 = 0.0;
  runtime_b84b8(local_a4,&local_80,local_74);
  runtime_b7bf0(local_98,local_a4,local_74);
  runtime_b79a8(local_74,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x90e5f, 75 bytes. */
uint camera_90e5f(void)

{
  
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  return runtime_b96f8(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc) & 0xffffff00;
}

undefined1 camera_90eaa(void)

{
  undefined1 local_8c [48];
  float local_5c;
  float local_58;
  float local_54;
  undefined4 local_50;
  undefined4 local_4c;
  float local_48;
  float local_44;
  float local_40;
  float local_38;
  float local_34;
  float local_30;
  float local_2c;
  float local_28;
  float local_24;
  undefined *local_20;
  float local_1c;
  int local_18;
  undefined1 local_14;
  
  local_18 = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  if ((local_18 == 0) || (*(int *)(local_18 + 0x548) == 0)) {
    local_14 = 1;
  }
  else if (local_18 == *(int *)(local_18 + 0x548)) {
    local_14 = 1;
  }
  else if (*(int *)(*(int *)(local_18 + 0x548) + 0x110) == 0x4000) {
    local_14 = 1;
  }
  else if (*(int *)(local_18 + 0x110) == 0x4000) {
    local_14 = 1;
  }
  else {
    local_1c = (*(float *)&g_camera_radius_scale) * *(float *)(local_18 + 0x2c);
    memcpy(&local_38,(void *)(local_18 + 300),0xc);
    memcpy(&local_5c,(void *)(*(int *)(local_18 + 0x548) + 300),0xc);
    local_44 = local_5c - local_38;
    local_40 = local_30 - local_54;
    if (((local_44 == 0.0) && (local_40 == 0.0)) && ((local_58 - local_34) == 0.0)) {
      local_40 = 1.0;
    }
    local_20 = (undefined *)(runtime_b94d0());
    runtime_b77d0(&local_44,local_20);
    runtime_b79a8(local_20,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
    runtime_b94d8(*(undefined4 *)&g_Camera_211344->field_0x4, *(int *)&g_Camera_211344->field_0x8 + 0x170, *(undefined4 *)&g_Camera_211344->field_0xc);
    *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
    *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
    *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
    runtime_b82c0(*(undefined4 *)&g_Camera_211344->field_0x4, *(int *)&g_Camera_211344->field_0x8 + -0x170, *(undefined4 *)&g_Camera_211344->field_0xc,local_8c);
    local_50 = 0;
    local_4c = 0;
    local_48 = -local_1c;
    runtime_b84b8(&local_2c,&local_50,local_8c);
    *(float *)&g_Camera_211344->field_0x1c = local_38 + local_2c;
    *(float *)&g_Camera_211344->field_0x20 = local_34 + local_24;
    *(float *)&g_Camera_211344->field_0x24 = local_30 - local_28;
    runtime_b96b0(&g_Camera_211344->field_0x1c);
    local_14 = 0;
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x910df, 75 bytes. */
uint camera_910df(void)

{
  
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  return runtime_b96f8(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc) & 0xffffff00;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x9112a, 75 bytes. */
uint camera_9112a(void)

{
  
  runtime_b96b0(&g_Camera_211344->field_0x1c);
  return runtime_b96f8(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc) & 0xffffff00;
}

void camera_91175(void)

{
  float fVar4;
  float local_3c;
  float local_38;
  float local_34;
  float local_30;
  float local_2c;
  float local_28;
  float local_24;
  float local_20;
  float local_1c;
  int local_18;
  uint local_14;
  
  if (*(uint *)g_Combat_211380 > 1) {
    local_18 = *(int *)&g_Combat_211380->field_0x10;
    local_3c = *(float *)(local_18 + 300);
    local_38 = *(float *)(local_18 + 0x130);
    local_34 = *(float *)(local_18 + 0x134);
    local_30 = local_3c;
    local_2c = local_38;
    local_28 = local_34;
    for (local_14 = 1; local_14 < *(uint *)g_Combat_211380; local_14++) {
      local_18 = *(int *)(&g_Combat_211380->field_0x10 + local_14 * 4);
      local_24 = *(float *)(local_18 + 300);
      local_20 = *(float *)(local_18 + 0x130);
      fVar4 = *(float *)(local_18 + 0x134);
      if (local_24 < local_30) {
        local_30 = local_24;
      }
      if (local_20 < local_2c) {
        local_2c = local_20;
      }
      if (fVar4 < local_28) {
        local_28 = fVar4;
      }
      if (local_3c < local_24) {
        local_3c = local_24;
      }
      if (local_38 < local_20) {
        local_38 = local_20;
      }
      if (local_34 < fVar4) {
        local_34 = fVar4;
      }
    }
    local_24 = (local_3c - local_30) * (*(float *)&g_camera_blend_a);
    local_20 = (local_38 - local_2c) * (*(float *)&g_camera_blend_a);
    if (local_24 > local_20) {
      local_1c = local_24;
    }
    else {
      local_1c = local_20;
    }
    local_1c = local_1c * (*(float *)&g_camera_blend_b);
    *(float *)&g_Camera_211344->field_0x1c = local_24 + local_30;
    *(float *)&g_Camera_211344->field_0x20 = local_20 + local_2c;
    *(float *)&g_Camera_211344->field_0x24 = local_1c + local_34;
  }
  else {
    local_18 = *(int *)&g_Combat_211380->field_0xc;
    *(undefined4 *)&g_Camera_211344->field_0x1c = *(undefined4 *)(local_18 + 300);
    *(undefined4 *)&g_Camera_211344->field_0x20 = *(undefined4 *)(local_18 + 0x130);
    *(float *)&g_Camera_211344->field_0x24 =
         *(float *)(*(int *)&g_Combat_211380->field_0xc + 0x2c) * (*(float *)&g_camera_blend_c) +
         *(float *)(local_18 + 0x134);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x91368, 991 bytes. */
void camera_91368(int param_1)

{
  int iVar1;
  
  if (g_scanner_ship_b == 0) {
    g_scanner_ship_b = *(int *)(g_space_env_ptr + 0x98);
  }
  if (g_scanner_ship_a == 0) {
    g_scanner_ship_a = *(int *)(g_space_env_ptr + 0x98) + 0x68;
  }
  iVar1 = *(int *)(g_space_env_ptr + 0xc);
  *(undefined4 *)(g_scanner_ship_a + 0x38) = *(undefined4 *)&g_Combat_211380->field_0xc;
  *(undefined4 *)(g_scanner_ship_a + 0x30) = *(undefined4 *)(iVar1 + 0x17c);
  *(undefined4 *)(g_scanner_ship_a + 0x34) = *(undefined4 *)(iVar1 + 0x180);
  if ((((param_1 != 0) && (!(texture_8ac6f(param_1)))) && (g_scanner_ship_b != 0)) && (*(int *)(param_1 + 0x564) != 0)) {
    *(int *)(g_scanner_ship_b + 0x38) = param_1;
    *(int *)&g_Combat_211380->field_0x4 = param_1;
    *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x548) = param_1;
    switch(*(undefined1 *)(param_1 + 0x18)) {
    case 0:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x15c);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x160);
      audio_75217(7);
      if (!!(g_ship_explosion_active)) {
        sound_cue_queue(0x41,0);
      }
      else {
        sound_cue_queue(0x46,0);
      }
      break;
    case 1:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x154);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x158);
      audio_75217(7);
      sound_cue_queue(0x45,0);
      break;
    case 3:
    case 9:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x16c);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x170);
      audio_75217(7);
      sound_cue_queue(0x44,0);
      break;
    case 5:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x174);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x178);
      audio_75217(7);
      sound_cue_queue(0x42,0);
      break;
    case 4:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x164);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x168);
      audio_75217(7);
      if (!!(g_ship_explosion_active)) {
        sound_cue_queue(0x40,0);
      }
      else {
        sound_cue_queue(0x46,0);
      }
      break;
    case 2:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x17c);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x180);
      audio_75217(7);
      sound_cue_queue(0x46,0);
      break;
    case 6:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 400);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x194);
      audio_75217(7);
      sound_cue_queue(0x46,0);
      break;
    case 7:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x154);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x158);
      audio_75217(7);
      sound_cue_queue(0x43,0);
      break;
    case 8:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(iVar1 + 0x188);
      *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(iVar1 + 0x18c);
      audio_75217(7);
      sound_cue_queue(0x46,0);
      break;
    default:
      *(undefined4 *)(g_scanner_ship_b + 0x30) = 0;
      *(undefined4 *)(g_scanner_ship_b + 0x34) = 0;
      audio_75217(7);
      sound_cue_queue(0x46,0);
    }
    if ((g_space_init_mode == 5) && (g_ui_mode == 7)) {
      awayteam_3143f(g_scanner_ship_b);
    }
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x91770, 266 bytes. */
void camera_91770(int param_1,int param_2,uint param_3)

{
  if (((param_3 >= 2) && (2 >= param_3))) {
    *(int *)(param_1 + 0x24) = param_2 + 0x1074;
    *(int *)(param_1 + 0x14) = param_2 + 0x11ac;
    *(int *)(param_1 + 0x28) = param_2 + 0x888;
    *(int *)(param_1 + 0x1c) = param_2 + 0x924;
    *(int *)(param_1 + 0x20) = param_2 + 0xb94;
    *(int *)(param_1 + 0x18) = param_2 + 0xc30;
    *(int *)(param_1 + 0x10) = param_2 + 0x14b8;
  }
  else {
    *(int *)(param_1 + 0x24) = param_2 + 0x924;
    *(int *)(param_1 + 0x14) = param_2 + 0x9c0;
    *(int *)(param_1 + 0x28) = param_2 + 0x4e0;
    *(int *)(param_1 + 0x1c) = param_2 + 0x57c;
    *(int *)(param_1 + 0x20) = param_2 + 0x618;
    *(int *)(param_1 + 0x18) = param_2 + 0x6b4;
    *(int *)(param_1 + 0x10) = param_2 + 0xb94;
  }
  return;
}

/** Fill the scanner's system gauges for a ship: for each panel group (a -1 ended list of engineering unit
 *  indices) camera_unit_group_gauge writes the group's lowest level fraction and highest damage fraction
 *  into gauges (pairs of floats at +0x10 .. +0x50).  Used for the scanned ship (scanner, param 0).
 *  @note DOS VA 0x91889 [asm]. */
void camera_target_system_gauges(undefined4 param_1,int param_2)

{
  int ids[8];
  
  ids[0] = 0x1d;
  ids[1] = 0x1e;
  ids[2] = 0x1f;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x28);
  ids[0] = 0x1b;
  ids[1] = 0x1c;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x48);
  ids[0] = 0xd;
  ids[1] = 0xf;
  ids[2] = 0x11;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x50);
  ids[0] = 0xe;
  ids[1] = 0x10;
  ids[2] = 0x12;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x38);
  ids[0] = 0x20;
  ids[1] = 0x21;
  ids[2] = 0x22;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x20);
  ids[0] = 0x13;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x40);
  ids[0] = 0x14;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x30);
  ids[0] = 0;
  ids[1] = 1;
  ids[2] = 5;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x18);
  ids[0] = 6;
  ids[1] = 7;
  ids[2] = 3;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x10);
  ids[0] = 6;
  ids[1] = 0;
  ids[3] = 4;
  ids[4] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 8);
  ids[0] = 7;
  ids[1] = 1;
  ids[2] = 2;
  ids[4] = -1;
  camera_unit_group_gauge(param_1,ids,param_2);
  return;
}

/** As camera_target_system_gauges, with the shorter group lists of the other scanner display (param 1).
 *  @note DOS VA 0x91aa7 [asm]. */
void camera_own_system_gauges(undefined4 param_1,int param_2)

{
  int ids[5];
  
  ids[0] = 0x10;
  ids[1] = 0x12;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x28);
  ids[0] = 0xf;
  ids[1] = 0x13;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x48);
  ids[0] = 8;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x50);
  ids[0] = 9;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x38);
  ids[0] = 0x11;
  ids[1] = 0x12;
  ids[2] = 0x13;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x20);
  ids[0] = 10;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x40);
  ids[0] = 0xb;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x30);
  ids[0] = 0;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x18);
  ids[0] = 5;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x10);
  ids[0] = 4;
  ids[1] = 3;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 8);
  ids[0] = 1;
  ids[1] = 2;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x91c78, 127 bytes. */
void camera_91c78(void)

{
  if (g_scanner_ship_b != 0) {
    *(undefined4 *)(g_scanner_ship_b + 0x38) = 0;
    *(undefined4 *)(g_scanner_ship_b + 0x30) = 0;
    *(undefined4 *)(g_scanner_ship_b + 0x34) = 0;
  }
  if (g_scanner_ship_a != 0) {
    *(undefined4 *)(g_scanner_ship_a + 0x38) = 0;
    *(undefined4 *)(g_scanner_ship_a + 0x30) = 0;
    *(undefined4 *)(g_scanner_ship_a + 0x34) = 0;
  }
  g_scanner_ship_b = 0;
  g_scanner_ship_a = 0;
  return;
}

/** For a -1 ended list of engineering unit indices (0x9c-byte records at units): the lowest level/max and the
 *  highest damage/damage-max, clamped to 0..1, written to out[0] and out[1].
 *  @note DOS VA 0x91cf7. */
void camera_unit_group_gauge(int param_1,int param_2,float *param_3)

{
  float local_24;
  float local_20;
  float local_1c;
  float local_18;
  int local_14;
  
  local_1c = 0.0;
  local_18 = 1.0;
  local_14 = 0;
  do {
    if ((float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x30) / (float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x38) > local_18) {
      local_24 = local_18;
    }
    else {
      local_24 = (float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x30) / (float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x38);
    }
    local_18 = local_24;
    if (local_1c > (float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x60) / (float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x70)) {
      local_20 = local_1c;
    }
    else {
      local_20 = (float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x60) / (float)*(int *)(*(int *)(local_14 * 4 + param_2) * 0x9c + param_1 + 0x70);
    }
    local_1c = local_20;
    local_14 = local_14 + 1;
  } while (*(int *)(local_14 * 4 + param_2) != -1);
  if (local_24 <= 0.0) {
    local_24 = 0.0;
  }
  if (local_20 <= 0.0) {
    local_20 = 0.0;
  }
  if (1.0 <= local_24) {
    local_24 = 1.0;
  }
  *param_3 = local_24;
  if (1.0 <= local_20) {
    local_20 = 1.0;
  }
  param_3[1] = local_20;
  return;
}
