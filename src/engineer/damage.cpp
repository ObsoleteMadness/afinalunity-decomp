/** @file damage.cpp */


#define NOPROTO_units_control_audio
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Scanner channel index of the current ship (ship->scanner_channel); indexes shield_scanner_deadlines and DAT_00210b14. [asm] Was Ghidra DAT_00162a24 (DOS 0x162a24). */
#define g_scanner_channel (DAT_00162a24)

/** Double divisor applied to shield_power when computing the shield hold time. [inf] Was Ghidra DAT_000f7e27 (DOS 0xf7e27). */
#define g_shield_power_divisor (DAT_000f7e27)

/** Divisor of 0x123 (1 second) that gives the shield decay time limit; > 30 ticks required. [asm] Was Ghidra DAT_00210e10 (DOS 0x210e10). */
#define g_shield_decay_divisor (DAT_00210e10)

/** Per-scanner-channel deadline (dword array, +0x246 ticks after a unit hit). [asm] Was Ghidra DAT_00210b14 (DOS 0x210b14). */
#define g_unit_damage_deadlines (DAT_00210b14)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

extern "C" int crt_sprintf(char *dst, const char *fmt, ...);
void units_control_audio(char *name, int a, int b, unsigned char c, undefined4 d);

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
  int *damage_effects;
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

/** Shield damage working record referenced from the damage module. [inf] Was Ghidra DAT_00210af4 (DOS 0x210af4). */
#define shield_scanner_deadlines ((int *)&DAT_00210af4)

#define shield_engineering ((ShieldHitEngineering *)engineering_address)

/** @brief Absorbs a hit with the selected shield and distributes any damage that gets through.
 *  @note DOS VA 0x6d830, 1735 bytes. */
void damage_apply_beam_hit(int engineering_address, int shield_number, int hit_power)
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
    if (*(volatile int *)&g_game_clock & 1)
      sound_cue_play(0x12, 1);
    else
      sound_cue_play(0x13, 1);
    state.play_audio = 1;
  }

  g_scanner_channel = state.ship->scanner_channel;
  if ((int)(shield_scanner_deadlines[g_scanner_channel] - g_game_clock) > 0)
    state.scanner_delay = shield_scanner_deadlines[g_scanner_channel] - g_game_clock;
  else
    state.scanner_delay = -(int)(shield_scanner_deadlines[g_scanner_channel] - g_game_clock);
  if (state.scanner_delay > 0x110d)
    shield_scanner_deadlines[g_scanner_channel] = g_game_clock;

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

  if (state.shield) {
    if (state.shield->shield_power >= 40 || state.shield->shield_power < (hit_power >> 1)) {
    if (state.shield->shield_power >= hit_power) {
      state.shield->shield_power -= hit_power;
      if (state.play_audio)
        sound_cue_play(0x7e, 1);
      if (shield_scanner_deadlines[g_scanner_channel] < (int)g_game_clock) {
        crt_sprintf(state.message, "Shield %s holding at %4.2f", state.shield->name,
                     (double)state.shield->shield_power / *(double *)&g_shield_power_divisor);
        scanner_add_message(g_scanner_channel, state.message);
        shield_scanner_deadlines[g_scanner_channel] = g_game_clock + 0x369;
      }
      if ((int)util_random_below(100) < damage_leak_chance(0, state.shield->shield_power)) {
        state.units = (Menu *)units_filter_by_zone(shield_engineering->unit_lists[state.shield_index], 0);
        state.feedback_unit = (DamageSection *)damage_unit_concussion(state.units);
        if (state.feedback_unit && state.play_audio)
          damage_play_unit_alert((int)state.feedback_unit);
        camera_request((int)state.ship, 3, state.ship->camera_flags | 0x8000);
      } else if (state.play_audio) {
        sound_cue_play(0x31, 0);
      }
      ai_ship_reports((int)state.ship);
    } else {
      fx_explosion_start((int)state.ship);
      if (state.ship->damage_effects)
        fx_apply_damage_texture((int)state.ship, util_random_below(*state.ship->damage_effects - 1));
      if (state.play_audio) {
        if (*(volatile int *)&g_game_clock & 1)
          units_control_audio("hullhit1.mac", 2, 8, 1, shiploop_get_dat_102ac4());
        else
          units_control_audio("hullhit2.mac", 2, 8, 1, shiploop_get_dat_102ac4());
      }

      hit_power -= state.shield->shield_power;
      state.shield->shield_power = 0;
      state.shield->shield_reserve = 0;
      if (shield_scanner_deadlines[g_scanner_channel] < (int)g_game_clock) {
        crt_sprintf(state.message, "Shield %s penetrated.", state.shield->name);
        scanner_add_message(g_scanner_channel, state.message);
        shield_scanner_deadlines[g_scanner_channel] = g_game_clock + 0x246;
      }

      state.unit_group = 0;
      do {
        state.units = (Menu *)units_filter_by_zone(shield_engineering->unit_lists[state.shield_index], state.unit_group);
        if (state.units) {
          if (0x123 / (int)g_shield_decay_divisor > 30)
            state.decay_limit = 30;
          else
            state.decay_limit = 0x123 / (int)g_shield_decay_divisor;
          if (state.decay_limit < 1) {
            state.bounded_decay = 1;
          } else {
            if (0x123 / (int)g_shield_decay_divisor > 30)
              state.maximum_decay = 30;
            else
              state.maximum_decay = 0x123 / (int)g_shield_decay_divisor;
            state.bounded_decay = state.maximum_decay;
          }

          state.damage_amount = 35 - state.bounded_decay;
          state.absorbed_damage = (int)(util_random_below(state.damage_amount) + util_random_below(state.damage_amount) +
                                       util_random_below(state.damage_amount)) / 3;
          hit_power -= state.absorbed_damage;
          if (hit_power <= 0)
            break;

          state.damaged_unit = (DamageSection *)units_pick_random_target(state.units);
          if (state.damaged_unit) {
            state.damage_amount = (int)(((int)(util_random_below(state.damaged_unit->damage_capacity) +
                util_random_below(state.damaged_unit->damage_capacity) + util_random_below(state.damaged_unit->damage_capacity)) / 3) * (double)((int)((double)hit_power / (state.damaged_unit->damage_absorption * 2)) >> 1));
            if (state.damage_amount < state.damaged_unit->minimum_damage)
              state.damage_amount = state.damaged_unit->minimum_damage;
            if (state.damage_amount > state.damaged_unit->damage_capacity)
              state.damage_amount = state.damaged_unit->damage_capacity;
            crt_sprintf(state.message, "Unit %s damaged", state.damaged_unit->name);
            scanner_add_message(g_scanner_channel, state.message);
            camera_request((int)shield_engineering->ship, 3, state.ship->camera_flags | 0x8000);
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
              damage_play_unit_alert((int)state.damaged_unit);
          }
          lists_free(state.units, 0);
          state.units = 0;
        }
        state.unit_group++;
      } while (hit_power > 0 && state.unit_group < 4);
      if (hit_power > 0)
        damage_roll_system_failures(engineering_address, 1);
      ai_ship_reports((int)state.ship);
    }
    }
  }
}
#undef shield_engineering
#undef shield_scanner_deadlines

/** @brief Apply a photon torpedo hit to a ship shield, handling repulsion, penetration, and deck/unit damage.
 *  @note [asm] DOS VA 0x6def7, 1659 bytes. */
void damage_apply_torpedo_hit(int ship_ptr, int shield_num, undefined4 unused_arg)
{
  char msg_buf[80];
  uint unit_idx;
  int found_shields;
  uint shield_idx;
  int shield_unit;
  int hit_unit;
  int unused_14;
  int concussed_unit;
  Menu *slot_list;
  int ship_obj;
  signed char is_player;

  shield_unit = 0;
  shield_idx = 0;
  found_shields = 0;
  hit_unit = 0;
  unused_14 = 0;
  concussed_unit = 0;
  slot_list = (Menu *)0x0;
  is_player = 0;
  ship_obj = *(int *)(ship_ptr + 0x4c);
  if ((*(int *)(ship_obj + 0x15) >> 0x18) == 2) {
    sound_cue_play(0x12, 1);
    is_player = 1;
  }
  g_scanner_channel = *(int *)(ship_obj + 0x1c);
  found_shields = 0;
  for (unit_idx = 0; unit_idx < *(uint *)(ship_ptr + 0x24); unit_idx++) {
    if (*(int *)(*(int *)(ship_ptr + 0x20) + unit_idx * 0x9c + 0x20) == 7) {
      if (found_shields == shield_num) {
        shield_unit = *(int *)(ship_ptr + 0x20) + unit_idx * 0x9c;
        shield_idx = unit_idx;
        break;
      }
      found_shields++;
    }
  }
  if (shield_unit == 0) {
    return;
  }
  if (*(int *)(shield_unit + 0x30) < 0x14) {
    int roll;
    if (*(int *)(&g_unit_damage_deadlines + g_scanner_channel * 4) < (int)g_game_clock) {
      crt_sprintf(msg_buf, "Photon torpedo penetrated %s\n", shield_unit);
      scanner_add_message(g_scanner_channel, msg_buf);
      *(uint *)(&g_unit_damage_deadlines + g_scanner_channel * 4) = g_game_clock + 0x246;
    }
    roll = util_random_below(100);
    if (*(int *)(shield_unit + 0x70) * 2 < *(int *)(shield_unit + 0x60)) {
      roll += 0x19;
    }
    if (*(int *)(ship_obj + 0x11c) != 0) {
      fx_apply_damage_texture(ship_obj, util_random_below(**(int **)(ship_obj + 0x11c) - 1));
    }
    if (is_player) {
      if (*(volatile int *)&g_game_clock & 1) {
        units_control_audio("hullhit1.mac", 2, 8, 1, shiploop_get_dat_102ac4());
      } else {
        units_control_audio("hullhit2.mac", 2, 8, 1, shiploop_get_dat_102ac4());
      }
    }
    int deck_group;
    if (*(int *)(shield_unit + 0x60) >= *(int *)(shield_unit + 0x70) - 5 &&
        ((0.0f < *(float *)(ship_obj + 0x194)) ? *(float *)(ship_obj + 0x194) : -*(float *)(ship_obj + 0x194)) < 1.0) {
      if (roll < 0x32) {
        camera_request(ship_obj, 2, *(uint *)(ship_obj + 200) | 0x40000);
        fx_ship_destroyed(ship_obj);
        ai_ship_reports(ship_obj);
        return;
      }
    } else if (roll < 0x19) {
      deck_group = 0;
      crt_sprintf(msg_buf, "Photon penetration of deck %d.", util_random_below(8));
      scanner_add_message(g_scanner_channel, msg_buf);
      slot_list = (Menu *)units_filter_by_zone(*(undefined4 *)(shield_idx * 4 + ship_ptr + 0x28), deck_group);
      concussed_unit = damage_unit_concussion(slot_list);
      if (concussed_unit != 0 && is_player) {
        damage_play_unit_alert(concussed_unit);
      }
    } else if (roll < 0x32) {
      deck_group = 1;
      crt_sprintf(msg_buf, "Photon penetration of deck %d.", util_random_below(8) + 8);
      scanner_add_message(g_scanner_channel, msg_buf);
      slot_list = (Menu *)units_filter_by_zone(*(undefined4 *)(shield_idx * 4 + ship_ptr + 0x28), 0);
      concussed_unit = damage_unit_concussion(slot_list);
      if (concussed_unit != 0 && is_player) {
        damage_play_unit_alert(concussed_unit);
      }
      slot_list = (Menu *)units_filter_by_zone(*(undefined4 *)(shield_idx * 4 + ship_ptr + 0x28), deck_group);
      concussed_unit = damage_unit_concussion(slot_list);
      if (concussed_unit != 0 && is_player) {
        damage_play_unit_alert(concussed_unit);
      }
    } else if (roll < 0x4b) {
      deck_group = 2;
      crt_sprintf(msg_buf, "Photon penetration of deck %d.", util_random_below(8) + 0x10);
      scanner_add_message(g_scanner_channel, msg_buf);
      slot_list = (Menu *)units_filter_by_zone(*(undefined4 *)(shield_idx * 4 + ship_ptr + 0x28), deck_group);
      concussed_unit = damage_unit_concussion(slot_list);
      if (concussed_unit != 0 && is_player) {
        damage_play_unit_alert(concussed_unit);
      }
    } else if (roll > 0x4b) {
      scanner_add_message(g_scanner_channel, "Photon penetration of ship core.");
      damage_roll_system_failures(ship_ptr, 0);
    }
    slot_list = (Menu *)units_filter_by_zone(*(undefined4 *)(shield_idx * 4 + ship_ptr + 0x28), deck_group);
    if (slot_list == (Menu *)0x0) {
      ai_ship_reports(ship_obj);
      return;
    }
    hit_unit = units_pick_random_target(slot_list);
    if (hit_unit == 0) {
      ai_ship_reports(ship_obj);
      return;
    }
    roll = util_random_below(100);
    if (roll < 0x14) {
      scanner_add_message(g_scanner_channel, "Weapon blast was ineffective.");
      ai_ship_reports(ship_obj);
      return;
    }
    if (roll < 0x3c) {
      *(undefined4 *)(hit_unit + 0x60) = *(undefined4 *)(hit_unit + 0x70);
      *(undefined4 *)(hit_unit + 0x30) = 0;
    } else {
      *(int *)(hit_unit + 0x60) += (int)(util_random_below(*(undefined4 *)(hit_unit + 0x70)) +
                                         util_random_below(*(undefined4 *)(hit_unit + 0x70)) +
                                         util_random_below(*(undefined4 *)(hit_unit + 0x70))) / 3;
      *(undefined4 *)(hit_unit + 0x30) = 0;
    }
    crt_sprintf(msg_buf, "Unit %s damaged by photon blast.", hit_unit);
    scanner_add_message(g_scanner_channel, msg_buf);
    camera_request(ship_obj, 3, *(uint *)(ship_obj + 200) | 0x8000);
  } else {
    *(int *)(shield_unit + 0x30) -= 0x19;
    if (*(int *)(&g_unit_damage_deadlines + g_scanner_channel * 4) < (int)g_game_clock) {
      crt_sprintf(msg_buf, "Photon torpedo repelled by %s\n", shield_unit, *(undefined4 *)(shield_unit + 0x30));
      scanner_add_message(g_scanner_channel, msg_buf);
      *(uint *)(&g_unit_damage_deadlines + g_scanner_channel * 4) = g_game_clock + 0x246;
    }
    if (is_player) {
      if (*(volatile int *)&g_game_clock & 1) {
        sound_cue_play(0x31, 0);
      } else {
        sound_cue_play(0x7e, 0);
      }
    }
  }
  ai_ship_reports(ship_obj);
}

/** @brief Apply concussion damage to a secondary unit from a torpedo blast.
 *  @note [asm] DOS VA 0x6e572, 222 bytes. */
int damage_unit_concussion(Menu *slot)
{
  int unit;
  int amount;
  char msg_buf[80];

  unit = units_pick_random_target(slot);
  if (unit == 0 || *(int *)(unit + 0x20) == 10) {
    return 0;
  }
  amount = *(int *)(unit + 0x6c);
  amount += util_random_below(amount);
  *(int *)(unit + 0x60) += amount;
  *(undefined4 *)(unit + 0x30) = 0;
  if (*(int *)(unit + 0x88) != 0) {
    **(undefined4 **)(unit + 0x88) = 0;
    *(undefined4 *)(*(int *)(unit + 0x88) + 4) = 0;
  }
  crt_sprintf(msg_buf, "Unit %s damaged by concussion.", unit);
  scanner_add_message(g_scanner_channel, msg_buf);
  if (*(int *)(unit + 0x60) > *(int *)(unit + 0x70)) {
    *(undefined4 *)(unit + 0x60) = *(undefined4 *)(unit + 0x70);
  }
  return unit;
}

/** @brief Roll for catastrophic system failures (shields, phasers, all systems, reactors, or destruction).
 *  @note Mac TrekGame.ppc: 0x123004.
 *  @note [asm] DOS VA 0x6e650, 1617 bytes. */
void damage_roll_system_failures(int ship_ptr, int check_fps)
{
  int ship_obj;
  int unit;
  uint unit_idx;
  bool is_player = false;

  ship_obj = *(int *)(ship_ptr + 0x4c);
  if (ship_ptr == g_player_ship) {
    is_player = true;
  }
  if (check_fps != 0) {
    int fps = 0x123 / *(int *)&g_shield_decay_divisor;
    fps = (fps < 1) ? 1 : fps;
    fps = (fps > 0x1e) ? 0x1e : fps;
    if ((int)util_random_below(0x1e) > 0x28 - fps) {
      return;
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_add_message(g_scanner_channel, "Shields temporarily offline");
    camera_request(*(undefined4 *)(ship_ptr + 0x4c), 3, *(uint *)(ship_obj + 200) | 0x8000);
    if (is_player) {
      sound_cue_play(0x32, 0);
    } else {
      sound_cue_play(0x37, 0);
    }
    for (unit_idx = 0; unit_idx < *(uint *)(ship_ptr + 0x24); unit_idx++) {
      unit = *(int *)(ship_ptr + 0x20) + unit_idx * 0x9c;
      if (*(int *)(unit + 0x20) == 7) {
        *(undefined4 *)(unit + 0x30) = 0;
        *(undefined4 *)(unit + 0x34) = 0;
        if (util_random_below(8) == 3) {
          *(uint *)(unit + 0x60) = util_random_below(*(undefined4 *)(unit + 0x70));
        }
        if (*(int *)(unit + 0x88) != 0) {
          **(undefined4 **)(unit + 0x88) = 0;
          *(undefined4 *)(*(int *)(unit + 0x88) + 4) = 0;
        }
      }
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_add_message(g_scanner_channel, "Phasers offline");
    for (unit_idx = 0; unit_idx < *(uint *)(ship_ptr + 0x24); unit_idx++) {
      unit = *(int *)(ship_ptr + 0x20) + unit_idx * 0x9c;
      if (*(int *)(unit + 0x20) == 1) {
        *(undefined4 *)(unit + 0x30) = 0;
        *(undefined4 *)(unit + 0x34) = 0;
        *(undefined4 *)(unit + 0x60) = *(undefined4 *)(unit + 0x70);
        if (*(int *)(ship_obj + 0x11c) != 0) {
          fx_apply_damage_texture(ship_obj, util_random_below(**(int **)(ship_obj + 0x11c) - 1));
        }
        if (*(int *)(unit + 0x88) != 0) {
          **(undefined4 **)(unit + 0x88) = 0;
          *(undefined4 *)(*(int *)(unit + 0x88) + 4) = 0;
        }
      }
    }
    if (is_player) {
      sound_cue_queue(0x29, 0);
    }
  }
  if ((int)util_random_below(100) < 0xf) {
    scanner_add_message(g_scanner_channel, "All major systems offline");
    camera_request(*(undefined4 *)(ship_ptr + 0x4c), 3, *(uint *)(ship_obj + 200) | 0x8000);
    if (is_player) {
      sound_cue_play(0x33, 1);
      sound_cue_queue(0x34, 1);
    } else {
      sound_cue_play(0x36, 0);
    }
    for (unit_idx = 0; unit_idx < *(uint *)(ship_ptr + 0x24); unit_idx++) {
      unit = *(int *)(ship_ptr + 0x20) + unit_idx * 0x9c;
      if (*(int *)(ship_obj + 0x11c) != 0) {
        fx_apply_damage_texture(ship_obj, util_random_below(**(int **)(ship_obj + 0x11c) - 1));
        fx_apply_damage_texture(ship_obj, util_random_below(**(int **)(ship_obj + 0x11c) - 1));
      }
      if (*(int *)(unit + 0x20) != 0xd && *(int *)(unit + 0x20) != 6 &&
          *(int *)(unit + 0x20) != 5 && *(int *)(unit + 0x20) != 3 &&
          *(int *)(unit + 0x20) != 10 && *(int *)(unit + 0x20) != 4) {
        *(undefined4 *)(unit + 0x30) = 0;
        *(undefined4 *)(unit + 0x34) = 0;
        *(undefined4 *)(unit + 0x60) = *(undefined4 *)(unit + 0x70);
        if (*(int *)(unit + 0x88) != 0) {
          **(undefined4 **)(unit + 0x88) = 0;
          *(undefined4 *)(*(int *)(unit + 0x88) + 4) = 0;
        }
      } else {
        *(undefined4 *)(unit + 0x30) = 0;
        *(undefined4 *)(unit + 0x34) = 0;
        *(uint *)(unit + 0x60) = util_random_below(*(int *)(unit + 0x70) >> 1);
        if (*(int *)(unit + 0x88) != 0) {
          **(undefined4 **)(unit + 0x88) = 0;
          *(undefined4 *)(*(int *)(unit + 0x88) + 4) = 0;
        }
      }
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_add_message(g_scanner_channel, "Warp reactor down");
    camera_request(*(undefined4 *)(ship_ptr + 0x4c), 3, *(uint *)(ship_obj + 200) | 0x8000);
    if (*(int *)(ship_ptr + 0x50) == 2) {
      unit = *(int *)(ship_ptr + 0x20) + 0x14b8;
    } else {
      unit = *(int *)(ship_ptr + 0x20) + 0xb94;
    }
    *(undefined4 *)(unit + 0x30) = 0;
    *(undefined4 *)(unit + 0x34) = 0;
    *(undefined4 *)(unit + 0x60) = *(undefined4 *)(unit + 0x70);
    if (is_player) {
      sound_cue_play(0x49, 0);
    }
    if (*(int *)(unit + 0x88) != 0) {
      **(undefined4 **)(unit + 0x88) = 0;
      *(undefined4 *)(*(int *)(unit + 0x88) + 4) = 0;
    }
  }
  if ((int)util_random_below(100) < 0x14) {
    scanner_add_message(g_scanner_channel, "Fusion reactor down");
    camera_request(*(undefined4 *)(ship_ptr + 0x4c), 3, *(uint *)(ship_obj + 200) | 0x8000);
    if (*(int *)(ship_ptr + 0x50) == 2) {
      unit = *(int *)(ship_ptr + 0x20) + 0x141c;
    } else {
      unit = *(int *)(ship_ptr + 0x20) + 0xaf8;
    }
    *(undefined4 *)(unit + 0x30) = 0;
    *(undefined4 *)(unit + 0x34) = 0;
    *(undefined4 *)(unit + 0x60) = *(undefined4 *)(unit + 0x70);
    if (is_player) {
      sound_cue_play(0x49, 0);
    }
    if (*(int *)(unit + 0x88) != 0) {
      **(undefined4 **)(unit + 0x88) = 0;
      *(undefined4 *)(*(int *)(unit + 0x88) + 4) = 0;
    }
  }
  if ((int)util_random_below(100) < 0xf) {
    camera_request(ship_obj, 2, *(uint *)(ship_obj + 200) | 0x40000);
    fx_ship_destroyed(ship_obj);
  }
  ai_ship_reports(ship_obj);
}

/** @brief Chance (percent) that a hit leaks through a shield with this much power; three scales by mode. */
int damage_leak_chance(unsigned int mode, int value)
{
  float r;
  float v = (float)value;
  switch (mode) {
  case 0:
    r = (80.0 - v) * 0.3125;
    r = r + 25.0f;
    break;
  case 1:
    r = (80.0 - v) * 0.15625;
    r = r + 12.5f;
    break;
  case 2:
    r = (80.0 - v) * 0.078125;
    break;
  }
  return (int)r;
}

/** @brief Apply a damage modification command to all units of a ship system type (or wildcard 0x100e).
 *  @note [asm] DOS VA 0x6ed42, 481 bytes. */
void damage_modify_system(int ship_ptr, int system_type, int cmd)
{
  uint unit_idx;
  char *units;

  if (ship_ptr == 0) {
    ship_ptr = g_player_ship;
  }
  units = *(char **)(ship_ptr + 0x20);
  if ((system_type > 0 && system_type < 0xe) || system_type == 0x100e) {
    if ((cmd & 0xf00) != 0) {
      for (unit_idx = 0; unit_idx < 0x23; unit_idx++) {
        if (*(int *)(unit_idx * 0x9c + units + 0x20) == system_type || system_type == 0x100e) {
          *(int *)(unit_idx * 0x9c + units + 0x60) = cmd & 0xff;
          *(int *)(unit_idx * 0x9c + units + 0x30) = 0;
        }
      }
    } else {
      for (unit_idx = 0; unit_idx < 0x23; unit_idx++) {
        if (*(int *)(unit_idx * 0x9c + units + 0x20) == system_type || system_type == 0x100e) {
          *(int *)(unit_idx * 0x9c + units + 0x30) = 0;
          switch (cmd) {
          case 1:
            *(int *)(unit_idx * 0x9c + units + 0x60) = 0;
            break;
          case 2:
            *(int *)(unit_idx * 0x9c + units + 0x60) = *(int *)(unit_idx * 0x9c + units + 0x70);
            break;
          case 3:
            *(int *)(unit_idx * 0x9c + units + 0x60) += (int)((float)*(int *)(unit_idx * 0x9c + units + 0x70) * 3.0f);
            break;
          case 4:
            *(int *)(unit_idx * 0x9c + units + 0x60) -= (int)((float)*(int *)(unit_idx * 0x9c + units + 0x70) * 3.0f);
            break;
          }
        }
      }
    }
  } else {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n",
               "Unknown ship system.",
               "..\\engineer\\damage.cpp", 0x45a);
  }
}

/** @brief Compute average damage across all ship units of a given system type.
 *  @note [asm] DOS VA 0x6ef23, 201 bytes. */
int damage_get_system_average(int ship_ptr, int system_type)
{
  uint unit_idx;
  int units;
  int match_count;
  int damage_sum;
  int avg_damage;

  match_count = 0;
  damage_sum = 0;
  avg_damage = 0;
  if (ship_ptr == 0) {
    ship_ptr = g_player_ship;
  }
  units = *(int *)(ship_ptr + 0x20);
  if (system_type == 0x100e) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n",
               "Cannot perform DamageGetSystem using wildcard system.\n",
               "..\\engineer\\damage.cpp", 0x477);
  }
  for (unit_idx = 0; unit_idx < *(uint *)(ship_ptr + 0x24); unit_idx++) {
    if (*(int *)(unit_idx * 0x9c + units + 0x20) == system_type) {
      match_count++;
      damage_sum += *(int *)(unit_idx * 0x9c + units + 0x60);
    }
  }
  if (match_count != 0) {
    avg_damage = damage_sum / match_count;
  }
  return avg_damage;
}

/** @brief Apply debug or scripted damage modification command to a ship unit.
 *  @note [asm] DOS VA 0x6efec, 269 bytes. */
void damage_apply_command(int ship_ptr, int unit_idx, int cmd)
{
  char *units;
  char *unit;

  if (ship_ptr == 0) {
    ship_ptr = g_player_ship;
  }
  units = *(char **)(ship_ptr + 0x20);
  unit = units + unit_idx * 0x9c;
  if (unit_idx > -1 && unit_idx < *(int *)(ship_ptr + 0x24)) {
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

/** @brief Return the current damage value of a specific unit index on a ship.
 *  @note [asm] DOS VA 0x6f0f9, 120 bytes. */
undefined4 damage_get_unit_damage(int ship_ptr, int unit_idx)
{
  char *units;

  if (ship_ptr == 0) {
    ship_ptr = g_player_ship;
  }
  units = *(char **)(ship_ptr + 0x20);
  if (unit_idx > -1 && unit_idx < *(int *)(ship_ptr + 0x24)) {
    return *(undefined4 *)(unit_idx * 0x9c + units + 0x60);
  }
  mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n",
             "Invalid unit id for GetUnitDamage()\n",
             "..\\engineer\\damage.cpp", 0x4c2);
  return 0;
}

/** @brief Returns a list of the ship's damaged units; ship 0 is the player's.
 *  @note DOS VA 0x6f171, 128 bytes. */
Menu * damage_list_damaged_units(int param_1)

{
  int iVar1;
  Menu *pMStack_18;
  uint uStack_14;
  
  pMStack_18 = (Menu *)0x0;
  if (param_1 == 0) {
    param_1 = g_player_ship;
  }
  iVar1 = *(int *)(param_1 + 0x20);
  for (uStack_14 = 0; uStack_14 < *(uint *)(param_1 + 0x24); uStack_14++) {
    if (*(int *)(uStack_14 * 0x9c + iVar1 + 0x60) != 0) {
      pMStack_18 = (Menu *)Menu::lists_push_front(pMStack_18,uStack_14 * 0x9c + iVar1);
    }
  }
  return pMStack_18;
}

/** @brief Returns the unit's current power as a percentage of its maximum. */
int damage_unit_power_percent(int unit)
{
  return (int)((double)*(int *)(unit + 0x30) / (double)*(int *)(unit + 0x38) * 100.0);
}

#define DMG_MAX(a, b) ((a) > (b) ? (a) : (b))
#define DMG_MIN(a, b) ((a) < (b) ? (a) : (b))

/** @brief Compute overall impulse/propulsion efficiency rating (0..100) for a ship.
 *  @note Mac TrekGame.ppc: 0x1239d0.
 *  @note [asm] DOS VA 0x6f223, 576 bytes. */
int damage_propulsion_rating(int ship_ptr)
{
  int reactor_a;
  int reactor_b;
  int engine_a;
  int engine_b;
  int engine_c;
  int control_a;
  int control_b;
  int base_rating;
  int aux_rating;

  if (ship_ptr == 0) {
    ship_ptr = g_player_ship;
  }
  if (ship_ptr == g_player_ship) {
    reactor_a = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x14b8);
    reactor_a += (reactor_a >> 2) + (reactor_a >> 3);
    control_a = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x1074);
    control_b = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x1110);
    reactor_b = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x141c);
    reactor_b += (reactor_b >> 2) + (reactor_b >> 3);
    engine_a = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x11ac);
    engine_b = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x1248);
    engine_c = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x12e4);
  } else {
    engine_a = engine_b = engine_c = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x9c0);
    control_a = control_b = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x924);
    reactor_b = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0xaf8);
    reactor_a = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0xb94);
  }
  base_rating = ((control_a + control_b >> 1) * reactor_a) / 100;
  base_rating = DMG_MIN(base_rating, 100);
  if (base_rating == 0) {
    return 0;
  }
  aux_rating = (DMG_MAX(DMG_MAX(engine_a, engine_b), engine_c) * reactor_b) / 100;
  aux_rating = DMG_MIN(aux_rating, 100);
  return (base_rating + (base_rating + base_rating) + (base_rating >> 1) + (aux_rating >> 1)) >> 2;
}

/** @brief Compute weighted shield generator efficiency rating for a ship.
 *  @note Mac TrekGame.ppc: 0x123bb8.
 *  @note [asm] DOS VA 0x6f463, 165 bytes. */
int damage_shield_rating(int ship_ptr)
{
  int rating;

  if (ship_ptr == 0) {
    ship_ptr = g_player_ship;
  }
  rating = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x57c);
  rating <<= 2;
  rating += damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x4e0);
  rating += damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x618);
  rating += damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x6b4);
  rating += damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0x750);
  rating >>= 3;
  return rating;
}

/** @brief Compute maximum efficiency across the three primary sensor/bridge units.
 *  @note Mac TrekGame.ppc: 0x123c54.
 *  @note [asm] DOS VA 0x6f508, 177 bytes. */
int damage_best_computer_core(int ship_ptr)
{
  int u_a;
  int u_b;
  int u_c;

  if (ship_ptr == 0) {
    ship_ptr = g_player_ship;
  }
  u_a = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0xea0);
  u_b = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0xf3c);
  u_c = damage_unit_power_percent(*(int *)(ship_ptr + 0x20) + 0xfd8);
  return DMG_MAX(DMG_MAX(u_a, u_b), u_c);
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

/** @brief Play the spoken damage alert voice cue for a damaged ship system unit.
 *  @note Mac TrekGame.ppc: 0x123d10.
 *  @note [asm] DOS VA 0x6f793, 318 bytes. */
void damage_play_unit_alert(int unit_ptr)
{
  if (unit_ptr != 0) {
    switch (*(undefined4 *)(unit_ptr + 0x20)) {
    case 1:
      sound_cue_play(0x47, 0);
      break;
    case 2:
      sound_cue_play(0x2f, 0);
      break;
    case 3:
      sound_cue_play(0x2b, 0);
      break;
    case 4:
      sound_cue_play(0x30, 0);
      break;
    case 5:
      sound_cue_play(0x49, 0);
      break;
    case 6:
      sound_cue_play(0x49, 0);
      break;
    case 7:
      sound_cue_play(0x32, 0);
      break;
    case 0xb:
      sound_cue_play(0x2d, 0);
      break;
    case 0xc:
      sound_cue_play(0x47, 0);
      break;
    case 0xd:
      sound_cue_play(0x2a, 0);
      break;
    case 8:
      sound_cue_play(0x2e, 0);
      break;
    }
  }
}

/** @brief Returns the power of the first six units (the shields) as a percentage of their maximum.
 *  @note DOS VA 0x6f8d1, 206 bytes. */
int damage_shield_power_percent(int ship)
{
  int sys;
  int cur_total;
  int max_total;
  sys = *(int *)(ship + 0x20);
  cur_total = *(int *)(sys + 0x30);
  max_total = *(int *)(sys + 0x38);
  cur_total += *(int *)(sys + 0x33c);
  max_total += *(int *)(sys + 0x344);
  cur_total += *(int *)(sys + 0x2a0);
  max_total += *(int *)(sys + 0x2a8);
  cur_total += *(int *)(sys + 0xcc);
  max_total += *(int *)(sys + 0xd4);
  cur_total += *(int *)(sys + 0x204);
  max_total += *(int *)(sys + 0x20c);
  cur_total += *(int *)(sys + 0x168);
  max_total += *(int *)(sys + 0x170);
  if (cur_total == 0)
    return 0;
  return (int)((double)cur_total / (double)max_total * 100.0);
}

/** @brief Returns the power of units 17-19 (battery, fusion and antimatter reactor of an ordinary ship) as a percentage of their maximum.
 *  @note DOS VA 0x6f99f, 140 bytes. */
int damage_reactor_power_percent(int ship)
{
  int sys;
  int cur_total;
  int max_total;
  sys = *(int *)(ship + 0x20);
  cur_total = *(int *)(sys + 0xa8c);
  max_total = *(int *)(sys + 0xa94);
  cur_total += *(int *)(sys + 0xb28);
  max_total += *(int *)(sys + 0xb30);
  cur_total += *(int *)(sys + 0xbc4);
  max_total += *(int *)(sys + 0xbcc);
  if (cur_total == 0)
    return 0;
  return (int)((double)cur_total / (double)max_total * 100.0);
}
