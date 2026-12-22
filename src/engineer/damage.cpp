/** @file damage.cpp */


#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

int runtime_b0b03(...);

/** A damage target in the engineering section table, including its shield or unit condition. */
struct DamageSection {
  char name[0x20];
  int kind;
  byte unknown_24[12];
  int shield_power;
  int shield_reserve;
  byte unknown_38[0x28];
  int accumulated_damage;
  byte unknown_64[8];
  int minimum_damage;
  int damage_capacity;
  byte unknown_74[0x10];
  int damage_absorption;
  int *paired_state;
  byte unknown_8c[0x10];
};

/** Ship scene state used for shield feedback and damage animation. */
struct ShieldHitShip {
  byte unknown_00[0x15];
  byte unknown_15[3];
  signed char player_ship_kind;
  byte unknown_19[3];
  int scanner_channel;
  byte unknown_20[0xa8];
  int camera_flags;
  byte unknown_cc[0x50];
  int **damage_effects;
};

/** Engineering state linking the shield sections to their damageable units. */
struct ShieldHitEngineering {
  byte unknown_00[0x20];
  DamageSection *sections;
  unsigned section_count;
  int *unit_lists[9];
  ShieldHitShip *ship;
};

/** Scratch values used while applying a hit and reporting its effects. */
struct ShieldHitState {
  int absorbed_damage;
  int damage_amount;
  int maximum_decay;
  int bounded_decay;
  int decay_limit;
  char message[68];
  unsigned section_index;
  int scanner_delay;
  unsigned shield_index;
  DamageSection *shield;
  DamageSection *feedback_unit;
  DamageSection *damaged_unit;
  Menu *units;
  int reserved_14;
  int shield_number;
  int unit_group;
  ShieldHitShip *ship;
  char play_audio;
};

#define shield_scanner_deadlines ((int *)&DAT_00210af4)

#define shield_engineering ((ShieldHitEngineering *)engineering_address)

/** @brief Absorbs a hit with the selected shield and distributes any damage that gets through.
 *  @note DOS VA 0x6d830, 1735 bytes. */
void damage_shield_holding_at(int engineering_address, int shield_number, int hit_power)
{
  ShieldHitState state;

  state.shield = 0;
  state.shield_index = 0;
  state.feedback_unit = 0;
  state.damaged_unit = 0;
  state.units = 0;
  state.reserved_14 = 0;
  state.shield_number = 0;
  state.play_audio = 0;
  state.ship = shield_engineering->ship;
  if ((*(int *)((char *)state.ship + 0x15) >> 24) == 2) {
    if (g_game_clock & 1)
      sound_cue_play(0x12, 1);
    else
      sound_cue_play(0x13, 1);
    state.play_audio = 1;
  }

  DAT_00162a24 = state.ship->scanner_channel;
  if ((int)(shield_scanner_deadlines[DAT_00162a24] - g_game_clock) > 0)
    state.scanner_delay = shield_scanner_deadlines[DAT_00162a24] - g_game_clock;
  else
    state.scanner_delay = -(shield_scanner_deadlines[DAT_00162a24] - g_game_clock);
  if (state.scanner_delay > 0x110d)
    shield_scanner_deadlines[DAT_00162a24] = g_game_clock;

  for (state.section_index = 0; state.section_index < shield_engineering->section_count; state.section_index++) {
    if (shield_engineering->sections[state.section_index].kind == 7) {
      if (state.shield_number == shield_number) {
        state.shield = &shield_engineering->sections[state.section_index];
        state.shield_index = state.section_index;
        break;
      }
      state.shield_number++;
    }
  }

  if (state.shield && (state.shield->shield_power >= 40 || state.shield->shield_power < (hit_power >> 1))) {
    if (state.shield->shield_power >= hit_power) {
      state.shield->shield_power -= hit_power;
      if (state.play_audio)
        sound_cue_play(0x7e, 1);
      if (shield_scanner_deadlines[DAT_00162a24] < (int)g_game_clock) {
        runtime_b0b03(state.message, "Shield %s holding at %4.2f", state.shield->name,
                     (double)state.shield->shield_power / *(double *)&DAT_000f7e27);
        scanner_92bc8(DAT_00162a24, state.message);
        shield_scanner_deadlines[DAT_00162a24] = g_game_clock + 0x369;
      }
      if ((int)util_random_below(100) < damage_6eca1(0, state.shield->shield_power)) {
        state.units = (Menu *)units_749e7(shield_engineering->unit_lists[state.shield_index], 0);
        state.feedback_unit = (DamageSection *)damage_unit_damaged_by_6e572(state.units);
        if (state.feedback_unit && state.play_audio)
          damage_6f793((int)state.feedback_unit);
        camera_try_increasing_camera((int)state.ship, 3, state.ship->camera_flags | 0x8000);
      } else if (state.play_audio) {
        sound_cue_play(0x31, 0);
      }
      ai_76b95((int)state.ship);
    } else {
      fx_could_create_animated((int)state.ship);
      if (state.ship->damage_effects)
        fx_invalid_texture_id((int)state.ship, util_random_below(**state.ship->damage_effects - 1));
      if (state.play_audio) {
        if (g_game_clock & 1)
          units_control_audio("hullhit1.mac", 2, 8, 1, shiploop_get_dat_102ac4());
        else
          units_control_audio("hullhit2.mac", 2, 8, 1, shiploop_get_dat_102ac4());
      }

      hit_power -= state.shield->shield_power;
      state.shield->shield_power = 0;
      state.shield->shield_reserve = 0;
      if (shield_scanner_deadlines[DAT_00162a24] < (int)g_game_clock) {
        runtime_b0b03(state.message, "Shield %s penetrated.", state.shield->name);
        scanner_92bc8(DAT_00162a24, state.message);
        shield_scanner_deadlines[DAT_00162a24] = g_game_clock + 0x246;
      }

      state.unit_group = 0;
      do {
        state.units = (Menu *)units_749e7(shield_engineering->unit_lists[state.shield_index], state.unit_group);
        if (state.units) {
          if (0x123 / (int)DAT_00210e10 > 30)
            state.decay_limit = 30;
          else
            state.decay_limit = 0x123 / (int)DAT_00210e10;
          if (state.decay_limit < 1) {
            state.bounded_decay = 1;
          } else {
            if (0x123 / (int)DAT_00210e10 > 30)
              state.maximum_decay = 30;
            else
              state.maximum_decay = 0x123 / (int)DAT_00210e10;
            state.bounded_decay = state.maximum_decay;
          }

          state.damage_amount = 35 - state.bounded_decay;
          state.absorbed_damage = (int)(util_random_below(state.damage_amount) + util_random_below(state.damage_amount) +
                                       util_random_below(state.damage_amount)) / 3;
          hit_power -= state.absorbed_damage;
          if (hit_power <= 0)
            break;

          state.damaged_unit = (DamageSection *)units_74897(state.units);
          if (state.damaged_unit) {
            state.damage_amount = (int)(((int)(util_random_below(state.damaged_unit->damage_capacity) +
                util_random_below(state.damaged_unit->damage_capacity) + util_random_below(state.damaged_unit->damage_capacity)) / 3) * (double)((int)((double)hit_power / (state.damaged_unit->damage_absorption * 2)) >> 1));
            if (state.damage_amount < state.damaged_unit->minimum_damage)
              state.damage_amount = state.damaged_unit->minimum_damage;
            if (state.damage_amount > state.damaged_unit->damage_capacity)
              state.damage_amount = state.damaged_unit->damage_capacity;
            runtime_b0b03(state.message, "Unit %s damaged", state.damaged_unit->name);
            scanner_92bc8(DAT_00162a24, state.message);
            camera_try_increasing_camera((int)shield_engineering->ship, 3, state.ship->camera_flags | 0x8000);
            state.damaged_unit->accumulated_damage += state.damage_amount;
            if (state.damaged_unit->accumulated_damage > state.damaged_unit->damage_capacity)
              state.damaged_unit->accumulated_damage = state.damaged_unit->damage_capacity;
            state.damaged_unit->shield_power = 0;
            hit_power -= state.damaged_unit->damage_absorption;
            state.damaged_unit->damage_absorption = 1;
            if (state.damaged_unit->paired_state) {
              state.damaged_unit->paired_state[0] = 0;
              state.damaged_unit->paired_state[1] = 0;
            }
            if (state.play_audio)
              damage_6f793((int)state.damaged_unit);
          }
          lists_for_each(state.units, 0);
          state.units = 0;
        }
        state.unit_group++;
      } while (hit_power > 0 && state.unit_group < 4);
      if (hit_power > 0)
        damage_shields_temporarily_offline(engineering_address, 1);
      ai_76b95((int)state.ship);
    }
  }
}
#undef shield_engineering
#undef shield_scanner_deadlines

void damage_unit_damaged_by(int param_1,int param_2,undefined4 param_3)

{
  uint uVar1;
  undefined4 local_94;
  float local_90;
  uint local_8c;
  undefined1 local_88 [80];
  uint local_38;
  int local_34;
  uint local_30;
  int local_2c;
  int local_28;
  undefined4 local_24;
  int local_20;
  Menu *local_1c;
  int local_18;
  signed char local_14;
  
  local_2c = 0;
  local_30 = 0;
  local_34 = 0;
  local_28 = 0;
  local_24 = 0;
  local_20 = 0;
  local_1c = (Menu *)0x0;
  local_14 = 0;
  local_18 = *(int *)(param_1 + 0x4c);
  if ((*(int *)(local_18 + 0x15) >> 0x18 == 2)) {
    sound_cue_play(0x12,1);
  }
  DAT_00162a24 = *(int *)(local_18 + 0x1c);
  local_34 = 0;
  for (local_38 = 0; local_38 < *(uint *)(param_1 + 0x24); local_38++) {
    if (*(int *)(*(int *)(param_1 + 0x20) + local_38 * 0x9c + 0x20) == 7) {
      if (local_34 == param_2) {
        local_2c = *(int *)(param_1 + 0x20) + local_38 * 0x9c;
        local_30 = local_38;
        break;
      }
      local_34++;
    }
  }
  if (local_2c == 0) {
    return;
  }
  local_14 = (*(int *)(local_18 + 0x15) >> 0x18 == 2);
  if (0x13 < *(int *)(local_2c + 0x30)) {
    *(int *)(local_2c + 0x30) = *(int *)(local_2c + 0x30) + -0x19;
    if (*(int *)(&DAT_00210b14 + DAT_00162a24 * 4) < (int)g_game_clock) {
      runtime_b0b03(local_88,"Photon torpedo repelled by %s\n",local_2c, *(undefined4 *)(local_2c + 0x30));
      scanner_92bc8(DAT_00162a24,local_88);
      *(uint *)(&DAT_00210b14 + DAT_00162a24 * 4) = g_game_clock + 0x246;
    }
    if (!!(local_14)) {
      if ((g_game_clock & 1) != 0) {
        sound_cue_play(0x31,0);
      }
      else {
        sound_cue_play(0x7e,0);
      }
    }
    goto LAB_0006e55f;
  }
  if (*(int *)(&DAT_00210b14 + DAT_00162a24 * 4) < (int)g_game_clock) {
    runtime_b0b03(local_88,"Photon torpedo penetrated %s\n",local_2c);
    scanner_92bc8(DAT_00162a24,local_88);
    *(uint *)(&DAT_00210b14 + DAT_00162a24 * 4) = g_game_clock + 0x246;
  }
  local_8c = util_random_below(100);
  if (*(int *)(local_2c + 0x70) * 2 < *(int *)(local_2c + 0x60)) {
    local_8c = local_8c + 0x19;
  }
  if (*(int *)(local_18 + 0x11c) != 0) {
    fx_invalid_texture_id(local_18,util_random_below(**(int **)(local_18 + 0x11c) + -1));
  }
  if (!!(local_14)) {
    if ((g_game_clock & 1) != 0) {
      units_control_audio("hullhit1.mac",2,8,1,shiploop_get_dat_102ac4());
    }
    else {
      units_control_audio("hullhit2.mac",2,8,1,shiploop_get_dat_102ac4());
    }
  }
  if (*(int *)(local_2c + 0x60) >= *(int *)(local_2c + 0x70) + -5) {
    if (*(float *)(local_18 + 0x194) > 0.0) {
      local_90 = *(float *)(local_18 + 0x194);
    }
    else {
      local_90 = -*(float *)(local_18 + 0x194);
    }
    if (1.0 <= local_90) goto LAB_0006e16c;
    if ((int)local_8c < 0x32) {
      camera_try_increasing_camera(local_18,2,*(uint *)(local_18 + 200) | 0x40000);
      fx_ship_destroyed(local_18);
      ai_76b95(local_18);
      return;
    }
  }
  else {
LAB_0006e16c:
    if ((int)local_8c < 0x19) {
      local_94 = 0;
      runtime_b0b03(local_88,"Photon penetration of deck %d.",util_random_below(8));
      scanner_92bc8(DAT_00162a24,local_88);
      local_1c = (Menu *)units_749e7(*(undefined4 *)(local_30 * 4 + param_1 + 0x28),0);
      local_20 = damage_unit_damaged_by_6e572(local_1c);
      if ((local_20 != 0) && (!!(local_14))) {
        damage_6f793(local_20);
      }
    }
    else if ((int)local_8c < 0x32) {
      local_94 = 1;
      runtime_b0b03(local_88,"Photon penetration of deck %d.",util_random_below(8) + 8);
      scanner_92bc8(DAT_00162a24,local_88);
      local_1c = (Menu *)units_749e7(*(undefined4 *)(local_30 * 4 + param_1 + 0x28),0);
      local_20 = damage_unit_damaged_by_6e572(local_1c);
      if ((local_20 != 0) && (!!(local_14))) {
        damage_6f793(local_20);
      }
      local_1c = (Menu *)units_749e7(*(undefined4 *)(local_30 * 4 + param_1 + 0x28),1);
      local_20 = damage_unit_damaged_by_6e572(local_1c);
      if ((local_20 != 0) && (!!(local_14))) {
        damage_6f793(local_20);
      }
    }
    else if ((int)local_8c < 0x4b) {
      local_94 = 2;
      runtime_b0b03(local_88,"Photon penetration of deck %d.",util_random_below(8) + 0x10);
      scanner_92bc8(DAT_00162a24,local_88);
      local_1c = (Menu *)units_749e7(*(undefined4 *)(local_30 * 4 + param_1 + 0x28),2);
      local_20 = damage_unit_damaged_by_6e572(local_1c);
      if ((local_20 != 0) && (!!(local_14))) {
        damage_6f793(local_20);
      }
    }
    else if (0x4b < (int)local_8c) {
      scanner_92bc8(DAT_00162a24,"Photon penetration of ship core.");
      damage_shields_temporarily_offline(param_1,0);
    }
  }
  local_1c = (Menu *)units_749e7(*(undefined4 *)(local_30 * 4 + param_1 + 0x28),local_94);
  if (local_1c == (Menu *)0x0) {
    ai_76b95(local_18);
    return;
  }
  local_28 = units_74897(local_1c);
  if (local_28 == 0) {
    ai_76b95(local_18);
    return;
  }
  uVar1 = util_random_below(100);
  if ((int)uVar1 < 0x14) {
    scanner_92bc8(DAT_00162a24,"Weapon blast was ineffective.");
    ai_76b95(local_18);
    return;
  }
  if ((int)uVar1 < 0x3c) {
    *(undefined4 *)(local_28 + 0x60) = *(undefined4 *)(local_28 + 0x70);
    *(undefined4 *)(local_28 + 0x30) = 0;
  }
  else {
    *(int *)(local_28 + 0x60) = *(int *)(local_28 + 0x60) + (int)(util_random_below(*(undefined4 *)(local_28 + 0x70)) + util_random_below(*(undefined4 *)(local_28 + 0x70)) + util_random_below(*(undefined4 *)(local_28 + 0x70))) / 3;
    *(undefined4 *)(local_28 + 0x30) = 0;
  }
  runtime_b0b03(local_88,"Unit %s damaged by photon blast.",local_28);
  scanner_92bc8(DAT_00162a24,local_88);
  camera_try_increasing_camera(local_18,3,*(uint *)(local_18 + 200) | 0x8000);
LAB_0006e55f:
  ai_76b95(local_18);
  return;
}

int damage_unit_damaged_by_6e572(Menu *self)

{
  undefined1 local_6c [80];
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = units_74897(self);
  if ((local_1c == 0) || (*(int *)(local_1c + 0x20) == 10)) {
    local_14 = 0;
  }
  else {
    local_18 = *(int *)(local_1c + 0x6c);
    local_18 = local_18 + util_random_below(local_18);
    *(int *)(local_1c + 0x60) = *(int *)(local_1c + 0x60) + local_18;
    *(undefined4 *)(local_1c + 0x30) = 0;
    if (*(int *)(local_1c + 0x88) != 0) {
      **(undefined4 **)(local_1c + 0x88) = 0;
      *(undefined4 *)(*(int *)(local_1c + 0x88) + 4) = 0;
    }
    runtime_b0b03(local_6c,"Unit %s damaged by concussion.",local_1c);
    scanner_92bc8(DAT_00162a24,local_6c);
    if (*(int *)(local_1c + 0x70) < *(int *)(local_1c + 0x60)) {
      *(undefined4 *)(local_1c + 0x60) = *(undefined4 *)(local_1c + 0x70);
    }
    local_14 = local_1c;
  }
  return local_14;
}

/** @brief (inferred [inf]) contains the string "Shields temporarily offline"
 *  @note Mac TrekGame.ppc: 0x123004.
 *  @note DOS VA 0x6e650, 1617 bytes. */
void damage_shields_temporarily_offline(int param_1,int param_2)

{
  int local_2c;
  int local_28;
  int local_1c;
  uint local_18;
  int iVar1;
  int iVar3;
  bool bVar4;
  
  iVar1 = *(int *)(param_1 + 0x4c);
  bVar4 = param_1 == DAT_001896a8;
  if (param_2 != 0) {
    local_28 = (int)(0x123 / DAT_00210e10);
    if (local_28 < 1) {
      local_28 = 1;
    }
    if (local_28 > 0x1e) {
      local_2c = 0x1e;
    }
    else {
      local_2c = local_28;
    }
    if (0x28 - local_2c < (int)util_random_below(0x1e)) {
      return;
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_92bc8(DAT_00162a24,"Shields temporarily offline");
    camera_try_increasing_camera(*(undefined4 *)(param_1 + 0x4c),3,*(uint *)(iVar1 + 200) | 0x8000);
    if (bVar4) {
      sound_cue_play(0x32,0);
    }
    else {
      sound_cue_play(0x37,0);
    }
    for (local_18 = 0; local_18 < *(uint *)(param_1 + 0x24); local_18 = local_18 + 1) {
      iVar3 = *(int *)(param_1 + 0x20) + local_18 * 0x9c;
      if (*(int *)(iVar3 + 0x20) == 7) {
        *(undefined4 *)(iVar3 + 0x30) = 0;
        *(undefined4 *)(iVar3 + 0x34) = 0;
        if (util_random_below(8) == 3) {
          *(uint *)(iVar3 + 0x60) = util_random_below(*(undefined4 *)(iVar3 + 0x70));
        }
        if (*(int *)(iVar3 + 0x88) != 0) {
          **(undefined4 **)(iVar3 + 0x88) = 0;
          *(undefined4 *)(*(int *)(iVar3 + 0x88) + 4) = 0;
        }
      }
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_92bc8(DAT_00162a24,"Phasers offline");
    for (local_18 = 0; local_18 < *(uint *)(param_1 + 0x24); local_18 = local_18 + 1) {
      iVar3 = *(int *)(param_1 + 0x20) + local_18 * 0x9c;
      if (*(int *)(iVar3 + 0x20) == 1) {
        *(undefined4 *)(iVar3 + 0x30) = 0;
        *(undefined4 *)(iVar3 + 0x34) = 0;
        *(undefined4 *)(iVar3 + 0x60) = *(undefined4 *)(iVar3 + 0x70);
        if (*(int *)(iVar1 + 0x11c) != 0) {
          fx_invalid_texture_id(iVar1,util_random_below(**(int **)(iVar1 + 0x11c) + -1));
        }
        if (*(int *)(iVar3 + 0x88) != 0) {
          **(undefined4 **)(iVar3 + 0x88) = 0;
          *(undefined4 *)(*(int *)(iVar3 + 0x88) + 4) = 0;
        }
      }
    }
    if (bVar4) {
      sound_cue_queue(0x29,0);
    }
  }
  if ((int)util_random_below(100) < 0xf) {
    scanner_92bc8(DAT_00162a24,"All major systems offline");
    camera_try_increasing_camera(*(undefined4 *)(param_1 + 0x4c),3,*(uint *)(iVar1 + 200) | 0x8000);
    if (bVar4) {
      sound_cue_play(0x33,1);
      sound_cue_queue(0x34,1);
    }
    else {
      sound_cue_play(0x36,0);
    }
    for (local_18 = 0; local_18 < *(uint *)(param_1 + 0x24); local_18 = local_18 + 1) {
      iVar3 = *(int *)(param_1 + 0x20) + local_18 * 0x9c;
      if (*(int *)(iVar1 + 0x11c) != 0) {
        fx_invalid_texture_id(iVar1,util_random_below(**(int **)(iVar1 + 0x11c) + -1));
        fx_invalid_texture_id(iVar1,util_random_below(**(int **)(iVar1 + 0x11c) + -1));
      }
      if (((((((*(int *)(iVar3 + 0x20) != 0xd) && (*(int *)(iVar3 + 0x20) != 6))) && (*(int *)(iVar3 + 0x20) != 5))) && (((((*(int *)(iVar3 + 0x20) != 3) && (*(int *)(iVar3 + 0x20) != 10))) && (*(int *)(iVar3 + 0x20) != 4))))) {
        *(undefined4 *)(iVar3 + 0x30) = 0;
        *(undefined4 *)(iVar3 + 0x34) = 0;
        *(undefined4 *)(iVar3 + 0x60) = *(undefined4 *)(iVar3 + 0x70);
        if (*(int *)(iVar3 + 0x88) != 0) {
          **(undefined4 **)(iVar3 + 0x88) = 0;
          *(undefined4 *)(*(int *)(iVar3 + 0x88) + 4) = 0;
        }
      }
      else {
        *(undefined4 *)(iVar3 + 0x30) = 0;
        *(undefined4 *)(iVar3 + 0x34) = 0;
        *(uint *)(iVar3 + 0x60) = util_random_below(*(int *)(iVar3 + 0x70) >> 1);
        if (*(int *)(iVar3 + 0x88) != 0) {
          **(undefined4 **)(iVar3 + 0x88) = 0;
          *(undefined4 *)(*(int *)(iVar3 + 0x88) + 4) = 0;
        }
      }
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_92bc8(DAT_00162a24,"Warp reactor down");
    camera_try_increasing_camera(*(undefined4 *)(param_1 + 0x4c),3,*(uint *)(iVar1 + 200) | 0x8000);
    if (*(int *)(param_1 + 0x50) == 2) {
      local_1c = *(int *)(param_1 + 0x20) + 0x14b8;
    }
    else {
      local_1c = *(int *)(param_1 + 0x20) + 0xb94;
    }
    *(undefined4 *)(local_1c + 0x30) = 0;
    *(undefined4 *)(local_1c + 0x34) = 0;
    *(undefined4 *)(local_1c + 0x60) = *(undefined4 *)(local_1c + 0x70);
    if (bVar4) {
      sound_cue_play(0x49,0);
    }
    if (*(int *)(local_1c + 0x88) != 0) {
      **(undefined4 **)(local_1c + 0x88) = 0;
      *(undefined4 *)(*(int *)(local_1c + 0x88) + 4) = 0;
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_92bc8(DAT_00162a24,"Fusion reactor down");
    camera_try_increasing_camera(*(undefined4 *)(param_1 + 0x4c),3,*(uint *)(iVar1 + 200) | 0x8000);
    if (*(int *)(param_1 + 0x50) == 2) {
      local_1c = *(int *)(param_1 + 0x20) + 0x141c;
    }
    else {
      local_1c = *(int *)(param_1 + 0x20) + 0xaf8;
    }
    *(undefined4 *)(local_1c + 0x30) = 0;
    *(undefined4 *)(local_1c + 0x34) = 0;
    *(undefined4 *)(local_1c + 0x60) = *(undefined4 *)(local_1c + 0x70);
    if (bVar4) {
      sound_cue_play(0x49,0);
    }
    if (*(int *)(local_1c + 0x88) != 0) {
      **(undefined4 **)(local_1c + 0x88) = 0;
      *(undefined4 *)(*(int *)(local_1c + 0x88) + 4) = 0;
    }
  }
  if ((int)util_random_below(100) < 0xf) {
    camera_try_increasing_camera(iVar1,2,*(uint *)(iVar1 + 200) | 0x40000);
    fx_ship_destroyed(iVar1);
  }
  ai_76b95(iVar1);
  return;
}

int damage_6eca1(int param_1,undefined4 param_2)

{
  float10 fVar1;
  
  fVar1 = __CHP(g_x87_lost);
  return (int)ROUND(fVar1);
}

/** @brief (inferred [inf]) contains the string "Unknown ship system."
 *  @note DOS VA 0x6ed42, 463 bytes. */
uint damage_unknown_ship_system(int param_1,int param_2,uint param_3)

{
  int extraout_EDX_00;
  int extraout_EDX;
  int local_24;
  int local_20;
  uint local_1c;
  uint local_18;
  uint local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_14 = *(uint *)(param_1 + 0x20);
  if (((((param_2 > 0) && (0xd >= param_2))) || (param_2 == 0x100e))) {
    local_1c = local_14;
    if ((param_3 & 0xf00) != 0) {
      for (local_18 = 0; local_18 < 0x23; local_18 = local_18 + 1) {
        if ((*(int *)(local_18 * 0x9c + local_14 + 0x20) == param_2) || (param_2 == 0x100e)) {
          *(uint *)(local_18 * 0x9c + local_14 + 0x60) = param_3 & 0xff;
          *(undefined4 *)(local_18 * 0x9c + local_14 + 0x30) = 0;
        }
        local_1c = local_18;
      }
    }
    else {
      for (local_18 = 0; local_18 < 0x23; local_18 = local_18 + 1) {
        if ((*(int *)(local_18 * 0x9c + local_14 + 0x20) == param_2) || (param_2 == 0x100e)) {
          *(undefined4 *)(local_18 * 0x9c + local_14 + 0x30) = 0;
          switch(param_3) {
          case 1:
            *(undefined4 *)(local_18 * 0x9c + local_14 + 0x60) = 0;
            break;
          case 2:
            *(undefined4 *)(local_18 * 0x9c + local_14 + 0x60) =
                 *(undefined4 *)(local_18 * 0x9c + local_14 + 0x70);
            break;
          case 3:
            *(int *)(extraout_EDX + 0x60) = *(int *)(extraout_EDX + 0x60) + (int)ROUND(__CHP(g_x87_lost));
            break;
          case 4:
            *(int *)(extraout_EDX_00 + 0x60) = *(int *)(extraout_EDX_00 + 0x60) - (int)ROUND(__CHP(g_x87_lost));
          }
        }
        local_1c = local_18;
      }
    }
  }
  else {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Unknown ship system.", "..\\engineer\\damage.cpp",0x45a);
  }
  return local_1c;
}

/** @brief (inferred [inf]) contains the string "Cannot perform DamageGetSystem using wildcard system.\\n"
 *  @note DOS VA 0x6ef23, 201 bytes. */
int damage_cannot_perform_damagegetsystem(int param_1,int param_2)

{
  int local_28;
  uint local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = 0;
  local_18 = 0;
  local_14 = 0;
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_20 = *(int *)(param_1 + 0x20);
  if (param_2 == 0x100e) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Cannot perform DamageGetSystem using wildcard system.\n","..\\engineer\\damage.cpp", 0x477);
  }
  for (local_24 = 0; local_24 < *(uint *)(param_1 + 0x24); local_24++) {
    if (*(int *)(local_24 * 0x9c + local_20 + 0x20) == param_2) {
      local_1c++;
      local_18 = local_18 + *(int *)(local_24 * 0x9c + local_20 + 0x60);
    }
  }
  if (local_1c != 0) {
    local_14 = local_18 / local_1c;
  }
  return local_14;
}

/** @brief Apply debug or scripted damage modification command to a ship unit.
 *  @note [asm] DOS VA 0x6efec, 269 bytes. */
void damage_6efec(int ship_ptr, int unit_idx, int cmd)
{
  char *unit;
  char *units;

  if (ship_ptr == 0) {
    ship_ptr = DAT_001896a8;
  }
  units = *(char **)(ship_ptr + 0x20);
  unit = units + unit_idx * 0x9c;
  if (unit_idx >= 0 && unit_idx < *(int *)(ship_ptr + 0x24)) {
    if ((cmd & 0xf00) != 0) {
      *(int *)(unit + 0x60) = (int)((float)*(int *)(unit + 0x70) * (float)(cmd & 0xff));
    } else {
      switch (cmd) {
      case 1:
        *(int *)(unit + 0x60) = 0;
        break;
      case 2:
        *(int *)(unit + 0x60) = *(int *)(unit + 0x70);
        break;
      case 3:
        *(int *)(unit + 0x60) += (int)((float)*(int *)(unit + 0x70) * 3.0f);
        break;
      case 4:
        *(int *)(unit + 0x60) -= (int)((float)*(int *)(unit + 0x70) * 3.0f);
        break;
      }
    }
  }
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x6f0f9, 120 bytes. */
undefined4 damage_6f0f9(int param_1,int param_2)

{
  undefined4 uStack_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  if (((param_2 >= 0) && (*(int *)(param_1 + 0x24) > param_2))) {
    uStack_18 = *(undefined4 *)(param_2 * 0x9c + *(int *)(param_1 + 0x20) + 0x60);
  }
  else {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Invalid unit id for GetUnitDamage()\n", "..\\engineer\\damage.cpp",0x4c2);
    uStack_18 = 0;
  }
  return uStack_18;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x6f171, 128 bytes. */
Menu * damage_6f171(int param_1)

{
  int iVar1;
  Menu *pMStack_18;
  uint uStack_14;
  
  pMStack_18 = (Menu *)0x0;
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  iVar1 = *(int *)(param_1 + 0x20);
  for (uStack_14 = 0; uStack_14 < *(uint *)(param_1 + 0x24); uStack_14++) {
    if (*(int *)(uStack_14 * 0x9c + iVar1 + 0x60) != 0) {
      pMStack_18 = (Menu *)Menu::lists_push_front(pMStack_18,uStack_14 * 0x9c + iVar1);
    }
  }
  return pMStack_18;
}

int damage_6f1f1(undefined4 param_1)

{
  
  return (int)ROUND(__CHP(g_x87_lost));
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1239d0.
 *  @note DOS VA 0x6f223, 576 bytes. */
int damage_6f223(int param_1)

{
  int local_4c;
  int local_48;
  int local_44;
  int local_40;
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
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  if (param_1 == DAT_001896a8) {
    local_34 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x14b8);
    local_34 = local_34 + (local_34 >> 2) + (local_34 >> 3);
    local_20 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x1074);
    local_1c = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x1110);
    local_30 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x141c);
    local_30 = local_30 + (local_30 >> 3) + (local_30 >> 2);
    local_2c = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x11ac);
    local_28 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x1248);
    local_24 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x12e4);
  }
  else {
    local_2c = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x9c0);
    local_20 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0x924);
    local_30 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0xaf8);
    local_34 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0xb94);
    local_28 = local_2c;
    local_24 = local_2c;
    local_1c = local_20;
  }
  local_3c = ((local_20 + local_1c >> 1) * local_34) / 100;
  if (99 < local_3c) {
    local_3c = 100;
  }
  if (local_3c == 0) {
    local_38 = 0;
  }
  else {
    if (local_28 < local_2c) {
      local_4c = local_2c;
    }
    else {
      local_4c = local_28;
    }
    if (local_24 < local_4c) {
      if (local_28 < local_2c) {
        local_44 = local_2c;
      }
      else {
        local_44 = local_28;
      }
      local_48 = local_44;
    }
    else {
      local_48 = local_24;
    }
    local_40 = (local_48 * local_30) / 100;
    if (99 < local_40) {
      local_40 = 100;
    }
    local_38 = (local_40 >> 1) + local_3c * 3 + (local_3c >> 1) >> 2;
  }
  return local_38;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x123bb8.
 *  @note DOS VA 0x6f463, 165 bytes. */
int damage_6f463(int param_1)

{
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  return damage_6f1f1(*(int *)(param_1 + 0x20) + 0x57c) * 4 + damage_6f1f1(*(int *)(param_1 + 0x20) + 0x4e0) + damage_6f1f1(*(int *)(param_1 + 0x20) + 0x618) + damage_6f1f1(*(int *)(param_1 + 0x20) + 0x6b4) + damage_6f1f1(*(int *)(param_1 + 0x20) + 0x750) >> 3;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x123c54.
 *  @note DOS VA 0x6f508, 177 bytes. */
int damage_6f508(int param_1)

{
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (param_1 == 0) {
    param_1 = DAT_001896a8;
  }
  local_1c = damage_6f1f1(*(int *)(param_1 + 0x20) + 0xea0);
  local_24 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0xf3c);
  local_28 = damage_6f1f1(*(int *)(param_1 + 0x20) + 0xfd8);
  if (local_24 < local_1c) {
    local_2c = local_1c;
  }
  else {
    local_2c = local_24;
  }
  if (local_28 < local_2c) {
    if (local_24 < local_1c) {
      local_24 = local_1c;
    }
    local_28 = local_24;
  }
  return local_28;
}

/** A ship's condition in percent from its engineering record: 100 less the damage ratios of the engine units (types
 *  13, 5, 6; x25) and weapon units (type 7; x50), the power draw against the pool (x25), plus all units' ratio (x25).
 *  0 for no record or a destroyed one (+0x4c, +0x24).
 *  @note DOS VA 0x6f5b9 [asm]. */
int damage_ship_condition(int engineering)
{
  char *units;
  unsigned int i;
  int weapon_damage;
  int weapon_max;
  int draw;
  int pool;
  int engine_damage;
  int engine_max;
  int damage;
  int max;
  int condition;

  weapon_damage = 0;
  weapon_max = 0;
  draw = 0;
  pool = 0;
  engine_damage = 0;
  engine_max = 0;
  damage = 0;
  max = 0;
  if (engineering == 0)
    return 0;
  if (*(int *)(*(char **)(engineering + 0x4c) + 0x24) != 0)
    return 0;
  units = *(char **)(engineering + 0x20);
  for (i = 0; i < *(unsigned int *)(engineering + 0x24); i++) {
    if (*(int *)(i * 0x9c + units + 0x20) == 0xd || *(int *)(i * 0x9c + units + 0x20) == 5 ||
        *(int *)(i * 0x9c + units + 0x20) == 6) {
      engine_max += *(int *)(i * 0x9c + units + 0x70);
      engine_damage += *(int *)(i * 0x9c + units + 0x60);
    }
    if (*(int *)(i * 0x9c + units + 0x20) == 7) {
      weapon_max += *(int *)(i * 0x9c + units + 0x70);
      weapon_damage += *(int *)(i * 0x9c + units + 0x60);
    }
    max += *(int *)(i * 0x9c + units + 0x70);
    damage += *(int *)(i * 0x9c + units + 0x60);
    pool += *(int *)(i * 0x9c + units + 0x38);
    draw += *(int *)(i * 0x9c + units + 0x30);
  }
  draw = (float)draw / pool * 25.0;
  engine_damage = (float)engine_damage / engine_max * 25.0;
  damage = (float)damage / max * -25.0;
  weapon_damage = (float)weapon_damage / weapon_max * 50.0;
  condition = 100 - (draw + engine_damage + weapon_damage + damage);
  return condition;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x123d10.
 *  @note DOS VA 0x6f793, 263 bytes. */
void damage_6f793(int param_1)

{
  if (param_1 != 0) {
    switch(*(undefined4 *)(param_1 + 0x20)) {
    case 1:
      sound_cue_play(0x47,0);
      break;
    case 2:
      sound_cue_play(0x2f,0);
      break;
    case 3:
      sound_cue_play(0x2b,0);
      break;
    case 4:
      sound_cue_play(0x30,0);
      break;
    case 5:
      sound_cue_play(0x49,0);
      break;
    case 6:
      sound_cue_play(0x49,0);
      break;
    case 7:
      sound_cue_play(0x32,0);
      break;
    case 8:
      sound_cue_play(0x2e,0);
      break;
    default:
      break;
    case 0xb:
      sound_cue_play(0x2d,0);
      break;
    case 0xc:
      sound_cue_play(0x47,0);
      break;
    case 0xd:
      sound_cue_play(0x2a,0);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6f8d1, 206 bytes. */
int damage_6f8d1(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0x30) + *(int *)(local_1c + 0x33c) + *(int *)(local_1c + 0x2a0) + *(int *)(local_1c + 0xcc) + *(int *)(local_1c + 0x204) + *(int *)(local_1c + 0x168) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6f99f, 140 bytes. */
int damage_6f99f(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = *(int *)(param_1 + 0x20);
  if (*(int *)(local_1c + 0xa8c) + *(int *)(local_1c + 0xb28) + *(int *)(local_1c + 0xbc4) == 0) {
    local_20 = 0;
  }
  else {
    local_20 = (int)ROUND(__CHP(g_x87_lost));
  }
  return local_20;
}
