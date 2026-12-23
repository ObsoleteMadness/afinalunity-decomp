/** @file flight.cpp
 *  @brief Unified module space/flight.cpp (merged from flight_near.cpp in DOS address order).
 */


#include "minmax.h"
#include "codes.h"
#include "geoload.h"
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
#include "anim.h"
#include "audio.h"
#include "camera.h"
#include "cpputils.h"
#include "diff.h"
#include "flight.h"
#include "fvfaudio.h"
#include "gl.h"
#include "lowlevel.h"
#include "math3d.h"
#include "movie.h"
#include "newwins.h"
#include "resmgr.h"
#include "scanner.h"
#include "sounds.h"
#include "units.h"
#include "util.h"
#include "draft_compat.h"
#include "sprite.h"
#include "cues.h"
#define ESCAPE_DISTANCE 110000.0f        /**< farther than this from every enemy the battle is over */
#define COLLISION_RANGE 8000.0           /**< ships farther apart are not on a collision course */
#define WARP_LEAST_PERCENT 25            /**< reactors and engines need this much to go to warp, */
#define WARP_LEAST_NACELLE 200           /**< and each nacelle this power */
#define WARP_BLAME_PERCENT 50            /**< a failed attempt names the ones below this */
/** The history of the four steering channels: four samples, the newest first, each with the smoothed and the raw values. */
#define SAMPLE_FLOATS 8
#define SMOOTH(age, channel) history[(age) * SAMPLE_FLOATS + (channel)]
#define RAW(age, channel) history[(age) * SAMPLE_FLOATS + 4 + (channel)]

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Flag latched by flight_combined_reactor_output (also tested there). Note: this function mixes movie, palette and window code that has little to do with reactor output. [inf] (DOS 0x20fb74) */
extern int g_flight_cheat_menu_active;  /**< DOS 0x20fb74 */

/** Flag cleared by flight_combined_reactor_output. [inf] (DOS 0x20fb78) */
extern int g_flight_cheat_menu_deadline;  /**< DOS 0x20fb78 */

/** Dword whose top byte bounds the random movie pick (+0x15) in flight_combined_reactor_output. [inf] (DOS 0x159eb9) */
extern signed char g_departure_movie;  /**< DOS 0x159ebc: how many of the warp movies have been shown; up to 5 */

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern char g_space_resume_requested;  /**< DOS 0x210d54 */

typedef struct FlightShipPos {
  char pad[0x12c];
  float pos[3];
} FlightShipPos;

typedef struct FlightCombat {
  unsigned int count;
  int pad[3];
  FlightShipPos *ships[16];
} FlightCombat;

void vec_from_angles(Vec3f *out, float dist, int yaw, int pitch);

/** @brief Smooths a ship control/speed value over a 3-sample history and clamps it.
 *  @note [asm] DOS VA 0x8dbbf, 246 bytes. */
unsigned char flight_smooth_value(float *history, float maxSpeed, float target)
{
  unsigned char changed = 0;
  float avg;

  avg = SMOOTH(0, 0) + SMOOTH(0, 1) + SMOOTH(0, 2) + target + target;
  memmove(history + 1, history, 2 * sizeof(float));
  avg /= 5.0;
  if (((avg - SMOOTH(0, 0) > 0.0f) ? (avg - SMOOTH(0, 0)) : -(avg - SMOOTH(0, 0))) > 20.0f) {
    changed = 1;
  }
  if (target < 0.0f) {
    SMOOTH(0, 0) = MAX(-maxSpeed, avg);
  }
  else {
    SMOOTH(0, 0) = MIN(maxSpeed, avg);
  }
  return changed;
}

/** @brief Updates engine power draw from current speed ratio for Enterprise or other ships.
 *  @note [asm] DOS VA 0x8dcb5, 207 bytes. */
void flight_update_engine_draw(CombatShip *ship)
{
  EngineeringUnit *sysTable;
  float speedRatio;

  speedRatio = ship->motion.speed / ship->motion.default_speed;
  sysTable = ship->systems->units;
  if (ship->ship_class == SHIP_ENTERPRISE) {
    sysTable[ENT_MAIN_IMPULSE].drain_rate = (int)((sysTable[ENT_MAIN_IMPULSE].max_power * 0.025) * speedRatio);
    sysTable[ENT_PORT_IMPULSE].drain_rate = (int)((sysTable[ENT_PORT_IMPULSE].max_power * 0.025) * speedRatio);
    sysTable[ENT_STARBOARD_IMPULSE].drain_rate = (int)((sysTable[ENT_STARBOARD_IMPULSE].max_power * 0.025) * speedRatio);
  }
  else {
    sysTable[SHIP_IMPULSE].drain_rate = (int)((sysTable[SHIP_IMPULSE].max_power * 0.025) * speedRatio);
  }
}

/** @brief Recomputes a ship's effective maximum speed from engine and reactor output.
 *  @note [asm] DOS VA 0x8dd84, 705 bytes. */
void flight_update_max_speed(CombatShip *ship)
{
  ShipPower *powerTable;
  EngineeringUnit *sysTable;
  float engine1;
  float engine2;
  float engine3;
  float reactor1;
  float reactor2;
  float scale;

  sysTable = ship->systems->units;
  powerTable = &ship->systems->power;
  if (ship->ship_class == SHIP_ENTERPRISE) {
    engine1 = (sysTable[ENT_MAIN_IMPULSE].power / (float)sysTable[ENT_MAIN_IMPULSE].max_power) * 0.5;
    engine2 = (sysTable[ENT_PORT_IMPULSE].power / (float)sysTable[ENT_PORT_IMPULSE].max_power) * 0.25;
    engine3 = (sysTable[ENT_STARBOARD_IMPULSE].power / (float)sysTable[ENT_STARBOARD_IMPULSE].max_power) * 0.25;
    reactor1 = (sysTable[ENT_FUSION_REACTOR].power / (float)sysTable[ENT_FUSION_REACTOR].max_power) * 0.25;
    reactor1 += 0.65f;
    reactor1 *= powerTable->reactors[0].override_level / 100.0;
    reactor2 = (sysTable[ENT_WARP_CORE].power / (float)sysTable[ENT_WARP_CORE].max_power) * 0.1;
    reactor2 *= powerTable->reactors[1].override_level / 100.0;
    scale = ((engine1 + engine2 + engine3) * 1.2) * (reactor1 + reactor2);
    scale = MIN(scale, 1.0);
    if (!scale && (engine1 + engine2 + engine3) > 0.0f) {
      scale = 0.15f;
    }
    ship->motion.max_speed = scale * ship->motion.default_speed;
  }
  else {
    engine1 = (sysTable[SHIP_IMPULSE].power / (float)sysTable[SHIP_IMPULSE].max_power) * 0.85;
    engine2 = (sysTable[SHIP_WARP].power / (float)sysTable[SHIP_WARP].max_power) * 0.15;
    reactor1 = (sysTable[SHIP_FUSION_REACTOR].power / (float)sysTable[SHIP_FUSION_REACTOR].max_power) * 0.75;
    reactor1 *= powerTable->reactors[0].override_level / 100.0;
    reactor2 = (sysTable[SHIP_WARP_CORE].power / (float)sysTable[SHIP_WARP_CORE].max_power) * 0.25;
    reactor2 *= powerTable->reactors[1].override_level / 100.0;
    scale = ((engine1 + engine2) * 1.2) * (reactor1 + reactor2);
    scale = MIN(scale, 1.0);
    if (!scale && (engine1 + engine2) > 0.0f) {
      scale = 0.15f;
    }
    ship->motion.max_speed = scale * ship->motion.default_speed;
  }
}

#define FLIGHT_SIGN(x) ((x) > 0.0f ? 1 : ((x) < 0.0f ? -1 : 0))

/** @brief Applies damped 4-channel flight control smoothing over a 4-frame history buffer.
 *  @note [asm] DOS VA 0x8e045, 946 bytes. */
void flight_smooth_controls(float *history, float *ch0, float *ch1, float *ch2, float *ch3)
{
  float smooth0;
  float smooth1;
  float smooth2;
  float smooth3;
  float out0;
  float out1;
  float out2;
  float out3;
  float raw0;
  float raw1;
  float raw2;
  float raw3;

  if (FLIGHT_SIGN(*ch0) != FLIGHT_SIGN(RAW(0, 0))) {
    *ch0 = *ch0 * 0.25;
  }
  if (FLIGHT_SIGN(*ch1) != FLIGHT_SIGN(RAW(0, 1))) {
    *ch1 = *ch1 * 0.25;
  }
  if (FLIGHT_SIGN(*ch2) != FLIGHT_SIGN(RAW(0, 2))) {
    *ch2 = *ch2 * 0.25;
  }
  raw0 = RAW(0, 0) + RAW(1, 0) + RAW(2, 0) + RAW(3, 0) + *ch0;
  smooth0 = SMOOTH(0, 0) + SMOOTH(1, 0) + SMOOTH(2, 0) + SMOOTH(3, 0) + *ch0;
  raw1 = RAW(0, 1) + RAW(1, 1) + RAW(2, 1) + RAW(3, 1) + *ch1;
  smooth1 = SMOOTH(0, 1) + SMOOTH(1, 1) + SMOOTH(2, 1) + SMOOTH(3, 1) + *ch1;
  raw2 = RAW(0, 2) + RAW(1, 2) + RAW(2, 2) + RAW(3, 2) + *ch2;
  smooth2 = SMOOTH(0, 2) + SMOOTH(1, 2) + SMOOTH(2, 2) + SMOOTH(3, 2) + *ch2;
  raw3 = RAW(0, 3) + RAW(1, 3) + RAW(2, 3) + RAW(3, 3) + *ch3;
  smooth3 = SMOOTH(0, 3) + SMOOTH(1, 3) + SMOOTH(2, 3) + SMOOTH(3, 3) + *ch3;
  memmove(history + SAMPLE_FLOATS, history, 3 * SAMPLE_FLOATS * sizeof(float));
  out0 = (smooth0 + raw0) / 10.0;
  out0 = (out0 + SMOOTH(1, 0)) * 0.5;
  out1 = (smooth1 + raw1) / 10.0;
  out1 = (out1 + SMOOTH(1, 1)) * 0.5;
  out2 = (smooth2 + raw2) / 10.0;
  out2 = (out2 + SMOOTH(1, 2)) * 0.5;
  out3 = (smooth3 + raw3) / 10.0;
  out3 = (out3 + SMOOTH(1, 3)) * 0.5;
  RAW(0, 0) = *ch0;
  SMOOTH(0, 0) = out0;
  RAW(0, 1) = *ch1;
  SMOOTH(0, 1) = out1;
  RAW(0, 2) = *ch2;
  SMOOTH(0, 2) = out2;
  RAW(0, 3) = *ch3;
  SMOOTH(0, 3) = out3;
  *ch0 = out0;
  *ch1 = out1;
  *ch2 = out2;
  *ch3 = out3;
}

/** @brief Composes incremental yaw/pitch/roll deltas into a ship's orientation angles.
 *  @note Mac TrekGame.ppc: 0x13f7a4.
 *  @note [asm] DOS VA 0x8e3f7, 426 bytes. */
void flight_apply_rotation(ShipMotion *ship)
{
  float combinedMat[12];
  Vec3f rightVec = { 256.0f, 0.0f, 0.0f };
  Vec3f fwdVec = { 0.0f, 0.0f, 256.0f };
  float deltaMat[12];
  float curMat[12];

  if (ship->angle_deltas[0] == 0 && ship->angle_deltas[1] == 0 && ship->angle_deltas[2] == 0) {
    return;
  }
  {
    Vec3f rotFwd;
    Vec3f rotRight;

    euler_to_matrix(ship->angle_deltas[0], ship->angle_deltas[1], ship->angle_deltas[2], deltaMat);
    euler_to_matrix(ship->angles[0], ship->angles[1], ship->angles[2], curMat);
    mat_mul(combinedMat, deltaMat, curMat);
    vec_mul_matrix(&rotRight.x, &rightVec.x, combinedMat);
    vec_mul_matrix(&rotFwd.x, &fwdVec.x, combinedMat);
    fwdVec.x = rotFwd.x;
    fwdVec.z = rotFwd.z;
    fwdVec.y = 0.0f;
    ship->angles[0] = angle_atan2(rotFwd.x, rotFwd.z);
    ship->angles[1] = angle_atan2(-rotFwd.y, vec_length((float *)&fwdVec));
    euler_to_matrix_zxy(ship->angles[0], ship->angles[1], 0, combinedMat);
    vec_mul_matrix(&rightVec.x, &rotRight.x, combinedMat);
    ship->angles[2] = angle_atan2(rightVec.y, rightVec.x);
  }
}

#define FLIGHT_ABS(x) ((x) > 0.0f ? (x) : -(x))
#define FLIGHT_MAX(a, b) (MAX(a, b))

/** @brief Checks whether two ships are within collision/proximity thresholds.
 *  @note [asm] DOS VA 0x8e5a1, 800 bytes. */
bool flight_ships_too_close(CombatShip *ship1, CombatShip *ship2)
{
  Vec3f relVel;
  Vec3f next2;
  Vec3f pos2;
  Vec3f next1;
  Vec3f pos1;
  float threshold;
  float dist;

  if (ship2->destroyed != 0 || ((ship2->flags & SHIP_BLOWN_UP) ? 1 : 0)) {
    return 0;
  }
  dist = vec_distance(ship1->motion.position, ship2->motion.position);
  if (dist > COLLISION_RANGE) {
    return 0;
  }
  if (FLIGHT_ABS(ship1->motion.speed) < 2.0 && FLIGHT_ABS(ship2->motion.speed) < 2.0) {
    if (ship2->radius + ship1->radius < dist) {
      return 0;
    }
  }
  pos1 = *(Vec3f *)ship1->motion.position;
  next1 = *(Vec3f *)ship1->motion.position;
  pos2 = *(Vec3f *)ship2->motion.position;
  next2 = *(Vec3f *)ship2->motion.position;
  next1.x += ship1->motion.velocity[0];
  next1.y += ship1->motion.velocity[1];
  next1.z += ship1->motion.velocity[2];
  next2.x += ship2->motion.velocity[0];
  next2.y += ship2->motion.velocity[1];
  next2.z += ship2->motion.velocity[2];
  threshold = FLIGHT_MAX(vec_length(ship2->motion.velocity), vec_length(ship1->motion.velocity));
  threshold = threshold * 4.5;
  threshold += FLIGHT_MAX(ship2->radius, ship1->radius);
  if (camera_within_distance((float *)&pos1, (float *)&pos2, threshold)) {
    return 1;
  }
  if (camera_within_distance((float *)&next1, (float *)&next2, threshold)) {
    return 1;
  }
  relVel.x = ship1->motion.velocity[0] - ship2->motion.velocity[0];
  relVel.y = ship1->motion.velocity[1] - ship2->motion.velocity[1];
  relVel.z = ship1->motion.velocity[2] - ship2->motion.velocity[2];
  if (camera_within_distance((float *)&pos1, (float *)&pos2, vec_length((float *)&relVel) * 4.0)) {
    return 1;
  }
  return 0;
}

/** @brief Validates warp prerequisites and executes the warp jump sequence (or reports failure).
 *  @note [asm] DOS VA 0x8e8c1, 1639 bytes. */
void flight_combined_reactor_output(CombatShip *ship)
{
  int warpBlocked;
  char movieName[16];
  int reactorPct;
  int drivePct;
  int i;
  int endTime;
  int nacelle1;
  int nacelle2;
  int warpDist;
  unsigned char failed = 0;
  unsigned char isEnterprise = 0;
  unsigned char escapedAll = 1;
  Sprite *spr2 = 0;
  Sprite *spr1 = 0;
  Sprite *spr3 = 0;
  SHIPUNIT *shipData;
  ListNode *pal;

  if (ship->ship_class == SHIP_ENTERPRISE) {
    isEnterprise = 1;
  }
  shipData = ship->systems;
  if (ship->destroyed != 0) {
    failed = 1;
  }
  if (ship->flags & SHIP_DISABLED) {
    warpBlocked = 1;
  }
  else {
    warpBlocked = 0;
  }
  if (warpBlocked) {
    failed = 1;
  }
  if (isEnterprise) {
    reactorPct = ship_power_percent(shipData);
    if (reactorPct < WARP_LEAST_PERCENT) {
      failed = 1;
    }
    drivePct = ship_engines_percent(shipData);
    if (drivePct < WARP_LEAST_PERCENT) {
      failed = 1;
    }
  }
  else {
    reactorPct = shipData->reactor_power_percent();
    if (reactorPct < WARP_LEAST_PERCENT) {
      failed = 1;
    }
    drivePct = shipData->other_engines_percent();
    if (drivePct < WARP_LEAST_PERCENT) {
      failed = 1;
    }
  }
  nacelle1 = shipData->units[ENT_PORT_WARP].power;
  nacelle2 = shipData->units[ENT_STARBOARD_WARP].power;
  if (nacelle1 < WARP_LEAST_NACELLE || nacelle2 < WARP_LEAST_NACELLE) {
    failed = 1;
  }
  warpDist = nacelle1 * 30 + nacelle2 * 30 + drivePct * 100 + reactorPct * 300;
  if (failed) {
    if (g_flight_cheat_menu_active == 0) {
      if (isEnterprise) {
        audio_cue_schedule(CUE_SOUND_WARNING_C, SECONDS(1), 0);
        audio_cue_schedule(CUE_NOT_ENOUGH_POWER, SECONDS(2), 1);
        scanner_add_message(ship->slot, "Warp engage failed.");
        if (reactorPct < WARP_BLAME_PERCENT) {
          scanner_add_message(ship->slot, "Combined reactor output inadequate.");
        }
        if (drivePct < WARP_BLAME_PERCENT) {
          scanner_add_message(ship->slot, "Combined drive output inadequate.");
        }
      }
    }
    else {
      g_flight_cheat_menu_active = 0;
      g_flight_cheat_menu_deadline = 0;
    }
    return;
  }
  sound_cue_play(CUE_GET_US_OUT, 0);
  sounds_fade(FADE_OUT, FADE_SCREEN);
  cpputils_clear_screen(0);
  movie_filename_by_id(util_random_below(g_departure_movie - 1) + MOVIE_WARP_1, movieName);
  movie_play(movieName);
  cpputils_clear_screen(0);
  pal = (ListNode *)resmgr_load("STANDARD.PAL", resource_size_unused());
  memcpy(&g_palette[PALETTE_UPPER_HALF], pal, PALETTE_BYTES / 2);
  resmgr_free(pal);
  cpputils_show_palette();
  cpputils_show_picture("cheap.pic", PICTURE_PALETTE | PICTURE_RESET_PALETTE);
  screen_mark_dirty(WHOLE_SCREEN);
  spr1 = new("..\\space\\flight.cpp", 0x75c) Sprite("viewscan.spr", 0);
  spr1->set_layer(LAYER_CURSOR);
  spr1->show_sprite();
  spr2 = new("..\\space\\flight.cpp", 0x760) Sprite("viewscr.spr", 0);
  spr2->set_layer(LAYER_VIEWSCREEN);
  spr2->show_sprite();
  spr3 = new("..\\space\\flight.cpp", 0x764) Sprite("vwwarped.spr", 0);
  spr3->set_layer(LAYER_VIEWSCREEN);
  spr3->show_sprite();
  endTime = g_game_clock + SECONDS(3);
  do {
    newwins_run_window_events(&g_main_window, RUN_ONCE);
    screen_update_frame();
  } while (g_game_clock < endTime);
  delete spr3;
  delete spr2;
  delete spr1;
  if (g_combat_state->warp_marker != 0) {
    g_vmstate->teamLead = g_combat_state->warp_marker;
  }
  {
    Vec3f warpOffset;

    vec_from_angles(&warpOffset, warpDist + (warpDist >> 2), ship->motion.angles[0], ship->motion.angles[1]);
    ship->motion.position[0] += warpOffset.x;
    ship->motion.position[1] += warpOffset.y;
    ship->motion.position[2] += warpOffset.z;
    shipData->units[ENT_POWER_GRID].power = 0;
    shipData->units[ENT_WARP_CORE].power = 0;
    shipData->units[ENT_FUSION_REACTOR].power = 0;
    shipData->units[ENT_PORT_WARP].power = 0;
    shipData->units[ENT_STARBOARD_WARP].power = 0;
    cpputils_clear_screen(0);
    cpputils_show_picture("spc00a.pic", PICTURE_PALETTE | PICTURE_RESET_PALETTE | PICTURE_KEEP_SCREEN);
    screen_mark_dirty(WHOLE_SCREEN);
    g_viewscr_trigger_arg = -1;
    g_space_redraw = 1;
    if (g_combat_state->ship_count > 1) {
      for (i = 1; i < g_combat_state->ship_count; i++) {
        float dist = vec_distance(((FlightCombat *)g_combat_state)->ships[i]->pos, ((FlightCombat *)g_combat_state)->ships[0]->pos);
        if (dist < ESCAPE_DISTANCE) {
          escapedAll = 0;
        }
      }
    }
    if (escapedAll) {
      g_space_resume_requested = 0;
      anim_tactical_ai_disable();
    }
  }
}
