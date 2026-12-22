/** @file encountr.cpp
 *  @brief Encounter geometry, setup, and height-map subdivision.
 */


#define NOPROTO_trigger_create_dynamic
#define NOPROTO_trigger_remove_all_dynamic
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "astro.h"
#include "trigger.h"

/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] Was Ghidra DAT_00210758 (DOS 0x210758). */
#define g_body_visited_flags (DAT_00210758)

/** Multiplier applied to the scaled height sample in encountr_584c4 (terrain/encounter noise). [inf] Was Ghidra DAT_002107fc (DOS 0x2107fc). */
#define g_fractal_scale_mul (DAT_002107fc)

/** Right shift applied to the encountr_584c4 scaled sum. [inf] Was Ghidra DAT_00210800 (DOS 0x210800). */
#define g_fractal_scale_shift (DAT_00210800)

/** Fixed-point (16.16) map dimension used for wrap tests in encountr_584c4/58614. [inf] Was Ghidra DAT_00210802 (DOS 0x210802). */
#define g_fractal_map_dim (DAT_00210802)

/** Byte height map, 256 per row (same buffer as fractal.cpp g_fractal_map). [inf] Was Ghidra DAT_00210808 (DOS 0x210808). */
#define g_fractal_height_map (DAT_00210808)

/** Upper bound the computed height is clamped below. [inf] Was Ghidra DAT_0015a4c8 (DOS 0x15a4c8). */
#define g_fractal_height_limit (DAT_0015a4c8)

int crt_rand(...);
int runtime_b595a(...);

int aststruc_free_buffer(...);
extern char * PTR_s_fe090098_vac_0015a438;
#ifndef HAVE_NEW_astromap_5223d_30
#define HAVE_NEW_astromap_5223d_30 1
struct NEW_astromap_5223d_30 { char pad[48]; NEW_astromap_5223d_30(...); };
#endif
#ifndef HAVE_BLK_c
#define HAVE_BLK_c 1
struct BLK_c { unsigned long d[3]; };
#endif

/** Floating point position used when finding a body's closest point on a route. */
struct EncounterVector {
  double x;
  double y;
  double z;
};

/** Coordinates, route thresholds, and trigger payload for the encounter scan. */
struct EncounterScan {
  int released;
  undefined4 *description_to_release;
  undefined4 *payload;
  Trigger *trigger;
  undefined4 *constructed;
  AstroPoint constructor_position;
  int visible;
  undefined4 *nullable;
  undefined4 *allocated;
  AstroPoint body_position;
  AstroPoint local_position;
  unsigned char visited_byte;
  unsigned char reserved_visit[3];
  int visited;
  double distance;
  double reserved_return;
  EncounterVector nearest;
  double along_route;
  EncounterVector center;
  AstroPoint position;
  int required_radius;
  int scaled_radius;
  int body_kind;
  int distance_units;
  double maximum_x;
  double minimum_x;
  EncounterVector end;
  EncounterVector start;
  int approach_limit;
  AstroPoint destination;
  AstroPoint destination_copy;
  int sector_index;
  int body_index;
  int body_count;
  AstroSector *sector;
  AstroBody *body;
  int sensor_percent;
};

AstroPoint encountr_course_destination(const void *course);
// Watcom passes the hidden structure-return pointer in ESI.
void encountr_course_endpoint(AstroPoint *destination, const void *course); /* DOS 0x58498 */
#pragma aux encountr_course_endpoint parm caller [esi] [];

double encountr_project_route_point(double *start, double *destination, double *center,
                                    double *nearest, double *along_route);
double encountr_normalize_course(double *start, double *destination, double *direction);

extern const double encounter_distance_rounding; /* DOS 0xf64a8 */
extern const short encounter_required_radius[]; /* DOS 0x15a43c */
extern const AstroPoint encounter_local_position;  /* DOS 0x2107f0 */

/** Replaces dynamic proximity triggers for bodies along the active warp course.
 *  @note DOS VA 0x57b80, 1295 bytes.
 */
void encountr_schedule_route_triggers(const AstroPoint *origin, const void *course, AstroSector *sectors, int warp)
{
  EncounterScan frame;

  trigger_remove_all_dynamic();
  if (course == 0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  if (warp > 900) {
    warp = 1000;
  }
  warp /= 100;
  warp--;

  encountr_course_endpoint(&frame.destination_copy, course);
  frame.destination = frame.destination_copy;
  frame.approach_limit = 20;
  frame.start.x = (double)origin->x;
  frame.start.y = (double)origin->y;
  frame.start.z = (double)origin->z;
  frame.end.x = (double)frame.destination.x;
  frame.end.y = (double)frame.destination.y;
  frame.end.z = (double)frame.destination.z;
  if (frame.start.x < frame.end.x) {
    frame.minimum_x = frame.start.x;
    frame.maximum_x = frame.end.x;
  }
  else {
    frame.minimum_x = frame.end.x;
    frame.maximum_x = frame.start.x;
  }
  frame.sector = sectors;
  frame.sensor_percent = damage_6f463(0);
  for (frame.sector_index = 0; frame.sector_index < 512; frame.sector_index++) {
    frame.body_count = frame.sector->body_count;
    frame.body = frame.sector->bodies;
    for (frame.body_index = 0; frame.body_index < frame.body_count; frame.body_index++) {
      frame.position = frame.body->pos;
      frame.center.x = (double)frame.position.x;
      frame.center.y = (double)frame.position.y;
      frame.center.z = (double)frame.position.z;
      frame.distance = encountr_project_route_point(&frame.start.x,&frame.end.x,&frame.center.x,&frame.nearest.x,&frame.along_route);
      frame.body_kind = (unsigned char)frame.body->type - 0x40;
      frame.required_radius = *(int *)((char *)encounter_required_radius + frame.body_kind * 0x14 + warp * 2 - 2) >> 16;
      frame.scaled_radius = *(int *)((char *)frame.body + 0x1e) >> 16;
      frame.distance_units = (int)(frame.distance + encounter_distance_rounding);
      frame.scaled_radius = (frame.scaled_radius * frame.sensor_percent) / 100;
      if (frame.distance_units < frame.scaled_radius &&
          frame.nearest.x >= frame.minimum_x && frame.nearest.x <= frame.maximum_x &&
          frame.required_radius <= frame.scaled_radius - 1) {
        if ((unsigned short)(*(unsigned short *)(((*(int *)((char *)frame.body + 2) >> 16) * 2) + g_body_visited_flags) & 1) == (unsigned short)1)
          frame.visited = 1;
        else
          frame.visited = 0;
        if (!frame.visited) {
          frame.local_position = encounter_local_position;
          frame.body_position = frame.body->pos;
          frame.allocated = (undefined4 *)util_alloc_zeroed(0x30,"..\\astro\\encountr.cpp",0xd3);
          frame.nullable = frame.allocated;
          if (frame.nullable != 0) {
            frame.visible = 1;
            if ((unsigned short)(*(unsigned short *)(((*(int *)((char *)frame.body + 2) >> 16) * 2) + g_body_visited_flags) & 1) == (unsigned short)1)
              frame.visited_byte = 1;
            else
              frame.visited_byte = 0;
            frame.constructed = astromap_5223d(frame.allocated, frame.body->name,
                  frame.body_position, frame.local_position,
                  frame.body->unknown_24,-1,(short)frame.sector_index,
                  *(int *)((char *)frame.body + 3) >> 24,(short)frame.body_index,-1,
                  *(int *)((char *)&frame.visited_byte - 3) >> 24,frame.visible);
          }
          else {
            frame.constructed = frame.nullable;
          }
          if (frame.constructed == 0) {
            ++frame.body;
            continue;
          }
          frame.trigger = trigger_create_dynamic(TRIGGER_PROXIMITY,strlen(frame.body->name) + 0x31);
          if (frame.trigger != 0) {
            frame.payload = (undefined4 *)((char *)frame.trigger + 0x28);
            frame.trigger->kind = TRIGGER_PROXIMITY;
            frame.trigger->proximity.from = 0x5f0100;
            frame.trigger->proximity.to = -1;
            frame.trigger->proximity.inside = 1;
            *(unsigned char *)((char *)frame.trigger + 0x25) = 1;
            frame.trigger->enabled = 1;
            frame.trigger->x = (short)frame.body_position.x;
            frame.trigger->proximity.y = (short)frame.body_position.y;
            frame.trigger->proximity.z = (short)frame.body_position.z;
            frame.trigger->proximity.radius = *(short *)((char *)frame.body + 0x20);
            frame.trigger->id = 0x60ffff;
            encountr_5846c(frame.payload,frame.constructed);
            *frame.payload = (undefined4)(frame.payload + 12);
            strcpy((char *)*frame.payload,*(char **)frame.constructed);
          }
          frame.description_to_release = frame.constructed;
          if (frame.description_to_release != 0) {
            frame.released = util_free(aststruc_free_buffer(frame.description_to_release,0));
          }
          else {
            frame.released = 0;
          }
        }
      }
      frame.body += 1;
    }
    frame.sector += 1;
  }
}

/** @brief Limits a signed step against a bound in the same direction.
 *  @note DOS VA 0x5808f, 76 bytes. */
void encountr_limit_step(int *step,int limit)

{
  if (limit == 0) {
    *step = 0;
  }
  if (limit <= 0) {
    if (*step < limit) {
      *step = limit;
    }
  }
  else if (limit < *step) {
    *step = limit;
  }
  return;
}

/** @brief Writes a fixed signed step from the start toward the target on each axis.
 *  @note DOS VA 0x580db, 167 bytes. */
void encountr_direction_step(int *step_x,int *step_y,int *step_z,short magnitude,int start_x,int start_y,
                 int start_z,int target_x,int target_y,int target_z)

{
  short negative_step;
  
  negative_step = -magnitude;
  if (target_x == start_x) {
    *step_x = 0;
  }
  else if (start_x < target_x) {
    *step_x = (int)magnitude;
  }
  else {
    *step_x = (int)negative_step;
  }
  if (target_y == start_y) {
    *step_y = 0;
  }
  else if (start_y < target_y) {
    *step_y = (int)magnitude;
  }
  else {
    *step_y = (int)negative_step;
  }
  if (target_z == start_z) {
    *step_z = 0;
  }
  else if (start_z < target_z) {
    *step_z = (int)magnitude;
  }
  else {
    *step_z = (int)negative_step;
  }
  return;
}

/** @brief Computes the dot product of two three-component vectors.
 *  @note DOS VA 0x58182, 78 bytes. */
double encountr_dot_product(double *left,double *right)

{
  return left[2] * right[2] + *left * *right + left[1] * right[1];
}

/** Projects a body onto the course line and returns the perpendicular distance.
 *  @note DOS VA 0x581d0, 251 bytes.
 */
double encountr_project_route_point(double *start, double *destination, double *center,
                                    double *nearest, double *along_route)
{
  double direction[3];
  double to_body[3];
  double projection;
  double squared_distance;

  encountr_normalize_course(start,destination,direction);
  encountr_subtract_vectors(center,start,to_body);
  projection = encountr_dot_product(direction,to_body);
  nearest[0] = direction[0] * projection + start[0];
  nearest[1] = direction[1] * projection + start[1];
  nearest[2] = direction[2] * projection + start[2];
  *along_route = projection;
  squared_distance = encountr_dot_product(to_body,to_body) - projection * projection;
  if (0.0 > squared_distance)
    ((unsigned char *)&squared_distance)[7] ^= 0x80;
  return sqrt(squared_distance);
}

extern const double minimum_course_vector; /* DOS 0xf64d0 */

/** Normalizes the course direction and returns its length, or zero for a short vector.
 *  @note DOS VA 0x582cb, 206 bytes.
 */
double encountr_normalize_course(double *start, double *destination, double *direction)
{
  double squared_length;
  double length;

  encountr_subtract_vectors(destination,start,direction);
  squared_length = encountr_dot_product(direction,direction);
  if (0.0 > squared_length) {
    mono_print("bad dot.\n");
    ((unsigned char *)&squared_length)[7] ^= 0x80;
  }
  length = sqrt(squared_length);
  if (length < minimum_course_vector) {
    return 0.0;
  }
  direction[0] /= length;
  direction[1] /= length;
  direction[2] /= length;
  return length;
}

/** @brief Writes the component-wise difference between two encounter vectors.
 *  @note DOS VA 0x58399, 68 bytes. */
void encountr_subtract_vectors(double *left,double *right,double *difference)

{
  *difference = *left - *right;
  difference[1] = left[1] - right[1];
  difference[2] = left[2] - right[2];
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x583dd, 81 bytes. */
undefined4 encountr_583dd(int param_1,int param_2)

{
  undefined4 uStack_1c;
  int local_18;
  int local_14;
  
  if (*(int *)(param_2 + 4) < *(int *)(param_1 + 4)) {
    uStack_1c = 1;
  }
  else if (*(int *)(param_1 + 4) < *(int *)(param_2 + 4)) {
    uStack_1c = 0xffffffff;
  }
  else {
    uStack_1c = 0;
  }
  return uStack_1c;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5846c, 41 bytes. */
undefined4 * encountr_5846c(undefined4 *param_1,undefined4 *param_2)

{
  int iVar1;
  undefined4 *puVar2;
  
  puVar2 = param_1;
  for (iVar1 = 0xc; iVar1 != 0; iVar1 = iVar1 + -1) {
    *puVar2 = *param_2;
    param_2 = param_2 + 1;
    puVar2 = puVar2 + 1;
  }
  return param_1;
}

/** Returns the destination coordinates from the course description.
 *  @note DOS VA 0x58498, 44 bytes.
 */
AstroPoint encountr_course_destination(const void *course)
{
  return *(const AstroPoint *)((const char *)course + 4);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x584c4, 336 bytes. */
uint encountr_584c4(int param_1,int param_2,int param_3,int param_4,int param_5,int param_6)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint local_14;
  
  uVar1 = crt_rand();
  iVar4 = g_fractal_scale_mul * (uVar1 - 0x3fff);
  iVar2 = runtime_b595a(param_1 - param_5);
  iVar3 = runtime_b595a(param_2 - param_6);
  local_14 = (iVar4 * (iVar3 + iVar2) >> (g_fractal_scale_shift & 0x1f)) + ((int)((uint)*(byte *)(param_6 * 0x100 + param_5 + g_fractal_height_map) + (uint)*(byte *)(g_fractal_height_map + param_1 + param_2 * 0x100) + 1) >> 1);
  if ((int)local_14 < 1) {
    local_14 = 1;
  }
  if (g_fractal_height_limit <= (int)local_14) {
    local_14 = g_fractal_height_limit - 1;
  }
  iVar2 = g_fractal_map_dim >> 0x10;
  if ((iVar2 + -1 == param_3) && (param_4 <= iVar2 - (g_fractal_map_dim >> 0x1f) >> 1)) {
    local_14 = (uint)*(byte *)(param_4 * 0x100 + g_fractal_height_map);
  }
  else if ((param_3 == 0) && (iVar2 - (g_fractal_map_dim >> 0x1f) >> 1 <= param_4)) {
    local_14 = (uint)*(byte *)(g_fractal_height_map + param_4 * 0x100 + iVar2 + -1);
  }
  *(undefined1 *)(g_fractal_height_map + param_4 * 0x100 + param_3) = (undefined1)local_14;
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x58614, 668 bytes. */
void encountr_58614(int param_1,int param_2,int param_3,int param_4)

{
  int iVar5;
  int iVar1;
  int local_20;
  int local_1c;
  uint local_18;
  uint local_14;
  
  if ((1 < param_3 - param_1) || (1 < param_4 - param_2)) {
    local_20 = param_1 + param_3 >> 1;
    local_1c = param_2 + param_4 >> 1;
    local_18 = (uint)*(byte *)(param_2 * 0x100 + local_20 + g_fractal_height_map);
    if (local_18 == 0) {
      local_18 = encountr_584c4(param_1,param_2,local_20,param_2,param_3,param_2);
    }
    local_14 = local_18;
    local_18 = (uint)*(byte *)(g_fractal_height_map + local_1c * 0x100 + param_3);
    if (local_18 == 0) {
      local_18 = encountr_584c4(param_3,param_2,param_3,local_1c,param_3,param_4);
    }
    iVar1 = local_14 + local_18;
    local_18 = (uint)*(byte *)(g_fractal_height_map + param_4 * 0x100 + local_20);
    if (local_18 == 0) {
      local_18 = encountr_584c4(param_1,param_4,local_20,param_4,param_3,param_4);
    }
    iVar1 = iVar1 + local_18;
    local_18 = (uint)*(byte *)(g_fractal_height_map + local_1c * 0x100 + param_1);
    if (local_18 == 0) {
      local_18 = encountr_584c4(param_1,param_2,param_1,local_1c,param_1,param_4);
    }
    if (*(signed char *)(g_fractal_height_map + local_20 + local_1c * 0x100) == (signed char)'\0') {
      iVar5 = g_fractal_map_dim >> 0x10;
      if ((iVar5 + -1 == local_20) && (local_1c <= iVar5 - (g_fractal_map_dim >> 0x1f) >> 1)) {
        *(undefined1 *)(local_1c * 0x100 + local_20 + g_fractal_height_map) =
             *(undefined1 *)(local_1c * 0x100 + g_fractal_height_map);
      }
      else if ((local_20 == 0) && (iVar5 - (g_fractal_map_dim >> 0x1f) >> 1 <= local_1c)) {
        *(undefined1 *)(local_1c * 0x100 + g_fractal_height_map) =
             *(undefined1 *)(local_1c * 0x100 + iVar5 + g_fractal_height_map + -1);
      }
      else {
        *(signed char *)(g_fractal_height_map + local_20 + local_1c * 0x100) = (signed char)((int)(iVar1 + local_18 + 2) >> 2);
      }
    }
    encountr_58614(param_1,param_2,local_20,local_1c);
    encountr_58614(local_20,param_2,param_3,local_1c);
    encountr_58614(local_20,local_1c,param_3,param_4);
    encountr_58614(param_1,local_1c,local_20,param_4);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x588b0, 75 bytes. */
undefined1 * encountr_588b0(undefined1 *param_1)

{
  param_1[2] = 0;
  *param_1 = 1;
  param_1[1] = 1;
  *(undefined2 *)(param_1 + 4) = 0;
  *(undefined2 *)(param_1 + 6) = 0;
  *(undefined2 *)(param_1 + 8) = 0;
  return param_1;
}
