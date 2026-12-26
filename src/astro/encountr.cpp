/** @file encountr.cpp
 *  @brief Encounter geometry, setup, and height-map subdivision.
 */


#include "exit_codes.h"
#include "platform.h"
#include "map_picture.h"
#include "types.h"
#include "astro_codes.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "config.h"
#include "crt.h"
#include "damage.h"
#include "diff.h"
#include "encountr.h"
#include "sttng.h"
#include "trace.h"
#include "string_casts.h"
#include "astro.h"
#include "astro_course.h"
#include "trigger.h"
#include "globe.h"
#include "codes.h"
#include "object_codes.h"


#include <stdlib.h>
#define ENCOUNTER_BYTES (sizeof(AstroCourse) + 1)             /**< an encounter's trigger data: a course and the end of its name */
#define APPROACH_UNITS 20

/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
extern ushort *g_body_states;  /**< DOS 0x210758 */
/** Multiplier applied to the scaled height sample in encountr_fractal_midpoint (terrain/encounter noise). [inf] (DOS 0x2107fc) */
extern int g_fractal_roughness;  /**< DOS 0x2107fc */
/** Right shift applied to the encountr_fractal_midpoint scaled sum. [inf] (DOS 0x210800) */
extern int g_fractal_level;  /**< DOS 0x210800 */
/** Byte height map, 256 per row (same buffer as fractal.cpp g_fractal_map). [inf] (DOS 0x210808) */
extern unsigned char *g_fractal_map;  /**< DOS 0x210808 */
/** Upper bound the computed height is clamped below. [inf] (DOS 0x15a4c8) */
extern int g_fractal_random_range;  /**< DOS 0x15a4c8 */
/** Height map as bytes, 256 a row. */
#define FRACTAL_MAP g_fractal_map
extern short g_fractal_width;  /**< DOS 0x210804: width of the map */
/** An AstroCourse, for whole copies. */
struct AstroCourseBytes { int word[sizeof(AstroCourse) / sizeof(int)]; };


/** Floating point position used when finding a body's closest point on a route. */
struct EncounterVector {
  double x;
  double y;
  double z;
};


AstroPoint encountr_course_destination(const AstroCourse *course);

double encountr_project_route_point(double *start, double *destination, double *center,
                                    double *nearest, double *along_route);
double encountr_normalize_course(double *start, double *destination, double *direction);

#define ENCOUNTER_DISTANCE_ROUNDING 0.5
extern const short encounter_required_radius[][10]; /* DOS 0x15a43c */
extern const AstroPoint encounter_local_position;  /* DOS 0x2107f0 */

/** Replaces dynamic proximity triggers for bodies along the active warp course.
 *  @note DOS VA 0x57b80, 1295 bytes.
 */
void encountr_schedule_route_triggers(const AstroPoint *origin, AstroCourse *course, AstroSector *sectors, int warp)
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
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  }
  if (warp > WARP(9)) {
    warp = WARP(10);
  }
  warp = warp / 100;
  warp--;
  destination = encountr_course_destination(course);
  approach_limit = APPROACH_UNITS;
  start.x = origin->x;
  start.y = origin->y;
  start.z = origin->z;
  end.x = destination.x;
  end.y = destination.y;
  end.z = destination.z;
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
  for (sector_index = 0; sector_index < SECTOR_COUNT; sector_index++) {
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
      center.x = position.x;
      center.y = position.y;
      center.z = position.z;
      distance = encountr_project_route_point(&start.x,&end.x,&center.x,&nearest.x,&along_route);
      body_kind = body->kind - KIND_GROUP_BODY;
      required_radius = encounter_required_radius[body_kind][warp];
      scaled_radius = body->influence;
      distance_units = distance + ENCOUNTER_DISTANCE_ROUNDING;
      scaled_radius = (scaled_radius * sensor_percent) / 100;
      if (distance_units < scaled_radius && nearest.x >= minimum_x && nearest.x <= maximum_x) {
        if (required_radius < scaled_radius && !((ushort)(g_body_states[body->id] & BODY_KNOWN) == (ushort)BODY_KNOWN ? 1 : 0)) {
          AstroPoint local_position = encounter_local_position;
          AstroPoint body_position = body->pos;
          Trigger *trigger;
          AstroCourse *payload;

          course = new ("..\\astro\\encountr.cpp",0xd3) AstroCourse(body->name,body_position,local_position,
              body->encounter,-1,sector_index,body->kind,body_index,-1,
              (ushort)(g_body_states[body->id] & BODY_KNOWN) == (ushort)BODY_KNOWN ? (signed char)1 : (signed char)0,1);
          trigger = trigger_create_dynamic(TRIGGER_PROXIMITY,strlen(body->name) + ENCOUNTER_BYTES);
          payload = (AstroCourse *)((char *)trigger + sizeof(Trigger));
          trigger->kind = TRIGGER_PROXIMITY;
          trigger->proximity.from = OBJECT_ENTERPRISE;
          trigger->proximity.to = -1;
          trigger->proximity.inside = 1;
          *((char *)trigger + 0x25) = 1;
          trigger->enabled = 1;
          trigger->x = body_position.x;
          trigger->proximity.y = body_position.y;
          trigger->proximity.z = body_position.z;
          trigger->proximity.radius = body->influence;
          trigger->id = DYNAMIC_TRIGGER_ID;
          *payload = *course;
          payload->name = (char *)(payload + 1);
          strcpy(payload->name,course->name);
          delete course;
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
    BYTE_OF(squared_distance, 7) ^= 0x80;
  return sqrt(squared_distance);
}

#define MINIMUM_COURSE_VECTOR 1e-6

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
    BYTE_OF(squared_length, 7) ^= 0x80;
  }
  length = sqrt(squared_length);
  if (length < MINIMUM_COURSE_VECTOR) {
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

/** @brief Copies a course, its name pointer too.
 *  @note [asm] DOS VA 0x5846c, 41 bytes. */
AstroCourse &AstroCourse::operator=(const AstroCourse &source)
{
  *(AstroCourseBytes *)this = *(AstroCourseBytes *)&source;
  return *this;
}

#if defined(FIX_1995_BUGS)
extern TriggerHandlerFunction g_body_encounters[];   /**< what happens when the ship meets a body, by kind from ASTRO_KIND_ION_STORM on */

void AstroCourse::restore(char *name)
{
  this->name = name;
  if ((byte)this->kind >= ASTRO_KIND_ION_STORM && (byte)this->kind <= ASTRO_KIND_SUBSPACE_VORTEX)
    this->encounter = g_body_encounters[(byte)this->kind - ASTRO_KIND_ION_STORM];
  else
    this->encounter = 0;
}
#endif

/** Returns the destination coordinates from the course description.
 *  @note DOS VA 0x58498, 44 bytes.
 */
AstroPoint encountr_course_destination(const AstroCourse *course)
{
  return course->from;
}

/** @brief Sets one height of the planet map: the mean of two corners plus noise scaled by their distance, and keeps the left and right edges equal so the map wraps.
 *  @param x,y the point to set. @param x0,y0,x1,y1 the two corners.
 *  @return the height (1 .. limit-1).
 *  @note [asm] DOS VA 0x584c4, 336 bytes. */
int encountr_fractal_midpoint(int x0,int y0,int x,int y,int x1,int y1)
{
  int height;

  height = g_fractal_roughness * (rand() - 0x3fff);
  height *= abs(x0 - x1) + abs(y0 - y1);
  height >>= g_fractal_level;
  height += (FRACTAL_MAP[MAP_ROW(y0) + x0] + FRACTAL_MAP[MAP_ROW(y1) + x1] + 1) >> 1;
  if (height < 1) {
    height = 1;
  }
  if (height >= g_fractal_random_range) {
    height = g_fractal_random_range - 1;
  }
  if (g_fractal_width - 1 == x && g_fractal_width / 2 >= y) {
    height = FRACTAL_MAP[MAP_ROW(y)];
  }
  else if (x == 0 && g_fractal_width / 2 <= y) {
    height = FRACTAL_MAP[(unsigned)MAP_ROW(y) + g_fractal_width - 1];
  }
  FRACTAL_MAP[MAP_ROW(y) + x] = height;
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
  height = FRACTAL_MAP[MAP_ROW(y0) + mid_x];
  if (height == 0)
    height = encountr_fractal_midpoint(x0,y0,mid_x,y0,x1,y0);
  sum = height;
  height = FRACTAL_MAP[MAP_ROW(mid_y) + x1];
  if (height == 0)
    height = encountr_fractal_midpoint(x1,y0,x1,mid_y,x1,y1);
  sum += height;
  height = FRACTAL_MAP[MAP_ROW(y1) + mid_x];
  if (height == 0)
    height = encountr_fractal_midpoint(x0,y1,mid_x,y1,x1,y1);
  sum += height;
  height = FRACTAL_MAP[MAP_ROW(mid_y) + x0];
  if (height == 0)
    height = encountr_fractal_midpoint(x0,y0,x0,mid_y,x0,y1);
  sum += height;
  if (FRACTAL_MAP[MAP_ROW(mid_y) + mid_x] == 0) {
    if (g_fractal_width - 1 == mid_x && g_fractal_width / 2 >= mid_y)
      FRACTAL_MAP[MAP_ROW(mid_y) + mid_x] = FRACTAL_MAP[MAP_ROW(mid_y)];
    else if (mid_x == 0 && g_fractal_width / 2 <= mid_y)
      FRACTAL_MAP[MAP_ROW(mid_y) + mid_x] = FRACTAL_MAP[MAP_ROW(mid_y) - 1 + g_fractal_width];
    else
      FRACTAL_MAP[MAP_ROW(mid_y) + mid_x] = (sum + 2) >> 2;
  }
  encountr_fractal_subdivide(x0,y0,mid_x,mid_y);
  encountr_fractal_subdivide(mid_x,y0,x1,mid_y);
  encountr_fractal_subdivide(mid_x,mid_y,x1,y1);
  encountr_fractal_subdivide(x0,mid_y,mid_x,y1);
}

/** @brief Constructor of the globe picture parameters.
 *  @note DOS VA 0x588b0, 75 bytes. */
PlanetGlobe::PlanetGlobe()

{
  tables_built = 0;
  stale = 1;
  outdated = 1;
  kind = 0;
  system = 0;
  picture = 0;
}

/* ---- the globals that this module owns ---- */
#if !defined(FIX_1995_BUGS)
#define ENCOUNTER_KINDS 7
#else
#define ENCOUNTER_KINDS 10      /* with the Unity Device (8) and the hidden bodies (9) */
#endif
const short encounter_required_radius[ENCOUNTER_KINDS][10] = {{10, 10, 10, 10, 6, 4, 3, 2, 1}, {50, 50, 50, 20, 10, 6, 4, 3, 2, 1}, {1000, 200, 50,
    20, 10, 6, 4, 3, 2, 1}, {10, 10, 10, 10, 6, 4, 3, 2, 1}, {20, 20, 20, 20, 10, 6, 4, 3, 2, 1}, {50, 50, 50, 20, 10, 6, 4, 3, 2, 1},
    {10, 10, 10, 10, 6, 4, 3, 2, 1}
#if defined(FIX_1995_BUGS)
    /* The original reads these from what follows the table in its memory. [data] 0x15a4c8 */
    , {256, 0, 0, 16384, 15420, 18492, 15420, 14420, 24632, 13364}, {12396, 30768, 11308, 10372, -28632, 9252, 8348, -22496, 7196, 6324},
    {-15336, 5140, 4304, -9200, 3084, 2280, -3064, 1028, 1276, -1024}
#endif
    };
int g_fractal_random_range = 256;
const AstroPoint encounter_local_position = {0, 0, 0};
int g_fractal_roughness;
int g_fractal_level;
short g_fractal_width;
