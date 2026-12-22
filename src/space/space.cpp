/** @file space.cpp */

#define NOPROTO_space_809a0
#define NOPROTO_space_tactic_when_orientation_stub
#define NOPROTO_space_80e90
#define NOPROTO_space_error_couldn_t
#define NOPROTO_space_space_structure_seems
#define NOPROTO_space_space_combat_reduced
#define NOPROTO_space_initialization_failed_program
#define NOPROTO_space_826a4
#define NOPROTO_space_826ff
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

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra DAT_001896a0 (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] Was Ghidra DAT_00167f8c (DOS 0x167f8c). */
#define g_viewscr_trigger_arg (DAT_00167f8c)

/** Flag cleared in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210d54 (DOS 0x210d54). */
#define g_flight_flag_d (DAT_00210d54)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Last difficulty value seen by space_80e90 (detects a change). [inf] Was Ghidra DAT_0016642c (DOS 0x16642c). */
#define g_last_difficulty (DAT_0016642c)

/** Space animation selector, 0 = none (passed to anim_794f3). [inf] Was Ghidra DAT_00210d60 (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Space effect mode passed to fx_7a025; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Space animation byte (passed to anim_79303, saved with the combat state). [inf] Was Ghidra DAT_00210d61 (DOS 0x210d61). */
#define g_space_anim_b (DAT_00210d61)

/** Space combat state flags (bit 0 and bit 1 tested in space_80e90). [inf] Was Ghidra DAT_00210df4 (DOS 0x210df4). */
#define g_space_flags (DAT_00210df4)

/** Target/selection id, 0xffffffff = none. [inf] Was Ghidra DAT_00166430 (DOS 0x166430). */
#define g_space_target_id (DAT_00166430)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +8. [inf] Was Ghidra DAT_00210930 (DOS 0x210930). */
#define g_space_env_b (DAT_00210930)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210e08 (DOS 0x210e08). */
#define g_space_init_flag_a (DAT_00210e08)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210d58 (DOS 0x210d58). */
#define g_space_init_flag_b (DAT_00210d58)

/** Block read/written with the save game by space_81ab1/bad_file_load (4 bytes). [inf] Was Ghidra DAT_00210e94 (DOS 0x210e94). */
#define g_space_saved_block (DAT_00210e94)

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra g_space_env_ptr (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra g_engineering_env (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra g_player_ship (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] Was Ghidra g_viewscr_trigger_arg (DOS 0x167f8c). */
#define g_viewscr_trigger_arg (DAT_00167f8c)

/** Flag cleared in flight_combined_reactor_output. [inf] Was Ghidra g_flight_flag_d (DOS 0x210d54). */
#define g_flight_flag_d (DAT_00210d54)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra g_reactor_warning_active (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Last difficulty value seen by space_80e90 (detects a change). [inf] Was Ghidra g_last_difficulty (DOS 0x16642c). */
#define g_last_difficulty (DAT_0016642c)

/** Space animation selector, 0 = none (passed to anim_794f3). [inf] Was Ghidra g_space_anim_a (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Space effect mode passed to fx_7a025; 4 = none. [inf] Was Ghidra g_space_fx_mode (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Space animation byte (passed to anim_79303, saved with the combat state). [inf] Was Ghidra g_space_anim_b (DOS 0x210d61). */
#define g_space_anim_b (DAT_00210d61)

/** Space combat state flags (bit 0 and bit 1 tested in space_80e90). [inf] Was Ghidra g_space_flags (DOS 0x210df4). */
#define g_space_flags (DAT_00210df4)

/** Target/selection id, 0xffffffff = none. [inf] Was Ghidra g_space_target_id (DOS 0x166430). */
#define g_space_target_id (DAT_00166430)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra g_space_env_a (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +8. [inf] Was Ghidra g_space_env_b (DOS 0x210930). */
#define g_space_env_b (DAT_00210930)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra g_space_env_c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Cleared during space initialisation. [inf] Was Ghidra g_space_init_flag_a (DOS 0x210e08). */
#define g_space_init_flag_a (DAT_00210e08)

/** Set to 3 during space initialisation. [inf] Was Ghidra g_space_init_mode (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Cleared during space initialisation. [inf] Was Ghidra g_space_init_flag_b (DOS 0x210d58). */
#define g_space_init_flag_b (DAT_00210d58)

/** Block read/written with the save game by space_81ab1/bad_file_load (4 bytes). [inf] Was Ghidra g_space_saved_block (DOS 0x210e94). */
#define g_space_saved_block (DAT_00210e94)
int runtime_b1123(...);

int runtime_b0dcd(...);
int runtime_b81ec(...);
int runtime_b9744(...);
int runtime_bb480(...);
int runtime_bcbdc(...);
int runtime_bccf8(...);
int runtime_bd8f0(...);
int runtime_bd8fc(...);
bool space_tactic_when_orientation_stub(void);
int space_80e90(void);
SpcEnv * space_error_couldn_t(void);
undefined1 space_space_structure_seems(void);
undefined4 space_space_combat_reduced(void);
undefined4 space_initialization_failed_program(void);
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
bool space_tactic_when_position(TacticPositionCondition *condition)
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
bool space_tactic_when_way(TacticWayCondition *condition)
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
bool space_tactic_when_orientation(TacticOrientationCondition *condition)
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
bool space_tactic_when_orientation_stub(void)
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
bool space_tactic_when_speed(TacticSpeedCondition *condition)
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
bool space_tactic_proximity(TacticProximityCondition *condition)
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
bool space_tactic_when_delta(TacticDeltaCondition *condition)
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

/** @brief (not yet identified)
 *  @note DOS VA 0x80e37, 60 bytes. */
bool space_80e37(undefined4 *param_1)

{
  uint uVar1;
  
  uVar1 = util_random_below(*param_1);
  return uVar1 == 1;
}

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra g_space_env_ptr (DOS 0x1896a4). */
#define DAT_001896a4 (*(int **)&DAT_001896a4)
int space_80e90(void)

{
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  uint local_18;
  uint local_14;
  
  local_14 = false;
  space_initialization_failed_program();
  if (g_difficulty != g_last_difficulty) {
    if (g_difficulty == 0) {
      *(undefined1 *)((char *)g_space_env_ptr + 0x75) = 1;
    }
    else if (g_difficulty < 2) {
      *(undefined1 *)((char *)g_space_env_ptr + 0x75) = 0;
    }
    else if (g_difficulty == 2) {
      *(undefined1 *)((char *)g_space_env_ptr + 0x75) = 0;
    }
    g_last_difficulty = g_difficulty;
  }
  if ((g_space_env_ptr != (int *)0x0) && (*g_space_env_ptr == 0)) {
    mech_space_toggle_button(g_space_env_ptr[0x24]);
  }
  if (((*(signed char *)((char *)g_space_env_ptr + 0x75) != (signed char)'\0') && (g_Combat_211380 != (Combat *)0x0)) && (1 < *(uint *)g_Combat_211380)) {
    for (local_18 = 1; local_18 < *(uint *)g_Combat_211380; local_18++) {
      if ((*(unsigned *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0x2b) & 8) == 0) {
        local_14 = true;
      }
    }
    if (local_14) {
      fx_7a560();
      g_space_anim_a = 0;
      anim_794a0();
      anim_79164();
      *(undefined4 *)(*(int *)(g_space_env_ptr[10] + 0xe3c) + 4) = 100;
      *(undefined4 *)(*(int *)(g_space_env_ptr[10] + 0xe90) + 4) = 100;
      if (g_space_fx_mode != 4) {
        fx_7a2cc(4);
      }
    }
  }
  camera_8f5ed();
  g_space_mode = 7;
  g_reactor_warning_active = 0;
  if (g_ai_active != 0) {
    anim_785e7();
  }
  else {
    anim_7865d();
  }
  if (1 < *(uint *)g_Combat_211380) {
    geoload_select_target(*(int *)g_Combat_211380 + -1);
  }
  scanner_932db();
  camera_8f86e();
  camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc,0);
  if ((g_space_env_ptr != (int *)0x0) && ((uint)(*g_space_env_ptr) == (uint)(0))) {
    mech_space_toggle_button(g_space_env_ptr[0x24]);
  }
  anim_794f3((uint)g_space_anim_a);
  anim_79303((uint)g_space_anim_b);
  fx_7a025(g_space_fx_mode);
  anim_select_target(*(undefined4 *)&g_Combat_211380->field_0xc);
  if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x548) != 0) {
    *(undefined4 *)&g_Combat_211380->field_0x4 =
         *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548);
  }
  spcutil_827c4();
  if (((g_space_flags & 1) != 0) && ((g_space_flags & 2) == 0)) {
    mech_engineering_reduced();
  }
  if (((g_space_flags & 2) == 0) || (g_space_mode != 9)) {
    space_space_combat_reduced();
    gl_71e95();
    g_ui_mode = g_space_mode;
  }
  return g_space_mode;
}
#undef g_space_env_ptr

SpcEnv * space_error_couldn_t(void)

{
  SpcEnv *pSVar1;
  
  pSVar1 = (SpcEnv *)(_ncalloc(0xac,"SpcEnv","..\\space\\space.cpp",0x16d));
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
  if (g_difficulty >= 1) {
    pSVar1->field_0x75 = 0;
  }
  else {
    pSVar1->field_0x75 = 1;
  }
  return pSVar1;
}

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra g_space_env_ptr (DOS 0x1896a4). */
#define DAT_001896a4 (*(int **)&DAT_001896a4)
undefined1 space_space_structure_seems(void)

{
  undefined1 local_14;
  
  if (g_space_env_ptr == 0) {
    local_14 = 0;
  }
  else {
    if ((signed char)g_space_env_ptr[0x2a] != -0x31) {
      mono_print("%s\n","Space structure seems corrupt.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x198);
      sttng_fatal_error(0,"Space structure seems corrupt.",config_error_exit_code());
    }
    if (*g_space_env_ptr == 0) {
      space_space_combat_reduced();
    }
    *(undefined1 *)(g_space_env_ptr + 0x2a) = 0;
    sprite_free(g_space_env_ptr,"..\\space\\space.cpp",0x19f);
    g_space_env_ptr = (int *)((int *)0x0);
    local_14 = 1;
  }
  return local_14;
}
#undef g_space_env_ptr

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra g_space_env_ptr (DOS 0x1896a4). */
#define DAT_001896a4 (*(int **)&DAT_001896a4)
/** @brief (inferred [inf]) contains the string "SPACE COMBAT REDUCED.\\n"
 *  @note DOS VA 0x8136a, 770 bytes. */
undefined4 space_space_combat_reduced(void)

{
  undefined4 uVar1;
  undefined1 local_38 [4];
  undefined4 local_34;
  undefined4 local_30;
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  uint local_20;
  int local_1c;
  uint local_18;
  int local_14;
  
  sprite_free(*(undefined4 *)(g_space_env_ptr[0x21] + 0x10),"..\\space\\space.cpp",0x1ae);
  dbgmenu_tools_memory_sanity_check();
  util_28294();
  units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
  audio_75693();
  if (!(g_mono_modal_flag)) {
    for (local_18 = 0; local_18 < *(uint *)g_Combat_211380; local_18++) {
      local_1c = *(int *)(&g_Combat_211380->field_0x10 + local_18 * 4);
      if ((local_1c != 0) && (((local_20 = (uint)((*(unsigned *)(local_1c + 0x28) & 0x80) != 0), local_20 != 0 || (*(int *)(local_1c + 0x24) != 0)) && (*(int *)(local_1c + 0xcc) != 0)))) {
        local_38[0] = 6;
        local_34 = *(undefined4 *)(local_1c + 0xcc);
        local_30 = 0xffffffff;
        local_2c = 0;
        local_28 = 0xffffffff;
        local_24 = 0xffffffff;
        ai_76fb9(local_38);
      }
    }
  }
  fx_7a9d3();
  while (*(int *)g_Combat_211380 != 0) {
    geoload_instance_skipped(*(undefined4 *)&g_Combat_211380->field_0x10);
  }
  fx_7ce40();
  camera_91c78();
  stars_free();
  weapons_85b0f();
  scanner_92b94();
  fx_7a497();
  if (*(int *)(g_space_env_ptr[0x29] + 0x18) != 0) {
    sound_free_sample(*(Menu **)(g_space_env_ptr[0x29] + 0x18));
  }
  if (*(int *)(g_space_env_ptr[0x29] + 0x14) != 0) {
    sound_free_sample(*(Menu **)(g_space_env_ptr[0x29] + 0x14));
  }
  if (*(int *)(g_space_env_ptr[0x29] + 0x10) != 0) {
    sound_free_sample(*(Menu **)(g_space_env_ptr[0x29] + 0x10));
  }
  if (*(int *)g_space_env_ptr[0x29] != 0) {
    sound_free_sample(*(Menu **)g_space_env_ptr[0x29]);
  }
  *(undefined4 *)(g_space_env_ptr[0x29] + 0x18) = 0;
  *(undefined4 *)(g_space_env_ptr[0x29] + 0x14) = 0;
  *(undefined4 *)(g_space_env_ptr[0x29] + 0x10) = 0;
  *(undefined4 *)g_space_env_ptr[0x29] = 0;
  *(undefined4 *)(g_space_env_ptr[0x29] + 0xc) = 0;
  dbgmenu_tools_memory_sanity_check();
  sprite_free(g_space_env_ptr[0x29],"..\\space\\space.cpp",0x206);
  for (local_18 = 0; (int)local_18 < 6; local_18++) {
    sprite_free(g_space_env_ptr[local_18 * 4 + 6],"..\\space\\space.cpp",0x20f);
  }
  spcutil_84e3d();
  geoload_update_ship_map_cells();
  geoload_956e6();
  camera_8f36d();
  runtime_bccf8();
  g_space_flags = g_space_flags & 0xf3;
  g_ai_active = 0;
  *g_space_env_ptr = 1;
  g_space_target_id = 0xffffffff;
  mono_print("SPACE COMBAT REDUCED.\n");
  return (int)(1);
}
#undef g_space_env_ptr

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra g_space_env_ptr (DOS 0x1896a4). */
#define DAT_001896a4 (*(int **)&DAT_001896a4)
undefined4 space_initialization_failed_program(void)

{
  undefined4 uVar1;
  void *pvVar3;
  
  g_flight_flag_d = 0;
  bridge_6231d(1);
  audio_75682();
  util_28274();
  if ((g_space_env_ptr == 0) || (*(signed char *)(g_space_env_ptr + 0x2a) != -0x31)) {
    mono_print("%s\n","Not a valid environment pointer!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x240);
    sttng_fatal_error(0,"Not a valid environment pointer!",config_error_exit_code());
  }
  camera_out_memory();
  if (runtime_bcbdc() != 0) {
    mono_print("%s\n","Not enough memory! Program is aborted.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x24b);
    sttng_fatal_error(0,"Not enough memory! Program is aborted.",config_error_exit_code());
  }
  help_9a6cf();
  runtime_bd8f0(0x3f0ccccd);
  spcutil_84cd6();
  if (g_space_env_ptr[3] == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Initialization failed! Program is aborted.", "..\\space\\space.cpp",600);
    runtime_bccf8();
    mono_print("%s\n","Combat initialization failed!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x25c);
    sttng_fatal_error(0,"Combat initialization failed!\n",config_error_exit_code());
  }
  spcutil_84ec5();
  stars_enough_memory_star();
  pvVar3 = _ncalloc(0x1c,"SndPtr","..\\space\\space.cpp",0x274);
  g_space_env_ptr[0x29] = (int)(pvVar3);
  if (g_space_env_ptr[0x29] == 0) {
    mono_print("%s\n","Couldn\'t create a table of sound pointers");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x277);
    sttng_fatal_error(0,"Couldn\'t create a table of sound pointers",config_error_exit_code());
  }
  *(undefined4 *)(g_space_env_ptr[0x29] + 4) = g_space_env_a;
  *(undefined4 *)(g_space_env_ptr[0x29] + 8) = g_space_env_b;
  *(undefined4 *)(g_space_env_ptr[0x29] + 0xc) = g_space_env_c;
  *(undefined4 **)g_space_env_ptr[0x29] = sound_load_sample("beep1.mac",0,0);
  *(undefined4 **)(g_space_env_ptr[0x29] + 0x10) = sound_load_sample("photonto.mac",0,0);
  *(undefined4 **)(g_space_env_ptr[0x29] + 0x14) = sound_load_sample("klingon1.mac",0,0);
  *(undefined4 **)(g_space_env_ptr[0x29] + 0x18) = sound_load_sample("computer.mac",0,0);
  g_space_flags = g_space_flags | 4;
  g_space_init_flag_a = 0;
  g_space_init_mode = 3;
  if (!spcutil_initialize_combat_panels()) {
    mono_print("%s\n","LoadScreens failed");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x28d);
    sttng_fatal_error(0,"LoadScreens failed",config_error_exit_code());
  }
  units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_dat_102ac4());
  geoload_combat_world_found();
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
  runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
  runtime_bb480(0x4000);
  runtime_bd8fc(0,0xbf800000,0x3f800000);
  weapons_torpedo_creation_failed();
  texture_894b4();
  fx_problem_creating_explosion();
  cpputils_14840(0,0,0x27f,0x1df);
  weapons_shield_gauges_update(1);
  weapons_torpedo_gauges_update(1);
  g_space_flags = g_space_flags | 4;
  *g_space_env_ptr = 0;
  help_97f53();
  uVar1 = help_9a387();
  g_space_init_flag_b = 0;
  return (int)(1);
}
#undef g_space_env_ptr

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra g_player_ship (DOS 0x1896a8). */
#define DAT_001896a8 (*(SHIPUNIT **)&DAT_001896a8)
/** @brief (not yet identified)
 *  @note DOS VA 0x81ab1, 1165 bytes. */
void space_81ab1(undefined4 param_1)

{
  int iVar1;
  int local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  local_14 = 0x8080808;
  runtime_b1123(&local_14,4,1,param_1);
  runtime_b1123(&g_ai_active,4,1,param_1);
  runtime_b1123(&g_viewscr_trigger_arg,4,1,param_1);
  if (g_player_ship != 0) {
    local_14 = 0xa0a0a0a;
    runtime_b1123(&local_14,4,1,param_1);
    runtime_b1123(g_player_ship,0x1e,1,param_1);
    runtime_b1123(&g_player_ship->field33_0x24,4,1,param_1);
    runtime_b1123(&g_player_ship->field_0x50,4,1,param_1);
    runtime_b1123(&g_player_ship->field_0x58,0x68,1,param_1);
    runtime_b1123(&g_player_ship->field_0xc0,0x38,1,param_1);
    gl_link_unit_gauges(g_player_ship);
    for (local_1c = 0; local_1c < (int)g_player_ship->field33_0x24; local_1c++) {
      iVar1 = g_player_ship->field32_0x20 + local_1c * 0x9c;
      runtime_b1123(iVar1 + 0x30,4,1,param_1);
      runtime_b1123(iVar1 + 0x34,4,1,param_1);
      runtime_b1123(iVar1 + 0x38,4,1,param_1);
      runtime_b1123(iVar1 + 0x3c,4,1,param_1);
      runtime_b1123(iVar1 + 0x4c,4,1,param_1);
      runtime_b1123(iVar1 + 0x60,4,1,param_1);
      runtime_b1123(iVar1 + 100,4,1,param_1);
      runtime_b1123(iVar1 + 0x68,4,1,param_1);
      runtime_b1123(iVar1 + 0x6c,4,1,param_1);
      runtime_b1123(iVar1 + 0x70,4,1,param_1);
      runtime_b1123(iVar1 + 0x84,4,1,param_1);
      runtime_b1123(iVar1 + 0x90,4,1,param_1);
      runtime_b1123(iVar1 + 0x98,4,1,param_1);
      runtime_b1123(iVar1 + 0x94,4,1,param_1);
      if (*(int *)(iVar1 + 0x88) != 0) {
        local_18 = **(undefined4 **)(iVar1 + 0x88);
      }
      else {
        local_18 = 0xffffffff;
      }
      runtime_b1123(&local_18,4,1,param_1);
      if (*(int *)(iVar1 + 0x88) != 0) {
        local_18 = *(undefined4 *)(*(int *)(iVar1 + 0x88) + 4);
      }
      else {
        local_18 = 0xffffffff;
      }
      runtime_b1123(&local_18,4,1,param_1);
      if (*(int *)(iVar1 + 0x8c) != 0) {
        local_18 = **(undefined4 **)(iVar1 + 0x8c);
      }
      else {
        local_18 = 0xffffffff;
      }
      runtime_b1123(&local_18,4,1,param_1);
      if (*(int *)(iVar1 + 0x8c) != 0) {
        local_18 = *(undefined4 *)(*(int *)(iVar1 + 0x8c) + 4);
      }
      else {
        local_18 = 0xffffffff;
      }
      runtime_b1123(&local_18,4,1,param_1);
    }
    gl_70430(g_player_ship);
    local_14 = 0xa0a0a0a0;
    runtime_b1123(&local_14,4,1,param_1);
  }
  local_14 = 0xb0b0b0b;
  runtime_b1123(&local_14,4,1,param_1);
  runtime_b1123(&g_space_anim_a,1,1,param_1);
  runtime_b1123(&g_space_saved_block,4,1,param_1);
  runtime_b1123(&g_space_anim_b,1,1,param_1);
  runtime_b1123(g_engineering_env + 0xac,1,1,param_1);
  runtime_b1123(g_space_env_ptr + 0x75,1,1,param_1);
  runtime_b1123(g_space_env_ptr + 0x74,1,1,param_1);
  runtime_b1123(&g_space_fx_mode,4,1,param_1);
  local_14 = 0xb0b0b0b0;
  runtime_b1123(&local_14,4,1,param_1);
  local_14 = 0x80808080;
  runtime_b1123(&local_14,4,1,param_1);
  return;
}
#undef g_player_ship

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra g_engineering_env (DOS 0x1896a0). */
#define DAT_001896a0 (*(char **)&DAT_001896a0)
/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra g_space_env_ptr (DOS 0x1896a4). */
#define DAT_001896a4 (*(int **)&DAT_001896a4)
/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra g_player_ship (DOS 0x1896a8). */
#define DAT_001896a8 (*(SHIPUNIT **)&DAT_001896a8)
void space_bad_file_load(undefined4 param_1)

{
  int local_38;
  undefined4 local_34;
  undefined4 local_30;
  undefined4 local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  undefined1 local_18 [4];
  undefined1 local_14 [4];
  
  if (g_Combat_211380 != (Combat *)0x0) {
    memset(g_Combat_211380,0,0x40);
    *(undefined4 *)&g_Combat_211380->field_0x3c = 0xffffffff;
    *(undefined4 *)&g_Combat_211380->field_0x8 = 0xffffffff;
    *(undefined4 *)&g_Combat_211380->field_0x3c = 0xffffffff;
  }
  if (g_player_ship != 0) {
    gl_70a3c(g_player_ship);
    g_player_ship = (undefined4)((SHIPUNIT *)0x0);
  }
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 != 0x8080808) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x361);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  runtime_b0dcd(&g_ai_active,4,1,param_1);
  runtime_b0dcd(&g_viewscr_trigger_arg,4,1,param_1);
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 == 0xa0a0a0a) {
    if (g_player_ship == 0) {
      g_player_ship = (SHIPUNIT *)((undefined4)(gl_could_create_global(0)));
    }
    runtime_b0dcd(g_player_ship,0x1e,1,param_1);
    runtime_b0dcd(&g_player_ship->field33_0x24,4,1,param_1);
    runtime_b0dcd(&g_player_ship->field_0x50,4,1,param_1);
    local_34 = *(undefined4 *)&g_player_ship->field_0x70;
    local_30 = *(undefined4 *)&g_player_ship->field_0x8c;
    local_2c = *(undefined4 *)&g_player_ship->field_0x9c;
    runtime_b0dcd(&g_player_ship->field_0x58,0x68,1,param_1);
    *(undefined4 *)&g_player_ship->field_0x70 = local_34;
    *(undefined4 *)&g_player_ship->field_0x8c = local_30;
    *(undefined4 *)&g_player_ship->field_0x9c = local_2c;
    runtime_b0dcd(&g_player_ship->field_0xc0,0x38,1,param_1);
    gl_link_unit_gauges(g_player_ship);
    for (local_20 = 0; local_20 < (int)g_player_ship->field33_0x24; local_20++) {
      local_28 = g_player_ship->field32_0x20 + local_20 * 0x9c;
      runtime_b0dcd(local_28 + 0x30,4,1,param_1);
      runtime_b0dcd(local_28 + 0x34,4,1,param_1);
      runtime_b0dcd(local_18,4,1,param_1);
      runtime_b0dcd(local_18,4,1,param_1);
      runtime_b0dcd(local_28 + 0x4c,4,1,param_1);
      *(undefined4 *)(local_28 + 0x48) = 0;
      *(undefined4 *)(local_28 + 0x58) = 0;
      *(undefined4 *)(local_28 + 0x5c) = 0;
      runtime_b0dcd(local_28 + 0x60,4,1,param_1);
      runtime_b0dcd(local_28 + 100,4,1,param_1);
      if (*(int *)(local_28 + 0x60) != 0) {
        *(undefined4 *)(local_28 + 0x30) = 0;
      }
      runtime_b0dcd(local_18,4,1,param_1);
      runtime_b0dcd(local_18,4,1,param_1);
      runtime_b0dcd(local_18,4,1,param_1);
      runtime_b0dcd(local_18,4,1,param_1);
      runtime_b0dcd(local_28 + 0x90,4,1,param_1);
      runtime_b0dcd(local_28 + 0x98,4,1,param_1);
      runtime_b0dcd(local_28 + 0x94,4,1,param_1);
      runtime_b0dcd(&local_1c,4,1,param_1);
      if ((local_1c != -1) && (*(int *)(local_28 + 0x88) != 0)) {
        **(int **)(local_28 + 0x88) = local_1c;
      }
      runtime_b0dcd(&local_1c,4,1,param_1);
      if ((local_1c != -1) && (*(int *)(local_28 + 0x88) != 0)) {
        *(int *)(*(int *)(local_28 + 0x88) + 4) = local_1c;
      }
      runtime_b0dcd(&local_1c,4,1,param_1);
      if ((local_1c != -1) && (*(int *)(local_28 + 0x8c) != 0)) {
        **(int **)(local_28 + 0x8c) = local_1c;
      }
      runtime_b0dcd(&local_1c,4,1,param_1);
      if ((local_1c != -1) && (*(int *)(local_28 + 0x8c) != 0)) {
        *(int *)(*(int *)(local_28 + 0x8c) + 4) = local_1c;
      }
    }
    gl_70430(g_player_ship);
    runtime_b0dcd(&local_24,4,1,param_1);
    if (local_24 != -0x5f5f5f60) {
      mono_print("Bad file load in LoadSpaceCombat().\n");
    }
  }
  else if (g_player_ship == 0) {
    g_player_ship = (SHIPUNIT *)(gl_could_create_global(0));
  }
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 != 0xb0b0b0b) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3c9);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  runtime_b0dcd(&g_space_anim_a,1,1,param_1);
  runtime_b0dcd(&g_space_saved_block,4,1,param_1);
  runtime_b0dcd(&g_space_anim_b,1,1,param_1);
  runtime_b0dcd(local_14,1,1,param_1);
  runtime_b0dcd(local_14,1,1,param_1);
  runtime_b0dcd(g_space_env_ptr + 0x1d,1,1,param_1);
  runtime_b0dcd(&g_space_fx_mode,4,1,param_1);
  fx_7a025(g_space_fx_mode);
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 != -0x4f4f4f50) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3dc);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 != -0x7f7f7f80) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3e1);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  if (g_engineering_env != 0) {
    if (g_difficulty == 2) {
      g_engineering_env[0xac] = '\0';
    }
    else {
      g_engineering_env[0xac] = '\x01';
    }
    if (*g_engineering_env == '\0') {
      mech_autopower_button(*(undefined4 *)(g_engineering_env + 200));
    }
  }
  if (g_space_env_ptr != 0) {
    if (g_difficulty == 0) {
      *(undefined1 *)((char *)g_space_env_ptr + 0x75) = 1;
    }
    else if (g_difficulty < 2) {
      *(undefined1 *)((char *)g_space_env_ptr + 0x75) = 0;
    }
    else if (g_difficulty == 2) {
      *(undefined1 *)((char *)g_space_env_ptr + 0x75) = 0;
    }
    if (*g_space_env_ptr == 0) {
      mech_space_toggle_button(g_space_env_ptr[0x24]);
    }
  }
  g_countdown_deadline = 0;
  return;
}
#undef g_engineering_env
#undef g_space_env_ptr
#undef g_player_ship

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
    space_bad_file_load(param_1);
  }
  else {
    space_81ab1(param_1);
  }
  return 1;
}
