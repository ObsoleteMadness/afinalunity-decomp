/** @file space.cpp */

#define NOPROTO_space_809a0
#define NOPROTO_space_80e90
#define NOPROTO_space_error_couldn_t
#define NOPROTO_space_space_structure_seems
#define NOPROTO_space_space_combat_reduced
#define NOPROTO_space_initialization_failed_program
#define NOPROTO_space_826a4
#define NOPROTO_space_826ff

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "math3d.h"
int runtime_b1123(...);

int runtime_b0dcd(...);
int runtime_b81ec(...);
int runtime_b9744(...);
int runtime_bb480(...);
int runtime_bcbdc(...);
int runtime_bccf8(...);
int runtime_bd8f0(...);
int runtime_bd8fc(...);
uint space_809a0(void);
int space_80e90(void);
SpcEnv * space_error_couldn_t(void);
undefined1 space_space_structure_seems(void);
undefined4 space_space_combat_reduced(void);
undefined4 space_initialization_failed_program(void);
void space_826a4(void);
void space_826ff(void);

/** Axis, subject, and comparison operands of a tactics position trigger. */
struct TacticPositionCondition {
  unsigned int axis;
  int subject;
  float coordinate;
  unsigned int relation;
};

extern int g_tactic_trace;        /**< DOS 0x210d90: print the tactics interpreter trace on the mono monitor */
extern char *g_tactic_ship;       /**< DOS 0x210d9c: the ship running the tactic (position at +0x12c) */
extern char *g_tactic_target;     /**< DOS 0x210da0: its target */

/** Relation names shown in the tactics interpreter trace. */
static const char position_relations[7][24] = {
  "*error*", ">", ">=", "=", "<", "<=", "!="
};

/** Scratch values for resolving the trigger coordinate and its ship axis. */
struct PositionTriggerFrame {
  union {
    unsigned int subject;
    unsigned int trace_relation;
  };
  const float *ship_axis;
  const float *ship_position;
  float *subject_position;
  int mirror;
  float coordinate;
};

/** Evaluate a tactics trigger against the ship coordinate on the selected axis.
 *  @note DOS VA 0x7ff9c, 772 bytes. */
unsigned char space_tactic_when_position(const TacticPositionCondition *condition)
{
  PositionTriggerFrame frame;

  frame.ship_position = 0;
  frame.subject_position = 0;
  frame.ship_axis = 0;
  frame.coordinate = 0.0f;
  frame.mirror = 0;
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> When Position\n");
    if (condition->relation < 7) {
      frame.trace_relation = condition->relation;
    }
    else {
      frame.trace_relation = 0;
    }
    mono_print("TACTIC> rel  = %s\n", position_relations[frame.trace_relation]);
    mono_print("TACTIC> type = %d\n", condition->subject);
    mono_print("TACTIC> axis = %d\n", condition->axis);
    mono_print("TACTIC> val  = %f\n", (double)condition->coordinate);
  }

  frame.ship_position = (const float *)(DAT_00210d9c + 0x12c);
  if (condition->subject < 0) {
    frame.mirror = 1;
  }
  if (condition->subject > 0) {
    frame.subject = condition->subject;
  }
  else {
    frame.subject = -(unsigned int)condition->subject;
  }
  switch (frame.subject) {
  case 0:
    frame.coordinate = condition->coordinate;
    break;
  case 25:
    frame.subject_position = (float *)(DAT_00210d9c + 0x12c);
    break;
  case 24:
  case 26:
    frame.subject_position = (float *)(DAT_00210da0 + 0x12c);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown frame.subject of position (%d)\n", condition->subject);
    break;
  }
  switch (condition->axis) {
  case 1:
    if (0.0 == frame.coordinate && frame.subject_position != 0) {
      frame.coordinate = frame.subject_position[0];
    }
    frame.ship_axis = frame.ship_position;
    break;
  case 2:
    if (0.0 == frame.coordinate && frame.subject_position != 0) {
      frame.coordinate = frame.subject_position[1];
    }
    frame.ship_axis = frame.ship_position + 1;
    break;
  case 3:
    if (0.0 == frame.coordinate && frame.subject_position != 0) {
      frame.coordinate = frame.subject_position[2];
    }
    frame.ship_axis = frame.ship_position + 2;
    break;
  }
  if (frame.ship_axis == 0) {
    return 0;
  }
  if (frame.mirror) {
    frame.coordinate = -frame.coordinate;
  }
  switch (condition->relation) {
  case 3:
    return *frame.ship_axis == frame.coordinate;
  case 1:
    return *frame.ship_axis > frame.coordinate;
  case 2:
    return *frame.ship_axis >= frame.coordinate;
  case 4:
    return *frame.ship_axis < frame.coordinate;
  case 5:
    return *frame.ship_axis <= frame.coordinate;
  case 6:
    return *frame.ship_axis != frame.coordinate;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
  }
  return 0;
}

/** Operands of a tactics waypoint trigger. */
struct TacticWayCondition {
  unsigned int axis;       /**< 1 X, 2 Y, 3 Z, 4 ANY (the least), 5 ALL (the greatest), 6 DISTANCE; an index into way_axes */
  int type;                /**< shown in the trace only */
  float value;             /**< compared with the measure */
  unsigned int relation;   /**< 1-6, an index into position_relations */
};

/** Axis names shown in the waypoint trigger trace. */
static const char way_axes[8][24] = {
  "*error*", "X", "Y", "Z", "ANY", "ALL", "DISTANCE", "DAMAGE"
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
    mono_print("TACTIC> rel  = %s\n", position_relations[condition->relation]);
    mono_print("TACTIC> type = %d\n", condition->type);
    mono_print("TACTIC> axis = %s\n", way_axes[condition->axis]);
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

/** @brief (not yet identified)
 *  @note DOS VA 0x80700, 648 bytes. */
undefined4 space_80700(undefined4 *param_1)

{
  uint extraout_var;
  uint uVar5;
  int *piVar4;
  int iVar3;
  uint uVar2;
  int iVar1;
  int local_50;
  int local_4c;
  int local_48;
  int local_44;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  uint local_2c;
  int *local_28;
  int local_24;
  int *local_20;
  int local_1c;
  int local_18;
  bool local_14;
  
  local_24 = 0;
  local_20 = (int *)0x0;
  local_28 = (int *)0x0;
  local_18 = 0;
  local_1c = 0;
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> When Orientation\n");
    mono_print("TACTIC> type = %d\n",param_1[2]);
    mono_print("TACTIC> axis = %d\n",param_1[1]);
    mono_print("TACTIC> val  = %d\n",param_1[3]);
  }
  iVar3 = DAT_00210d9c;
  piVar4 = (int *)(DAT_00210d9c + 0x150);
  iVar1 = param_1[2];
  if ((int)param_1[2] > 0) {
    local_2c = param_1[2];
  }
  else {
    local_2c = -param_1[2];
  }
  if (local_2c >= 0x18) {
    if (0x18 < local_2c) {
      if (local_2c < 0x1a) {
        local_20 = (int *)(DAT_00210d9c + 0x150);
        goto LAB_00080823;
      }
      if (local_2c != 0x1a) goto LAB_000807ef;
    }
    local_20 = (int *)(DAT_00210da0 + 0x150);
  }
  else {
    if (local_2c != 0) {
LAB_000807ef:
      mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    }
    else {
      local_18 = param_1[3];
    }
  }
LAB_00080823:
  uVar2 = param_1[1];
  if (uVar2 < 0xc) {
    if (uVar2 == 0xb) {
      if (local_18 == 0) {
        local_18 = *local_20;
      }
      local_28 = piVar4;
      goto LAB_000808a7;
    }
  }
  else {
    if (uVar2 < 0xd) {
      if (local_18 == 0) {
        local_18 = local_20[1];
      }
      local_28 = (int *)(iVar3 + 0x154);
      goto LAB_000808a7;
    }
    if (uVar2 == 0xd) {
      if (local_18 == 0) {
        local_18 = local_20[2];
      }
      local_28 = (int *)(iVar3 + 0x158);
      goto LAB_000808a7;
    }
  }
  mono_print("TACTIC> *ERROR* Unknown axis of orientation\n");
LAB_000808a7:
  if (iVar1 < 0) {
    local_18 = -local_18;
  }
  switch(*param_1) {
  case 1:
    local_14 = local_18 < *local_28;
    uVar5 = (uint)((uint)*local_28 >> 8);
    break;
  case 2:
    local_14 = local_18 <= *local_28;
    uVar5 = (uint)((uint)*local_28 >> 8);
    break;
  case 3:
    local_14 = *local_28 == local_18;
    uVar5 = (uint)((uint)*local_28 >> 8);
    break;
  case 4:
    local_14 = *local_28 < local_18;
    uVar5 = (uint)((uint)*local_28 >> 8);
    break;
  case 5:
    local_14 = *local_28 <= local_18;
    uVar5 = (uint)((uint)*local_28 >> 8);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for orientation\n");
    local_14 = false;
    uVar5 = extraout_var;
  }
  return CONCAT31(uVar5,local_14);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x809a0, 49 bytes. */
uint space_809a0(void)

{
  uint in_EAX;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> When Orientation\n");
  }
  return in_EAX & 0xffffff00;
}

/** Operands of a tactics speed trigger. */
struct TacticSpeedCondition {
  int speed;               /**< the speed compared when the subject is 0 */
  int subject;             /**< 0 the speed above, 25 the ship's speed, 24 or 26 the target's; negative negates it */
  unsigned int relation;   /**< 1-5, an index into position_relations for the trace */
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
    mono_print("TACTIC> speed %s %d\n", position_relations[condition->relation], condition->speed);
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
  unsigned int relation;   /**< 1-5, an index into position_relations for the trace */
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
    mono_print("TACTIC> relation  =  %s\n", position_relations[condition->relation]);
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

/** @brief (inferred [inf]) contains the string "TACTIC> When Delta\\n"
 *  @note DOS VA 0x80dbc, 123 bytes. */
bool space_tactic_when_delta(int *param_1)

{
  bool bVar1;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> When Delta\n");
    mono_print("TACTIC> time    = %ld\n",*param_1);
  }
  if (param_1[1] == 0) {
    param_1[1] = g_game_clock + *param_1;
  }
  bVar1 = param_1[1] <= g_game_clock;
  if (bVar1) {
    param_1[1] = 0;
  }
  return bVar1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x80e37, 60 bytes. */
bool space_80e37(undefined4 *param_1)

{
  uint uVar1;
  
  uVar1 = util_random_below(*param_1);
  return uVar1 == 1;
}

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
  if (g_difficulty != DAT_0016642c) {
    if (g_difficulty == 0) {
      *(undefined1 *)((char *)DAT_001896a4 + 0x75) = 1;
    }
    else if (g_difficulty < 2) {
      *(undefined1 *)((char *)DAT_001896a4 + 0x75) = 0;
    }
    else if (g_difficulty == 2) {
      *(undefined1 *)((char *)DAT_001896a4 + 0x75) = 0;
    }
    DAT_0016642c = g_difficulty;
  }
  if ((DAT_001896a4 != (int *)0x0) && (*DAT_001896a4 == 0)) {
    mech_6b8c6(DAT_001896a4[0x24]);
  }
  if (((*(signed char *)((char *)DAT_001896a4 + 0x75) != (signed char)'\0') && (g_Combat_211380 != (Combat *)0x0)) && (1 < *(uint *)g_Combat_211380)) {
    for (local_18 = 1; local_18 < *(uint *)g_Combat_211380; local_18++) {
      if ((*(unsigned *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0x2b) & 8) == 0) {
        local_14 = true;
      }
    }
    if (local_14) {
      fx_7a560();
      DAT_00210d60 = 0;
      anim_794a0();
      anim_79164();
      *(undefined4 *)(*(int *)(DAT_001896a4[10] + 0xe3c) + 4) = 100;
      *(undefined4 *)(*(int *)(DAT_001896a4[10] + 0xe90) + 4) = 100;
      if (DAT_00210d5c != 4) {
        fx_7a2cc(4);
      }
    }
  }
  camera_8f5ed();
  g_space_mode = 7;
  DAT_00210df8 = 0;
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
  if ((DAT_001896a4 != (int *)0x0) && ((uint)(*DAT_001896a4) == (uint)(0))) {
    mech_6b8c6(DAT_001896a4[0x24]);
  }
  anim_794f3((uint)DAT_00210d60);
  anim_79303((uint)DAT_00210d61);
  fx_7a025(DAT_00210d5c);
  anim_78440(*(undefined4 *)&g_Combat_211380->field_0xc);
  if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x548) != 0) {
    *(undefined4 *)&g_Combat_211380->field_0x4 =
         *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548);
  }
  spcutil_827c4();
  if (((DAT_00210df4 & 1) != 0) && ((DAT_00210df4 & 2) == 0)) {
    mech_engineering_reduced();
  }
  if (((DAT_00210df4 & 2) == 0) || (g_space_mode != 9)) {
    space_space_combat_reduced();
    gl_71e95();
    g_ui_mode = g_space_mode;
  }
  return g_space_mode;
}
#undef DAT_001896a4

SpcEnv * space_error_couldn_t(void)

{
  SpcEnv *pSVar1;
  
  pSVar1 = (SpcEnv *)(_ncalloc(0xac,0xfb063));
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

#define DAT_001896a4 (*(int **)&DAT_001896a4)
undefined1 space_space_structure_seems(void)

{
  undefined1 local_14;
  
  if (DAT_001896a4 == 0) {
    local_14 = 0;
  }
  else {
    if ((signed char)DAT_001896a4[0x2a] != -0x31) {
      mono_print("%s\n","Space structure seems corrupt.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x198);
      sttng_fatal_error(0,"Space structure seems corrupt.",config_error_exit_code());
    }
    if (*DAT_001896a4 == 0) {
      space_space_combat_reduced();
    }
    *(undefined1 *)(DAT_001896a4 + 0x2a) = 0;
    sprite_free(DAT_001896a4,"..\\space\\space.cpp",0x19f);
    DAT_001896a4 = (int *)((int *)0x0);
    local_14 = 1;
  }
  return local_14;
}
#undef DAT_001896a4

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
  
  sprite_free(*(undefined4 *)(DAT_001896a4[0x21] + 0x10),"..\\space\\space.cpp",0x1ae);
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
  if (*(int *)(DAT_001896a4[0x29] + 0x18) != 0) {
    sound_free_sample(*(Menu **)(DAT_001896a4[0x29] + 0x18));
  }
  if (*(int *)(DAT_001896a4[0x29] + 0x14) != 0) {
    sound_free_sample(*(Menu **)(DAT_001896a4[0x29] + 0x14));
  }
  if (*(int *)(DAT_001896a4[0x29] + 0x10) != 0) {
    sound_free_sample(*(Menu **)(DAT_001896a4[0x29] + 0x10));
  }
  if (*(int *)DAT_001896a4[0x29] != 0) {
    sound_free_sample(*(Menu **)DAT_001896a4[0x29]);
  }
  *(undefined4 *)(DAT_001896a4[0x29] + 0x18) = 0;
  *(undefined4 *)(DAT_001896a4[0x29] + 0x14) = 0;
  *(undefined4 *)(DAT_001896a4[0x29] + 0x10) = 0;
  *(undefined4 *)DAT_001896a4[0x29] = 0;
  *(undefined4 *)(DAT_001896a4[0x29] + 0xc) = 0;
  dbgmenu_tools_memory_sanity_check();
  sprite_free(DAT_001896a4[0x29],"..\\space\\space.cpp",0x206);
  for (local_18 = 0; (int)local_18 < 6; local_18++) {
    sprite_free(DAT_001896a4[local_18 * 4 + 6],"..\\space\\space.cpp",0x20f);
  }
  spcutil_84e3d();
  geoload_962ea();
  geoload_956e6();
  camera_8f36d();
  runtime_bccf8();
  DAT_00210df4 = DAT_00210df4 & 0xf3;
  g_ai_active = 0;
  *DAT_001896a4 = 1;
  DAT_00166430 = 0xffffffff;
  mono_print("SPACE COMBAT REDUCED.\n");
  return (int)(1);
}
#undef DAT_001896a4

#define DAT_001896a4 (*(int **)&DAT_001896a4)
undefined4 space_initialization_failed_program(void)

{
  undefined4 uVar1;
  void *pvVar3;
  
  DAT_00210d54 = 0;
  bridge_6231d(1);
  audio_75682();
  util_28274();
  if ((DAT_001896a4 == 0) || (*(signed char *)(DAT_001896a4 + 0x2a) != -0x31)) {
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
  if (DAT_001896a4[3] == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Initialization failed! Program is aborted.", "..\\space\\space.cpp",600);
    runtime_bccf8();
    mono_print("%s\n","Combat initialization failed!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x25c);
    sttng_fatal_error(0,"Combat initialization failed!\n",config_error_exit_code());
  }
  spcutil_84ec5();
  stars_enough_memory_star();
  pvVar3 = _ncalloc(0x1c,0xfb3d2);
  DAT_001896a4[0x29] = (int)(pvVar3);
  if (DAT_001896a4[0x29] == 0) {
    mono_print("%s\n","Couldn\'t create a table of sound pointers");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x277);
    sttng_fatal_error(0,"Couldn\'t create a table of sound pointers",config_error_exit_code());
  }
  *(undefined4 *)(DAT_001896a4[0x29] + 4) = DAT_00210924;
  *(undefined4 *)(DAT_001896a4[0x29] + 8) = DAT_00210930;
  *(undefined4 *)(DAT_001896a4[0x29] + 0xc) = DAT_0021092c;
  *(undefined4 **)DAT_001896a4[0x29] = sound_load_sample("beep1.mac",0,0);
  *(undefined4 **)(DAT_001896a4[0x29] + 0x10) = sound_load_sample("photonto.mac",0,0);
  *(undefined4 **)(DAT_001896a4[0x29] + 0x14) = sound_load_sample("klingon1.mac",0,0);
  *(undefined4 **)(DAT_001896a4[0x29] + 0x18) = sound_load_sample("computer.mac",0,0);
  DAT_00210df4 = DAT_00210df4 | 4;
  DAT_00210e08 = 0;
  DAT_00210e18 = 3;
  if (!spcutil_initialize_combat_panels()) {
    mono_print("%s\n","LoadScreens failed");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x28d);
    sttng_fatal_error(0,"LoadScreens failed",config_error_exit_code());
  }
  units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_dat_102ac4());
  geoload_combat_world_found();
  if (((DAT_00167f8c != -1) && (DAT_00167f8c != 0x50))) {
    g_ai_active = 1;
    geoload_load_combat_screen(DAT_00167f8c);
  }
  else {
    g_ai_active = 0;
    if (DAT_00167f8c != 0x50) {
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
  weapons_88919(1);
  weapons_86fac(1);
  DAT_00210df4 = DAT_00210df4 | 4;
  *DAT_001896a4 = 0;
  help_97f53();
  uVar1 = help_9a387();
  DAT_00210d58 = 0;
  return (int)(1);
}
#undef DAT_001896a4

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
  runtime_b1123(&DAT_00167f8c,4,1,param_1);
  if (DAT_001896a8 != 0) {
    local_14 = 0xa0a0a0a;
    runtime_b1123(&local_14,4,1,param_1);
    runtime_b1123(DAT_001896a8,0x1e,1,param_1);
    runtime_b1123(&DAT_001896a8->field33_0x24,4,1,param_1);
    runtime_b1123(&DAT_001896a8->field_0x50,4,1,param_1);
    runtime_b1123(&DAT_001896a8->field_0x58,0x68,1,param_1);
    runtime_b1123(&DAT_001896a8->field_0xc0,0x38,1,param_1);
    gl_70220(DAT_001896a8);
    for (local_1c = 0; local_1c < (int)DAT_001896a8->field33_0x24; local_1c++) {
      iVar1 = DAT_001896a8->field32_0x20 + local_1c * 0x9c;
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
    gl_70430(DAT_001896a8);
    local_14 = 0xa0a0a0a0;
    runtime_b1123(&local_14,4,1,param_1);
  }
  local_14 = 0xb0b0b0b;
  runtime_b1123(&local_14,4,1,param_1);
  runtime_b1123(&DAT_00210d60,1,1,param_1);
  runtime_b1123(&DAT_00210e94,4,1,param_1);
  runtime_b1123(&DAT_00210d61,1,1,param_1);
  runtime_b1123(DAT_001896a0 + 0xac,1,1,param_1);
  runtime_b1123(DAT_001896a4 + 0x75,1,1,param_1);
  runtime_b1123(DAT_001896a4 + 0x74,1,1,param_1);
  runtime_b1123(&DAT_00210d5c,4,1,param_1);
  local_14 = 0xb0b0b0b0;
  runtime_b1123(&local_14,4,1,param_1);
  local_14 = 0x80808080;
  runtime_b1123(&local_14,4,1,param_1);
  return;
}
#undef DAT_001896a8

#define DAT_001896a0 (*(char **)&DAT_001896a0)
#define DAT_001896a4 (*(int **)&DAT_001896a4)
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
  if (DAT_001896a8 != 0) {
    gl_70a3c(DAT_001896a8);
    DAT_001896a8 = (undefined4)((SHIPUNIT *)0x0);
  }
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 != 0x8080808) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x361);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  runtime_b0dcd(&g_ai_active,4,1,param_1);
  runtime_b0dcd(&DAT_00167f8c,4,1,param_1);
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 == 0xa0a0a0a) {
    if (DAT_001896a8 == 0) {
      DAT_001896a8 = (SHIPUNIT *)((undefined4)(gl_could_create_global(0)));
    }
    runtime_b0dcd(DAT_001896a8,0x1e,1,param_1);
    runtime_b0dcd(&DAT_001896a8->field33_0x24,4,1,param_1);
    runtime_b0dcd(&DAT_001896a8->field_0x50,4,1,param_1);
    local_34 = *(undefined4 *)&DAT_001896a8->field_0x70;
    local_30 = *(undefined4 *)&DAT_001896a8->field_0x8c;
    local_2c = *(undefined4 *)&DAT_001896a8->field_0x9c;
    runtime_b0dcd(&DAT_001896a8->field_0x58,0x68,1,param_1);
    *(undefined4 *)&DAT_001896a8->field_0x70 = local_34;
    *(undefined4 *)&DAT_001896a8->field_0x8c = local_30;
    *(undefined4 *)&DAT_001896a8->field_0x9c = local_2c;
    runtime_b0dcd(&DAT_001896a8->field_0xc0,0x38,1,param_1);
    gl_70220(DAT_001896a8);
    for (local_20 = 0; local_20 < (int)DAT_001896a8->field33_0x24; local_20++) {
      local_28 = DAT_001896a8->field32_0x20 + local_20 * 0x9c;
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
    gl_70430(DAT_001896a8);
    runtime_b0dcd(&local_24,4,1,param_1);
    if (local_24 != -0x5f5f5f60) {
      mono_print("Bad file load in LoadSpaceCombat().\n");
    }
  }
  else if (DAT_001896a8 == 0) {
    DAT_001896a8 = (SHIPUNIT *)(gl_could_create_global(0));
  }
  runtime_b0dcd(&local_24,4,1,param_1);
  if (local_24 != 0xb0b0b0b) {
    mono_print("%s\n","Bad file load.  Try deleting all saved games.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\space.cpp",0x3c9);
    sttng_fatal_error(0,"Bad file load.  Try deleting all saved games.\n",config_error_exit_code());
  }
  runtime_b0dcd(&DAT_00210d60,1,1,param_1);
  runtime_b0dcd(&DAT_00210e94,4,1,param_1);
  runtime_b0dcd(&DAT_00210d61,1,1,param_1);
  runtime_b0dcd(local_14,1,1,param_1);
  runtime_b0dcd(local_14,1,1,param_1);
  runtime_b0dcd(DAT_001896a4 + 0x1d,1,1,param_1);
  runtime_b0dcd(&DAT_00210d5c,4,1,param_1);
  fx_7a025(DAT_00210d5c);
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
  if (DAT_001896a0 != 0) {
    if (g_difficulty == 2) {
      DAT_001896a0[0xac] = '\0';
    }
    else {
      DAT_001896a0[0xac] = '\x01';
    }
    if (*DAT_001896a0 == '\0') {
      mech_6b93d(*(undefined4 *)(DAT_001896a0 + 200));
    }
  }
  if (DAT_001896a4 != 0) {
    if (g_difficulty == 0) {
      *(undefined1 *)((char *)DAT_001896a4 + 0x75) = 1;
    }
    else if (g_difficulty < 2) {
      *(undefined1 *)((char *)DAT_001896a4 + 0x75) = 0;
    }
    else if (g_difficulty == 2) {
      *(undefined1 *)((char *)DAT_001896a4 + 0x75) = 0;
    }
    if (*DAT_001896a4 == 0) {
      mech_6b8c6(DAT_001896a4[0x24]);
    }
  }
  g_countdown_deadline = 0;
  return;
}
#undef DAT_001896a0
#undef DAT_001896a4
#undef DAT_001896a8

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x150420.
 *  @note DOS VA 0x826a4, 91 bytes. */
void space_826a4(void)

{
  int local_14;
  
  for (local_14 = 0; local_14 < 6; local_14++) {
    **(undefined1 **)(DAT_001896a4 + local_14 * 0x10 + 0x18) = 0;
    *(undefined1 *)(*(int *)(DAT_001896a4 + local_14 * 0x10 + 0x18) + 0x930) = 1;
  }
  DAT_00210e04 = 1;
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x150488.
 *  @note DOS VA 0x826ff, 91 bytes. */
void space_826ff(void)

{
  int local_14;
  
  for (local_14 = 0; local_14 < 6; local_14++) {
    **(undefined1 **)(DAT_001896a4 + local_14 * 0x10 + 0x18) = 1;
    *(undefined1 *)(*(int *)(DAT_001896a4 + local_14 * 0x10 + 0x18) + 0x930) = 0;
  }
  DAT_00210e04 = 1;
  return;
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
