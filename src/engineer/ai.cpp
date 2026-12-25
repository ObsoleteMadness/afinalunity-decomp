/** @file ai.cpp */


#include "fatal.h"
#include "minmax.h"
#include "codes.h"
#include "clock.h"
#include "geoload.h"
#include "hail.h"
#include "object_codes.h"
#include "space.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "ai.h"
#include "anim.h"
#include "audio.h"
#include "awayteam.h"
#include "camera.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "flight.h"
#include "fx.h"
#include "gl.h"
#include "lowlevel.h"
#include "math3d.h"
#include "mech.h"
#include "object.h"
#include "result.h"
#include "scanner.h"
#include "sounds.h"
#include "sttng.h"
#include "texture.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "viewscr.h"
#include "weapons.h"
#include "space_env.h"
#include "tactical_controls.h"
#include "draft_compat.h"
#include "engineering_env.h"
#include "results.h"
#include "cues.h"
#include "space_view.h"

#include "angles.h"
#include "angles.h"
#include "tactics.h"
#define BAND_PERCENT 10
#define DESPERATE_HEALTH 20              /**< a crippled enemy blows itself up below this */
#define CORE_WORKS 20                    /**< power with which the grid and both reactors count as working, */
#define CORE_BONUS 35                    /**< and what that adds to the ship's condition */
#define VERY_LOW 10                      /**< percent: power moves from or to a system in need */
#define CRIPPLED 5                       /**< percent: the ship is lost unless it recovers in time */
#define RESERVES_BELOW 20                /**< condition: both reactors run at full, */
#define HOLD_POWER_BELOW 15              /**< and nothing charges */
#define LEAST_OVERRIDE 15
#define WEAK_STRENGTH 40                 /**< a ship this weak flees from one three times as strong */
#define LAST_SPREAD 9                    /**< the last of the torpedo spread's ten steps */
#define WIDE_SPREAD (4 * SPREAD_STEP - 10)   /**< about 20 degrees */
#define RETREAT_PAUSE 0x2223           /**< clock units before a ship that could not flee runs its tactics again: 30 seconds */
#define AIM_TOLERANCE 0x200         /**< how far off its bow or stern a ship may have its target and still fire torpedoes */
#define WIDEST_SPREAD 0x800
#define EVEN_BATTLE 29              /**< a smaller difference of strength is an even fight */
#define CLEAR_LEAD 49               /**< with a larger one the battle is as good as won */
#define BATTLE_HOLD_FIRE 0x43       /**< the battle in which the ships do not fire on their own [inf] */

/** Ends a list of unit numbers. */
#define UNIT_LIST_END 0x23
extern EngEnv *g_engineering_env;  
#ifndef INT
/** A global read as a signed number. */
#endif
#pragma pack(1)
/** The hail state as a signed number, -1 = none. */
#pragma pack()


/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern char g_space_resume_requested;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */


/** Target/selection id, 0xffffffff = none. [inf] (DOS 0x166430) */
extern int g_space_target_id;  /**< DOS 0x166430 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_torpedo_spread;  /**< DOS 0x210e94 */


/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern char g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Dashboard text record drawn by ai_units_hold_power for the ship status report. [inf] (DOS 0x1657bc) */
extern int g_ai_all_units[];  /**< DOS 0x1657bc */

/** Dashboard gauge A, drawn by ai_units_reduce_power with step 0.1 (0x3dcccccd). [inf] (DOS 0x1656d4) */
extern int g_ai_reserve_units[];  /**< DOS 0x1656d4 */

/** Dashboard gauge B, drawn by ai_units_reduce_power with step 0.05. [inf] (DOS 0x1656f4) */
extern int g_ai_secondary_units[];  /**< DOS 0x1656f4 */

/** Dashboard gauge C, drawn by ai_units_reduce_power with step 0.05. [inf] (DOS 0x165718) */
extern int g_ai_tertiary_units[];  /**< DOS 0x165718 */

/** Dashboard meter A, drawn by ai_units_raise_power (full scale 1.0). [inf] (DOS 0x16576c) */
extern int g_ai_shield_units[];  /**< DOS 0x16576c */

/** Dashboard meter B (full scale 1.0). [inf] (DOS 0x165730) */
extern int g_ai_weapon_units[];  /**< DOS 0x165730 */

/** Dashboard meter C (full scale 1.0). [inf] (DOS 0x16579c) */
extern int g_ai_side_impulse_units[];  /**< DOS 0x16579c */

/** Dashboard meter D (full scale 1.0). [inf] (DOS 0x165748) */
extern int g_ai_sensor_phaser_units[];  /**< DOS 0x165748 */

/** Dashboard meter E (full scale 1.0). [inf] (DOS 0x1657ac) */
extern int g_ai_computer_warp_units[];  /**< DOS 0x1657ac */

/** Dashboard meter F (full scale 0.8, 0x3f4ccccd). [inf] (DOS 0x16575c) */
extern int g_ai_auxiliary_units[];  /**< DOS 0x16575c */


/** @brief Works out a ship's condition; an enemy that cannot flee starts its self-destruct when it falls below 20%. */
void SHIPUNIT::update_condition()
{
  CombatShip *ship;
  ShipReport *report;
  int health;

  char is_player = 0;
  if (this != 0) {
    report = &this->report;
    if (this == g_player_systems) {
      is_player = 1;
    }
    ship = this->ship;
    if (ship == 0) {
      FATAL_ERROR("Entity pointer within system is null.", "..\\engineer\\ai.cpp", 0x1a2);
    }
    if (is_player) {
      health = this->status_report(1);
    }
    else {
      health = this->enemy_condition();
    }
    if (!is_player && ship->motion.max_speed == 0.0f) {
      if (health < DESPERATE_HEALTH && ship->explode_tick == 0) {
        if (ship->cutscene_tick == 0) {
          scanner_add_message(ship->slot,"Engaging self-destruct mechanism.");
          ship->explode_tick = g_game_clock + SECONDS(20);
          audio_cue_schedule(CUE_ENEMY_SELF_DESTRUCT_2,SECONDS(2),1);
          audio_cue_schedule(CUE_ENEMY_SELF_DESTRUCT_2,SECONDS(5),1);
        }
      }
    }
    ship->strength = health;
    report->health = health;
  }
}

/** @brief Returns the condition of an enemy ship in percent.
 *  @note DOS VA 0x75c38, 294 bytes. */
int SHIPUNIT::enemy_condition()
{
  int shields;
  int weapons;
  int engines;
  int hull;
  int health;
  CombatShip *ship;

  ship = this->ship;
  shields = this->shield_power_percent();
  weapons = this->reactor_power_percent();
  engines = this->other_weapons_percent();
  hull = this->other_engines_percent();
  shields > 0 ? (ship->flag_bits.no_shields = 0, ship->flags) : (ship->flag_bits.no_shields = 1, ship->flags);
  engines > 0 ? (ship->flag_bits.no_engines = 0, ship->flags) : (ship->flag_bits.no_engines = 1, ship->flags);
  if (texture_ship_is_cloaked(ship)) {
    ship->flags |= SHIP_CLOAKED;
  }
  else {
    ship->flags &= ~SHIP_CLOAKED;
  }
  if (weapons != 0 && hull != 0) {
    ship->flags &= ~SHIP_DISABLED;
  }
  else {
    ship->flags |= SHIP_DISABLED;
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
  int adjusted_condition;
  unsigned int *weapon_flags;
  unsigned int *shield_flags;
  int propulsion;
  int weapon;
  int power;
  int shield;
  int condition;
  int power_percent;
  int damage_percent;
  CombatShip *ship;
  ShipReport *report;
  ShipPower *subsystem_status;
  EngineeringUnit *dashboard;
};

#define READINESS_PERCENT 100.0
#define READINESS_DISPLAY_SCALE 110.0
#define FIRST_INDICATOR_MINIMUM 0.1
#define SECOND_INDICATOR_MINIMUM 0.1
typedef void (*ReadinessDisplayUpdate)(EngineeringUnit *dashboard);
extern ReadinessDisplayUpdate display_status_bands[]; /* DOS 0x1656a8 */

/** When a crippled ship is lost.  On the bridge there is no ship record: the original then used the memory at address 0x7d4, which
 *  does no harm in DOS. */
#ifdef PLATFORM_DOS
#define CRIPPLE_TICK(ship) (ship)->cripple_tick
#else
static int bridge_cripple_tick;
#define CRIPPLE_TICK(ship) (*((ship) != 0 ? &(ship)->cripple_tick : &bridge_cripple_tick))
#endif

/** Computes overall ship readiness and refreshes the damage and engineering display state.
 *  @note DOS VA 0x75d5e, 1250 bytes.
 */
int SHIPUNIT::status_report(char update_display)
{
  ShipStatusFrame frame;

  frame.dashboard = this->units;
  frame.subsystem_status = &this->power;
  frame.report = &this->report;
  frame.ship = this->ship;
  frame.damage_percent = (int)((double)frame.report->damage /
                            frame.report->damage_capacity * READINESS_PERCENT);
  frame.power_percent = (int)((double)frame.report->power /
                             frame.report->maximum_power * READINESS_PERCENT);
  frame.condition = 50 - (frame.damage_percent >> 1) + (frame.power_percent >> 1);
  frame.report->damage_percent = frame.damage_percent;
  frame.report->power_percent = frame.power_percent;
  frame.shield = ship_shield_percent(this);
  frame.power = ship_power_percent(this);
  frame.weapon = ship_weapons_percent(this);
  frame.propulsion = ship_engines_percent(this);
  if (frame.ship != 0) {
    if (frame.shield > 0) {
      frame.ship->flags &= ~SHIP_NO_SHIELDS;
      frame.shield_flags = &frame.ship->flags;
    }
    else {
      frame.ship->flags |= SHIP_NO_SHIELDS;
      frame.shield_flags = &frame.ship->flags;
    }
    if (frame.weapon > 0) {
      frame.ship->flags &= ~SHIP_NO_WEAPONS;
      frame.weapon_flags = &frame.ship->flags;
    }
    else {
      frame.ship->flags |= SHIP_NO_WEAPONS;
      frame.weapon_flags = &frame.ship->flags;
    }
    if (!!(texture_ship_is_cloaked(frame.ship))) {
      frame.ship->flags |= SHIP_CLOAKED;
    }
    else {
      frame.ship->flags &= ~SHIP_CLOAKED;
    }
    if ((frame.power != 0) && (frame.propulsion != 0)) {
      frame.ship->flags &= ~SHIP_DISABLED;
    }
    else {
      frame.ship->flags |= SHIP_DISABLED;
    }
  }
  if (frame.dashboard[ENT_POWER_GRID].power > CORE_WORKS &&
      frame.dashboard[ENT_FUSION_REACTOR].power > CORE_WORKS &&
      frame.dashboard[ENT_WARP_CORE].power > CORE_WORKS) {
    frame.condition += CORE_BONUS;
    if (frame.condition < 100)
      frame.adjusted_condition = frame.condition;
    else
      frame.adjusted_condition = 100;
    frame.condition = frame.adjusted_condition;
    frame.power += CORE_BONUS;
    if (frame.power < 100)
      frame.adjusted_power = frame.power;
    else
      frame.adjusted_power = 100;
    frame.power = frame.adjusted_power;
  }
  frame.display_band = frame.condition / BAND_PERCENT;
  if (update_display) {
    if (frame.display_band < 100 / BAND_PERCENT + 1 && frame.display_band >= 0) {
      display_status_bands[frame.display_band](frame.dashboard);
    }
  }
  if (update_display && (frame.power < VERY_LOW)) {
    ai_units_hold_power(frame.dashboard,g_ai_all_units);
    ai_units_reduce_power(frame.dashboard,g_ai_reserve_units,0.1f);
    ai_units_reduce_power(frame.dashboard,g_ai_secondary_units,0.05f);
    if (frame.power == 0) {
      ai_units_reduce_power(frame.dashboard,g_ai_tertiary_units,0.05f);
    }
  }
#ifndef PLATFORM_DOS
  if (frame.shield >= VERY_LOW || frame.power >= CRIPPLED || frame.report->power_percent >= CRIPPLED) {
    bridge_cripple_tick = 0;
  }
#endif
  if (frame.shield < VERY_LOW) {
    if (update_display) {
      ai_units_raise_power(frame.dashboard,g_ai_shield_units,1.0f);
    }
    if ((frame.power < CRIPPLED) && (frame.report->power_percent < CRIPPLED)) {
      if (CRIPPLE_TICK(frame.ship) != 0 &&
          CRIPPLE_TICK(frame.ship) < g_game_clock) {
        if (frame.ship != 0) {
          fx_ship_destroyed(frame.ship);
        }
        else {
          g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
          g_reactor_warning_active = 1;
        }
      }
      else {
        CRIPPLE_TICK(frame.ship) = g_game_clock + SECONDS(20);
      }
    }
  }
  if (update_display && (frame.weapon < VERY_LOW)) {
    ai_units_raise_power(frame.dashboard,g_ai_weapon_units,1.0f);
  }
  frame.condition += frame.shield * 2;
  frame.condition += frame.power * 2;
  frame.condition += frame.weapon;
  frame.condition += frame.propulsion * 2;
  frame.condition >>= 3;
  if (frame.condition > 0)
    frame.score_floor = frame.condition;
  else
    frame.score_floor = 0;
  frame.condition = frame.score_floor;
  if (frame.condition < 100)
    frame.score_ceiling = frame.condition;
  else
    frame.score_ceiling = 100;
  frame.condition = frame.score_ceiling;
  // The indicators carry their full-scale value and the current display value.
  frame.first_indicator = &frame.dashboard[ENT_WARP_CORE];
  frame.second_indicator = &frame.dashboard[ENT_FUSION_REACTOR];
  if (update_display && frame.condition < RESERVES_BELOW) {
    if (frame.condition < HOLD_POWER_BELOW) {
      ai_units_hold_power(frame.dashboard,g_ai_all_units);
    }
    else if (!frame.first_indicator || !frame.second_indicator) {
      ai_units_hold_power(frame.dashboard,g_ai_all_units);
    }
    if (!frame.first_indicator || !frame.second_indicator) {
      ai_units_reduce_power(frame.dashboard,g_ai_reserve_units,0.25f);
    }
    frame.first_indicator->requested_power = frame.first_indicator->max_power;
    frame.second_indicator->requested_power = frame.second_indicator->max_power;
  }
  else {
    frame.first_indicator->requested_power =
         (int)(frame.subsystem_status->reactors[1].override_level / READINESS_DISPLAY_SCALE *
               frame.first_indicator->max_power);
    frame.second_indicator->requested_power =
         (int)(frame.subsystem_status->reactors[0].override_level / READINESS_DISPLAY_SCALE *
               frame.second_indicator->max_power);
  }
  if (update_display && frame.subsystem_status->reactors[1].override_level < LEAST_OVERRIDE) {
    frame.first_indicator->requested_power =
         frame.first_indicator->max_power * FIRST_INDICATOR_MINIMUM;
  }
  if (update_display && frame.subsystem_status->reactors[0].override_level < LEAST_OVERRIDE) {
    frame.second_indicator->requested_power =
         frame.second_indicator->max_power * SECOND_INDICATOR_MINIMUM;
  }
  mono_print("enterprise hps: %d\n",frame.condition);
  return frame.condition;
}

/** @brief Makes each unit's present power its commanded level.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x11e6d0.
 *  @note DOS VA 0x76240, 114 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void SHIPUNIT::hold_current_power()

{
  uint i;
  EngineeringUnit *units;
  
  units = this->units;
  for (i = 0; i < this->unit_count; i++) {
    units[i].requested_power =
         units[i].power;
    units[i].power_limit =
         units[i].power;
  }
  return;
}

/** @brief Automatic power, readiness 0-9%: cuts the reserve units, the power units and the weapon units to nothing.
 *  @note DOS VA 0x762b2, 86 bytes. */
void ai_power_readiness_0(EngineeringUnit *self)

{
  ai_units_reduce_power(self,g_ai_reserve_units,1.0f);
  ai_units_reduce_power(self,g_ai_secondary_units,1.0f);
  ai_units_reduce_power(self,g_ai_tertiary_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 10-19%: cuts the reserve units by 100%, the drive and weapon units by 80% and the rest by 60%.
 *  @note DOS VA 0x76308, 86 bytes. */
void ai_power_readiness_10(EngineeringUnit *self)

{
  ai_units_reduce_power(self,g_ai_reserve_units,1.0f);
  ai_units_reduce_power(self,g_ai_secondary_units,0.8f);
  ai_units_reduce_power(self,g_ai_tertiary_units,0.6f);
  return;
}

/** @brief Automatic power, readiness 20-29%: cuts the reserve, drive and weapon units by 80%.
 *  @note DOS VA 0x7635e, 63 bytes. */
void ai_power_readiness_20(EngineeringUnit *self)

{
  ai_units_reduce_power(self,g_ai_reserve_units,0.8f);
  ai_units_reduce_power(self,g_ai_secondary_units,0.8f);
  return;
}

/** @brief Automatic power, readiness 30-39%: full power to the shields and the main weapons.
 *  @note DOS VA 0x7639d, 63 bytes. */
void ai_power_readiness_30(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_shield_units,1.0f);
  ai_units_raise_power(self,g_ai_weapon_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 40-49%: full power to shields, weapons, impulse engines and secondary weapons.
 *  @note DOS VA 0x763dc, 109 bytes. */
void ai_power_readiness_40(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_shield_units,1.0f);
  ai_units_raise_power(self,g_ai_side_impulse_units,1.0f);
  ai_units_raise_power(self,g_ai_weapon_units,1.0f);
  ai_units_raise_power(self,g_ai_sensor_phaser_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 50-59%: full power to shields, weapons, impulse and warp engines.
 *  @note DOS VA 0x76449, 132 bytes. */
void ai_power_readiness_50(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_shield_units,1.0f);
  ai_units_raise_power(self,g_ai_side_impulse_units,1.0f);
  ai_units_raise_power(self,g_ai_computer_warp_units,1.0f);
  ai_units_raise_power(self,g_ai_weapon_units,1.0f);
  ai_units_raise_power(self,g_ai_sensor_phaser_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 60-69%: shields 80%, weapons 100%, impulse 70%, warp and secondary weapons 60%.
 *  @note DOS VA 0x764cd, 132 bytes. */
void ai_power_readiness_60(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_shield_units,0.8f);
  ai_units_raise_power(self,g_ai_side_impulse_units,0.7f);
  ai_units_raise_power(self,g_ai_computer_warp_units,0.6f);
  ai_units_raise_power(self,g_ai_weapon_units,1.0f);
  ai_units_raise_power(self,g_ai_sensor_phaser_units,0.6f);
  return;
}

/** @brief Automatic power, readiness 70-79%: like policy 6 with full shields and the reserve units on.
 *  @note DOS VA 0x76551, 155 bytes. */
void ai_power_readiness_70(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_shield_units,1.0f);
  ai_units_raise_power(self,g_ai_side_impulse_units,0.8f);
  ai_units_raise_power(self,g_ai_computer_warp_units,0.6f);
  ai_units_raise_power(self,g_ai_weapon_units,1.0f);
  ai_units_raise_power(self,g_ai_sensor_phaser_units,0.7f);
  ai_units_raise_power(self,g_ai_reserve_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 80-89%: nearly full power everywhere.
 *  @note DOS VA 0x765ec, 201 bytes. */
void ai_power_readiness_80(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_shield_units,1.0f);
  ai_units_raise_power(self,g_ai_side_impulse_units,0.9f);
  ai_units_raise_power(self,g_ai_computer_warp_units,0.8f);
  ai_units_raise_power(self,g_ai_weapon_units,1.0f);
  ai_units_raise_power(self,g_ai_sensor_phaser_units,0.9f);
  ai_units_raise_power(self,g_ai_auxiliary_units,0.8f);
  ai_units_raise_power(self,g_ai_reserve_units,1.0f);
  ai_units_raise_power(self,g_ai_secondary_units,0.9f);
  return;
}

/** @brief Automatic power, readiness 90-99%: full power to every unit.
 *  @note DOS VA 0x766b5, 40 bytes. */
void ai_power_readiness_90(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_all_units,1.0f);
  return;
}

/** @brief Automatic power, readiness 100%: full power to every unit.
 *  @note DOS VA 0x766dd, 40 bytes. */
void ai_power_readiness_100(EngineeringUnit *self)

{
  ai_units_raise_power(self,g_ai_all_units,1.0f);
  return;
}

/** Raises the commanded power of a unit to the least allowed. */
#define KEEP_POWER_ABOVE(least) \
  if (u->requested_power > least) \
    v = u->requested_power; \
  else \
    v = least; \
  u->requested_power = v

/** Takes the next unit of a list, or leaves the loop at its end. */
#define NEXT_LISTED_UNIT() \
  idx = list[i++]; \
  if (idx == UNIT_LIST_END) \
    break; \
  u = &base[idx]

/** @brief Lowers the commanded power of the listed units by a fraction. The list holds unit indices and ends with 0x23.
 *  @note DOS VA 0x76705, 143 bytes. */
void ai_units_reduce_power(EngineeringUnit *base, int *list, float f)
{
  int v;
  EngineeringUnit *u;
  int idx;
  int i;
  i = 0;
  while (1) {
    NEXT_LISTED_UNIT();
    u->requested_power -= (int)(u->requested_power * f);
    KEEP_POWER_ABOVE(0);
  }
}

/** @brief Sets the commanded power of the listed units to a fraction of their maximum, never below the reserved level.
 *  @note DOS VA 0x76794, 147 bytes. */
void ai_units_raise_power(EngineeringUnit *base, int *list, float f)
{
  int v;
  EngineeringUnit *u;
  int idx;
  int i;
  i = 0;
  while (1) {
    NEXT_LISTED_UNIT();
    u->requested_power = (int)(u->max_power * f);
    KEEP_POWER_ABOVE(u->power_limit);
  }
}

/** @brief Sets the commanded power of the listed units to their current power, never below the reserved level.
 *  @note DOS VA 0x76827, 144 bytes. */
void ai_units_hold_power(EngineeringUnit *base, int *list)
{
  int v;
  EngineeringUnit *u;
  int idx;
  int i;
  i = 0;
  while (1) {
    NEXT_LISTED_UNIT();
    u->requested_power = (int)(double)u->power;
    KEEP_POWER_ABOVE(u->power_limit);
  }
}

/** @brief Picks which battle report fits: compares the hull values of the ship and its opponent (5 even, 6-10 ahead or behind).
 *  @note Mac TrekGame.ppc: 0x11ed28.
 *  @note DOS VA 0x768b7, 183 bytes. */
int ai_battle_report_number(CombatShip *ship)
{
  int target;
  int own;
  int lead;

  if (ship->ship_class == SHIP_ENTERPRISE) {
    target = ship->strength;
    own = ship->target->strength;
  }
  else {
    target = g_combat_state->player->strength;
    own = ship->strength;
  }
  lead = target - own;
  if (((lead > 0) ? lead : -lead) < EVEN_BATTLE) {
    return BATTLE_EVEN;
  }
  if (lead > 0) {
    if (lead > CLEAR_LEAD) {
      return BATTLE_PLAYER_WINS;
    }
    return BATTLE_PLAYER_AHEAD;
  }
  if (lead < -CLEAR_LEAD) {
    return BATTLE_ENEMY_WINS;
  }
  return BATTLE_ENEMY_AHEAD;
}

/** @brief Runs an object's use script, then handles any screen change it asked for.
 *  @note DOS VA 0x7696e, 63 bytes. */
void ai_use_object(Object *object)
{
  if (object != 0) if (object->entries[ENT_USE] != 0) {
    object_perform_action(object,0,0,-1,-1,-1);
  }
  ai_handle_pending_screen();
}

/** @brief Runs the ship object's n-th script entry once, and handles any screen change it asked for.
 *  @note DOS VA 0x769ad, 317 bytes. */
char ai_run_ship_script(CombatShip *ship,int number)
{
  ShipReport *report;
  Object *object;
  uint mask;
  ListNode *entry;
  MajorOrd *script;
  uint status;
  int count;

  char changed = 0;
  status = 0;
  count = 0;
  object = ship->object;
  report = &ship->systems->report;
  mask = 1 << number;
  if ((report->reported & mask) != 0) {
    return 0;
  }
  report->reported |= mask;
  for (entry = object->entries[0]; entry != 0; entry = entry->next) {
    if (entry->data != 0) {
      if (++count == number) {
        CTX event;

        event.action = ACTION_TALK_BATTLE;
        event.my = ship->object;
        event.other = -1;
        event.who = 0;
        event.x = -1;
        event.y = -1;
        script = (MajorOrd *)entry->data;
        if (script->condition != 0) {
          status |= result_check_condition(&event,script->condition);
          if (RESULT_FAILED(status) == 0) {
            result_run_list(&event,script->results);
          }
        }
        else {
          result_run_list(&event,script->results);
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
  CTX event;

  if ((((ship != 0) && (ship->object != 0)) && (ship->object->phaser != 0)) && (ship->systems != 0)) {
    BATTLE_EVENT(event, ship->object);
    if (ship->destroyed == 0) {
      if (0 < ship->strength && ship->strength < ship->max_strength) {
        if ((signed char)ship->object->phaser->stunned == (signed char)'\0') {
          ai_run_damaged_script(&event);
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
  g_pending_hail.conversation = -1;
  g_pending_hail.type = -1;
  g_pending_hail.object_id = -1;
  g_pending_hail.situation = -1;
  g_viewscr_trigger_arg = -1;
  return;
}

/** @brief Acts on the screen or hail that a script asked for during a battle; returns 1 when the viewscreen was shown. */
byte ai_handle_pending_screen(void)
{
  char changed = 0;
  int i;

  if (g_vmstate->screen == SCREEN_ENDING) if (g_vmstate->world == 0 || g_vmstate->world == WORLD_ENTERPRISE) {
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, g_vmstate->nextEntrance);
    g_reactor_warning_active = 1;
  }
  if (g_pending_hail.type != -1) switch (g_pending_hail.type) {
  case HAIL_ON_VIEWSCREEN:
    if ((g_combat_state->player->flags & SHIP_BLOWN_UP) ? 1 : 0) break;
    do {
      bridge_viewscreen_session(1,g_pending_hail.object_id);
      if (g_vmstate->screen == SCREEN_ENDING) if (g_vmstate->world == 0 || g_vmstate->world == WORLD_ENTERPRISE) {
        g_space_resume_requested = 0;
        anim_tactical_ai_disable();
        g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, g_vmstate->nextEntrance);
        g_space_resume_requested = 1;
        g_reactor_warning_active = 1;
      }
    } while (g_pending_hail.type == HAIL_ON_VIEWSCREEN && g_reactor_warning_active == 0);
    ai_restore_combat_screen();
    changed = 1;
    if (g_pending_hail.type != HAIL_END_COMBAT) break;
  case HAIL_END_COMBAT:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_pending_hail.conversation = -1;
    g_pending_hail.type = -1;
    g_pending_hail.situation = -1;
    g_pending_hail.object_id = -1;
    g_reactor_warning_active = 1;
    g_space_mode = SCREEN_BRIDGE;
    sounds_fade(FADE_OUT, FADE_SCREEN);
    cpputils_clear_screen(0);
    g_space_resume_requested = 1;
    break;
  case HAIL_BRIDGE_LINE:
    sound_cue_play(CUE_BEING_HAILED,1);
    break;
  case HAIL_TO_TACTICAL:
    ai_clear_hail();
    break;
  case HAIL_NEXT_BATTLE:
    g_space_resume_requested = 0;
    anim_tactical_ai_disable();
    g_space_resume_requested = 1;
    g_viewscr_trigger_arg = g_pending_hail.conversation;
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
        g_combat_state->ships[i]->cutscene_tick = g_game_clock + (3 - i) * SECONDS(5);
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
void ai_run_destroyed_script(CTX *event)
{
  if (event->my->phaser != 0) if (event->my->phaser->entries[2] != 0)
      if (((event->my->flags.packed & OBJ_DESTROYED_SCRIPT_RAN) ? 1 : 0) == 0) {
    result_run_entries(event,event->my->phaser->entries[2]);
    event->my->flags.packed |= OBJ_DESTROYED_SCRIPT_RAN;
    event->my->flags.packed &= ~OBJ_ACTIVE;
    ai_handle_pending_screen();
  }
}

/** @brief Runs an object's first-damage script once.
 *  @note Mac TrekGame.ppc: 0x11f548.
 *  @note DOS VA 0x7703a, 120 bytes. */
void ai_run_damaged_script(CTX *event)
{
  if (event->my->phaser->entries[0] != 0) if (((event->my->flags.packed & OBJ_DAMAGED_SCRIPT_RAN) ? 1 : 0) == 0) {
    result_run_entries(event,event->my->phaser->entries[0]);
    event->my->flags.packed |= OBJ_DAMAGED_SCRIPT_RAN;
    event->my->phaser->stunned = 1;
    ai_handle_pending_screen();
  }
}

/** @brief Runs the ship's n-th battle script once.
 *  @note Mac TrekGame.ppc: 0x11f5e8.
 *  @note DOS VA 0x770b2, 244 bytes. */
void ai_run_battle_script(CombatShip *ship,int number)
{
  ShipReport *report;
  uint status = 0;
  uint mask;

  if (ship->scripts[number] != 0) {
    report = &ship->systems->report;
    mask = 1 << number;
    if ((report->reported & mask) == 0) {
      CTX event;
      MajorOrd *script;

      report->reported |= mask;
      event.action = ENT_LOOK;
      event.my = ship->object;
      event.other = -1;
      event.who = 0;
      event.x = -1;
      event.y = -1;
      script = ship->scripts[number];
      if (script->condition != 0) {
        status |= result_check_condition(&event,script->condition);
        if (RESULT_FAILED(status) == 0) {
          result_run_list(&event,script->results);
        }
      }
      else {
        result_run_list(&event,script->results);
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
  case SCREEN_ENGINEERING:
    if (g_engineering_env != 0) {
      g_engineering_env->delegate_on = enabled;
      if (g_engineering_env->open == (char)0)
        mech_autopower_button(g_engineering_env->delegate_switch);
    }
    break;
  case SCREEN_TACTICAL:
    if (g_space_env != 0) {
      g_space_env->delegate_on = enabled;
      mech_space_toggle_button(g_space_env->toggles);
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
  sounds_set_master_volume(FULL_VOLUME);
  cpputils_clear_screen(0);
  if (g_ui_mode == SCREEN_ENGINEERING) {
    cpputils_show_picture("eng00a.pic",PICTURE_PALETTE | PICTURE_RESET_PALETTE);
  }
  else if (g_ui_mode == SCREEN_TACTICAL) {
    cpputils_show_picture("spc00a.pic",PICTURE_PALETTE | PICTURE_RESET_PALETTE);
    cpputils_fill_rect(g_space_view.left,g_space_view.top,g_space_view.right + -1,g_space_view.bottom + -1,0);
    screen_mark_dirty(g_space_view.left,g_space_view.top,g_space_view.right + -1,g_space_view.bottom + -1);
  }
  screen_mark_dirty(WHOLE_SCREEN);
  g_space_redraw = 1;
  return;
}


/** Temporary geometry and control state used while updating a ship's combat target. */

#define COMBAT_ADVICE_RANGE 6500.0f
#define COMBAT_AI_RELEASE_RANGE 58000.0f
#define COMBAT_AI_ENGAGE_RANGE 40000.0f
#define COMBAT_RETREAT_RANGE 50000.0f
#define COMBAT_PURSUIT_RANGE 15000.0f
#define COMBAT_MANEUVER_RANGE 75000.0f


/** Reassess combat targets, aim, advise the player, and schedule tactics updates.
 *  @note DOS VA 0x77324, 2955 bytes. */
void ai_update_combat_tactics(CombatShip *ship_address)
{
  CombatShip *target;
  float distance;
  int ship_index;
  char player_ship;

  player_ship = '\x01';
  char target_unavailable = 0;
  if (ship_address->ship_class != SHIP_STARBASE) {
    if (((ship_address->target == 0) || (ship_address->target->destroyed != 0)) || (g_space_target_id == BATTLE_HOLD_FIRE)) {
      if (ship_address->autopilot) {
        if (ship_address->tactics != 0) {
          if (ship_address->tactics_tick < g_game_clock) {
            ship_address->tactics->run_script();
            ship_address->tactics_tick = g_game_clock + SECOND_PART(16);
          }
        }
      }
    }
    else if (ship_address->combat_update_tick <= g_game_clock) {
      if (ship_address->ship_class != SHIP_ENTERPRISE) {
        player_ship = 0;
      }
      else {
        for (ship_index = 0; ship_index < g_combat_state->ship_count; ship_index++) {
          CombatShip *candidate;

          candidate = g_combat_state->ships[ship_index];
          if (candidate != ship_address->target) {
            if (candidate != ship_address) {
              if (!(candidate->flags & SHIP_FRIENDLY ? 1 : 0)) {
                if (!texture_ship_is_cloaked(candidate)) {
                  if (candidate->strength - ship_address->target->strength > MUCH_STRONGER) {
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
        if (target->flags & SHIP_FRIENDLY ? 1 : 0) {
          target_unavailable = '\x01';
        }
      }
      /* Compute the target range before handling aim and advice. */
      distance = vec_distance(ship_address->motion.position,target->motion.position);
      if ((ship_address->advice_tick < g_game_clock) && !target_unavailable) {
        ship_address->advice_tick = g_game_clock + SECONDS(5);
        if (distance < COMBAT_ADVICE_RANGE) {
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
        ShipMotion *motion;
        char aim_aligned;

        motion = &ship_address->motion;
        delta[0] = target->motion.position[0] - motion->position[0];
        delta[1] = motion->position[2] - target->motion.position[2];
        delta[2] = target->motion.position[1] - motion->position[1];
        lateral[0] = delta[2];
        lateral[1] = 0.0;
        lateral[2] = -delta[0];
        euler_to_matrix_zxy(motion->angles[0],motion->angles[1],motion->angles[2],rotation);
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
        aim_aligned = 0;
        if (yaw_or_spread > HALF_TURN - AIM_TOLERANCE && yaw_or_spread < HALF_TURN + AIM_TOLERANCE) {
          if (pitch < AIM_TOLERANCE || pitch > FULL_TURN - AIM_TOLERANCE) {
            aim_aligned = 1;
          }
        }
        else if (yaw_or_spread > FULL_TURN - AIM_TOLERANCE || yaw_or_spread < AIM_TOLERANCE) {
          if (pitch < AIM_TOLERANCE || pitch > FULL_TURN - AIM_TOLERANCE) {
            aim_aligned = 1;
          }
        }
        if (aim_aligned) {
          yaw_or_spread = (yaw_or_spread + pitch) >> 1;
          if (HALF_TURN < yaw_or_spread) {
            yaw_or_spread = FULL_TURN - yaw_or_spread;
          }
          yaw_or_spread = MIN(yaw_or_spread, WIDEST_SPREAD);
          if (!player_ship) {
            if (g_difficulty == DIFFICULTY_EASY) {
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
            PanelLabel *spread_label;
            PanelTextButton *spread_control;
            unsigned int spread_control_index;

            yaw_or_spread /= SPREAD_STEP;
            if (yaw_or_spread != 0) {
              yaw_or_spread++;
            }
            for (spread_control_index = FIRST_SPREAD_BUTTON; spread_control_index <= LAST_SPREAD_BUTTON; spread_control_index++) {
              spread_control = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[spread_control_index].text_button;
              if (spread_control->pressed != (signed char)'\0') {
                spread_control->pressed = 0;
                if (g_space_page == SPACE_PAGE_TORPEDOES) {
                  panel_button_draw((PanelButton *)spread_control);
                }
                break;
              }
            }
            yaw_or_spread = MIN(yaw_or_spread, LAST_SPREAD);
            yaw_or_spread = MAX(yaw_or_spread, 0);
            g_torpedo_spread = yaw_or_spread * SPREAD_STEP;
            spread_control = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[yaw_or_spread + FIRST_SPREAD_BUTTON].text_button;
            spread_control->pressed = 1;
            if (g_space_page == SPACE_PAGE_TORPEDOES) {
              panel_button_draw((PanelButton *)spread_control);
              spread_label = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[CONTROL_SPREAD_TEXT].label;
              cpputils_fill_rect(spread_label->left,spread_label->top,spread_label->right,spread_label->bottom,0);
              sprintf(spread_label->text,"%-2d",yaw_or_spread * SPREAD_DEGREES);
              mono_print("spread: %d\n",yaw_or_spread * SPREAD_DEGREES);
              label_draw(spread_label);
            }
          }
        }
      }
      if ((distance > COMBAT_AI_RELEASE_RANGE) && (g_ai_active != 0)) {
        anim_tactical_ai_disable();
      }
      else if (distance < COMBAT_AI_ENGAGE_RANGE && !target_unavailable) {
        if (g_ai_active == 0) {
          anim_tactical_ai_enable();
        }
      }
      else {
        ship_address->tactics_resume_tick = g_game_clock + SECONDS(20);
        if ((!(texture_ship_is_cloaked(target))) && !target_unavailable) {
          ship_address->waypoint[0] = target->motion.position[0];
          ship_address->waypoint[1] = target->motion.position[1];
          ship_address->waypoint[2] = target->motion.position[2];
          ship_address->has_waypoint = 1;
        }
        ship_address->motion.desired_speed = 999.0f;
      }
      if (ship_address->assessment_tick < g_game_clock) {
        ship_address->assessment_tick = g_game_clock + SECONDS(5);
        if (target->strength > ship_address->strength * 3 && ship_address->strength <= WEAK_STRENGTH) {
          if (vec_distance(ship_address->motion.position,target->motion.position) < COMBAT_RETREAT_RANGE) {
          if ((!!player_ship) && !target_unavailable) {
            ai_warp_out_if_target_alive(ship_address);
          }
          else {
            mono_print("Get me outa here.\n");
          }
          ship_address->tactics_resume_tick = g_game_clock + RETREAT_PAUSE;
          return;
          }
        }
        if (target->explode_tick != 0) {
          ship_address->tactics_resume_tick = g_game_clock + SECONDS(10);
          if (!target_unavailable && (SECONDS(5) < target->explode_tick - g_game_clock)) {
            anim_sudden_impact(ship_address);
            weapons_fire_torpedo(ship_address,1,WIDE_SPREAD);
          }
          else if (player_ship) {
            ai_warp_out_if_target_alive(ship_address);
          }
          else {
            mono_print("Get me outa here.\n");
          }
        }
        else if ((ship_address->flags & SHIP_DISABLED ? 1 : 0) && !target_unavailable) {
          mono_print("%s is gonna be nuked.\n",ship_address);
          anim_face_strongest_shield(ship_address);
          ship_address->tactics_resume_tick = g_game_clock + SECONDS(10);
        }
        else if ((target->flags & SHIP_DISABLED ? 1 : 0) && !target_unavailable) {
          mono_print("%s is lame.\n",target);
          anim_sudden_impact(ship_address);
          ship_address->tactics_resume_tick = g_game_clock + SECONDS(10);
        }
        else {
          if (ship_address->autopilot) {
            if (ship_address->tactics) {
              if (ship_address->tactics_resume_tick < g_game_clock) {
                if (ship_address->tactics_tick < g_game_clock) {
                  ship_address->tactics_tick = g_game_clock + SECOND_PART(16);
                  ship_address->tactics->run_script();
                }
              }
            }
          }
          else if (player_ship) {
            if (ship_address->tactics && g_tactic_unlocked) {
              g_combat_state->player->tactics->delegate_control();
            }
          }
          if (distance > COMBAT_PURSUIT_RANGE) {
            ship_address->tactics_resume_tick = g_game_clock + SECONDS(10);
            if ((!(texture_ship_is_cloaked(target))) && !target_unavailable) {
              ship_address->waypoint[0] = target->motion.position[0];
              ship_address->waypoint[1] = target->motion.position[1];
              ship_address->waypoint[2] = target->motion.position[2];
              ship_address->has_waypoint = 1;
            }
            ship_address->motion.desired_speed = 700.0f;
            return;
          }
          if ((distance > COMBAT_MANEUVER_RANGE) && !target_unavailable) {
            ship_address->motion.desired_speed = 500.0f;
            ai_aim_beside_target(ship_address,distance);
                return;
          }
        }
      }
      else if (ship_address->autopilot) {
        if (ship_address->tactics != 0) {
          if (ship_address->tactics_resume_tick < g_game_clock) {
            if (ship_address->tactics_tick < g_game_clock) {
              ship_address->tactics_tick = g_game_clock + SECOND_PART(16);
              ship_address->tactics->run_script();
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
  float mat[12];
  int n;
  float v[3];
  CombatShip *t;
  int bits;

  t = ship->target;
  if (t == 0 || t->destroyed != 0 || ((t->flags & SHIP_BLOWN_UP) ? 1 : 0)) return;
  {
    {
      if (!texture_ship_is_cloaked(t)) {
        bits = t->systems->weakest_shield();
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
        euler_to_matrix(t->motion.angles[0], t->motion.angles[1], t->motion.angles[2], mat);
        vec_mul_matrix(out, v, mat);
        ship->waypoint[0] = t->motion.position[0] + out[0];
        ship->waypoint[1] = t->motion.position[1] + out[2];
        ship->waypoint[2] = t->motion.position[2] - out[1];
        ship->has_waypoint = 1;
      }
    }
  }
}

/* ---- the globals that this module owns ---- */
ReadinessDisplayUpdate display_status_bands[11] = {ai_power_readiness_0,
    ai_power_readiness_10, ai_power_readiness_20,
    ai_power_readiness_30, ai_power_readiness_40,
    ai_power_readiness_50, ai_power_readiness_60,
    ai_power_readiness_70, ai_power_readiness_80,
    ai_power_readiness_90, ai_power_readiness_100};
int g_ai_reserve_units[8] = {21, 22, 10, 11, 12, 17, 18, 35};
int g_ai_secondary_units[9] = {13, 14, 24, 26, 27, 28, 30, 31, 35};
int g_ai_tertiary_units[6] = {8, 9, 16, 20, 19, 35};
int g_ai_weapon_units[6] = {13, 14, 15, 16, 19, 35};
int g_ai_sensor_phaser_units[5] = {9, 29, 17, 18, 35};
int g_ai_auxiliary_units[4] = {20, 8, 24, 35};
int g_ai_shield_units[12] = {0, 6, 1, 7, 5, 3, 4, 2, 10, 11, 29, 35};
int g_ai_side_impulse_units[4] = {12, 30, 31, 35};
int g_ai_computer_warp_units[4] = {24, 27, 28, 35};
int g_ai_all_units[33] = {0, 6, 1, 7, 2, 4, 5, 3, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
    30, 31, 35};
