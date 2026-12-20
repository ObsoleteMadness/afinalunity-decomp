/** @file weapons.cpp */

#define NOPROTO_weapons_torpedo_creation_failed
#define NOPROTO_weapons_85b0f
#define NOPROTO_weapons_target_cloaked_no
#define NOPROTO_weapons_868ee

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
int runtime_b82c0(...);
int runtime_b84b8(...);
int runtime_ba96c(...);
void weapons_torpedo_creation_failed(void);
void weapons_85b0f(void);

int crt_rand(...);
int runtime_b0b03(...);
int runtime_b8004(...);
int runtime_b80bc(...);
int runtime_b8190(...);
int runtime_b81ec(...);
int runtime_b8228(...);
int runtime_b83b8(...);
int runtime_b8510(...);
int runtime_b968c(...);
int runtime_ba4a4(...);
int runtime_baacc(...);
int runtime_bb504(...);
int runtime_bb658(...);
void weapons_target_cloaked_no(int firing_ship, char target_lock, int spread);
void weapons_868ee(void);

undefined4 * weapons_853ab(undefined4 *param_1)

{
  float local_5c;
  undefined4 *local_60;
  float local_48;
  int local_44;
  undefined4 *local_58;
  int local_54;
  int local_50;
  int local_4c;
  undefined4 *local_18;
  float local_14;
  float local_40;
  int local_3c;
  int local_38;
  int local_34;
  uint local_30;
  uint local_2c;
  float local_28;
  float local_24;
  int local_20;
  float local_1c;
  float10 fVar9;
  float10 fVar10;
  
  local_18 = param_1;
  local_34 = DAT_00168390;
  local_30 = *(uint *)&g_Camera_211344->field_0x14;
  local_2c = -*(int *)&g_Camera_211344->field_0x18 & 0x3fff;
  local_14 = (float)(-*(int *)&g_Camera_211344->field_0x10 & 0x3fff) * (float)(*(double *)&DAT_000fb9d4);
  local_40 = (float)(*(double *)&DAT_000fb9d4);
  local_50 = DAT_0016838c + (DAT_0016839c >> 1);
  local_58 = (undefined4 *)(DAT_001683a0 >> 1);
  local_5c = (float)DAT_0016839c / (*(float *)&DAT_000fb9dc);
  local_60 = local_58;
  if (local_2c != 0) {
    local_60 = (undefined4 *)runtime_b8004(&local_28,&local_24,local_2c);
  }
  for (local_4c = 0; local_4c < 0x5dc; local_4c++) {
    local_1c = (float)local_18[1] + local_14;
    local_48 = (float)local_18[2] + (float)(local_30 & 0x3fff) * local_40;
    if (local_1c >= (*(float *)&DAT_00167748)) {
      local_1c = local_1c + (*(float *)&DAT_000fb9e0);
    }
    else {
      if (local_1c < -(*(float *)&DAT_00167748)) {
        local_1c = local_1c + (*(float *)&DAT_000fb9e4);
      }
    }
    if (local_48 >= (*(float *)&DAT_0016774c)) {
      local_48 = local_48 + (*(float *)&DAT_000fb9e8);
    }
    else {
      if (local_48 < -(*(float *)&DAT_0016774c)) {
        local_48 = local_48 + (*(float *)&DAT_000fb9ec);
      }
    }
    if (local_2c != 0) {
      local_18[1] = local_1c * local_24 - local_48 * local_28;
      local_18[2] = local_48 * local_24 + local_1c * local_28;
    }
    else {
      local_18[1] = local_1c;
      local_18[2] = local_48;
    }
    fVar9 = __CHP(g_x87_lost);
    fVar10 = __CHP(g_x87_lost);
    if (local_5c == 1.0) {
      local_54 = (int)ROUND(fVar9) + local_50;
      local_44 = (int)local_58 + (int)ROUND(fVar10) + local_34;
    }
    else {
      local_54 = (int)ROUND(__CHP(g_x87_lost));
      local_44 = (int)ROUND(__CHP(g_x87_lost));
    }
    local_20 = local_44 + 4;
    if ((((DAT_0016838c <= local_54 + -4) && (local_54 + 4 <= DAT_00168394)) && (DAT_00168390 <= local_44 + -4)) && (local_20 <= DAT_00168398)) {
      weapons_8561c(local_54,local_44,*local_18);
    }
    local_60 = local_18;
    local_18 = local_18 + 3;
  }
  return local_60;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8561c, 620 bytes. */
void weapons_8561c(int param_1,int param_2,undefined4 param_3)

{
  
  switch(param_3) {
  case 2:
    awayteam_3508c(param_1,param_2,0xa1);
    break;
  case 3:
    awayteam_3508c(param_1,param_2,0xa9);
    break;
  case 6:
    awayteam_3508c(param_1,param_2,0x84);
    awayteam_3508c(param_1 + -1,param_2,0x82);
    awayteam_3508c(param_1 + 1,param_2,0x82);
    break;
  case 1:
    awayteam_3508c(param_1,param_2,0x87);
    awayteam_3508c(param_1 + -1,param_2,0x84);
    awayteam_3508c(param_1 + 1,param_2,0x84);
    awayteam_3508c(param_1 + -2,param_2,0x82);
    awayteam_3508c(param_1 + 2,param_2,0x82);
    awayteam_3508c(param_1,param_2 + 1,0x82);
    awayteam_3508c(param_1,param_2 + -1,0x82);
    break;
  case 5:
    awayteam_3508c(param_1,param_2,0x84);
    awayteam_3508c(param_1 + -1,param_2,0x82);
    awayteam_3508c(param_1 + 1,param_2,0x82);
    awayteam_3508c(param_1,param_2 + 1,0x82);
    awayteam_3508c(param_1,param_2 + -1,0x82);
    break;
  case 4:
    awayteam_3508c(param_1,param_2,0x84);
    awayteam_3508c(param_1 + -1,param_2 + -1,0x82);
    awayteam_3508c(param_1 + 1,param_2 + -1,0x82);
    awayteam_3508c(param_1 + -1,param_2 + 1,0x82);
    awayteam_3508c(param_1 + 1,param_2 + 1,0x82);
    break;
  default:
    if ((int)crt_rand() > 0xfff) {
      awayteam_3508c(param_1,param_2,0x84);
    }
    else {
      awayteam_3508c(param_1,param_2,0x87);
    }
    break;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x858a6, 172 bytes. */
void weapons_858a6(int param_1)

{
  undefined1 local_b8 [48];
  undefined1 local_88 [48];
  undefined1 local_58 [48];
  undefined4 local_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 local_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  
  local_1c = DAT_00167750;
  uStack_18 = DAT_00167754;
  uStack_14 = DAT_00167758;
  local_28 = DAT_0016775c;
  uStack_24 = DAT_00167760;
  uStack_20 = DAT_00167764;
  runtime_b82c0(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc,local_58);
  runtime_b83b8(*(undefined4 *)(param_1 + 4),*(undefined4 *)(param_1 + 8), *(undefined4 *)(param_1 + 0xc),local_88);
  runtime_b8510(local_b8,local_58,local_88);
  weapons_85952(&g_Camera_211344->field_0x10,&g_Camera_211344->field_0x14, &g_Camera_211344->field_0x18,local_b8);
  return;
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief (not yet identified)
 *  @note DOS VA 0x85952, 287 bytes. */
void weapons_85952(uint *param_1,uint *param_2,uint *param_3,undefined4 param_4)

{
  float fVar2;
  uint uVar1;
  int local_44;
  float local_40;
  float local_3c;
  float local_38;
  undefined1 local_34 [12];
  float local_28;
  undefined4 local_24;
  float local_20;
  float local_1c;
  float local_18;
  undefined4 uStack_14;
  
  *(BLK_8 *)&local_1c = *(BLK_8 *)&DAT_00167768;
  uStack_14 = DAT_00167770;
  *(BLK_8 *)&local_28 = *(BLK_8 *)&DAT_00167774;
  local_20 = (float)DAT_0016777c;
  runtime_b84b8(local_34,&local_1c,param_4);
  runtime_b84b8(&local_40,&local_28,param_4);
  local_28 = local_40;
  local_20 = local_38;
  local_24 = 0;
  uVar1 = runtime_b80bc(local_40,local_38);
  *param_1 = uVar1;
  fVar2 = runtime_b8228(&local_28);
  uVar1 = runtime_b80bc(-local_3c,fVar2);
  *param_2 = uVar1;
  runtime_b83b8(*param_1,*param_2,0,param_4);
  runtime_b84b8(&local_1c,local_34,param_4);
  uVar1 = runtime_b80bc(local_18,local_1c);
  *param_3 = uVar1;
  *param_1 = *param_1 & 0x3fff;
  *param_2 = *param_2 & 0x3fff;
  *param_3 = *param_3 & 0x3fff;
  return;
}

void weapons_torpedo_creation_failed(void)

{
  
  DAT_00210e98 = (undefined4)(util_alloc_zeroed_b(0x2260,"..\\space\\weapons.cpp",0x166));
  if (DAT_00210e98 == 0) {
    mono_print("%s\n","Torpedo creation failed.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x169);
    sttng_fatal_error(0,"Torpedo creation failed.\n",config_error_exit_code());
  }
  memset(DAT_00210e98,0,0x2260);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x85b0f, 41 bytes. */
void weapons_85b0f(void)

{
  util_free(DAT_00210e98);
  DAT_00210e98 = (undefined4)((Menu *)0x0);
  return;
}

void weapons_torpedo_billboard_load(int param_1,undefined4 param_2)

{
  T3DANIM *pTVar5;
  void *pvVar1;
  undefined4 *local_18;
  undefined4 *local_14;
  
  pvVar1 = _ncalloc(0x7c,0xfba8b);
  *(void **)(param_1 + 0x558) = pvVar1;
  local_14 = (undefined4 *)(runtime_ba4a4("PHOTON.3DV"));
  if (local_14 == (undefined4 *)0x0) {
    mono_print("%s\n","Can not load object file!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x194);
    sttng_fatal_error(0,"Can not load object file!",config_error_exit_code());
  }
  local_18 = (undefined4 *)(_ncalloc(0x68,0xfbb23));
  *local_18 = 0x3e800;
  local_18[1] = 0x300;
  local_18[2] = (undefined4)(local_14);
  local_18[0xd] = 0;
  local_18[0xe] = 0;
  local_18[0xf] = (undefined4)(local_14);
  *(undefined4 **)(*(int *)(param_1 + 0x558) + 0x18) = local_18;
  runtime_baacc(*(undefined4 *)(*(int *)(*(int *)(param_1 + 0x558) + 0x18) + 8),"PHOTON.MTL");
  pTVar5 = anim_error_reading_anim(param_2);
  *(T3DANIM **)(param_1 + 0x55c) = pTVar5;
  anim_animation_already_decompressed(*(undefined4 *)(param_1 + 0x55c),"TORPEDO");
  if (*(int *)(param_1 + 0x55c) == 0) {
    mono_print("%s\n","Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x1a7);
    sttng_fatal_error(0,"Torpedo billboard load failed!",config_error_exit_code());
  }
  *(int **)(param_1 + 0x560) = texture_could_create_animtexture(*(int **)(param_1 + 0x55c),0xfbbb9);
  if (*(int *)(param_1 + 0x560) == 0) {
    mono_print("%s\n","Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x1ac);
    sttng_fatal_error(0,"Torpedo billboard load failed!",config_error_exit_code());
  }
  texture_8927c(*(undefined4 *)(param_1 + 0x558),*(undefined4 *)(param_1 + 0x560),"PHOTON.LBM");
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x85d5c, 190 bytes. */
void weapons_85d5c(int param_1,int param_2)

{
  weapons_872ea(param_1);
  anim_tried_delete_nonexistent(*(undefined4 *)(param_1 + 0x55c));
  texture_tried_free_null(*(undefined4 *)(param_1 + 0x560));
  if (param_2 == 0) {
    runtime_ba96c(*(undefined4 *)(*(int *)(*(int *)(param_1 + 0x558) + 0x18) + 8));
  }
  sprite_free(*(undefined4 *)(*(int *)(param_1 + 0x558) + 0x18),"..\\space\\weapons.cpp",0x1be);
  sprite_free(*(undefined4 *)(param_1 + 0x558),"..\\space\\weapons.cpp",0x1bf);
  *(undefined4 *)(param_1 + 0x558) = 0;
  *(undefined4 *)(param_1 + 0x55c) = 0;
  *(undefined4 *)(param_1 + 0x560) = 0;
  return;
}

/** Active flight record shared by the torpedo pool. */
struct TorpedoFlight {
  char lock_on;
  char active;
  char reserved_02[6];
  int launch_offset;
  unsigned int frame_index;
  unsigned int frame_count;
  int flight_range;
  unsigned int launch_tick;
  unsigned int impact_tick;
  unsigned int expiry_tick;
  float position[3];
  char reserved_30[12];
  unsigned int yaw;
  unsigned int pitch;
  unsigned int roll;
  int *animation;
  int firing_ship;
  int target_ship;
  int weapon_model;
};

/** Reused slot for float return bits and integer-to-x87 conversions. */
union WeaponNumber {
  int bits;
  float value;
};

/** Salvo selection, flight allocation and launch audio state. */
struct TorpedoLaunchFrame {
  float audio_distance;
  float listener[3];
  float audio_level;
  int mark_target;
  int clear_attack_pending;
  int start_attack;
  uint random_frame;
  float fore_positive_offset;
  float fore_positive_adjusted;
  float fore_positive_speed;
  float fore_negative_offset;
  float fore_negative_adjusted;
  float fore_negative_speed;
  float aft_negative_offset;
  float aft_negative_adjusted;
  float aft_negative_speed;
  float aft_positive_offset;
  float aft_positive_adjusted;
  float aft_positive_speed;
  TorpedoFlight *torpedo;
  uint flight_slot;
  uint shot_index;
  WeaponNumber conversion;
  int ai_salvo;
  int loaded_salvo;
  uint *player_launcher;
  int weapon_state;
  int weapons_disabled;
  char player_firing;
  char padding[3];
  int launcher;
  int yaw_step;
  int yaw_offset;
  int shot_count;
};

/** Queue a torpedo salvo, apply launch spread and update both ships' combat state.
 *  @note DOS VA 0x85e1a, 2772 bytes. */
void weapons_target_cloaked_no(int firing_ship, char target_lock, int spread)
{
  TorpedoLaunchFrame frame;

  frame.shot_count = 0;
  frame.yaw_offset = 0;
  frame.yaw_step = 0;
  frame.launcher = 0;
  frame.player_firing = '\0';
  if (firing_ship != 0 && *(int *)(firing_ship + 0x548) != 0 &&
      *(int *)(firing_ship + 0x564) != 0) {
    if ((*(byte *)(firing_ship + 0x29) & 4) == 0) {
      frame.weapons_disabled = 1;
    }
    else {
      frame.weapons_disabled = 0;
    }
    if (frame.weapons_disabled == 0) {
      if ((*(int *)(firing_ship + 0x15) >> 0x18 == 9) && (*(int *)(firing_ship + 0x7e4) != 6)) {
        *(byte *)(firing_ship + 0x2b) |= 0x10;
      }
      else if ((*(int *)(*(int *)(firing_ship + 0x548) + 0x24) == 0) && (*(int *)(firing_ship + 0x110) != 0x4000)) {
        frame.weapon_state = *(int *)(firing_ship + 0x564);
        if (g_ai_active == 0) {
          anim_785e7();
        }
        if ((*(int *)(firing_ship + 0x15) >> 0x18) == 2) {
          frame.player_firing = '\x01';
          if ((*(int *)(*(int *)(firing_ship + 0x548) + 0x15) >> 0x18) == 6) {
            if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) == 0) {
              *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) = g_game_clock + (util_random_below(0x369) + 0x5af);
            }
            weapons_engaging_auto_defenses(*(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548));
          }
        }
        frame.launcher = weapons_87290(firing_ship,*(undefined4 *)(firing_ship + 0x548));
        if (*(int *)(firing_ship + 0x15) >> 0x18 == 2) {
          /* The player salvo draws from the selected launcher and its supply. */
          frame.player_launcher = (uint *)(*(int *)(DAT_001896a4 + 0x88) + frame.launcher * 0x30);
          if ((int)*frame.player_launcher < (int)frame.player_launcher[1]) {
            frame.loaded_salvo = *frame.player_launcher;
          }
          else {
            frame.loaded_salvo = frame.player_launcher[1];
          }
          frame.shot_count = frame.loaded_salvo;
          *frame.player_launcher -= frame.shot_count;
          *(int *)(frame.player_launcher[0xb] + 0x30) -= frame.shot_count;
        }
        else {
          frame.shot_count = util_random_below(g_difficulty * 2) + 2;
          if (frame.shot_count < *(int *)(frame.weapon_state + 0xa0)) {
            frame.ai_salvo = frame.shot_count;
          }
          else {
            frame.ai_salvo = *(int *)(frame.weapon_state + 0xa0);
          }
          frame.shot_count = frame.ai_salvo;
          if (frame.launcher == 7) {
            if (*(int *)(*(int *)(frame.weapon_state + 0x20) + 0x6e4) == 0) {
              return;
            }
          }
          else {
            if (*(int *)(*(int *)(frame.weapon_state + 0x20) + 0x648) == 0) {
              return;
            }
          }
          if (frame.shot_count != 0) {
            *(int *)(frame.weapon_state + 0xa0) -= frame.shot_count;
            sound_cue_play(0x1a,0);
          }
        }
        if (frame.shot_count <= 0) {
          if ((((*(int *)(firing_ship + 0x15) >> 0x18 == 2) && (*(int *)(*(int *)(DAT_001896a4 + 0x88) + 0x120) == 0)) && (*(int *)(*(int *)(DAT_001896a4 + 0x88) + 0x150) == 0)) && (*(signed char *)(DAT_001896a4 + 0x75) == (signed char)'\0')) {
            sound_cue_play(0x20,0);
          }
        }
        else {
          frame.conversion.bits = runtime_b81ec((float *)(firing_ship + 0x12c),(float *)(*(int *)(firing_ship + 0x548) + 300)) ;
          if (frame.conversion.value < *(float *)&DAT_000fbc73) {
            if ((*(int *)(firing_ship + 0x15) >> 0x18 == 2) &&
                (*(byte *)(DAT_001896a4 + 0x75) == 0)) {
              sound_cue_play(0x27, 0);
            }
          }
          else {
            if (1 < (int)frame.shot_count) {
              if ((*(int *)(firing_ship + 0x15) >> 0x18 == 2) && (0 < (int)DAT_00210e94)) {
                frame.yaw_offset = -((int)DAT_00210e94 >> 1);
                frame.yaw_step = (int)DAT_00210e94 / (int)(frame.shot_count - 1);
              }
              else if (0 < spread) {
                frame.yaw_offset = -(spread >> 1);
                frame.yaw_step = spread / (int)(frame.shot_count - 1);
              }
            }
            if (texture_8ac6f(*(undefined4 *)(firing_ship + 0x548))) {
              mono_print("Target cloaked - no weapons lock.\n");
              target_lock = '\0';
            }
            for (frame.shot_index = 0; frame.shot_index < (uint)frame.shot_count; frame.shot_index++) {
              if ((int)DAT_00210e90 > 0x62) {
                break;
              }
              DAT_00210e90 += 1;
              for (frame.flight_slot = 0; frame.flight_slot < 100; frame.flight_slot++) {
                if (((TorpedoFlight *)DAT_00210e98)[frame.flight_slot].active == 0) {
                  break;
                }
              }
              frame.torpedo = (TorpedoFlight *)(DAT_00210e98 + frame.flight_slot * sizeof(TorpedoFlight));
              frame.torpedo->lock_on = (signed char)target_lock;
              frame.torpedo->active = '\x01';
              frame.torpedo->firing_ship = firing_ship;
              /* The launch offset follows the fore or aft launcher and signed ship speed. */
              if (frame.launcher == 7) {
                if (*(float *)(firing_ship + 0x194) > 0.0f) {
                  mono_print("Aft-\n");
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.aft_positive_speed = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.aft_positive_speed = -*(float *)(firing_ship + 0x194);
                  }
                  if (frame.aft_positive_speed + (*(float *)&DAT_000fbca0) > (*(float *)&DAT_000fbca4)) {
                    if (*(float *)(firing_ship + 0x194) > 0.0f) {
                      frame.aft_positive_adjusted = *(float *)(firing_ship + 0x194);
                    }
                    else {
                      frame.aft_positive_adjusted = -*(float *)(firing_ship + 0x194);
                    }
                    frame.aft_positive_offset = frame.aft_positive_adjusted + (*(float *)&DAT_000fbca0);
                  }
                  else {
                    frame.aft_positive_offset = 525.0;
                  }
                  frame.torpedo->launch_offset = (int)frame.aft_positive_offset;
                }
                else {
                  mono_print("Aft+\n");
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.aft_negative_speed = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.aft_negative_speed = -*(float *)(firing_ship + 0x194);
                  }
                  if (frame.aft_negative_speed + (*(float *)&DAT_000fbcae) > (*(float *)&DAT_000fbcae)) {
                    if (*(float *)(firing_ship + 0x194) > 0.0f) {
                      frame.aft_negative_adjusted = *(float *)(firing_ship + 0x194);
                    }
                    else {
                      frame.aft_negative_adjusted = -*(float *)(firing_ship + 0x194);
                    }
                    frame.aft_negative_offset = frame.aft_negative_adjusted + (*(float *)&DAT_000fbcae);
                  }
                  else {
                    frame.aft_negative_offset = 525.0;
                  }
                  frame.torpedo->launch_offset = (int)frame.aft_negative_offset;
                }
              }
              else if (0.0f > *(float *)(firing_ship + 0x194)) {
                mono_print("Fore-\n");
                if (*(float *)(firing_ship + 0x194) > 0.0f) {
                  frame.fore_negative_speed = *(float *)(firing_ship + 0x194);
                }
                else {
                  frame.fore_negative_speed = -*(float *)(firing_ship + 0x194);
                }
                if (frame.fore_negative_speed + (*(float *)&DAT_000fbcb9) > (*(float *)&DAT_000fbcbd)) {
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.fore_negative_adjusted = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.fore_negative_adjusted = -*(float *)(firing_ship + 0x194);
                  }
                  frame.fore_negative_offset = frame.fore_negative_adjusted + (*(float *)&DAT_000fbcb9);
                }
                else {
                  frame.fore_negative_offset = 525.0;
                }
                frame.torpedo->launch_offset = (int)frame.fore_negative_offset;
              }
              else {
                mono_print("Fore+\n");
                if (*(float *)(firing_ship + 0x194) > 0.0f) {
                  frame.fore_positive_speed = *(float *)(firing_ship + 0x194);
                }
                else {
                  frame.fore_positive_speed = -*(float *)(firing_ship + 0x194);
                }
                if (frame.fore_positive_speed + (*(float *)&DAT_000fbcc8) > (*(float *)&DAT_000fbcc8)) {
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.fore_positive_adjusted = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.fore_positive_adjusted = -*(float *)(firing_ship + 0x194);
                  }
                  frame.fore_positive_offset = frame.fore_positive_adjusted + (*(float *)&DAT_000fbcc8);
                }
                else {
                  frame.fore_positive_offset = 525.0;
                }
                frame.torpedo->launch_offset = (int)frame.fore_positive_offset;
              }
              frame.conversion.bits = runtime_b81ec((float *)(firing_ship + 0x12c), (float *)(*(int *)(firing_ship + 0x548) + 300));
              frame.torpedo->flight_range = (int)(frame.conversion.value * 0.5);
              weapons_86edf(firing_ship,frame.torpedo->position,0);
              frame.conversion.bits = util_random_below(3);
              frame.torpedo->position[0] =
                   (float)frame.conversion.bits + *(float *)(firing_ship + 0x12c) + frame.torpedo->position[0];
              frame.conversion.bits = util_random_below(3);
              frame.torpedo->position[1] =
                   (float)frame.conversion.bits + *(float *)(firing_ship + 0x130) + frame.torpedo->position[1];
              frame.conversion.bits = util_random_below(3);
              frame.torpedo->position[2] =
                   (float)frame.conversion.bits + *(float *)(firing_ship + 0x134) + frame.torpedo->position[2];
              frame.torpedo->yaw = *(int *)(firing_ship + 0x150) + frame.yaw_offset;
              if (frame.launcher == 7) {
                frame.torpedo->pitch = *(int *)(firing_ship + 0x154) + 0x2000;
              }
              else {
                frame.torpedo->pitch = *(undefined4 *)(firing_ship + 0x154);
              }
              frame.torpedo->roll = *(undefined4 *)(firing_ship + 0x158);
              frame.yaw_offset += frame.yaw_step;
              frame.torpedo->yaw &= 0x3fff;
              frame.torpedo->pitch &= 0x3fff;
              frame.torpedo->roll &= 0x3fff;
              frame.torpedo->animation = *(int **)(firing_ship + 0x560);
              frame.torpedo->frame_count = *(undefined4 *)(*frame.torpedo->animation + 0xc);
              if ((int)util_random_below(frame.torpedo->frame_count - 1) > 0) {
                frame.random_frame = util_random_below(frame.torpedo->frame_count - 1);
              }
              else {
                frame.random_frame = 0;
              }
              frame.torpedo->frame_index = frame.random_frame;
              if (frame.player_firing) {
                frame.torpedo->lock_on = DAT_00210d60;
              }
              else {
                frame.torpedo->lock_on = '\x01';
              }
              frame.torpedo->target_ship = *(undefined4 *)(firing_ship + 0x548);
              frame.torpedo->weapon_model = *(undefined4 *)(firing_ship + 0x558);
              frame.torpedo->expiry_tick = g_game_clock + 0x2d81;
              if (frame.torpedo->lock_on != '\0') {
                frame.torpedo->impact_tick = g_game_clock + 0x246;
              }
              else {
                frame.torpedo->impact_tick = g_game_clock + 0x640;
              }
              frame.torpedo->launch_tick = frame.shot_index * (util_random_below(0x1e) + 0x28) + g_game_clock;
            }
            if ((*(byte *)(firing_ship + 0x28) & 4) == 0) {
              frame.start_attack = 1;
            }
            else {
              frame.start_attack = 0;
            }
            if (frame.start_attack != 0) {
              if (frame.player_firing) {
                ai_770b2(firing_ship,2);
                ai_770b2(*(undefined4 *)(firing_ship + 0x548),2);
              }
              else {
                ai_770b2(firing_ship,3);
                ai_770b2(*(undefined4 *)(firing_ship + 0x548),3);
              }
              *(byte *)(firing_ship + 0x28) |= 4;
            }
            *(undefined4 *)(*(int *)(firing_ship + 0x564) + 0xc0) = 1;
            *(undefined4 *)(*(int *)(*(int *)(firing_ship + 0x548) + 0x564) + 0xc0) = 2;
            if ((*(byte *)(firing_ship + 0x2b) & 8) != 0) {
              frame.clear_attack_pending = 1;
            }
            else {
              frame.clear_attack_pending = 0;
            }
            if (frame.clear_attack_pending != 0) {
              *(byte *)(firing_ship + 0x2b) &= 0xf7;
            }
            if ((*(byte *)(*(int *)(firing_ship + 0x548) + 0x28) & 1) == 0) {
              frame.mark_target = 1;
            }
            else {
              frame.mark_target = 0;
            }
            if (frame.mark_target != 0) {
              *(byte *)(*(int *)(firing_ship + 0x548) + 0x28) |= 2;
              *(byte *)(*(int *)(firing_ship + 0x548) + 0x28) |= 1;
            }
            else {
              *(byte *)(*(int *)(firing_ship + 0x548) + 0x28) &= 0xfd;
            }
            camera_try_increasing_camera(firing_ship,0,*(uint *)(firing_ship + 0xc8) | 0x4000);
            if (*(int *)(firing_ship + 0x15) >> 0x18 == 2) {
              audio_7515c(0x22,0x91,0);
            }
            if (*(int *)(firing_ship + 0x124) != 0) {
              frame.audio_level = (float)(int)DAT_00102ac4;
              runtime_b968c(frame.listener);
              frame.conversion.bits = runtime_b81ec((float *)(firing_ship + 0x12c), frame.listener);
              frame.audio_distance = frame.conversion.value;
              if (frame.audio_distance > *(double *)&DAT_000fbcd4) {
                frame.audio_level = 0.0;
              }
              else {
                frame.audio_level = ((*(double *)&DAT_000fbcdc - frame.audio_distance) / *(double *)&DAT_000fbcdc) * (int)DAT_00102ac4;
              }
              frame.conversion.bits = (int)frame.audio_level;
              units_control_audio(*(undefined4 *)(firing_ship + 0x124),1,8,0,frame.conversion.bits);
            }
          }
        }
      }
    }
  }
  return;
}

void weapons_868ee(void)

{
  uint local_58;
  int local_4c;
  int local_48;
  float local_40;
  float local_3c;
  float local_38;
  char *local_34;
  int local_30;
  uint local_2c;
  uint local_28;
  uint local_24;
  uint local_20;
  uint local_1c;
  float local_18;
  undefined1 local_14;
  
  local_28 = 0;
  local_2c = 0;
  do {
    if (*(signed char *)(local_28 * 0x58 + DAT_00210e98 + 1) != (signed char)'\0') {
      local_2c++;
      local_34 = (char *)(DAT_00210e98 + local_28 * 0x58);
      if (*(int *)(local_34 + 0x18) <= g_game_clock) {
        local_40 = *(float *)(local_34 + 0x24);
        local_3c = *(float *)(local_34 + 0x28);
        local_38 = *(float *)(local_34 + 0x2c);
        local_18 = (float)*(int *)(local_34 + 8) * (*(float *)&DAT_00210e00);
        runtime_b8190(&local_40,local_18,*(undefined4 *)(local_34 + 0x3c), *(undefined4 *)(local_34 + 0x40));
        *(float *)(local_34 + 0x24) = *(float *)(local_34 + 0x24) + local_40;
        *(float *)(local_34 + 0x28) = *(float *)(local_34 + 0x28) + local_3c;
        *(float *)(local_34 + 0x2c) = *(float *)(local_34 + 0x2c) + local_38;
        runtime_bb658(*(undefined4 *)(local_34 + 0x54),local_34 + 0x24);
        local_30 = (int)ROUND((int)(runtime_b81ec((float *)(local_34 + 0x24),(float *)(*(int *)(local_34 + 0x50) + 300))));
        if (local_30 < *(int *)(local_34 + 8)) {
          local_40 = local_40 - *(float *)(*(int *)(local_34 + 0x50) + 0x138);
          local_3c = local_3c - *(float *)(*(int *)(local_34 + 0x50) + 0x13c);
          local_38 = local_38 - *(float *)(*(int *)(local_34 + 0x50) + 0x140);
          if (((float)local_30) - (*(float *)(*(int *)(local_34 + 0x50) + 0x2c)) < runtime_b8228(&local_40)) {
            if (*(signed char *)(*(int *)(local_34 + 0x50) + 0x708) == (signed char)'\0') {
              fx_could_create_animated(*(undefined4 *)(local_34 + 0x50));
            }
            if (*(int *)(*(int *)(local_34 + 0x4c) + 0x15) >> 0x18 == 2) {
              sound_cue_play(0x21,0);
            }
            local_58 = texture_8aac1(*(undefined4 *)(local_34 + 0x4c),*(int *)(local_34 + 0x50) + 300 );
            if (*(int *)(*(int *)(local_34 + 0x50) + 0x1c) != 2) {
              if (local_58 == 6) {
                local_58 = 5;
              }
              else if (local_58 == 7) {
                local_58 = 1;
              }
            }
            if (*(signed char *)(*(int *)(local_34 + 0x50) + 0x710) == (signed char)'\0') {
              shields_could_create_shield(*(undefined4 *)(local_34 + 0x50),local_34 + 0x24,local_58);
            }
            damage_unit_damaged_by(*(undefined4 *)(*(int *)(local_34 + 0x50) + 0x564),local_58,1);
            local_34[1] = '\0';
            DAT_00210e90 = DAT_00210e90 - 1;
            goto LAB_00086e41;
          }
        }
        if ((*(int *)(local_34 + 0x20) < g_game_clock) || (*(int *)(*(int *)(local_34 + 0x50) + 0x24) != 0)) {
          local_34[1] = '\0';
          DAT_00210e90 = DAT_00210e90 - 1;
          if (*(int *)(*(int *)(local_34 + 0x4c) + 0x1c) == 2) {
            sound_cue_play(0x1f,0);
          }
        }
        else {
          *(int *)(local_34 + 0xc) = *(int *)(local_34 + 0xc) + 1;
          *(undefined4 *)(*(int *)(local_34 + 0x48) + 0x14) = (*(undefined4 *)(local_34 + 0xc));
          if (*(int *)(local_34 + 0x10) <= *(int *)(local_34 + 0xc)) {
            local_34[0xc] = '\0';
            local_34[0xd] = '\0';
            local_34[0xe] = '\0';
            local_34[0xf] = '\0';
          }
          texture_cannot_play_null(*(undefined4 *)(local_34 + 0x48));
          if (g_ui_mode == 7) {
            runtime_bb504(*(undefined4 *)(local_34 + 0x54));
          }
          if ((*local_34 != '\0') && ((*(unsigned *)(*(int *)(local_34 + 0x50) + 0x28) & 0x80) == 0)) {
            if (*(int *)(local_34 + 8) < 900) {
              *(int *)(local_34 + 8) = *(int *)(local_34 + 8) + 0xf;
            }
            if ((local_30 < *(int *)(local_34 + 0x14)) || (*(int *)(local_34 + 0x1c) < g_game_clock) ) {
              local_14 = 1;
              if ((0x1000 < *(int *)(local_34 + 0x40)) && (*(int *)(local_34 + 0x40) < 0x3000)) {
                *(int *)(local_34 + 0x3c) = *(int *)(local_34 + 0x3c) + 0x2000;
                *(int *)(local_34 + 0x44) = *(int *)(local_34 + 0x44) + 0x2000;
                if (*(int *)(local_34 + 0x40) < 0x2000) {
                  *(int *)(local_34 + 0x40) = 0x2000 - *(int *)(local_34 + 0x40);
                }
                else {
                  *(int *)(local_34 + 0x40) = 0x4000 - (*(int *)(local_34 + 0x40) + -0x2000);
                }
                *(uint *)(local_34 + 0x3c) &= 0x3fff;
                *(uint *)(local_34 + 0x40) &= 0x3fff;
                *(uint *)(local_34 + 0x44) &= 0x3fff;
              }
              texture_8c4b1((uint *)(&local_4c),*(float *)((*(int *)(local_34 + 0x50)) + 300),*(float *)((*(int *)(local_34 + 0x50)) + 0x130),*(float *)((*(int *)(local_34 + 0x50)) + 0x134),*(float *)(local_34 + 0x24),*(float *)(local_34 + 0x28),*(float *)(local_34 + 0x2c));
              local_24 = local_4c - *(int *)(local_34 + 0x3c) & 0x3fff;
              local_20 = local_48 - *(int *)(local_34 + 0x40) & 0x3fff;
              if (*(int *)(local_34 + 8) < 0x6d6) {
                *(int *)(local_34 + 8) = *(int *)(local_34 + 8) + 0x1e;
              }
              if (*(int *)(*(int *)(local_34 + 0x4c) + 0x15) >> 0x18 == 2) {
                sound_cue_play(0x25,0);
              }
              if ((local_24 != 0) || (local_20 != 0)) {
                if (!(texture_8ac6f(*(undefined4 *)(local_34 + 0x50)))) {
                  if (local_30 < 800) {
                    *(uint *)(local_34 + 0x3c) = *(int *)(local_34 + 0x3c) + local_24;
                    *(uint *)(local_34 + 0x40) = *(int *)(local_34 + 0x40) + local_20;
                  }
                  else {
                    *(int *)(local_34 + 0x3c) = *(int *)(local_34 + 0x3c) + weapons_86e55(local_24);
                    *(int *)(local_34 + 0x40) = *(int *)(local_34 + 0x40) + weapons_86e55(local_20);
                  }
                }
                if ((((*(float *)(*(int *)(local_34 + 0x50) + 0x2c) * (*(float *)&DAT_000fbce4) < (float)local_30) && (!!(DAT_00210d60))) && (((0x564 < (int)local_24 && ((int)local_24 < 0x3b4c)) || ((0x564 < (int)local_20 && ((int)local_20 < 0x3b4c)))))) && (!!(DAT_00210d60))) {
                  local_1c = weapons_87185(local_34);
                  if (local_1c != 0) {
                    *(uint *)(local_34 + 0x50) = local_1c;
                  }
                  else {
                    *local_34 = '\0';
                  }
                }
              }
            }
          }
          if (DAT_00210e90 <= local_2c) {
            local_28 = 100;
          }
        }
      }
    }
LAB_00086e41:
    local_28++;
    if (99 < local_28) {
      return;
    }
  } while( true );
}

/** @brief (not yet identified)
 *  @note DOS VA 0x86e55, 138 bytes. */
int weapons_86e55(int param_1)

{
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 > 0x2000) {
    local_18 = -1;
    param_1 = 0x4000 - param_1;
  }
  else {
    local_18 = 0;
  }
  if (param_1 < 0x170) {
    if (local_18 != 0) {
      local_1c = -param_1;
    }
    else {
      local_1c = param_1;
    }
  }
  else {
    if (param_1 > 0x1000) {
      local_14 = 0x422;
    }
    else {
      local_14 = 0x2b2;
    }
    if (local_18 == 0) {
      local_1c = local_14;
    }
    else {
      local_1c = -local_14;
    }
  }
  return local_1c;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x86edf, 90 bytes. */
void weapons_86edf(int param_1,undefined4 param_2,int param_3)

{
  undefined1 local_40 [48];
  
  runtime_b82c0(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_40);
  runtime_b84b8(param_2,param_3 * 0xc + param_1 + 0x56c,local_40);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x86f39, 115 bytes. */
void weapons_86f39(undefined4 *param_1,int param_2)

{
  int *extraout_EAX;
  int local_14;
  int iVar1;
  int local_18;
  float10 fVar2;
  
  iVar1 = *(int *)(DAT_001896a8 + 0x20);
  fVar2 = __CHP(g_x87_lost);
  *extraout_EAX = (int)ROUND(fVar2);
  param_1[1] = *param_1;
  param_1[0xb] = iVar1 + param_2 * 0x9c;
  return;
}

void weapons_86fac(int param_1)

{
  int iVar1;
  int iVar2;
  
  if (param_1 != 1) {
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x88) + 0x120) =
         *(undefined4 *)(*(int *)(*(int *)(DAT_001896a4 + 0x88) + 0x14c) + 0x30);
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x88) + 0x150) =
         *(undefined4 *)(*(int *)(*(int *)(DAT_001896a4 + 0x88) + 0x17c) + 0x30);
  }
  else {
    iVar1 = *(int *)(DAT_001896a4 + 0x88);
    iVar2 = *(int *)(iVar1 + 0x14c);
    *(undefined4 *)(iVar1 + 0x120) = *(undefined4 *)(iVar2 + 0x30);
    if (*(int *)(iVar2 + 0x30) != DAT_00210e50) {
      awayteam_3228c((undefined4 *)(iVar1 + 0x120));
    }
    DAT_00210e50 = *(int *)(iVar2 + 0x30);
    runtime_b0b03(&DAT_00210e58,"%d",*(undefined4 *)(iVar1 + 0x124));
    cpputils_fill_rect(0x10c,0x164,0x122,0x178,0);
    awayteam_update_span_bounds(0x10c,0x164,0x122,0x178);
    awayteam_328f5(0x10c,0x164,&DAT_00210e58);
    iVar1 = *(int *)(DAT_001896a4 + 0x88);
    iVar2 = *(int *)(iVar1 + 0x17c);
    *(undefined4 *)(iVar1 + 0x150) = *(undefined4 *)(iVar2 + 0x30);
    if (*(int *)(iVar2 + 0x30) != DAT_00210e54) {
      awayteam_3228c((undefined4 *)(iVar1 + 0x150));
    }
    DAT_00210e54 = *(int *)(iVar2 + 0x30);
    runtime_b0b03(&DAT_00210e58,"%d",*(undefined4 *)(iVar1 + 0x154));
    cpputils_fill_rect(0x10c,0x19e,0x122,0x1b2,0);
    awayteam_update_span_bounds(0x10c,0x19e,0x122,0x1b2);
    awayteam_328f5(0x10c,0x19e,&DAT_00210e58);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87185, 267 bytes. */
uint weapons_87185(int param_1)

{
  int local_30;
  int local_2c;
  int local_28;
  uint local_20;
  uint local_1c;
  uint local_18;
  uint local_14;
  
  local_1c = 0;
  do {
    if (*(uint *)g_Combat_211380 <= local_1c) {
      return 0;
    }
    local_20 = *(uint *)(&g_Combat_211380->field_0x10 + local_1c * 4);
    if (*(int *)(local_20 + 0x15) >> 0x18 != 2) {
      texture_8c4b1((uint *)(&local_2c),*(float *)(local_20 + 300),*(float *)(local_20 + 0x130),*(float *)(local_20 + 0x134),*(float *)(param_1 + 0x24),*(float *)(param_1 + 0x28),*(float *)(param_1 + 0x2c));
      local_18 = local_2c - *(int *)(param_1 + 0x3c) & 0x3fff;
      local_14 = local_28 - *(int *)(param_1 + 0x40) & 0x3fff;
      if (((local_18 < 0x564) || (0x3b4c < local_18)) && ((local_14 < 0x564 || (0x3b4c < local_14))) ) {
        if (*(int *)(*(int *)(param_1 + 0x4c) + 0x1c) == 2) {
          sound_cue_play(0x26,0);
        }
        return local_20;
      }
    }
    local_1c = local_1c + 1;
  } while( true );
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87290, 88 bytes. */
undefined4 weapons_87290(undefined4 param_1,int param_2)

{
  undefined4 local_18;
  uint local_14;
  
  local_14 = texture_8aac1(param_1,param_2 + 300);
  if (((local_14 > 1) && (((3 >= local_14) || (local_14 > 5))))) {
    local_18 = 7;
  }
  else {
    local_18 = 6;
  }
  return local_18;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x872ea, 138 bytes. */
void weapons_872ea(int param_1)

{
  int iVar1;
  int local_14;
  
  for (local_14 = 0; local_14 < 100; local_14++) {
    iVar1 = DAT_00210e98 + local_14 * 0x58;
    if (*(int *)(iVar1 + 0x4c) == param_1) {
      *(undefined1 *)(iVar1 + 1) = 0;
    }
  }
  DAT_00210e90 = 0;
  for (local_14 = 0; local_14 < 100; local_14++) {
    if (*(signed char *)(DAT_00210e98 + local_14 * 0x58 + 1) != (signed char)'\0') {
      DAT_00210e90++;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x15a8a8.
 *  @note DOS VA 0x87374, 199 bytes. */
bool weapons_87374(int param_1,int param_2)

{
  int local_18;
  bool local_14;
  uint uVar1;
  
  if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
    local_14 = *(int *)(*(int *)(DAT_001896a4 + 0x94) + param_2 * 0x40 + 0x3c) == 0;
  }
  else if (*(int *)(param_1 + 0x548) == 0) {
    local_14 = false;
  }
  else {
    uVar1 = texture_8aac1(param_1,*(int *)(param_1 + 0x548) + 300);
    if (((uVar1 >= 2) && (((3 >= uVar1) || (uVar1 > 5))))) {
      local_18 = 1;
    }
    else {
      local_18 = 0;
    }
    local_14 = param_2 == local_18;
  }
  return local_14;
}

void weapons_engaging_auto_defenses(int param_1)

{
  byte *pbVar1;
  uint uVar4;
  float local_68 [3];
  float local_5c;
  uint local_58;
  uint local_54;
  uint local_50;
  undefined4 local_4c;
  uint local_48;
  uint local_44;
  float local_40;
  uint local_3c;
  int local_38;
  undefined4 *local_34;
  float local_30;
  uint local_2c;
  undefined4 local_28;
  undefined4 local_24;
  int local_20;
  float local_1c;
  int local_18;
  signed char local_14;
  
  local_38 = 0;
  local_34 = (undefined4 *)0x0;
  local_14 = '\0';
  if (((((param_1 != 0) && (*(int *)(param_1 + 0x548) != 0)) && (*(int *)(*(int *)(param_1 + 0x548) + 0x24) == 0)) && ((!(texture_8ac6f(*(undefined4 *)(param_1 + 0x548))) && (*(int *)(param_1 + 0x110) != 0x4000))))) {
    local_3c = (uint)((*(unsigned *)(param_1 + 0x29) & 2) == 0);
    if ((local_3c == 0 && (*(int *)(param_1 + 0x594) == 0))) {
      local_18 = 0;
      if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
        local_18 = 1;
        if (*(int *)(*(int *)(param_1 + 0x548) + 0x15) >> 0x18 == 6) {
          if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) == 0) {
            *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) = g_game_clock + util_random_below(0x369) + 0x5af;
          }
          weapons_engaging_auto_defenses(*(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548));
        }
      }
      else {
        if (*(int *)(param_1 + 0x15) >> 0x18 == 6) {
          scanner_92bc8(*(undefined4 *)(param_1 + 0x1c),"Engaging auto-defenses.");
        }
        if ((*(signed char *)(DAT_001896a4 + 0x75) != (signed char)'\0') && ((DAT_00210d5c != 4 || (!(DAT_00210d60))))) {
          DAT_00210d60 = '\x01';
          anim_794f3(1);
          anim_79164();
          *(undefined4 *)(*(int *)(*(int *)(DAT_001896a4 + 0x28) + 0xe3c) + 4) = 100;
          local_38 = *(int *)(*(int *)(DAT_001896a4 + 0x28) + 0xe90);
          *(undefined4 *)(local_38 + 4) = 100;
          if (DAT_00210d5c != 4) {
            fx_7a2cc(4);
          }
        }
      }
      local_20 = texture_88bfa(param_1);
      local_28 = *(undefined4 *)(*(int *)(param_1 + 0x548) + 0x150);
      local_24 = *(undefined4 *)(*(int *)(param_1 + 0x548) + 0x154);
      local_1c = *(float *)(*(int *)(param_1 + 0x548) + 0x2c);
      if (g_ai_active == 0) {
        anim_785e7();
      }
      local_40 = runtime_b81ec((float *)(param_1 + 300),(float *)(*(int *)(param_1 + 0x548) + 300));
      local_30 = local_40;
      if ((*(float *)&DAT_000fbd0e) < local_40) {
        if (local_18 != 0) {
          sound_cue_play(0x28,0);
        }
        if (*(int *)(param_1 + 0x15) >> 0x18 != 6) {
          return;
        }
      }
      for (local_2c = 0; local_2c < *(uint *)(param_1 + 0x590); local_2c++) {
        if (local_18 != 0) {
          local_38 = *(int *)(DAT_001896a4 + 0x88) + local_2c * 0x30;
        }
        local_34 = (undefined4 *)(param_1 + 0x59c + local_2c * 0x3c);
        if (local_34[0xe] == 0) {
          local_34[0xd] = g_game_clock;
          if (local_34[1] == 0) {
            if (((weapons_87374(param_1,local_2c)) && (local_34[3] != 0)) && (0x19 < *(int *)(local_34[3] + 0x30))) {
              local_34[0xe] = 1;
            }
          }
          else if (((0 < *(int *)local_34[1]) && (0 < *(int *)(local_34[1] + 4))) && (weapons_87374(param_1,local_2c))) {
            local_34[0xe] = 1;
          }
          if (local_34[0xe] != 0) {
            if (local_18 != 0) {
              local_34[0xb] = *(undefined4 *)(local_38 + 4);
            }
            else {
              local_34[0xc] = (g_game_clock + 0x369) + util_random_below(g_difficulty * 0x246);
            }
            local_34[2] = (undefined4)(texture_could_create_animtexture(*(int **)(param_1 + 0x598),0xfbd12));
            if (local_34[2] != 0) {
              texture_8927c(*local_34,local_34[2],"PHASER1.LBM");
            }
            *(int *)(param_1 + 0x594) = *(int *)(param_1 + 0x594) + 1;
            if ((int)util_random_below(100) >= local_20) {
              local_14 = '\x01';
              *(undefined1 *)(local_34 + 7) = 1;
              local_44 = util_random_below(0xa80);
              local_44 = 0x564 - local_44;
              uVar4 = util_random_below(0x564);
              local_44 = local_44 & 0x3fff;
              local_48 = 0x2b2 - uVar4 & 0x3fff;
              runtime_b8190((float *)(local_34 + 8),local_1c * (float)(*(double *)&DAT_000fbd26),local_44,local_48);
              local_4c = local_34[9];
              local_34[9] = -(float)local_34[10];
              local_34[10] = local_4c;
              local_34[0xc] = g_game_clock + 0x123;
            }
            else {
              *(undefined1 *)(local_34 + 7) = 0;
            }
          }
        }
      }
      if ((!!(local_14)) && (local_18 != 0)) {
        audio_7515c(0x1c,0x91,0);
      }
      if (*(int *)(param_1 + 0x594) != 0) {
        local_50 = (uint)((*(unsigned *)(param_1 + 0x28) & 4) == 0);
        if (local_50 != 0) {
          if (local_18 != 0) {
            ai_770b2(param_1,2);
            ai_770b2(*(undefined4 *)(param_1 + 0x548),2);
          }
          else {
            ai_770b2(param_1,3);
            ai_770b2(*(undefined4 *)(param_1 + 0x548),3);
          }
          *(byte *)(param_1 + 0x28) |= 4;
        }
        *(undefined4 *)(*(int *)(param_1 + 0x564) + 0xc0) = 1;
        *(undefined4 *)(*(int *)(*(int *)(param_1 + 0x548) + 0x564) + 0xc0) = 2;
        local_54 = (uint)((*(unsigned *)(param_1 + 0x2b) & 8) != 0);
        if (local_54 != 0) {
          *(byte *)(param_1 + 0x2b) &= 0xf7;
        }
        local_58 = (uint)((*(unsigned *)(*(int *)(param_1 + 0x548) + 0x28) & 1) == 0);
        if (local_58 != 0) {
          pbVar1 = (byte *)(*(int *)(param_1 + 0x548) + 0x28);
          *pbVar1 = *pbVar1 | 2;
          pbVar1 = (byte *)(*(int *)(param_1 + 0x548) + 0x28);
          *pbVar1 = *pbVar1 | 1;
        }
        else {
          pbVar1 = (byte *)(*(int *)(param_1 + 0x548) + 0x28);
          *pbVar1 = *pbVar1 & 0xfd;
        }
        if (local_18 != 0) {
          sound_cue_play(0x1e,0);
        }
        else {
          sound_cue_play(0x1a,0);
        }
        if (*(int *)(param_1 + 0x120) != 0) {
          local_5c = (float)DAT_00102ac4;
          runtime_b968c(local_68);
          local_40 = runtime_b81ec((float *)(param_1 + 300),local_68);
          if (local_40 > (float)(*(double *)&DAT_000fbd2e)) {
            local_5c = 0.0;
          }
          else {
            local_5c = (float)DAT_00102ac4 * (((float)(*(double *)&DAT_000fbd36) - local_40) / (float)(*(double *)&DAT_000fbd36));
          }
          local_40 = (float)(int)ROUND(__CHP(g_x87_lost));
          units_control_audio(*(undefined4 *)(param_1 + 0x120),1,8,0,local_40);
        }
        camera_try_increasing_camera(param_1,0,*(uint *)(param_1 + 200) | 0x4000);
      }
      }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87b0c, 955 bytes. */
void weapons_87b0c(int param_1)

{
  int local_30;
  uint local_18;
  int *piVar1;
  signed char cVar2;
  int iVar3;
  float10 fVar4;
  
  if (((*(int *)(param_1 + 0x548) == 0) || (cVar2 = texture_8ac6f(*(undefined4 *)(param_1 + 0x548)), !!(cVar2))) || (*(int *)(param_1 + 0x110) == 0x4000)) {
    for (local_18 = 0; local_18 < *(uint *)(param_1 + 0x590); local_18++) {
      iVar3 = param_1 + 0x59c + local_18 * 0x3c;
      if (*(int *)(iVar3 + 0x38) != 0) {
        if (*(int *)(iVar3 + 8) != 0) {
          texture_tried_free_null(*(undefined4 *)(iVar3 + 8));
        }
        *(undefined4 *)(iVar3 + 8) = 0;
        *(int *)(param_1 + 0x594) = *(int *)(param_1 + 0x594) + -1;
      }
    }
  }
  else if ((((*(unsigned *)(param_1 + 0x28) & 0x80) != 0) || ((*(unsigned *)(*(int *)(param_1 + 0x548) + 0x28) & 0x80) != 0))) {
    for (local_18 = 0; local_18 < *(uint *)(param_1 + 0x590); local_18++) {
      iVar3 = param_1 + 0x59c + local_18 * 0x3c;
      if (*(int *)(iVar3 + 0x38) != 0) {
        if (*(int *)(iVar3 + 4) != 0) {
          *(undefined4 *)(*(int *)(iVar3 + 4) + 4) = *(undefined4 *)(iVar3 + 0x2c);
        }
        *(undefined4 *)(iVar3 + 0x34) = 0;
        *(undefined4 *)(iVar3 + 0x30) = 0;
        *(undefined4 *)(iVar3 + 0x38) = 0;
        texture_tried_free_null(*(undefined4 *)(iVar3 + 8));
        *(undefined4 *)(iVar3 + 8) = 0;
        *(int *)(param_1 + 0x594) = *(int *)(param_1 + 0x594) + -1;
      }
    }
  }
  else {
    for (local_18 = 0; local_18 < *(uint *)(param_1 + 0x590); local_18++) {
      iVar3 = param_1 + 0x59c + local_18 * 0x3c;
      if (*(int *)(iVar3 + 0x38) != 0) {
        if (*(int *)(iVar3 + 4) != 0) {
          fVar4 = __CHP(g_x87_lost);
          local_30 = (int)ROUND(fVar4);
          if (local_30 <= 1) {
            local_30 = 1;
          }
          **(int **)(iVar3 + 4) = **(int **)(iVar3 + 4) - local_30;
          piVar1 = (int *)(*(int *)(iVar3 + 4) + 4);
          *piVar1 = *piVar1 - local_30;
          if (*(int *)(*(int *)(iVar3 + 4) + 4) < 0) {
            *(undefined4 *)(*(int *)(iVar3 + 4) + 4) = 0;
          }
          if (**(int **)(iVar3 + 4) < 0) {
            **(undefined4 **)(iVar3 + 4) = 0;
          }
          if (*(int *)(*(int *)(*(int *)(iVar3 + 4) + 0x2c) + 0x30) >= 1) {
            fVar4 = __CHP(g_x87_lost);
            *(int *)(*(int *)(*(int *)(iVar3 + 4) + 0x2c) + 0x30) = (int)ROUND(fVar4);
          }
          else {
            *(undefined4 *)(*(int *)(*(int *)(iVar3 + 4) + 0x2c) + 0x30) = 0;
          }
          if (((**(int **)(iVar3 + 4) == 0) || (*(int *)(*(int *)(iVar3 + 4) + 4) == 0)) || ((*(signed char *)(iVar3 + 0x1c) != (signed char)'\0' && (*(int *)(iVar3 + 0x30) < g_game_clock)))) {
            *(undefined4 *)(*(int *)(iVar3 + 4) + 4) = *(undefined4 *)(iVar3 + 0x2c);
            *(undefined4 *)(iVar3 + 0x34) = 0;
            *(undefined4 *)(iVar3 + 0x30) = 0;
            *(undefined4 *)(iVar3 + 0x38) = 0;
            texture_tried_free_null(*(undefined4 *)(iVar3 + 8));
            *(undefined4 *)(iVar3 + 8) = 0;
            *(int *)(param_1 + 0x594) = *(int *)(param_1 + 0x594) + -1;
          }
        }
        else {
          if (*(int *)(iVar3 + 0x30) < g_game_clock) {
            *(undefined4 *)(iVar3 + 0x38) = 0;
            *(undefined4 *)(iVar3 + 0x34) = 0;
            *(undefined4 *)(iVar3 + 0x30) = 0;
            if (*(int *)(iVar3 + 0xc) != 0) {
              *(undefined4 *)(*(int *)(iVar3 + 0xc) + 0x30) = 0;
            }
            texture_tried_free_null(*(undefined4 *)(iVar3 + 8));
            *(undefined4 *)(iVar3 + 8) = 0;
            *(int *)(param_1 + 0x594) = *(int *)(param_1 + 0x594) + -1;
          }
        }
      }
    }
    if (*(int *)(param_1 + 0x594) != 0) {
      weapons_87ec7(param_1);
    }
  }
  return;
}

void weapons_87ec7(int param_1)

{
  int *local_14;
  uint local_18;
  int local_1c;
  int local_20;
  float *local_24;
  float *local_28;
  float local_2c;
  int local_30;
  float local_34;
  float local_38;
  float local_3c;
  float local_40;
  float local_44;
  float local_48;
  uint local_54;
  float10 fVar3;
  uint extraout_var;
  int iVar1;
  
  local_2c = runtime_b81ec((float *)(param_1 + 300),(float *)(*(int *)(param_1 + 0x548) + 300));
  fVar3 = __CHP(g_x87_lost);
  local_20 = (int)ROUND(fVar3);
  for (local_18 = 0; local_18 < *(uint *)(param_1 + 0x590); local_18 = local_18 + 1) {
    local_14 = (int *)(param_1 + 0x59c + local_18 * 0x3c);
    if (local_14[0xe] != 0) {
      weapons_88250(param_1,&local_3c,local_14);
      local_48 = *(float *)(param_1 + 300) + local_3c;
      local_44 = *(float *)(param_1 + 0x130) + local_34;
      local_40 = *(float *)(param_1 + 0x134) - local_38;
      runtime_bb658(*local_14,&local_48);
      local_28 = *(float **)(*(int *)(*(int *)(*(int *)(*local_14 + 0x18) + 8) + 8) + 0xc);
      iVar1 = *(int *)(param_1 + 0x548);
      local_24 = (float *)(iVar1 + 300);
      *local_28 = *local_24 - local_48;
      local_28[1] = local_40 - *(float *)(iVar1 + 0x134);
      local_28[2] = *(float *)(iVar1 + 0x130) - local_44;
      if ((signed char)local_14[7] != '\0') {
        *local_28 = (float)local_14[8] + *local_28;
        local_28[1] = (float)local_14[9] + local_28[1];
        local_28[2] = (float)local_14[10] + local_28[2];
      }
      if (*(int *)(*(int *)local_14[2] + 0xc) <= *(int *)(local_14[2] + 0x14)) {
        *(undefined4 *)(local_14[2] + 0x14) = 0;
      }
      local_30 = texture_cannot_play_null(local_14[2]);
      if ((3 < local_30) && ((signed char)local_14[7] == '\0')) {
        fVar3 = __CHP(g_x87_lost);
        local_2c = (float)(int)ROUND(fVar3);
        if ((int)(weapons_88af2(local_20,local_2c)) != 0) {
          local_2c = (float)(g_game_clock - local_14[0xd]);
          fVar3 = __CHP(g_x87_lost);
          local_2c = (float)(int)ROUND(fVar3);
          local_1c = weapons_88b7d(local_20,local_2c);
          local_54 = texture_8aac1(param_1,*(int *)(param_1 + 0x548) + 300);
          if (*(int *)(*(int *)(param_1 + 0x548) + 0x1c) != 2) {
            if (local_54 == 6) {
              local_54 = 5;
            }
            else if (local_54 == 7) {
              local_54 = 1;
            }
          }
          if (local_30 == 4) {
            shields_could_create_shield(*(undefined4 *)(param_1 + 0x548),param_1 + 300,local_54);
          }
          iVar1 = *(int *)(*(int *)(param_1 + 0x548) + 0x70c);
          local_24 = (float *)(iVar1 + 4);
          *local_28 = *local_24 - local_48;
          local_28[1] = local_40 - *(float *)(iVar1 + 0xc);
          local_28[2] = *(float *)(iVar1 + 8) - local_44;
          damage_shield_holding_at(*(undefined4 *)(*(int *)(param_1 + 0x548) + 0x564),local_54,local_1c);
        }
      }
      if (*(int *)(param_1 + 0x15) >> 0x18 == 6) {
        damage_shield_holding_at(*(undefined4 *)(*(int *)(param_1 + 0x548) + 0x564),0,0x2ee);
        damage_shield_holding_at(*(undefined4 *)(*(int *)(param_1 + 0x548) + 0x564),3,0x2ee);
        damage_shield_holding_at(*(undefined4 *)(*(int *)(param_1 + 0x548) + 0x564),5,0x2ee);
      }
      if (g_ui_mode == 7) {
        runtime_bb504(*local_14);
      }
    }
    local_14[0xd] = g_game_clock;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x88250, 81 bytes. */
void weapons_88250(int param_1,undefined4 param_2,int param_3)

{
  undefined1 local_40 [48];
  
  runtime_b82c0(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_40);
  runtime_b84b8(param_2,param_3 + 0x10,local_40);
  return;
}

undefined1 weapons_could_load_phaser(int param_1,undefined4 param_2)

{
  int local_1c;
  uint local_20;
  uint local_24;
  undefined *local_28;
  undefined *local_2c;
  uint uVar6;
  T3DANIM *pTVar5;
  undefined4 *puVar4;
  undefined4 *puVar3;
  void *pvVar1;
  
  switch(*(undefined1 *)(param_1 + 0x18)) {
  case 0:
    local_2c = &DAT_00167858;
    local_28 = &DAT_0016787c;
    local_20 = 2;
    break;
  case 1:
    local_2c = &DAT_001677ec;
    local_28 = &DAT_00167810;
    local_20 = 2;
    break;
  case 2:
    local_2c = &DAT_00167780;
    local_28 = &DAT_001677a4;
    local_20 = 6;
    break;
  case 3:
  case 9:
    local_2c = &DAT_00167930;
    local_28 = &DAT_00167954;
    local_20 = 2;
    break;
  case 4:
    local_2c = &DAT_0016799c;
    local_28 = &DAT_001679c0;
    local_20 = 2;
    break;
  case 5:
    local_2c = &DAT_001678c4;
    local_28 = &DAT_001678e8;
    local_20 = 2;
    break;
  case 6:
    local_2c = &DAT_00167780;
    local_28 = &DAT_001677a4;
    local_20 = 2;
    break;
  case 7:
    local_2c = &DAT_00167a50;
    local_28 = &DAT_00167a08;
    local_20 = 2;
    break;
  case 8:
    local_2c = &DAT_00167abc;
    local_28 = &DAT_00167a74;
    local_20 = 2;
    break;
  default:
    mono_print("Unknown ship type\n",*(undefined1 *)(param_1 + 0x18),0);
    return 0;
  }
  uVar6 = 2;
  for (local_24 = 0; local_24 < uVar6; local_24 = local_24 + 1) {
    memcpy((void *)(local_24 * 0xc + param_1 + 0x56c),local_2c + local_24 * 0xc,0xc);
  }
  if (local_20 != 0) {
    for (local_24 = 0; local_24 < local_20; local_24 = local_24 + 1) {
      memcpy((void *)(local_24 * 0x3c + param_1 + 0x5ac),local_28 + local_24 * 0xc,0xc);
    }
  }
  *(uint *)(param_1 + 0x590) = local_20;
  if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
    local_1c = *(int *)(*(int *)(param_1 + 0x564) + 0x20) + 0x7ec;
  }
  else {
    local_1c = *(int *)(*(int *)(param_1 + 0x564) + 0x20) + 0x4e0;
  }
  for (local_24 = 0; local_24 < *(uint *)(param_1 + 0x590); local_24 = local_24 + 1) {
    pvVar1 = _ncalloc(0x7c,0xfbd7e);
    *(void **)(local_24 * 0x3c + param_1 + 0x59c) = pvVar1;
    if (*(int *)(local_24 * 0x3c + param_1 + 0x59c) == 0) {
      mono_print("%s\n","No memory");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x7b1);
      sttng_fatal_error(0,"No memory",config_error_exit_code());
    }
    puVar3 = (undefined4 *)(runtime_ba4a4("PHASER.3DV"));
    if (puVar3 == (undefined4 *)0x0) {
      mono_print("%s\n","Couldn\'t load PHASER.3DV");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x7b4);
      sttng_fatal_error(0,"Couldn\'t load PHASER.3DV",config_error_exit_code());
    }
    puVar4 = (undefined4 *)(_ncalloc(0x68,0xfbe65));
    *puVar4 = 0x3e800;
    puVar4[1] = 0x300;
    puVar4[2] = (undefined4)(puVar3);
    puVar4[0xd] = 0;
    puVar4[0xe] = 0;
    puVar4[0xf] = (undefined4)(puVar3);
    *(undefined4 **)(*(int *)(local_24 * 0x3c + param_1 + 0x59c) + 0x18) = puVar4;
    runtime_baacc(*(undefined4 *)(*(int *)(*(int *)(local_24 * 0x3c + param_1 + 0x59c) + 0x18) + 8), "PHASER.MTL");
    if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
      *(uint *)(local_24 * 0x3c + param_1 + 0x5a0) = local_24 * 0x30 + *(int *)(DAT_001896a4 + 0x88)
      ;
    }
    else {
      *(undefined4 *)(local_24 * 0x3c + param_1 + 0x5a0) = 0;
    }
    *(uint *)(local_24 * 0x3c + param_1 + 0x5a8) = local_1c + local_24 * 0x9c;
    *(undefined4 *)(local_24 * 0x3c + param_1 + 0x5a4) = 0;
  }
  pTVar5 = anim_error_reading_anim(param_2);
  *(T3DANIM **)(param_1 + 0x598) = pTVar5;
  if (*(int *)(param_1 + 0x598) == 0) {
    mono_print("%s\n","Could not load phaser animation");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",2000);
    sttng_fatal_error(0,"Could not load phaser animation",config_error_exit_code());
  }
  anim_animation_already_decompressed(*(undefined4 *)(param_1 + 0x598),"PHASER");
  return 1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8879a, 280 bytes. */
void weapons_8879a(int param_1,int param_2)

{
  uint local_14;
  
  dbgmenu_tools_memory_sanity_check();
  if (*(int *)(param_1 + 0x598) != 0) {
    anim_tried_delete_nonexistent(*(undefined4 *)(param_1 + 0x598));
  }
  *(undefined4 *)(param_1 + 0x598) = 0;
  dbgmenu_tools_memory_sanity_check();
  for (local_14 = 0; local_14 < *(uint *)(param_1 + 0x590); local_14++) {
    if (*(int *)(local_14 * 0x3c + param_1 + 0x5a4) != 0) {
      texture_tried_free_null(*(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a4));
      *(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a4) = 0;
    }
    *(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a0) = 0;
    if (param_2 == 0) {
      runtime_ba96c(*(undefined4 *)(*(int *)(*(int *)(local_14 * 0x3c + param_1 + 0x59c) + 0x18) + 8) );
    }
    sprite_free(*(undefined4 *)(*(int *)(local_14 * 0x3c + param_1 + 0x59c) + 0x18), "..\\space\\weapons.cpp",0x7fb);
    sprite_free(*(undefined4 *)(local_14 * 0x3c + param_1 + 0x59c),"..\\space\\weapons.cpp",0x7fc);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x888b2, 103 bytes. */
void weapons_888b2(undefined4 *param_1,int param_2)

{
  int *extraout_EAX;
  int iVar1;
  int local_14;
  
  iVar1 = *(int *)(DAT_001896a8 + 0x20);
  *extraout_EAX = (int)ROUND(__CHP(g_x87_lost));
  param_1[1] = *param_1;
  param_1[0xb] = iVar1 + param_2 * 0x9c;
  return;
}

void weapons_88919(int param_1)

{
  int *extraout_EAX;
  int *extraout_EAX_00;
  int *local_14;
  uint local_20;
  int local_1c;
  undefined4 *local_18;
  float10 fVar4;
  
  if (param_1 != 0) {
    for (local_20 = 0; local_20 < 6; local_20 = local_20 + 1) {
      local_18 = (undefined4 *)(*(int *)(DAT_001896a4 + 0x88) + local_20 * 0x30);
      *(undefined4 *)(&DAT_00210e60 + local_20 * 4) = *(undefined4 *)(local_18[0xb] + 0x30);
      fVar4 = __CHP(g_x87_lost);
      *extraout_EAX = (int)ROUND(fVar4);
      *(undefined4 *)(&DAT_00210e78 + local_20 * 4) = *local_18;
      runtime_b0b03(*(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + (local_20 + 10) * 0x14 + 0x10), "%3d %%",*local_18);
    }
  }
  else {
    for (local_20 = 0; local_20 < 6; local_20 = local_20 + 1) {
      local_14 = (int *)(*(int *)(DAT_001896a4 + 0x88) + local_20 * 0x30);
      local_1c = local_14[0xb];
      if ((*(int *)(local_1c + 0x30) != *(int *)(&DAT_00210e60 + local_20 * 4)) || (*local_14 != *(int *)(&DAT_00210e78 + local_20 * 4))) {
        fVar4 = __CHP(g_x87_lost);
        *extraout_EAX_00 = (int)ROUND(fVar4);
        *(undefined4 *)(&DAT_00210e60 + local_20 * 4) = *(undefined4 *)(local_1c + 0x30);
        *(int *)(&DAT_00210e78 + local_20 * 4) = *local_14;
        runtime_b0b03(*(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + (local_20 + 10) * 0x14 + 0x10), "%3d %%",*local_14);
        awayteam_318a5(*(int *)(DAT_001896a4 + 0x84) + (local_20 + 10) * 0x14);
        awayteam_3228c(local_14);
      }
    }
  }
  return;
}

bool weapons_88af2(undefined4 param_1,undefined4 param_2)

{
  int local_18;
  int local_14;
  int extraout_EAX;
  float10 fVar1;
  double local_20;
  
  fVar1 = (int)(util_random_below(100));
  return extraout_EAX < (int)ROUND(fVar1);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x88b7d, 125 bytes. */
int weapons_88b7d(int param_1,int param_2)

{
  float10 fVar1;
  int local_18;
  
  if (param_1 > 0x2bf2) {
    local_18 = 0;
  }
  else {
    fVar1 = __CHP(g_x87_lost);
    local_18 = ((int)ROUND(fVar1) * (int)ROUND(fVar1) * param_2) / 0xfa;
  }
  return local_18;
}
