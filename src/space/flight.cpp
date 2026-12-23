/** @file flight.cpp
 *  @brief Unified module space/flight.cpp (merged from flight_near.cpp in DOS address order).
 */


#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_flight_smooth_value
#define NOPROTO_flight_smooth_controls
#define NOPROTO_camera_within_distance
#define NOPROTO_sound_cue_play
#include "protos_loose.h"
#include "draft_compat.h"
#include "sprite.h"

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern byte g_main_window;  /**< DOS 0x18aa44 */

/** Upper 128 colours of g_palette (g_palette + 0x180). [asm] (DOS 0x20f868) */
extern int g_palette_upper_half;  /**< DOS 0x20f868 */

/** Flag latched by flight_combined_reactor_output (also tested there). Note: this function mixes movie, palette and window code that has little to do with reactor output. [inf] (DOS 0x20fb74) */
extern int g_flight_cheat_menu_active;  /**< DOS 0x20fb74 */

/** Flag cleared by flight_combined_reactor_output. [inf] (DOS 0x20fb78) */
extern int g_flight_cheat_menu_deadline;  /**< DOS 0x20fb78 */

/** Dword whose top byte bounds the random movie pick (+0x15) in flight_combined_reactor_output. [inf] (DOS 0x159eb9) */
extern int g_movie_pick_range;  /**< DOS 0x159eb9 */

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern byte g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern byte g_space_resume_requested;  /**< DOS 0x210d54 */
typedef struct FlightVec3 {
  float x;
  float y;
  float z;
} FlightVec3;

typedef struct FlightMat34 {
  float m[12];
} FlightMat34;

typedef struct FlightShipPos {
  char pad[0x12c];
  float pos[3];
} FlightShipPos;

typedef struct FlightCombat {
  unsigned int count;
  int pad[3];
  FlightShipPos *ships[16];
} FlightCombat;

int angle_atan2(float y, float x);
void vec_from_angles(FlightVec3 *out, float dist, int yaw, int pitch);
float vec_distance(float *a, float *b);
float vec_length(void *vec);
extern "C" void euler_to_matrix(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void euler_to_matrix_zxy(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void vec_mul_matrix(float *out, float *v, float *m);
extern "C" void mat_mul(float *out, float *a, float *b);
void sound_cue_play(int cue, unsigned char flags);
unsigned char camera_within_distance(void *p1, void *p2, float radius);
unsigned char flight_smooth_value(float *history, float maxSpeed, float target);
void flight_smooth_controls(float *yawOut, float *pitchOut, float *rollOut, float *distOut, float *dirOut);

/** @brief Smooths a ship control/speed value over a 3-sample history and clamps it.
 *  @note [asm] DOS VA 0x8dbbf, 246 bytes. */
unsigned char flight_smooth_value(float *history, float maxSpeed, float target)
{
  unsigned char changed = 0;
  float avg;

  avg = history[0] + history[1] + history[2] + target + target;
  memmove(history + 1, history, 8);
  avg /= 5.0;
  if (((avg - history[0] > 0.0f) ? (avg - history[0]) : -(avg - history[0])) > 20.0f) {
    changed = 1;
  }
  if (target < 0.0f) {
    history[0] = (-maxSpeed > avg) ? -maxSpeed : avg;
  }
  else {
    history[0] = (maxSpeed < avg) ? maxSpeed : avg;
  }
  return changed;
}

/** @brief Updates engine power draw from current speed ratio for Enterprise or other ships.
 *  @note [asm] DOS VA 0x8dcb5, 207 bytes. */
void flight_update_engine_draw(CombatShip *ship)
{
  EngineeringUnit *sysTable;
  float speedRatio;

  speedRatio = ship->speed / ship->default_speed;
  sysTable = ship->systems->units;
  if (ship->ship_class == SHIP_ENTERPRISE) {
    sysTable[29].drain_rate = (int)((sysTable[29].max_power * 0.025) * speedRatio);
    sysTable[30].drain_rate = (int)((sysTable[30].max_power * 0.025) * speedRatio);
    sysTable[31].drain_rate = (int)((sysTable[31].max_power * 0.025) * speedRatio);
  }
  else {
    sysTable[16].drain_rate = (int)((sysTable[16].max_power * 0.025) * speedRatio);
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
    engine1 = (sysTable[29].power / (float)sysTable[29].max_power) * 0.5;
    engine2 = (sysTable[30].power / (float)sysTable[30].max_power) * 0.25;
    engine3 = (sysTable[31].power / (float)sysTable[31].max_power) * 0.25;
    reactor1 = (sysTable[33].power / (float)sysTable[33].max_power) * 0.25;
    reactor1 += 0.65f;
    reactor1 *= powerTable->reactors[0].override_level / 100.0;
    reactor2 = (sysTable[34].power / (float)sysTable[34].max_power) * 0.1;
    reactor2 *= powerTable->reactors[1].override_level / 100.0;
    scale = ((engine1 + engine2 + engine3) * 1.2) * (reactor1 + reactor2);
    scale = (scale < 1.0) ? scale : 1.0;
    if (!scale && (engine1 + engine2 + engine3) > 0.0f) {
      scale = 0.15f;
    }
    ship->max_speed = scale * ship->default_speed;
  }
  else {
    engine1 = (sysTable[16].power / (float)sysTable[16].max_power) * 0.85;
    engine2 = (sysTable[15].power / (float)sysTable[15].max_power) * 0.15;
    reactor1 = (sysTable[18].power / (float)sysTable[18].max_power) * 0.75;
    reactor1 *= powerTable->reactors[0].override_level / 100.0;
    reactor2 = (sysTable[19].power / (float)sysTable[19].max_power) * 0.25;
    reactor2 *= powerTable->reactors[1].override_level / 100.0;
    scale = ((engine1 + engine2) * 1.2) * (reactor1 + reactor2);
    scale = (scale < 1.0) ? scale : 1.0;
    if (!scale && (engine1 + engine2) > 0.0f) {
      scale = 0.15f;
    }
    ship->max_speed = scale * ship->default_speed;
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

  if (FLIGHT_SIGN(*ch0) != FLIGHT_SIGN(history[4])) {
    *ch0 = *ch0 * 0.25;
  }
  if (FLIGHT_SIGN(*ch1) != FLIGHT_SIGN(history[5])) {
    *ch1 = *ch1 * 0.25;
  }
  if (FLIGHT_SIGN(*ch2) != FLIGHT_SIGN(history[6])) {
    *ch2 = *ch2 * 0.25;
  }
  raw0 = history[4] + history[12] + history[20] + history[28] + *ch0;
  smooth0 = history[0] + history[8] + history[16] + history[24] + *ch0;
  raw1 = history[5] + history[13] + history[21] + history[29] + *ch1;
  smooth1 = history[1] + history[9] + history[17] + history[25] + *ch1;
  raw2 = history[6] + history[14] + history[22] + history[30] + *ch2;
  smooth2 = history[2] + history[10] + history[18] + history[26] + *ch2;
  raw3 = history[7] + history[15] + history[23] + history[31] + *ch3;
  smooth3 = history[3] + history[11] + history[19] + history[27] + *ch3;
  memmove(history + 8, history, 0x60);
  out0 = (smooth0 + raw0) / 10.0;
  out0 = (out0 + history[8]) * 0.5;
  out1 = (smooth1 + raw1) / 10.0;
  out1 = (out1 + history[9]) * 0.5;
  out2 = (smooth2 + raw2) / 10.0;
  out2 = (out2 + history[10]) * 0.5;
  out3 = (smooth3 + raw3) / 10.0;
  out3 = (out3 + history[11]) * 0.5;
  history[4] = *ch0;
  history[0] = out0;
  history[5] = *ch1;
  history[1] = out1;
  history[6] = *ch2;
  history[2] = out2;
  history[7] = *ch3;
  history[3] = out3;
  *ch0 = out0;
  *ch1 = out1;
  *ch2 = out2;
  *ch3 = out3;
}

/** @brief Composes incremental yaw/pitch/roll deltas into a ship's orientation angles.
 *  @note Mac TrekGame.ppc: 0x13f7a4.
 *  @note [asm] DOS VA 0x8e3f7, 426 bytes. */
void flight_apply_rotation(int ship)
{
  FlightMat34 combinedMat;
  FlightVec3 rightVec = { 256.0f, 0.0f, 0.0f };
  FlightVec3 fwdVec = { 0.0f, 0.0f, 256.0f };
  FlightMat34 deltaMat;
  FlightMat34 curMat;

  if (*(int *)(ship + 0x18) == 0 && *(int *)(ship + 0x1c) == 0 && *(int *)(ship + 0x20) == 0) {
    return;
  }
  {
    FlightVec3 rotFwd;
    FlightVec3 rotRight;

    euler_to_matrix(*(int *)(ship + 0x18), *(int *)(ship + 0x1c), *(int *)(ship + 0x20), (float *)&deltaMat);
    euler_to_matrix(*(int *)(ship + 0x24), *(int *)(ship + 0x28), *(int *)(ship + 0x2c), (float *)&curMat);
    mat_mul((float *)&combinedMat, (float *)&deltaMat, (float *)&curMat);
    vec_mul_matrix((float *)&rotRight, (float *)&rightVec, (float *)&combinedMat);
    vec_mul_matrix((float *)&rotFwd, (float *)&fwdVec, (float *)&combinedMat);
    fwdVec.x = rotFwd.x;
    fwdVec.z = rotFwd.z;
    fwdVec.y = 0.0f;
    *(int *)(ship + 0x24) = angle_atan2(rotFwd.x, rotFwd.z);
    *(int *)(ship + 0x28) = angle_atan2(-rotFwd.y, vec_length(&fwdVec));
    euler_to_matrix_zxy(*(int *)(ship + 0x24), *(int *)(ship + 0x28), 0, (float *)&combinedMat);
    vec_mul_matrix((float *)&rightVec, (float *)&rotRight, (float *)&combinedMat);
    *(int *)(ship + 0x2c) = angle_atan2(rightVec.y, rightVec.x);
  }
}

#define FLIGHT_ABS(x) ((x) > 0.0f ? (x) : -(x))
#define FLIGHT_MAX(a, b) ((a) > (b) ? (a) : (b))

/** @brief Checks whether two ships are within collision/proximity thresholds.
 *  @note [asm] DOS VA 0x8e5a1, 800 bytes. */
bool flight_ships_too_close(CombatShip *ship1, CombatShip *ship2)
{
  FlightVec3 relVel;
  FlightVec3 next2;
  FlightVec3 pos2;
  FlightVec3 next1;
  FlightVec3 pos1;
  float threshold;
  float dist;

  if (ship2->destroyed != 0 || ((ship2->flags & 0x80) ? 1 : 0)) {
    return 0;
  }
  dist = vec_distance(ship1->position, ship2->position);
  if (dist > 8000.0) {
    return 0;
  }
  if (FLIGHT_ABS(ship1->speed) < 2.0 && FLIGHT_ABS(ship2->speed) < 2.0) {
    if (ship2->radius + ship1->radius < dist) {
      return 0;
    }
  }
  pos1 = *(FlightVec3 *)ship1->position;
  next1 = *(FlightVec3 *)ship1->position;
  pos2 = *(FlightVec3 *)ship2->position;
  next2 = *(FlightVec3 *)ship2->position;
  next1.x += ship1->velocity[0];
  next1.y += ship1->velocity[1];
  next1.z += ship1->velocity[2];
  next2.x += ship2->velocity[0];
  next2.y += ship2->velocity[1];
  next2.z += ship2->velocity[2];
  threshold = FLIGHT_MAX(vec_length(ship2->velocity), vec_length(ship1->velocity));
  threshold = threshold * 4.5;
  threshold += FLIGHT_MAX(ship2->radius, ship1->radius);
  if (camera_within_distance(&pos1, &pos2, threshold)) {
    return 1;
  }
  if (camera_within_distance(&next1, &next2, threshold)) {
    return 1;
  }
  relVel.x = ship1->velocity[0] - ship2->velocity[0];
  relVel.y = ship1->velocity[1] - ship2->velocity[1];
  relVel.z = ship1->velocity[2] - ship2->velocity[2];
  if (camera_within_distance(&pos1, &pos2, vec_length(&relVel) * 4.0)) {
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
  Menu *pal;

  if (ship->ship_class == SHIP_ENTERPRISE) {
    isEnterprise = 1;
  }
  shipData = ship->systems;
  if (ship->destroyed != 0) {
    failed = 1;
  }
  if (ship->flags & 0x100000) {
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
    if (reactorPct < 25) {
      failed = 1;
    }
    drivePct = ship_engines_percent(shipData);
    if (drivePct < 25) {
      failed = 1;
    }
  }
  else {
    reactorPct = damage_reactor_power_percent(shipData);
    if (reactorPct < 25) {
      failed = 1;
    }
    drivePct = ship_units15_16_percent(shipData);
    if (drivePct < 25) {
      failed = 1;
    }
  }
  nacelle1 = shipData->units[27].power;
  nacelle2 = shipData->units[28].power;
  if (nacelle1 < 200 || nacelle2 < 200) {
    failed = 1;
  }
  warpDist = nacelle1 * 30 + nacelle2 * 30 + drivePct * 100 + reactorPct * 300;
  if (failed) {
    if (g_flight_cheat_menu_active == 0) {
      if (isEnterprise) {
        audio_cue_schedule(0x81, 0x123, 0);
        audio_cue_schedule(0x82, 0x246, 1);
        scanner_add_message(ship->slot, "Warp engage failed.");
        if (reactorPct < 50) {
          scanner_add_message(ship->slot, "Combined reactor output inadequate.");
        }
        if (drivePct < 50) {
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
  sound_cue_play(0x71, 0);
  sounds_fade(2, 2);
  cpputils_clear_screen(0);
  movie_filename_by_id(util_random_below(((int)g_movie_pick_range >> 0x18) - 1) + 0x15, movieName);
  movie_play((int)movieName);
  cpputils_clear_screen(0);
  pal = (Menu *)resmgr_load((int)("STANDARD.PAL"), (SCRIPT *)(resource_size_unused()));
  memcpy(&g_palette_upper_half, pal, 0x180);
  resmgr_free(pal);
  cpputils_show_palette();
  cpputils_show_picture("cheap.pic", 0x21);
  screen_mark_dirty(0, 0, 0x27f, 0x1df);
  spr1 = new("..\\space\\flight.cpp", 0x75c) Sprite("viewscan.spr", 0);
  newwins_set_layer((int)spr1, (int)0xfffff830);
  newwins_sprite_show((int)spr1);
  spr2 = new("..\\space\\flight.cpp", 0x760) Sprite("viewscr.spr", 0);
  newwins_set_layer((int)spr2, (int)0xfffffa24);
  newwins_sprite_show((int)spr2);
  spr3 = new("..\\space\\flight.cpp", 0x764) Sprite("vwwarped.spr", 0);
  newwins_set_layer((int)spr3, (int)0xfffffa24);
  newwins_sprite_show((int)spr3);
  endTime = g_game_clock + 0x369;
  do {
    newwins_run_window_events((int)&g_main_window, (int)0);
    screen_update_frame();
  } while ((int)g_game_clock < endTime);
  delete spr3;
  delete spr2;
  delete spr1;
  if (g_combat_state->warp_marker != 0) {
    g_vmstate->teamLead = g_combat_state->warp_marker;
  }
  {
    FlightVec3 warpOffset;

    vec_from_angles(&warpOffset, warpDist + (warpDist >> 2), ship->angles[0], ship->angles[1]);
    ship->position[0] += warpOffset.x;
    ship->position[1] += warpOffset.y;
    ship->position[2] += warpOffset.z;
    shipData->units[32].power = 0;
    shipData->units[34].power = 0;
    shipData->units[33].power = 0;
    shipData->units[27].power = 0;
    shipData->units[28].power = 0;
    cpputils_clear_screen(0);
    cpputils_show_picture("spc00a.pic", 0x61);
    screen_mark_dirty(0, 0, 0x27f, 0x1df);
    g_viewscr_trigger_arg = 0xffffffff;
    g_space_redraw = 1;
    if (g_combat_state->ship_count > 1) {
      for (i = 1; i < g_combat_state->ship_count; i++) {
        float dist = vec_distance(((FlightCombat *)g_combat_state)->ships[i]->pos, ((FlightCombat *)g_combat_state)->ships[0]->pos);
        if (dist < 110000.0f) {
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
