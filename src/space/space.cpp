/** @file space.cpp */


#include "fatal.h"
#include "render_flags.h"
#include "minmax.h"
#include <stdio.h>
#include "codes.h"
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
#include "bridge.h"
#include "camera.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "fx.h"
#include "geoload.h"
#include "gl.h"
#include "help.h"
#include "lib3d_api.h"
#include "mech.h"
#include "scanner.h"
#include "shiploop.h"
#include "sounds.h"
#include "space.h"
#include "spcutil.h"
#include "stars.h"
#include "sttng.h"
#include "texture.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "weapons.h"
#include "string_casts.h"
#include "math3d.h"
#include "tactics.h"
#include "space_env.h"
#include "tactical_controls.h"
#include "engineering_env.h"
#include "results.h"
/* Marks between the parts of the combat section of a saved game. */
#define SAVE_MARK_SPACE 0x08080808
#define SAVE_MARK_SPACE_END 0x80808080
#define SAVE_MARK_UNITS 0x0a0a0a0a      /**< the Enterprise's engineering units follow */
#define SAVE_MARK_UNITS_END 0xa0a0a0a0
#define SAVE_MARK_MORE 0x0b0b0b0b
#define SAVE_MARK_MORE_END 0xb0b0b0b0
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */


/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** While set, anim_tactical_battle_on and anim_tactical_battle_off do nothing. [asm] (DOS 0x210d54) */
extern char g_fight_state_held;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Last difficulty value seen by space_run_combat (detects a change). [inf] (DOS 0x16642c) */
extern int g_last_difficulty;  /**< DOS 0x16642c */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern byte g_weapons_armed;  /**< DOS 0x210d60 */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern int g_alert_level;  /**< DOS 0x210d5c */

/** Space animation byte (passed to anim_set_shields, saved with the combat state). [inf] (DOS 0x210d61) */
extern byte g_shields_raised;  /**< DOS 0x210d61 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern int g_space_flags;  /**< DOS 0x210df4 */

/** Target/selection id, 0xffffffff = none. [inf] (DOS 0x166430) */
extern int g_space_target_id;  /**< DOS 0x166430 */

#include "bridge_sounds.h"
#include "tactical_controls.h"
#define SAVED_NAME_BYTES 30


/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern int g_space_view_scale;  /**< DOS 0x210e08 */

/** The tactical page on show (SpacePage). [dec] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Cleared during space initialisation. [inf] (DOS 0x210d58) */
extern byte g_shields_raised_full;  /**< DOS 0x210d58 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_torpedo_spread;  /**< DOS 0x210e94 */


/** Axis, subject, and comparison operands of a tactics position trigger. */
struct TacticPositionCondition {
  unsigned int axis;
  int subject;
  float coordinate;
  unsigned int relation;
};


/** Evaluate a tactics position trigger: one coordinate of the ship's position against a value, or against the same
 *  coordinate of the ship itself (25) or its target (24, 26); a zero value takes the subject's coordinate.  Relation 1
 *  ">", 2 ">=", 3 "=", 4 "<", 5 "<=", 6 "!=".
 *  @note DOS VA 0x7ff9c [asm].
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool tactics_when_position(TacticPositionCondition *condition)
{
  Vec3f *ship_position;
  Vec3f *subject_position;
  float *coordinate;
  float value;
  int negate;

  ship_position = 0;
  subject_position = 0;
  coordinate = 0;
  value = 0;
  negate = 0;
  if (g_tactic_trace) {
    mono_print("TACTIC> When Position\n");
    mono_print("TACTIC> rel  = %s\n", tactic_relation_names[condition->relation]);
    mono_print("TACTIC> type = %d\n", condition->subject);
    mono_print("TACTIC> axis = %d\n", condition->axis);
    mono_print("TACTIC> val  = %f\n", condition->coordinate);
  }
  ship_position = &g_tactic_ship->motion.position;
  if (condition->subject < 0)
    negate = 1;
  switch (condition->subject > 0 ? condition->subject : -condition->subject) {
  case TACTIC_VALUE:
    value = condition->coordinate;
    break;
  case TACTIC_FRIEND:
    subject_position = &g_tactic_ship->motion.position;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_position = &g_tactic_target->motion.position;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of position (%d)\n", condition->subject);
    break;
  }
  switch (condition->axis) {
  case AXIS_X:
    if (value == 0.0)
      value = subject_position->x;
    coordinate = &ship_position->x;
    break;
  case AXIS_Y:
    if (value == 0.0)
      value = subject_position->y;
    coordinate = &ship_position->y;
    break;
  case AXIS_Z:
    if (value == 0.0)
      value = subject_position->z;
    coordinate = &ship_position->z;
    break;
  default:
    break;
  }
  if (negate)
    value = -value;
  switch (condition->relation) {
  case REL_EQUAL:
    return *coordinate == value;
  case REL_GREATER:
    return *coordinate > value;
  case REL_GREATER_EQUAL:
    return *coordinate >= value;
  case REL_LESS:
    return *coordinate < value;
  case REL_LESS_EQUAL:
    return *coordinate <= value;
  case REL_NOT_EQUAL:
    return *coordinate != value;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
    break;
  }
  return false;
}

/** Operands of a tactics waypoint trigger. */
struct TacticWayCondition {
  unsigned int axis;       /**< 1 X, 2 Y, 3 Z, 4 ANY (the least), 5 ALL (the greatest), 6 DISTANCE; an index into tactic_axis_names */
  int type;                /**< shown in the trace only */
  float value;             /**< compared with the measure */
  unsigned int relation;   /**< 1-6, an index into tactic_relation_names */
};


/** The ship's distance from its waypoint along one axis (position at +0x12c, waypoint at +0x1b8). */
#define WAY_DELTA(axis) (g_tactic_ship->motion.position.axis - g_tactic_ship->waypoint.axis)

/** Evaluate a tactics waypoint trigger: false when the ship has no waypoint (byte +0x1c4), else the chosen measure of
 *  its distance from the waypoint against the value (relation 1 ">", 2 ">=", 3 "=" within 0.0005, 4 "<", 5 "<=",
 *  6 "!=" by 0.0005).  For the X axis the original stores the distance in the value instead of the measure, so the
 *  measure is unset; kept as the original.
 *  @note DOS VA 0x802a0 [asm].
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool tactics_when_waypoint(TacticWayCondition *condition)
{
  float dx;
  float dy;
  float dz;
  float distance;
  float value;
  float measure;

  if (g_tactic_trace) {
    mono_print("TACTIC> When Way\n");
    mono_print("TACTIC> rel  = %s\n", tactic_relation_names[condition->relation]);
    mono_print("TACTIC> type = %d\n", condition->type);
    mono_print("TACTIC> axis = %s\n", tactic_axis_names[condition->axis]);
    mono_print("TACTIC> val  = %f\n", condition->value);
  }
  if ((char)g_tactic_ship->has_waypoint == (char)0)
    return false;
  dx = WAY_DELTA(x) > 0.0 ? WAY_DELTA(x) : -WAY_DELTA(x);
  dy = WAY_DELTA(y) > 0.0 ? WAY_DELTA(y) : -WAY_DELTA(y);
  dz = WAY_DELTA(z) > 0.0 ? WAY_DELTA(z) : -WAY_DELTA(z);
  distance = sqrt(dx * dx + dy * dy + dz * dz);
  value = condition->value;
  switch (condition->axis) {
  case AXIS_X:
    value = dx;
    break;
  case AXIS_Y:
    measure = dy;
    break;
  case AXIS_Z:
    measure = dz;
    break;
  case AXIS_LARGEST:
    measure = MAX(MAX(dx, dy), dz);
    break;
  case AXIS_SMALLEST:
    measure = MIN(MIN(dx, dy), dz);
    break;
  case AXIS_DISTANCE:
    measure = distance;
    break;
  }
  switch (condition->relation) {
  case REL_EQUAL:
    return measure > value + -0.0005 && measure < value + 0.0005;
  case REL_GREATER:
    return measure > value;
  case REL_GREATER_EQUAL:
    return measure >= value;
  case REL_LESS:
    return measure < value;
  case REL_LESS_EQUAL:
    return measure <= value;
  case REL_NOT_EQUAL:
    return measure <= value + -0.0005 || measure >= value + 0.0005;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for way\n");
    break;
  }
  return false;
}

/** Operands of a tactics orientation trigger. */
struct TacticOrientationCondition {
  unsigned int relation;   /**< 1 ">", 2 ">=", 3 "==", 4 "<", 5 "<=" */
  unsigned int axis;       /**< 11, 12 or 13: which of the three orientation angles (ints at ship +0x150) */
  int subject;             /**< 0 the value, 25 the ship's angle, 24 or 26 the target's; negative negates it */
  int value;
};

/** Evaluate a tactics orientation trigger: one of the ship's orientation angles against a value or another ship's
 *  angle.  Unknown subjects, axes or relations print an error (and an unknown relation is false).
 *  @note DOS VA 0x80700 [asm].
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool tactics_when_orientation(TacticOrientationCondition *condition)
{
  Angles *ship_angles;
  Angles *subject_angles;
  int *selected;
  int value;
  int negate;

  ship_angles = 0;
  subject_angles = 0;
  selected = 0;
  value = 0;
  negate = 0;
  if (g_tactic_trace) {
    mono_print("TACTIC> When Orientation\n");
    mono_print("TACTIC> type = %d\n", condition->subject);
    mono_print("TACTIC> axis = %d\n", condition->axis);
    mono_print("TACTIC> val  = %d\n", condition->value);
  }
  ship_angles = &g_tactic_ship->motion.angles;
  if (condition->subject < 0)
    negate = 1;
  switch (condition->subject > 0 ? condition->subject : -condition->subject) {
  case TACTIC_VALUE:
    value = condition->value;
    break;
  case TACTIC_FRIEND:
    subject_angles = &g_tactic_ship->motion.angles;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_angles = &g_tactic_target->motion.angles;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    break;
  }
  switch (condition->axis) {
  case TACTIC_HEADING:
    if (value == 0)
      value = subject_angles->yaw;
    selected = &ship_angles->yaw;
    break;
  case TACTIC_CLIMB:
    if (value == 0)
      value = subject_angles->pitch;
    selected = &ship_angles->pitch;
    break;
  case TACTIC_BANK:
    if (value == 0)
      value = subject_angles->roll;
    selected = &ship_angles->roll;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown axis of orientation\n");
    break;
  }
  if (negate)
    value = -value;
  switch (condition->relation) {
  case REL_GREATER:
    return *selected > value;
  case REL_GREATER_EQUAL:
    return *selected >= value;
  case REL_EQUAL:
    return *selected == value;
  case REL_LESS:
    return *selected < value;
  case REL_LESS_EQUAL:
    return *selected <= value;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for orientation\n");
    break;
  }
  return false;
}

/** An old "when orientation" trigger handler: only the trace line, never true.
 *  @note DOS VA 0x809a0 [asm].
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
bool tactics_when_orientation_stub(void)
{
  if (g_tactic_trace)
    mono_print("TACTIC> When Orientation\n");
  return false;
}

/** Operands of a tactics speed trigger. */
struct TacticSpeedCondition {
  int speed;               /**< the speed compared when the subject is 0 */
  int subject;             /**< 0 the speed above, 25 the ship's speed, 24 or 26 the target's; negative negates it */
  unsigned int relation;   /**< 1-5, an index into tactic_relation_names for the trace */
};

/** Evaluate a tactics speed trigger: the subject's speed against the ship's own speed (float at +0x190).  Relation 1
 *  is "value < ship speed", 2 "<=", 3 "==", 4 ">", 5 ">=".  Unknown subjects or relations print an error.
 *  @note DOS VA 0x809d1 [asm].
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool tactics_when_speed(TacticSpeedCondition *condition)
{
  int speed;
  int negate;

  negate = 0;
  if (g_tactic_trace) {
    mono_print("TACTIC> When Speed\n");
    mono_print("TACTIC> speed %s %d\n", tactic_relation_names[condition->relation], condition->speed);
  }
  if (condition->subject < 0)
    negate = 1;
  switch (condition->subject > 0 ? condition->subject : -condition->subject) {
  case TACTIC_VALUE:
    speed = condition->speed;
    break;
  case TACTIC_FRIEND:
    speed = g_tactic_ship->motion.desired_speed;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    speed = (int)g_tactic_target->motion.desired_speed;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of WHEN SPEED\n");
    break;
  }
  if (negate)
    speed = -speed;
  switch (condition->relation) {
  case REL_GREATER:
    return speed < g_tactic_ship->motion.desired_speed;
  case REL_GREATER_EQUAL:
    return speed <= g_tactic_ship->motion.desired_speed;
  case REL_EQUAL:
    return speed == g_tactic_ship->motion.desired_speed;
  case REL_LESS:
    return speed > g_tactic_ship->motion.desired_speed;
  case REL_LESS_EQUAL:
    return speed >= g_tactic_ship->motion.desired_speed;
  default:
    mono_print("TACTIC> *ERROR* Unknown relationship for WHEN SPEED.\n");
    break;
  }
  return false;
}

/** Operands of a tactics proximity trigger. */
struct TacticProximityCondition {
  unsigned int relation;   /**< 1-5, an index into tactic_relation_names for the trace */
  float distance;          /**< compared with the distance between the two ships */
};


/** Evaluate a tactics proximity trigger: the distance from the ship to its target against the condition's distance.
 *  The comparison for each relation is the original's (1 is "distance <= value", 2 ">", 3 ">=", 4 "==", 5 "<"), one
 *  step off the trace names.  Unknown relations print an error and are false.
 *  @note DOS VA 0x80be4 [asm].
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool tactics_when_proximity(TacticProximityCondition *condition)
{
  Vec3f *ship_position;
  Vec3f *target_position;

  ship_position = &g_tactic_ship->motion.position;
  target_position = &g_tactic_target->motion.position;
  if (g_tactic_trace) {
    mono_print("TACTIC> Proximity\n");
    mono_print("TACTIC> relation  =  %s\n", tactic_relation_names[condition->relation]);
    mono_print("TACTIC> val       =  %f\n", (double)condition->distance);
  }
  switch (condition->relation) {
  case REL_LESS_EQUAL:
    return vec_distance(ship_position, target_position) <= condition->distance;
  case REL_GREATER:
    return vec_distance(ship_position, target_position) > condition->distance;
  case REL_GREATER_EQUAL:
    return vec_distance(ship_position, target_position) >= condition->distance;
  case REL_EQUAL:
    return vec_distance(ship_position, target_position) == condition->distance;
  case REL_LESS:
    return vec_distance(ship_position, target_position) < condition->distance;
  default:
    mono_print("TACTIC> *ERROR* Unknown relationship for PROXIMITY\n");
    break;
  }
  return false;
}

/** Operands of a tactics delay trigger. */
struct TacticDeltaCondition {
  int delay;               /**< game-clock units (0x123 a second) */
  int deadline;            /**< 0 until armed */
};

/** Evaluate a tactics delay trigger: arm it on first use, true (and disarmed) once the game clock reaches the deadline.
 *  @note DOS VA 0x80dbc [asm].
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool tactics_when_delay(TacticDeltaCondition *condition)
{
  if (g_tactic_trace) {
    mono_print("TACTIC> When Delta\n");
    mono_print("TACTIC> time    = %ld\n", condition->delay);
  }
  if (condition->deadline == 0)
    condition->deadline = g_game_clock + condition->delay;
  if (condition->deadline <= g_game_clock) {
    condition->deadline = 0;
    return true;
  }
  return false;
}

/** @brief Returns true once in n times, at random.
 *  @note DOS VA 0x80e37, 60 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool tactics_when_random(int *args)

{
  uint roll;
  
  roll = util_random_below(*args);
  return roll == 1;
}

/** Tactical is delegated to Worf at the easy level only. */
#define DELEGATE_BY_DIFFICULTY() \
  switch (g_difficulty) { \
    case DIFFICULTY_EASY: \
      g_space_env->delegate_on = 1; \
      break; \
    case DIFFICULTY_NORMAL: \
      g_space_env->delegate_on = 0; \
      break; \
    case DIFFICULTY_HARD: \
      g_space_env->delegate_on = 0; \
      break; \
    default: \
      break; \
  }

/** @brief Runs a battle: sets it up, runs the tactical and engineering screens, and returns the next screen. */
int space_run_combat(void)
{
  int i;
  int other_ships;

  other_ships = 0;
  space_combat_open();
  if (g_difficulty != g_last_difficulty) {
    DELEGATE_BY_DIFFICULTY();
    g_last_difficulty = g_difficulty;
  }
  if (g_space_env != 0 && g_space_env->open == 0) {
    mech_space_toggle_button(g_space_env->toggles);
  }
  if (g_space_env->delegate_on != (signed char)0) {
    if (g_combat_state != 0 && g_combat_state->ship_count > 1) {
      for (i = 1; i < g_combat_state->ship_count; i++) {
        if ((!(g_combat_state->ships[i]->flags & SHIP_FRIENDLY)) ? 1 : 0) {
          other_ships = 1;
        }
      }
      if (other_ships != 0) {
        Gauge *panel;

        fx_raise_shields_full();
        g_weapons_armed = 0;
        anim_toggle_weapons();
        anim_phasers_full();
        panel = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[CONTROL_FORE_TORPEDO_GAUGE].gauge;
        panel->value = 100;
        panel = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[CONTROL_AFT_TORPEDO_GAUGE].gauge;
        panel->value = 100;
        if (g_alert_level != ALERT_SHIELDS_UP) {
          fx_set_alert_level_quiet(ALERT_SHIELDS_UP);
        }
      }
    }
  }
  camera_stack_clear();
  g_space_mode = SCREEN_TACTICAL;
  g_reactor_warning_active = 0;
  if (g_fight_on != 0) {
    anim_tactical_battle_on();
  }
  else {
    anim_tactical_battle_off();
  }
  if (g_combat_state->ship_count > 1) {
    /* The original tests the player's target here but does nothing with the result. [asm] 0x81046 */
    if (g_combat_state->player != 0 && g_combat_state->player->target != 0) {
    }
    geoload_select_target(g_combat_state->ship_count - 1);
  }
  scanner_queue_ship_texts();
  camera_reset_view();
  camera_cut_to(g_combat_state->player,CAMERA_FRONT);
  if (g_space_env != 0 && g_space_env->open == 0) {
    mech_space_toggle_button(g_space_env->toggles);
  }
  anim_set_weapons(g_weapons_armed);
  anim_set_shields(g_shields_raised);
  fx_set_alert_level(g_alert_level);
  anim_select_target(g_combat_state->player);
  if (g_combat_state->player->target != 0) {
    g_combat_state->target = g_combat_state->player->target;
  }
  spcutil_combat_loop();
  if ((g_space_flags & ENGINEERING_LOADED) && !(g_space_flags & TACTICAL_FROM_ENGINEERING)) {
    mech_engineering_close();
  }
  if (g_space_flags & TACTICAL_FROM_ENGINEERING) {
    if (g_space_mode == SCREEN_ENGINEERING) {
      return g_space_mode;
    }
  }
  space_combat_close();
  gl_debug_stub_c();
  g_ui_mode = g_space_mode;
  return g_space_mode;
}


/** @brief Allocates the tactical screen's environment. */
SpcEnv * space_environment_create(void)

{
  SpcEnv *env;
  
  env = (SpcEnv *)(mem_alloc(sizeof(SpcEnv),"SpcEnv","..\\space\\space.cpp",0x16d));
  if (env == 0x0) {
    FATAL_ERROR("Error: Couldn\'t create space combat environment!\n", "..\\space\\space.cpp", 0x16e);
  }
  env->open = 1;
  env->signature = SPACE_ENV_SIGNATURE;
  env->art = 0;
  env->pictures = 0;
  env->tabs = 0;
  env->unused_art = 0;
  env->labels = 0;
  env->gauges = 0;
  env->buttons = 0;
  env->toggles = 0;
  env->animations = 0;
  env->sensors = 0;
  if (g_difficulty >= 1) {
    env->delegate_on = 0;
  }
  else {
    env->delegate_on = 1;
  }
  return env;
}

/** @brief Closes the battle if it is running and frees the tactical screen's environment. */
bool space_environment_destroy(void)
{
  if (g_space_env == 0) {
    return 0;
  }
  if (g_space_env->signature != SPACE_ENV_SIGNATURE) {
    FATAL_ERROR("Space structure seems corrupt.", "..\\space\\space.cpp", 0x198);
  }
  if (g_space_env->open == 0) {
    space_combat_close();
  }
  g_space_env->signature = 0;
  mem_free(g_space_env,"..\\space\\space.cpp",0x19f);
  g_space_env = 0;
  return 1;
}


/** @brief Ends a battle: runs the destroyed ships' scripts and frees ships, effects and pictures.
 *  @note DOS VA 0x8136a, 770 bytes. */
bool space_combat_close(void)
{
  int i;

  mem_free(g_space_env->labels[0].text,"..\\space\\space.cpp",0x1ae);
  dbgmenu_tools_memory_sanity_check();
  key_disable_held();
  units_control_audio(0,UNIT_AUDIO_STOP_ALL,SPEAKER_SOUND,0,shiploop_get_sound_volume());
  audio_shutdown_stub();
  if (!g_mono_modal_flag) {
    for (i = 0; i < g_combat_state->ship_count; i++) {
      CombatShip *ship = g_combat_state->ships[i];
      if (ship != 0) if ((((ship->flags & SHIP_BLOWN_UP) ? 1 : 0) || ship->destroyed != 0) && ship->object != 0) {
        CTX event;

        event.action = ACTION_TALK_BATTLE;
        event.my = ship->object;
        event.other = -1;
        event.who = 0;
        event.x = -1;
        event.y = -1;
        ai_run_destroyed_script(&event);
      }
    }
  }
  fx_free_explosions();
  while (g_combat_state->ship_count > 0) {
    geoload_remove_ship(g_combat_state->ships[0]);
  }
  fx_free_tactics();
  camera_clear_scanner_ships();
  stars_free();
  weapons_free_torpedoes();
  scanner_messages_free();
  fx_free_alert_levels();
  if (g_space_env->sounds[SPACE_SOUND_COMPUTER] != 0) {
    sound_free_sample(g_space_env->sounds[SPACE_SOUND_COMPUTER]);
  }
  if (g_space_env->sounds[SPACE_SOUND_KLINGON] != 0) {
    sound_free_sample(g_space_env->sounds[SPACE_SOUND_KLINGON]);
  }
  if (g_space_env->sounds[SPACE_SOUND_TORPEDO] != 0) {
    sound_free_sample(g_space_env->sounds[SPACE_SOUND_TORPEDO]);
  }
  if (g_space_env->sounds[SPACE_SOUND_BEEP] != 0) {
    sound_free_sample(g_space_env->sounds[SPACE_SOUND_BEEP]);
  }
  g_space_env->sounds[SPACE_SOUND_COMPUTER] = 0;
  g_space_env->sounds[SPACE_SOUND_KLINGON] = 0;
  g_space_env->sounds[SPACE_SOUND_TORPEDO] = 0;
  g_space_env->sounds[SPACE_SOUND_BEEP] = 0;
  g_space_env->sounds[SPACE_SOUND_BUTTON] = 0;
  dbgmenu_tools_memory_sanity_check();
  mem_free(g_space_env->sounds,"..\\space\\space.cpp",0x206);
  for (i = 0; i < TACTICAL_PANELS; i++) {
    mem_free(g_space_env->panels[i].items,"..\\space\\space.cpp",0x20f);
  }
  spcutil_free_bitmaps();
  geoload_update_ship_map_cells();
  geoload_free_combat();
  camera_free();
  lib3d_shutdown();
  g_space_flags &= ~ENGINEERING_FROM_TACTICAL;
  g_space_flags &= ~TACTICAL_LOADED;
  g_fight_on = 0;
  g_space_env->open = 1;
  g_space_target_id = -1;
  mono_print("SPACE COMBAT REDUCED.\n");
  return 1;
}


/** @brief Prepares a battle: loads the tactical screen, the ships and their effects. */
bool space_combat_open(void)

{
  g_fight_state_held = 0;
  bridge_cleanup_sprites(1);
  audio_init_stub();
  key_enable_held();
  if ((g_space_env == 0) || (g_space_env->signature != SPACE_ENV_SIGNATURE)) {
    FATAL_ERROR("Not a valid environment pointer!", "..\\space\\space.cpp", 0x240);
  }
  camera_create();
  if (lib3d_init() != 0) {
    FATAL_ERROR("Not enough memory! Program is aborted.", "..\\space\\space.cpp", 0x24b);
  }
  help_setup_viewport();
  light_set_ambient(0.55f);
  spcutil_load_bitmaps();
  if (g_space_env->art == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Initialization failed! Program is aborted.", "..\\space\\space.cpp",600);
    lib3d_shutdown();
    FATAL_ERROR("Combat initialization failed!\n", "..\\space\\space.cpp", 0x25c);
  }
  spcutil_setup_screen();
  stars_enough_memory_star();
  g_space_env->sounds = (AudioSample **)mem_alloc(SPACE_SOUNDS * sizeof(AudioSample *),"SndPtr","..\\space\\space.cpp",0x274);
  if (g_space_env->sounds == 0) {
    FATAL_ERROR("Couldn\'t create a table of sound pointers", "..\\space\\space.cpp", 0x277);
  }
  g_space_env->sounds[SPACE_SOUND_CLICK] = g_bridge_sounds[SOUND_CLICK];
  g_space_env->sounds[SPACE_SOUND_SELECT] = g_bridge_sounds[SOUND_SELECT];
  g_space_env->sounds[SPACE_SOUND_BUTTON] = g_bridge_sounds[SOUND_BUTTON];
  g_space_env->sounds[SPACE_SOUND_BEEP] = sound_load_sample("beep1.mac",0,0);
  g_space_env->sounds[SPACE_SOUND_TORPEDO] = sound_load_sample("photonto.mac",0,0);
  g_space_env->sounds[SPACE_SOUND_KLINGON] = sound_load_sample("klingon1.mac",0,0);
  g_space_env->sounds[SPACE_SOUND_COMPUTER] = sound_load_sample("computer.mac",0,0);
  g_space_flags = g_space_flags | TACTICAL_LOADED;
  g_space_view_scale = 0;
  g_space_page = SPACE_PAGE_OVERVIEW;
  if (!spcutil_init_panels()) {
    FATAL_ERROR("LoadScreens failed", "..\\space\\space.cpp", 0x28d);
  }
  units_control_audio("ENTERPRI.RAC",UNIT_AUDIO_AMBIENT,SPEAKER_SOUND,1,shiploop_get_sound_volume());
  geoload_create_combat();
  if ((g_viewscr_trigger_arg != -1) && (g_viewscr_trigger_arg != COMBAT_SCREEN_STARBASE)) {
    g_fight_on = 1;
    geoload_load_combat_screen(g_viewscr_trigger_arg);
  }
  else {
    g_fight_on = 0;
    if (g_viewscr_trigger_arg != COMBAT_SCREEN_STARBASE) {
      geoload_load_combat_screen(COMBAT_SCREEN_DEFAULT);
    }
    else {
      geoload_load_combat_screen(COMBAT_SCREEN_STARBASE);
    }
  }
  viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,FIELD_OF_VIEW);
  render_flags_set(RENDER_NO_FOG);
  light_add_dir(0.0f, -1.0f, 1.0f);
  weapons_create_torpedoes();
  texture_grid_init();
  fx_load_explosions();
  cpputils_update_rect(WHOLE_SCREEN);
  weapons_phaser_gauges_update(1);
  weapons_torpedo_gauges_update(1);
  g_space_flags = g_space_flags | TACTICAL_LOADED;
  g_space_env->open = 0;
  help_reset_bindings();
  help_load_options();
  g_shields_raised_full = 0;
  return true;
}

/** @brief Writes the ship and battle state to a saved game.
 *  @note DOS VA 0x81ab1, 1165 bytes. */
void space_save_block(FILE *file)

{
  EngineeringUnit *unit;
  int i;
  int value;
  int marker;
  
  marker = SAVE_MARK_SPACE;
  record_write(&marker,sizeof(marker),1,file);
  record_write(&g_fight_on,sizeof(g_fight_on),1,file);
  record_write(&g_viewscr_trigger_arg,sizeof(g_viewscr_trigger_arg),1,file);
  if (g_player_systems != 0) {
    marker = SAVE_MARK_UNITS;
    record_write(&marker,sizeof(marker),1,file);
    record_write(g_player_systems->name,SAVED_NAME_BYTES /* most of the name */,1,file);
    record_write(&g_player_systems->unit_count,sizeof(g_player_systems->unit_count),1,file);
    record_write(&g_player_systems->ship_class,sizeof(g_player_systems->ship_class),1,file);
    record_write(&g_player_systems->power,sizeof(g_player_systems->power),1,file);
    record_write(&g_player_systems->report,sizeof(g_player_systems->report),1,file);
    g_player_systems->link_gauges();
    for (i = 0; i < (int)g_player_systems->unit_count; i++) {
      unit = &g_player_systems->units[i];
      record_write(&unit->power,sizeof(unit->power),1,file);
      record_write(&unit->power_setting,sizeof(unit->power_setting),1,file);
      record_write(&unit->max_power,sizeof(unit->max_power),1,file);
      record_write(&unit->nominal_draw,sizeof(unit->nominal_draw),1,file);
      record_write(&unit->drain_rate,sizeof(unit->drain_rate),1,file);
      record_write(&unit->damage,sizeof(unit->damage),1,file);
      record_write(&unit->damage_shown,sizeof(unit->damage_shown),1,file);
      record_write(&unit->unused_saved_value,sizeof(unit->unused_saved_value),1,file);
      record_write(&unit->minimum_damage,sizeof(unit->minimum_damage),1,file);
      record_write(&unit->damage_capacity,sizeof(unit->damage_capacity),1,file);
      record_write(&unit->weight,sizeof(unit->weight),1,file);
      record_write(&unit->power_limit,sizeof(unit->power_limit),1,file);
      record_write(&unit->requested_power,sizeof(unit->requested_power),1,file);
      record_write(&unit->repair_target,sizeof(unit->repair_target),1,file);
      if (unit->power_gauge != 0) {
        value = unit->power_gauge->marker;
      }
      else {
        value = -1;
      }
      record_write(&value,sizeof(value),1,file);
      if (unit->power_gauge != 0) {
        value = unit->power_gauge->value;
      }
      else {
        value = -1;
      }
      record_write(&value,sizeof(value),1,file);
      if (unit->damage_gauge != 0) {
        value = unit->damage_gauge->marker;
      }
      else {
        value = -1;
      }
      record_write(&value,sizeof(value),1,file);
      if (unit->damage_gauge != 0) {
        value = unit->damage_gauge->value;
      }
      else {
        value = -1;
      }
      record_write(&value,sizeof(value),1,file);
    }
    g_player_systems->unlink_gauges();
    marker = SAVE_MARK_UNITS_END;
    record_write(&marker,sizeof(marker),1,file);
  }
  marker = SAVE_MARK_MORE;
  record_write(&marker,sizeof(marker),1,file);
  record_write(&g_weapons_armed,1,1,file);
  record_write(&g_torpedo_spread,sizeof(g_torpedo_spread),1,file);
  record_write(&g_shields_raised,1,1,file);
  record_write(&g_engineering_env->delegate_on,1,1,file);
  record_write(&g_space_env->delegate_on,1,1,file);
  record_write(&g_space_env->full_view,1,1,file);
  record_write(&g_alert_level,sizeof(g_alert_level),1,file);
  marker = SAVE_MARK_MORE_END;
  record_write(&marker,sizeof(marker),1,file);
  marker = SAVE_MARK_SPACE_END;
  record_write(&marker,sizeof(marker),1,file);
  return;
}

/** @brief Reads the ship and battle state from a saved game. */
void space_load_block(FILE *file)

{
  EngineeringUnit *reactor_a_unit;
  EngineeringUnit *reactor_b_unit;
  EngineeringUnit *battery_unit;
  EngineeringUnit *unit;
  int marker;
  int i;
  int value;

  byte skipped [4];
  byte skipped_byte [4];
  if (g_combat_state != 0x0) {
    memset(g_combat_state,0,sizeof(Combat));
    g_combat_state->unused_marker = -1;
    g_combat_state->ship_slot = -1;
    g_combat_state->unused_marker = -1;
  }
  if (g_player_systems != 0) {
    g_player_systems->free_systems();
    g_player_systems = 0x0;
  }
  record_read(&marker,sizeof(marker),1,file);
  if (marker != SAVE_MARK_SPACE) {
    FATAL_ERROR("Bad file load.  Try deleting all saved games.\n", "..\\space\\space.cpp", 0x361);
  }
  record_read(&g_fight_on,sizeof(g_fight_on),1,file);
  record_read(&g_viewscr_trigger_arg,sizeof(g_viewscr_trigger_arg),1,file);
  record_read(&marker,sizeof(marker),1,file);
  if (marker == SAVE_MARK_UNITS) {
    if (g_player_systems == 0) {
      g_player_systems = (SHIPUNIT *)(intptr(gl_ship_create(0)));
    }
    record_read(g_player_systems->name,SAVED_NAME_BYTES /* most of the name */,1,file);
    record_read(&g_player_systems->unit_count,sizeof(g_player_systems->unit_count),1,file);
    record_read(&g_player_systems->ship_class,sizeof(g_player_systems->ship_class),1,file);
    reactor_a_unit = g_player_systems->power.reactors[0].unit;
    reactor_b_unit = g_player_systems->power.reactors[1].unit;
    battery_unit = g_player_systems->power.battery_unit;
    record_read(&g_player_systems->power,sizeof(g_player_systems->power),1,file);
    g_player_systems->power.reactors[0].unit = reactor_a_unit;
    g_player_systems->power.reactors[1].unit = reactor_b_unit;
    g_player_systems->power.battery_unit = battery_unit;
    record_read(&g_player_systems->report,sizeof(g_player_systems->report),1,file);
    g_player_systems->link_gauges();
    for (i = 0; i < (int)g_player_systems->unit_count; i++) {
      unit = &g_player_systems->units[i];
      record_read(&unit->power,sizeof(unit->power),1,file);
      record_read(&unit->power_setting,sizeof(unit->power_setting),1,file);
      record_read(skipped,sizeof(skipped),1,file);
      record_read(skipped,sizeof(skipped),1,file);
      record_read(&unit->drain_rate,sizeof(unit->drain_rate),1,file);
      unit->drain_tick = 0;
      unit->next_tick = 0;
      unit->repair_tick = 0;
      record_read(&unit->damage,sizeof(unit->damage),1,file);
      record_read(&unit->damage_shown,sizeof(unit->damage_shown),1,file);
      if (unit->damage != 0) {
        unit->power = 0;
      }
      record_read(skipped,sizeof(skipped),1,file);
      record_read(skipped,sizeof(skipped),1,file);
      record_read(skipped,sizeof(skipped),1,file);
      record_read(skipped,sizeof(skipped),1,file);
      record_read(&unit->power_limit,sizeof(unit->power_limit),1,file);
      record_read(&unit->requested_power,sizeof(unit->requested_power),1,file);
      record_read(&unit->repair_target,sizeof(unit->repair_target),1,file);
      record_read(&value,sizeof(value),1,file);
      if (value != -1) {
        if (unit->power_gauge != 0) {
          unit->power_gauge->marker = value;
        }
      }
      record_read(&value,sizeof(value),1,file);
      if (value != -1) {
        if (unit->power_gauge != 0) {
          unit->power_gauge->value = value;
        }
      }
      record_read(&value,sizeof(value),1,file);
      if (value != -1) {
        if (unit->damage_gauge != 0) {
          unit->damage_gauge->marker = value;
        }
      }
      record_read(&value,sizeof(value),1,file);
      if (value != -1) {
        if (unit->damage_gauge != 0) {
          unit->damage_gauge->value = value;
        }
      }
    }
    g_player_systems->unlink_gauges();
    record_read(&marker,sizeof(marker),1,file);
    if (marker != (int)SAVE_MARK_UNITS_END) {
      mono_print("Bad file load in LoadSpaceCombat().\n");
    }
  }
  else if (g_player_systems == 0) {
    g_player_systems = gl_ship_create(0);
  }
  record_read(&marker,sizeof(marker),1,file);
  if (marker != SAVE_MARK_MORE) {
    FATAL_ERROR("Bad file load.  Try deleting all saved games.\n", "..\\space\\space.cpp", 0x3c9);
  }
  record_read(&g_weapons_armed,1,1,file);
  record_read(&g_torpedo_spread,sizeof(g_torpedo_spread),1,file);
  record_read(&g_shields_raised,1,1,file);
  record_read(skipped_byte,1,1,file);
  record_read(skipped_byte,1,1,file);
  record_read(&g_space_env->full_view,1,1,file);
  record_read(&g_alert_level,sizeof(g_alert_level),1,file);
  fx_set_alert_level(g_alert_level);
  record_read(&marker,sizeof(marker),1,file);
  if (marker != (int)SAVE_MARK_MORE_END) {
    FATAL_ERROR("Bad file load.  Try deleting all saved games.\n", "..\\space\\space.cpp", 0x3dc);
  }
  record_read(&marker,sizeof(marker),1,file);
  if (marker != (int)SAVE_MARK_SPACE_END) {
    FATAL_ERROR("Bad file load.  Try deleting all saved games.\n", "..\\space\\space.cpp", 0x3e1);
  }
  if (g_engineering_env != 0) {
    if (g_difficulty == DIFFICULTY_HARD) {
      g_engineering_env->delegate_on = 0;
    }
    else {
      g_engineering_env->delegate_on = '\x01';
    }
    if (g_engineering_env->open == '\0') {
      mech_autopower_button(g_engineering_env->delegate_switch);
    }
  }
  if (g_space_env != 0) {
    DELEGATE_BY_DIFFICULTY();
    if (g_space_env->open == 0) {
      mech_space_toggle_button(g_space_env->toggles);
    }
  }
  g_countdown_deadline = 0;
  return;
}


extern char g_space_redraw;            /**< DOS 0x210e04: redraw the space screen */

/** Hide the six space-screen panels (visible byte 0, hidden byte 1) and ask for a redraw.
 *  @note DOS VA 0x826a4 [asm]. */
void space_panels_hide(void)
{
  int i;

  for (i = 0; i < TACTICAL_PANELS; i++) {
    g_space_env->panels[i].items[CONTROL_CLOSE].visible = 0;
    g_space_env->panels[i].items[CONTROL_ANSWER_HAIL].visible = 1;
  }
  g_space_redraw = 1;
}

/** Show the six space-screen panels again and ask for a redraw.
 *  @note DOS VA 0x826ff [asm]. */
void space_panels_show(void)
{
  int i;

  for (i = 0; i < TACTICAL_PANELS; i++) {
    g_space_env->panels[i].items[CONTROL_CLOSE].visible = 1;
    g_space_env->panels[i].items[CONTROL_ANSWER_HAIL].visible = 0;
  }
  g_space_redraw = 1;
}

int saveio_enterprise(FILE *file,int loading)

{
  if (loading != 0) {
    space_load_block(file);
  }
  else {
    space_save_block(file);
  }
  return 1;
}

/* ---- the globals that this module owns ---- */
const char tactic_axis_names[8][24] = {"*error*", "X", "Y", "Z", "ANY", "ALL", "DISTANCE", "DAMAGE"};
int g_last_difficulty = -1;
int g_space_target_id = -1;
int g_viewscr_trigger_arg = -1;
