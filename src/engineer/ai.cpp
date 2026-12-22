#define NOPROTO_object_perform_action
/** @file ai.cpp */

#define NOPROTO_ai_clear_hail
#define NOPROTO_ai_restore_combat_screen
#define NOPROTO_ai_handle_pending_screen

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "combat_env.h"
#include "space_env.h"
#include "draft_compat.h"
extern undefined4 g_engineering_env;  /**< DOS 0x1896a0 */
extern undefined1 g_hail_type;

#ifndef INT
/** A global read as a signed number. */
#define INT(global) (*(int *)&(global))
#endif
#pragma pack(1)
/** The hail state as a signed number, -1 = none. */
#define HAIL_STATE (*(signed char *)&g_hail_type)
/** The event a script is checked and run with. [asm] 0x770b2 */
struct AiScriptEvent {
  char kind;                        /* +0x00: 2 condition of a ship, 6 use */
  char field_0x1[3];
  int object;                       /* +0x04 */
  int source;                       /* +0x08 */
  int value;                        /* +0x0c */
  int target;                       /* +0x10 */
  int timer;                        /* +0x14 */
};
/** What the engineering model has already reported about a ship (ship units +0xc0). */
struct AiShipReport {
  int field_0x0[2];
  uint reported;                    /* +0x08: one bit per event */
  int field_0xc[10];
  int health;                       /* +0x34 */
};
/** The flags at +0x28 of a combat ship. */
struct AiShipFlags {
  uint low : 21;
  uint no_shields : 1;              /* +0x2a bit 5 */
  uint no_engines : 1;              /* +0x2a bit 6 */
  uint high : 9;
  AiShipFlags &shields_down(int down) { no_shields = down; return *this; }
  AiShipFlags &engines_down(int down) { no_engines = down; return *this; }
};
/** The ships of the running combat. */
struct SpaceShipList {
  uint count;
  uint field_0x4[3];
  int ships[8];                     /* +0x10 */
};
#pragma pack()


/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern undefined4 g_player_ship;  /**< DOS 0x1896a8 */

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern undefined4 g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern undefined1 g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern undefined1 g_space_resume_requested;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern undefined4 g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] (DOS 0x211580) */
extern undefined4 g_hail_conversation;  /**< DOS 0x211580 */

/** Target/selection id, 0xffffffff = none. [inf] (DOS 0x166430) */
extern undefined4 g_space_target_id;  /**< DOS 0x166430 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern undefined4 g_space_init_mode;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern undefined4 g_space_saved_block;  /**< DOS 0x210e94 */

/** Left of the menu layout rectangle. [inf] (DOS 0x16838c) */
extern undefined4 g_view_left;  /**< DOS 0x16838c */

/** Right of the menu layout rectangle. [inf] (DOS 0x168394) */
extern undefined4 g_view_right;  /**< DOS 0x168394 */

/** Top of the menu layout rectangle. [inf] (DOS 0x168390) */
extern undefined4 g_view_top;  /**< DOS 0x168390 */

/** Bottom of the menu layout rectangle. [inf] (DOS 0x168398) */
extern undefined4 g_view_bottom;  /**< DOS 0x168398 */

/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern undefined1 g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Dashboard text record drawn by ai_units_hold_power for the ship status report. [inf] (DOS 0x1657bc) */
extern undefined1 g_ai_all_units;  /**< DOS 0x1657bc */

/** Dashboard gauge A, drawn by ai_units_reduce_power with step 0.1 (0x3dcccccd). [inf] (DOS 0x1656d4) */
extern undefined1 g_ai_reserve_units;  /**< DOS 0x1656d4 */

/** Dashboard gauge B, drawn by ai_units_reduce_power with step 0.05. [inf] (DOS 0x1656f4) */
extern undefined1 g_ai_secondary_units;  /**< DOS 0x1656f4 */

/** Dashboard gauge C, drawn by ai_units_reduce_power with step 0.05. [inf] (DOS 0x165718) */
extern undefined1 g_ai_tertiary_units;  /**< DOS 0x165718 */

/** Dashboard meter A, drawn by ai_units_raise_power (full scale 1.0). [inf] (DOS 0x16576c) */
extern undefined1 g_ai_shield_units;  /**< DOS 0x16576c */

/** Dashboard meter B (full scale 1.0). [inf] (DOS 0x165730) */
extern undefined1 g_ai_weapon_units;  /**< DOS 0x165730 */

/** Dashboard meter C (full scale 1.0). [inf] (DOS 0x16579c) */
extern undefined1 g_ai_side_impulse_units;  /**< DOS 0x16579c */

/** Dashboard meter D (full scale 1.0). [inf] (DOS 0x165748) */
extern undefined1 g_ai_sensor_phaser_units;  /**< DOS 0x165748 */

/** Dashboard meter E (full scale 1.0). [inf] (DOS 0x1657ac) */
extern undefined1 g_ai_computer_warp_units;  /**< DOS 0x1657ac */

/** Dashboard meter F (full scale 0.8, 0x3f4ccccd). [inf] (DOS 0x16575c) */
extern undefined1 g_ai_auxiliary_units;  /**< DOS 0x16575c */

/** Hail state byte; 0xff = none (ai_clear_hail/76ca6 reset it). [inf] (DOS 0x211584) */
extern undefined1 g_hail_type;  /**< DOS 0x211584 */

/** Hail target id; 0xffffffff = none. [inf] (DOS 0x21157c) */
extern undefined4 g_hail_target_id;  /**< DOS 0x21157c */
void ai_clear_hail(void);
unsigned object_perform_action(Object *target, char action, int actor, int tool, int x, int y);
void ai_restore_combat_screen(void);

int crt_sprintf(...);
int angle_atan2(...);
int vec_distance(...);
int vec_length(...);
int euler_to_matrix(...);
int euler_to_matrix_zxy(...);
int vec_mul_matrix(...);
undefined1 ai_handle_pending_screen(void);

/** @brief Works out a ship's condition; an enemy that cannot flee starts its self-destruct when it falls below 20%. */
void ai_update_ship_condition(int units)
{
  int ship;
  AiShipReport *report;
  int health;

  char is_player = 0;
  if (units != 0) {
    report = (AiShipReport *)(units + 0xc0);
    if (units == INT(g_player_ship)) {
      is_player = 1;
    }
    ship = *(int *)(units + 0x4c);
    if (ship == 0) {
      mono_print("%s\n","Entity pointer within system is null.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\ai.cpp",0x1a2);
      sttng_fatal_error(0,"Entity pointer within system is null.",config_error_exit_code());
    }
    if (is_player) {
      health = ship_status_report(units,1);
    }
    else {
      health = ai_enemy_condition(units);
    }
    if (!is_player && *(float *)(ship + 0x1a8) == 0.0f) {
      if (health < 0x14 && *(int *)(ship + 0x7a8) == 0) {
        if (*(int *)(ship + 0x7c4) == 0) {
          scanner_add_message(*(undefined4 *)(ship + 0x1c),"Engaging self-destruct mechanism.");
          *(int *)(ship + 0x7a8) = INT(g_game_clock) + 0x16bc;
          audio_cue_schedule(0x80,0x246,1);
          audio_cue_schedule(0x80,0x5af,1);
        }
      }
    }
    *(int *)(ship + 0x44) = health;
    report->health = health;
  }
}

/** @brief Returns the condition of an enemy ship in percent.
 *  @note DOS VA 0x75c38, 294 bytes. */
int ai_enemy_condition(int units)
{
  int shields;
  int weapons;
  int engines;
  int hull;
  int health;
  int ship;

  ship = *(int *)(units + 0x4c);
  shields = damage_shield_power_percent(units);
  weapons = damage_reactor_power_percent(units);
  engines = ship_units08_11_percent(units);
  hull = ship_units15_16_percent(units);
  shields > 0 ? (((AiShipFlags *)(ship + 0x28))->no_shields = 0, *((AiShipFlags *)(ship + 0x28))) : (((AiShipFlags *)(ship + 0x28))->no_shields = 1, *((AiShipFlags *)(ship + 0x28)));
  engines > 0 ? (((AiShipFlags *)(ship + 0x28))->no_engines = 0, *((AiShipFlags *)(ship + 0x28))) : (((AiShipFlags *)(ship + 0x28))->no_engines = 1, *((AiShipFlags *)(ship + 0x28)));
  if ((char)texture_ship_is_cloaked(ship)) {
    *(byte *)(ship + 0x2b) |= 2;
  }
  else {
    *(byte *)(ship + 0x2b) &= 0xfd;
  }
  if (weapons != 0 && hull != 0) {
    *(byte *)(ship + 0x2a) &= 0xef;
  }
  else {
    *(byte *)(ship + 0x2a) |= 0x10;
  }
  health = shields * 2;
  health += weapons * 3;
  health += engines;
  health += hull * 2;
  mono_print("enemy hps: %d\n",health >> 3);
  return health >> 3;
}

/** Readiness calculations and display targets for one ship status update. */
struct ShipStatusFrame {
  int second_indicator;
  int first_indicator;
  int score_ceiling;
  int score_floor;
  int display_band;
  int adjusted_power;
  int adjusted_balance;
  int weapon_flags;
  int shield_flags;
  int propulsion;
  int weapon;
  int power;
  int shield;
  int reactor_balance;
  int second_reactor;
  int first_reactor;
  int ship;
  int reactor_status;
  int subsystem_status;
  int dashboard;
};

extern const double readiness_percent;        /* DOS 0xf8e94 */
extern const double readiness_display_scale;  /* DOS 0xf8e9c */
extern const double first_indicator_minimum;  /* DOS 0xf8ea4 */
extern const double second_indicator_minimum; /* DOS 0xf8eac */
typedef void (*ReadinessDisplayUpdate)(int dashboard);
extern ReadinessDisplayUpdate display_status_bands[]; /* DOS 0x1656a8 */

/** Computes overall ship readiness and refreshes the damage and engineering display state.
 *  @note DOS VA 0x75d5e, 1250 bytes.
 */
int ship_status_report(int systems, char update_display)
{
  ShipStatusFrame frame;

  frame.dashboard = *(int *)(systems + 0x20);
  frame.subsystem_status = systems + 0x58;
  frame.reactor_status = systems + 0xc0;
  frame.ship = *(int *)(systems + 0x4c);
  frame.first_reactor = (int)((double)*(int *)(frame.reactor_status + 0x1c) /
                            (double)*(int *)(frame.reactor_status + 0x20) * readiness_percent);
  frame.second_reactor = (int)((double)*(int *)(frame.reactor_status + 0x24) /
                             (double)*(int *)(frame.reactor_status + 0x28) * readiness_percent);
  frame.reactor_balance = 50 - (frame.first_reactor >> 1) + (frame.second_reactor >> 1);
  *(int *)(frame.reactor_status + 0x2c) = frame.first_reactor;
  *(int *)(frame.reactor_status + 0x30) = frame.second_reactor;
  frame.shield = ship_shield_percent(systems);
  frame.power = ship_power_percent(systems);
  frame.weapon = ship_weapons_percent(systems);
  frame.propulsion = ship_engines_percent(systems);
  if (frame.ship != 0) {
    if (frame.shield > 0) {
      *(byte *)(frame.ship + 0x2a) &= 0xdf;
      frame.shield_flags = frame.ship + 0x28;
    }
    else {
      *(byte *)(frame.ship + 0x2a) |= 0x20;
      frame.shield_flags = frame.ship + 0x28;
    }
    if (frame.weapon > 0) {
      *(byte *)(frame.ship + 0x2a) &= 0xbf;
      frame.weapon_flags = frame.ship + 0x28;
    }
    else {
      *(byte *)(frame.ship + 0x2a) |= 0x40;
      frame.weapon_flags = frame.ship + 0x28;
    }
    if (!!(texture_ship_is_cloaked(frame.ship))) {
      *(byte *)(frame.ship + 0x2b) |= 2;
    }
    else {
      *(byte *)(frame.ship + 0x2b) &= 0xfd;
    }
    if (((frame.power != 0) && (frame.propulsion != 0))) {
      *(byte *)(frame.ship + 0x2a) &= 0xef;
    }
    else {
      *(byte *)(frame.ship + 0x2a) |= 0x10;
    }
  }
  if (*(int *)(frame.dashboard + 0x13b0) > 20 &&
      *(int *)(frame.dashboard + 0x144c) > 20 &&
      *(int *)(frame.dashboard + 0x14e8) > 20) {
    frame.reactor_balance += 35;
    if (frame.reactor_balance < 100)
      frame.adjusted_balance = frame.reactor_balance;
    else
      frame.adjusted_balance = 100;
    frame.reactor_balance = frame.adjusted_balance;
    frame.power += 35;
    if (frame.power < 100)
      frame.adjusted_power = frame.power;
    else
      frame.adjusted_power = 100;
    frame.power = frame.adjusted_power;
  }
  frame.display_band = frame.reactor_balance / 10;
  if (update_display) {
    if (frame.display_band < 0xb && frame.display_band >= 0) {
      display_status_bands[frame.display_band](frame.dashboard);
    }
  }
  if ((update_display) && (frame.power < 10)) {
    ai_units_hold_power(frame.dashboard,&g_ai_all_units);
    ai_units_reduce_power(frame.dashboard,&g_ai_reserve_units,0x3dcccccd);
    ai_units_reduce_power(frame.dashboard,&g_ai_secondary_units,0x3d4ccccd);
    if (frame.power == 0) {
      ai_units_reduce_power(frame.dashboard,&g_ai_tertiary_units,0x3d4ccccd);
    }
  }
  if (frame.shield < 10) {
    if (update_display) {
      ai_units_raise_power(frame.dashboard,&g_ai_shield_units,0x3f800000);
    }
    if ((frame.power < 5) && (*(int *)(frame.reactor_status + 0x30) < 5)) {
      if (*(int *)(frame.ship + 0x7d4) != 0 &&
          *(int *)(frame.ship + 0x7d4) < (int)g_game_clock) {
        if (frame.ship != 0) {
          fx_ship_destroyed(frame.ship);
        }
        else {
          g_space_mode = 0x1fe;
          g_reactor_warning_active = 1;
        }
      }
      else {
        *(int *)(frame.ship + 0x7d4) = g_game_clock + 0x16bc;
      }
    }
  }
  if ((update_display) && (frame.weapon < 10)) {
    ai_units_raise_power(frame.dashboard,&g_ai_weapon_units,0x3f800000);
  }
  frame.reactor_balance += frame.shield * 2;
  frame.reactor_balance += frame.power * 2;
  frame.reactor_balance += frame.weapon;
  frame.reactor_balance += frame.propulsion * 2;
  frame.reactor_balance >>= 3;
  if (frame.reactor_balance > 0)
    frame.score_floor = frame.reactor_balance;
  else
    frame.score_floor = 0;
  frame.reactor_balance = frame.score_floor;
  if (frame.reactor_balance < 100)
    frame.score_ceiling = frame.reactor_balance;
  else
    frame.score_ceiling = 100;
  frame.reactor_balance = frame.score_ceiling;
  // The indicators carry their full-scale value and the current display value.
  frame.first_indicator = frame.dashboard + 0x14b8;
  frame.second_indicator = frame.dashboard + 0x141c;
  if (update_display && frame.reactor_balance < 20) {
    if (frame.reactor_balance < 15) {
      ai_units_hold_power(frame.dashboard,&g_ai_all_units);
    }
    else if (!frame.first_indicator || !frame.second_indicator) {
      ai_units_hold_power(frame.dashboard,&g_ai_all_units);
    }
    if (!frame.first_indicator || !frame.second_indicator) {
      ai_units_reduce_power(frame.dashboard,&g_ai_reserve_units,0x3e800000);
    }
    *(int *)(frame.first_indicator + 0x98) = *(int *)(frame.first_indicator + 0x38);
    *(int *)(frame.second_indicator + 0x98) = *(int *)(frame.second_indicator + 0x38);
  }
  else {
    *(int *)(frame.first_indicator + 0x98) =
         (int)(*(int *)(frame.subsystem_status + 0x30) / readiness_display_scale *
               *(int *)(frame.first_indicator + 0x38));
    *(int *)(frame.second_indicator + 0x98) =
         (int)(*(int *)(frame.subsystem_status + 0x14) / readiness_display_scale *
               *(int *)(frame.second_indicator + 0x38));
  }
  if (update_display && *(int *)(frame.subsystem_status + 0x30) < 15) {
    *(int *)(frame.first_indicator + 0x98) =
         (int)(*(int *)(frame.first_indicator + 0x38) * first_indicator_minimum);
  }
  if (update_display && *(int *)(frame.subsystem_status + 0x14) < 15) {
    *(int *)(frame.second_indicator + 0x98) =
         (int)(*(int *)(frame.second_indicator + 0x38) * second_indicator_minimum);
  }
  mono_print("enterprise hps: %d\n",frame.reactor_balance);
  return frame.reactor_balance;
}

/** @brief Makes each unit's present power its commanded level.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x11e6d0.
 *  @note DOS VA 0x76240, 114 bytes. */
void ai_hold_current_power(SHIPUNIT *self)

{
  uint local_18;
  int local_14;
  
  local_14 = self->field32_0x20;
  for (local_18 = 0; local_18 < self->field33_0x24; local_18++) {
    *(undefined4 *)(local_18 * 0x9c + local_14 + 0x98) =
         *(undefined4 *)(local_18 * 0x9c + local_14 + 0x30);
    *(undefined4 *)(local_18 * 0x9c + local_14 + 0x90) =
         *(undefined4 *)(local_18 * 0x9c + local_14 + 0x30);
  }
  return;
}

/** @brief Automatic power, readiness 0-9%: cuts the reserve units, the power units and the weapon units to nothing.
 *  @note DOS VA 0x762b2, 86 bytes. */
void ai_power_policy_0(undefined4 param_1)

{
  ai_units_reduce_power(param_1,&g_ai_reserve_units,0x3f800000);
  ai_units_reduce_power(param_1,&g_ai_secondary_units,0x3f800000);
  ai_units_reduce_power(param_1,&g_ai_tertiary_units,0x3f800000);
  return;
}

/** @brief Automatic power, readiness 10-19%: cuts the reserve units by 100%, the drive and weapon units by 80% and the rest by 60%.
 *  @note DOS VA 0x76308, 86 bytes. */
void ai_power_policy_1(undefined4 param_1)

{
  ai_units_reduce_power(param_1,&g_ai_reserve_units,0x3f800000);
  ai_units_reduce_power(param_1,&g_ai_secondary_units,0x3f4ccccd);
  ai_units_reduce_power(param_1,&g_ai_tertiary_units,0x3f19999a);
  return;
}

/** @brief Automatic power, readiness 20-29%: cuts the reserve, drive and weapon units by 80%.
 *  @note DOS VA 0x7635e, 63 bytes. */
void ai_power_policy_2(undefined4 param_1)

{
  ai_units_reduce_power(param_1,&g_ai_reserve_units,0x3f4ccccd);
  ai_units_reduce_power(param_1,&g_ai_secondary_units,0x3f4ccccd);
  return;
}

/** @brief Automatic power, readiness 30-39%: full power to the shields and the main weapons.
 *  @note DOS VA 0x7639d, 63 bytes. */
void ai_power_policy_3(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_shield_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_weapon_units,0x3f800000);
  return;
}

/** @brief Automatic power, readiness 40-49%: full power to shields, weapons, impulse engines and secondary weapons.
 *  @note DOS VA 0x763dc, 109 bytes. */
void ai_power_policy_4(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_shield_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_side_impulse_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_weapon_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_sensor_phaser_units,0x3f800000);
  return;
}

/** @brief Automatic power, readiness 50-59%: full power to shields, weapons, impulse and warp engines.
 *  @note DOS VA 0x76449, 132 bytes. */
void ai_power_policy_5(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_shield_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_side_impulse_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_computer_warp_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_weapon_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_sensor_phaser_units,0x3f800000);
  return;
}

/** @brief Automatic power, readiness 60-69%: shields 80%, weapons 100%, impulse 70%, warp and secondary weapons 60%.
 *  @note DOS VA 0x764cd, 132 bytes. */
void ai_power_policy_6(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_shield_units,0x3f4ccccd);
  ai_units_raise_power(param_1,&g_ai_side_impulse_units,0x3f333333);
  ai_units_raise_power(param_1,&g_ai_computer_warp_units,0x3f19999a);
  ai_units_raise_power(param_1,&g_ai_weapon_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_sensor_phaser_units,0x3f19999a);
  return;
}

/** @brief Automatic power, readiness 70-79%: like policy 6 with full shields and the reserve units on.
 *  @note DOS VA 0x76551, 155 bytes. */
void ai_power_policy_7(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_shield_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_side_impulse_units,0x3f4ccccd);
  ai_units_raise_power(param_1,&g_ai_computer_warp_units,0x3f19999a);
  ai_units_raise_power(param_1,&g_ai_weapon_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_sensor_phaser_units,0x3f333333);
  ai_units_raise_power(param_1,&g_ai_reserve_units,0x3f800000);
  return;
}

/** @brief Automatic power, readiness 80-89%: nearly full power everywhere.
 *  @note DOS VA 0x765ec, 201 bytes. */
void ai_power_policy_8(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_shield_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_side_impulse_units,0x3f666666);
  ai_units_raise_power(param_1,&g_ai_computer_warp_units,0x3f4ccccd);
  ai_units_raise_power(param_1,&g_ai_weapon_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_sensor_phaser_units,0x3f666666);
  ai_units_raise_power(param_1,&g_ai_auxiliary_units,0x3f4ccccd);
  ai_units_raise_power(param_1,&g_ai_reserve_units,0x3f800000);
  ai_units_raise_power(param_1,&g_ai_secondary_units,0x3f666666);
  return;
}

/** @brief Automatic power, readiness 90-99%: full power to every unit.
 *  @note DOS VA 0x766b5, 40 bytes. */
void ai_power_policy_9(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_all_units,0x3f800000);
  return;
}

/** @brief Automatic power, readiness 100%: full power to every unit.
 *  @note DOS VA 0x766dd, 40 bytes. */
void ai_power_policy_10(undefined4 param_1)

{
  ai_units_raise_power(param_1,&g_ai_all_units,0x3f800000);
  return;
}

/** @brief Lowers the commanded power of the listed units by a fraction. The list holds unit indices and ends with 0x23.
 *  @note DOS VA 0x76705, 143 bytes. */
void ai_units_reduce_power(int base, int list, float f)
{
  int v;
  int u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = base + idx * 0x9c;
    *(int *)(u + 0x98) -= (int)(*(int *)(u + 0x98) * f);
    if (*(int *)(u + 0x98) > 0)
      v = *(int *)(u + 0x98);
    else
      v = 0;
    *(int *)(u + 0x98) = v;
  }
}

/** @brief Sets the commanded power of the listed units to a fraction of their maximum, never below the reserved level.
 *  @note DOS VA 0x76794, 147 bytes. */
void ai_units_raise_power(int base, int list, float f)
{
  int v;
  int u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = base + idx * 0x9c;
    *(int *)(u + 0x98) = (int)(*(int *)(u + 0x38) * f);
    if (*(int *)(u + 0x98) > *(int *)(u + 0x90))
      v = *(int *)(u + 0x98);
    else
      v = *(int *)(u + 0x90);
    *(int *)(u + 0x98) = v;
  }
}

/** @brief Sets the commanded power of the listed units to their current power, never below the reserved level.
 *  @note DOS VA 0x76827, 144 bytes. */
void ai_units_hold_power(int base, int list)
{
  int v;
  int u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = base + idx * 0x9c;
    *(int *)(u + 0x98) = (int)(double)*(int *)(u + 0x30);
    if (*(int *)(u + 0x98) > *(int *)(u + 0x90))
      v = *(int *)(u + 0x98);
    else
      v = *(int *)(u + 0x90);
    *(int *)(u + 0x98) = v;
  }
}

/** @brief Picks which battle report fits: compares the hull values of the ship and its opponent (5 even, 6-10 ahead or behind).
 *  @note Mac TrekGame.ppc: 0x11ed28.
 *  @note DOS VA 0x768b7, 183 bytes. */
undefined4 ai_battle_report_number(int param_1)
{
  int target;
  int own;
  int turn;

  if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
    target = *(int *)(param_1 + 0x44);
    own = *(int *)(*(int *)(param_1 + 0x548) + 0x44);
  }
  else {
    target = *(int *)(*(int *)&g_combat_state->field_0xc + 0x44);
    own = *(int *)(param_1 + 0x44);
  }
  turn = target - own;
  if (((turn > 0) ? turn : -turn) < 0x1d) {
    return 5;
  }
  if (turn > 0) {
    if (turn > 0x31) {
      return 10;
    }
    return 7;
  }
  if (turn < -0x31) {
    return 9;
  }
  return 6;
}

/** @brief Runs an object's use script, then handles any screen change it asked for.
 *  @note DOS VA 0x7696e, 63 bytes. */
void ai_use_object(Object *object)
{
  if (object != 0) if (object->useEntries != 0) {
    object_perform_action(object,0,0,-1,-1,-1);
  }
  ai_handle_pending_screen();
}

/** @brief Runs the ship object's n-th script entry once, and handles any screen change it asked for.
 *  @note DOS VA 0x769ad, 317 bytes. */
char ai_run_ship_script(int ship,int number)
{
  AiShipReport *report;
  int object;
  uint mask;
  int *entry;
  int *script;
  uint status;
  int count;

  char changed = 0;
  status = 0;
  count = 0;
  object = *(int *)(ship + 0xcc);
  report = (AiShipReport *)(*(int *)(ship + 0x564) + 0xc0);
  mask = 1 << number;
  if ((report->reported & mask) != 0) {
    return 0;
  }
  report->reported |= mask;
  for (entry = *(int **)(object + 0xd8); entry != 0; entry = (int *)entry[2]) {
    if (entry[0] != 0) {
      if (++count == number) {
        AiScriptEvent event;

        event.kind = 6;
        event.object = *(int *)(ship + 0xcc);
        event.source = -1;
        event.value = 0;
        event.target = -1;
        event.timer = -1;
        script = (int *)entry[0];
        if (script[0] != 0) {
          status |= result_check_condition(&event,script[0]);
          if ((status & 0xffff5fff) == 0) {
            screen_run_entry_results(&event,script[1]);
          }
        }
        else {
          screen_run_entry_results(&event,script[1]);
        }
        changed = ai_handle_pending_screen();
      }
    }
  }
  return changed;
}

/** @brief Repairs every unit of a ship and sets it to full power.
 *  @note DOS VA 0x76aea, 171 bytes. */
void ai_restore_ship_units(int param_1)

{
  int local_20;
  int local_1c;
  uint local_18;
  undefined4 local_14;
  
  local_20 = *(int *)(param_1 + 0x564);
  local_1c = *(int *)(local_20 + 0x20);
  for (local_18 = 0; local_18 < *(uint *)(local_20 + 0x24); local_18++) {
    local_14 = *(undefined4 *)(local_18 * 0x9c + local_1c + 0x38);
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x34) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x30) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x98) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x90) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x60) = 0;
  }
  return;
}

/** @brief Runs the scripts that a fighting ship owes: the first-damage one, then the one for the balance of the battle.
 *  @note Mac TrekGame.ppc: 0x11f000.
 *  @note DOS VA 0x76b95, 211 bytes. */
void ai_ship_reports(int param_1)

{
  undefined1 local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;

  if ((((param_1 != 0) && (*(int *)(param_1 + 0xcc) != 0)) && (*(int *)(*(int *)(param_1 + 0xcc) + 0x44) != 0)) && (*(int *)(param_1 + 0x564) != 0)) {
    local_28[0] = 6;
    local_24 = *(undefined4 *)(param_1 + 0xcc);
    local_20 = 0xffffffff;
    local_1c = 0;
    local_18 = 0xffffffff;
    local_14 = 0xffffffff;
    if (*(int * )(param_1 + 0x24) == 0) {
      if (0 < *(int * )(param_1 + 0x44) && *(int * )(param_1 + 0x44) < *(int * )(param_1 + 0x40)) {
        if (((*(signed char * )(*(int * )(*(int * )(param_1 + 0xcc) + 0x44) + 10) == (signed char)'\0'))) {
          ai_run_damaged_script(local_28);
        }
      }
    }
    ai_run_battle_script(param_1,ai_battle_report_number(param_1));
    ai_handle_pending_screen();
  }
  return;
}

/** @brief Clears the pending hail, its target and the viewscreen argument.
 *  @note Mac TrekGame.ppc: 0x11f104.
 *  @note DOS VA 0x76c68, 62 bytes. */
void ai_clear_hail(void)

{
  (*(undefined2 *)((char *)&g_hail_conversation + 0)) = 0xffff;
  g_hail_type = 0xff;
  g_hail_target_id = 0xffffffff;
  (*(undefined2 *)((char *)&g_hail_conversation + 2)) = 0xffff;
  g_viewscr_trigger_arg = 0xffffffff;
  return;
}

/** @brief Acts on the screen or hail that a script asked for during a battle; returns 1 when the viewscreen was shown. */
undefined1 ai_handle_pending_screen(void)
{
  char changed = 0;
  int i;

  if (g_vmstate->screen == 0xfe) if (g_vmstate->world == 0 || g_vmstate->world == 0x5f) {
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    INT(g_space_mode) = (int)g_vmstate->f_28 << 8 | 0xfe;
    g_reactor_warning_active = 1;
  }
  if (HAIL_STATE != -1) switch (g_hail_type) {
  case 7:
    if (((bool)(*(int *)(*(int *)&g_combat_state->field_0xc + 0x28) & 0x80)) ? 1 : 0) break;
    do {
      bridge_viewscreen_session(1,g_hail_target_id);
      if (g_vmstate->screen == 0xfe) if (g_vmstate->world == 0 || g_vmstate->world == 0x5f) {
        g_space_resume_requested = 0;
        anim_tactical_ai_disable();
        INT(g_space_mode) = (int)g_vmstate->f_28 << 8 | 0xfe;
        g_space_resume_requested = 1;
        g_reactor_warning_active = 1;
      }
    } while (HAIL_STATE == 7 && g_reactor_warning_active == 0);
    ai_restore_combat_screen();
    changed = 1;
    if (HAIL_STATE != 13) break;
  case 13:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    *(short *)&g_hail_conversation = -1;
    *(char *)&g_hail_type = -1;
    *(short *)((char *)&g_hail_conversation + 2) = -1;
    INT(g_hail_target_id) = -1;
    g_reactor_warning_active = 1;
    g_space_mode = 0;
    sounds_fade(2,2);
    cpputils_clear_screen(0);
    g_space_resume_requested = 1;
    break;
  case 8:
    sound_cue_play(0x5a,1);
    break;
  case 10:
    ai_clear_hail();
    break;
  case 11:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    INT(g_viewscr_trigger_arg) = *(short *)&g_hail_conversation;
    ai_clear_hail();
    break;
  case 12:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    ai_clear_hail();
    break;
  case 14:
    break;
  case 15:
    g_space_resume_requested = 0;
    anim_tactical_ai_enable();
    g_space_resume_requested = 1;
    g_ai_active = 1;
    ai_clear_hail();
    break;
  case 16:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    ai_clear_hail();
    for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
      if (*(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0x7c4) == 0) {
        *(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0x7c4) = INT(g_game_clock) + (3 - i) * 0x5af;
      }
    }
    break;
  default:
    ai_clear_hail();
    break;
  }
  return changed;
}

/** @brief Runs an object's destroyed script once.
 *  @note DOS VA 0x76fb9, 129 bytes. */
void ai_run_destroyed_script(int event)
{
  if (*(int *)(*(int *)(event + 4) + 0x44) != 0) if (*(int *)(*(int *)(*(int *)(event + 4) + 0x44) + 0x18) != 0)
      if ((((bool)(*(int *)(*(int *)(event + 4) + 5) & 0x40)) ? 1 : 0) == 0) {
    screen_run_entry_list(event,*(undefined4 *)(*(int *)(*(int *)(event + 4) + 0x44) + 0x18));
    *(byte *)(*(int *)(event + 4) + 5) |= 0x40;
    *(byte *)(*(int *)(event + 4) + 4) &= 0xdf;
    ai_handle_pending_screen();
  }
}

/** @brief Runs an object's first-damage script once.
 *  @note Mac TrekGame.ppc: 0x11f548.
 *  @note DOS VA 0x7703a, 120 bytes. */
void ai_run_damaged_script(int event)
{
  if (*(int *)(*(int *)(*(int *)(event + 4) + 0x44) + 0x10) != 0) if ((((bool)(*(int *)(*(int *)(event + 4) + 4) & 0x80)) ? 1 : 0) == 0) {
    screen_run_entry_list(event,*(undefined4 *)(*(int *)(*(int *)(event + 4) + 0x44) + 0x10));
    *(byte *)(*(int *)(event + 4) + 4) |= 0x80;
    *(char *)(*(int *)(*(int *)(event + 4) + 0x44) + 10) = 1;
    ai_handle_pending_screen();
  }
}

/** @brief Runs the ship's n-th battle script once.
 *  @note Mac TrekGame.ppc: 0x11f5e8.
 *  @note DOS VA 0x770b2, 244 bytes. */
void ai_run_battle_script(int ship,int number)
{
  AiShipReport *report;
  uint status = 0;
  uint mask;

  if (*(int *)(ship + number * 4 + 0xd0) != 0) {
    report = (AiShipReport *)(*(int *)(ship + 0x564) + 0xc0);
    mask = 1 << number;
    if ((report->reported & mask) == 0) {
      AiScriptEvent event;
      int *script;

      report->reported |= mask;
      event.kind = 2;
      event.object = *(int *)(ship + 0xcc);
      event.source = -1;
      event.value = 0;
      event.target = -1;
      event.timer = -1;
      script = *(int **)(ship + number * 4 + 0xd0);
      if (script[0] != 0) {
        status |= result_check_condition(&event,script[0]);
        if ((status & 0xffff5fff) == 0) {
          screen_run_entry_results(&event,script[1]);
        }
      }
      else {
        screen_run_entry_results(&event,script[1]);
      }
      ai_handle_pending_screen();
    }
  }
}

/** @brief Turns automatic control on or off for a screen: 7 tactical, 9 engineering.
 *  @note DOS VA 0x771a6, 191 bytes. */
void ai_set_delegate(uint param_1,char param_2)
{
  switch (param_1) {
  case 9:
    if ((*(int **)&g_engineering_env) != 0) {
      *((char *)(*(int **)&g_engineering_env) + 0xac) = param_2;
      if (*(char *)(*(int **)&g_engineering_env) == (char)0)
        mech_autopower_button(*(int *)((char *)(*(int **)&g_engineering_env) + 200));
    }
    break;
  case 7:
    if ((*(undefined4 *)&g_space_env) != 0) {
      *(char *)((*(undefined4 *)&g_space_env) + 0x75) = param_2;
      mech_space_toggle_button(*(int *)((*(undefined4 *)&g_space_env) + 0x90));
    }
    break;
  default:
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Unknown room id.\n","..\\engineer\\ai.cpp",0x575);
    break;
  }
}

/** @brief Redraws the tactical or engineering screen after a viewscreen session. */
void ai_restore_combat_screen(void)

{
  sounds_set_master_volume(0x7fff);
  cpputils_clear_screen(0);
  if (g_ui_mode == 9) {
    cpputils_show_picture("eng00a.pic",0x21);
  }
  else if (g_ui_mode == 7) {
    cpputils_show_picture("spc00a.pic",0x21);
    cpputils_fill_rect(g_view_left,g_view_top,g_view_right + -1,g_view_bottom + -1,0);
    screen_mark_dirty(g_view_left,g_view_top,g_view_right + -1,g_view_bottom + -1);
  }
  screen_mark_dirty(0,0,0x27f,0x1df);
  g_space_redraw = 1;
  return;
}

/** Ship record fields read by the combat tactics update. */
struct CombatAiShip {
  char reserved_000[0x18];
  signed char control_type;
  char reserved_019[0xb];
  int inactive;
  unsigned int status;
  char reserved_02c[0x18];
  int strength;
  char reserved_048[0xe4];
  float position[3];
  char reserved_138[0x18];
  int orientation[3];
  char reserved_15c[0x34];
  float desired_speed;
  char reserved_194[0x24];
  float pursuit_position[3];
  unsigned char pursuit_position_valid;
  char reserved_1c5[0x383];
  int target;
  char reserved_54c[4];
  unsigned int tactics_buffer;
  unsigned char tactics_enabled;
  char reserved_555[0x253];
  int retreat_tick;
  char reserved_7ac[8];
  int assessment_tick;
  int advice_tick;
  int tactics_resume_tick;
  char reserved_7c0[0xc];
  int tactics_tick;
  int combat_update_tick;
};

/** Temporary geometry and control state used while updating a ship's combat target. */

extern const float combat_advice_range;  /* DOS 0xf8f20 */
extern const float combat_ai_release_range;  /* DOS 0xf8f35 */
extern const float combat_ai_engage_range;  /* DOS 0xf8f39 */
extern const float combat_retreat_range;  /* DOS 0xf8f3d */
extern const float combat_pursuit_range;  /* DOS 0xf8f8b */
extern const float combat_maneuver_range;  /* DOS 0xf8f8f */

int angle_atan2(float y, float x);
float vec_distance(float *position, float *target);
float vec_length(float *vector);
void ai_aim_beside_target(int ship_address, int distance);
undefined1 texture_ship_is_cloaked(int ship_address);

/** Reassess combat targets, aim, advise the player, and schedule tactics updates.
 *  @note DOS VA 0x77324, 2955 bytes. */
void ai_update_combat_tactics(int ship_address)
{
  int target;
  float distance;
  int ship_index;
  char player_ship;

  player_ship = '\x01';
  char target_unavailable = '\0';
  if (((CombatAiShip *)ship_address)->control_type != 6) {
    if (((((CombatAiShip *)ship_address)->target == 0) || (((CombatAiShip *)((CombatAiShip *)ship_address)->target)->inactive != 0)) || (g_space_target_id == 0x43)) {
      if (((CombatAiShip *)ship_address)->tactics_enabled) {
        if (((CombatAiShip *)ship_address)->tactics_buffer != 0) {
          if (((CombatAiShip *)ship_address)->tactics_tick < (int)g_game_clock) {
            tactics_run(((CombatAiShip *)ship_address)->tactics_buffer);
            ((CombatAiShip *)ship_address)->tactics_tick = g_game_clock + 0x12;
          }
        }
      }
    }
    else if (((CombatAiShip *)ship_address)->combat_update_tick <= (int)g_game_clock) {
      if (((CombatAiShip *)ship_address)->control_type != 2) {
        player_ship = '\0';
      }
      else {
        for (ship_index = 0; ship_index < *(uint *)g_combat_state; ship_index++) {
          int candidate;

          candidate = (int)g_combat->ships[ship_index];
          if (candidate != ((CombatAiShip *)ship_address)->target) {
            if (candidate != ship_address) {
              if (!(((CombatAiShip *)candidate)->status & 0x08000000 ? 1 : 0)) {
                if (!texture_ship_is_cloaked(candidate)) {
                  if (((CombatAiShip *)candidate)->strength - ((CombatAiShip *)((CombatAiShip *)ship_address)->target)->strength > 0x28) {
                    ((CombatAiShip *)ship_address)->target = candidate;
                    break;
                  }
                }
              }
            }
          }
        }
        if (((CombatAiShip *)ship_address)->target == 0) {
          anim_select_target(ship_address);
        }
        if (((CombatAiShip *)ship_address)->target != 0) {
          camera_bind_scanner_ship(((CombatAiShip *)ship_address)->target);
        }
      }
      target = ((CombatAiShip *)ship_address)->target;
      if (player_ship) {
        if (((CombatAiShip *)target)->status & 0x08000000 ? 1 : 0) {
          target_unavailable = '\x01';
        }
      }
      /* Compute the target range before handling aim and advice. */
      distance = vec_distance(((CombatAiShip *)ship_address)->position,((CombatAiShip *)target)->position);
      if ((((CombatAiShip *)ship_address)->advice_tick < (int)g_game_clock) && !target_unavailable) {
        ((CombatAiShip *)ship_address)->advice_tick = g_game_clock + 0x5af;
        if (distance < combat_advice_range) {
          if (!player_ship) {
            if (g_difficulty == 0) {
              if (util_random_below(3) == 1) {
                weapons_fire_phasers(ship_address);
              }
            }
            else {
              weapons_fire_phasers(ship_address);
            }
          }
          else {
            weapons_fire_phasers(ship_address);
          }
        }
        int yaw_or_spread;
        int bank;
        int pitch;
        float transformed_lateral[3];
        float transformed_delta[3];
        float rotation[12];
        float lateral[3];
        float delta[3];
        float *position;
        char aim_aligned;

        position = ((CombatAiShip *)ship_address)->position;
        delta[0] = ((CombatAiShip *)target)->position[0] - *position;
        delta[1] = position[2] - ((CombatAiShip *)target)->position[2];
        delta[2] = ((CombatAiShip *)target)->position[1] - position[1];
        lateral[0] = delta[2];
        lateral[1] = 0.0;
        lateral[2] = -delta[0];
        euler_to_matrix_zxy(((int *)position)[9],((int *)position)[10], ((int *)position)[11],rotation);
        vec_mul_matrix(&transformed_delta[0],&delta[0],rotation);
        vec_mul_matrix(transformed_lateral,&lateral[0],rotation);
        delta[0] = transformed_delta[0];
        delta[2] = transformed_delta[2];
        delta[1] = 0.0;
        yaw_or_spread = angle_atan2(transformed_delta[0],transformed_delta[2]);
        pitch = angle_atan2(-transformed_delta[1],vec_length(&delta[0]));
        euler_to_matrix_zxy(yaw_or_spread,pitch,0,rotation);
        vec_mul_matrix(&lateral[0],transformed_lateral,rotation);
        bank = angle_atan2(lateral[1],lateral[0]);
        aim_aligned = '\0';
        if (yaw_or_spread > 0x1e00 && yaw_or_spread < 0x2200) {
          if (pitch < 0x200 || pitch > 0x3e00) {
            aim_aligned = 1;
          }
        }
        else if (yaw_or_spread > 0x3e00 || yaw_or_spread < 0x200) {
          if (pitch < 0x200 || pitch > 0x3e00) {
            aim_aligned = 1;
          }
        }
        if (aim_aligned) {
          yaw_or_spread = (yaw_or_spread + pitch) >> 1;
          if (0x2000 < yaw_or_spread) {
            yaw_or_spread = 0x4000 - yaw_or_spread;
          }
          yaw_or_spread = yaw_or_spread < 0x800 ? yaw_or_spread : 0x800;
          if (!player_ship) {
            if (g_difficulty == 0) {
              if (util_random_below(3) == 1) {
                weapons_fire_torpedo(ship_address,1,yaw_or_spread);
              }
            }
            else {
              weapons_fire_torpedo(ship_address,1,yaw_or_spread);
            }
          }
          else {
            weapons_fire_torpedo(ship_address,1,yaw_or_spread);
          }
          if (player_ship) {
            undefined4 *spread_label;
            int spread_control;
            unsigned int spread_control_index;

            yaw_or_spread /= 0xe6;
            if (yaw_or_spread != 0) {
              yaw_or_spread++;
            }
            for (spread_control_index = 0x21; spread_control_index <= 0x2a; spread_control_index++) {
              spread_control = *(int *)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + spread_control_index * 0x54 + 0x20);
              if (*(signed char *)(spread_control + 1) != (signed char)'\0') {
                *(undefined1 *)(spread_control + 1) = 0;
                if (g_space_init_mode == 1) {
                  panel_button_draw(spread_control);
                }
                break;
              }
            }
            yaw_or_spread = yaw_or_spread < 9 ? yaw_or_spread : 9;
            yaw_or_spread = yaw_or_spread > 0 ? yaw_or_spread : 0;
            g_space_saved_block = yaw_or_spread * 0xe6;
            spread_control = (int)g_space_env->panels[1].controls[yaw_or_spread + 0x21].indicator;
            *(undefined1 *)(spread_control + 1) = 1;
            if (g_space_init_mode == 1) {
              panel_button_draw(spread_control);
              spread_label = *(undefined4 **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0x9f8);
              cpputils_fill_rect(*spread_label,spread_label[1],spread_label[2],spread_label[3],0);
              crt_sprintf(spread_label[4],"%-2d",yaw_or_spread * 5);
              mono_print("spread: %d\n",yaw_or_spread * 5);
              label_draw(spread_label);
            }
          }
        }
      }
      if (((distance > combat_ai_release_range) && (g_ai_active != 0))) {
        anim_tactical_ai_disable();
      }
      else if (distance < combat_ai_engage_range && !target_unavailable) {
        if (g_ai_active == 0) {
          anim_tactical_ai_enable();
        }
      }
      else {
        ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0x16bc;
        if ((!(texture_ship_is_cloaked(target))) && !target_unavailable) {
          ((CombatAiShip *)ship_address)->pursuit_position[0] = ((CombatAiShip *)target)->position[0];
          ((CombatAiShip *)ship_address)->pursuit_position[1] = ((CombatAiShip *)target)->position[1];
          ((CombatAiShip *)ship_address)->pursuit_position[2] = ((CombatAiShip *)target)->position[2];
          ((CombatAiShip *)ship_address)->pursuit_position_valid = 1;
        }
        ((CombatAiShip *)ship_address)->desired_speed = 999.0f;
      }
      if (((CombatAiShip *)ship_address)->assessment_tick < (int)g_game_clock) {
        ((CombatAiShip *)ship_address)->assessment_tick = g_game_clock + 0x5af;
        if (((CombatAiShip *)target)->strength > ((CombatAiShip *)ship_address)->strength * 3 && ((CombatAiShip *)ship_address)->strength <= 0x28) {
          if (vec_distance(((CombatAiShip *)ship_address)->position,((CombatAiShip *)target)->position) < combat_retreat_range) {
          if (((!!(player_ship)) && !target_unavailable)) {
            ai_warp_out_if_target_alive(ship_address);
          }
          else {
            mono_print("Get me outa here.\n");
          }
          ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0x2223;
          return;
          }
        }
        if (((CombatAiShip *)target)->retreat_tick != 0) {
          ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
          if (!target_unavailable && (0x5af < ((CombatAiShip *)target)->retreat_tick - (int)g_game_clock)) {
            anim_sudden_impact(ship_address);
            weapons_fire_torpedo(ship_address,1,0x38e);
          }
          else if (player_ship) {
            ai_warp_out_if_target_alive(ship_address);
          }
          else {
            mono_print("Get me outa here.\n");
          }
        }
        else if (((((CombatAiShip *)ship_address)->status & 0x00100000 ? 1 : 0) && !target_unavailable)) {
          mono_print("%s is gonna be nuked.\n",ship_address);
          anim_face_strongest_shield(ship_address);
          ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
        }
        else if (((((CombatAiShip *)target)->status & 0x00100000 ? 1 : 0) && !target_unavailable)) {
          mono_print("%s is lame.\n",target);
          anim_sudden_impact(ship_address);
          ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
        }
        else {
          if (((CombatAiShip *)ship_address)->tactics_enabled) {
            if (((CombatAiShip *)ship_address)->tactics_buffer) {
              if (((CombatAiShip *)ship_address)->tactics_resume_tick < (int)g_game_clock) {
                if (((CombatAiShip *)ship_address)->tactics_tick < (int)g_game_clock) {
                  ((CombatAiShip *)ship_address)->tactics_tick = g_game_clock + 0x12;
                  tactics_run(((CombatAiShip *)ship_address)->tactics_buffer);
                }
              }
            }
          }
          else if (player_ship) {
            if (((CombatAiShip *)ship_address)->tactics_buffer && g_tactic_unlocked) {
              tactics_delegate(((CombatAiShip *)*(int *)&g_combat_state->field_0xc)->tactics_buffer);
            }
          }
          if (distance > combat_pursuit_range) {
            ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
            if ((!(texture_ship_is_cloaked(target))) && !target_unavailable) {
              ((CombatAiShip *)ship_address)->pursuit_position[0] = ((CombatAiShip *)target)->position[0];
              ((CombatAiShip *)ship_address)->pursuit_position[1] = ((CombatAiShip *)target)->position[1];
              ((CombatAiShip *)ship_address)->pursuit_position[2] = ((CombatAiShip *)target)->position[2];
              ((CombatAiShip *)ship_address)->pursuit_position_valid = 1;
            }
            ((CombatAiShip *)ship_address)->desired_speed = 700.0f;
            return;
          }
          if ((distance > combat_maneuver_range) && !target_unavailable) {
            ((CombatAiShip *)ship_address)->desired_speed = 500.0f;
            ai_aim_beside_target(ship_address,(int)distance);
                return;
          }
        }
      }
      else if (((CombatAiShip *)ship_address)->tactics_enabled) {
        if (((CombatAiShip *)ship_address)->tactics_buffer != 0) {
          if (((CombatAiShip *)ship_address)->tactics_resume_tick < (int)g_game_clock) {
            if (((CombatAiShip *)ship_address)->tactics_tick < (int)g_game_clock) {
              ((CombatAiShip *)ship_address)->tactics_tick = g_game_clock + 0x12;
              tactics_run(((CombatAiShip *)ship_address)->tactics_buffer);
            }
          }
        }
      }
    }
  }
  return;
}

/** @brief Takes the ship out of the battle at warp while its target still exists.
 *  @note DOS VA 0x77eaf, 58 bytes. */
void ai_warp_out_if_target_alive(int param_1)

{
  if ((*(int *)(param_1 + 0x548) != 0) && (*(int *)(*(int *)(param_1 + 0x548) + 0x24) == 0)) {
    flight_combined_reactor_output(param_1);
  }
  return;
}

/** @brief Gives the ship a destination beside its target, on the side of the target's weakest shield.
 *  @note DOS VA 0x77ee9, 349 bytes. */
void ai_aim_beside_target(int ship, int amount)
{
  float out[3];
  char mat[48];
  int n;
  float v[3];
  int t;
  int bits;

  t = *(int *)(ship + 0x548);
  if (t == 0 || *(int *)(t + 0x24) != 0 || ((*(int *)(t + 0x28) & 0x80) ? 1 : 0)) return;
  {
    {
      if (!texture_ship_is_cloaked(t)) {
        bits = anim_weakest_shield(*(int *)(t + 0x564));
        if (bits & 1) {
          v[0] = (float)amount;
        }
        else {
          n = -amount;
          v[0] = (float)n;
        }
        if (bits & 2) {
          v[1] = (float)amount;
        }
        else {
          n = -amount;
          v[1] = (float)n;
        }
        if (bits & 4) {
          v[2] = (float)amount;
        }
        else {
          n = -amount;
          v[2] = (float)n;
        }
        euler_to_matrix(*(int *)(t + 0x150), *(int *)(t + 0x154), *(int *)(t + 0x158), mat);
        vec_mul_matrix(out, v, mat);
        *(float *)(ship + 0x1b8) = *(float *)(t + 0x12c) + out[0];
        *(float *)(ship + 0x1bc) = *(float *)(t + 0x130) + out[2];
        *(float *)(ship + 0x1c0) = *(float *)(t + 0x134) - out[1];
        *(char *)(ship + 0x1c4) = 1;
      }
    }
  }
}
