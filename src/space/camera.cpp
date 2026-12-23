/** @file camera.cpp */

#define NOPROTO_camera_free
#define NOPROTO_camera_stack_clear
#define NOPROTO_camera_reset_view
#define NOPROTO_camera_mode_all_ships
#define NOPROTO_camera_clear_scanner_ships
#define NOPROTO_camera_within_distance
#define NOPROTO_camera_create
#define NOPROTO_camera_pick_from_stack
#define NOPROTO_camera_update
#define NOPROTO_camera_auto_cycle
#define NOPROTO_camera_ship_in_range
#define NOPROTO_camera_push_out_of_ship
#define NOPROTO_camera_aim_at_target
#define NOPROTO_camera_mode_rear_chase
#define NOPROTO_camera_mode_turret
#define NOPROTO_camera_mode_front
#define NOPROTO_camera_mode_port
#define NOPROTO_camera_mode_starboard
#define NOPROTO_camera_mode_top
#define NOPROTO_camera_mode_bottom
#define NOPROTO_camera_place_vertical
#define NOPROTO_camera_place_behind_turret
#define NOPROTO_camera_mode_torpedo
#define NOPROTO_camera_mode_fly_in
#define NOPROTO_camera_mode_roll_orbit
#define NOPROTO_camera_mode_yaw_orbit
#define NOPROTO_camera_mode_user_orbit
#define NOPROTO_camera_place_horizontal
#define NOPROTO_camera_mode_hold
#define NOPROTO_camera_mode_over_shoulder
#define NOPROTO_camera_mode_static_a
#define NOPROTO_camera_mode_static_b
#define NOPROTO_camera_frame_all_ships

#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "space_env.h"
extern byte *g_camera_update_funcs;  /**< DOS 0x167e98 */
extern byte *g_camera_fly_by_func;  /**< DOS 0x167ed8 */
extern int g_camera_shots;  /**< DOS 0x211340 */

struct CameraLifetime {
  int duration;
  int reserved_04;
};
extern CameraLifetime g_camera_lifetimes[];  /**< DOS 0x167df8 */


/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Upper 128 colours of g_palette (g_palette + 0x180). [asm] (DOS 0x20f868) */
extern int g_palette_upper_half;  /**< DOS 0x20f868 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern byte g_space_flags;  /**< DOS 0x210df4 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern int g_space_init_mode;  /**< DOS 0x210e18 */

/** Non-zero while ship explosions need updating. [inf] (DOS 0x167f90) */
extern byte g_ship_explosion_active;  /**< DOS 0x167f90 */

/** Non-zero once the computer rectangle has been set. [inf] (DOS 0x210350) */
extern int g_course_pending;  /**< DOS 0x210350 */

/** Scanner ship pointer A (texture/AI info tested before drawing). [inf] (DOS 0x211378) */
extern PanelSensor *g_player_sensor_view;  /**< DOS 0x211378 */

/** Scanner ship pointer B. [inf] (DOS 0x211374) */
extern PanelSensor *g_target_sensor_view;  /**< DOS 0x211374 */

/** Default value 0x2da stored by camera_try_warp_out. [inf] (DOS 0x210354) */
extern int g_course_warp;  /**< DOS 0x210354 */

/** Per-camera-mode game-clock deadlines (dword array) before it may be chosen again. [inf] (DOS 0x2112e8) */
extern byte g_camera_cooldowns;  /**< DOS 0x2112e8 */

/** Per-camera-mode priority values (dword array) compared with the request's priority. [inf] (DOS 0x2112c8) */
extern byte g_camera_priorities;  /**< DOS 0x2112c8 */

/** Per-camera-mode parameter table (dword per mode). [inf] (DOS 0x167da4) */
extern byte g_camera_mode_params;  /**< DOS 0x167da4 */

/** Float scale applied to a ship's radius (+0x2c) for camera distance. [inf] (DOS 0x167ee4) */
extern int g_camera_zoom;  /**< DOS 0x167ee4 */

/** Game-clock deadline before the next camera cut. [inf] (DOS 0x211308) */
extern int g_camera_cut_deadline;  /**< DOS 0x211308 */

/** Counter incremented per camera update. [inf] (DOS 0x21130c) */
extern int g_camera_tour_ship;  /**< DOS 0x21130c */

/** Second counter incremented per camera update. [inf] (DOS 0x211310) */
extern int g_camera_tour_shot;  /**< DOS 0x211310 */

/** Divisor of a ship's radius (field 0x2c) when testing whether it is in range of the camera focus. [dec] (DOS 0xfc6c4) */
extern byte g_camera_radius_divisor;  /**< DOS 0xfc6c4 */

/** Game-clock deadline until which the camera keeps its current ship. [inf] (DOS 0x211318) */
extern int g_camera_hold_deadline;  /**< DOS 0x211318 */

/** Ship the camera is currently holding. [inf] (DOS 0x211314) */
extern int g_camera_held_ship;  /**< DOS 0x211314 */

/** Accumulated camera time (adds the frame time each call). [inf] (DOS 0x21133c) */
extern int g_camera_time_accum;  /**< DOS 0x21133c */

/** Double upper bound of the camera distance test in camera_aim_at_target. [inf] (DOS 0xfc6cc) */
extern byte g_camera_dist_max;  /**< DOS 0xfc6cc */

/** Double lower bound of the camera distance test. [inf] (DOS 0xfc6d4) */
extern byte g_camera_dist_min;  /**< DOS 0xfc6d4 */

/** Float scale of the radius for the camera offset in camera_mode_rear_chase. [inf] (DOS 0xfc6dc) */
extern byte g_camera_rear_chase_radii;  /**< DOS 0xfc6dc */

/** Double scale of the radius for the camera offset in camera_place_behind_turret. [inf] (DOS 0xfc6e0) */
extern byte g_camera_follow_radii;  /**< DOS 0xfc6e0 */

/** Float minimum distance in camera_mode_torpedo. [inf] (DOS 0xfc6e8) */
extern byte g_camera_min_distance;  /**< DOS 0xfc6e8 */

/** Cleared by camera_mode_fly_in before recomputing the distance. [inf] (DOS 0x211320) */
extern int g_camera_dist_valid;  /**< DOS 0x211320 */

/** Float distance from the camera to the focus ship (vec_distance = vector length). [inf] (DOS 0x21131c) */
extern int g_camera_distance;  /**< DOS 0x21131c */

/** Double lower distance bound in camera_mode_fly_in. [inf] (DOS 0xfc6ec) */
extern byte g_camera_dist_lower;  /**< DOS 0xfc6ec */

/** Float factor applied in camera_mode_fly_in. [inf] (DOS 0xfc6f4) */
extern byte g_camera_glide_rate_late;  /**< DOS 0xfc6f4 */

/** Float factor applied in camera_mode_fly_in. [inf] (DOS 0xfc6f8) */
extern byte g_camera_glide_rate_middle;  /**< DOS 0xfc6f8 */

/** Float factor applied in camera_mode_fly_in. [inf] (DOS 0xfc6fc) */
extern byte g_camera_glide_rate_early;  /**< DOS 0xfc6fc */

/** Camera state value cleared by camera_mode_roll_orbit. [inf] (DOS 0x211328) */
extern int g_camera_roll_orbit_steps;  /**< DOS 0x211328 */

/** Scaled radius of the first focus ship. [inf] (DOS 0x21132c) */
extern int g_camera_roll_orbit_radius;  /**< DOS 0x21132c */

/** Camera state value cleared by camera_mode_roll_orbit. [inf] (DOS 0x211324) */
extern int g_camera_roll_orbit_angle;  /**< DOS 0x211324 */

/** Camera state value cleared by camera_mode_yaw_orbit. [inf] (DOS 0x211338) */
extern int g_camera_yaw_orbit_steps;  /**< DOS 0x211338 */

/** Scaled radius of the second focus ship. [inf] (DOS 0x211330) */
extern int g_camera_yaw_orbit_radius;  /**< DOS 0x211330 */

/** Camera state value cleared by camera_mode_yaw_orbit. [inf] (DOS 0x211334) */
extern int g_camera_yaw_orbit_angle;  /**< DOS 0x211334 */

/** Float blend factor in camera_frame_all_ships. [inf] (DOS 0xfc700) */
extern byte g_camera_bounds_half;  /**< DOS 0xfc700 */

/** Float blend factor in camera_frame_all_ships. [inf] (DOS 0xfc704) */
extern byte g_camera_bounds_height;  /**< DOS 0xfc704 */

/** Float blend factor in camera_frame_all_ships. [inf] (DOS 0xfc708) */
extern byte g_camera_overview_height;  /**< DOS 0xfc708 */
extern "C" void matrix_to_euler(float *m, int *a, int *b, int *c);
extern "C" void matrix_from_dir_up(float *dir, float *up, float *out);
extern "C" float *camera_matrix(void);
extern "C" void camera_set_angles_only(unsigned x, unsigned y, unsigned z);
extern "C" void camera_set_position(float *p);
extern "C" void camera_set_angles(unsigned x, unsigned y, unsigned z);
extern "C" void vec_from_renderer(float *in, float *out);
void camera_free(void);
void camera_stack_clear(void);
void camera_reset_view(void);
bool camera_mode_all_ships(void);
void camera_clear_scanner_ships(void);

extern "C" void matrix_from_dir(float *dir, float *out);
void vec_from_angles(float *vec, float radius, int yaw, int pitch);
float vec_distance(float *position, float *target);
float vec_length(float *vec);
extern "C" void euler_to_matrix(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void vec_mul_matrix(float *out, float *v, float *m);
extern "C" void mat_mul(float *out, float *a, float *b);
extern "C" void camera_get_position(float *p);
bool camera_within_distance(float *pos_a, float *pos_b, float max_dist);
void camera_create(void);
void camera_pick_from_stack(void);
void camera_update(void);
void camera_auto_cycle(void);
CombatShip *camera_ship_in_range(void);
void camera_push_out_of_ship(void);
void camera_aim_at_target(void);
bool camera_mode_rear_chase(void);
bool camera_mode_turret(void);
bool camera_mode_front(void);
bool camera_mode_port(void);
bool camera_mode_starboard(void);
bool camera_mode_top(void);
bool camera_mode_bottom(void);
void camera_place_vertical(CombatShip *ship, uint angle, float dist, char flip_up);
bool camera_place_behind_turret(void);
bool camera_mode_torpedo(void);
char camera_mode_fly_in(void);
char camera_mode_roll_orbit(void);
char camera_mode_yaw_orbit(void);
bool camera_mode_user_orbit(void);
void camera_place_horizontal(CombatShip *ship, uint angle, float dist);
bool camera_mode_hold(void);
bool camera_mode_over_shoulder(void);
bool camera_mode_static_a(void);
bool camera_mode_static_b(void);
void camera_frame_all_ships(void);

/** @brief Takes the ship out of the battle at warp when engines, reactors and hull allow it; otherwise reports the failure.
 *  @note DOS VA 0x8ef28, 716 bytes. */
void camera_try_warp_out(CombatShip *ship)
{
  int percent;
  float to_second;
  SHIPUNIT *units;
  float to_first;
  void *palette;

  char failed = 0;
  units = ship->systems;
  if (g_ai_active != 0) {
    failed = 1;
  }
  if (ship->ship_class != SHIP_ENTERPRISE) {
    failed = 1;
  }
  if (ship->destroyed != 0) {
    failed = 1;
  }
  if ((ship->flags & 0x100000) ? 1 : 0) {
    failed = 1;
  }
  percent = damage_reactor_power_percent(units);
  if (percent < 75) {
    failed = 1;
  }
  percent = ship_units15_16_percent(units);
  if (percent < 50) {
    failed = 1;
  }
  if (units->units[27].power < 750 || units->units[28].power < 750) {
    failed = 1;
  }
  if (failed) {
    scanner_add_message(ship->slot,"Warp engage failed.");
    audio_cue_schedule(0x81,0x123,0);
    audio_cue_schedule(0x82,0x246,1);
  }
  else {
    to_first = sqrt((*(int *)(g_ast_stat + 0x14) - 38) * (*(int *)(g_ast_stat + 0x14) - 38) + (*(int *)(g_ast_stat + 0x18) - 63) * (*(int *)(g_ast_stat + 0x18) - 63) + (*(int *)(g_ast_stat + 0x1c) - 25) * (*(int *)(g_ast_stat + 0x1c) - 25));
    to_second = sqrt((*(int *)(g_ast_stat + 0x14) - 3) * (*(int *)(g_ast_stat + 0x14) - 3) + (*(int *)(g_ast_stat + 0x18) - 90) * (*(int *)(g_ast_stat + 0x18) - 90) + (*(int *)(g_ast_stat + 0x1c) - 110) * (*(int *)(g_ast_stat + 0x1c) - 110));
    if (to_first > to_second) {
      astro_set_ship_place(1);
    }
    else {
      astro_set_ship_place(0);
    }
    if (g_combat_state->warp_marker != 0) {
      g_vmstate->teamLead = g_combat_state->warp_marker;
    }
    cpputils_clear_screen(0);
    palette = (void *)resmgr_load((int)("STANDARD.PAL"),(SCRIPT *)(resource_size_unused()));
    memcpy(&g_palette_upper_half,palette,0x180);
    resmgr_free((Menu *)palette);
    cpputils_show_palette();
    g_course_pending = 1;
    g_course_warp = 0x2da;
    if ((bool)(g_space_flags & 4)) {
      space_panels_show();
    }
    if ((bool)(g_space_flags & 1)) {
      mech_panels_show();
    }
    g_space_mode = 0x104;
    g_reactor_warning_active = 1;
    g_ai_active = 0;
  }
}

/** @brief Returns 1 if the 3D distance between pos_a and pos_b is strictly less than max_dist.
 *  @note [asm] DOS VA 0x8f210, 62 bytes. */
bool camera_within_distance(float *pos_a, float *pos_b, float max_dist)
{
  if (vec_distance(pos_a, pos_b) < max_dist) {
    return 1;
  }
  return 0;
}

/** @brief Allocates the camera and its request stack. */
void camera_create(void)

{
  
  if (g_camera_shots != 0) {
    camera_free();
  }
  g_camera_shots = (int)(mem_alloc(0x4b0,"Cameras","..\\space\\camera.cpp",0x134));
  if (g_camera_shots == 0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\camera.cpp",0x135);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  g_camera = (Camera *)(mem_alloc(0x2c,"Camera","..\\space\\camera.cpp",0x137));
  if (g_camera == 0x0) {
    mono_print("%s\n","Out of memory");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\camera.cpp",0x138);
    sttng_fatal_error(0,"Out of memory",config_error_exit_code());
  }
  g_camera->current_shot = 0;
  memset(g_camera,0,0x2c);
  camera_stack_clear();
  return;
}

/** @brief Frees the camera and its request stack. */
void camera_free(void)

{
  if (g_camera_shots != 0) {
    mem_free((int)g_camera_shots,(int)("..\\space\\camera.cpp"),(int)0x14e);
    g_camera_shots = 0;
    if (g_camera != 0x0) {
      mem_free((int)g_camera,(int)("..\\space\\camera.cpp"),(int)0x154);
      g_camera = 0x0;
    }
  }
  return;
}

/** @brief Forces an immediate high-priority camera cut to the given ship and mode.
 *  @note [asm] DOS VA 0x8f3d6, 134 bytes. */
void camera_cut_to(CombatShip *ship, int mode)
{
  int *slot;

  if (mode > -1 && mode < 0x13) {
    if (ship != 0 && ship->destroyed == 0) {
      camera_stack_clear();
      slot = (int *)(g_camera_shots);
      slot[4] = g_game_clock + 0x16bc;
      slot[1] = (unsigned long)ship;
      slot[2] = mode;
      slot[3] = 0xffffff;
      slot[5] = 0;
      *slot = (int)((&g_camera_update_funcs)[mode]);
    }
  }
}

/** @brief Queues a timed camera shot on the camera stack if cooldown and priority allow.
 *  @note [asm] DOS VA 0x8f45c, 401 bytes. */
void camera_request(CombatShip *ship, int mode, int priority)
{
  CameraShot *candidate;
  CameraShot *free_slot;
  int idx;
  int found_idx;
  int lifetime;
  int ship_slot;

  free_slot = 0;
  if ((char)g_space_env->delegate_on == '\0') {
    return;
  }
  if (ship == 0 || ship->destroyed != 0) {
    return;
  }
  if (mode <= -1 || mode >= 19) {
    return;
  }
  ship_slot = ship->slot;
  if (((int *)&g_camera_cooldowns)[ship_slot] > (int)g_game_clock) {
    if (((int *)&g_camera_priorities)[ship_slot] < priority) {
      return;
    }
  }
  for (idx = 0; idx < 0x32; idx++) {
    candidate = (CameraShot *)(g_camera_shots + idx * 0x18);
    if (candidate->expires < (int)g_game_clock) {
      found_idx = idx;
      free_slot = candidate;
      break;
    }
  }
  if (free_slot == 0) {
    mono_print("Try increasing camera stack size.\n");
    return;
  }
  lifetime = 0x6d2;
  if (lifetime != 0) {
    free_slot->expires = g_game_clock + lifetime;
  }
  else {
    free_slot->expires = g_game_clock + g_camera_lifetimes[mode].duration;
  }
  free_slot->ship = ship;
  free_slot->mode = ((int *)&g_camera_mode_params)[mode];
  free_slot->priority = priority;
  free_slot->started = 0;
  if ((int)free_slot->mode <= -1 || (int)free_slot->mode >= 19) {
    free_slot->update = (code *)(&g_camera_update_funcs)[0];
  }
  else {
    free_slot->update = (code *)(&g_camera_update_funcs)[free_slot->mode];
  }
  ((int *)&g_camera_cooldowns)[ship_slot] = free_slot->expires;
  ((int *)&g_camera_priorities)[ship_slot] = priority;
}

/** @brief Empties the first camera request.
 *  @note DOS VA 0x8f5ed, 44 bytes. */
void camera_stack_clear(void)

{
  if (g_camera_shots != 0) {
    memset(g_camera_shots,0,4);
  }
  return;
}

/** @brief Removes a ship's camera requests and picks a new view.
 *  @note DOS VA 0x8f619, 121 bytes. */
void camera_remove_ship(CombatShip *ship)

{
  int *shot;
  int i;
  
  if (g_camera_shots != 0) {
    for (i = 0; i < 0x32; i++) {
      shot = (int *)(g_camera_shots + i * 0x18);
      if (shot[1] == (int)ship) {
        shot[4] = 0;
        shot[1] = 0;
        *shot = 0;
        shot[3] = 0;
      }
    }
    camera_pick_from_stack();
  }
  return;
}

/** @brief Picks the highest-priority unexpired camera stack slot, or falls back to the default rear view.
 *  @note [asm] DOS VA 0x8f692, 314 bytes. */
void camera_pick_from_stack(void)
{
  CameraShot *slot;
  CameraShot *best_slot;
  int best_prio;
  int idx;

  best_slot = 0;
  best_prio = -1;
  for (idx = 0; idx < 0x32; idx++) {
    slot = (CameraShot *)((*(int **)&g_camera_shots) + idx * 6);
    if ((((int)(slot->expires - g_game_clock) > 0) ? (int)(slot->expires - g_game_clock) : -(int)(slot->expires - g_game_clock)) > 0x4434) {
      slot->expires = g_game_clock;
    }
    if (slot->expires > (int)g_game_clock && best_prio < slot->priority) {
      best_prio = slot->priority;
      best_slot = slot;
    }
  }
  if (best_slot == (CameraShot *)(int *)0 || best_prio == -1) {
    best_slot = (CameraShot *)(g_camera_shots);
    best_slot->expires = g_game_clock + 0x369;
    best_slot->ship = g_combat_state->player;
    best_slot->mode = 0;
    best_slot->priority = 1;
    best_slot->started = 0;
    best_slot->update = (code *)(g_camera_update_funcs);
  }
  g_camera->current_shot = best_slot;
  if (best_slot != (CameraShot *)(int *)0) {
    *(int *)g_camera = best_slot->mode;
  }
}

/** @brief Runs the active camera mode callback and re-evaluates the camera stack.
 *  @note [asm] DOS VA 0x8f7cc, 162 bytes. */
void camera_update(void)
{
  CameraShot *active;

  active = g_camera->current_shot;
  if (active != (CameraShot *)(int *)0) {
    if (active->update != 0) {
      (*active->update)();
      if (g_space_env->delegate_on != (signed char)'\0') {
        if (camera_ship_in_range() != 0) {
          active->expires = 0;
          active->priority = 0;
          camera_cut_to(g_combat_state->player, 0);
        }
        camera_pick_from_stack();
      }
    } else {
      camera_pick_from_stack();
    }
  } else {
    if (g_space_env->delegate_on != (signed char)'\0') {
      camera_cut_to(g_combat_state->player, 0);
    } else {
      camera_aim_at_target();
    }
    camera_pick_from_stack();
  }
}

/** @brief Puts the camera behind the target, or behind the player when there is none. */
void camera_reset_view(void)

{
  int position_x;
  float position_y;
  int position_z;
  float distance;
  CombatShip *ship;
  
  if (g_combat_state->target != 0) {
    ship = g_combat_state->target;
  }
  else {
    ship = g_combat_state->player;
  }
  vec_from_renderer((float *)ship->model,(float *)&position_x);
  distance = (*(float *)&g_camera_zoom) * ship->radius;
  *(unsigned long *)&g_camera->position_x = position_x;
  g_camera->position_y = position_y - distance;
  *(unsigned long *)&g_camera->position_z = position_z;
  camera_push_out_of_ship();
  camera_set_position(&g_camera->position_x);
  camera_set_angles(g_camera->angle_x,g_camera->angle_y ,g_camera->angle_z);
  return;
}

/** @brief Periodically cycles the demo/auto camera through active combat ships and camera modes.
 *  @note [asm] DOS VA 0x8f924, 288 bytes. */
void camera_auto_cycle(void)
{
  CombatShip *ship;
  uint attempts;

  ship = 0;
  attempts = 0;
  if ((int)g_camera_cut_deadline > (int)g_game_clock) {
    if ((((int)(g_camera_cut_deadline - g_game_clock) > 0) ? (int)(g_camera_cut_deadline - g_game_clock) : -(int)(g_camera_cut_deadline - g_game_clock)) > 0x110d) {
      g_camera_cut_deadline = g_game_clock;
    }
  } else {
    g_camera_cut_deadline = g_game_clock + 0x48;
    do {
      g_camera_tour_ship++;
      if (g_camera_tour_ship >= g_combat_state->ship_count) {
        g_camera_tour_shot++;
        if ((int)g_camera_tour_shot > 0x13) {
          g_camera_tour_shot = 0;
        }
        g_camera_tour_ship = 0;
      }
      ship = g_combat_state->ships[(*(int *)&g_camera_tour_ship)];
      if (ship != 0 && ship->destroyed != 0) {
        ship = 0;
      }
      attempts++;
    } while (ship == 0 && attempts <= g_combat_state->ship_count);
    if (ship != 0) {
      camera_cut_to(ship, g_camera_tour_shot);
    }
  }
}

/** @brief Return the first combat ship whose position lies within its own range
 *  (radius = field 0x2c / g_camera_radius_divisor) of the camera focus, or 0 when none is.
 *  @note DOS VA 0x8fa44 [asm]. */
CombatShip *camera_ship_in_range(void)
{
  uint i;
  uint count;
  int ship_pos;
  float *focus;
  float radius;

  focus = &g_camera->position_x;
  count = g_combat_state->ship_count;
  for (i = 0; i < count; i++) {
    ship_pos = (int)g_combat_state->ships[i]->position;
    radius = g_combat_state->ships[i]->radius / *(double *)&g_camera_radius_divisor;
    if (vec_distance((float *)ship_pos, focus) < radius)
      return g_combat_state->ships[i];
  }
  return 0;
}

/** @brief Moves the camera out of a ship that it is inside of.
 *  @note DOS VA 0x8faf8, 154 bytes. */
void camera_push_out_of_ship(void)

{
  float offset_x;
  float offset_y;
  float offset_z;
  CombatShip *ship;
  
  ship = camera_ship_in_range();
  if (ship != 0) {
    offset_x = g_camera->position_x;
    offset_y = g_camera->position_y;
    offset_z = g_camera->position_z;
    vec_from_angles(&offset_x,ship->radius,g_camera->angle_x, g_camera->angle_y);
    g_camera->position_x += offset_x;
    g_camera->position_y += offset_y;
    g_camera->position_z += offset_z;
    camera_set_position(&offset_x);
  }
  return;
}

/** @brief Steps the user camera orbit angle by delta_angle with hold-time throttling.
 *  @note [asm] DOS VA 0x8fb92, 152 bytes. */
void camera_step_orbit(int delta_angle)
{
  if ((((int)(g_camera_hold_deadline - g_game_clock) > 0) ? (int)(g_camera_hold_deadline - g_game_clock) : -(int)(g_camera_hold_deadline - g_game_clock)) > 0x110d) {
    g_camera_hold_deadline = g_game_clock;
  }
  if (g_camera_held_ship == delta_angle && (int)g_camera_hold_deadline > (int)g_game_clock) {
    return;
  }
  g_camera_time_accum += delta_angle;
  g_camera_time_accum &= 0x3fff;
  g_camera_hold_deadline = g_game_clock + 0x12;
  g_camera_held_ship = delta_angle;
}

/** @brief Sets the camera orbit angle masked to 14 bits (0..0x3fff).
 *  @note [asm] DOS VA 0x8fc2a, 35 bytes. */
void camera_set_orbit(uint angle)
{
  g_camera_time_accum = angle;
  g_camera_time_accum &= 0x3fff;
}

/** @brief Aims the 3D space camera at its current target ship (or origin) and commits transform.
 *  @note [asm] DOS VA 0x8fc4d, 439 bytes. */
void camera_aim_at_target(void)
{
  float dx;
  float dz;
  float dy;
  byte *mat;
  CombatShip *ship;

  camera_set_position(&g_camera->position_x);
  if (g_camera->current_shot != 0) {
    ship = g_camera->current_shot->ship;
    dx = ship->position[0] - g_camera->position_x;
    dz = g_camera->position_z - ship->position[2];
    dy = ship->position[1] - g_camera->position_y;
  } else {
    dx = -g_camera->position_x;
    dz = g_camera->position_z;
    dy = -g_camera->position_y;
  }
  if ((dx < *(double *)&g_camera_dist_max && dx > *(double *)&g_camera_dist_min) && (dz < *(double *)&g_camera_dist_max && dz > *(double *)&g_camera_dist_min) && (dy < *(double *)&g_camera_dist_max && dy > *(double *)&g_camera_dist_min)) {
    {
      {
        dz = 1.0f;
      }
    }
  }
  mat = (byte *)(camera_matrix());
  matrix_from_dir((float *)&dx, (float *)mat);
  matrix_to_euler((float *)mat, (int *)(&g_camera->angle_x), (int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  camera_set_angles_only(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  camera_set_position(&g_camera->position_x);
  camera_set_angles(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
}

/** @brief Camera mode 0: rear chase camera behind the active ship.
 *  @note [asm] DOS VA 0x8fe04, 113 bytes. */
bool camera_mode_rear_chase(void)
{
  CombatShip *ship;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  camera_place_horizontal(ship, 0, -(ship->radius * (*(float *)&g_camera_rear_chase_radii)));
  return 0;
}

/** @brief Camera mode: locks onto a ship's alternate turret/sub-object view and arms mode 0x10.
 *  @note [asm] DOS VA 0x8fe75, 124 bytes. */
bool camera_mode_turret(void)
{
  int *slot;
  CombatShip *ship;

  ship = g_camera->current_shot->ship;
  camera_place_behind_turret();
  camera_stack_clear();
  slot = (int *)(g_camera_shots);
  slot[4] = g_game_clock + 0x16bc;
  slot[1] = (unsigned long)ship;
  slot[2] = 0x10;
  slot[3] = 0xffffff;
  slot[5] = 0;
  *slot = (int)(g_camera_fly_by_func);
  return 0;
}

/** @brief Camera mode: forward-facing chase view ahead of the active ship.
 *  @note [asm] DOS VA 0x8fef1, 111 bytes. */
bool camera_mode_front(void)
{
  CombatShip *ship;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  camera_place_horizontal(ship, 0, (*(float *)&g_camera_zoom) * ship->radius);
  return 0;
}

/** @brief Camera mode: port-side orthogonal view of the active ship.
 *  @note [asm] DOS VA 0x8ff60, 123 bytes. */
bool camera_mode_port(void)
{
  CombatShip *ship;
  float dist;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  dist = (*(float *)&g_camera_zoom) * ship->radius;
  camera_place_vertical(ship, 0x1000, dist, '\0');
  return 0;
}

/** @brief Camera mode: starboard-side orthogonal view of the active ship.
 *  @note [asm] DOS VA 0x8ffdb, 126 bytes. */
bool camera_mode_starboard(void)
{
  CombatShip *ship;
  float dist;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  dist = (*(float *)&g_camera_zoom) * ship->radius;
  camera_place_vertical(ship, 0x3000, dist, '\x01');
  return 0;
}

/** @brief Camera mode: dorsal top-down view of the active ship.
 *  @note [asm] DOS VA 0x90059, 120 bytes. */
bool camera_mode_top(void)
{
  CombatShip *ship;
  float dist;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  dist = (*(float *)&g_camera_zoom) * ship->radius;
  camera_place_vertical(ship, 0, dist, '\0');
  return 0;
}

/** @brief Camera mode: ventral bottom-up view of the active ship.
 *  @note [asm] DOS VA 0x900d1, 123 bytes. */
bool camera_mode_bottom(void)
{
  CombatShip *ship;
  float dist;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  dist = (*(float *)&g_camera_zoom) * ship->radius;
  camera_place_vertical(ship, 0x2000, dist, '\0');
  return 0;
}

/** @brief Positions the camera along a ship's roll-rotated vertical plane at the given distance.
 *  @note [asm] DOS VA 0x9014c, 466 bytes. */
void camera_place_vertical(CombatShip *ship, uint angle, float dist, char flip_up)
{
  byte *mat;
  byte roll_mat[48];
  byte ship_mat[48];
  float in_vec[3];
  float offset[3];
  byte fwd_vec[12];
  byte up_vec[12];

  angle &= 0x3fff;
  mat = (byte *)(camera_matrix());
  euler_to_matrix(0, 0, angle, (float *)roll_mat);
  euler_to_matrix(ship->angles[0], ship->angles[1], ship->angles[2], (float *)ship_mat);
  mat_mul((float *)mat, (float *)roll_mat, (float *)ship_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = -dist;
  in_vec[2] = 0.0f;
  vec_mul_matrix((float *)offset, (float *)in_vec, (float *)mat);
  g_camera->position_x = ship->position[0] + offset[0];
  g_camera->position_y = ship->position[1] + offset[2];
  g_camera->position_z = ship->position[2] - offset[1];
  camera_set_position(&g_camera->position_x);
  in_vec[0] = 0.0f;
  in_vec[1] = 1.0f;
  in_vec[2] = 0.0f;
  vec_mul_matrix((float *)fwd_vec, (float *)in_vec, (float *)mat);
  in_vec[0] = 1.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = 0.0f;
  if (flip_up) {
    in_vec[0] = -1.0f;
  }
  vec_mul_matrix((float *)up_vec, (float *)in_vec, (float *)mat);
  matrix_from_dir_up((float *)fwd_vec, (float *)up_vec, (float *)mat);
  matrix_to_euler((float *)mat, (int *)(&g_camera->angle_x), (int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  camera_set_angles_only(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
}

/** @brief Positions the camera behind a ship's secondary sub-object/turret transform.
 *  @note [asm] DOS VA 0x9031e, 537 bytes. */
bool camera_place_behind_turret(void)
{
  byte pitch_mat[48];
  byte ship_mat[48];
  byte fwd_vec[12];
  byte up_vec[12];
  float offset[3];
  float in_vec[3];
  uint ang_x;
  CombatShip *ship;
  uint ang_y;
  float pos_x;
  float pos_y;
  byte *mat;
  uint ang_z;
  float pos_z;

  ship = g_camera->current_shot->ship;
  pos_x = ship->trail[30].position[0];
  pos_y = ship->trail[30].position[1];
  pos_z = ship->trail[30].position[2];
  ang_x = ship->trail[30].angles[0];
  ang_y = ship->trail[30].angles[1];
  ang_z = ship->trail[30].angles[2];
  ang_x &= 0x3fff;
  ang_y &= 0x3fff;
  ang_z &= 0x3fff;
  euler_to_matrix(0, 0xfffffe90, 0, (float *)pitch_mat);
  euler_to_matrix(ang_x, ang_y, ang_z, (float *)ship_mat);
  mat = (byte *)(camera_matrix());
  mat_mul((float *)mat, (float *)pitch_mat, (float *)ship_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = -(ship->radius * *(double *)&g_camera_follow_radii);
  vec_mul_matrix((float *)offset, (float *)in_vec, (float *)mat);
  g_camera->position_x = pos_x + offset[0];
  g_camera->position_y = pos_y + offset[2];
  g_camera->position_z = pos_z - offset[1];
  camera_set_position(&g_camera->position_x);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = 1.0f;
  vec_mul_matrix((float *)fwd_vec, (float *)in_vec, (float *)mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 1.0f;
  in_vec[2] = 0.0f;
  vec_mul_matrix((float *)up_vec, (float *)in_vec, (float *)mat);
  matrix_from_dir_up((float *)fwd_vec, (float *)up_vec, (float *)mat);
  matrix_to_euler((float *)mat, (int *)(&g_camera->angle_x), (int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  camera_set_angles_only(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
  return 0;
}

/** @brief Camera mode: torpedo/projectile tracking camera following an active ship's fired shot.
 *  @note [asm] DOS VA 0x90537, 363 bytes. */
bool camera_mode_torpedo(void)
{
  float cam_pos[3];
  float ship_pos[3];
  float diff[3];
  byte *mat;
  float dist;
  CombatShip *ship;

  ship = g_camera->current_shot->ship;
  if (!ship->has_waypoint) {
    return 1;
  }
  camera_set_position(ship->waypoint);
  camera_get_position(cam_pos);
  vec_from_renderer((float *)ship->model, (float *)ship_pos);
  diff[0] = ship_pos[0] - cam_pos[0];
  diff[1] = cam_pos[2] - ship_pos[2];
  diff[2] = ship_pos[1] - cam_pos[1];
  if (diff[0] == 0.0 && diff[1] == 0.0 && diff[2] == 0.0) {
    diff[1] = 1.0f;
  }
  mat = (byte *)(camera_matrix());
  matrix_from_dir((float *)diff, (float *)mat);
  matrix_to_euler((float *)mat, (int *)(&g_camera->angle_x), (int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  camera_set_angles_only(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  dist = vec_length(diff);
  if (dist < (*(float *)&g_camera_min_distance)) {
    camera_set_position(ship_pos);
  }
  return 0;
}

/** @brief Camera mode: a view of all ships at once.
 *  @note DOS VA 0x906a2, 268 bytes. */
bool camera_mode_all_ships(void)

{
  int up_x;
  int up_y;
  int up_z;
  int direction_x;
  int direction_y;
  int direction_z;
  byte *matrix;
  int *active;
  
  active = &g_camera->current_shot->started;
  camera_frame_all_ships();
  camera_set_position(&g_camera->position_x);
  *active = 1;
  direction_x = 0;
  direction_y = 0x3f800000;
  direction_z = 0;
  up_x = 0;
  up_y = 0;
  up_z = 0xbf800000;
  matrix = (byte *)(camera_matrix());
  matrix_from_dir_up((float *)&direction_x,(float *)&up_x,(float *)matrix);
  matrix_to_euler((float *)matrix,(int *)(&g_camera->angle_x),(int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  camera_set_angles_only(g_camera->angle_x,g_camera->angle_y ,g_camera->angle_z);
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  return *active == 0;
}

/** @brief Camera mode: fly-in approach camera that zooms toward the active ship over 300 frames.
 *  @note [asm] DOS VA 0x907ae, 722 bytes. */
char camera_mode_fly_in(void)
{
  CombatShip *ship;
  byte *mat;
  float dist;
  int *state;
  float diff[3];
  float step_len;

  ship = g_camera->current_shot->ship;
  state = &g_camera->current_shot->started;
  if (*state == 0) {
    *state = 1;
    g_camera_dist_valid = 0;
    camera_frame_all_ships();
    *(float *)&g_camera_distance = vec_distance(&g_camera->position_x, ship->position);
  }
  dist = vec_distance(&g_camera->position_x, ship->position);
  if (dist > (*(float *)&g_camera_distance) || dist < (*(double *)&g_camera_dist_lower)) {
    *state = 0;
    camera_cut_to(g_combat_state->player, 0x10);
    return *state == 0;
  }
  *(float *)&g_camera_distance = dist;
  camera_set_position(&g_camera->position_x);
  diff[0] = ship->position[0] - g_camera->position_x;
  diff[1] = g_camera->position_z - ship->position[2];
  diff[2] = ship->position[1] - g_camera->position_y;
  if (0.0 == diff[0] && 0.0 == diff[1] && 0.0 == diff[2]) {
    diff[1] = 1.0f;
  }
  mat = (byte *)(camera_matrix());
  matrix_from_dir((float *)diff, (float *)mat);
  matrix_to_euler((float *)mat, (int *)(&g_camera->angle_x), (int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  camera_set_angles_only(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  g_camera_dist_valid++;
  if ((int)g_camera_dist_valid < 300) {
    step_len = vec_length(diff);
    if ((int)g_camera_dist_valid > 0xc8) {
      step_len *= *(float *)&g_camera_glide_rate_late;
    }
    else if ((int)g_camera_dist_valid > 0x64) {
      step_len *= *(float *)&g_camera_glide_rate_middle;
    }
    else {
      step_len *= *(float *)&g_camera_glide_rate_early;
    }
    vec_from_angles(diff, step_len, g_camera->angle_x, g_camera->angle_y);
    g_camera->position_x += diff[0];
    g_camera->position_y += diff[1];
    g_camera->position_z += diff[2];
  }
  else {
    *state = 0;
  }
  return *state == 0;
}

/** @brief Camera mode: 360-degree vertical roll orbit around the active ship.
 *  @note [asm] DOS VA 0x90a80, 231 bytes. */
char camera_mode_roll_orbit(void)
{
  CombatShip *ship;
  int *state;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  state = &g_camera->current_shot->started;
  if (*state == 0) {
    g_camera_roll_orbit_steps = 0;
    *state = 1;
    *(float *)&g_camera_roll_orbit_radius = (*(float *)&g_camera_zoom) * ship->radius;
    g_camera_roll_orbit_angle = 0;
  } else {
    g_camera_roll_orbit_angle += 0x100;
    g_camera_roll_orbit_steps++;
    if ((int)g_camera_roll_orbit_steps >= 0x3f) {
      *state = 0;
    }
  }
  camera_place_vertical(ship, g_camera_roll_orbit_angle, *(float *)&g_camera_roll_orbit_radius, '\0');
  return *state == 0;
}

/** @brief Camera mode: 360-degree horizontal yaw orbit around the active ship.
 *  @note [asm] DOS VA 0x90b67, 228 bytes. */
char camera_mode_yaw_orbit(void)
{
  CombatShip *ship;
  int *state;

  ship = g_camera->current_shot->ship;
  ship->angles[0] &= 0x3fff;
  ship->angles[1] &= 0x3fff;
  ship->angles[2] &= 0x3fff;
  state = &g_camera->current_shot->started;
  if (*state == 0) {
    g_camera_yaw_orbit_steps = 0;
    *state = 1;
    *(float *)&g_camera_yaw_orbit_radius = (*(float *)&g_camera_zoom) * ship->radius;
    g_camera_yaw_orbit_angle = 0;
  } else {
    g_camera_yaw_orbit_angle += 0x100;
    g_camera_yaw_orbit_steps++;
    if ((int)g_camera_yaw_orbit_steps >= 0x3f) {
      *state = 0;
    }
  }
  camera_place_horizontal(ship, g_camera_yaw_orbit_angle, *(float *)&g_camera_yaw_orbit_radius);
  return *state == 0;
}

/** @brief Camera mode: user-controlled yaw orbit camera at g_camera_time_accum around the active ship.
 *  @note [asm] DOS VA 0x90c4b, 76 bytes. */
bool camera_mode_user_orbit(void)
{
  CombatShip *ship;

  ship = g_camera->current_shot->ship;
  camera_place_horizontal(ship, g_camera_time_accum, (*(float *)&g_camera_zoom) * ship->radius);
  return 0;
}

/** @brief Positions the camera along a ship's yaw-rotated horizontal plane at the given distance.
 *  @note [asm] DOS VA 0x90c97, 456 bytes. */
void camera_place_horizontal(CombatShip *ship, uint angle, float dist)
{
  byte yaw_mat[48];
  byte ship_mat[48];
  byte *mat;
  float in_vec[3];
  float offset[3];
  byte fwd_vec[12];
  byte up_vec[12];

  angle &= 0x3fff;
  euler_to_matrix(angle, 0xfffffe90, 0, (float *)yaw_mat);
  euler_to_matrix(ship->angles[0], ship->angles[1], ship->angles[2], (float *)ship_mat);
  mat = (byte *)(camera_matrix());
  mat_mul((float *)mat, (float *)yaw_mat, (float *)ship_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = -dist;
  vec_mul_matrix((float *)offset, (float *)in_vec, (float *)mat);
  g_camera->position_x = ship->position[0] + offset[0];
  g_camera->position_y = ship->position[1] + offset[2];
  g_camera->position_z = ship->position[2] - offset[1];
  camera_set_position(&g_camera->position_x);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = 1.0f;
  vec_mul_matrix((float *)fwd_vec, (float *)in_vec, (float *)mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 1.0f;
  in_vec[2] = 0.0f;
  vec_mul_matrix((float *)up_vec, (float *)in_vec, (float *)mat);
  matrix_from_dir_up((float *)fwd_vec, (float *)up_vec, (float *)mat);
  matrix_to_euler((float *)mat, (int *)(&g_camera->angle_x), (int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  camera_set_angles_only(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
}

/** @brief Commits the current camera position and orientation without modifying them.
 *  @note [asm] DOS VA 0x90e5f, 75 bytes. */
bool camera_mode_hold(void)
{
  camera_set_position(&g_camera->position_x);
  camera_set_angles(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
  return 0;
}

/** @brief Camera mode: over-the-shoulder view from the active ship looking toward its target ship.
 *  @note [asm] DOS VA 0x90eaa, 565 bytes. */
bool camera_mode_over_shoulder(void)
{
  float target_pos[3];
  float in_vec[3];
  float diff[3];
  byte rot_mat[48];
  float offset[3];
  float ship_pos[3];
  byte *mat;
  float dist;
  CombatShip *ship;

  ship = g_camera->current_shot->ship;
  if (ship == 0 || ship->target == 0) {
    return 1;
  }
  if (ship == ship->target) {
    return 1;
  }
  if (ship->target->cloak_level == 0x4000) {
    return 1;
  }
  if (ship->cloak_level == 0x4000) {
    return 1;
  }
  dist = (*(float *)&g_camera_zoom) * ship->radius;
  memcpy(ship_pos, ship->position, 0xc);
  memcpy(target_pos, ship->target->position, 0xc);
  diff[0] = target_pos[0] - ship_pos[0];
  diff[1] = ship_pos[2] - target_pos[2];
  diff[2] = target_pos[1] - ship_pos[1];
  if (diff[0] == 0.0 && diff[1] == 0.0 && diff[2] == 0.0) {
    diff[1] = 1.0f;
  }
  mat = (byte *)(camera_matrix());
  matrix_from_dir((float *)diff, (float *)mat);
  matrix_to_euler((float *)mat, (int *)(&g_camera->angle_x), (int *)(&g_camera->angle_y), (int *)(&g_camera->angle_z));
  camera_set_angles_only(g_camera->angle_x, g_camera->angle_y + 0x170, g_camera->angle_z);
  g_camera->angle_x &= 0x3fff;
  g_camera->angle_y &= 0x3fff;
  g_camera->angle_z &= 0x3fff;
  euler_to_matrix(g_camera->angle_x, g_camera->angle_y - 0x170, g_camera->angle_z, (float *)rot_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = -dist;
  vec_mul_matrix((float *)offset, (float *)in_vec, (float *)rot_mat);
  g_camera->position_x = ship_pos[0] + offset[0];
  g_camera->position_y = ship_pos[1] + offset[2];
  g_camera->position_z = ship_pos[2] - offset[1];
  camera_set_position(&g_camera->position_x);
  return 0;
}

/** @brief Commits the current static camera transform (slot 1).
 *  @note [asm] DOS VA 0x910df, 75 bytes. */
bool camera_mode_static_a(void)
{
  camera_set_position(&g_camera->position_x);
  camera_set_angles(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
  return 0;
}

/** @brief Commits the current static camera transform (slot 2).
 *  @note [asm] DOS VA 0x9112a, 75 bytes. */
bool camera_mode_static_b(void)
{
  camera_set_position(&g_camera->position_x);
  camera_set_angles(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
  return 0;
}

/** @brief Computes an overview camera position framing the bounding box of all combat ships.
 *  @note [asm] DOS VA 0x91175, 484 bytes. */
void camera_frame_all_ships(void)
{
  float max_x;
  float max_y;
  float max_z;
  float min_x;
  float min_y;
  float min_z;
  float x;
  float y;
  float z;
  CombatShip *ship;
  uint idx;

  if (g_combat_state->ship_count > 1) {
    ship = g_combat_state->ships[0];
    max_x = min_x = ship->position[0];
    max_y = min_y = ship->position[1];
    max_z = min_z = ship->position[2];
    for (idx = 1; idx < g_combat_state->ship_count; idx++) {
      ship = g_combat_state->ships[idx];
      x = ship->position[0];
      y = ship->position[1];
      z = ship->position[2];
      if (x < min_x) {
        min_x = x;
      }
      if (y < min_y) {
        min_y = y;
      }
      if (z < min_z) {
        min_z = z;
      }
      if (x > max_x) {
        max_x = x;
      }
      if (y > max_y) {
        max_y = y;
      }
      if (z > max_z) {
        max_z = z;
      }
    }
    x = (max_x - min_x) * (*(float *)&g_camera_bounds_half);
    y = (max_y - min_y) * (*(float *)&g_camera_bounds_half);
    if (x > y) {
      z = x;
    } else {
      z = y;
    }
    z *= *(float *)&g_camera_bounds_height;
    g_camera->position_x = x + min_x;
    g_camera->position_y = y + min_y;
    g_camera->position_z = z + max_z;
  } else {
    ship = g_combat_state->player;
    g_camera->position_x = ship->position[0];
    g_camera->position_y = ship->position[1];
    g_camera->position_z =
        g_combat_state->player->radius * (*(float *)&g_camera_overview_height) +
        ship->position[2];
  }
}

/** @brief Binds the scanner panel display to a scanned combat ship and plays its faction cue.
 *  @note [asm] DOS VA 0x91368, 1032 bytes. */
void camera_bind_scanner_ship(CombatShip *ship)
{
  SHIPUNIT *eng;
  int gfx_tbl;

  eng = 0;
  if (g_target_sensor_view == 0) {
    g_target_sensor_view = g_space_env->sensors;
  }
  if (g_player_sensor_view == 0) {
    g_player_sensor_view = (PanelSensor *)((int)g_space_env->sensors + 0x68);
  }
  gfx_tbl = (int)g_space_env->art;
  g_player_sensor_view->units[0] = g_combat_state->player;
  g_player_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x17c);
  g_player_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x180);
  if (ship != 0 && !texture_ship_is_cloaked(ship)) {
    eng = ship->systems;
    if (g_target_sensor_view != 0 && eng != 0) {
      g_target_sensor_view->units[0] = ship;
      g_combat_state->target = ship;
      g_combat_state->player->target = ship;
      switch (ship->ship_class) {
      case SHIP_CHODAK:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x15c);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x160);
        audio_speaker_stop(7);
        if (g_ship_explosion_active) {
          sound_cue_queue(0x41, 0);
        } else {
          sound_cue_queue(0x46, 0);
        }
        break;
      case SHIP_ROMULAN:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x154);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x158);
        audio_speaker_stop(7);
        sound_cue_queue(0x45, 0);
        break;
      case SHIP_KLINGON:
      case SHIP_MOTHER:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x16c);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x170);
        audio_speaker_stop(7);
        sound_cue_queue(0x44, 0);
        break;
      case SHIP_FERENGI:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x174);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x178);
        audio_speaker_stop(7);
        sound_cue_queue(0x42, 0);
        break;
      case SHIP_PROBE:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x164);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x168);
        audio_speaker_stop(7);
        if (g_ship_explosion_active) {
          sound_cue_queue(0x40, 0);
        } else {
          sound_cue_queue(0x46, 0);
        }
        break;
      case SHIP_ENTERPRISE:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x17c);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x180);
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      case SHIP_STARBASE:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 400);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x194);
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      case SHIP_GARIDIAN:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x154);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x158);
        audio_speaker_stop(7);
        sound_cue_queue(0x43, 0);
        break;
      case SHIP_SHUTTLE:
        g_target_sensor_view->left_image = (void *)*(int *)(gfx_tbl + 0x188);
        g_target_sensor_view->right_image = (void *)*(int *)(gfx_tbl + 0x18c);
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      default:
        g_target_sensor_view->left_image = 0;
        g_target_sensor_view->right_image = 0;
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      }
      if (g_space_init_mode == 5 && g_ui_mode == 7) {
        awayteam_draw_image_pair(g_target_sensor_view);
      }
    }
  }
}

/** @brief Maps a ship's engineering unit pointers into a scanner display struct by ship class.
 *  @note [asm] DOS VA 0x91770, 281 bytes. */
void camera_map_scanner_units(int out_ptrs, int units_base, uint ship_class)
{
  switch (ship_class) {
  case SHIP_ENTERPRISE:
    *(int *)(out_ptrs + 0x24) = units_base + 0x1074;
    *(int *)(out_ptrs + 0x14) = units_base + 0x11ac;
    *(int *)(out_ptrs + 0x28) = units_base + 0x888;
    *(int *)(out_ptrs + 0x1c) = units_base + 0x924;
    *(int *)(out_ptrs + 0x20) = units_base + 0xb94;
    *(int *)(out_ptrs + 0x18) = units_base + 0xc30;
    *(int *)(out_ptrs + 0x10) = units_base + 0x14b8;
    break;
  case SHIP_CHODAK:
  case SHIP_ROMULAN:
  case SHIP_KLINGON:
  case SHIP_MOTHER:
  default:
    *(int *)(out_ptrs + 0x24) = units_base + 0x924;
    *(int *)(out_ptrs + 0x14) = units_base + 0x9c0;
    *(int *)(out_ptrs + 0x28) = units_base + 0x4e0;
    *(int *)(out_ptrs + 0x1c) = units_base + 0x57c;
    *(int *)(out_ptrs + 0x20) = units_base + 0x618;
    *(int *)(out_ptrs + 0x18) = units_base + 0x6b4;
    *(int *)(out_ptrs + 0x10) = units_base + 0xb94;
    break;
  }
}

/** Fill the scanner's system gauges for a ship: for each panel group (a -1 ended list of engineering unit
 *  indices) camera_unit_group_gauge writes the group's lowest level fraction and highest damage fraction
 *  into gauges (pairs of floats at +0x10 .. +0x50).  Used for the scanned ship (scanner, param 0).
 *  @note DOS VA 0x91889 [asm]. */
void camera_target_system_gauges(EngineeringUnit *ship,int gauges)

{
  int ids[8];
  
  ids[0] = 0x1d;
  ids[1] = 0x1e;
  ids[2] = 0x1f;
  ids[3] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x28));
  ids[0] = 0x1b;
  ids[1] = 0x1c;
  ids[2] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x48));
  ids[0] = 0xd;
  ids[1] = 0xf;
  ids[2] = 0x11;
  ids[3] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x50));
  ids[0] = 0xe;
  ids[1] = 0x10;
  ids[2] = 0x12;
  ids[3] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x38));
  ids[0] = 0x20;
  ids[1] = 0x21;
  ids[2] = 0x22;
  ids[3] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x20));
  ids[0] = 0x13;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x40));
  ids[0] = 0x14;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x30));
  ids[0] = 0;
  ids[1] = 1;
  ids[2] = 5;
  ids[3] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x18));
  ids[0] = 6;
  ids[1] = 7;
  ids[2] = 3;
  ids[3] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x10));
  ids[0] = 6;
  ids[1] = 0;
  ids[3] = 4;
  ids[4] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 8));
  ids[0] = 7;
  ids[1] = 1;
  ids[2] = 2;
  ids[4] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)gauges);
  return;
}

/** As camera_target_system_gauges, with the shorter group lists of the other scanner display (param 1).
 *  @note DOS VA 0x91aa7 [asm]. */
void camera_own_system_gauges(EngineeringUnit *ship,int gauges)

{
  int ids[5];
  
  ids[0] = 0x10;
  ids[1] = 0x12;
  ids[2] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x28));
  ids[0] = 0xf;
  ids[1] = 0x13;
  ids[2] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x48));
  ids[0] = 8;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x50));
  ids[0] = 9;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x38));
  ids[0] = 0x11;
  ids[1] = 0x12;
  ids[2] = 0x13;
  ids[3] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x20));
  ids[0] = 10;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x40));
  ids[0] = 0xb;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x30));
  ids[0] = 0;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x18));
  ids[0] = 5;
  ids[1] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 0x10));
  ids[0] = 4;
  ids[1] = 3;
  ids[2] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)(gauges + 8));
  ids[0] = 1;
  ids[1] = 2;
  ids[2] = -1;
  camera_unit_group_gauge((EngineeringUnit *)ship,(int)ids,(float *)gauges);
  return;
}

/** @brief Clears both ships shown on the scanner.
 *  @note DOS VA 0x91c78, 127 bytes. */
void camera_clear_scanner_ships(void)

{
  if (g_target_sensor_view != 0) {
    g_target_sensor_view->units[0] = 0;
    g_target_sensor_view->left_image = 0;
    g_target_sensor_view->right_image = 0;
  }
  if (g_player_sensor_view != 0) {
    g_player_sensor_view->units[0] = 0;
    g_player_sensor_view->left_image = 0;
    g_player_sensor_view->right_image = 0;
  }
  g_target_sensor_view = 0;
  g_player_sensor_view = 0;
  return;
}

/** @brief For a -1 ended list of engineering unit indices (0x9c-byte records at units): the lowest level/max and the
 *  highest damage/damage-max, clamped to 0..1, written to out[0] and out[1].
 *  @note [asm] DOS VA 0x91cf7, 452 bytes. */
void camera_unit_group_gauge(EngineeringUnit *units, int ids, float *out)
{
  float max_dmg;
  float min_lvl;
  int idx;

  max_dmg = 0.0f;
  min_lvl = 1.0f;
  idx = 0;
  do {
    min_lvl = (units[*(int *)(idx * 4 + ids)].power / (float)units[*(int *)(idx * 4 + ids)].max_power > min_lvl)
        ? min_lvl
        : units[*(int *)(idx * 4 + ids)].power / (float)units[*(int *)(idx * 4 + ids)].max_power;
    max_dmg = (max_dmg > units[*(int *)(idx * 4 + ids)].damage / (float)units[*(int *)(idx * 4 + ids)].damage_capacity)
        ? max_dmg
        : units[*(int *)(idx * 4 + ids)].damage / (float)units[*(int *)(idx * 4 + ids)].damage_capacity;
    ++idx;
  } while (*(int *)(idx * 4 + ids) != -1);
  min_lvl = (min_lvl > 0.0) ? min_lvl : 0.0;
  max_dmg = (max_dmg > 0.0) ? max_dmg : 0.0;
  *out = (min_lvl < 1.0) ? min_lvl : 1.0;
  out[1] = (max_dmg < 1.0) ? max_dmg : 1.0;
}
