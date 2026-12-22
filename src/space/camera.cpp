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

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** One queued camera shot (0x18 bytes, stack of 50 at DAT_00211340). [asm] 0x8f45c */
struct CameraShot {
  undefined *update;                /* +0x00: the function that moves the camera */
  int ship;                         /* +0x04 */
  int mode;                         /* +0x08 */
  int priority;                     /* +0x0c */
  int expires;                      /* +0x10: game clock */
  int started;                      /* +0x14 */
};
/** How long a shot of each mode lasts (DOS 0x167df8, 8 bytes per mode). */
struct CameraLifetime {
  int duration;
  int field_0x4;
};
#define g_camera_lifetimes ((CameraLifetime *)((char *)&DAT_00167da4 + 0x54))


/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Upper 128 colours of g_palette (g_palette + 0x180). [asm] Was Ghidra DAT_0020f868 (DOS 0x20f868). */
#define g_palette_upper_half (DAT_0020f868)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] Was Ghidra DAT_00210df4 (DOS 0x210df4). */
#define g_space_flags (DAT_00210df4)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Non-zero while ship explosions need updating. [inf] Was Ghidra DAT_00167f90 (DOS 0x167f90). */
#define g_ship_explosion_active (DAT_00167f90)

/** Non-zero once the computer rectangle has been set. [inf] Was Ghidra DAT_00210350 (DOS 0x210350). */
#define g_computer_rect_valid (DAT_00210350)

/** Scanner ship pointer A (texture/AI info tested before drawing). [inf] Was Ghidra DAT_00211378 (DOS 0x211378). */
#define g_scanner_ship_a (DAT_00211378)

/** Scanner ship pointer B. [inf] Was Ghidra DAT_00211374 (DOS 0x211374). */
#define g_scanner_ship_b (DAT_00211374)

/** Default value 0x2da stored by camera_try_warp_out. [inf] Was Ghidra DAT_00210354 (DOS 0x210354). */
#define g_camera_default_angle (DAT_00210354)

/** Per-camera-mode game-clock deadlines (dword array) before it may be chosen again. [inf] Was Ghidra DAT_002112e8 (DOS 0x2112e8). */
#define g_camera_cooldowns (DAT_002112e8)

/** Per-camera-mode priority values (dword array) compared with param_3. [inf] Was Ghidra DAT_002112c8 (DOS 0x2112c8). */
#define g_camera_priorities (DAT_002112c8)

/** Per-camera-mode parameter table (dword per mode). [inf] Was Ghidra DAT_00167da4 (DOS 0x167da4). */
#define g_camera_mode_params (DAT_00167da4)

/** Float scale applied to a ship's radius (+0x2c) for camera distance. [inf] Was Ghidra DAT_00167ee4 (DOS 0x167ee4). */
#define g_camera_radius_scale (DAT_00167ee4)

/** Game-clock deadline before the next camera cut. [inf] Was Ghidra DAT_00211308 (DOS 0x211308). */
#define g_camera_cut_deadline (DAT_00211308)

/** Counter incremented per camera update. [inf] Was Ghidra DAT_0021130c (DOS 0x21130c). */
#define g_camera_cut_counter_a (DAT_0021130c)

/** Second counter incremented per camera update. [inf] Was Ghidra DAT_00211310 (DOS 0x211310). */
#define g_camera_cut_counter_b (DAT_00211310)

/** Divisor of a ship's radius (field 0x2c) when testing whether it is in range of the camera focus. [dec] Was Ghidra DAT_000fc6c4 (DOS 0xfc6c4). */
#define g_camera_radius_divisor (DAT_000fc6c4)

/** Game-clock deadline until which the camera keeps its current ship. [inf] Was Ghidra DAT_00211318 (DOS 0x211318). */
#define g_camera_hold_deadline (DAT_00211318)

/** Ship the camera is currently holding. [inf] Was Ghidra DAT_00211314 (DOS 0x211314). */
#define g_camera_held_ship (DAT_00211314)

/** Accumulated camera time (adds param_1 each call). [inf] Was Ghidra DAT_0021133c (DOS 0x21133c). */
#define g_camera_time_accum (DAT_0021133c)

/** Double upper bound of the camera distance test in camera_aim_at_target. [inf] Was Ghidra DAT_000fc6cc (DOS 0xfc6cc). */
#define g_camera_dist_max (DAT_000fc6cc)

/** Double lower bound of the camera distance test. [inf] Was Ghidra DAT_000fc6d4 (DOS 0xfc6d4). */
#define g_camera_dist_min (DAT_000fc6d4)

/** Float scale of the radius for the camera offset in camera_mode_rear_chase. [inf] Was Ghidra DAT_000fc6dc (DOS 0xfc6dc). */
#define g_camera_offset_scale_a (DAT_000fc6dc)

/** Double scale of the radius for the camera offset in camera_place_behind_turret. [inf] Was Ghidra DAT_000fc6e0 (DOS 0xfc6e0). */
#define g_camera_offset_scale_b (DAT_000fc6e0)

/** Float minimum distance in camera_mode_torpedo. [inf] Was Ghidra DAT_000fc6e8 (DOS 0xfc6e8). */
#define g_camera_min_distance (DAT_000fc6e8)

/** Cleared by camera_mode_fly_in before recomputing the distance. [inf] Was Ghidra DAT_00211320 (DOS 0x211320). */
#define g_camera_dist_valid (DAT_00211320)

/** Float distance from the camera to the focus ship (vec_distance = vector length). [inf] Was Ghidra DAT_0021131c (DOS 0x21131c). */
#define g_camera_distance (DAT_0021131c)

/** Double lower distance bound in camera_mode_fly_in. [inf] Was Ghidra DAT_000fc6ec (DOS 0xfc6ec). */
#define g_camera_dist_lower (DAT_000fc6ec)

/** Float factor applied in camera_mode_fly_in. [inf] Was Ghidra DAT_000fc6f4 (DOS 0xfc6f4). */
#define g_camera_scale_a (DAT_000fc6f4)

/** Float factor applied in camera_mode_fly_in. [inf] Was Ghidra DAT_000fc6f8 (DOS 0xfc6f8). */
#define g_camera_scale_b (DAT_000fc6f8)

/** Float factor applied in camera_mode_fly_in. [inf] Was Ghidra DAT_000fc6fc (DOS 0xfc6fc). */
#define g_camera_scale_c (DAT_000fc6fc)

/** Camera state value cleared by camera_mode_roll_orbit. [inf] Was Ghidra DAT_00211328 (DOS 0x211328). */
#define g_camera_state_a (DAT_00211328)

/** Scaled radius of the first focus ship. [inf] Was Ghidra DAT_0021132c (DOS 0x21132c). */
#define g_camera_scaled_radius_a (DAT_0021132c)

/** Camera state value cleared by camera_mode_roll_orbit. [inf] Was Ghidra DAT_00211324 (DOS 0x211324). */
#define g_camera_state_b (DAT_00211324)

/** Camera state value cleared by camera_mode_yaw_orbit. [inf] Was Ghidra DAT_00211338 (DOS 0x211338). */
#define g_camera_state_c (DAT_00211338)

/** Scaled radius of the second focus ship. [inf] Was Ghidra DAT_00211330 (DOS 0x211330). */
#define g_camera_scaled_radius_b (DAT_00211330)

/** Camera state value cleared by camera_mode_yaw_orbit. [inf] Was Ghidra DAT_00211334 (DOS 0x211334). */
#define g_camera_state_d (DAT_00211334)

/** Float blend factor in camera_frame_all_ships. [inf] Was Ghidra DAT_000fc700 (DOS 0xfc700). */
#define g_camera_blend_a (DAT_000fc700)

/** Float blend factor in camera_frame_all_ships. [inf] Was Ghidra DAT_000fc704 (DOS 0xfc704). */
#define g_camera_blend_b (DAT_000fc704)

/** Float blend factor in camera_frame_all_ships. [inf] Was Ghidra DAT_000fc708 (DOS 0xfc708). */
#define g_camera_blend_c (DAT_000fc708)
int matrix_to_euler(...);
int matrix_from_dir_up(...);
int camera_matrix(...);
int camera_set_angles_only(...);
int camera_set_position(...);
int camera_set_angles(...);
int vec_from_renderer(...);
void camera_free(void);
void camera_stack_clear(void);
void camera_reset_view(void);
bool camera_mode_all_ships(void);
void camera_clear_scanner_ships(void);

int matrix_from_dir(...);
void vec_from_angles(float *vec, float radius, undefined4 yaw, undefined4 pitch);
float vec_distance(float *position, float *target);
float vec_length(float *vec);
int euler_to_matrix(...);
int vec_mul_matrix(...);
int mat_mul(...);
int camera_get_position(...);
bool camera_within_distance(float *pos_a, float *pos_b, float max_dist);
void camera_create(void);
void camera_pick_from_stack(void);
void camera_update(void);
void camera_auto_cycle(void);
uint camera_ship_in_range(void);
void camera_push_out_of_ship(void);
void camera_aim_at_target(void);
char camera_mode_rear_chase(void);
char camera_mode_turret(void);
char camera_mode_front(void);
char camera_mode_port(void);
char camera_mode_starboard(void);
char camera_mode_top(void);
char camera_mode_bottom(void);
void camera_place_vertical(int ship, uint angle, float dist, char flip_up);
char camera_place_behind_turret(void);
char camera_mode_torpedo(void);
char camera_mode_fly_in(void);
char camera_mode_roll_orbit(void);
char camera_mode_yaw_orbit(void);
char camera_mode_user_orbit(void);
void camera_place_horizontal(int ship, uint angle, float dist);
char camera_mode_hold(void);
char camera_mode_over_shoulder(void);
char camera_mode_static_a(void);
char camera_mode_static_b(void);
void camera_frame_all_ships(void);

/** @brief Takes the ship out of the battle at warp when engines, reactors and hull allow it; otherwise reports the failure.
 *  @note DOS VA 0x8ef28, 716 bytes. */
void camera_try_warp_out(int ship)
{
  int percent;
  float to_second;
  int units;
  float to_first;
  void *palette;

  char failed = 0;
  units = *(int *)(ship + 0x564);
  if (g_ai_active != 0) {
    failed = 1;
  }
  if (*(int *)(ship + 0x15) >> 0x18 != 2) {
    failed = 1;
  }
  if (*(int *)(ship + 0x24) != 0) {
    failed = 1;
  }
  if (((bool)(*(int *)(ship + 0x2a) & 0x10)) ? 1 : 0) {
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
  if (*(int *)(*(int *)(units + 0x20) + 0x10a4) < 750 || *(int *)(*(int *)(units + 0x20) + 0x1140) < 750) {
    failed = 1;
  }
  if (failed) {
    scanner_add_message(*(undefined4 *)(ship + 0x1c),"Warp engage failed.");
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
    if (*(int *)&g_Combat_211380->field_0x38 != 0) {
      g_vmstate->teamLead = *(Object **)&g_Combat_211380->field_0x38;
    }
    cpputils_clear_screen(0);
    palette = (void *)resmgr_load("STANDARD.PAL",resource_size_unused());
    memcpy(&g_palette_upper_half,palette,0x180);
    resmgr_free((Menu *)palette);
    cpputils_show_palette();
    g_computer_rect_valid = 1;
    g_camera_default_angle = 0x2da;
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
  
  if (DAT_00211340 != 0) {
    camera_free();
  }
  DAT_00211340 = (undefined4)(mem_alloc(0x4b0,"Cameras","..\\space\\camera.cpp",0x134));
  if (DAT_00211340 == 0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\camera.cpp",0x135);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  g_Camera_211344 = (Camera *)(mem_alloc(0x2c,"Camera","..\\space\\camera.cpp",0x137));
  if (g_Camera_211344 == (Camera *)0x0) {
    mono_print("%s\n","Out of memory");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\camera.cpp",0x138);
    sttng_fatal_error(0,"Out of memory",config_error_exit_code());
  }
  *(undefined4 *)&g_Camera_211344->field_0x28 = 0;
  memset(g_Camera_211344,0,0x2c);
  camera_stack_clear();
  return;
}

/** @brief Frees the camera and its request stack. */
void camera_free(void)

{
  if (DAT_00211340 != 0) {
    mem_free(DAT_00211340,"..\\space\\camera.cpp",0x14e);
    DAT_00211340 = 0;
    if (g_Camera_211344 != (Camera *)0x0) {
      mem_free(g_Camera_211344,"..\\space\\camera.cpp",0x154);
      g_Camera_211344 = (Camera *)0x0;
    }
  }
  return;
}

extern undefined * PTR_FUN_00167e98;
#define DAT_00211340 (*(int **)&DAT_00211340)
/** @brief Forces an immediate high-priority camera cut to the given ship and mode.
 *  @note [asm] DOS VA 0x8f3d6, 134 bytes. */
void camera_cut_to(int ship, int mode)
{
  undefined4 *slot;

  if (mode > -1 && mode < 0x13) {
    if (ship != 0 && *(int *)(ship + 0x24) == 0) {
      camera_stack_clear();
      slot = (undefined4 *)(DAT_00211340);
      slot[4] = g_game_clock + 0x16bc;
      slot[1] = ship;
      slot[2] = mode;
      slot[3] = 0xffffff;
      slot[5] = 0;
      *slot = (undefined4)((&PTR_FUN_00167e98)[mode]);
    }
  }
}
#undef DAT_00211340

extern undefined * PTR_FUN_00167e98;
/** @brief Queues a timed camera shot on the camera stack if cooldown and priority allow.
 *  @note [asm] DOS VA 0x8f45c, 401 bytes. */
void camera_request(int ship, int mode, int priority)
{
  CameraShot *candidate;
  CameraShot *free_slot;
  int idx;
  int found_idx;
  int lifetime;
  int ship_slot;

  free_slot = 0;
  if (*(char *)(g_space_env_ptr + 0x75) == '\0') {
    return;
  }
  if (ship == 0 || *(int *)(ship + 0x24) != 0) {
    return;
  }
  if (mode <= -1 || mode >= 19) {
    return;
  }
  ship_slot = *(int *)(ship + 0x1c);
  if (((int *)&g_camera_cooldowns)[ship_slot] > (int)g_game_clock) {
    if (((int *)&g_camera_priorities)[ship_slot] < priority) {
      return;
    }
  }
  for (idx = 0; idx < 0x32; idx++) {
    candidate = (CameraShot *)(DAT_00211340 + idx * 0x18);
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
    free_slot->expires = *(int *)&g_game_clock + lifetime;
  }
  else {
    free_slot->expires = *(int *)&g_game_clock + g_camera_lifetimes[mode].duration;
  }
  free_slot->ship = ship;
  free_slot->mode = ((int *)&g_camera_mode_params)[mode];
  free_slot->priority = priority;
  free_slot->started = 0;
  if (free_slot->mode <= -1 || free_slot->mode >= 19) {
    free_slot->update = (&PTR_FUN_00167e98)[0];
  }
  else {
    free_slot->update = (&PTR_FUN_00167e98)[free_slot->mode];
  }
  ((int *)&g_camera_cooldowns)[ship_slot] = free_slot->expires;
  ((int *)&g_camera_priorities)[ship_slot] = priority;
}

/** @brief Empties the first camera request.
 *  @note DOS VA 0x8f5ed, 44 bytes. */
void camera_stack_clear(void)

{
  if (DAT_00211340 != 0) {
    memset(DAT_00211340,0,4);
  }
  return;
}

/** @brief Removes a ship's camera requests and picks a new view.
 *  @note DOS VA 0x8f619, 121 bytes. */
void camera_remove_ship(int param_1)

{
  undefined4 *puVar1;
  int local_14;
  
  if (DAT_00211340 != 0) {
    for (local_14 = 0; local_14 < 0x32; local_14++) {
      puVar1 = (undefined4 *)(DAT_00211340 + local_14 * 0x18);
      if (puVar1[1] == param_1) {
        puVar1[4] = 0;
        puVar1[1] = 0;
        *puVar1 = 0;
        puVar1[3] = 0;
      }
    }
    camera_pick_from_stack();
  }
  return;
}

extern undefined * PTR_FUN_00167e98;
#define DAT_00211340 (*(int **)&DAT_00211340)
/** @brief Picks the highest-priority unexpired camera stack slot, or falls back to the default rear view.
 *  @note [asm] DOS VA 0x8f692, 314 bytes. */
void camera_pick_from_stack(void)
{
  undefined4 *slot;
  undefined4 *best_slot;
  int best_prio;
  int idx;

  best_slot = (undefined4 *)0;
  best_prio = -1;
  for (idx = 0; idx < 0x32; idx++) {
    slot = (undefined4 *)(DAT_00211340 + idx * 6);
    if ((((int)(slot[4] - g_game_clock) > 0) ? (int)(slot[4] - g_game_clock) : -(int)(slot[4] - g_game_clock)) > 0x4434) {
      slot[4] = g_game_clock;
    }
    if ((int)slot[4] > (int)g_game_clock && best_prio < (int)slot[3]) {
      best_prio = slot[3];
      best_slot = slot;
    }
  }
  if (best_slot == (undefined4 *)0 || best_prio == -1) {
    best_slot = (undefined4 *)(DAT_00211340);
    best_slot[4] = g_game_clock + 0x369;
    best_slot[1] = *(undefined4 *)&g_Combat_211380->field_0xc;
    best_slot[2] = 0;
    best_slot[3] = 1;
    best_slot[5] = 0;
    *best_slot = (undefined4)(PTR_FUN_00167e98);
  }
  *(undefined4 **)&g_Camera_211344->field_0x28 = best_slot;
  if (best_slot != (undefined4 *)0) {
    *(undefined4 *)g_Camera_211344 = best_slot[2];
  }
}
#undef DAT_00211340

/** @brief Runs the active camera mode callback and re-evaluates the camera stack.
 *  @note [asm] DOS VA 0x8f7cc, 162 bytes. */
void camera_update(void)
{
  int *active;

  active = *(int **)&g_Camera_211344->field_0x28;
  if (active != (int *)0) {
    if (*active != 0) {
      (*(code *)*active)();
      if (*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') {
        if (camera_ship_in_range() != 0) {
          active[4] = 0;
          active[3] = 0;
          camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0);
        }
        camera_pick_from_stack();
      }
    } else {
      camera_pick_from_stack();
    }
  } else {
    if (*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') {
      camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0);
    } else {
      camera_aim_at_target();
    }
    camera_pick_from_stack();
  }
}

/** @brief Puts the camera behind the target, or behind the player when there is none. */
void camera_reset_view(void)

{
  undefined4 local_24;
  float local_20;
  undefined4 local_1c;
  float local_18;
  int local_14;
  
  if (*(int *)&g_Combat_211380->field_0x4 != 0) {
    local_14 = *(int *)&g_Combat_211380->field_0x4;
  }
  else {
    local_14 = *(int *)&g_Combat_211380->field_0xc;
  }
  vec_from_renderer(*(undefined4 *)(local_14 + 0xc4),&local_24);
  local_18 = (*(float *)&g_camera_radius_scale) * *(float *)(local_14 + 0x2c);
  *(undefined4 *)&g_Camera_211344->field_0x1c = local_24;
  *(float *)&g_Camera_211344->field_0x20 = local_20 - local_18;
  *(undefined4 *)&g_Camera_211344->field_0x24 = local_1c;
  camera_push_out_of_ship();
  camera_set_position(&g_Camera_211344->field_0x1c);
  camera_set_angles(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  return;
}

/** @brief Periodically cycles the demo/auto camera through active combat ships and camera modes.
 *  @note [asm] DOS VA 0x8f924, 288 bytes. */
void camera_auto_cycle(void)
{
  int ship;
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
      g_camera_cut_counter_a++;
      if (g_camera_cut_counter_a >= *(uint *)g_Combat_211380) {
        g_camera_cut_counter_b++;
        if ((int)g_camera_cut_counter_b > 0x13) {
          g_camera_cut_counter_b = 0;
        }
        g_camera_cut_counter_a = 0;
      }
      ship = ((int *)&g_Combat_211380->field_0x10)[(*(int *)&DAT_0021130c)];
      if (ship != 0 && *(int *)(ship + 0x24) != 0) {
        ship = 0;
      }
      attempts++;
    } while (ship == 0 && attempts <= *(uint *)g_Combat_211380);
    if (ship != 0) {
      camera_cut_to(ship, g_camera_cut_counter_b);
    }
  }
}

/** @brief Return the first combat ship whose position lies within its own range
 *  (radius = field 0x2c / g_camera_radius_divisor) of the camera focus, or 0 when none is.
 *  @note DOS VA 0x8fa44 [asm]. */
uint camera_ship_in_range(void)
{
  uint i;
  uint count;
  int ship_pos;
  float *focus;
  float radius;

  focus = (float *)&g_Camera_211344->field_0x1c;
  count = *(uint *)g_Combat_211380;
  for (i = 0; i < count; i++) {
    ship_pos = *(int *)(&g_Combat_211380->field_0x10 + i * 4) + 300;
    radius = *(float *)(*(int *)(&g_Combat_211380->field_0x10 + i * 4) + 0x2c) / *(double *)&g_camera_radius_divisor;
    if (vec_distance((float *)ship_pos, focus) < radius)
      return *(uint *)(&g_Combat_211380->field_0x10 + i * 4);
  }
  return 0;
}

/** @brief Moves the camera out of a ship that it is inside of.
 *  @note DOS VA 0x8faf8, 154 bytes. */
void camera_push_out_of_ship(void)

{
  float local_20;
  float local_1c;
  float local_18;
  uint local_14;
  
  local_14 = camera_ship_in_range();
  if (local_14 != 0) {
    local_20 = *(float *)&g_Camera_211344->field_0x1c;
    local_1c = *(float *)&g_Camera_211344->field_0x20;
    local_18 = *(float *)&g_Camera_211344->field_0x24;
    vec_from_angles(&local_20,*(float *)(local_14 + 0x2c),*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8);
    *(float *)&g_Camera_211344->field_0x1c += local_20;
    *(float *)&g_Camera_211344->field_0x20 += local_1c;
    *(float *)&g_Camera_211344->field_0x24 += local_18;
    camera_set_position(&local_20);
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
  if ((int)g_camera_held_ship == delta_angle && (int)g_camera_hold_deadline > (int)g_game_clock) {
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
  undefined *mat;
  int ship;

  camera_set_position(&g_Camera_211344->field_0x1c);
  if (*(int *)&g_Camera_211344->field_0x28 != 0) {
    ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
    dx = *(float *)(ship + 300) - *(float *)&g_Camera_211344->field_0x1c;
    dz = *(float *)&g_Camera_211344->field_0x24 - *(float *)(ship + 0x134);
    dy = *(float *)(ship + 0x130) - *(float *)&g_Camera_211344->field_0x20;
  } else {
    dx = -*(float *)&g_Camera_211344->field_0x1c;
    dz = *(float *)&g_Camera_211344->field_0x24;
    dy = -*(float *)&g_Camera_211344->field_0x20;
  }
  if ((dx < *(double *)&g_camera_dist_max && dx > *(double *)&g_camera_dist_min) && (dz < *(double *)&g_camera_dist_max && dz > *(double *)&g_camera_dist_min) && (dy < *(double *)&g_camera_dist_max && dy > *(double *)&g_camera_dist_min)) {
    {
      {
        dz = 1.0f;
      }
    }
  }
  mat = (undefined *)(camera_matrix());
  matrix_from_dir(&dx, mat);
  matrix_to_euler(mat, &g_Camera_211344->field_0x4, &g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  camera_set_position(&g_Camera_211344->field_0x1c);
  camera_set_angles(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
}

/** @brief Camera mode 0: rear chase camera behind the active ship.
 *  @note [asm] DOS VA 0x8fe04, 113 bytes. */
char camera_mode_rear_chase(void)
{
  int ship;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  camera_place_horizontal(ship, 0, -(*(float *)(ship + 0x2c) * (*(float *)&g_camera_offset_scale_a)));
  return 0;
}

extern undefined * PTR_FUN_00167ed8;
#define DAT_00211340 (*(int **)&DAT_00211340)
/** @brief Camera mode: locks onto a ship's alternate turret/sub-object view and arms mode 0x10.
 *  @note [asm] DOS VA 0x8fe75, 124 bytes. */
char camera_mode_turret(void)
{
  undefined4 *slot;
  undefined4 ship;

  ship = *(undefined4 *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  camera_place_behind_turret();
  camera_stack_clear();
  slot = (undefined4 *)(DAT_00211340);
  slot[4] = g_game_clock + 0x16bc;
  slot[1] = ship;
  slot[2] = 0x10;
  slot[3] = 0xffffff;
  slot[5] = 0;
  *slot = (undefined4)(PTR_FUN_00167ed8);
  return 0;
}
#undef DAT_00211340

/** @brief Camera mode: forward-facing chase view ahead of the active ship.
 *  @note [asm] DOS VA 0x8fef1, 111 bytes. */
char camera_mode_front(void)
{
  int ship;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  camera_place_horizontal(ship, 0, (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c));
  return 0;
}

/** @brief Camera mode: port-side orthogonal view of the active ship.
 *  @note [asm] DOS VA 0x8ff60, 123 bytes. */
char camera_mode_port(void)
{
  int ship;
  float dist;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  dist = (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c);
  camera_place_vertical(ship, 0x1000, dist, '\0');
  return 0;
}

/** @brief Camera mode: starboard-side orthogonal view of the active ship.
 *  @note [asm] DOS VA 0x8ffdb, 126 bytes. */
char camera_mode_starboard(void)
{
  int ship;
  float dist;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  dist = (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c);
  camera_place_vertical(ship, 0x3000, dist, '\x01');
  return 0;
}

/** @brief Camera mode: dorsal top-down view of the active ship.
 *  @note [asm] DOS VA 0x90059, 120 bytes. */
char camera_mode_top(void)
{
  int ship;
  float dist;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  dist = (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c);
  camera_place_vertical(ship, 0, dist, '\0');
  return 0;
}

/** @brief Camera mode: ventral bottom-up view of the active ship.
 *  @note [asm] DOS VA 0x900d1, 123 bytes. */
char camera_mode_bottom(void)
{
  int ship;
  float dist;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  dist = (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c);
  camera_place_vertical(ship, 0x2000, dist, '\0');
  return 0;
}

/** @brief Positions the camera along a ship's roll-rotated vertical plane at the given distance.
 *  @note [asm] DOS VA 0x9014c, 466 bytes. */
void camera_place_vertical(int ship, uint angle, float dist, char flip_up)
{
  undefined *mat;
  undefined1 roll_mat[48];
  undefined1 ship_mat[48];
  float in_vec[3];
  float offset[3];
  undefined1 fwd_vec[12];
  undefined1 up_vec[12];

  angle &= 0x3fff;
  mat = (undefined *)(camera_matrix());
  euler_to_matrix(0, 0, angle, roll_mat);
  euler_to_matrix(*(undefined4 *)(ship + 0x150), *(undefined4 *)(ship + 0x154), *(undefined4 *)(ship + 0x158), ship_mat);
  mat_mul(mat, roll_mat, ship_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = -dist;
  in_vec[2] = 0.0f;
  vec_mul_matrix(offset, in_vec, mat);
  *(float *)&g_Camera_211344->field_0x1c = *(float *)(ship + 300) + offset[0];
  *(float *)&g_Camera_211344->field_0x20 = *(float *)(ship + 0x130) + offset[2];
  *(float *)&g_Camera_211344->field_0x24 = *(float *)(ship + 0x134) - offset[1];
  camera_set_position(&g_Camera_211344->field_0x1c);
  in_vec[0] = 0.0f;
  in_vec[1] = 1.0f;
  in_vec[2] = 0.0f;
  vec_mul_matrix(fwd_vec, in_vec, mat);
  in_vec[0] = 1.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = 0.0f;
  if (flip_up) {
    in_vec[0] = -1.0f;
  }
  vec_mul_matrix(up_vec, in_vec, mat);
  matrix_from_dir_up(fwd_vec, up_vec, mat);
  matrix_to_euler(mat, &g_Camera_211344->field_0x4, &g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
}

/** @brief Positions the camera behind a ship's secondary sub-object/turret transform.
 *  @note [asm] DOS VA 0x9031e, 537 bytes. */
char camera_place_behind_turret(void)
{
  undefined1 pitch_mat[48];
  undefined1 ship_mat[48];
  undefined1 fwd_vec[12];
  undefined1 up_vec[12];
  float offset[3];
  float in_vec[3];
  uint ang_x;
  int ship;
  uint ang_y;
  float pos_x;
  float pos_y;
  undefined *mat;
  uint ang_z;
  float pos_z;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  pos_x = *(float *)(ship + 0x498);
  pos_y = *(float *)(ship + 0x49c);
  pos_z = *(float *)(ship + 0x4a0);
  ang_x = *(uint *)(ship + 0x4a4);
  ang_y = *(uint *)(ship + 0x4a8);
  ang_z = *(uint *)(ship + 0x4ac);
  ang_x &= 0x3fff;
  ang_y &= 0x3fff;
  ang_z &= 0x3fff;
  euler_to_matrix(0, 0xfffffe90, 0, pitch_mat);
  euler_to_matrix(ang_x, ang_y, ang_z, ship_mat);
  mat = (undefined *)(camera_matrix());
  mat_mul(mat, pitch_mat, ship_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = -(*(float *)(ship + 0x2c) * *(double *)&g_camera_offset_scale_b);
  vec_mul_matrix(offset, in_vec, mat);
  *(float *)&g_Camera_211344->field_0x1c = pos_x + offset[0];
  *(float *)&g_Camera_211344->field_0x20 = pos_y + offset[2];
  *(float *)&g_Camera_211344->field_0x24 = pos_z - offset[1];
  camera_set_position(&g_Camera_211344->field_0x1c);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = 1.0f;
  vec_mul_matrix(fwd_vec, in_vec, mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 1.0f;
  in_vec[2] = 0.0f;
  vec_mul_matrix(up_vec, in_vec, mat);
  matrix_from_dir_up(fwd_vec, up_vec, mat);
  matrix_to_euler(mat, &g_Camera_211344->field_0x4, &g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
  return 0;
}

/** @brief Camera mode: torpedo/projectile tracking camera following an active ship's fired shot.
 *  @note [asm] DOS VA 0x90537, 363 bytes. */
char camera_mode_torpedo(void)
{
  float cam_pos[3];
  float ship_pos[3];
  float diff[3];
  undefined *mat;
  float dist;
  int ship;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  if (!*(byte *)(ship + 0x1c4)) {
    return 1;
  }
  camera_set_position(ship + 0x1b8);
  camera_get_position(cam_pos);
  vec_from_renderer(*(undefined4 *)(ship + 0xc4), ship_pos);
  diff[0] = ship_pos[0] - cam_pos[0];
  diff[1] = cam_pos[2] - ship_pos[2];
  diff[2] = ship_pos[1] - cam_pos[1];
  if (diff[0] == 0.0 && diff[1] == 0.0 && diff[2] == 0.0) {
    diff[1] = 1.0f;
  }
  mat = (undefined *)(camera_matrix());
  matrix_from_dir(diff, mat);
  matrix_to_euler(mat, &g_Camera_211344->field_0x4, &g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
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
  undefined4 local_38;
  undefined4 local_34;
  undefined4 local_30;
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  undefined *local_20;
  int *local_1c;
  
  local_1c = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  camera_frame_all_ships();
  camera_set_position(&g_Camera_211344->field_0x1c);
  *local_1c = 1;
  local_2c = 0;
  local_28 = 0x3f800000;
  local_24 = 0;
  local_38 = 0;
  local_34 = 0;
  local_30 = 0xbf800000;
  local_20 = (undefined *)(camera_matrix());
  matrix_from_dir_up(&local_2c,&local_38,local_20);
  matrix_to_euler(local_20,&g_Camera_211344->field_0x4,&g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4,*(undefined4 *)&g_Camera_211344->field_0x8 ,*(undefined4 *)&g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  return *local_1c == 0;
}

/** @brief Camera mode: fly-in approach camera that zooms toward the active ship over 300 frames.
 *  @note [asm] DOS VA 0x907ae, 722 bytes. */
char camera_mode_fly_in(void)
{
  int ship;
  undefined *mat;
  float dist;
  int *state;
  float diff[3];
  float step_len;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  state = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  if (*state == 0) {
    *state = 1;
    g_camera_dist_valid = 0;
    camera_frame_all_ships();
    *(float *)&g_camera_distance = vec_distance((float *)&g_Camera_211344->field_0x1c, (float *)(ship + 300));
  }
  dist = vec_distance((float *)&g_Camera_211344->field_0x1c, (float *)(ship + 300));
  if (dist > (*(float *)&g_camera_distance) || dist < (*(double *)&g_camera_dist_lower)) {
    *state = 0;
    camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0x10);
    return *state == 0;
  }
  *(float *)&g_camera_distance = dist;
  camera_set_position(&g_Camera_211344->field_0x1c);
  diff[0] = *(float *)(ship + 300) - *(float *)&g_Camera_211344->field_0x1c;
  diff[1] = *(float *)&g_Camera_211344->field_0x24 - *(float *)(ship + 0x134);
  diff[2] = *(float *)(ship + 0x130) - *(float *)&g_Camera_211344->field_0x20;
  if (0.0 == diff[0] && 0.0 == diff[1] && 0.0 == diff[2]) {
    diff[1] = 1.0f;
  }
  mat = (undefined *)(camera_matrix());
  matrix_from_dir(diff, mat);
  matrix_to_euler(mat, &g_Camera_211344->field_0x4, &g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  g_camera_dist_valid++;
  if ((int)g_camera_dist_valid < 300) {
    step_len = vec_length(diff);
    if ((int)g_camera_dist_valid > 0xc8) {
      step_len *= *(float *)&g_camera_scale_a;
    }
    else if ((int)g_camera_dist_valid > 0x64) {
      step_len *= *(float *)&g_camera_scale_b;
    }
    else {
      step_len *= *(float *)&g_camera_scale_c;
    }
    vec_from_angles(diff, step_len, *(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8);
    *(float *)&g_Camera_211344->field_0x1c += diff[0];
    *(float *)&g_Camera_211344->field_0x20 += diff[1];
    *(float *)&g_Camera_211344->field_0x24 += diff[2];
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
  int ship;
  int *state;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  state = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  if (*state == 0) {
    g_camera_state_a = 0;
    *state = 1;
    *(float *)&g_camera_scaled_radius_a = (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c);
    g_camera_state_b = 0;
  } else {
    g_camera_state_b += 0x100;
    g_camera_state_a++;
    if ((int)g_camera_state_a >= 0x3f) {
      *state = 0;
    }
  }
  camera_place_vertical(ship, g_camera_state_b, (*(float *)&g_camera_scaled_radius_a), '\0');
  return *state == 0;
}

/** @brief Camera mode: 360-degree horizontal yaw orbit around the active ship.
 *  @note [asm] DOS VA 0x90b67, 228 bytes. */
char camera_mode_yaw_orbit(void)
{
  int ship;
  int *state;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  *(uint *)(ship + 0x150) &= 0x3fff;
  *(uint *)(ship + 0x154) &= 0x3fff;
  *(uint *)(ship + 0x158) &= 0x3fff;
  state = (int *)(*(int *)&g_Camera_211344->field_0x28 + 0x14);
  if (*state == 0) {
    g_camera_state_c = 0;
    *state = 1;
    *(float *)&g_camera_scaled_radius_b = (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c);
    g_camera_state_d = 0;
  } else {
    g_camera_state_d += 0x100;
    g_camera_state_c++;
    if ((int)g_camera_state_c >= 0x3f) {
      *state = 0;
    }
  }
  camera_place_horizontal(ship, g_camera_state_d, (*(float *)&g_camera_scaled_radius_b));
  return *state == 0;
}

/** @brief Camera mode: user-controlled yaw orbit camera at g_camera_time_accum around the active ship.
 *  @note [asm] DOS VA 0x90c4b, 76 bytes. */
char camera_mode_user_orbit(void)
{
  int ship;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  camera_place_horizontal(ship, g_camera_time_accum, (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c));
  return 0;
}

/** @brief Positions the camera along a ship's yaw-rotated horizontal plane at the given distance.
 *  @note [asm] DOS VA 0x90c97, 456 bytes. */
void camera_place_horizontal(int ship, uint angle, float dist)
{
  undefined1 yaw_mat[48];
  undefined1 ship_mat[48];
  undefined *mat;
  float in_vec[3];
  float offset[3];
  undefined1 fwd_vec[12];
  undefined1 up_vec[12];

  angle &= 0x3fff;
  euler_to_matrix(angle, 0xfffffe90, 0, yaw_mat);
  euler_to_matrix(*(undefined4 *)(ship + 0x150), *(undefined4 *)(ship + 0x154), *(undefined4 *)(ship + 0x158), ship_mat);
  mat = (undefined *)(camera_matrix());
  mat_mul(mat, yaw_mat, ship_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = -dist;
  vec_mul_matrix(offset, in_vec, mat);
  *(float *)&g_Camera_211344->field_0x1c = *(float *)(ship + 300) + offset[0];
  *(float *)&g_Camera_211344->field_0x20 = *(float *)(ship + 0x130) + offset[2];
  *(float *)&g_Camera_211344->field_0x24 = *(float *)(ship + 0x134) - offset[1];
  camera_set_position(&g_Camera_211344->field_0x1c);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = 1.0f;
  vec_mul_matrix(fwd_vec, in_vec, mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 1.0f;
  in_vec[2] = 0.0f;
  vec_mul_matrix(up_vec, in_vec, mat);
  matrix_from_dir_up(fwd_vec, up_vec, mat);
  matrix_to_euler(mat, &g_Camera_211344->field_0x4, &g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
}

/** @brief Commits the current camera position and orientation without modifying them.
 *  @note [asm] DOS VA 0x90e5f, 75 bytes. */
char camera_mode_hold(void)
{
  camera_set_position(&g_Camera_211344->field_0x1c);
  camera_set_angles(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
  return 0;
}

/** @brief Camera mode: over-the-shoulder view from the active ship looking toward its target ship.
 *  @note [asm] DOS VA 0x90eaa, 565 bytes. */
char camera_mode_over_shoulder(void)
{
  float target_pos[3];
  float in_vec[3];
  float diff[3];
  undefined1 rot_mat[48];
  float offset[3];
  float ship_pos[3];
  undefined *mat;
  float dist;
  int ship;

  ship = *(int *)(*(int *)&g_Camera_211344->field_0x28 + 4);
  if (ship == 0 || *(int *)(ship + 0x548) == 0) {
    return 1;
  }
  if (ship == *(int *)(ship + 0x548)) {
    return 1;
  }
  if (*(int *)(*(int *)(ship + 0x548) + 0x110) == 0x4000) {
    return 1;
  }
  if (*(int *)(ship + 0x110) == 0x4000) {
    return 1;
  }
  dist = (*(float *)&g_camera_radius_scale) * *(float *)(ship + 0x2c);
  memcpy(ship_pos, (void *)(ship + 300), 0xc);
  memcpy(target_pos, (void *)(*(int *)(ship + 0x548) + 300), 0xc);
  diff[0] = target_pos[0] - ship_pos[0];
  diff[1] = ship_pos[2] - target_pos[2];
  diff[2] = target_pos[1] - ship_pos[1];
  if (diff[0] == 0.0 && diff[1] == 0.0 && diff[2] == 0.0) {
    diff[1] = 1.0f;
  }
  mat = (undefined *)(camera_matrix());
  matrix_from_dir(diff, mat);
  matrix_to_euler(mat, &g_Camera_211344->field_0x4, &g_Camera_211344->field_0x8, &g_Camera_211344->field_0xc);
  camera_set_angles_only(*(undefined4 *)&g_Camera_211344->field_0x4, *(int *)&g_Camera_211344->field_0x8 + 0x170, *(undefined4 *)&g_Camera_211344->field_0xc);
  *(uint *)&g_Camera_211344->field_0x4 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0x8 &= 0x3fff;
  *(uint *)&g_Camera_211344->field_0xc &= 0x3fff;
  euler_to_matrix(*(undefined4 *)&g_Camera_211344->field_0x4, *(int *)&g_Camera_211344->field_0x8 - 0x170, *(undefined4 *)&g_Camera_211344->field_0xc, rot_mat);
  in_vec[0] = 0.0f;
  in_vec[1] = 0.0f;
  in_vec[2] = -dist;
  vec_mul_matrix(offset, in_vec, rot_mat);
  *(float *)&g_Camera_211344->field_0x1c = ship_pos[0] + offset[0];
  *(float *)&g_Camera_211344->field_0x20 = ship_pos[1] + offset[2];
  *(float *)&g_Camera_211344->field_0x24 = ship_pos[2] - offset[1];
  camera_set_position(&g_Camera_211344->field_0x1c);
  return 0;
}

/** @brief Commits the current static camera transform (slot 1).
 *  @note [asm] DOS VA 0x910df, 75 bytes. */
char camera_mode_static_a(void)
{
  camera_set_position(&g_Camera_211344->field_0x1c);
  camera_set_angles(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
  return 0;
}

/** @brief Commits the current static camera transform (slot 2).
 *  @note [asm] DOS VA 0x9112a, 75 bytes. */
char camera_mode_static_b(void)
{
  camera_set_position(&g_Camera_211344->field_0x1c);
  camera_set_angles(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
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
  int ship;
  uint idx;

  if (*(uint *)g_Combat_211380 > 1) {
    ship = *(int *)&g_Combat_211380->field_0x10;
    max_x = min_x = *(float *)(ship + 300);
    max_y = min_y = *(float *)(ship + 0x130);
    max_z = min_z = *(float *)(ship + 0x134);
    for (idx = 1; idx < *(uint *)g_Combat_211380; idx++) {
      ship = *(int *)(&g_Combat_211380->field_0x10 + idx * 4);
      x = *(float *)(ship + 300);
      y = *(float *)(ship + 0x130);
      z = *(float *)(ship + 0x134);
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
    x = (max_x - min_x) * (*(float *)&g_camera_blend_a);
    y = (max_y - min_y) * (*(float *)&g_camera_blend_a);
    if (x > y) {
      z = x;
    } else {
      z = y;
    }
    z *= (*(float *)&g_camera_blend_b);
    *(float *)&g_Camera_211344->field_0x1c = x + min_x;
    *(float *)&g_Camera_211344->field_0x20 = y + min_y;
    *(float *)&g_Camera_211344->field_0x24 = z + max_z;
  } else {
    ship = *(int *)&g_Combat_211380->field_0xc;
    *(float *)&g_Camera_211344->field_0x1c = *(float *)(ship + 300);
    *(float *)&g_Camera_211344->field_0x20 = *(float *)(ship + 0x130);
    *(float *)&g_Camera_211344->field_0x24 =
        *(float *)(*(int *)&g_Combat_211380->field_0xc + 0x2c) * (*(float *)&g_camera_blend_c) +
        *(float *)(ship + 0x134);
  }
}

/** @brief Binds the scanner panel display to a scanned combat ship and plays its faction cue.
 *  @note [asm] DOS VA 0x91368, 1032 bytes. */
void camera_bind_scanner_ship(int ship)
{
  int eng;
  int gfx_tbl;

  eng = 0;
  if (g_scanner_ship_b == 0) {
    g_scanner_ship_b = *(int *)(g_space_env_ptr + 0x98);
  }
  if (g_scanner_ship_a == 0) {
    g_scanner_ship_a = *(int *)(g_space_env_ptr + 0x98) + 0x68;
  }
  gfx_tbl = *(int *)(g_space_env_ptr + 0xc);
  *(undefined4 *)(g_scanner_ship_a + 0x38) = *(undefined4 *)&g_Combat_211380->field_0xc;
  *(undefined4 *)(g_scanner_ship_a + 0x30) = *(undefined4 *)(gfx_tbl + 0x17c);
  *(undefined4 *)(g_scanner_ship_a + 0x34) = *(undefined4 *)(gfx_tbl + 0x180);
  if (ship != 0 && !texture_ship_is_cloaked(ship)) {
    eng = *(int *)(ship + 0x564);
    if (g_scanner_ship_b != 0 && eng != 0) {
      *(int *)(g_scanner_ship_b + 0x38) = ship;
      *(int *)&g_Combat_211380->field_0x4 = ship;
      *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x548) = ship;
      switch (*(byte *)(ship + 0x18)) {
      case 0:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x15c);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x160);
        audio_speaker_stop(7);
        if (g_ship_explosion_active) {
          sound_cue_queue(0x41, 0);
        } else {
          sound_cue_queue(0x46, 0);
        }
        break;
      case 1:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x154);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x158);
        audio_speaker_stop(7);
        sound_cue_queue(0x45, 0);
        break;
      case 3:
      case 9:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x16c);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x170);
        audio_speaker_stop(7);
        sound_cue_queue(0x44, 0);
        break;
      case 5:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x174);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x178);
        audio_speaker_stop(7);
        sound_cue_queue(0x42, 0);
        break;
      case 4:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x164);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x168);
        audio_speaker_stop(7);
        if (g_ship_explosion_active) {
          sound_cue_queue(0x40, 0);
        } else {
          sound_cue_queue(0x46, 0);
        }
        break;
      case 2:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x17c);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x180);
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      case 6:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 400);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x194);
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      case 7:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x154);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x158);
        audio_speaker_stop(7);
        sound_cue_queue(0x43, 0);
        break;
      case 8:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = *(undefined4 *)(gfx_tbl + 0x188);
        *(undefined4 *)(g_scanner_ship_b + 0x34) = *(undefined4 *)(gfx_tbl + 0x18c);
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      default:
        *(undefined4 *)(g_scanner_ship_b + 0x30) = 0;
        *(undefined4 *)(g_scanner_ship_b + 0x34) = 0;
        audio_speaker_stop(7);
        sound_cue_queue(0x46, 0);
        break;
      }
      if (g_space_init_mode == 5 && g_ui_mode == 7) {
        awayteam_draw_image_pair(g_scanner_ship_b);
      }
    }
  }
}

/** @brief Maps a ship's engineering unit pointers into a scanner display struct by ship class.
 *  @note [asm] DOS VA 0x91770, 281 bytes. */
void camera_map_scanner_units(int out_ptrs, int units_base, uint ship_class)
{
  switch (ship_class) {
  case 2:
    *(int *)(out_ptrs + 0x24) = units_base + 0x1074;
    *(int *)(out_ptrs + 0x14) = units_base + 0x11ac;
    *(int *)(out_ptrs + 0x28) = units_base + 0x888;
    *(int *)(out_ptrs + 0x1c) = units_base + 0x924;
    *(int *)(out_ptrs + 0x20) = units_base + 0xb94;
    *(int *)(out_ptrs + 0x18) = units_base + 0xc30;
    *(int *)(out_ptrs + 0x10) = units_base + 0x14b8;
    break;
  case 0:
  case 1:
  case 3:
  case 9:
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
void camera_target_system_gauges(undefined4 param_1,int param_2)

{
  int ids[8];
  
  ids[0] = 0x1d;
  ids[1] = 0x1e;
  ids[2] = 0x1f;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x28);
  ids[0] = 0x1b;
  ids[1] = 0x1c;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x48);
  ids[0] = 0xd;
  ids[1] = 0xf;
  ids[2] = 0x11;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x50);
  ids[0] = 0xe;
  ids[1] = 0x10;
  ids[2] = 0x12;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x38);
  ids[0] = 0x20;
  ids[1] = 0x21;
  ids[2] = 0x22;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x20);
  ids[0] = 0x13;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x40);
  ids[0] = 0x14;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x30);
  ids[0] = 0;
  ids[1] = 1;
  ids[2] = 5;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x18);
  ids[0] = 6;
  ids[1] = 7;
  ids[2] = 3;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x10);
  ids[0] = 6;
  ids[1] = 0;
  ids[3] = 4;
  ids[4] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 8);
  ids[0] = 7;
  ids[1] = 1;
  ids[2] = 2;
  ids[4] = -1;
  camera_unit_group_gauge(param_1,ids,param_2);
  return;
}

/** As camera_target_system_gauges, with the shorter group lists of the other scanner display (param 1).
 *  @note DOS VA 0x91aa7 [asm]. */
void camera_own_system_gauges(undefined4 param_1,int param_2)

{
  int ids[5];
  
  ids[0] = 0x10;
  ids[1] = 0x12;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x28);
  ids[0] = 0xf;
  ids[1] = 0x13;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x48);
  ids[0] = 8;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x50);
  ids[0] = 9;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x38);
  ids[0] = 0x11;
  ids[1] = 0x12;
  ids[2] = 0x13;
  ids[3] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x20);
  ids[0] = 10;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x40);
  ids[0] = 0xb;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x30);
  ids[0] = 0;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x18);
  ids[0] = 5;
  ids[1] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 0x10);
  ids[0] = 4;
  ids[1] = 3;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2 + 8);
  ids[0] = 1;
  ids[1] = 2;
  ids[2] = -1;
  camera_unit_group_gauge(param_1,ids,param_2);
  return;
}

/** @brief Clears both ships shown on the scanner.
 *  @note DOS VA 0x91c78, 127 bytes. */
void camera_clear_scanner_ships(void)

{
  if (g_scanner_ship_b != 0) {
    *(undefined4 *)(g_scanner_ship_b + 0x38) = 0;
    *(undefined4 *)(g_scanner_ship_b + 0x30) = 0;
    *(undefined4 *)(g_scanner_ship_b + 0x34) = 0;
  }
  if (g_scanner_ship_a != 0) {
    *(undefined4 *)(g_scanner_ship_a + 0x38) = 0;
    *(undefined4 *)(g_scanner_ship_a + 0x30) = 0;
    *(undefined4 *)(g_scanner_ship_a + 0x34) = 0;
  }
  g_scanner_ship_b = 0;
  g_scanner_ship_a = 0;
  return;
}

/** @brief For a -1 ended list of engineering unit indices (0x9c-byte records at units): the lowest level/max and the
 *  highest damage/damage-max, clamped to 0..1, written to out[0] and out[1].
 *  @note [asm] DOS VA 0x91cf7, 452 bytes. */
void camera_unit_group_gauge(int units, int ids, float *out)
{
  float max_dmg;
  float min_lvl;
  int idx;

  max_dmg = 0.0f;
  min_lvl = 1.0f;
  idx = 0;
  do {
    min_lvl = ((float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x30) / (float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x38) > min_lvl)
        ? min_lvl
        : (float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x30) / (float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x38);
    max_dmg = (max_dmg > (float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x60) / (float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x70))
        ? max_dmg
        : (float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x60) / (float)*(int *)(*(int *)(idx * 4 + ids) * 0x9c + units + 0x70);
    ++idx;
  } while (*(int *)(idx * 4 + ids) != -1);
  min_lvl = (min_lvl > 0.0) ? min_lvl : 0.0;
  max_dmg = (max_dmg > 0.0) ? max_dmg : 0.0;
  *out = (min_lvl < 1.0) ? min_lvl : 1.0;
  out[1] = (max_dmg < 1.0) ? max_dmg : 1.0;
}
