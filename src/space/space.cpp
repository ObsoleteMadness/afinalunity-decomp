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
extern undefined4 g_engineering_env;  /**< DOS 0x1896a0 */
extern undefined4 g_player_ship;  /**< DOS 0x1896a8 */
struct SpaceEnvPanels;
extern SpaceEnvPanels *g_space_env;

/** The event a ship's script is run with when it is lost. [asm] 0x8143e */
struct ShipScriptEvent {
  char kind;                        /* +0x00: 6 use */
  char field_0x1[3];
  int object;                       /* +0x04 */
  int source;                       /* +0x08 */
  int value;                        /* +0x0c */
  int target;                       /* +0x10 */
  int timer;                        /* +0x14 */
};
/** The ships of the running combat. */
struct SpaceShipList {
  uint count;
  uint field_0x4[3];
  int ships[8];                     /* +0x10 */
};

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern undefined4 g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern undefined1 g_space_resume_requested;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern undefined4 g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Last difficulty value seen by space_run_combat (detects a change). [inf] (DOS 0x16642c) */
extern undefined4 g_last_difficulty;  /**< DOS 0x16642c */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern undefined1 g_weapons_armed;  /**< DOS 0x210d60 */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern undefined4 g_alert_level;  /**< DOS 0x210d5c */

/** Space animation byte (passed to anim_set_shields, saved with the combat state). [inf] (DOS 0x210d61) */
extern undefined1 g_shields_raised;  /**< DOS 0x210d61 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern undefined1 g_space_flags;  /**< DOS 0x210df4 */

/** Target/selection id, 0xffffffff = none. [inf] (DOS 0x166430) */
extern undefined4 g_space_target_id;  /**< DOS 0x166430 */

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] (DOS 0x210924) */
extern undefined4 g_sound_click;  /**< DOS 0x210924 */

/** Value copied into the sub-record at +8. [inf] (DOS 0x210930) */
extern undefined4 g_sound_select;  /**< DOS 0x210930 */

/** Value copied into the sub-record at +0xc. [inf] (DOS 0x21092c) */
extern undefined4 g_sound_button;  /**< DOS 0x21092c */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern undefined4 g_space_init_flag_a;  /**< DOS 0x210e08 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern undefined4 g_space_init_mode;  /**< DOS 0x210e18 */

/** Cleared during space initialisation. [inf] (DOS 0x210d58) */
extern undefined1 g_shields_raised_full;  /**< DOS 0x210d58 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern undefined4 g_space_saved_block;  /**< DOS 0x210e94 */
int crt_fwrite(...);

int crt_fread(...);
int vec_distance(...);
int viewport_set(...);
int render_flags_set(...);
int runtime_bcbdc(...);
int lib3d_shutdown(...);
int light_set_ambient(...);
int light_add_dir(...);
bool tactics_when_orientation_old(void);
int space_run_combat(void);
SpcEnv * space_environment_create(void);
char space_environment_destroy(void);
char space_combat_close(void);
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
    mono_print("TACTIC> val  = %f\n", (double)condition->coordinate);
  }
  ship_position = (float *)(g_tactic_ship + 0x12c);
  if (condition->subject < 0)
    negate = 1;
  switch (condition->subject > 0 ? condition->subject : -condition->subject) {
  case 0:
    value = condition->coordinate;
    break;
  case 25:
    subject_position = (float *)(g_tactic_ship + 0x12c);
    break;
  case 24:
  case 26:
    subject_position = (float *)(g_tactic_target + 0x12c);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of position (%d)\n", condition->subject);
    break;
  }
  switch (condition->axis) {
  case 1:
    if (value == 0.0)
      value = subject_position[0];
    coordinate = ship_position;
    break;
  case 2:
    if (value == 0.0)
      value = subject_position[1];
    coordinate = ship_position + 1;
    break;
  case 3:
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
  case 3:
    return *coordinate == value;
  case 1:
    return *coordinate > value;
  case 2:
    return *coordinate >= value;
  case 4:
    return *coordinate < value;
  case 5:
    return *coordinate <= value;
  case 6:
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
#define WAY_DELTA(axis) (*(float *)(g_tactic_ship + 0x12c + (axis) * 4) - *(float *)(g_tactic_ship + 0x1b8 + (axis) * 4))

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
    mono_print("TACTIC> val  = %f\n", (double)condition->value);
  }
  if (*(char *)(g_tactic_ship + 0x1c4) == (char)0)
    return false;
  dx = WAY_DELTA(0) > 0.0 ? WAY_DELTA(0) : -WAY_DELTA(0);
  dy = WAY_DELTA(1) > 0.0 ? WAY_DELTA(1) : -WAY_DELTA(1);
  dz = WAY_DELTA(2) > 0.0 ? WAY_DELTA(2) : -WAY_DELTA(2);
  distance = sqrt(dx * dx + dy * dy + dz * dz);
  value = condition->value;
  switch (condition->axis) {
  case 1:
    value = dx;
    break;
  case 2:
    measure = dy;
    break;
  case 3:
    measure = dz;
    break;
  case 5:
    measure = (dx > dy ? dx : dy) > dz ? (dx > dy ? dx : dy) : dz;
    break;
  case 4:
    measure = (dx < dy ? dx : dy) < dz ? (dx < dy ? dx : dy) : dz;
    break;
  case 6:
    measure = distance;
    break;
  }
  switch (condition->relation) {
  case 3:
    return measure > value + -0.0005 && measure < value + 0.0005;
  case 1:
    return measure > value;
  case 2:
    return measure >= value;
  case 4:
    return measure < value;
  case 5:
    return measure <= value;
  case 6:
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
  ship_angles = (int *)(g_tactic_ship + 0x150);
  if (condition->subject < 0)
    negate = 1;
  switch (condition->subject > 0 ? condition->subject : -condition->subject) {
  case 0:
    value = condition->value;
    break;
  case 25:
    subject_angles = (int *)(g_tactic_ship + 0x150);
    break;
  case 24:
  case 26:
    subject_angles = (int *)(g_tactic_target + 0x150);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    break;
  }
  switch (condition->axis) {
  case 11:
    if (value == 0)
      value = subject_angles[0];
    selected = ship_angles;
    break;
  case 12:
    if (value == 0)
      value = subject_angles[1];
    selected = ship_angles + 1;
    break;
  case 13:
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
  case 1:
    return *selected > value;
  case 2:
    return *selected >= value;
  case 3:
    return *selected == value;
  case 4:
    return *selected < value;
  case 5:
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
  case 0:
    speed = condition->speed;
    break;
  case 25:
    speed = (int)*(float *)(g_tactic_ship + 0x190);
    break;
  case 24:
  case 26:
    speed = (int)*(float *)(g_tactic_target + 0x190);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of WHEN SPEED\n");
    break;
  }
  if (negate)
    speed = -speed;
  switch (condition->relation) {
  case 1:
    return speed < *(float *)(g_tactic_ship + 0x190);
  case 2:
    return speed <= *(float *)(g_tactic_ship + 0x190);
  case 3:
    return speed == *(float *)(g_tactic_ship + 0x190);
  case 4:
    return speed > *(float *)(g_tactic_ship + 0x190);
  case 5:
    return speed >= *(float *)(g_tactic_ship + 0x190);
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

  ship_position = (float *)(g_tactic_ship + 0x12c);
  target_position = (float *)(g_tactic_target + 0x12c);
  if (g_tactic_trace) {
    mono_print("TACTIC> Proximity\n");
    mono_print("TACTIC> relation  =  %s\n", tactic_relation_names[condition->relation]);
    mono_print("TACTIC> val       =  %f\n", (double)condition->distance);
  }
  switch (condition->relation) {
  case 1:
    return vec_distance(ship_position, target_position) <= condition->distance;
  case 2:
    return vec_distance(ship_position, target_position) > condition->distance;
  case 3:
    return vec_distance(ship_position, target_position) >= condition->distance;
  case 4:
    return vec_distance(ship_position, target_position) == condition->distance;
  case 5:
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
bool tactics_when_random(undefined4 *param_1)

{
  uint uVar1;
  
  uVar1 = util_random_below(*param_1);
  return uVar1 == 1;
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
      case 0:
        *((char *)(*(int **)((undefined4 *)&g_space_env)) + 0x75) = 1;
        break;
      case 1:
        *((char *)(*(int **)((undefined4 *)&g_space_env)) + 0x75) = 0;
        break;
      case 2:
        *((char *)(*(int **)((undefined4 *)&g_space_env)) + 0x75) = 0;
        break;
      default:
        break;
    }
    g_last_difficulty = g_difficulty;
  }
  if ((*(int **)((undefined4 *)&g_space_env)) != 0 && *(*(int **)((undefined4 *)&g_space_env)) == 0) {
    mech_space_toggle_button((*(int **)((undefined4 *)&g_space_env))[0x24]);
  }
  if (*((char *)(*(int **)((undefined4 *)&g_space_env)) + 0x75) != '\0') {
    if (g_combat_state != 0 && *(uint *)g_combat_state > 1) {
      for (i = 1; (uint)i < *(uint *)g_combat_state; i++) {
        if ((!(bool)(*(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0x2b) & 8)) ? 1 : 0) {
          other_ships = 1;
        }
      }
      if (other_ships != 0) {
        int panel;

        fx_raise_shields_full();
        g_weapons_armed = 0;
        anim_toggle_weapons();
        anim_sliders_full();
        panel = *(int *)((*(int **)((undefined4 *)&g_space_env))[10] + 0xe3c);
        *(int *)(panel + 4) = 100;
        panel = *(int *)((*(int **)((undefined4 *)&g_space_env))[10] + 0xe90);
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
  if (*(uint *)g_combat_state > 1) {
    /* The original tests the player's target here but does nothing with the result. [asm] 0x81046 */
    if (*(int *)&g_combat_state->field_0xc != 0 && *(int *)(*(int *)&g_combat_state->field_0xc + 0x548) != 0) {
    }
    geoload_select_target(*(int *)g_combat_state - 1);
  }
  scanner_queue_ship_texts();
  camera_reset_view();
  camera_cut_to(*(undefined4 *)&g_combat_state->field_0xc,0);
  if ((*(int **)((undefined4 *)&g_space_env)) != 0 && *(*(int **)((undefined4 *)&g_space_env)) == 0) {
    mech_space_toggle_button((*(int **)((undefined4 *)&g_space_env))[0x24]);
  }
  anim_set_weapons(g_weapons_armed);
  anim_set_shields(g_shields_raised);
  fx_set_alert_level(g_alert_level);
  anim_select_target(*(undefined4 *)&g_combat_state->field_0xc);
  if (*(int *)(*(int *)&g_combat_state->field_0xc + 0x548) != 0) {
    *(int *)&g_combat_state->field_0x4 = *(int *)(*(int *)&g_combat_state->field_0xc + 0x548);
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
  SpcEnv *pSVar1;
  
  pSVar1 = (SpcEnv *)(mem_alloc(0xac,"SpcEnv","..\\space\\space.cpp",0x16d));
  if (pSVar1 == (SpcEnv *)0x0) {
    mono_print("%s\n","Error: Couldn\'t create space combat environment!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x16e);
    sttng_fatal_error(0,"Error: Couldn\'t create space combat environment!\n",config_error_exit_code());
  }
  *(undefined4 *)pSVar1 = 1;
  pSVar1->field_0xa8 = 0xcf;
  *(undefined4 *)&pSVar1->field_0xc = 0;
  *(undefined4 *)&pSVar1->field_0x78 = 0;
  *(undefined4 *)&pSVar1->field_0x7c = 0;
  *(undefined4 *)&pSVar1->field_0x80 = 0;
  *(undefined4 *)&pSVar1->field_0x84 = 0;
  *(undefined4 *)&pSVar1->field_0x88 = 0;
  *(undefined4 *)&pSVar1->field_0x8c = 0;
  *(undefined4 *)&pSVar1->field_0x90 = 0;
  *(undefined4 *)&pSVar1->field_0x94 = 0;
  *(undefined4 *)&pSVar1->field_0x98 = 0;
  if ((int)g_difficulty >= 1) {
    pSVar1->field_0x75 = 0;
  }
  else {
    pSVar1->field_0x75 = 1;
  }
  return pSVar1;
}

/** @brief Closes the battle if it is running and frees the tactical screen's environment. */
char space_environment_destroy(void)
{
  if ((*(int **)((undefined4 *)&g_space_env)) == 0) {
    return 0;
  }
  if (*(unsigned char *)((*(int **)((undefined4 *)&g_space_env)) + 0x2a) != 0xcf) {
    mono_print("%s\n","Space structure seems corrupt.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x198);
    sttng_fatal_error(0,"Space structure seems corrupt.",config_error_exit_code());
  }
  if (*(*(int **)((undefined4 *)&g_space_env)) == 0) {
    space_combat_close();
  }
  *(undefined1 *)((*(int **)((undefined4 *)&g_space_env)) + 0x2a) = 0;
  mem_free((*(int **)((undefined4 *)&g_space_env)),"..\\space\\space.cpp",0x19f);
  (*(int **)((undefined4 *)&g_space_env)) = 0;
  return 1;
}


/** @brief Ends a battle: runs the destroyed ships' scripts and frees ships, effects and pictures.
 *  @note DOS VA 0x8136a, 770 bytes. */
char space_combat_close(void)
{
  struct HelmPages { char field_0x0[0x14]; struct { int count; int buttons; int field_0x8[2]; } pages[6]; };
  int i;

  mem_free(*(undefined4 *)((*(int **)((undefined4 *)&g_space_env))[0x21] + 0x10),"..\\space\\space.cpp",0x1ae);
  dbgmenu_tools_memory_sanity_check();
  key_disable_held();
  units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
  audio_shutdown_stub();
  if (!(g_mono_modal_flag)) {
    for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
      int ship = ((SpaceShipList *)g_combat_state)->ships[i];
      if (ship != 0) if (((((bool)(*(int *)(ship + 0x28) & 0x80)) ? 1 : 0) || *(int *)(ship + 0x24) != 0) && *(int *)(ship + 0xcc) != 0) {
        ShipScriptEvent event;

        event.kind = 6;
        event.object = *(int *)(ship + 0xcc);
        event.source = -1;
        event.value = 0;
        event.target = -1;
        event.timer = -1;
        ai_run_destroyed_script(&event);
      }
    }
  }
  fx_free_explosions();
  while (*(uint *)g_combat_state > 0) {
    geoload_remove_ship(((SpaceShipList *)g_combat_state)->ships[0]);
  }
  fx_free_tactics();
  camera_clear_scanner_ships();
  stars_free();
  weapons_free_torpedoes();
  scanner_messages_free();
  fx_free_alert_levels();
  if (*(int *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x18) != 0) {
    sound_free_sample(*(Menu **)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x18));
  }
  if (*(int *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x14) != 0) {
    sound_free_sample(*(Menu **)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x14));
  }
  if (*(int *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x10) != 0) {
    sound_free_sample(*(Menu **)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x10));
  }
  if (*(int *)(*(int **)((undefined4 *)&g_space_env))[0x29] != 0) {
    sound_free_sample(*(Menu **)(*(int **)((undefined4 *)&g_space_env))[0x29]);
  }
  *(int *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x18) = 0;
  *(int *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x14) = 0;
  *(int *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x10) = 0;
  *(int *)(*(int **)((undefined4 *)&g_space_env))[0x29] = 0;
  *(int *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0xc) = 0;
  dbgmenu_tools_memory_sanity_check();
  mem_free((*(int **)((undefined4 *)&g_space_env))[0x29],"..\\space\\space.cpp",0x206);
  for (i = 0; i < 6; i++) {
    mem_free(((HelmPages *)(*(int **)((undefined4 *)&g_space_env)))->pages[i].buttons,"..\\space\\space.cpp",0x20f);
  }
  spcutil_free_bitmaps();
  geoload_update_ship_map_cells();
  geoload_free_combat();
  camera_free();
  lib3d_shutdown();
  *(byte *)&g_space_flags &= 0xf7;
  *(byte *)&g_space_flags &= 0xfb;
  g_ai_active = 0;
  *(*(int **)((undefined4 *)&g_space_env)) = 1;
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
  if (((*(int **)((undefined4 *)&g_space_env)) == 0) || ((*(unsigned char *)((*(int **)((undefined4 *)&g_space_env)) + 0x2a) & 0xff) != 0xcf)) {
    mono_print("%s\n","Not a valid environment pointer!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x240);
    sttng_fatal_error(0,"Not a valid environment pointer!",config_error_exit_code());
  }
  camera_create();
  if (runtime_bcbdc() != 0) {
    mono_print("%s\n","Not enough memory! Program is aborted.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x24b);
    sttng_fatal_error(0,"Not enough memory! Program is aborted.",config_error_exit_code());
  }
  help_setup_viewport();
  light_set_ambient(0x3f0ccccd);
  spcutil_load_bitmaps();
  if ((*(int **)((undefined4 *)&g_space_env))[3] == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Initialization failed! Program is aborted.", "..\\space\\space.cpp",600);
    lib3d_shutdown();
    mono_print("%s\n","Combat initialization failed!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x25c);
    sttng_fatal_error(0,"Combat initialization failed!\n",config_error_exit_code());
  }
  spcutil_setup_screen();
  stars_enough_memory_star();
  (*(int **)((undefined4 *)&g_space_env))[0x29] = (int)mem_alloc(0x1c,"SndPtr","..\\space\\space.cpp",0x274);
  if ((*(int **)((undefined4 *)&g_space_env))[0x29] == 0) {
    mono_print("%s\n","Couldn\'t create a table of sound pointers");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x277);
    sttng_fatal_error(0,"Couldn\'t create a table of sound pointers",config_error_exit_code());
  }
  *(undefined4 *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 4) = g_sound_click;
  *(undefined4 *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 8) = g_sound_select;
  *(undefined4 *)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0xc) = g_sound_button;
  *(undefined4 **)(*(int **)((undefined4 *)&g_space_env))[0x29] = sound_load_sample("beep1.mac",0,0);
  *(undefined4 **)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x10) = sound_load_sample("photonto.mac",0,0);
  *(undefined4 **)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x14) = sound_load_sample("klingon1.mac",0,0);
  *(undefined4 **)((*(int **)((undefined4 *)&g_space_env))[0x29] + 0x18) = sound_load_sample("computer.mac",0,0);
  g_space_flags = g_space_flags | 4;
  g_space_init_flag_a = 0;
  g_space_init_mode = 3;
  if (!spcutil_init_panels()) {
    mono_print("%s\n","LoadScreens failed");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x28d);
    sttng_fatal_error(0,"LoadScreens failed",config_error_exit_code());
  }
  units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_dat_102ac4());
  geoload_create_combat();
  if (((g_viewscr_trigger_arg != -1) && (g_viewscr_trigger_arg != 0x50))) {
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
  *(*(int **)((undefined4 *)&g_space_env)) = 0;
  help_reset_bindings();
  help_load_options();
  g_shields_raised_full = 0;
  return true;
}

/** @brief Writes the ship and battle state to a saved game.
 *  @note DOS VA 0x81ab1, 1165 bytes. */
void space_save_block(undefined4 param_1)

{
  int iVar1;
  int local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  local_14 = 0x8080808;
  crt_fwrite(&local_14,4,1,param_1);
  crt_fwrite(&g_ai_active,4,1,param_1);
  crt_fwrite(&g_viewscr_trigger_arg,4,1,param_1);
  if ((*(SHIPUNIT **)&g_player_ship) != 0) {
    local_14 = 0xa0a0a0a;
    crt_fwrite(&local_14,4,1,param_1);
    crt_fwrite((*(SHIPUNIT **)&g_player_ship),0x1e,1,param_1);
    crt_fwrite(&(*(SHIPUNIT **)&g_player_ship)->field33_0x24,4,1,param_1);
    crt_fwrite(&(*(SHIPUNIT **)&g_player_ship)->field_0x50,4,1,param_1);
    crt_fwrite(&(*(SHIPUNIT **)&g_player_ship)->field_0x58,0x68,1,param_1);
    crt_fwrite(&(*(SHIPUNIT **)&g_player_ship)->field_0xc0,0x38,1,param_1);
    gl_link_unit_gauges((*(SHIPUNIT **)&g_player_ship));
    for (local_1c = 0; local_1c < (int)(*(SHIPUNIT **)&g_player_ship)->field33_0x24; local_1c++) {
      iVar1 = (*(SHIPUNIT **)&g_player_ship)->field32_0x20 + local_1c * 0x9c;
      crt_fwrite(iVar1 + 0x30,4,1,param_1);
      crt_fwrite(iVar1 + 0x34,4,1,param_1);
      crt_fwrite(iVar1 + 0x38,4,1,param_1);
      crt_fwrite(iVar1 + 0x3c,4,1,param_1);
      crt_fwrite(iVar1 + 0x4c,4,1,param_1);
      crt_fwrite(iVar1 + 0x60,4,1,param_1);
      crt_fwrite(iVar1 + 100,4,1,param_1);
      crt_fwrite(iVar1 + 0x68,4,1,param_1);
      crt_fwrite(iVar1 + 0x6c,4,1,param_1);
      crt_fwrite(iVar1 + 0x70,4,1,param_1);
      crt_fwrite(iVar1 + 0x84,4,1,param_1);
      crt_fwrite(iVar1 + 0x90,4,1,param_1);
      crt_fwrite(iVar1 + 0x98,4,1,param_1);
      crt_fwrite(iVar1 + 0x94,4,1,param_1);
      if (*(int *)(iVar1 + 0x88) != 0) {
        local_18 = **(undefined4 **)(iVar1 + 0x88);
      }
      else {
        local_18 = 0xffffffff;
      }
      crt_fwrite(&local_18,4,1,param_1);
      if (*(int *)(iVar1 + 0x88) != 0) {
        local_18 = *(undefined4 *)(*(int *)(iVar1 + 0x88) + 4);
      }
      else {
        local_18 = 0xffffffff;
      }
      crt_fwrite(&local_18,4,1,param_1);
      if (*(int *)(iVar1 + 0x8c) != 0) {
        local_18 = **(undefined4 **)(iVar1 + 0x8c);
      }
      else {
        local_18 = 0xffffffff;
      }
      crt_fwrite(&local_18,4,1,param_1);
      if (*(int *)(iVar1 + 0x8c) != 0) {
        local_18 = *(undefined4 *)(*(int *)(iVar1 + 0x8c) + 4);
      }
      else {
        local_18 = 0xffffffff;
      }
      crt_fwrite(&local_18,4,1,param_1);
    }
    gl_ship_unlink_gauges((*(SHIPUNIT **)&g_player_ship));
    local_14 = 0xa0a0a0a0;
    crt_fwrite(&local_14,4,1,param_1);
  }
  local_14 = 0xb0b0b0b;
  crt_fwrite(&local_14,4,1,param_1);
  crt_fwrite(&g_weapons_armed,1,1,param_1);
  crt_fwrite(&g_space_saved_block,4,1,param_1);
  crt_fwrite(&g_shields_raised,1,1,param_1);
  crt_fwrite(g_engineering_env + 0xac,1,1,param_1);
  crt_fwrite((*(undefined4 *)&g_space_env) + 0x75,1,1,param_1);
  crt_fwrite((*(undefined4 *)&g_space_env) + 0x74,1,1,param_1);
  crt_fwrite(&g_alert_level,4,1,param_1);
  local_14 = 0xb0b0b0b0;
  crt_fwrite(&local_14,4,1,param_1);
  local_14 = 0x80808080;
  crt_fwrite(&local_14,4,1,param_1);
  return;
}

/** @brief Reads the ship and battle state from a saved game. */
void space_load_block(undefined4 param_1)

{
  undefined4 local_34;
  undefined4 local_30;
  undefined4 local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;

  undefined1 local_18 [4];
  undefined1 local_14 [4];
  if (g_combat_state != (Combat *)0x0) {
    memset(g_combat_state,0,0x40);
    *(undefined4 *)&g_combat_state->field_0x3c = 0xffffffff;
    *(undefined4 *)&g_combat_state->field_0x8 = 0xffffffff;
    *(undefined4 *)&g_combat_state->field_0x3c = 0xffffffff;
  }
  if ((*(SHIPUNIT **)&g_player_ship) != 0) {
    gl_ship_free((*(SHIPUNIT **)&g_player_ship));
    (*(SHIPUNIT **)&g_player_ship) = (undefined4)((SHIPUNIT *)0x0);
  }
  crt_fread(&local_24,4,1,param_1);
  if (local_24 != 0x8080808) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x361);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  crt_fread(&g_ai_active,4,1,param_1);
  crt_fread(&g_viewscr_trigger_arg,4,1,param_1);
  crt_fread(&local_24,4,1,param_1);
  if (local_24 == 0xa0a0a0a) {
    if ((*(SHIPUNIT **)&g_player_ship) == 0) {
      (*(SHIPUNIT **)&g_player_ship) = (SHIPUNIT *)((undefined4)(gl_ship_create(0)));
    }
    crt_fread((*(SHIPUNIT **)&g_player_ship),0x1e,1,param_1);
    crt_fread(&(*(SHIPUNIT **)&g_player_ship)->field33_0x24,4,1,param_1);
    crt_fread(&(*(SHIPUNIT **)&g_player_ship)->field_0x50,4,1,param_1);
    local_34 = *(undefined4 *)&(*(SHIPUNIT **)&g_player_ship)->field_0x70;
    local_30 = *(undefined4 *)&(*(SHIPUNIT **)&g_player_ship)->field_0x8c;
    local_2c = *(undefined4 *)&(*(SHIPUNIT **)&g_player_ship)->field_0x9c;
    crt_fread(&(*(SHIPUNIT **)&g_player_ship)->field_0x58,0x68,1,param_1);
    *(undefined4 *)&(*(SHIPUNIT **)&g_player_ship)->field_0x70 = local_34;
    *(undefined4 *)&(*(SHIPUNIT **)&g_player_ship)->field_0x8c = local_30;
    *(undefined4 *)&(*(SHIPUNIT **)&g_player_ship)->field_0x9c = local_2c;
    crt_fread(&(*(SHIPUNIT **)&g_player_ship)->field_0xc0,0x38,1,param_1);
    gl_link_unit_gauges((*(SHIPUNIT **)&g_player_ship));
    for (local_20 = 0; local_20 < (int)(*(SHIPUNIT **)&g_player_ship)->field33_0x24; local_20++) {
      local_28 = (*(SHIPUNIT **)&g_player_ship)->field32_0x20 + local_20 * 0x9c;
      crt_fread(local_28 + 0x30,4,1,param_1);
      crt_fread(local_28 + 0x34,4,1,param_1);
      crt_fread(local_18,4,1,param_1);
      crt_fread(local_18,4,1,param_1);
      crt_fread(local_28 + 0x4c,4,1,param_1);
      *(undefined4 *)(local_28 + 0x48) = 0;
      *(undefined4 *)(local_28 + 0x58) = 0;
      *(undefined4 *)(local_28 + 0x5c) = 0;
      crt_fread(local_28 + 0x60,4,1,param_1);
      crt_fread(local_28 + 100,4,1,param_1);
      if (*(int *)(local_28 + 0x60) != 0) {
        *(undefined4 *)(local_28 + 0x30) = 0;
      }
      crt_fread(local_18,4,1,param_1);
      crt_fread(local_18,4,1,param_1);
      crt_fread(local_18,4,1,param_1);
      crt_fread(local_18,4,1,param_1);
      crt_fread(local_28 + 0x90,4,1,param_1);
      crt_fread(local_28 + 0x98,4,1,param_1);
      crt_fread(local_28 + 0x94,4,1,param_1);
      crt_fread(&local_1c,4,1,param_1);
      if (local_1c != -1) {
        if (*(int * )(local_28 + 0x88) != 0) {
          **(int **)(local_28 + 0x88) = local_1c;
        }
      }
      crt_fread(&local_1c,4,1,param_1);
      if (local_1c != -1) {
        if (*(int * )(local_28 + 0x88) != 0) {
          *(int *)(*(int *)(local_28 + 0x88) + 4) = local_1c;
        }
      }
      crt_fread(&local_1c,4,1,param_1);
      if (local_1c != -1) {
        if (*(int * )(local_28 + 0x8c) != 0) {
          **(int **)(local_28 + 0x8c) = local_1c;
        }
      }
      crt_fread(&local_1c,4,1,param_1);
      if (local_1c != -1) {
        if (*(int * )(local_28 + 0x8c) != 0) {
          *(int *)(*(int *)(local_28 + 0x8c) + 4) = local_1c;
        }
      }
    }
    gl_ship_unlink_gauges((*(SHIPUNIT **)&g_player_ship));
    crt_fread(&local_24,4,1,param_1);
    if (local_24 != -0x5f5f5f60) {
      mono_print("Bad file load in LoadSpaceCombat().\n");
    }
  }
  else if ((*(SHIPUNIT **)&g_player_ship) == 0) {
    (*(SHIPUNIT **)&g_player_ship) = (SHIPUNIT *)(gl_ship_create(0));
  }
  crt_fread(&local_24,4,1,param_1);
  if (local_24 != 0xb0b0b0b) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3c9);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  crt_fread(&g_weapons_armed,1,1,param_1);
  crt_fread(&g_space_saved_block,4,1,param_1);
  crt_fread(&g_shields_raised,1,1,param_1);
  crt_fread(local_14,1,1,param_1);
  crt_fread(local_14,1,1,param_1);
  crt_fread((*(int **)((undefined4 *)&g_space_env)) + 0x1d,1,1,param_1);
  crt_fread(&g_alert_level,4,1,param_1);
  fx_set_alert_level(g_alert_level);
  crt_fread(&local_24,4,1,param_1);
  if (local_24 != -0x4f4f4f50) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3dc);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  crt_fread(&local_24,4,1,param_1);
  if (local_24 != -0x7f7f7f80) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3e1);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  if ((*(char **)&g_engineering_env) != 0) {
    if (g_difficulty == 2) {
      (*(char **)&g_engineering_env)[0xac] = '\0';
    }
    else {
      (*(char **)&g_engineering_env)[0xac] = '\x01';
    }
    if (*(*(char **)&g_engineering_env) == '\0') {
      mech_autopower_button(*(undefined4 *)((*(char **)&g_engineering_env) + 200));
    }
  }
  if ((*(int **)((undefined4 *)&g_space_env)) != 0) {
    switch (g_difficulty) {
    case 0:
      *(undefined1 *)((char *)(*(int **)((undefined4 *)&g_space_env)) + 0x75) = 1;
      break;
    case 1:
      *(undefined1 *)((char *)(*(int **)((undefined4 *)&g_space_env)) + 0x75) = 0;
      break;
    case 2:
      *(undefined1 *)((char *)(*(int **)((undefined4 *)&g_space_env)) + 0x75) = 0;
      break;
    default:
      break;
    }
    if (*(*(int **)((undefined4 *)&g_space_env)) == 0) {
      mech_space_toggle_button((*(int **)((undefined4 *)&g_space_env))[0x24]);
    }
  }
  g_countdown_deadline = 0;
  return;
}

/** One of the six space-screen panels (records at g_space_env +0x18). */
struct SpacePanel {
  char *window;            /**< its window: byte +0 visible, byte +0x930 hidden */
  int unknown[3];
};

/** The part of the space environment these functions use. */
struct SpaceEnvPanels {
  char unknown0[0x18];
  SpacePanel panels[6];
};

extern SpaceEnvPanels *g_space_env;   /**< DOS 0x1896a4 */
extern char g_space_redraw;            /**< DOS 0x210e04: redraw the space screen */

/** Hide the six space-screen panels (visible byte 0, hidden byte 1) and ask for a redraw.
 *  @note DOS VA 0x826a4 [asm]. */
void space_panels_hide(void)
{
  int i;

  for (i = 0; i < 6; i++) {
    *g_space_env->panels[i].window = 0;
    g_space_env->panels[i].window[0x930] = 1;
  }
  g_space_redraw = 1;
}

/** Show the six space-screen panels again and ask for a redraw.
 *  @note DOS VA 0x826ff [asm]. */
void space_panels_show(void)
{
  int i;

  for (i = 0; i < 6; i++) {
    *g_space_env->panels[i].window = 1;
    g_space_env->panels[i].window[0x930] = 0;
  }
  g_space_redraw = 1;
}

undefined4 saveio_enterprise(undefined4 param_1,int param_2)

{
  if (param_2 != 0) {
    space_load_block(param_1);
  }
  else {
    space_save_block(param_1);
  }
  return 1;
}
