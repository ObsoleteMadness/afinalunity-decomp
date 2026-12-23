#define NOPROTO_object_perform_action
/** @file ai.cpp */

#define NOPROTO_ai_clear_hail
#define NOPROTO_ai_restore_combat_screen
#define NOPROTO_ai_handle_pending_screen

#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "space_env.h"
#include "draft_compat.h"
#include "engineering_env.h"
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */
extern byte g_hail_type;

#ifndef INT
/** A global read as a signed number. */
#endif
#pragma pack(1)
/** The hail state as a signed number, -1 = none. */
#define HAIL_STATE (*(signed char *)&g_hail_type)
/** The event a script is checked and run with. [asm] 0x770b2 */
struct AiScriptEvent {
  char kind;                        /* +0x00: 2 condition of a ship, 6 use */
  char reserved_01[3];
  int object;                       /* +0x04 */
  int source;                       /* +0x08 */
  int value;                        /* +0x0c */
  int target;                       /* +0x10 */
  int timer;                        /* +0x14 */
};
/** What the engineering model has already reported about a ship (ship units +0xc0). */
struct AiShipReport {
  int reserved_00[2];
  uint reported;                    /* +0x08: one bit per event */
  int reserved_0c[10];
  int health;                       /* +0x34 */
};
#pragma pack()


/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_ship;  /**< DOS 0x1896a8 */

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern byte g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern byte g_space_resume_requested;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] (DOS 0x211580) */
extern int g_hail_conversation;  /**< DOS 0x211580 */

/** Target/selection id, 0xffffffff = none. [inf] (DOS 0x166430) */
extern int g_space_target_id;  /**< DOS 0x166430 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern int g_space_init_mode;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_space_saved_block;  /**< DOS 0x210e94 */

/** Left of the menu layout rectangle. [inf] (DOS 0x16838c) */
extern int g_view_left;  /**< DOS 0x16838c */

/** Right of the menu layout rectangle. [inf] (DOS 0x168394) */
extern int g_view_right;  /**< DOS 0x168394 */

/** Top of the menu layout rectangle. [inf] (DOS 0x168390) */
extern int g_view_top;  /**< DOS 0x168390 */

/** Bottom of the menu layout rectangle. [inf] (DOS 0x168398) */
extern int g_view_bottom;  /**< DOS 0x168398 */

/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern byte g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Dashboard text record drawn by ai_units_hold_power for the ship status report. [inf] (DOS 0x1657bc) */
extern byte g_ai_all_units;  /**< DOS 0x1657bc */

/** Dashboard gauge A, drawn by ai_units_reduce_power with step 0.1 (0x3dcccccd). [inf] (DOS 0x1656d4) */
extern byte g_ai_reserve_units;  /**< DOS 0x1656d4 */

/** Dashboard gauge B, drawn by ai_units_reduce_power with step 0.05. [inf] (DOS 0x1656f4) */
extern byte g_ai_secondary_units;  /**< DOS 0x1656f4 */

/** Dashboard gauge C, drawn by ai_units_reduce_power with step 0.05. [inf] (DOS 0x165718) */
extern byte g_ai_tertiary_units;  /**< DOS 0x165718 */

/** Dashboard meter A, drawn by ai_units_raise_power (full scale 1.0). [inf] (DOS 0x16576c) */
extern byte g_ai_shield_units;  /**< DOS 0x16576c */

/** Dashboard meter B (full scale 1.0). [inf] (DOS 0x165730) */
extern byte g_ai_weapon_units;  /**< DOS 0x165730 */

/** Dashboard meter C (full scale 1.0). [inf] (DOS 0x16579c) */
extern byte g_ai_side_impulse_units;  /**< DOS 0x16579c */

/** Dashboard meter D (full scale 1.0). [inf] (DOS 0x165748) */
extern byte g_ai_sensor_phaser_units;  /**< DOS 0x165748 */

/** Dashboard meter E (full scale 1.0). [inf] (DOS 0x1657ac) */
extern byte g_ai_computer_warp_units;  /**< DOS 0x1657ac */

/** Dashboard meter F (full scale 0.8, 0x3f4ccccd). [inf] (DOS 0x16575c) */
extern byte g_ai_auxiliary_units;  /**< DOS 0x16575c */

/** Hail state byte; 0xff = none (ai_clear_hail/76ca6 reset it). [inf] (DOS 0x211584) */
extern byte g_hail_type;  /**< DOS 0x211584 */

/** Hail target id; 0xffffffff = none. [inf] (DOS 0x21157c) */
extern int g_hail_target_id;  /**< DOS 0x21157c */
void ai_clear_hail(void);
unsigned object_perform_action(Object *target, char action, int actor, int tool, int x, int y);
void ai_restore_combat_screen(void);

int crt_sprintf(char *text, const char *format, ...);
extern "C" int angle_atan2(float y, float x);
extern "C" float vec_distance(float *a, float *b);
extern "C" float vec_length(float *v);
extern "C" void euler_to_matrix(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void euler_to_matrix_zxy(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void vec_mul_matrix(float *out, float *v, float *m);
byte ai_handle_pending_screen(void);

/** @brief Works out a ship's condition; an enemy that cannot flee starts its self-destruct when it falls below 20%. */
void ai_update_ship_condition(SHIPUNIT *units)
{
  CombatShip *ship;
  AiShipReport *report;
  int health;

  char is_player = 0;
  if (units != 0) {
    report = (AiShipReport *)units->report;
    if (units == g_player_ship) {
      is_player = 1;
    }
    ship = units->ship;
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
    if (!is_player && ship->max_speed == 0.0f) {
      if (health < 0x14 && ship->explode_tick == 0) {
        if (ship->cutscene_tick == 0) {
          scanner_add_message(ship->slot,"Engaging self-destruct mechanism.");
          ship->explode_tick = g_game_clock + 0x16bc;
          audio_cue_schedule(0x80,0x246,1);
          audio_cue_schedule(0x80,0x5af,1);
        }
      }
    }
    ship->strength = health;
    report->health = health;
  }
}

/** @brief Returns the condition of an enemy ship in percent.
 *  @note DOS VA 0x75c38, 294 bytes. */
int ai_enemy_condition(SHIPUNIT *units)
{
  int shields;
  int weapons;
  int engines;
  int hull;
  int health;
  CombatShip *ship;

  ship = units->ship;
  shields = damage_shield_power_percent(units);
  weapons = damage_reactor_power_percent(units);
  engines = ship_units08_11_percent(units);
  hull = ship_units15_16_percent(units);
  shields > 0 ? (ship->flag_bits.no_shields = 0, ship->flags) : (ship->flag_bits.no_shields = 1, ship->flags);
  engines > 0 ? (ship->flag_bits.no_engines = 0, ship->flags) : (ship->flag_bits.no_engines = 1, ship->flags);
  if (texture_ship_is_cloaked(ship)) {
    ship->flags |= 0x2000000;
  }
  else {
    ship->flags &= ~0x2000000;
  }
  if (weapons != 0 && hull != 0) {
    ship->flags &= ~0x100000;
  }
  else {
    ship->flags |= 0x100000;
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
  EngineeringUnit *second_indicator;
  EngineeringUnit *first_indicator;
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
  CombatShip *ship;
  int reactor_status;
  ShipPower *subsystem_status;
  EngineeringUnit *dashboard;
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
int ship_status_report(SHIPUNIT *systems, char update_display)
{
  ShipStatusFrame frame;

  frame.dashboard = systems->units;
  frame.subsystem_status = &systems->power;
  frame.reactor_status = (int)systems->report;
  frame.ship = systems->ship;
  frame.first_reactor = (int)((double)*(int *)(frame.reactor_status + 0x1c) /
                            *(int *)(frame.reactor_status + 0x20) * readiness_percent);
  frame.second_reactor = (int)((double)*(int *)(frame.reactor_status + 0x24) /
                             *(int *)(frame.reactor_status + 0x28) * readiness_percent);
  frame.reactor_balance = 50 - (frame.first_reactor >> 1) + (frame.second_reactor >> 1);
  *(int *)(frame.reactor_status + 0x2c) = frame.first_reactor;
  *(int *)(frame.reactor_status + 0x30) = frame.second_reactor;
  frame.shield = ship_shield_percent(systems);
  frame.power = ship_power_percent(systems);
  frame.weapon = ship_weapons_percent(systems);
  frame.propulsion = ship_engines_percent(systems);
  if (frame.ship != 0) {
    if (frame.shield > 0) {
      frame.ship->flags &= ~0x200000;
      frame.shield_flags = (int)&frame.ship->flags;
    }
    else {
      frame.ship->flags |= 0x200000;
      frame.shield_flags = (int)&frame.ship->flags;
    }
    if (frame.weapon > 0) {
      frame.ship->flags &= ~0x400000;
      frame.weapon_flags = (int)&frame.ship->flags;
    }
    else {
      frame.ship->flags |= 0x400000;
      frame.weapon_flags = (int)&frame.ship->flags;
    }
    if (!!(texture_ship_is_cloaked(frame.ship))) {
      frame.ship->flags |= 0x2000000;
    }
    else {
      frame.ship->flags &= ~0x2000000;
    }
    if ((frame.power != 0) && (frame.propulsion != 0)) {
      frame.ship->flags &= ~0x100000;
    }
    else {
      frame.ship->flags |= 0x100000;
    }
  }
  if (frame.dashboard[32].power > 20 &&
      frame.dashboard[33].power > 20 &&
      frame.dashboard[34].power > 20) {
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
      display_status_bands[frame.display_band]((int)frame.dashboard);
    }
  }
  if (update_display && (frame.power < 10)) {
    ai_units_hold_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_all_units);
    ai_units_reduce_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_reserve_units,0.1f);
    ai_units_reduce_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_secondary_units,0.05f);
    if (frame.power == 0) {
      ai_units_reduce_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_tertiary_units,0.05f);
    }
  }
  if (frame.shield < 10) {
    if (update_display) {
      ai_units_raise_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_shield_units,1.0f);
    }
    if ((frame.power < 5) && (*(int *)(frame.reactor_status + 0x30) < 5)) {
      if (frame.ship->cripple_tick != 0 &&
          frame.ship->cripple_tick < (int)g_game_clock) {
        if (frame.ship != 0) {
          fx_ship_destroyed(frame.ship);
        }
        else {
          g_space_mode = 0x1fe;
          g_reactor_warning_active = 1;
        }
      }
      else {
        frame.ship->cripple_tick = g_game_clock + 0x16bc;
      }
    }
  }
  if (update_display && (frame.weapon < 10)) {
    ai_units_raise_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_weapon_units,1.0f);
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
  frame.first_indicator = &frame.dashboard[34];
  frame.second_indicator = &frame.dashboard[33];
  if (update_display && frame.reactor_balance < 20) {
    if (frame.reactor_balance < 15) {
      ai_units_hold_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_all_units);
    }
    else if (!frame.first_indicator || !frame.second_indicator) {
      ai_units_hold_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_all_units);
    }
    if (!frame.first_indicator || !frame.second_indicator) {
      ai_units_reduce_power((EngineeringUnit *)frame.dashboard,(int)&g_ai_reserve_units,0.25f);
    }
    frame.first_indicator->requested_power = frame.first_indicator->max_power;
    frame.second_indicator->requested_power = frame.second_indicator->max_power;
  }
  else {
    frame.first_indicator->requested_power =
         (int)(frame.subsystem_status->reactors[1].override_level / readiness_display_scale *
               frame.first_indicator->max_power);
    frame.second_indicator->requested_power =
         (int)(frame.subsystem_status->reactors[0].override_level / readiness_display_scale *
               frame.second_indicator->max_power);
  }
  if (update_display && frame.subsystem_status->reactors[1].override_level < 15) {
    frame.first_indicator->requested_power =
         frame.first_indicator->max_power * first_indicator_minimum;
  }
  if (update_display && frame.subsystem_status->reactors[0].override_level < 15) {
    frame.second_indicator->requested_power =
         frame.second_indicator->max_power * second_indicator_minimum;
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
  uint i;
  EngineeringUnit *units;
  
  units = self->units;
  for (i = 0; i < self->unit_count; i++) {
    units[i].requested_power =
         units[i].power;
    units[i].power_limit =
         units[i].power;
  }
  return;
}

/** @brief Automatic power, readiness 0-9%: cuts the reserve units, the power units and the weapon units to nothing.
 *  @note DOS VA 0x762b2, 86 bytes. */
void ai_power_policy_0(EngineeringUnit *self)

{
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_reserve_units,1.0f);
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_secondary_units,1.0f);
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_tertiary_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 10-19%: cuts the reserve units by 100%, the drive and weapon units by 80% and the rest by 60%.
 *  @note DOS VA 0x76308, 86 bytes. */
void ai_power_policy_1(EngineeringUnit *self)

{
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_reserve_units,1.0f);
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_secondary_units,0.8f);
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_tertiary_units,0.6f);
  return;
}

/** @brief Automatic power, readiness 20-29%: cuts the reserve, drive and weapon units by 80%.
 *  @note DOS VA 0x7635e, 63 bytes. */
void ai_power_policy_2(EngineeringUnit *self)

{
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_reserve_units,0.8f);
  ai_units_reduce_power((EngineeringUnit *)self,(int)&g_ai_secondary_units,0.8f);
  return;
}

/** @brief Automatic power, readiness 30-39%: full power to the shields and the main weapons.
 *  @note DOS VA 0x7639d, 63 bytes. */
void ai_power_policy_3(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_shield_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_weapon_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 40-49%: full power to shields, weapons, impulse engines and secondary weapons.
 *  @note DOS VA 0x763dc, 109 bytes. */
void ai_power_policy_4(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_shield_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_side_impulse_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_weapon_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_sensor_phaser_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 50-59%: full power to shields, weapons, impulse and warp engines.
 *  @note DOS VA 0x76449, 132 bytes. */
void ai_power_policy_5(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_shield_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_side_impulse_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_computer_warp_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_weapon_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_sensor_phaser_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 60-69%: shields 80%, weapons 100%, impulse 70%, warp and secondary weapons 60%.
 *  @note DOS VA 0x764cd, 132 bytes. */
void ai_power_policy_6(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_shield_units,0.8f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_side_impulse_units,0.7f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_computer_warp_units,0.6f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_weapon_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_sensor_phaser_units,0.6f);
  return;
}

/** @brief Automatic power, readiness 70-79%: like policy 6 with full shields and the reserve units on.
 *  @note DOS VA 0x76551, 155 bytes. */
void ai_power_policy_7(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_shield_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_side_impulse_units,0.8f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_computer_warp_units,0.6f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_weapon_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_sensor_phaser_units,0.7f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_reserve_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 80-89%: nearly full power everywhere.
 *  @note DOS VA 0x765ec, 201 bytes. */
void ai_power_policy_8(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_shield_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_side_impulse_units,0.9f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_computer_warp_units,0.8f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_weapon_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_sensor_phaser_units,0.9f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_auxiliary_units,0.8f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_reserve_units,1.0f);
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_secondary_units,0.9f);
  return;
}

/** @brief Automatic power, readiness 90-99%: full power to every unit.
 *  @note DOS VA 0x766b5, 40 bytes. */
void ai_power_policy_9(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_all_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 100%: full power to every unit.
 *  @note DOS VA 0x766dd, 40 bytes. */
void ai_power_policy_10(EngineeringUnit *self)

{
  ai_units_raise_power((EngineeringUnit *)self,(int)&g_ai_all_units,1.0f);
  return;
}

/** @brief Lowers the commanded power of the listed units by a fraction. The list holds unit indices and ends with 0x23.
 *  @note DOS VA 0x76705, 143 bytes. */
void ai_units_reduce_power(EngineeringUnit *base, int list, float f)
{
  int v;
  EngineeringUnit *u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = &base[idx];
    u->requested_power -= (int)(u->requested_power * f);
    if (u->requested_power > 0)
      v = u->requested_power;
    else
      v = 0;
    u->requested_power = v;
  }
}

/** @brief Sets the commanded power of the listed units to a fraction of their maximum, never below the reserved level.
 *  @note DOS VA 0x76794, 147 bytes. */
void ai_units_raise_power(EngineeringUnit *base, int list, float f)
{
  int v;
  EngineeringUnit *u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = &base[idx];
    u->requested_power = (int)(u->max_power * f);
    if (u->requested_power > u->power_limit)
      v = u->requested_power;
    else
      v = u->power_limit;
    u->requested_power = v;
  }
}

/** @brief Sets the commanded power of the listed units to their current power, never below the reserved level.
 *  @note DOS VA 0x76827, 144 bytes. */
void ai_units_hold_power(EngineeringUnit *base, int list)
{
  int v;
  EngineeringUnit *u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = &base[idx];
    u->requested_power = (int)(double)u->power;
    if (u->requested_power > u->power_limit)
      v = u->requested_power;
    else
      v = u->power_limit;
    u->requested_power = v;
  }
}

/** @brief Picks which battle report fits: compares the hull values of the ship and its opponent (5 even, 6-10 ahead or behind).
 *  @note Mac TrekGame.ppc: 0x11ed28.
 *  @note DOS VA 0x768b7, 183 bytes. */
int ai_battle_report_number(CombatShip *ship)
{
  int target;
  int own;
  int turn;

  if (ship->ship_class == SHIP_ENTERPRISE) {
    target = ship->strength;
    own = ship->target->strength;
  }
  else {
    target = g_combat_state->player->strength;
    own = ship->strength;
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
char ai_run_ship_script(CombatShip *ship,int number)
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
  object = (int)ship->object;
  report = (AiShipReport *)ship->systems->report;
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
        event.object = (int)ship->object;
        event.source = -1;
        event.value = 0;
        event.target = -1;
        event.timer = -1;
        script = (int *)entry[0];
        if (script[0] != 0) {
          status |= result_check_condition((CTX *)&event,(Cond *)script[0]);
          if ((status & 0xffff5fff) == 0) {
            result_run_list((CTX *)&event,(void *)script[1]);
          }
        }
        else {
          result_run_list((CTX *)&event,(void *)script[1]);
        }
        changed = ai_handle_pending_screen();
      }
    }
  }
  return changed;
}

/** @brief Repairs every unit of a ship and sets it to full power.
 *  @note DOS VA 0x76aea, 171 bytes. */
void ai_restore_ship_units(CombatShip *ship)

{
  SHIPUNIT *self;
  EngineeringUnit *units;
  uint i;
  int full_power;
  
  self = ship->systems;
  units = self->units;
  for (i = 0; i < self->unit_count; i++) {
    full_power = units[i].max_power;
    units[i].power_setting = full_power;
    units[i].power = full_power;
    units[i].requested_power = full_power;
    units[i].power_limit = full_power;
    units[i].damage = 0;
  }
  return;
}

/** @brief Runs the scripts that a fighting ship owes: the first-damage one, then the one for the balance of the battle.
 *  @note Mac TrekGame.ppc: 0x11f000.
 *  @note DOS VA 0x76b95, 211 bytes. */
void ai_ship_reports(CombatShip *ship)

{
  byte event_kind [4];
  int event_object;
  int event_other;
  int event_arg;
  int event_x;
  int event_y;

  if ((((ship != 0) && (ship->object != 0)) && (ship->object->phaser != 0)) && (ship->systems != 0)) {
    event_kind[0] = 6;
    event_object = (unsigned long)ship->object;
    event_other = 0xffffffff;
    event_arg = 0;
    event_x = 0xffffffff;
    event_y = 0xffffffff;
    if (ship->destroyed == 0) {
      if (0 < ship->strength && ship->strength < ship->max_strength) {
        if ((signed char)ship->object->phaser->stunned == (signed char)'\0') {
          ai_run_damaged_script((int)event_kind);
        }
      }
    }
    ai_run_battle_script(ship,ai_battle_report_number(ship));
    ai_handle_pending_screen();
  }
  return;
}

/** @brief Clears the pending hail, its target and the viewscreen argument.
 *  @note Mac TrekGame.ppc: 0x11f104.
 *  @note DOS VA 0x76c68, 62 bytes. */
void ai_clear_hail(void)

{
  (*(ushort *)(&g_hail_conversation + 0)) = 0xffff;
  g_hail_type = 0xff;
  g_hail_target_id = 0xffffffff;
  (*(ushort *)((char *)&g_hail_conversation + 2)) = 0xffff;
  g_viewscr_trigger_arg = 0xffffffff;
  return;
}

/** @brief Acts on the screen or hail that a script asked for during a battle; returns 1 when the viewscreen was shown. */
byte ai_handle_pending_screen(void)
{
  char changed = 0;
  int i;

  if (g_vmstate->screen == 0xfe) if (g_vmstate->world == 0 || g_vmstate->world == 0x5f) {
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    g_space_mode = g_vmstate->nextEntrance << 8 | 0xfe;
    g_reactor_warning_active = 1;
  }
  if (HAIL_STATE != -1) switch (g_hail_type) {
  case HAIL_ON_VIEWSCREEN:
    if ((g_combat_state->player->flags & 0x80) ? 1 : 0) break;
    do {
      bridge_viewscreen_session(1,g_hail_target_id);
      if (g_vmstate->screen == 0xfe) if (g_vmstate->world == 0 || g_vmstate->world == 0x5f) {
        g_space_resume_requested = 0;
        anim_tactical_ai_disable();
        g_space_mode = g_vmstate->nextEntrance << 8 | 0xfe;
        g_space_resume_requested = 1;
        g_reactor_warning_active = 1;
      }
    } while (HAIL_STATE == HAIL_ON_VIEWSCREEN && g_reactor_warning_active == 0);
    ai_restore_combat_screen();
    changed = 1;
    if (HAIL_STATE != HAIL_END_COMBAT) break;
  case HAIL_END_COMBAT:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    *(short *)&g_hail_conversation = -1;
    g_hail_type = -1;
    *(short *)((char *)&g_hail_conversation + 2) = -1;
    g_hail_target_id = -1;
    g_reactor_warning_active = 1;
    g_space_mode = 0;
    sounds_fade(2,2);
    cpputils_clear_screen(0);
    g_space_resume_requested = 1;
    break;
  case HAIL_BRIDGE_LINE:
    sound_cue_play(0x5a,1);
    break;
  case HAIL_TO_TACTICAL:
    ai_clear_hail();
    break;
  case HAIL_NEXT_BATTLE:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    g_viewscr_trigger_arg = *(short *)&g_hail_conversation;
    ai_clear_hail();
    break;
  case HAIL_AI_OFF:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    ai_clear_hail();
    break;
  case HAIL_NOTHING:
    break;
  case HAIL_AI_ON:
    g_space_resume_requested = 0;
    anim_tactical_ai_enable();
    g_space_resume_requested = 1;
    g_ai_active = 1;
    ai_clear_hail();
    break;
  case HAIL_SHIPS_WARP_OUT:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    ai_clear_hail();
    for (i = 0; i < g_combat_state->ship_count; i++) {
      if (g_combat_state->ships[i]->cutscene_tick == 0) {
        g_combat_state->ships[i]->cutscene_tick = g_game_clock + (3 - i) * 0x5af;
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
      if (((*(int *)(*(int *)(event + 4) + 5) & 0x40) ? 1 : 0) == 0) {
    result_run_entries((CTX *)event,(void *)(*(int *)(*(int *)(*(int *)(event + 4) + 0x44) + 0x18)));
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
  if (*(int *)(*(int *)(*(int *)(event + 4) + 0x44) + 0x10) != 0) if (((*(int *)(*(int *)(event + 4) + 4) & 0x80) ? 1 : 0) == 0) {
    result_run_entries((CTX *)event,(void *)(*(int *)(*(int *)(*(int *)(event + 4) + 0x44) + 0x10)));
    *(byte *)(*(int *)(event + 4) + 4) |= 0x80;
    *(char *)(*(int *)(*(int *)(event + 4) + 0x44) + 10) = 1;
    ai_handle_pending_screen();
  }
}

/** @brief Runs the ship's n-th battle script once.
 *  @note Mac TrekGame.ppc: 0x11f5e8.
 *  @note DOS VA 0x770b2, 244 bytes. */
void ai_run_battle_script(CombatShip *ship,int number)
{
  AiShipReport *report;
  uint status = 0;
  uint mask;

  if (ship->scripts[number] != 0) {
    report = (AiShipReport *)ship->systems->report;
    mask = 1 << number;
    if ((report->reported & mask) == 0) {
      AiScriptEvent event;
      SCRIPT *script;

      report->reported |= mask;
      event.kind = 2;
      event.object = (int)ship->object;
      event.source = -1;
      event.value = 0;
      event.target = -1;
      event.timer = -1;
      script = ship->scripts[number];
      if (script->size != 0) {
        status |= result_check_condition((CTX *)&event,(Cond *)script->size);
        if ((status & 0xffff5fff) == 0) {
          result_run_list((CTX *)&event,(void *)script->image);
        }
      }
      else {
        result_run_list((CTX *)&event,(void *)script->image);
      }
      ai_handle_pending_screen();
    }
  }
}

/** @brief Turns automatic control on or off for a screen: 7 tactical, 9 engineering.
 *  @note DOS VA 0x771a6, 191 bytes. */
void ai_set_delegate(uint screen,char enabled)
{
  switch (screen) {
  case SCREEN_ENGINEERING_B:
    if (g_engineering_env != 0) {
      *((char *)(g_engineering_env) + 0xac) = enabled;
      if (*(char *)(g_engineering_env) == (char)0)
        mech_autopower_button((char *)g_engineering_env->delegate_switch);
    }
    break;
  case SCREEN_ENGINEERING_A:
    if (g_space_env != 0) {
      g_space_env->delegate_on = enabled;
      mech_space_toggle_button((char *)g_space_env->toggles);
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
void ai_aim_beside_target(CombatShip *ship_address, int distance);
bool texture_ship_is_cloaked(CombatShip *ship_address);

/** Reassess combat targets, aim, advise the player, and schedule tactics updates.
 *  @note DOS VA 0x77324, 2955 bytes. */
void ai_update_combat_tactics(CombatShip *ship_address)
{
  CombatShip *target;
  float distance;
  int ship_index;
  char player_ship;

  player_ship = '\x01';
  char target_unavailable = '\0';
  if (ship_address->ship_class != SHIP_STARBASE) {
    if (((ship_address->target == 0) || (ship_address->target->destroyed != 0)) || (g_space_target_id == 0x43)) {
      if (ship_address->autopilot) {
        if (ship_address->tactics != 0) {
          if (ship_address->tactics_tick < (int)g_game_clock) {
            tactics_run(ship_address->tactics);
            ship_address->tactics_tick = g_game_clock + 0x12;
          }
        }
      }
    }
    else if (ship_address->combat_update_tick <= (int)g_game_clock) {
      if (ship_address->ship_class != SHIP_ENTERPRISE) {
        player_ship = '\0';
      }
      else {
        for (ship_index = 0; ship_index < g_combat_state->ship_count; ship_index++) {
          CombatShip *candidate;

          candidate = g_combat_state->ships[ship_index];
          if (candidate != ship_address->target) {
            if (candidate != ship_address) {
              if (!(candidate->flags & 0x08000000 ? 1 : 0)) {
                if (!texture_ship_is_cloaked(candidate)) {
                  if (candidate->strength - ship_address->target->strength > 0x28) {
                    ship_address->target = candidate;
                    break;
                  }
                }
              }
            }
          }
        }
        if (ship_address->target == 0) {
          anim_select_target(ship_address);
        }
        if (ship_address->target != 0) {
          camera_bind_scanner_ship(ship_address->target);
        }
      }
      target = ship_address->target;
      if (player_ship) {
        if (target->flags & 0x08000000 ? 1 : 0) {
          target_unavailable = '\x01';
        }
      }
      /* Compute the target range before handling aim and advice. */
      distance = vec_distance(ship_address->position,target->position);
      if ((ship_address->advice_tick < (int)g_game_clock) && !target_unavailable) {
        ship_address->advice_tick = g_game_clock + 0x5af;
        if (distance < combat_advice_range) {
          if (!player_ship) {
            if (g_difficulty == DIFFICULTY_EASY) {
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

        position = ship_address->position;
        delta[0] = target->position[0] - *position;
        delta[1] = position[2] - target->position[2];
        delta[2] = target->position[1] - position[1];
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
            if (g_difficulty == DIFFICULTY_EASY) {
              if (util_random_below(3) == 1) {
                weapons_fire_torpedo((int)ship_address,1,yaw_or_spread);
              }
            }
            else {
              weapons_fire_torpedo((int)ship_address,1,yaw_or_spread);
            }
          }
          else {
            weapons_fire_torpedo((int)ship_address,1,yaw_or_spread);
          }
          if (player_ship) {
            int *spread_label;
            int spread_control;
            unsigned int spread_control_index;

            yaw_or_spread /= 0xe6;
            if (yaw_or_spread != 0) {
              yaw_or_spread++;
            }
            for (spread_control_index = 0x21; spread_control_index <= 0x2a; spread_control_index++) {
              spread_control = (int)g_space_env->panels[1].items[spread_control_index].widget;
              if (*(signed char *)(spread_control + 1) != (signed char)'\0') {
                *(byte *)(spread_control + 1) = 0;
                if (g_space_init_mode == 1) {
                  panel_button_draw((PanelButton *)spread_control);
                }
                break;
              }
            }
            yaw_or_spread = yaw_or_spread < 9 ? yaw_or_spread : 9;
            yaw_or_spread = yaw_or_spread > 0 ? yaw_or_spread : 0;
            g_space_saved_block = yaw_or_spread * 0xe6;
            spread_control = (int)g_space_env->panels[1].items[yaw_or_spread + 0x21].widget;
            *(byte *)(spread_control + 1) = 1;
            if (g_space_init_mode == 1) {
              panel_button_draw((PanelButton *)spread_control);
              spread_label = (int *)g_space_env->panels[1].items[30].widget;
              cpputils_fill_rect(*spread_label,spread_label[1],spread_label[2],spread_label[3],0);
              crt_sprintf((char *)spread_label[4],"%-2d",yaw_or_spread * 5);
              mono_print("spread: %d\n",yaw_or_spread * 5);
              label_draw((PanelLabel *)spread_label);
            }
          }
        }
      }
      if ((distance > combat_ai_release_range) && (g_ai_active != 0)) {
        anim_tactical_ai_disable();
      }
      else if (distance < combat_ai_engage_range && !target_unavailable) {
        if (g_ai_active == 0) {
          anim_tactical_ai_enable();
        }
      }
      else {
        ship_address->tactics_resume_tick = g_game_clock + 0x16bc;
        if ((!(texture_ship_is_cloaked(target))) && !target_unavailable) {
          ship_address->waypoint[0] = target->position[0];
          ship_address->waypoint[1] = target->position[1];
          ship_address->waypoint[2] = target->position[2];
          ship_address->has_waypoint = 1;
        }
        ship_address->desired_speed = 999.0f;
      }
      if (ship_address->assessment_tick < (int)g_game_clock) {
        ship_address->assessment_tick = g_game_clock + 0x5af;
        if (target->strength > ship_address->strength * 3 && ship_address->strength <= 0x28) {
          if (vec_distance(ship_address->position,target->position) < combat_retreat_range) {
          if ((!!player_ship) && !target_unavailable) {
            ai_warp_out_if_target_alive(ship_address);
          }
          else {
            mono_print("Get me outa here.\n");
          }
          ship_address->tactics_resume_tick = g_game_clock + 0x2223;
          return;
          }
        }
        if (target->explode_tick != 0) {
          ship_address->tactics_resume_tick = g_game_clock + 0xb5e;
          if (!target_unavailable && (0x5af < target->explode_tick - (int)g_game_clock)) {
            anim_sudden_impact(ship_address);
            weapons_fire_torpedo((int)ship_address,1,0x38e);
          }
          else if (player_ship) {
            ai_warp_out_if_target_alive(ship_address);
          }
          else {
            mono_print("Get me outa here.\n");
          }
        }
        else if ((ship_address->flags & 0x00100000 ? 1 : 0) && !target_unavailable) {
          mono_print("%s is gonna be nuked.\n",ship_address);
          anim_face_strongest_shield(ship_address);
          ship_address->tactics_resume_tick = g_game_clock + 0xb5e;
        }
        else if ((target->flags & 0x00100000 ? 1 : 0) && !target_unavailable) {
          mono_print("%s is lame.\n",target);
          anim_sudden_impact(ship_address);
          ship_address->tactics_resume_tick = g_game_clock + 0xb5e;
        }
        else {
          if (ship_address->autopilot) {
            if (ship_address->tactics) {
              if (ship_address->tactics_resume_tick < (int)g_game_clock) {
                if (ship_address->tactics_tick < (int)g_game_clock) {
                  ship_address->tactics_tick = g_game_clock + 0x12;
                  tactics_run(ship_address->tactics);
                }
              }
            }
          }
          else if (player_ship) {
            if (ship_address->tactics && g_tactic_unlocked) {
              tactics_delegate(g_combat_state->player->tactics);
            }
          }
          if (distance > combat_pursuit_range) {
            ship_address->tactics_resume_tick = g_game_clock + 0xb5e;
            if ((!(texture_ship_is_cloaked(target))) && !target_unavailable) {
              ship_address->waypoint[0] = target->position[0];
              ship_address->waypoint[1] = target->position[1];
              ship_address->waypoint[2] = target->position[2];
              ship_address->has_waypoint = 1;
            }
            ship_address->desired_speed = 700.0f;
            return;
          }
          if ((distance > combat_maneuver_range) && !target_unavailable) {
            ship_address->desired_speed = 500.0f;
            ai_aim_beside_target(ship_address,distance);
                return;
          }
        }
      }
      else if (ship_address->autopilot) {
        if (ship_address->tactics != 0) {
          if (ship_address->tactics_resume_tick < (int)g_game_clock) {
            if (ship_address->tactics_tick < (int)g_game_clock) {
              ship_address->tactics_tick = g_game_clock + 0x12;
              tactics_run(ship_address->tactics);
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
void ai_warp_out_if_target_alive(CombatShip *ship)

{
  if ((ship->target != 0) && (ship->target->destroyed == 0)) {
    flight_combined_reactor_output(ship);
  }
  return;
}

/** @brief Gives the ship a destination beside its target, on the side of the target's weakest shield.
 *  @note DOS VA 0x77ee9, 349 bytes. */
void ai_aim_beside_target(CombatShip *ship, int amount)
{
  float out[3];
  char mat[48];
  int n;
  float v[3];
  CombatShip *t;
  int bits;

  t = ship->target;
  if (t == 0 || t->destroyed != 0 || ((t->flags & 0x80) ? 1 : 0)) return;
  {
    {
      if (!texture_ship_is_cloaked(t)) {
        bits = anim_weakest_shield(t->systems);
        if (bits & 1) {
          v[0] = amount;
        }
        else {
          n = -amount;
          v[0] = n;
        }
        if (bits & 2) {
          v[1] = amount;
        }
        else {
          n = -amount;
          v[1] = n;
        }
        if (bits & 4) {
          v[2] = amount;
        }
        else {
          n = -amount;
          v[2] = n;
        }
        euler_to_matrix(t->angles[0], t->angles[1], t->angles[2], (float *)mat);
        vec_mul_matrix((float *)out, (float *)v, (float *)mat);
        ship->waypoint[0] = t->position[0] + out[0];
        ship->waypoint[1] = t->position[1] + out[2];
        ship->waypoint[2] = t->position[2] - out[1];
        ship->has_waypoint = 1;
      }
    }
  }
}
