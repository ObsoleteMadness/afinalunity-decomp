/** @file space.cpp */

#define NOPROTO_tactics_when_orientation_old
#define NOPROTO_tactics_when_orientation_old
#define NOPROTO_space_run_combat
#define NOPROTO_space_environment_create
#define NOPROTO_space_environment_destroy
#define NOPROTO_space_combat_close
#define NOPROTO_space_combat_open
#define NOPROTO_space_panels_hide
#define NOPROTO_space_panels_show
#define NOPROTO_space_panels_hide
#define NOPROTO_space_panels_show

#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "math3d.h"
#include "tactics.h"
#include "space_env.h"
#include "engineering_env.h"
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */
extern SHIPUNIT *g_player_ship;  /**< DOS 0x1896a8 */

/** The event a ship's script is run with when it is lost. [asm] 0x8143e */
struct ShipScriptEvent {
  char kind;                        /* +0x00: 6 use */
  char reserved_01[3];
  int object;                       /* +0x04 */
  int source;                       /* +0x08 */
  int value;                        /* +0x0c */
  int target;                       /* +0x10 */
  int timer;                        /* +0x14 */
};

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern byte g_space_resume_requested;  /**< DOS 0x210d54 */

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
extern byte g_space_flags;  /**< DOS 0x210df4 */

/** Target/selection id, 0xffffffff = none. [inf] (DOS 0x166430) */
extern int g_space_target_id;  /**< DOS 0x166430 */

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] (DOS 0x210924) */
extern int g_sound_click;  /**< DOS 0x210924 */

/** Value copied into the sub-record at +8. [inf] (DOS 0x210930) */
extern int g_sound_select;  /**< DOS 0x210930 */

/** Value copied into the sub-record at +0xc. [inf] (DOS 0x21092c) */
extern int g_sound_button;  /**< DOS 0x21092c */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern int g_space_view_scale;  /**< DOS 0x210e08 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern int g_space_init_mode;  /**< DOS 0x210e18 */

/** Cleared during space initialisation. [inf] (DOS 0x210d58) */
extern byte g_shields_raised_full;  /**< DOS 0x210d58 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_space_saved_block;  /**< DOS 0x210e94 */
int crt_fwrite(const void *data, int size, int count, void *file);

int crt_fread(void *data, int size, int count, void *file);
extern "C" float vec_distance(float *a, float *b);
extern "C" void viewport_set(float x0, float y0, float x1, float y1, float cx, float cy, int fov);
extern "C" void render_flags_set(int f);
extern "C" int lib3d_init(void);
extern "C" void lib3d_shutdown(void);
int light_set_ambient(...);
int light_add_dir(...);
bool tactics_when_orientation_old(void);
int space_run_combat(void);
SpcEnv * space_environment_create(void);
bool space_environment_destroy(void);
bool space_combat_close(void);
bool space_combat_open(void);
void space_panels_hide(void);
void space_panels_show(void);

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
 *  @note DOS VA 0x7ff9c [asm]. */
bool tactics_when_position(TacticPositionCondition *condition)
{
  float *ship_position;
  float *subject_position;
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
  ship_position = g_tactic_ship->position;
  if (condition->subject < 0)
    negate = 1;
  switch (condition->subject > 0 ? condition->subject : -condition->subject) {
  case TACTIC_VALUE:
    value = condition->coordinate;
    break;
  case TACTIC_FRIEND:
    subject_position = g_tactic_ship->position;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_position = g_tactic_target->position;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of position (%d)\n", condition->subject);
    break;
  }
  switch (condition->axis) {
  case AXIS_X:
    if (value == 0.0)
      value = subject_position[0];
    coordinate = ship_position;
    break;
  case AXIS_Y:
    if (value == 0.0)
      value = subject_position[1];
    coordinate = ship_position + 1;
    break;
  case AXIS_Z:
    if (value == 0.0)
      value = subject_position[2];
    coordinate = ship_position + 2;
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
#define WAY_DELTA(axis) (g_tactic_ship->position[axis] - g_tactic_ship->waypoint[axis])

/** Evaluate a tactics waypoint trigger: false when the ship has no waypoint (byte +0x1c4), else the chosen measure of
 *  its distance from the waypoint against the value (relation 1 ">", 2 ">=", 3 "=" within 0.0005, 4 "<", 5 "<=",
 *  6 "!=" by 0.0005).  For the X axis the original stores the distance in the value instead of the measure, so the
 *  measure is unset; kept as the original.
 *  @note DOS VA 0x802a0 [asm]. */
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
  dx = WAY_DELTA(0) > 0.0 ? WAY_DELTA(0) : -WAY_DELTA(0);
  dy = WAY_DELTA(1) > 0.0 ? WAY_DELTA(1) : -WAY_DELTA(1);
  dz = WAY_DELTA(2) > 0.0 ? WAY_DELTA(2) : -WAY_DELTA(2);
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
    measure = (dx > dy ? dx : dy) > dz ? (dx > dy ? dx : dy) : dz;
    break;
  case AXIS_SMALLEST:
    measure = (dx < dy ? dx : dy) < dz ? (dx < dy ? dx : dy) : dz;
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
 *  @note DOS VA 0x80700 [asm]. */
bool tactics_when_orientation(TacticOrientationCondition *condition)
{
  int *ship_angles;
  int *subject_angles;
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
  ship_angles = (int *)g_tactic_ship->angles;
  if (condition->subject < 0)
    negate = 1;
  switch (condition->subject > 0 ? condition->subject : -condition->subject) {
  case TACTIC_VALUE:
    value = condition->value;
    break;
  case TACTIC_FRIEND:
    subject_angles = (int *)g_tactic_ship->angles;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_angles = (int *)g_tactic_target->angles;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    break;
  }
  switch (condition->axis) {
  case TACTIC_HEADING:
    if (value == 0)
      value = subject_angles[0];
    selected = ship_angles;
    break;
  case TACTIC_CLIMB:
    if (value == 0)
      value = subject_angles[1];
    selected = ship_angles + 1;
    break;
  case TACTIC_BANK:
    if (value == 0)
      value = subject_angles[2];
    selected = ship_angles + 2;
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
 *  @note DOS VA 0x809a0 [asm]. */
bool tactics_when_orientation_old(void)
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
 *  @note DOS VA 0x809d1 [asm]. */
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
    speed = g_tactic_ship->desired_speed;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    speed = (int)g_tactic_target->desired_speed;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of WHEN SPEED\n");
    break;
  }
  if (negate)
    speed = -speed;
  switch (condition->relation) {
  case REL_GREATER:
    return speed < g_tactic_ship->desired_speed;
  case REL_GREATER_EQUAL:
    return speed <= g_tactic_ship->desired_speed;
  case REL_EQUAL:
    return speed == g_tactic_ship->desired_speed;
  case REL_LESS:
    return speed > g_tactic_ship->desired_speed;
  case REL_LESS_EQUAL:
    return speed >= g_tactic_ship->desired_speed;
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
 *  @note DOS VA 0x80be4 [asm]. */
bool tactics_when_proximity(TacticProximityCondition *condition)
{
  float *ship_position;
  float *target_position;

  ship_position = g_tactic_ship->position;
  target_position = g_tactic_target->position;
  if (g_tactic_trace) {
    mono_print("TACTIC> Proximity\n");
    mono_print("TACTIC> relation  =  %s\n", tactic_relation_names[condition->relation]);
    mono_print("TACTIC> val       =  %f\n", (double)condition->distance);
  }
  switch (condition->relation) {
  case REL_GREATER:
    return vec_distance(ship_position, target_position) <= condition->distance;
  case REL_GREATER_EQUAL:
    return vec_distance(ship_position, target_position) > condition->distance;
  case REL_EQUAL:
    return vec_distance(ship_position, target_position) >= condition->distance;
  case REL_LESS:
    return vec_distance(ship_position, target_position) == condition->distance;
  case REL_LESS_EQUAL:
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
 *  @note DOS VA 0x80dbc [asm]. */
bool tactics_when_delay(TacticDeltaCondition *condition)
{
  if (g_tactic_trace) {
    mono_print("TACTIC> When Delta\n");
    mono_print("TACTIC> time    = %ld\n", condition->delay);
  }
  if (condition->deadline == 0)
    condition->deadline = g_game_clock + condition->delay;
  if (condition->deadline <= (int)g_game_clock) {
    condition->deadline = 0;
    return true;
  }
  return false;
}

/** @brief Returns true once in n times, at random.
 *  @note DOS VA 0x80e37, 60 bytes. */
bool tactics_when_random(int *args)

{
  uint roll;
  
  roll = util_random_below(*args);
  return roll == 1;
}

/** @brief Runs a battle: sets it up, runs the tactical and engineering screens, and returns the next screen. */
int space_run_combat(void)
{
  int i;
  int other_ships;

  other_ships = 0;
  space_combat_open();
  if (g_difficulty != g_last_difficulty) {
    switch (g_difficulty) {
      case DIFFICULTY_EASY:
        *((char *)g_space_env + 0x75) = 1;
        break;
      case DIFFICULTY_NORMAL:
        *((char *)g_space_env + 0x75) = 0;
        break;
      case DIFFICULTY_HARD:
        *((char *)g_space_env + 0x75) = 0;
        break;
      default:
        break;
    }
    g_last_difficulty = g_difficulty;
  }
  if (g_space_env != 0 && *(*(int * *)&g_space_env) == 0) {
    mech_space_toggle_button((char *)((*(int * *)&g_space_env)[0x24]));
  }
  if (*((char *)g_space_env + 0x75) != '\0') {
    if (g_combat_state != 0 && g_combat_state->ship_count > 1) {
      for (i = 1; i < g_combat_state->ship_count; i++) {
        if ((!(g_combat_state->ships[i]->flags & 0x8000000)) ? 1 : 0) {
          other_ships = 1;
        }
      }
      if (other_ships != 0) {
        int panel;

        fx_raise_shields_full();
        g_weapons_armed = 0;
        anim_toggle_weapons();
        anim_sliders_full();
        panel = *(int *)((*(int * *)&g_space_env)[10] + 0xe3c);
        *(int *)(panel + 4) = 100;
        panel = *(int *)((*(int * *)&g_space_env)[10] + 0xe90);
        *(int *)(panel + 4) = 100;
        if (g_alert_level != 4) {
          fx_set_alert_level_quiet(4);
        }
      }
    }
  }
  camera_stack_clear();
  g_space_mode = 7;
  g_reactor_warning_active = 0;
  if (g_ai_active != 0) {
    anim_tactical_ai_enable();
  }
  else {
    anim_tactical_ai_disable();
  }
  if (g_combat_state->ship_count > 1) {
    /* The original tests the player's target here but does nothing with the result. [asm] 0x81046 */
    if (g_combat_state->player != 0 && g_combat_state->player->target != 0) {
    }
    geoload_select_target(g_combat_state->ship_count - 1);
  }
  scanner_queue_ship_texts();
  camera_reset_view();
  camera_cut_to(g_combat_state->player,0);
  if (g_space_env != 0 && *(*(int * *)&g_space_env) == 0) {
    mech_space_toggle_button((char *)((*(int * *)&g_space_env)[0x24]));
  }
  anim_set_weapons(g_weapons_armed);
  anim_set_shields(g_shields_raised);
  fx_set_alert_level(g_alert_level);
  anim_select_target(g_combat_state->player);
  if (g_combat_state->player->target != 0) {
    g_combat_state->target = g_combat_state->player->target;
  }
  spcutil_combat_loop();
  if ((bool)(g_space_flags & 1) && !(bool)(g_space_flags & 2)) {
    mech_engineering_close();
  }
  if ((bool)(g_space_flags & 2)) {
    if (g_space_mode == 9) {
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
  
  env = (SpcEnv *)(mem_alloc(0xac,"SpcEnv","..\\space\\space.cpp",0x16d));
  if (env == 0x0) {
    mono_print("%s\n","Error: Couldn\'t create space combat environment!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x16e);
    sttng_fatal_error(0,"Error: Couldn\'t create space combat environment!\n",config_error_exit_code());
  }
  env->open = 1;
  env->unused_a8 = 0xcf;
  env->art = 0;
  env->pictures = 0;
  env->tabs = 0;
  env->unused_80 = 0;
  env->labels = 0;
  env->gauges = 0;
  env->buttons = 0;
  env->toggles = 0;
  env->animations = 0;
  env->sensors = 0;
  if ((int)g_difficulty >= 1) {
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
  if (*(unsigned char *)((*(int * *)&g_space_env) + 0x2a) != 0xcf) {
    mono_print("%s\n","Space structure seems corrupt.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x198);
    sttng_fatal_error(0,"Space structure seems corrupt.",config_error_exit_code());
  }
  if (*(*(int * *)&g_space_env) == 0) {
    space_combat_close();
  }
  *(byte *)((*(int * *)&g_space_env) + 0x2a) = 0;
  mem_free((int)g_space_env,(int)("..\\space\\space.cpp"),(int)0x19f);
  g_space_env = 0;
  return 1;
}


/** @brief Ends a battle: runs the destroyed ships' scripts and frees ships, effects and pictures.
 *  @note DOS VA 0x8136a, 770 bytes. */
bool space_combat_close(void)
{
  struct HelmPages { char reserved_00[0x14]; struct { int count; int buttons; int reserved_08[2]; } pages[6]; };
  int i;

  mem_free((int)(*(int *)((*(int * *)&g_space_env)[0x21] + 0x10)),(int)("..\\space\\space.cpp"),(int)0x1ae);
  dbgmenu_tools_memory_sanity_check();
  key_disable_held();
  units_control_audio(0,3,8,0,shiploop_get_sound_volume());
  audio_shutdown_stub();
  if (!g_mono_modal_flag) {
    for (i = 0; i < g_combat_state->ship_count; i++) {
      CombatShip *ship = g_combat_state->ships[i];
      if (ship != 0) if ((((ship->flags & 0x80) ? 1 : 0) || ship->destroyed != 0) && ship->object != 0) {
        ShipScriptEvent event;

        event.kind = 6;
        event.object = (int)ship->object;
        event.source = -1;
        event.value = 0;
        event.target = -1;
        event.timer = -1;
        ai_run_destroyed_script((int)&event);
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
  if (*(int *)((*(int * *)&g_space_env)[0x29] + 0x18) != 0) {
    sound_free_sample((DosSample *)(*(Menu * *)((*(int * *)&g_space_env)[0x29] + 0x18)));
  }
  if (*(int *)((*(int * *)&g_space_env)[0x29] + 0x14) != 0) {
    sound_free_sample((DosSample *)(*(Menu * *)((*(int * *)&g_space_env)[0x29] + 0x14)));
  }
  if (*(int *)((*(int * *)&g_space_env)[0x29] + 0x10) != 0) {
    sound_free_sample((DosSample *)(*(Menu * *)((*(int * *)&g_space_env)[0x29] + 0x10)));
  }
  if (*(int *)(*(int * *)&g_space_env)[0x29] != 0) {
    sound_free_sample((DosSample *)(*(Menu * *)(*(int * *)&g_space_env)[0x29]));
  }
  *(int *)((*(int * *)&g_space_env)[0x29] + 0x18) = 0;
  *(int *)((*(int * *)&g_space_env)[0x29] + 0x14) = 0;
  *(int *)((*(int * *)&g_space_env)[0x29] + 0x10) = 0;
  *(int *)(*(int * *)&g_space_env)[0x29] = 0;
  *(int *)((*(int * *)&g_space_env)[0x29] + 0xc) = 0;
  dbgmenu_tools_memory_sanity_check();
  mem_free((int)((*(int * *)&g_space_env)[0x29]),(int)("..\\space\\space.cpp"),(int)0x206);
  for (i = 0; i < 6; i++) {
    mem_free((int)(((HelmPages *)g_space_env)->pages[i].buttons),(int)("..\\space\\space.cpp"),(int)0x20f);
  }
  spcutil_free_bitmaps();
  geoload_update_ship_map_cells();
  geoload_free_combat();
  camera_free();
  lib3d_shutdown();
  g_space_flags &= 0xf7;
  g_space_flags &= 0xfb;
  g_ai_active = 0;
  *(*(int * *)&g_space_env) = 1;
  g_space_target_id = 0xffffffff;
  mono_print("SPACE COMBAT REDUCED.\n");
  return 1;
}


/** @brief Prepares a battle: loads the tactical screen, the ships and their effects. */
bool space_combat_open(void)

{
  g_space_resume_requested = 0;
  bridge_cleanup_sprites(1);
  audio_init_stub();
  key_enable_held();
  if ((g_space_env == 0) || ((*(unsigned char *)((*(int * *)&g_space_env) + 0x2a) & 0xff) != 0xcf)) {
    mono_print("%s\n","Not a valid environment pointer!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x240);
    sttng_fatal_error(0,"Not a valid environment pointer!",config_error_exit_code());
  }
  camera_create();
  if (lib3d_init() != 0) {
    mono_print("%s\n","Not enough memory! Program is aborted.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x24b);
    sttng_fatal_error(0,"Not enough memory! Program is aborted.",config_error_exit_code());
  }
  help_setup_viewport();
  light_set_ambient(0x3f0ccccd);
  spcutil_load_bitmaps();
  if ((*(int * *)&g_space_env)[3] == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Initialization failed! Program is aborted.", "..\\space\\space.cpp",600);
    lib3d_shutdown();
    mono_print("%s\n","Combat initialization failed!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x25c);
    sttng_fatal_error(0,"Combat initialization failed!\n",config_error_exit_code());
  }
  spcutil_setup_screen();
  stars_enough_memory_star();
  (*(int * *)&g_space_env)[0x29] = (int)mem_alloc(0x1c,"SndPtr","..\\space\\space.cpp",0x274);
  if ((*(int * *)&g_space_env)[0x29] == 0) {
    mono_print("%s\n","Couldn\'t create a table of sound pointers");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x277);
    sttng_fatal_error(0,"Couldn\'t create a table of sound pointers",config_error_exit_code());
  }
  *(int *)((*(int * *)&g_space_env)[0x29] + 4) = g_sound_click;
  *(int *)((*(int * *)&g_space_env)[0x29] + 8) = g_sound_select;
  *(int *)((*(int * *)&g_space_env)[0x29] + 0xc) = g_sound_button;
  *(int * *)(*(int * *)&g_space_env)[0x29] = sound_load_sample("beep1.mac",0,0);
  *(int * *)((*(int * *)&g_space_env)[0x29] + 0x10) = sound_load_sample("photonto.mac",0,0);
  *(int * *)((*(int * *)&g_space_env)[0x29] + 0x14) = sound_load_sample("klingon1.mac",0,0);
  *(int * *)((*(int * *)&g_space_env)[0x29] + 0x18) = sound_load_sample("computer.mac",0,0);
  g_space_flags = g_space_flags | 4;
  g_space_view_scale = 0;
  g_space_init_mode = 3;
  if (!spcutil_init_panels()) {
    mono_print("%s\n","LoadScreens failed");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x28d);
    sttng_fatal_error(0,"LoadScreens failed",config_error_exit_code());
  }
  units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_sound_volume());
  geoload_create_combat();
  if ((g_viewscr_trigger_arg != -1) && (g_viewscr_trigger_arg != 0x50)) {
    g_ai_active = 1;
    geoload_load_combat_screen(g_viewscr_trigger_arg);
  }
  else {
    g_ai_active = 0;
    if (g_viewscr_trigger_arg != 0x50) {
      geoload_load_combat_screen(8);
    }
    else {
      geoload_load_combat_screen(0x50);
    }
  }
  viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,0xaab);
  render_flags_set(0x4000);
  light_add_dir(0,0xbf800000,0x3f800000);
  weapons_create_torpedoes();
  texture_grid_init();
  fx_load_explosions();
  cpputils_update_rect(0,0,0x27f,0x1df);
  weapons_shield_gauges_update(1);
  weapons_torpedo_gauges_update(1);
  g_space_flags = g_space_flags | 4;
  *(*(int * *)&g_space_env) = 0;
  help_reset_bindings();
  help_load_options();
  g_shields_raised_full = 0;
  return true;
}

/** @brief Writes the ship and battle state to a saved game.
 *  @note DOS VA 0x81ab1, 1165 bytes. */
void space_save_block(int file)

{
  EngineeringUnit *unit;
  int i;
  int value;
  int marker;
  
  marker = 0x8080808;
  crt_fwrite((const void *)&marker,4,1,(void *)file);
  crt_fwrite((const void *)&g_ai_active,4,1,(void *)file);
  crt_fwrite((const void *)&g_viewscr_trigger_arg,4,1,(void *)file);
  if (g_player_ship != 0) {
    marker = 0xa0a0a0a;
    crt_fwrite((const void *)&marker,4,1,(void *)file);
    crt_fwrite((const void *)g_player_ship,0x1e,1,(void *)file);
    crt_fwrite((const void *)(&g_player_ship->unit_count),4,1,(void *)file);
    crt_fwrite((const void *)(&g_player_ship->ship_class),4,1,(void *)file);
    crt_fwrite((const void *)(&g_player_ship->power),0x68,1,(void *)file);
    crt_fwrite((const void *)(&g_player_ship->report),0x38,1,(void *)file);
    gl_link_unit_gauges(g_player_ship);
    for (i = 0; i < (int)g_player_ship->unit_count; i++) {
      unit = &g_player_ship->units[i];
      crt_fwrite((const void *)(&unit->power),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->power_setting),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->max_power),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->nominal_draw),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->drain_rate),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->damage),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->damage_shown),4,1,(void *)file);
      crt_fwrite((const void *)((int)unit + 0x68),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->minimum_damage),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->damage_capacity),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->weight),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->power_limit),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->requested_power),4,1,(void *)file);
      crt_fwrite((const void *)(&unit->repair_target),4,1,(void *)file);
      if (unit->power_gauge != 0) {
        value = unit->power_gauge->marker;
      }
      else {
        value = 0xffffffff;
      }
      crt_fwrite((const void *)&value,4,1,(void *)file);
      if (unit->power_gauge != 0) {
        value = unit->power_gauge->value;
      }
      else {
        value = 0xffffffff;
      }
      crt_fwrite((const void *)&value,4,1,(void *)file);
      if (unit->damage_gauge != 0) {
        value = unit->damage_gauge->marker;
      }
      else {
        value = 0xffffffff;
      }
      crt_fwrite((const void *)&value,4,1,(void *)file);
      if (unit->damage_gauge != 0) {
        value = unit->damage_gauge->value;
      }
      else {
        value = 0xffffffff;
      }
      crt_fwrite((const void *)&value,4,1,(void *)file);
    }
    gl_ship_unlink_gauges(g_player_ship);
    marker = 0xa0a0a0a0;
    crt_fwrite((const void *)&marker,4,1,(void *)file);
  }
  marker = 0xb0b0b0b;
  crt_fwrite((const void *)&marker,4,1,(void *)file);
  crt_fwrite((const void *)&g_weapons_armed,1,1,(void *)file);
  crt_fwrite((const void *)&g_space_saved_block,4,1,(void *)file);
  crt_fwrite((const void *)&g_shields_raised,1,1,(void *)file);
  crt_fwrite((const void *)(&g_engineering_env->delegate_on),1,1,(void *)file);
  crt_fwrite((const void *)(&g_space_env->delegate_on),1,1,(void *)file);
  crt_fwrite((const void *)(&g_space_env->full_view),1,1,(void *)file);
  crt_fwrite((const void *)&g_alert_level,4,1,(void *)file);
  marker = 0xb0b0b0b0;
  crt_fwrite((const void *)&marker,4,1,(void *)file);
  marker = 0x80808080;
  crt_fwrite((const void *)&marker,4,1,(void *)file);
  return;
}

/** @brief Reads the ship and battle state from a saved game. */
void space_load_block(int file)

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
    memset(g_combat_state,0,0x40);
    g_combat_state->unused_3c = 0xffffffff;
    g_combat_state->ship_slot = 0xffffffff;
    g_combat_state->unused_3c = 0xffffffff;
  }
  if (g_player_ship != 0) {
    gl_ship_free(g_player_ship);
    g_player_ship = 0x0;
  }
  crt_fread((void *)&marker,4,1,(void *)file);
  if (marker != 0x8080808) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x361);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  crt_fread((void *)&g_ai_active,4,1,(void *)file);
  crt_fread((void *)&g_viewscr_trigger_arg,4,1,(void *)file);
  crt_fread((void *)&marker,4,1,(void *)file);
  if (marker == 0xa0a0a0a) {
    if (g_player_ship == 0) {
      g_player_ship = (SHIPUNIT *)(int(gl_ship_create(0)));
    }
    crt_fread((void *)g_player_ship,0x1e,1,(void *)file);
    crt_fread((void *)(&g_player_ship->unit_count),4,1,(void *)file);
    crt_fread((void *)(&g_player_ship->ship_class),4,1,(void *)file);
    reactor_a_unit = g_player_ship->power.reactors[0].unit;
    reactor_b_unit = g_player_ship->power.reactors[1].unit;
    battery_unit = g_player_ship->power.battery_unit;
    crt_fread((void *)(&g_player_ship->power),0x68,1,(void *)file);
    g_player_ship->power.reactors[0].unit = reactor_a_unit;
    g_player_ship->power.reactors[1].unit = reactor_b_unit;
    g_player_ship->power.battery_unit = battery_unit;
    crt_fread((void *)(&g_player_ship->report),0x38,1,(void *)file);
    gl_link_unit_gauges(g_player_ship);
    for (i = 0; i < (int)g_player_ship->unit_count; i++) {
      unit = &g_player_ship->units[i];
      crt_fread((void *)(&unit->power),4,1,(void *)file);
      crt_fread((void *)(&unit->power_setting),4,1,(void *)file);
      crt_fread((void *)skipped,4,1,(void *)file);
      crt_fread((void *)skipped,4,1,(void *)file);
      crt_fread((void *)(&unit->drain_rate),4,1,(void *)file);
      unit->drain_tick = 0;
      unit->next_tick = 0;
      unit->repair_tick = 0;
      crt_fread((void *)(&unit->damage),4,1,(void *)file);
      crt_fread((void *)(&unit->damage_shown),4,1,(void *)file);
      if (unit->damage != 0) {
        unit->power = 0;
      }
      crt_fread((void *)skipped,4,1,(void *)file);
      crt_fread((void *)skipped,4,1,(void *)file);
      crt_fread((void *)skipped,4,1,(void *)file);
      crt_fread((void *)skipped,4,1,(void *)file);
      crt_fread((void *)(&unit->power_limit),4,1,(void *)file);
      crt_fread((void *)(&unit->requested_power),4,1,(void *)file);
      crt_fread((void *)(&unit->repair_target),4,1,(void *)file);
      crt_fread((void *)&value,4,1,(void *)file);
      if (value != -1) {
        if (unit->power_gauge != 0) {
          unit->power_gauge->marker = value;
        }
      }
      crt_fread((void *)&value,4,1,(void *)file);
      if (value != -1) {
        if (unit->power_gauge != 0) {
          unit->power_gauge->value = value;
        }
      }
      crt_fread((void *)&value,4,1,(void *)file);
      if (value != -1) {
        if (unit->damage_gauge != 0) {
          unit->damage_gauge->marker = value;
        }
      }
      crt_fread((void *)&value,4,1,(void *)file);
      if (value != -1) {
        if (unit->damage_gauge != 0) {
          unit->damage_gauge->value = value;
        }
      }
    }
    gl_ship_unlink_gauges(g_player_ship);
    crt_fread((void *)&marker,4,1,(void *)file);
    if (marker != -0x5f5f5f60) {
      mono_print("Bad file load in LoadSpaceCombat().\n");
    }
  }
  else if (g_player_ship == 0) {
    g_player_ship = gl_ship_create(0);
  }
  crt_fread((void *)&marker,4,1,(void *)file);
  if (marker != 0xb0b0b0b) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3c9);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  crt_fread((void *)&g_weapons_armed,1,1,(void *)file);
  crt_fread((void *)&g_space_saved_block,4,1,(void *)file);
  crt_fread((void *)&g_shields_raised,1,1,(void *)file);
  crt_fread((void *)skipped_byte,1,1,(void *)file);
  crt_fread((void *)skipped_byte,1,1,(void *)file);
  crt_fread((void *)((*(int * *)&g_space_env) + 0x1d),1,1,(void *)file);
  crt_fread((void *)&g_alert_level,4,1,(void *)file);
  fx_set_alert_level(g_alert_level);
  crt_fread((void *)&marker,4,1,(void *)file);
  if (marker != -0x4f4f4f50) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3dc);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  crt_fread((void *)&marker,4,1,(void *)file);
  if (marker != -0x7f7f7f80) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3e1);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  if (g_engineering_env != 0) {
    if (g_difficulty == DIFFICULTY_HARD) {
      g_engineering_env->delegate_on = '\0';
    }
    else {
      g_engineering_env->delegate_on = '\x01';
    }
    if (*(char *)g_engineering_env == '\0') {
      mech_autopower_button((char *)g_engineering_env->delegate_switch);
    }
  }
  if (g_space_env != 0) {
    switch (g_difficulty) {
    case DIFFICULTY_EASY:
      g_space_env->delegate_on = 1;
      break;
    case DIFFICULTY_NORMAL:
      g_space_env->delegate_on = 0;
      break;
    case DIFFICULTY_HARD:
      g_space_env->delegate_on = 0;
      break;
    default:
      break;
    }
    if (*(*(int * *)&g_space_env) == 0) {
      mech_space_toggle_button((char *)((*(int * *)&g_space_env)[0x24]));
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

  for (i = 0; i < 6; i++) {
    g_space_env->panels[i].items[0].visible = 0;
    g_space_env->panels[i].items[28].visible = 1;
  }
  g_space_redraw = 1;
}

/** Show the six space-screen panels again and ask for a redraw.
 *  @note DOS VA 0x826ff [asm]. */
void space_panels_show(void)
{
  int i;

  for (i = 0; i < 6; i++) {
    g_space_env->panels[i].items[0].visible = 1;
    g_space_env->panels[i].items[28].visible = 0;
  }
  g_space_redraw = 1;
}

int saveio_enterprise(int file,int loading)

{
  if (loading != 0) {
    space_load_block(file);
  }
  else {
    space_save_block(file);
  }
  return 1;
}
