/** @file damage.cpp */


#include "minmax.h"
#include "codes.h"
#include "geoload.h"
#include "clock.h"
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
#include "audio.h"
#include "camera.h"
#include "crt.h"
#include "damage.h"
#include "diff.h"
#include "fx.h"
#include "scanner.h"
#include "shiploop.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "string_casts.h"
#include "cues.h"
#define WRECKED_TIMES 3.0f               /**< damage given to a unit that is wrecked, in its capacities */
#define LEAKS_BELOW 80.0                 /**< percent: a weaker shield lets part of a hit through */
#define DAMAGE_CLASSES 4
#define SHIELD_HOLDS 40                  /**< a shield with this much power takes any hit */
#define MOST_FRAMES_COUNTED 30           /**< a beam's damage each frame is smaller at more frames a second, up to this */
#define BEAM_WEAR 35
#define TORPEDO_PASSES 20                /**< a torpedo goes through a shield with less power, */
#define TORPEDO_DRAIN 25                 /**< and takes this from a stronger one */
#define WRECKED_PENALTY 25               /**< added to the roll when the shield's unit is broken twice over */
#define DECKS_A_GROUP 8
#define BLAST_NO_EFFECT 20               /**< rolls below this do nothing, */
#define BLAST_DESTROYS 60                /**< and those below this destroy the unit */
enum LeakScale { LEAK_FULL, LEAK_HALF, LEAK_QUARTER };   /* how much a shield lets through; only LEAK_FULL is ever asked for */
#define ROLLED_UNDER(percent) ((int)util_random_below(100) < (percent))

/* The command of damage_modify_system is a DamageCommand, or a damage level with a bit that says so. */
#define DAMAGE_TO_LEVEL 0xf00
#define DAMAGE_LEVEL 0xff
/** Takes a unit's power away and fills up its damage. */
#define DESTROY_UNIT(unit) \
  unit->power = 0; \
  unit->power_setting = 0; \
  unit->damage = unit->damage_capacity


/** Scanner channel index of the current ship (ship->scanner_channel); indexes shield_scanner_deadlines and g_unit_damage_deadlines. [asm] (DOS 0x162a24) */
extern int g_scanner_channel;  /**< DOS 0x162a24 */

#define SHIELD_POWER_DIVISOR 1.334

/** Divisor of 0x123 (1 second) that gives the shield decay time limit; > 30 ticks required. [asm] (DOS 0x210e10) */
extern int g_frame_ticks;  /**< DOS 0x210e10 */

/** Per-scanner-channel deadline (dword array, +0x246 ticks after a unit hit). [asm] (DOS 0x210b14) */
extern int g_unit_damage_deadlines[];  /**< DOS 0x210b14 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */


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
  EngineeringUnit *shield;
  EngineeringUnit *feedback_unit;
  EngineeringUnit *damaged_unit;
  ListNode *units;
  int unused_zero;   /**< +0x14 */
  int shield_number;
  int unit_group;
  CombatShip *ship;
  char play_audio;
};

/** Shield damage working record referenced from the damage module. [inf] (DOS 0x210af4) */
extern int shield_scanner_deadlines[];  /**< DOS 0x210af4 */


/** The player's ship when none is given. */

/** Shows a unit without power, if it has a gauge. */
#define CLEAR_POWER_GAUGE(unit) \
    if (unit->power_gauge != 0) { \
      unit->power_gauge->marker = 0; \
      unit->power_gauge->value = 0; \
    }

/** Shakes the units of a list, and has the damage reported on the player's ship. */
#define CONCUSSION(units) \
      concussed_unit = damage_unit_concussion(units); \
      if (concussed_unit != 0 && is_player) { \
        damage_play_unit_alert(concussed_unit); \
      }

/** @brief Absorbs a hit with the selected shield and distributes any damage that gets through.
 *  @note DOS VA 0x6d830, 1735 bytes. */
void SHIPUNIT::apply_beam_hit(int shield_number, int hit_power)
{
  ShieldHitState state;

  state.shield = 0;
  state.shield_index = 0;
  state.feedback_unit = 0;
  state.damaged_unit = 0;
  state.units = 0;
  state.unused_zero = 0;
  state.shield_number = 0;
  state.play_audio = 0;
  state.ship = this->ship;
  if (state.ship->ship_class == SHIP_ENTERPRISE) {
    if (CLOCK_NOW() & 1)
      sound_cue_play(CUE_WE_ARE_HIT_WORF, 1);
    else
      sound_cue_play(CUE_WE_ARE_HIT_LAFORGE, 1);
    state.play_audio = 1;
  }

  g_scanner_channel = state.ship->slot;
  if ((shield_scanner_deadlines[g_scanner_channel] - g_game_clock) > 0)
    state.scanner_delay = shield_scanner_deadlines[g_scanner_channel] - g_game_clock;
  else
    state.scanner_delay = -(shield_scanner_deadlines[g_scanner_channel] - g_game_clock);
  if (state.scanner_delay > SECONDS(15))
    shield_scanner_deadlines[g_scanner_channel] = g_game_clock;

  for (state.section_index = 0; state.section_index < this->unit_count; state.section_index++) {
    if (this->units[state.section_index].type == UNIT_SHIELD) {
      if (state.shield_number == shield_number) {
        state.shield = &this->units[state.section_index];
        state.shield_index = state.section_index;
        break;
      }
      state.shield_number++;
    }
  }

  if (state.shield) {
    if (state.shield->power >= SHIELD_HOLDS || state.shield->power < (hit_power >> 1)) {
    if (state.shield->power >= hit_power) {
      state.shield->power -= hit_power;
      if (state.play_audio)
        sound_cue_play(CUE_SHIELDS_HOLDING, 1);
      if (shield_scanner_deadlines[g_scanner_channel] < g_game_clock) {
        sprintf(state.message, "Shield %s holding at %4.2f", state.shield->name,
                     state.shield->power / SHIELD_POWER_DIVISOR);
        scanner_add_message(g_scanner_channel, state.message);
        shield_scanner_deadlines[g_scanner_channel] = g_game_clock + SECONDS(3);
      }
      if ((int)util_random_below(100) < damage_leak_chance(LEAK_FULL, state.shield->power)) {
        state.units = units_filter_by_zone(this->zones[state.shield_index], 0);
        state.feedback_unit = damage_unit_concussion(state.units);
        if (state.feedback_unit && state.play_audio)
          damage_play_unit_alert(state.feedback_unit);
        camera_request(state.ship, CAMERA_ON_SHIP_HIT, state.ship->view_flags | CAMERA_RANK_HIT);
      } else if (state.play_audio) {
        sound_cue_play(CUE_NO_DAMAGE, 0);
      }
      ai_ship_reports(state.ship);
    } else {
      fx_explosion_start(state.ship);
      if (state.ship->damage_effects)
        fx_apply_damage_texture(state.ship, util_random_below(state.ship->damage_effects->count - 1));
      if (state.play_audio) {
        if (CLOCK_NOW() & 1)
          units_control_audio("hullhit1.mac", UNIT_AUDIO_STREAM, SPEAKER_SOUND, 1, shiploop_get_sound_volume());
        else
          units_control_audio("hullhit2.mac", UNIT_AUDIO_STREAM, SPEAKER_SOUND, 1, shiploop_get_sound_volume());
      }

      hit_power -= state.shield->power;
      state.shield->power = 0;
      state.shield->power_setting = 0;
      if (shield_scanner_deadlines[g_scanner_channel] < g_game_clock) {
        sprintf(state.message, "Shield %s penetrated.", state.shield->name);
        scanner_add_message(g_scanner_channel, state.message);
        shield_scanner_deadlines[g_scanner_channel] = g_game_clock + SECONDS(2);
      }

      state.unit_group = 0;
      do {
        state.units = units_filter_by_zone(this->zones[state.shield_index], state.unit_group);
        if (state.units) {
          if (SECONDS(1) / g_frame_ticks > MOST_FRAMES_COUNTED)
            state.decay_limit = MOST_FRAMES_COUNTED;
          else
            state.decay_limit = SECONDS(1) / g_frame_ticks;
          if (state.decay_limit < 1) {
            state.bounded_decay = 1;
          } else {
            if (SECONDS(1) / g_frame_ticks > MOST_FRAMES_COUNTED)
              state.maximum_decay = MOST_FRAMES_COUNTED;
            else
              state.maximum_decay = SECONDS(1) / g_frame_ticks;
            state.bounded_decay = state.maximum_decay;
          }

          state.damage_amount = BEAM_WEAR - state.bounded_decay;
          state.absorbed_damage = (int)(util_random_below(state.damage_amount) + util_random_below(state.damage_amount) +
                                       util_random_below(state.damage_amount)) / 3;
          hit_power -= state.absorbed_damage;
          if (hit_power <= 0)
            break;

          state.damaged_unit = units_pick_random_target(state.units);
          if (state.damaged_unit) {
            state.damage_amount = (int)(((int)(util_random_below(state.damaged_unit->damage_capacity) +
                util_random_below(state.damaged_unit->damage_capacity) + util_random_below(state.damaged_unit->damage_capacity)) / 3) * (double)((int)((double)hit_power / (state.damaged_unit->weight * 2)) >> 1));
            if (state.damage_amount < state.damaged_unit->minimum_damage)
              state.damage_amount = state.damaged_unit->minimum_damage;
            if (state.damage_amount > state.damaged_unit->damage_capacity)
              state.damage_amount = state.damaged_unit->damage_capacity;
            sprintf(state.message, "Unit %s damaged", state.damaged_unit->name);
            scanner_add_message(g_scanner_channel, state.message);
            camera_request(this->ship, CAMERA_ON_SHIP_HIT, state.ship->view_flags | CAMERA_RANK_HIT);
            state.damaged_unit->damage += state.damage_amount;
            if (state.damaged_unit->damage > state.damaged_unit->damage_capacity)
              state.damaged_unit->damage = state.damaged_unit->damage_capacity;
            state.damaged_unit->power = 0;
            hit_power -= state.damaged_unit->weight;
            state.damaged_unit->weight = 1;
            CLEAR_POWER_GAUGE(state.damaged_unit);
            if (state.play_audio)
              damage_play_unit_alert(state.damaged_unit);
          }
          lists_free(state.units, 0);
          state.units = 0;
        }
        state.unit_group++;
      } while (hit_power > 0 && state.unit_group < DAMAGE_CLASSES);
      if (hit_power > 0)
        this->roll_system_failures(1);
      ai_ship_reports(state.ship);
    }
    }
  }
}

/** @brief Apply a photon torpedo hit to a ship shield, handling repulsion, penetration, and deck/unit damage.
 *  @note [asm] DOS VA 0x6def7, 1659 bytes. */
void SHIPUNIT::apply_torpedo_hit(int shield_num, int unused_arg)
{
  char msg_buf[80];
  uint unit_idx;
  int found_shields;
  uint shield_idx;
  EngineeringUnit *shield_unit;
  EngineeringUnit *hit_unit;
  int unused_zero;
  EngineeringUnit *concussed_unit;
  ListNode *slot_list;
  CombatShip *ship_obj;
  signed char is_player;

  shield_unit = 0;
  shield_idx = 0;
  found_shields = 0;
  hit_unit = 0;
  unused_zero = 0;
  concussed_unit = 0;
  slot_list = 0x0;
  is_player = 0;
  ship_obj = this->ship;
  if (ship_obj->ship_class == SHIP_ENTERPRISE) {
    sound_cue_play(CUE_WE_ARE_HIT_WORF, 1);
    is_player = 1;
  }
  g_scanner_channel = ship_obj->slot;
  found_shields = 0;
  for (unit_idx = 0; unit_idx < this->unit_count; unit_idx++) {
    if (this->units[unit_idx].type == UNIT_SHIELD) {
      if (found_shields == shield_num) {
        shield_unit = &this->units[unit_idx];
        shield_idx = unit_idx;
        break;
      }
      found_shields++;
    }
  }
  if (shield_unit == 0) {
    return;
  }
  if (shield_unit->power < TORPEDO_PASSES) {
    int roll;
    if (g_unit_damage_deadlines[g_scanner_channel] < g_game_clock) {
      sprintf(msg_buf, "Photon torpedo penetrated %s\n", shield_unit);
      scanner_add_message(g_scanner_channel, msg_buf);
      g_unit_damage_deadlines[g_scanner_channel] = g_game_clock + SECONDS(2);
    }
    roll = util_random_below(100);
    if (shield_unit->damage_capacity * 2 < shield_unit->damage) {
      roll += WRECKED_PENALTY;
    }
    if (ship_obj->damage_effects != 0) {
      fx_apply_damage_texture(ship_obj, util_random_below(ship_obj->damage_effects->count - 1));
    }
    if (is_player) {
      if (CLOCK_NOW() & 1) {
        units_control_audio("hullhit1.mac", UNIT_AUDIO_STREAM, SPEAKER_SOUND, 1, shiploop_get_sound_volume());
      } else {
        units_control_audio("hullhit2.mac", UNIT_AUDIO_STREAM, SPEAKER_SOUND, 1, shiploop_get_sound_volume());
      }
    }
    int deck_group;
#if defined(FIX_1995_BUGS)
    deck_group = 2;   /* the original leaves it unset when the ship's core is hit or the roll is 75, or when the shield is nearly gone */
#endif
    if (shield_unit->damage >= shield_unit->damage_capacity - 5 /* nearly gone */ &&
        ((0.0f < ship_obj->motion.speed) ? ship_obj->motion.speed : -ship_obj->motion.speed) < 1.0) {
      if (roll < 50 /* percent */) {
        camera_request(ship_obj, CAMERA_ON_SHIP_DESTROYED, ship_obj->view_flags | CAMERA_RANK_DESTROYED);
        fx_ship_destroyed(ship_obj);
        ai_ship_reports(ship_obj);
        return;
      }
    } else if (roll < 25) {
      deck_group = 0;
      sprintf(msg_buf, "Photon penetration of deck %d.", util_random_below(DECKS_A_GROUP));
      scanner_add_message(g_scanner_channel, msg_buf);
      slot_list = units_filter_by_zone(this->zones[shield_idx], deck_group);
      CONCUSSION(slot_list);
    } else if (roll < 50 /* percent */) {
      deck_group = 1;
      sprintf(msg_buf, "Photon penetration of deck %d.", util_random_below(DECKS_A_GROUP) + DECKS_A_GROUP);
      scanner_add_message(g_scanner_channel, msg_buf);
      slot_list = units_filter_by_zone(this->zones[shield_idx], 0);
      CONCUSSION(slot_list);
      slot_list = units_filter_by_zone(this->zones[shield_idx], deck_group);
      CONCUSSION(slot_list);
    } else if (roll < 75) {
      deck_group = 2;
      sprintf(msg_buf, "Photon penetration of deck %d.", util_random_below(DECKS_A_GROUP) + 2 * DECKS_A_GROUP);
      scanner_add_message(g_scanner_channel, msg_buf);
      slot_list = units_filter_by_zone(this->zones[shield_idx], deck_group);
      CONCUSSION(slot_list);
    } else if (roll > 75) {
      scanner_add_message(g_scanner_channel, "Photon penetration of ship core.");
      this->roll_system_failures(0);
    }
    slot_list = units_filter_by_zone(this->zones[shield_idx], deck_group);
    if (slot_list == 0x0) {
      ai_ship_reports(ship_obj);
      return;
    }
    hit_unit = units_pick_random_target(slot_list);
    if (hit_unit == 0) {
      ai_ship_reports(ship_obj);
      return;
    }
    roll = util_random_below(100);
    if (roll < BLAST_NO_EFFECT) {
      scanner_add_message(g_scanner_channel, "Weapon blast was ineffective.");
      ai_ship_reports(ship_obj);
      return;
    }
    if (roll < BLAST_DESTROYS) {
      hit_unit->damage = hit_unit->damage_capacity;
      hit_unit->power = 0;
    } else {
      hit_unit->damage += (int)(util_random_below(hit_unit->damage_capacity) +
                                         util_random_below(hit_unit->damage_capacity) +
                                         util_random_below(hit_unit->damage_capacity)) / 3;
      hit_unit->power = 0;
    }
    sprintf(msg_buf, "Unit %s damaged by photon blast.", hit_unit);
    scanner_add_message(g_scanner_channel, msg_buf);
    camera_request(ship_obj, CAMERA_ON_SHIP_HIT, ship_obj->view_flags | CAMERA_RANK_HIT);
  } else {
    shield_unit->power -= TORPEDO_DRAIN;
    if (g_unit_damage_deadlines[g_scanner_channel] < g_game_clock) {
      sprintf(msg_buf, "Photon torpedo repelled by %s\n", shield_unit, shield_unit->power);
      scanner_add_message(g_scanner_channel, msg_buf);
      g_unit_damage_deadlines[g_scanner_channel] = g_game_clock + SECONDS(2);
    }
    if (is_player) {
      if (CLOCK_NOW() & 1) {
        sound_cue_play(CUE_NO_DAMAGE, 0);
      } else {
        sound_cue_play(CUE_SHIELDS_HOLDING, 0);
      }
    }
  }
  ai_ship_reports(ship_obj);
}

/** @brief Apply concussion damage to a secondary unit from a torpedo blast.
 *  @note [asm] DOS VA 0x6e572, 222 bytes. */
EngineeringUnit *damage_unit_concussion(ListNode *slot)
{
  EngineeringUnit *unit;
  int amount;
  char msg_buf[80];

  unit = units_pick_random_target(slot);
  if (unit == 0 || unit->type == UNIT_LIFE_SUPPORT) {
    return 0;
  }
  amount = unit->minimum_damage;
  amount += util_random_below(amount);
  unit->damage += amount;
  unit->power = 0;
  CLEAR_POWER_GAUGE(unit);
  sprintf(msg_buf, "Unit %s damaged by concussion.", unit);
  scanner_add_message(g_scanner_channel, msg_buf);
  if (unit->damage > unit->damage_capacity) {
    unit->damage = unit->damage_capacity;
  }
  return unit;
}

/** @brief Roll for catastrophic system failures (shields, phasers, all systems, reactors, or destruction).
 *  @note Mac TrekGame.ppc: 0x123004.
 *  @note [asm] DOS VA 0x6e650, 1617 bytes. */
void SHIPUNIT::roll_system_failures(int check_fps)
{
  CombatShip *ship_obj;
  EngineeringUnit *unit;
  uint unit_idx;
  bool is_player = false;

  ship_obj = this->ship;
  if (this == g_player_systems) {
    is_player = true;
  }
  if (check_fps != 0) {
    int fps = SECONDS(1) / *&g_frame_ticks;
    fps = MAX(1, fps);
    fps = MIN(MOST_FRAMES_COUNTED, fps);
    if ((int)util_random_below(0x1e) > 0x28 - fps) {
      return;
    }
  }
  if (ROLLED_UNDER(20)) {
    scanner_add_message(g_scanner_channel, "Shields temporarily offline");
    camera_request(this->ship, CAMERA_ON_SHIP_HIT, ship_obj->view_flags | CAMERA_RANK_HIT);
    if (is_player) {
      sound_cue_play(CUE_SHIELDS_FAILED, 0);
    } else {
      sound_cue_play(CUE_ENEMY_SHIELDS_FAILING, 0);
    }
    for (unit_idx = 0; unit_idx < this->unit_count; unit_idx++) {
      unit = &this->units[unit_idx];
      if (unit->type == UNIT_SHIELD) {
        unit->power = 0;
        unit->power_setting = 0;
        if (util_random_below(8) == 3) {
          unit->damage = util_random_below(unit->damage_capacity);
        }
        CLEAR_POWER_GAUGE(unit);
      }
    }
  }
  if (ROLLED_UNDER(20)) {
    scanner_add_message(g_scanner_channel, "Phasers offline");
    for (unit_idx = 0; unit_idx < this->unit_count; unit_idx++) {
      unit = &this->units[unit_idx];
      if (unit->type == UNIT_PHASER) {
        DESTROY_UNIT(unit);
        if (ship_obj->damage_effects != 0) {
          fx_apply_damage_texture(ship_obj, util_random_below(ship_obj->damage_effects->count - 1));
        }
        CLEAR_POWER_GAUGE(unit);
      }
    }
    if (is_player) {
      sound_cue_queue(CUE_PHASER_BANKS_DESTROYED, 0);
    }
  }
  if (ROLLED_UNDER(15)) {
    scanner_add_message(g_scanner_channel, "All major systems offline");
    camera_request(this->ship, CAMERA_ON_SHIP_HIT, ship_obj->view_flags | CAMERA_RANK_HIT);
    if (is_player) {
      sound_cue_play(CUE_DAMAGE_ALL_DECKS, 1);
      sound_cue_queue(CUE_WE_HAVE_EMERGENCY, 1);
    } else {
      sound_cue_play(CUE_ENEMY_MAJOR_DAMAGE, 0);
    }
    for (unit_idx = 0; unit_idx < this->unit_count; unit_idx++) {
      unit = &this->units[unit_idx];
      if (ship_obj->damage_effects != 0) {
        fx_apply_damage_texture(ship_obj, util_random_below(ship_obj->damage_effects->count - 1));
        fx_apply_damage_texture(ship_obj, util_random_below(ship_obj->damage_effects->count - 1));
      }
      if (unit->type != UNIT_POWER_GRID && unit->type != UNIT_WARP_CORE &&
          unit->type != UNIT_FUSION_REACTOR && unit->type != UNIT_IMPULSE &&
          unit->type != UNIT_LIFE_SUPPORT && unit->type != UNIT_WARP) {
        DESTROY_UNIT(unit);
        CLEAR_POWER_GAUGE(unit);
      } else {
        unit->power = 0;
        unit->power_setting = 0;
        unit->damage = util_random_below(unit->damage_capacity >> 1);
        CLEAR_POWER_GAUGE(unit);
      }
    }
  }
  if (ROLLED_UNDER(20)) {
    scanner_add_message(g_scanner_channel, "Warp reactor down");
    camera_request(this->ship, CAMERA_ON_SHIP_HIT, ship_obj->view_flags | CAMERA_RANK_HIT);
    if (this->ship_class == SHIP_ENTERPRISE) {
      unit = &this->units[ENT_WARP_CORE];
    } else {
      unit = &this->units[SHIP_WARP_CORE];
    }
    DESTROY_UNIT(unit);
    if (is_player) {
      sound_cue_play(CUE_REACTORS_FAILING, 0);
    }
    CLEAR_POWER_GAUGE(unit);
  }
  if (ROLLED_UNDER(20)) {
    scanner_add_message(g_scanner_channel, "Fusion reactor down");
    camera_request(this->ship, CAMERA_ON_SHIP_HIT, ship_obj->view_flags | CAMERA_RANK_HIT);
    if (this->ship_class == SHIP_ENTERPRISE) {
      unit = &this->units[ENT_FUSION_REACTOR];
    } else {
      unit = &this->units[SHIP_FUSION_REACTOR];
    }
    DESTROY_UNIT(unit);
    if (is_player) {
      sound_cue_play(CUE_REACTORS_FAILING, 0);
    }
    CLEAR_POWER_GAUGE(unit);
  }
  if (ROLLED_UNDER(15)) {
    camera_request(ship_obj, CAMERA_ON_SHIP_DESTROYED, ship_obj->view_flags | CAMERA_RANK_DESTROYED);
    fx_ship_destroyed(ship_obj);
  }
  ai_ship_reports(ship_obj);
}

/** @brief Chance (percent) that a hit leaks through a shield with this much power; three scales by mode. */
int damage_leak_chance(unsigned int mode, int value)
{
  float r;
  float v = value;
  switch (mode) {
  case LEAK_FULL:
    r = (LEAKS_BELOW - v) * 0.3125;
    r = r + 25.0f;
    break;
  case LEAK_HALF:
    r = (LEAKS_BELOW - v) * 0.15625;
    r = r + 12.5f;
    break;
  case LEAK_QUARTER:
    r = (LEAKS_BELOW - v) * 0.078125;
    break;
  }
  return r;
}

/** @brief Apply a damage modification command to all units of a ship system type (or wildcard 0x100e).
 *  @note [asm] DOS VA 0x6ed42, 481 bytes. */
void damage_modify_system(SHIPUNIT *ship_ptr, int system_type, int cmd)
{
  uint unit_idx;
  EngineeringUnit *units;

  DEFAULT_SHIP(ship_ptr);
  units = ship_ptr->units;
  if ((system_type > 0 && system_type < UNIT_POWER_GRID + 1) || system_type == UNIT_ANY) {
    if ((cmd & DAMAGE_TO_LEVEL) != 0) {
      for (unit_idx = 0; unit_idx < ENT_UNIT_COUNT; unit_idx++) {
        if (units[unit_idx].type == system_type || system_type == UNIT_ANY) {
          units[unit_idx].damage = cmd & DAMAGE_LEVEL;
          units[unit_idx].power = 0;
        }
      }
    } else {
      for (unit_idx = 0; unit_idx < ENT_UNIT_COUNT; unit_idx++) {
        if (units[unit_idx].type == system_type || system_type == UNIT_ANY) {
          units[unit_idx].power = 0;
          switch (cmd) {
          case DAMAGE_REPAIR:
            units[unit_idx].damage = 0;
            break;
          case DAMAGE_DESTROY:
            units[unit_idx].damage = units[unit_idx].damage_capacity;
            break;
          case DAMAGE_ADD:
            units[unit_idx].damage += (int)((float)units[unit_idx].damage_capacity * WRECKED_TIMES);
            break;
          case DAMAGE_REMOVE:
            units[unit_idx].damage -= (int)(units[unit_idx].damage_capacity * WRECKED_TIMES);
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
int damage_get_system_average(SHIPUNIT *ship_ptr, int system_type)
{
  uint unit_idx;
  EngineeringUnit *units;
  int match_count;
  int damage_sum;
  int avg_damage;

  match_count = 0;
  damage_sum = 0;
  avg_damage = 0;
  DEFAULT_SHIP(ship_ptr);
  units = ship_ptr->units;
  if (system_type == UNIT_ANY) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n",
               "Cannot perform DamageGetSystem using wildcard system.\n",
               "..\\engineer\\damage.cpp", 0x477);
  }
  for (unit_idx = 0; unit_idx < ship_ptr->unit_count; unit_idx++) {
    if (units[unit_idx].type == system_type) {
      match_count++;
      damage_sum += units[unit_idx].damage;
    }
  }
  if (match_count != 0) {
    avg_damage = damage_sum / match_count;
  }
  return avg_damage;
}

/** @brief Apply debug or scripted damage modification command to a ship unit.
 *  @note [asm] DOS VA 0x6efec, 269 bytes. */
void damage_apply_command(SHIPUNIT *ship_ptr, int unit_idx, int cmd)
{
  EngineeringUnit *units;
  EngineeringUnit *unit;

  DEFAULT_SHIP(ship_ptr);
  units = ship_ptr->units;
  unit = &units[unit_idx];
  if (unit_idx > -1 && unit_idx < (int)ship_ptr->unit_count) {
    if ((cmd & DAMAGE_TO_LEVEL) != 0) {
      unit->damage = (int)(unit->damage_capacity * (float)(cmd & DAMAGE_LEVEL));
    } else {
      switch (cmd) {
      case DAMAGE_REPAIR:
        unit->damage = 0;
        break;
      case DAMAGE_DESTROY:
        unit->damage = unit->damage_capacity;
        break;
      case DAMAGE_ADD:
        unit->damage += (int)(unit->damage_capacity * WRECKED_TIMES);
        break;
      case DAMAGE_REMOVE:
        unit->damage -= (int)(unit->damage_capacity * WRECKED_TIMES);
        break;
      }
    }
  }
}

/** @brief Return the current damage value of a specific unit index on a ship.
 *  @note [asm] DOS VA 0x6f0f9, 120 bytes. */
int damage_get_unit_damage(SHIPUNIT *ship_ptr, int unit_idx)
{
  EngineeringUnit *units;

  DEFAULT_SHIP(ship_ptr);
  units = ship_ptr->units;
  if (unit_idx > -1 && unit_idx < (int)ship_ptr->unit_count) {
    return units[unit_idx].damage;
  }
  mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n",
             "Invalid unit id for GetUnitDamage()\n",
             "..\\engineer\\damage.cpp", 0x4c2);
  return 0;
}

/** @brief Returns a list of the ship's damaged units; ship 0 is the player's.
 *  @note DOS VA 0x6f171, 128 bytes. */
ListNode * damage_list_damaged_units(SHIPUNIT *self)

{
  EngineeringUnit *units;
  ListNode *list;
  uint i;
  
  list = 0x0;
  DEFAULT_SHIP(self);
  units = self->units;
  for (i = 0; i < self->unit_count; i++) {
    if (units[i].damage != 0) {
      list = lists_push_front(list,units[i].name);
    }
  }
  return list;
}

/** @brief Returns the unit's current power as a percentage of its maximum. */
int damage_unit_power_percent(EngineeringUnit *unit)
{
  return (int)(unit->power / (double)unit->max_power * 100.0);
}


/** @brief Compute overall impulse/propulsion efficiency rating (0..100) for a ship.
 *  @note Mac TrekGame.ppc: 0x1239d0.
 *  @note [asm] DOS VA 0x6f223, 576 bytes. */
int damage_propulsion_rating(SHIPUNIT *ship_ptr)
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

  DEFAULT_SHIP(ship_ptr);
  if (ship_ptr == g_player_systems) {
    reactor_a = damage_unit_power_percent(&ship_ptr->units[ENT_WARP_CORE]);
    reactor_a += (reactor_a >> 2) + (reactor_a >> 3);
    control_a = damage_unit_power_percent(&ship_ptr->units[ENT_PORT_WARP]);
    control_b = damage_unit_power_percent(&ship_ptr->units[ENT_STARBOARD_WARP]);
    reactor_b = damage_unit_power_percent(&ship_ptr->units[ENT_FUSION_REACTOR]);
    reactor_b += (reactor_b >> 2) + (reactor_b >> 3);
    engine_a = damage_unit_power_percent(&ship_ptr->units[ENT_MAIN_IMPULSE]);
    engine_b = damage_unit_power_percent(&ship_ptr->units[ENT_PORT_IMPULSE]);
    engine_c = damage_unit_power_percent(&ship_ptr->units[ENT_STARBOARD_IMPULSE]);
  } else {
    engine_a = engine_b = engine_c = damage_unit_power_percent(&ship_ptr->units[SHIP_IMPULSE]);
    control_a = control_b = damage_unit_power_percent(&ship_ptr->units[SHIP_WARP]);
    reactor_b = damage_unit_power_percent(&ship_ptr->units[SHIP_FUSION_REACTOR]);
    reactor_a = damage_unit_power_percent(&ship_ptr->units[SHIP_WARP_CORE]);
  }
  base_rating = ((control_a + control_b >> 1) * reactor_a) / 100;
  base_rating = MIN(base_rating, 100);
  if (base_rating == 0) {
    return 0;
  }
  aux_rating = (MAX(MAX(engine_a, engine_b), engine_c) * reactor_b) / 100;
  aux_rating = MIN(aux_rating, 100);
  return (base_rating + (base_rating + base_rating) + (base_rating >> 1) + (aux_rating >> 1)) >> 2;
}

/** @brief What the Enterprise's sensors can do, in percent: the long range sensor counts half, the other four an eighth each.
 *  @note Mac TrekGame.ppc: 0x123bb8.
 *  @note [asm] DOS VA 0x6f463, 165 bytes. */
int damage_sensor_rating(SHIPUNIT *ship_ptr)
{
  int rating;

  DEFAULT_SHIP(ship_ptr);
  rating = damage_unit_power_percent(&ship_ptr->units[ENT_LONG_RANGE_SENSOR]);
  rating <<= 2;
  rating += damage_unit_power_percent(&ship_ptr->units[ENT_LATERAL_SENSOR]);
  rating += damage_unit_power_percent(&ship_ptr->units[ENT_HULL_LATERAL_SENSOR]);
  rating += damage_unit_power_percent(&ship_ptr->units[ENT_LOWER_PLATFORM_SENSOR]);
  rating += damage_unit_power_percent(&ship_ptr->units[ENT_AFT_LATERAL_SENSOR]);
  rating >>= 3;
  return rating;
}

/** @brief What the best of the Enterprise's three computer cores can do, in percent.
 *  @note Mac TrekGame.ppc: 0x123c54.
 *  @note [asm] DOS VA 0x6f508, 177 bytes. */
int damage_best_computer_core(SHIPUNIT *ship_ptr)
{
  int u_a;
  int u_b;
  int u_c;

  DEFAULT_SHIP(ship_ptr);
  u_a = damage_unit_power_percent(&ship_ptr->units[ENT_ENGINEERING_COMPUTER]);
  u_b = damage_unit_power_percent(&ship_ptr->units[ENT_PORT_COMPUTER]);
  u_c = damage_unit_power_percent(&ship_ptr->units[ENT_STARBOARD_COMPUTER]);
  return MAX(MAX(u_a, u_b), u_c);
}

/** A ship's condition in percent from its engineering record: 100 less the damage ratios of the engine units (types
 *  13, 5, 6; x25) and weapon units (type 7; x50), the power draw against the pool (x25), plus all units' ratio (x25).
 *  0 for no record or a destroyed one (+0x4c, +0x24).
 *  @note DOS VA 0x6f5b9 [asm]. */
int SHIPUNIT::ship_condition()
{
  EngineeringUnit *units;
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
  if (this == 0)
    return 0;
  if (this->ship->destroyed != 0)
    return 0;
  units = this->units;
  for (i = 0; i < this->unit_count; i++) {
    if (units[i].type == UNIT_POWER_GRID || units[i].type == UNIT_FUSION_REACTOR ||
        units[i].type == UNIT_WARP_CORE) {
      engine_max += units[i].damage_capacity;
      engine_damage += units[i].damage;
    }
    if (units[i].type == UNIT_SHIELD) {
      weapon_max += units[i].damage_capacity;
      weapon_damage += units[i].damage;
    }
    max += units[i].damage_capacity;
    damage += units[i].damage;
    pool += units[i].max_power;
    draw += units[i].power;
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
void damage_play_unit_alert(EngineeringUnit *unit_ptr)
{
  if (unit_ptr != 0) {
    switch (unit_ptr->type) {
    case UNIT_PHASER:
      sound_cue_play(CUE_WARNING, 0);
      break;
    case UNIT_TORPEDO:
      sound_cue_play(CUE_DAMAGE_TORPEDO_BAY, 0);
      break;
    case UNIT_IMPULSE:
      sound_cue_play(CUE_DAMAGE_IMPULSE, 0);
      break;
    case UNIT_WARP:
      sound_cue_play(CUE_DAMAGE_WARP_ENGINES, 0);
      break;
    case UNIT_FUSION_REACTOR:
      sound_cue_play(CUE_REACTORS_FAILING, 0);
      break;
    case UNIT_WARP_CORE:
      sound_cue_play(CUE_REACTORS_FAILING, 0);
      break;
    case UNIT_SHIELD:
      sound_cue_play(CUE_SHIELDS_FAILED, 0);
      break;
    case UNIT_COMPUTER:
      sound_cue_play(CUE_DAMAGE_LONG_RANGE_SENSORS, 0);
      break;
    case UNIT_TYPE_12:
      sound_cue_play(CUE_WARNING, 0);
      break;
    case UNIT_POWER_GRID:
      sound_cue_play(CUE_DAMAGE_POWER_GRID, 0);
      break;
    case UNIT_SENSOR:
      sound_cue_play(CUE_DAMAGE_SENSORS, 0);
      break;
    }
  }
}

/** @brief Returns the power of the first six units (the shields) as a percentage of their maximum.
 *  @note DOS VA 0x6f8d1, 206 bytes. */
int SHIPUNIT::shield_power_percent()
{
  EngineeringUnit *sys;
  int cur_total;
  int max_total;
  sys = this->units;
  cur_total = sys->power;
  max_total = sys->max_power;
  cur_total += sys[ENT_HULL_SHIELD].power;
  max_total += sys[ENT_HULL_SHIELD].max_power;
  cur_total += sys[ENT_NACELLE_STARBOARD_SHIELD].power;
  max_total += sys[ENT_NACELLE_STARBOARD_SHIELD].max_power;
  cur_total += sys[ENT_VENTRAL_FORE_SHIELD].power;
  max_total += sys[ENT_VENTRAL_FORE_SHIELD].max_power;
  cur_total += sys[ENT_LATERAL_SHIELD].power;
  max_total += sys[ENT_LATERAL_SHIELD].max_power;
  cur_total += sys[ENT_NACELLE_PORT_SHIELD].power;
  max_total += sys[ENT_NACELLE_PORT_SHIELD].max_power;
  if (cur_total == 0)
    return 0;
  return (int)(cur_total / (double)max_total * 100.0);
}

/** @brief Returns the power of units 17-19 (battery, fusion and antimatter reactor of an ordinary ship) as a percentage of their maximum.
 *  @note DOS VA 0x6f99f, 140 bytes. */
int SHIPUNIT::reactor_power_percent()
{
  EngineeringUnit *sys;
  int cur_total;
  int max_total;
  sys = this->units;
  cur_total = sys[SHIP_POWER_GRID].power;
  max_total = sys[SHIP_POWER_GRID].max_power;
  cur_total += sys[SHIP_FUSION_REACTOR].power;
  max_total += sys[SHIP_FUSION_REACTOR].max_power;
  cur_total += sys[SHIP_WARP_CORE].power;
  max_total += sys[SHIP_WARP_CORE].max_power;
  if (cur_total == 0)
    return 0;
  return (int)(cur_total / (double)max_total * 100.0);
}

/* ---- the globals that this module owns ---- */
int g_scanner_channel = -1;
int shield_scanner_deadlines[8];
int g_unit_damage_deadlines[8];
