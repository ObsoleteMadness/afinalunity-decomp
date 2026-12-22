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

/** Multiplier applied to the scaled height sample in encountr_fractal_midpoint (terrain/encounter noise). [inf] Was Ghidra DAT_002107fc (DOS 0x2107fc). */
#define g_fractal_scale_mul (*(int *)&DAT_002107fc)

/** Right shift applied to the encountr_fractal_midpoint scaled sum. [inf] Was Ghidra DAT_00210800 (DOS 0x210800). */
#define g_fractal_scale_shift (*(int *)&DAT_00210800)

/** Fixed-point (16.16) map dimension used for wrap tests in encountr_fractal_midpoint/58614. [inf] Was Ghidra DAT_00210802 (DOS 0x210802). */
#define g_fractal_map_dim (DAT_00210802)

/** Byte height map, 256 per row (same buffer as fractal.cpp g_fractal_map). [inf] Was Ghidra DAT_00210808 (DOS 0x210808). */
#define g_fractal_height_map (DAT_00210808)

/** Upper bound the computed height is clamped below. [inf] Was Ghidra DAT_0015a4c8 (DOS 0x15a4c8). */
#define g_fractal_height_limit (*(int *)&DAT_0015a4c8)

int crt_rand(...);
#include <stdlib.h>
/** Height map as bytes, 256 a row. */
#define FRACTAL_MAP (*(byte **)&g_fractal_height_map)
/** Map width (the 16-bit value in the high half of g_fractal_map_dim). */
#define FRACTAL_DIM (((short *)&g_fractal_map_dim)[1])
/** The 0x30 bytes of an AstroMapDesc, for whole copies. */
struct BodyDescriptionData { undefined4 word[12]; };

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

/** A star-map description (0x30 bytes, astromap.cpp): the name and place of a body, the payload of a route trigger. */
class AstroCourse {
public:
  /** DOS 0x5223d (astromap_desc_init) */
  AstroCourse(char *name,AstroPoint from,AstroPoint to,long unknown_a,long unknown_b,short sector,signed char kind,
              short system,short planet,signed char flag,signed char unknown_c);
  ~AstroCourse();                                     /**< DOS 0x522e0 */
  void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed(size,file,line); }
  void operator delete(void *p) { util_free(p); }
  char *name;                                         /**< +0x00 */
  char field_0x4[0x2c];
};

AstroPoint encountr_course_destination(const void *course);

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
  double maximum_x;
  double minimum_x;
  EncounterVector end;
  EncounterVector start;
  int approach_limit;
  AstroPoint destination;
  int sector_index;
  int body_index;
  int body_count;
  AstroSector *sector;
  AstroBody *body;
  int sensor_percent;

  trigger_remove_all_dynamic();
  if (course == 0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  if (warp > 900) {
    warp = 1000;
  }
  warp = warp / 100;
  warp--;
  destination = encountr_course_destination(course);
  approach_limit = 20;
  start.x = (double)origin->x;
  start.y = (double)origin->y;
  start.z = (double)origin->z;
  end.x = (double)destination.x;
  end.y = (double)destination.y;
  end.z = (double)destination.z;
  if (start.x < end.x) {
    minimum_x = start.x;
    maximum_x = end.x;
  }
  else {
    minimum_x = end.x;
    maximum_x = start.x;
  }
  sector = sectors;
  sensor_percent = damage_shield_rating(0);
  for (sector_index = 0; sector_index < 512; sector_index++) {
    int required_radius;
    int scaled_radius;
    int body_kind;
    int distance_units;
    body_count = sector->body_count;
    body = sector->bodies;
    for (body_index = 0; body_index < body_count; body_index++) {
      double distance;
      EncounterVector nearest;
      double along_route;
      EncounterVector center;
      AstroPoint position;
      position = body->pos;
      center.x = (double)position.x;
      center.y = (double)position.y;
      center.z = (double)position.z;
      distance = encountr_project_route_point(&start.x,&end.x,&center.x,&nearest.x,&along_route);
      body_kind = (unsigned char)body->type - 0x40;
      required_radius = *(int *)((char *)encounter_required_radius + body_kind * 0x14 + warp * 2 - 2) >> 16;
      scaled_radius = *(int *)((char *)body + 0x1e) >> 16;
      distance_units = (int)(distance + encounter_distance_rounding);
      scaled_radius = (scaled_radius * sensor_percent) / 100;
      if (distance_units < scaled_radius && nearest.x >= minimum_x && nearest.x <= maximum_x) {
        if (required_radius < scaled_radius && !((ushort)((*(ushort **)&g_body_visited_flags)[*(int *)((char *)body + 2) >> 16] & 1) == (ushort)1 ? 1 : 0)) {
          AstroPoint local_position = encounter_local_position;
          AstroPoint body_position = body->pos;
          Trigger *trigger;
          AstroCourse *payload;

          course = new ("..\\astro\\encountr.cpp",0xd3) AstroCourse(body->name,body_position,local_position,
              body->unknown_24,-1,(short)sector_index,*(signed char *)((char *)body + 6),(short)body_index,-1,
              ((ushort)((*(ushort **)&g_body_visited_flags)[*(int *)((char *)body + 2) >> 16] & 1) == (ushort)1 ? (signed char)1 : (signed char)0),1);
          trigger = trigger_create_dynamic(TRIGGER_PROXIMITY,strlen(body->name) + 0x31);
          payload = (AstroCourse *)((char *)trigger + 0x28);
          trigger->kind = TRIGGER_PROXIMITY;
          trigger->proximity.from = 0x5f0100;
          trigger->proximity.to = -1;
          trigger->proximity.inside = 1;
          *(unsigned char *)((char *)trigger + 0x25) = 1;
          trigger->enabled = 1;
          trigger->x = (short)body_position.x;
          trigger->proximity.y = (short)body_position.y;
          trigger->proximity.z = (short)body_position.z;
          trigger->proximity.radius = *(short *)((char *)body + 0x20);
          trigger->id = 0x60ffff;
          encountr_copy_description((undefined4 *)payload,(undefined4 *)course);
          payload->name = (char *)(payload + 1);
          strcpy(payload->name,((AstroCourse *)course)->name);
          delete (AstroCourse *)course;
        }
      }
      body++;
    }
    sector++;
  }
}

/** @brief Limits a signed step against a bound in the same direction.
 *  @note [asm] DOS VA 0x5808f, 76 bytes. */
void encountr_limit_step(int *step,int limit)
{
  if (limit == 0)
    *step = 0;
  if (limit > 0) {
    if (*step > limit)
      *step = limit;
  }
  else {
    if (*step < limit)
      *step = limit;
  }
}

/** @brief Writes a fixed signed step from the start toward the target on each axis.
 *  @note [asm] DOS VA 0x580db, 167 bytes. */
void encountr_direction_step(int *step_x,int *step_y,int *step_z,short magnitude,int start_x,int start_y,
                 int start_z,int target_x,int target_y,int target_z)
{
  short negative_step;

  negative_step = magnitude * -1;
  if (target_x == start_x)
    *step_x = 0;
  else if (target_x > start_x)
    *step_x = magnitude;
  else
    *step_x = negative_step;
  if (target_y == start_y)
    *step_y = 0;
  else if (target_y > start_y)
    *step_y = magnitude;
  else
    *step_y = negative_step;
  if (target_z == start_z)
    *step_z = 0;
  else if (target_z > start_z)
    *step_z = magnitude;
  else
    *step_z = negative_step;
}

/** @brief Computes the dot product of two three-component vectors.
 *  @note [asm] DOS VA 0x58182, 78 bytes. */
double encountr_dot_product(double *left,double *right)
{
  double sum;

  sum = left[0] * right[0] + left[1] * right[1] + left[2] * right[2];
  return sum;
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

/** @brief Sort callback: orders two encounter records by the integer at +4 (ascending).
 *  @return 1, -1 or 0.
 *  @note [asm] DOS VA 0x583dd, 81 bytes. */
int encountr_compare_distance(int *left,int *right)
{
  int left_key;
  int right_key;

  left_key = left[1];
  right_key = right[1];
  if (left_key > right_key)
    return 1;
  if (left_key < right_key)
    return -1;
  return 0;
}

/** @brief Copies a 0x30-byte body description (the class's assignment operator).
 *  @return the destination.
 *  @note [asm] DOS VA 0x5846c, 41 bytes. */
undefined4 *encountr_copy_description(undefined4 *destination,undefined4 *source)
{
  *(BodyDescriptionData *)destination = *(BodyDescriptionData *)source;
  return destination;
}

/** Returns the destination coordinates from the course description.
 *  @note DOS VA 0x58498, 44 bytes.
 */
AstroPoint encountr_course_destination(const void *course)
{
  return *(const AstroPoint *)((const char *)course + 4);
}

/** @brief Sets one height of the planet map: the mean of two corners plus noise scaled by their distance, and keeps the left and right edges equal so the map wraps.
 *  @param x,y the point to set. @param x0,y0,x1,y1 the two corners.
 *  @return the height (1 .. limit-1).
 *  @note [asm] DOS VA 0x584c4, 336 bytes. */
int encountr_fractal_midpoint(int x0,int y0,int x,int y,int x1,int y1)
{
  int height;

  height = g_fractal_scale_mul * (crt_rand() - 0x3fff);
  height *= abs(x0 - x1) + abs(y0 - y1);
  height >>= g_fractal_scale_shift;
  height += (FRACTAL_MAP[(y0 << 8) + x0] + FRACTAL_MAP[(y1 << 8) + x1] + 1) >> 1;
  if (height < 1) {
    height = 1;
  }
  if (height >= g_fractal_height_limit) {
    height = g_fractal_height_limit - 1;
  }
  if (FRACTAL_DIM - 1 == x && FRACTAL_DIM / 2 >= y) {
    height = FRACTAL_MAP[y << 8];
  }
  else if (x == 0 && FRACTAL_DIM / 2 <= y) {
    height = FRACTAL_MAP[(unsigned)(y << 8) + FRACTAL_DIM - 1];
  }
  FRACTAL_MAP[(y << 8) + x] = height;
  return height;
}

/** @brief Fills a rectangle of the planet height map by recursive midpoint displacement: the four edge midpoints, then the centre, then each quarter.
 *  @note [asm] DOS VA 0x58614, 668 bytes. */
void encountr_fractal_subdivide(int x0,int y0,int x1,int y1)
{
  int mid_x;
  int mid_y;
  int height;
  int sum;

  if (x1 - x0 < 2 && y1 - y0 < 2)
    return;
  mid_x = (x0 + x1) >> 1;
  mid_y = (y0 + y1) >> 1;
  height = FRACTAL_MAP[(y0 << 8) + mid_x];
  if (height == 0)
    height = encountr_fractal_midpoint(x0,y0,mid_x,y0,x1,y0);
  sum = height;
  height = FRACTAL_MAP[(mid_y << 8) + x1];
  if (height == 0)
    height = encountr_fractal_midpoint(x1,y0,x1,mid_y,x1,y1);
  sum += height;
  height = FRACTAL_MAP[(y1 << 8) + mid_x];
  if (height == 0)
    height = encountr_fractal_midpoint(x0,y1,mid_x,y1,x1,y1);
  sum += height;
  height = FRACTAL_MAP[(mid_y << 8) + x0];
  if (height == 0)
    height = encountr_fractal_midpoint(x0,y0,x0,mid_y,x0,y1);
  sum += height;
  if (FRACTAL_MAP[(mid_y << 8) + mid_x] == 0) {
    if (FRACTAL_DIM - 1 == mid_x && FRACTAL_DIM / 2 >= mid_y)
      FRACTAL_MAP[(mid_y << 8) + mid_x] = FRACTAL_MAP[mid_y << 8];
    else if (mid_x == 0 && FRACTAL_DIM / 2 <= mid_y)
      FRACTAL_MAP[(mid_y << 8) + mid_x] = FRACTAL_MAP[(mid_y << 8) - 1 + FRACTAL_DIM];
    else
      FRACTAL_MAP[(mid_y << 8) + mid_x] = (sum + 2) >> 2;
  }
  encountr_fractal_subdivide(x0,y0,mid_x,mid_y);
  encountr_fractal_subdivide(mid_x,y0,x1,mid_y);
  encountr_fractal_subdivide(mid_x,mid_y,x1,y1);
  encountr_fractal_subdivide(x0,mid_y,mid_x,y1);
}

/** @brief Constructor of the globe picture parameters.
 *  @note DOS VA 0x588b0, 75 bytes. */
undefined1 * encountr_globe_params_init(undefined1 *param_1)

{
  param_1[2] = 0;
  *param_1 = 1;
  param_1[1] = 1;
  *(undefined2 *)(param_1 + 4) = 0;
  *(undefined2 *)(param_1 + 6) = 0;
  *(undefined2 *)(param_1 + 8) = 0;
  return param_1;
}
