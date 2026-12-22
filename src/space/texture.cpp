/** @file texture.cpp */

#define NOPROTO_flight_8dbbf
#define NOPROTO_texture_890af
#define NOPROTO_texture_894b4
#define NOPROTO_texture_895f9
#define NOPROTO_texture_grid_zoom_out
#define NOPROTO_texture_grid_zoom_in
#define NOPROTO_texture_8b3cc
#define NOPROTO_texture_grid_plot_torpedoes

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_key_read_struct
#define NOPROTO_f1_help_screen
#define NOPROTO_sttng3d_close
#include "protos_loose.h"
#include "draft_compat.h"
int runtime_beb94(...);
int runtime_bf428(...);
int runtime_bfa1c(...);
#include "math3d.h"
#include "flight_controls.h"

extern "C" {
#include "../3d/lib3d.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Flag latched by flight_combined_reactor_output (also tested there). Note: this function mixes movie, palette and window code that has little to do with reactor output. [inf] Was Ghidra DAT_0020fb74 (DOS 0x20fb74). */
#define g_flight_latch_a (DAT_0020fb74)

/** Flag cleared by flight_combined_reactor_output. [inf] Was Ghidra DAT_0020fb78 (DOS 0x20fb78). */
#define g_flight_latch_b (DAT_0020fb78)

/** Space animation selector, 0 = none (passed to anim_794f3). [inf] Was Ghidra DAT_00210d60 (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] Was Ghidra DAT_00167f91 (DOS 0x167f91). */
#define g_space_menu_enabled (DAT_00167f91)

/** Lower clip bound compared against param+4 in util_28d24/28e39/28f0f. [inf] Was Ghidra DAT_00159554 (DOS 0x159554). */
#define g_util_clip_limit (DAT_00159554)

/** Non-zero when a ship selection is active in the space screen. [inf] Was Ghidra DAT_00167f94 (DOS 0x167f94). */
#define g_space_selection_active (DAT_00167f94)

/** Float ratio computed by spcutil_827c4. [inf] Was Ghidra DAT_00210e00 (DOS 0x210e00). */
#define g_space_ratio (DAT_00210e00)

/** Per-ship table passed to texture_8955b (combat ship records). [inf] Was Ghidra DAT_00167b08 (DOS 0x167b08). */
#define g_tex_ship_table (DAT_00167b08)

/** Game-clock deadline of the first HUD flash. [inf] Was Ghidra DAT_00210f20 (DOS 0x210f20). */
#define g_tex_flash_deadline_a (DAT_00210f20)

/** Power percentage from ship_units08_12_percent(0). [inf] Was Ghidra DAT_00167ae0 (DOS 0x167ae0). */
#define g_tex_power_percent (DAT_00167ae0)

/** Flag cleared when flash A ends. [inf] Was Ghidra DAT_00167ae4 (DOS 0x167ae4). */
#define g_tex_flash_a_on (DAT_00167ae4)

/** Spacing of the tactical grid lines. [inf] Was Ghidra DAT_00167aec (DOS 0x167aec). */
#define g_tactical_grid_spacing (DAT_00167aec)

/** Double scale of the camera X delta in the tactical grid. [inf] Was Ghidra DAT_000fc1c4 (DOS 0xfc1c4). */
#define g_grid_scale_x (DAT_000fc1c4)

/** Double divisor of the camera Y delta in the tactical grid. [inf] Was Ghidra DAT_000fc1cc (DOS 0xfc1cc). */
#define g_grid_scale_y (DAT_000fc1cc)

/** Game-clock deadline of the second HUD flash. [inf] Was Ghidra DAT_00210f24 (DOS 0x210f24). */
#define g_tex_flash_deadline_b (DAT_00210f24)

/** Flag tested by texture_89ef5. [inf] Was Ghidra DAT_00167ae5 (DOS 0x167ae5). */
#define g_tex_flash_b_on (DAT_00167ae5)

/** Ship list passed to awayteam_350ce when drawing ship icons. [inf] Was Ghidra DAT_00167b04 (DOS 0x167b04). */
#define g_tex_ship_list (DAT_00167b04)

/** Double lower speed threshold in texture_collision_imminent. [inf] Was Ghidra DAT_000fc204 (DOS 0xfc204). */
#define g_collision_speed_low (DAT_000fc204)

/** Double gain applied below the lower threshold. [inf] Was Ghidra DAT_000fc20c (DOS 0xfc20c). */
#define g_collision_gain_a (DAT_000fc20c)

/** Double gain applied below the lower threshold (second axis). [inf] Was Ghidra DAT_000fc214 (DOS 0xfc214). */
#define g_collision_gain_b (DAT_000fc214)

/** Double upper speed threshold. [inf] Was Ghidra DAT_000fc21c (DOS 0xfc21c). */
#define g_collision_speed_high (DAT_000fc21c)

/** Double gain applied above the upper threshold. [inf] Was Ghidra DAT_000fc224 (DOS 0xfc224). */
#define g_collision_gain_c (DAT_000fc224)

/** Double gain applied above the upper threshold (second axis). [inf] Was Ghidra DAT_000fc22c (DOS 0xfc22c). */
#define g_collision_gain_d (DAT_000fc22c)

/** Double divisor converting elapsed ticks to seconds. [inf] Was Ghidra DAT_000fc24f (DOS 0xfc24f). */
#define g_motion_tick_divisor (DAT_000fc24f)

/** Float threshold of the turn multiplier trigger. [inf] Was Ghidra DAT_000fc25b (DOS 0xfc25b). */
#define g_motion_turn_trigger (DAT_000fc25b)

/** Double applied to the turn scale product. [inf] Was Ghidra DAT_000fc25f (DOS 0xfc25f). */
#define g_motion_turn_scale (DAT_000fc25f)

/** Double minimum slow-decay magnitude. [inf] Was Ghidra DAT_000fc267 (DOS 0xfc267). */
#define g_motion_slow_decay_min (DAT_000fc267)

/** Double minimum fast-decay magnitude. [inf] Was Ghidra DAT_000fc26f (DOS 0xfc26f). */
#define g_motion_fast_decay_min (DAT_000fc26f)

/** Float minimum target speed. [inf] Was Ghidra DAT_000fc297 (DOS 0xfc297). */
#define g_motion_min_speed (DAT_000fc297)

/** Float upper trigger of axis 0. [inf] Was Ghidra DAT_000fc2ab (DOS 0xfc2ab). */
#define g_motion_x_hi (DAT_000fc2ab)

/** Float step added on axis 0. [inf] Was Ghidra DAT_000fc2af (DOS 0xfc2af). */
#define g_motion_x_step (DAT_000fc2af)

/** Float maximum of axis 0. [inf] Was Ghidra DAT_000fc2b3 (DOS 0xfc2b3). */
#define g_motion_x_max (DAT_000fc2b3)

/** Float minimum of axis 0. [inf] Was Ghidra DAT_000fc2b7 (DOS 0xfc2b7). */
#define g_motion_x_min (DAT_000fc2b7)

/** Float upper trigger of axis 1. [inf] Was Ghidra DAT_000fc2bb (DOS 0xfc2bb). */
#define g_motion_y_hi (DAT_000fc2bb)

/** Float step added on axis 1. [inf] Was Ghidra DAT_000fc2bf (DOS 0xfc2bf). */
#define g_motion_y_step (DAT_000fc2bf)

/** Float maximum of axis 1. [inf] Was Ghidra DAT_000fc2c3 (DOS 0xfc2c3). */
#define g_motion_y_max (DAT_000fc2c3)

/** Float minimum of axis 1. [inf] Was Ghidra DAT_000fc2c7 (DOS 0xfc2c7). */
#define g_motion_y_min (DAT_000fc2c7)

/** Float upper trigger of axis 2. [inf] Was Ghidra DAT_000fc2cb (DOS 0xfc2cb). */
#define g_motion_z_hi (DAT_000fc2cb)

/** Float step added on axis 2. [inf] Was Ghidra DAT_000fc2cf (DOS 0xfc2cf). */
#define g_motion_z_step (DAT_000fc2cf)

/** Float maximum of axis 2. [inf] Was Ghidra DAT_000fc2d3 (DOS 0xfc2d3). */
#define g_motion_z_max (DAT_000fc2d3)

/** Float minimum of axis 2. [inf] Was Ghidra DAT_000fc2d7 (DOS 0xfc2d7). */
#define g_motion_z_min (DAT_000fc2d7)

/** Float floor for the X input. [inf] Was Ghidra DAT_000fc2db (DOS 0xfc2db). */
#define g_motion_x_floor (DAT_000fc2db)

/** Float floor for the Y input. [inf] Was Ghidra DAT_000fc2df (DOS 0xfc2df). */
#define g_motion_y_floor (DAT_000fc2df)

/** Float floor for the Z input. [inf] Was Ghidra DAT_000fc2e3 (DOS 0xfc2e3). */
#define g_motion_z_floor (DAT_000fc2e3)

/** Key-repeat deadline A in space_flight_keys. [inf] Was Ghidra DAT_00211298 (DOS 0x211298). */
#define g_flightkey_deadline_a (DAT_00211298)

/** Key-repeat deadline B. [inf] Was Ghidra DAT_0021129c (DOS 0x21129c). */
#define g_flightkey_deadline_b (DAT_0021129c)

/** Key-repeat deadline C. [inf] Was Ghidra DAT_002112a0 (DOS 0x2112a0). */
#define g_flightkey_deadline_c (DAT_002112a0)

/** Deadline set to now + 1 second (0x123). [inf] Was Ghidra DAT_002112a4 (DOS 0x2112a4). */
#define g_flightkey_deadline_d (DAT_002112a4)

/** Key-repeat deadline E. [inf] Was Ghidra DAT_002112a8 (DOS 0x2112a8). */
#define g_flightkey_deadline_e (DAT_002112a8)

/** Deadline set to now + 0x48 ticks. [inf] Was Ghidra DAT_002112c4 (DOS 0x2112c4). */
#define g_flightkey_deadline_f (DAT_002112c4)

/** Flag set to 1 when a flight key is held. [inf] Was Ghidra DAT_002112b4 (DOS 0x2112b4). */
#define g_flightkey_flag_a (DAT_002112b4)

/** Flight key state flag B. [inf] Was Ghidra DAT_002112bc (DOS 0x2112bc). */
#define g_flightkey_flag_b (DAT_002112bc)

/** Flight key state flag C. [inf] Was Ghidra DAT_002112b8 (DOS 0x2112b8). */
#define g_flightkey_flag_c (DAT_002112b8)

/** Flight key state flag D. [inf] Was Ghidra DAT_002112c0 (DOS 0x2112c0). */
#define g_flightkey_flag_d (DAT_002112c0)

/** Runtime helper (float compare/convert) called by texture_update_ship_motion/8c405. [inf] Was Ghidra FUN_000bb658 (DOS 0xbb658). */
#define texture_motion_helper_a FUN_000bb658

/** Second runtime helper called by texture_update_ship_motion/8c405. [inf] Was Ghidra FUN_000bb69c (DOS 0xbb69c). */
#define texture_motion_helper_b FUN_000bb69c
}

bool exit_esc_menu(void);
void exit_engage_command(undefined4 command);
void f1_help_screen(void);
undefined *key_read_struct(void);
undefined *key_to_command_code(uint *event);
int key_to_binding_slot(int command);
void camera_8fb92(int angle);
void sound_cue_play(int cue, unsigned char flags);

int runtime_bb658(...);
void texture_890af(void);

int runtime_b1809(...);
int runtime_b2860(...);
int runtime_b80bc(...);
int runtime_b8190(...);
int runtime_b81ec(...);
int runtime_b8228(...);
int runtime_b82c0(...);
int runtime_b83b8(...);
int runtime_b84b8(...);
int runtime_b884c(...);
int runtime_bb69c(...);
void *_ncalloc(size_t size, const char *tag, const char *file, int line);
void texture_894b4(void);
void texture_895f9(void);
void texture_grid_zoom_out(void);
void texture_grid_zoom_in(void);
void texture_grid_plot_torpedoes(void);
void texture_update_ship_motion(int ship_address, undefined4 scaled_steering);

/** |x|, written out with x evaluated again in each branch (as the original). */
#define TEXTURE_FABS(x) ((x) > 0 ? (x) : -(x))

/** Percent chance (0-100) that a ship's shot hits its target (+0x548): less for a fast target (speed +0x194 / 1000),
 *  more for a large one (radius +0x2c / 2460, 0.7-1.0) and a near one (range 0-11255 gives 1.0-0.9).
 *  @note DOS VA 0x88bfa [asm]; weapons.cpp calls it. */
int texture_hit_chance(int ship)
{
  float distance = vec_distance((float *)(ship + 0x12c), (float *)(*(int *)(ship + 0x548) + 0x12c));
  float radius = *(float *)(*(int *)(ship + 0x548) + 0x2c);
  float speed = *(float *)(*(int *)(ship + 0x548) + 0x194) / 1000.0;
  float size_factor = radius / 2460.0 * 0.3 + 0.7;
  float range_factor = (11255.0 - distance) / 11255.0 * 0.1 + 0.9;
  float speed_abs = TEXTURE_FABS(speed);
  return TEXTURE_FABS(1 - speed_abs * TEXTURE_FABS(1 - size_factor * range_factor)) * 100.0;
}

undefined4 * texture_88da0(char *param_1)

{
  short local_3c;
  short local_3a;
  undefined4 local_30;
  undefined4 local_2c;
  undefined4 *local_28;
  undefined4 *local_24;
  int local_20;
  uint local_1c;
  undefined1 local_18 [4];
  int local_14;
  
  local_24 = (undefined4 *)0x0;
  if (sttng3d_file_handle_has(param_1,"rb") == 0) {
    local_28 = (undefined4 *)0x0;
  }
  else {
    local_20 = strlen(param_1) - 3;
    for (local_1c = 0; local_1c < 3; local_1c = local_1c + 1) {
      local_18[local_1c] = (signed char)toupper((int)param_1[local_20]);
      local_20 = local_20 + 1;
    }
    local_30 = 0;
    local_2c = 0;
    if (runtime_b1809(local_18,"IMG",3) == 0) {
      local_14 = runtime_beb94(&local_3c);
    }
    else {
      if (runtime_b1809(local_18,"LBM",3) == 0) {
        local_14 = runtime_bf428(&local_3c);
      }
      else {
        if (runtime_b1809(local_18,"PCX",3) == 0) {
          local_14 = runtime_bfa1c(&local_3c);
        }
      }
    }
    if ((short)local_14 == 0) {
      local_24 = (undefined4 *)_ncalloc(0x1c,(const char *)param_1,"..\\space\\texture.cpp",0x94);
      if (local_24 == (undefined4 *)0x0) {
        sprite_free(local_30,"..\\space\\texture.cpp",0x98);
        return (undefined4 *)0x0;
      }
      sprite_free(local_30,"..\\space\\texture.cpp",0x9c);
      *local_24 = 0;
      local_24[3] = (int)local_3c;
      local_24[4] = (int)local_3a;
      local_24[5] = local_2c;
      local_24[6] = 0;
    }
    sttng3d_close();
    local_28 = local_24;
  }
  return local_28;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x88f50, 84 bytes. */
void texture_88f50(int param_1)

{
  if (*(int *)(param_1 + 0x14) != 0) {
    sprite_free(*(undefined4 *)(param_1 + 0x14),"..\\space\\texture.cpp",0xae);
  }
  *(undefined4 *)(param_1 + 0x14) = 0;
  sprite_free(param_1,"..\\space\\texture.cpp",0xb2);
  return;
}

int texture_88fa4(int param_1,undefined4 param_2)

{
  uint uVar1;
  int local_14;
  
  local_14 = *(int *)(param_1 + 0xc);
  while( true ) {
    if (*(int *)(local_14 + 0xc) == 0) {
      return 0;
    }
    uVar1 = runtime_b2860(local_14 + 0x10,param_2);
    if ((int)uVar1 == 0) break;
    local_14 = local_14 + 0x24;
  }
  return local_14;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x89008, 88 bytes. */
void texture_89008(int param_1,undefined4 param_2,undefined4 *param_3,undefined4 param_4)

{
  int iVar1;
  
  iVar1 = texture_88fa4(*(undefined4 *)(*(int *)(param_1 + 0x18) + 8),param_4);
  if (iVar1 != 0) {
    if (param_3 != (undefined4 *)0x0) {
      *param_3 = *(undefined4 *)(iVar1 + 0xc);
    }
    *(undefined4 *)(iVar1 + 0xc) = param_2;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x89060, 79 bytes. */
void texture_89060(int param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = texture_88fa4(*(undefined4 *)(*(int *)(param_1 + 0x18) + 8),param_3);
  if ((iVar1 != 0) && (param_2 != 0)) {
    *(int *)(iVar1 + 0xc) = param_2;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x890af, 17 bytes. */
void texture_890af(void)

{
  return;
}

int * texture_could_create_animtexture(int *param_1,size_t param_2)

{
  void *pvVar1;
  int *local_18;
  
  if (*param_1 != 0x53505254) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Animation seems corrupt!\n", "..\\space\\texture.cpp",0x165);
    local_18 = (int *)0x0;
  }
  else {
    local_18 = (int *)_ncalloc(0x20,(const char *)param_2,"..\\space\\texture.cpp",0x16a);
    if ((signed char)param_1[0x21] != '\0') {
      pvVar1 = _ncalloc(param_1[5] * param_1[6] + 0x14,"expand","..\\space\\texture.cpp",0x16e);
      local_18[6] = (int)pvVar1;
      *(undefined1 *)(local_18 + 7) = 1;
    }
    else {
      local_18[6] = 0;
      *(undefined1 *)(local_18 + 7) = 0;
    }
    if (local_18 == (int *)0x0) {
      mono_print("Could not create ANIMTEXTURE struct! \n");
      local_18 = (int *)0x0;
    }
    else {
      pvVar1 = _ncalloc(0x1c,(const char *)param_2,"..\\space\\texture.cpp",0x17d);
      local_18[2] = (int)pvVar1;
      if (local_18[2] == 0) {
        mono_print("Could not create ANIMTEXTURE struct! \n");
        sprite_free(local_18,"..\\space\\texture.cpp",0x182);
        local_18 = (int *)0x0;
      }
      else {
        *local_18 = (int)param_1;
        local_18[3] = 0;
        local_18[5] = 0;
        local_18[4] = 0;
        *(undefined4 *)local_18[2] = 0;
        *(undefined4 *)(local_18[2] + 4) = 0;
        *(undefined4 *)(local_18[2] + 8) = 0;
        *(int *)(local_18[2] + 0xc) = param_1[5];
        *(int *)(local_18[2] + 0x10) = param_1[6];
        *(undefined4 *)(local_18[2] + 0x14) = *(undefined4 *)(*local_18 + 0x1c);
      }
    }
  }
  return local_18;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x158b64.
 *  @note DOS VA 0x8927c, 134 bytes. */
bool texture_8927c(int param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = texture_88fa4(*(undefined4 *)(*(int *)(param_1 + 0x18) + 8),param_3);
  if (iVar1 != 0) {
    *(undefined4 *)(param_2 + 0xc) = *(undefined4 *)(iVar1 + 0xc);
    *(int *)(param_2 + 4) = iVar1 + 0xc;
    **(undefined4 **)(param_2 + 4) = *(undefined4 *)(param_2 + 8);
  }
  return iVar1 != 0;
}

/** @brief (inferred [inf]) contains the string "Cannot play null texture.\\n"
 *  @note DOS VA 0x89302, 281 bytes. */
int texture_cannot_play_null(int *param_1)

{
  int local_14;
  
  if (param_1 == (int *)0x0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Cannot play null texture.\n", "..\\space\\texture.cpp",0x1c2);
    local_14 = 0;
  }
  else {
    if ((signed char)param_1[7] != '\0') {
      awayteam_333ad(*(undefined4 *)(*param_1 + 0x14),*(undefined4 *)(*param_1 + 0x18), *(undefined4 *)(*param_1 + param_1[5] * 4 + 0x1c),(Menu *)param_1[6]);
      *(int *)(param_1[2] + 0x14) = param_1[6];
    }
    else {
      *(undefined4 *)(param_1[2] + 0x14) = *(undefined4 *)(param_1[5] * 4 + *param_1 + 0x1c);
    }
    if (param_1[4] + *(int *)(*param_1 + 4) < g_game_clock) {
      param_1[5] = param_1[5] + 1;
      param_1[4] = g_game_clock;
    }
    if ((param_1[5] < 0) || (*(int *)(*param_1 + 0xc) <= param_1[5])) {
      param_1[5] = 0;
    }
    if (param_1[1] != 0) {
      *(int *)param_1[1] = param_1[2];
    }
    local_14 = param_1[5];
  }
  return local_14;
}

/** @brief (inferred [inf]) contains the string "Tried to free a null texture!\\n"
 *  @note DOS VA 0x8941b, 140 bytes. */
void texture_tried_free_null(int param_1)

{
  if (param_1 == 0) {
    mono_print("Tried to free a null texture!\n");
  }
  else {
    if (*(int *)(param_1 + 0x18) != 0) {
      sprite_free(*(undefined4 *)(param_1 + 0x18),"..\\space\\texture.cpp",0x1eb);
    }
    if (*(int *)(param_1 + 8) != 0) {
      sprite_free(*(undefined4 *)(param_1 + 8),"..\\space\\texture.cpp",0x1ee);
    }
    *(undefined4 *)(param_1 + 8) = 0;
    sprite_free(param_1,"..\\space\\texture.cpp",0x1f2);
  }
  return;
}

void texture_894b4(void)

{
  uint local_18;
  int local_14;
  
  for (local_18 = 0; local_18 < *(uint *)g_Combat_211380; local_18++) {
    texture_8955b(*(undefined4 *)(&g_Combat_211380->field_0x10 + local_18 * 4), *(undefined4 *) (&g_tex_ship_table + (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0x15) >> 0x18) * 4),*(undefined4 *) (&g_tex_ship_table + (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0x15) >> 0x18) * 4));
  }
  memset(&DAT_002110d0,0,0x1a4);
  memcpy(&DAT_002110b8,(void *)(*(int *)&g_Combat_211380->field_0xc + 300),0xc);
  return;
}

void texture_8955b(int param_1,undefined4 param_2,undefined4 param_3)

{
  *(undefined4 *)(param_1 + 0x7b0) = 0;
  *(undefined1 *)(param_1 + 0x711) = 0;
  *(undefined4 *)(param_1 + 0x714) = param_2;
  *(undefined4 *)(param_1 + 0x718) = param_3;
  *(undefined4 *)(param_1 + 0x71c) = 0;
  *(undefined4 *)(param_1 + 0x720) = 0;
  *(undefined4 *)(param_1 + 0x724) = 0;
  *(undefined4 *)(param_1 + 0x728) = 0;
  memset((void *)(param_1 + 0x72c),0,0x3c);
  memset((void *)(param_1 + 0x768),0,0x3c);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x895f9, 425 bytes. */
void texture_895f9(void)

{
  byte *pbVar1;
  undefined1 *local_1c;
  undefined4 local_18;
  int local_14;
  
  local_1c = &g_Combat_211380->field_0x10;
  local_18 = *(undefined4 *)g_Combat_211380;
  if (g_tex_flash_deadline_a - g_game_clock > 0) {
    local_14 = g_tex_flash_deadline_a - g_game_clock;
  }
  else {
    local_14 = -(g_tex_flash_deadline_a - g_game_clock);
  }
  if (0xb5e < local_14) {
    g_tex_flash_deadline_a = g_game_clock;
  }
  if (g_tex_flash_deadline_a < g_game_clock) {
    g_tex_power_percent = ship_units08_12_percent(0);
    if (g_tex_power_percent > 0x4b) {
      g_tex_power_percent = 100;
    }
    else {
      if (g_tex_power_percent < 0xf) {
        g_tex_power_percent = 0;
      }
    }
    if (g_tex_power_percent < 0x28) {
      if ((g_tex_power_percent < 0x1e) && (!!(g_space_anim_a))) {
        g_space_anim_a = '\0';
        anim_794f3(0);
      }
      g_space_selection_active = 0;
      g_space_menu_enabled = 0;
      g_tex_flash_a_on = '\0';
      if (g_tex_power_percent == 0) {
        pbVar1 = (byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2a);
        *pbVar1 = *pbVar1 | 0x80;
      }
      else {
        pbVar1 = (byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2b);
        *pbVar1 = *pbVar1 | 1;
      }
    }
    else {
      pbVar1 = (byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2a);
      *pbVar1 = *pbVar1 & 0x7f;
      pbVar1 = (byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2b);
      *pbVar1 = *pbVar1 & 0xfe;
      g_space_selection_active = 1;
      g_tex_flash_a_on = '\x01';
    }
    g_tex_flash_deadline_a = g_game_clock + 0xb5e;
  }
  texture_draw_tactical_grid(local_1c,local_18);
  if ((!!(g_tex_flash_a_on)) || ((int)util_random_below(100) < g_tex_power_percent)) {
    texture_grid_place_ships((char **)local_1c,local_18);
    texture_89ef5(local_1c,local_18);
    texture_grid_plot_torpedoes();
  }
  return;
}

/** A horizontal tactical-grid segment, terminated by a zero screen row. */
struct TacticalGridLine {
  int left;
  int right;
  int y;
};

struct FlightVec3 {
  float x;
  float y;
  float z;
};

/** Global tactical grid. [inf] Was Ghidra DAT_002110d0 (DOS 0x2110d0). */
#define g_tactical_grid ((TacticalGridLine *)&DAT_002110d0)
/** Global grid previous position. [inf] Was Ghidra DAT_002110b8 (DOS 0x2110b8). */
#define g_grid_previous_position (*(FlightVec3 *)&DAT_002110b8)
/** Global grid camera delta. [inf] Was Ghidra DAT_002110c4 (DOS 0x2110c4). */
#define g_grid_camera_delta (*(FlightVec3 *)&DAT_002110c4)
/** Global grid offset x. [inf] Was Ghidra DAT_00211280 (DOS 0x211280). */
#define g_grid_offset_x (*(float *)&DAT_00211280)
/** Global grid offset y. [inf] Was Ghidra DAT_00211284 (DOS 0x211284). */
#define g_grid_offset_y (*(float *)&DAT_00211284)
/** Global grid offset depth. [inf] Was Ghidra DAT_00211288 (DOS 0x211288). */
#define g_grid_offset_depth (*(float *)&DAT_00211288)
/** Global grid pixel x. [inf] Was Ghidra DAT_0021128c (DOS 0x21128c). */
#define g_grid_pixel_x (*(int *)&DAT_0021128c)
/** Global grid pixel y. [inf] Was Ghidra DAT_00211290 (DOS 0x211290). */
#define g_grid_pixel_y (*(int *)&DAT_00211290)
/** Global grid pixel depth. [inf] Was Ghidra DAT_00211294 (DOS 0x211294). */
#define g_grid_pixel_depth (*(int *)&DAT_00211294)

/** Ship position, grid spacing, and projection scratch for rendering the grid. */
struct TacticalGridFrame {
  unsigned int index;
  double scratch;
  FlightVec3 position;
  int cell_count;
  int spacing;
  int line_count;
  int depth_inset;
  int depth_row;
};

/** Update the tactical grid as the ship moves and redraw its projected depth rows.
 *  @note DOS VA 0x897a2, 1193 bytes. */
void texture_draw_tactical_grid(undefined4 view, undefined4 scene)
{
  TacticalGridFrame frame;

  frame.line_count = 0;
  frame.depth_inset = 0;
  frame.depth_row = 0;
  texture_8a4a4(view,scene);
  cpputils_fill_rect(0x51,0x1c,0x111,0xdc,0x82);
  while (g_tactical_grid[frame.line_count].y != 0) {
    awayteam_35106(g_tactical_grid[frame.line_count].y, g_tactical_grid[frame.line_count].left, g_tactical_grid[frame.line_count].right,0x82);
    frame.line_count++;
  }
  memset(g_tactical_grid, 0, 35 * sizeof(TacticalGridLine));
  frame.spacing = g_tactical_grid_spacing;
  frame.cell_count = 0xc1 / frame.spacing;
  memcpy(&frame.position, (const void *)(*(int *)&g_Combat_211380->field_0xc + 0x12c), sizeof(frame.position));
  g_grid_camera_delta.x = g_grid_previous_position.x - frame.position.x;
  g_grid_camera_delta.y = g_grid_previous_position.y - frame.position.y;
  g_grid_camera_delta.z = g_grid_previous_position.z - frame.position.z;
  frame.scratch = g_grid_offset_x;
  frame.scratch -= g_grid_camera_delta.x * *(double *)&g_grid_scale_x * frame.spacing;
  g_grid_offset_x = (float)frame.scratch;
  frame.scratch = g_grid_offset_y;
  frame.scratch -= g_grid_camera_delta.z * *(double *)&g_grid_scale_x * frame.spacing;
  g_grid_offset_y = (float)frame.scratch;
  frame.scratch = g_grid_offset_depth;
  frame.scratch -= g_grid_camera_delta.y / *(double *)&g_grid_scale_y * frame.spacing;
  g_grid_offset_depth = (float)frame.scratch;

  while (frame.spacing < g_grid_offset_x) {
    g_grid_offset_x -= frame.spacing;
  }
  while (0.0f > g_grid_offset_x) {
    g_grid_offset_x = frame.spacing + g_grid_offset_x;
  }
  while (frame.spacing < g_grid_offset_y) {
    g_grid_offset_y -= frame.spacing;
  }
  while (0.0f > g_grid_offset_y) {
    g_grid_offset_y = frame.spacing + g_grid_offset_y;
  }
  while (frame.spacing < g_grid_offset_depth) {
    g_grid_offset_depth -= frame.spacing;
  }
  while (0.0f > g_grid_offset_depth) {
    g_grid_offset_depth = frame.spacing + g_grid_offset_depth;
  }

  g_grid_pixel_x = (int)g_grid_offset_x;
  g_grid_pixel_y = (int)g_grid_offset_y;
  g_grid_pixel_depth = (int)g_grid_offset_depth;
  for (frame.index = 0; frame.index < frame.cell_count; frame.index++) {
    awayteam_350ce(frame.index * frame.spacing + 0x51 + g_grid_pixel_x,0x1c,0xdc,0x83);
    awayteam_35106(frame.index * frame.spacing + 0x1c + g_grid_pixel_y,0x51,0x111,0x83);
  }
  frame.line_count = 0;
  for (frame.index = 0; frame.index < (uint)((int)frame.cell_count >> 1); frame.index++) {
    frame.depth_row = frame.index * (frame.spacing >> 1) + (g_grid_pixel_depth >> 1);
    frame.depth_inset = (int)(frame.depth_row * 1.6041666);
    frame.depth_row = frame.depth_row + 0xdc;
    if (0xdc < frame.depth_row) {
      if (0x10a < frame.depth_row) {
        break;
      }
      g_tactical_grid[frame.line_count].left = 0x53 - frame.depth_inset;
      g_tactical_grid[frame.line_count].right = 0x10e - frame.depth_inset;
      g_tactical_grid[frame.line_count].y = frame.depth_row;
      awayteam_35106(g_tactical_grid[frame.line_count].y, g_tactical_grid[frame.line_count].left, g_tactical_grid[frame.line_count].right,0x83);
      frame.line_count++;
      if (frame.line_count >= 0x23) {
        break;
      }
    }
  }
  g_tactical_grid[frame.line_count].y = 0;
  g_tactical_grid[frame.line_count].left = 0;
  g_tactical_grid[frame.line_count].right = 0;
  awayteam_350ce(0x51,0x1c,0xdc,0x83);
  awayteam_350ce(0x111,0x1c,0xdc,0x83);
  awayteam_35106(0x1c,0x51,0x111,0x83);
  awayteam_35106(0xdc,0x51,0x111,0x83);
  awayteam_clip_rect_contains(0x50,0xdd,6,0x10a,0x83);
  awayteam_clip_rect_contains(0xc6,0x10a,0x110,0xdd,0x83);
  awayteam_clip_rect_contains(5,0x4a,0x50,0x1d,0x83);
  awayteam_update_span_bounds(4,0x17,0x111,0x10b);
  memcpy(&g_grid_previous_position, &frame.position, sizeof(frame.position));
}

/** The tactical grid's layout. */
struct TacticalGridView {
  int size;                /**< world size shown; half of it each way */
  int detail;              /**< +4: grid detail, 4 (zoomed out) to 0x40 (zoomed in) */
  float scale_x;           /**< +8: world units per pixel across */
  float scale_depth;       /**< +0xc: per pixel for depth */
  float scale_height;      /**< +0x10 */
  float scale_height2;     /**< +0x14 */
  float zoom;              /**< +0x18: the last zoom factor (2 out, 0.5 in) */
  int icon_size;           /**< +0x1c: half the ship marker size */
};

extern TacticalGridView g_grid_view;   /**< DOS 0x167ae8 */
extern float g_grid_turn;               /**< DOS 0x167ee4: advanced 0.75 by each grid zoom */

/** Place each ship on the tactical grid: relative to the grid centre (the camera ship), a ship outside half the grid
 *  size or rejected by texture_8ac6f is hidden (+0x7a4 = 0); otherwise its marker rectangle (+0x71c..+0x728) is set and
 *  it is shown only when that lies inside the grid area.
 *  @note DOS VA 0x89c4b [asm]. */
void texture_grid_place_ships(char **ships, unsigned int count)
{
  int depth_px;
  int height_px;
  int height2_px;
  int x_px;
  int left;
  int right;
  int top;
  int bottom;
  int half;
  float scale_x;
  float scale_depth;
  float scale_height;
  float scale_height2;
  float dx;
  float dy;
  float dz;
  TacticalGridView *grid;
  unsigned int i;

  for (i = 0; i < count; i++) {
    dx = *(float *)(ships[i] + 0x12c) - g_grid_previous_position.x;
    dy = *(float *)(ships[i] + 0x130) - g_grid_previous_position.y;
    dz = *(float *)(ships[i] + 0x134) - g_grid_previous_position.z;
    grid = &g_grid_view;
    half = grid->size >> 1;
    scale_x = grid->scale_x;
    scale_depth = grid->scale_depth;
    scale_height = grid->scale_height;
    scale_height2 = grid->scale_height2;
    if (half < TEXTURE_FABS(dz) || half < TEXTURE_FABS(dx) || half < TEXTURE_FABS(dy)) {
      ships[i][0x7a4] = 0;
    } else if (texture_8ac6f(ships[i])) {
      ships[i][0x7a4] = 0;
    } else {
      depth_px = (half + dz) / scale_depth;
      height_px = dy / scale_height;
      height2_px = dy / scale_height2;
      x_px = dx / scale_x;
      left = x_px + height_px + 0x8d;
      right = x_px + height_px + 0x8d;
      top = 0xf2 - (height2_px + depth_px);
      bottom = 0xf2 - height2_px;
      *(int *)(ships[i] + 0x71c) = left;
      *(int *)(ships[i] + 0x724) = right;
      *(int *)(ships[i] + 0x720) = top;
      *(int *)(ships[i] + 0x728) = bottom;
      if (left < 0xc || left > 0x133 || top < 0x1e || 0x120 - g_grid_view.icon_size * 2 < top ||
          bottom < 0x1e || bottom > 0x120 || bottom - g_grid_view.icon_size * 2 < top)
        ships[i][0x7a4] = 0;
      else
        ships[i][0x7a4] = 1;
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x89ef5, 1455 bytes. */
void texture_89ef5(int param_1,uint param_2)

{
  uint local_18;
  int local_14;
  
  if (g_tex_flash_deadline_b - g_game_clock <= 0) {
    local_14 = -(g_tex_flash_deadline_b - g_game_clock);
  }
  else {
    local_14 = g_tex_flash_deadline_b - g_game_clock;
  }
  if (0x110d < local_14) {
    g_tex_flash_deadline_b = g_game_clock;
  }
  for (local_18 = 0; local_18 < param_2; local_18++) {
    if (*(signed char *)(*(int *)(local_18 * 4 + param_1) + 0x7a4) != (signed char)'\0') {
      if (*(int *)(local_18 * 4 + param_1) == *(int *)&g_Combat_211380->field_0x4) {
        if (g_tex_flash_b_on != (undefined1)0) {
          awayteam_350ce(*(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x71c), *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x728), *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x714));
          cpputils_fill_rect(*(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) + g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x714));
        }
        else {
          awayteam_350ce(*(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x71c), *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x728),0x85);
          cpputils_fill_rect(*(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) + g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list,0x85) ;
        }
      }
      else {
        awayteam_350ce(*(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x71c), *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x728), *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x718));
        awayteam_350ce(*(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x714));
        awayteam_350ce(*(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) + g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x714));
        awayteam_35106(*(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x714));
        awayteam_35106(*(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) + g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x714));
      }
      awayteam_update_span_bounds (*(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(local_18 * 4 + param_1) + 0x71c) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x728));
      *(undefined1 *)(*(int *)(local_18 * 4 + param_1) + 0x711) = 1;
      texture_draw_tactical_track(*(undefined4 *)(local_18 * 4 + param_1),*(int *)(local_18 * 4 + param_1) + 0x72c, (uint)*(byte *)(*(int *)(local_18 * 4 + param_1) + 0x714));
      if (*(int *)(*(int *)(local_18 * 4 + param_1) + 0x7b0) < g_game_clock) {
        memmove((void *)(*(int *)(local_18 * 4 + param_1) + 0x72c), (void *)(*(int *)(local_18 * 4 + param_1) + 0x738),0x30);
        *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x75c) =
             *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 300);
        *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x760) =
             *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x130);
        *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x764) =
             *(undefined4 *)(*(int *)(local_18 * 4 + param_1) + 0x134);
        *(int *)(*(int *)(local_18 * 4 + param_1) + 0x7b0) = g_game_clock + 0x123;
      }
    }
  }
  if (g_tex_flash_deadline_b < g_game_clock) {
    g_tex_flash_b_on = g_tex_flash_b_on ^ 1;
    g_tex_flash_deadline_b = g_game_clock + 0x48;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8a4a4, 315 bytes. */
void texture_8a4a4(int param_1,uint param_2)

{
  uint local_1c;
  int local_18;
  int local_14;
  
  for (local_1c = 0; local_1c < param_2; local_1c++) {
    if (*(signed char *)(*(int *)(local_1c * 4 + param_1) + 0x7a4) != (signed char)'\0') {
      if (*(signed char *)(*(int *)(local_1c * 4 + param_1) + 0x711) != (signed char)'\0') {
        awayteam_350ce(*(undefined4 *)(*(int *)(local_1c * 4 + param_1) + 0x71c), *(int *)(*(int *)(local_1c * 4 + param_1) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(local_1c * 4 + param_1) + 0x728),0x82);
        cpputils_fill_rect(*(int *)(*(int *)(local_1c * 4 + param_1) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(local_1c * 4 + param_1) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(local_1c * 4 + param_1) + 0x71c) + g_tex_ship_list, *(int *)(*(int *)(local_1c * 4 + param_1) + 0x720) + g_tex_ship_list,0x82);
      }
      *(undefined1 *)(*(int *)(local_1c * 4 + param_1) + 0x711) = 0;
    }
  }
  return;
}

/** Zoom the tactical grid out: erase the ship markers, double the grid size and scales, halve the detail
 *  (down to 4), shrink the icons and advance DOS 0x167ee4 by 0.75.
 *  @note DOS VA 0x8a5df [asm]. */
void texture_grid_zoom_out(void)
{
  char *ship;
  int *marks;
  int n;
  int i;

  if (g_grid_view.detail > 4) {
    if (*(char *)(g_space_env_ptr + 0x74) != (char)0) {
      texture_draw_tactical_grid(&g_Combat_211380->field_0x10, *(int *)g_Combat_211380);
      texture_8a4a4(&g_Combat_211380->field_0x10, *(int *)g_Combat_211380);
    }
    g_grid_view.zoom = 2.0f;
    g_grid_view.size = g_grid_view.size * g_grid_view.zoom;
    g_grid_view.detail = g_grid_view.detail * (1 / g_grid_view.zoom);
    g_grid_view.scale_x = g_grid_view.zoom * g_grid_view.scale_x;
    g_grid_view.scale_depth = g_grid_view.zoom * g_grid_view.scale_depth;
    g_grid_view.scale_height = g_grid_view.zoom * g_grid_view.scale_height;
    g_grid_view.scale_height2 = g_grid_view.zoom * g_grid_view.scale_height2;
    g_grid_view.icon_size--;
    for (n = 0; (unsigned)n < *(unsigned *)g_Combat_211380; n++) {
      ship = ((char **)&g_Combat_211380->field_0x10)[n];
      marks = (int *)(ship + 0x768);
      for (i = 0; i < 5; i++)
        awayteam_3508c(marks[i * 2], marks[i * 2 + 1], 0x82);
      i = 10;
      if (marks[i] != 0)
        awayteam_clip_rect_contains(marks[i], marks[i + 1], marks[i + 2], marks[i + 3], 0x82);
      memset(ship + 0x72c, 0, 0x3c);
      memset(ship + 0x768, 0, 0x3c);
    }
    g_grid_turn = g_grid_turn + 0.75f;
  }
}

/** Zoom the tactical grid in: the mirror of texture_grid_zoom_out (halve size and scales, double the detail up to
 *  0x40, grow the icons, turn DOS 0x167ee4 back by 0.75).
 *  @note DOS VA 0x8a7d2 [asm]. */
void texture_grid_zoom_in(void)
{
  char *ship;
  int *marks;
  int n;
  int i;

  if (g_grid_view.detail < 0x40) {
    if (*(char *)(g_space_env_ptr + 0x74) != (char)0) {
      texture_draw_tactical_grid(&g_Combat_211380->field_0x10, *(int *)g_Combat_211380);
      texture_8a4a4(&g_Combat_211380->field_0x10, *(int *)g_Combat_211380);
    }
    g_grid_view.zoom = 0.5f;
    g_grid_view.size = g_grid_view.size * g_grid_view.zoom;
    g_grid_view.detail = g_grid_view.detail * (1 / g_grid_view.zoom);
    g_grid_view.scale_x = g_grid_view.zoom * g_grid_view.scale_x;
    g_grid_view.scale_depth = g_grid_view.zoom * g_grid_view.scale_depth;
    g_grid_view.scale_height = g_grid_view.zoom * g_grid_view.scale_height;
    g_grid_view.scale_height2 = g_grid_view.zoom * g_grid_view.scale_height2;
    g_grid_view.icon_size++;
    for (n = 0; (unsigned)n < *(unsigned *)g_Combat_211380; n++) {
      ship = ((char **)&g_Combat_211380->field_0x10)[n];
      marks = (int *)(ship + 0x768);
      for (i = 0; i < 5; i++)
        awayteam_3508c(marks[i * 2], marks[i * 2 + 1], 0x82);
      i = 10;
      if (marks[i] != 0)
        awayteam_clip_rect_contains(marks[i], marks[i + 1], marks[i + 2], marks[i + 3], 0x82);
      memset(ship + 0x72c, 0, 0x3c);
      memset(ship + 0x768, 0, 0x3c);
    }
    g_grid_turn = g_grid_turn + -0.75f;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8a9c5, 252 bytes. */
void texture_8a9c5(int param_1)

{
  if (*(signed char *)(param_1 + 0x7a4) != (signed char)'\0') {
    if (((*(signed char *)(param_1 + 0x711) != (signed char)'\0') && (*(signed char *)(g_space_env_ptr + 0x74) == '\x01')) && (g_ui_mode == 7)) {
      awayteam_350ce(*(undefined4 *)(param_1 + 0x71c),*(int *)(param_1 + 0x720) + g_tex_ship_list, *(undefined4 *)(param_1 + 0x728),0x82);
      cpputils_fill_rect(*(int *)(param_1 + 0x71c) - g_tex_ship_list, *(int *)(param_1 + 0x720) - g_tex_ship_list, *(int *)(param_1 + 0x71c) + g_tex_ship_list, *(int *)(param_1 + 0x720) + g_tex_ship_list,0x82);
    }
    *(undefined1 *)(param_1 + 0x711) = 0;
    awayteam_update_span_bounds(4,0x17,0x111,0x10b);
  }
  return;
}

/** Which side of a ship a point lies on: the point relative to the ship (x, -z, y) is tested
 *  (runtime_b884c) against three plane normals at 45 degrees, rotated by the ship's orientation (+0x150), giving
 *  bits 4, 2 and 1. weapons_torpedo_launcher_for maps 0, 1, 4 and 5 to the fore launcher.
 *  @note DOS VA 0x8aac1 [asm]. */
uint texture_8aac1(char *ship, float *point)
{
  float rel[3];
  float n0[3];
  float n1[3];
  float n2[3];
  float planes[3][3];
  float m[12];
  uint side;
  int unused;
  float swap;

  side = 0;
  unused = 0;
  euler_to_matrix(*(unsigned *)(ship + 0x150), *(unsigned *)(ship + 0x154), *(unsigned *)(ship + 0x158), m);
  planes[0][0] = -0.70710677f;
  planes[0][1] = 0;
  planes[0][2] = 0.70710677f;
  planes[1][0] = 0.5f;
  planes[1][1] = -0.70710677f;
  planes[1][2] = 0.5f;
  planes[2][0] = -0.5f;
  planes[2][1] = -0.70710677f;
  planes[2][2] = -0.5f;
  vec_mul_matrix(n0, planes[0], m);
  vec_mul_matrix(n1, planes[1], m);
  vec_mul_matrix(n2, planes[2], m);
  rel[0] = *(float *)(ship + 0x12c);
  rel[1] = *(float *)(ship + 0x130);
  rel[2] = *(float *)(ship + 0x134);
  rel[0] -= point[0];
  rel[1] -= point[1];
  rel[2] -= point[2];
  swap = rel[1];
  rel[1] = -rel[2];
  rel[2] = swap;
  if (runtime_b884c(n0, rel) == 1)
    side |= 4;
  if (runtime_b884c(n1, rel) == 1)
    side |= 2;
  if (runtime_b884c(n2, rel) == 1)
    side |= 1;
  return side;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14b8d0.
 *  @note DOS VA 0x8ac6f, 104 bytes. */
undefined1 texture_8ac6f(int param_1)

{
  undefined1 local_14;
  
  if (*(int *)(param_1 + 0x110) != 0x4000) {
    local_14 = 0;
  }
  else {
    if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
      local_14 = 0;
    }
    else if ((*(unsigned *)(param_1 + 0x29) & 0x20) == 0) {
      local_14 = 0;
    }
    else {
      local_14 = 1;
    }
  }
  return local_14;
}

#define PTR_DAT_0010534c (*(char **)&PTR_DAT_0010534c)
/** World extents and axis divisors for the tactical display projection. */
struct TacticalProjection {
  int range;
  int reserved;
  float x_divisor;
  float z_divisor;
  float y_horizontal_divisor;
  float y_vertical_divisor;
};

/** Past screen coordinates, projection settings, and scratch for the new track. */
struct TacticalTraceFrame {
  float origin_abs_y;
  float origin_abs_x;
  float origin_abs_z;
  int heading_y;
  int heading_x;
  float direction_abs_y;
  float direction_abs_x;
  float direction_abs_z;
  FlightVec3 offset;
  float direction_length;
  double scaled_length;
  float *ship_position;
  int screen_y;
  int screen_x;
  int projected_x;
  int projected_y;
  int horizontal_skew;
  int vertical_depth;
  float point_abs_y;
  float point_abs_x;
  float point_abs_z;
  float z;
  float y;
  float x;
  char *screen_pixel;
  int point_index;
  float y_vertical_divisor;
  float y_horizontal_divisor;
  float z_divisor;
  float x_divisor;
  int half_range;
  const TacticalProjection *projection;
  int *previous;
};

extern const TacticalProjection tactical_projection; /* DOS 0x167ae8 */
extern const float tactical_direction_scale;           /* DOS 0xfc1e4 */
extern const double tactical_minimum_direction;       /* DOS 0xfc1e8 */
extern float tactical_origin_x;                       /* DOS 0x2110b8 */
extern float tactical_origin_y;                       /* DOS 0x2110bc */
extern float tactical_origin_z;                       /* DOS 0x2110c0 */
void runtime_b8190(FlightVec3 *out, float distance, int yaw, int pitch);

#define TACTICAL_HEADING_COORD(offset) (*(int *)(frame.point_index * 4 + (int)frame.previous + (offset)))

/** Redraws up to five tactical track points and the ship's heading marker.
 *  @note DOS VA 0x8acd7, 1781 bytes.
 */
void texture_draw_tactical_track(int ship, int points, unsigned char color)
{
  TacticalTraceFrame frame;

  frame.previous = (int *)(ship + 0x768);
  frame.projection = &tactical_projection;
  frame.half_range = frame.projection->range >> 1;
  frame.x_divisor = frame.projection->x_divisor;
  frame.z_divisor = frame.projection->z_divisor;
  frame.y_horizontal_divisor = frame.projection->y_horizontal_divisor;
  frame.y_vertical_divisor = frame.projection->y_vertical_divisor;
  for (frame.point_index = 0; frame.point_index < 5; frame.point_index++) {
    frame.screen_pixel = (char *)(PTR_DAT_0010534c + *(int *)(frame.point_index * 8 + (int)frame.previous) + *(int *)(frame.point_index * 8 + (int)frame.previous + 4) * g_screen_width);
    awayteam_3508c(*(undefined4 *)(frame.point_index * 8 + (int)frame.previous), *(undefined4 *)(frame.point_index * 8 + (int)frame.previous + 4),0x82);
    if ((*(float *)(frame.point_index * 0xc + points) != 0.0) || (*(float *)(frame.point_index * 0xc + points + 4) != 0.0)) {
      frame.x = *(float *)(frame.point_index * 0xc + points) - tactical_origin_x;
      frame.y = *(float *)(frame.point_index * 0xc + points + 4) - tactical_origin_y;
      frame.z = *(float *)(frame.point_index * 0xc + points + 8) - tactical_origin_z;
      if (0.0F < frame.z) {
        frame.point_abs_z = frame.z;
      }
      else {
        frame.point_abs_z = -frame.z;
      }
      if (frame.point_abs_z <= frame.half_range) {
        if (0.0F < frame.x) {
          frame.point_abs_x = frame.x;
        }
        else {
          frame.point_abs_x = -frame.x;
        }
        if (frame.point_abs_x <= frame.half_range) {
          if (0.0F < frame.y) {
            frame.point_abs_y = frame.y;
          }
          else {
            frame.point_abs_y = -frame.y;
          }
          if (frame.point_abs_y <= frame.half_range) {
            frame.vertical_depth = (int)((frame.half_range + frame.z) / frame.z_divisor);
            frame.horizontal_skew = (int)(frame.y / frame.y_horizontal_divisor);
            frame.projected_y = (int)(frame.y / frame.y_vertical_divisor);
            frame.projected_x = (int)(frame.x / frame.x_divisor);
            frame.screen_x = frame.projected_x + frame.horizontal_skew + 0x8d;
            frame.screen_y = 0xf2 - (frame.projected_y + frame.vertical_depth);
            if ((((frame.screen_x >= 0xc) && (frame.screen_x <= 0x133)) && (frame.screen_y >= 0x1e)) && (0x120 - (int)g_tex_ship_list * 2 >= frame.screen_y)) {
              frame.screen_pixel = (char *)(frame.screen_y * g_screen_width + (int)PTR_DAT_0010534c + frame.screen_x);
              awayteam_3508c(frame.screen_x,frame.screen_y,color);
              *(int *)(frame.point_index * 8 + (int)frame.previous) = frame.screen_x;
              *(int *)((int)frame.previous + frame.point_index * 8 + 4) = frame.screen_y;
            }
          }
        }
      }
    }
  }
  // The heading line occupies the four words after the five track points.
  frame.point_index = 10;
  frame.ship_position = (float *)(ship + 300);
  if (*(float *)((char *)frame.ship_position + 0x68) * tactical_direction_scale > tactical_minimum_direction) {
    frame.scaled_length = (double)(*(float *)((char *)frame.ship_position + 0x68) * tactical_direction_scale);
  }
  else {
    frame.scaled_length = 200.0;
  }
  frame.direction_length = (float)frame.scaled_length;
  runtime_b8190(&frame.offset, frame.direction_length,
                *(int *)((char *)frame.ship_position + 0x24),
                *(int *)((char *)frame.ship_position + 0x28));
  frame.x = (*frame.ship_position + frame.offset.x) - tactical_origin_x;
  frame.y = (frame.ship_position[1] + frame.offset.y) - tactical_origin_y;
  frame.z = (frame.ship_position[2] + frame.offset.z) - tactical_origin_z;
  if (0.0F < frame.z) {
    frame.direction_abs_z = frame.z;
  }
  else {
    frame.direction_abs_z = -frame.z;
  }
  if (frame.half_range < frame.direction_abs_z)
    goto erase_direction;
  if (0.0F < frame.x) {
    frame.direction_abs_x = frame.x;
  }
  else {
    frame.direction_abs_x = -frame.x;
  }
  if (frame.half_range < frame.direction_abs_x)
    goto erase_direction;
  if (0.0F < frame.y) {
    frame.direction_abs_y = frame.y;
  }
  else {
    frame.direction_abs_y = -frame.y;
  }
  if (frame.half_range >= frame.direction_abs_y)
    goto project_direction;

erase_direction:
  if (TACTICAL_HEADING_COORD(0) != 0) {
      awayteam_clip_rect_contains(TACTICAL_HEADING_COORD(0), TACTICAL_HEADING_COORD(4),
                                  TACTICAL_HEADING_COORD(8), TACTICAL_HEADING_COORD(12), 0x82);
    }
  return;

project_direction:
  frame.vertical_depth = (int)((frame.half_range + frame.z) / frame.z_divisor);
  frame.horizontal_skew = (int)(frame.y / frame.y_horizontal_divisor);
  frame.projected_y = (int)(frame.y / frame.y_vertical_divisor);
  frame.projected_x = (int)(frame.x / frame.x_divisor);
  frame.heading_x = frame.projected_x + frame.horizontal_skew + 0x8d;
  frame.heading_y = 0xf2 - (frame.projected_y + frame.vertical_depth);
  frame.x = *frame.ship_position - tactical_origin_x;
  frame.y = frame.ship_position[1] - tactical_origin_y;
  frame.z = frame.ship_position[2] - tactical_origin_z;
  if (0.0F < frame.z) {
    frame.origin_abs_z = frame.z;
  }
  else {
    frame.origin_abs_z = -frame.z;
  }
  if (frame.half_range < frame.origin_abs_z)
    goto erase_origin;
  if (0.0F < frame.x) {
    frame.origin_abs_x = frame.x;
  }
  else {
    frame.origin_abs_x = -frame.x;
  }
  if (frame.half_range < frame.origin_abs_x)
    goto erase_origin;
  if (0.0F < frame.y) {
    frame.origin_abs_y = frame.y;
  }
  else {
    frame.origin_abs_y = -frame.y;
  }
  if (frame.half_range >= frame.origin_abs_y)
    goto project_origin;

erase_origin:
  if (TACTICAL_HEADING_COORD(0) != 0) {
      awayteam_clip_rect_contains(TACTICAL_HEADING_COORD(0), TACTICAL_HEADING_COORD(4),
                                  TACTICAL_HEADING_COORD(8), TACTICAL_HEADING_COORD(12), 0x82);
    }
  return;

project_origin:
  frame.vertical_depth = (int)((frame.half_range + frame.z) / frame.z_divisor);
  frame.horizontal_skew = (int)(frame.y / frame.y_horizontal_divisor);
  frame.projected_y = (int)(frame.y / frame.y_vertical_divisor);
  frame.projected_x = (int)(frame.x / frame.x_divisor);
  frame.screen_x = frame.projected_x + frame.horizontal_skew + 0x8d;
  frame.screen_y = 0xf2 - (frame.projected_y + frame.vertical_depth);
  if (frame.heading_x < 0xc || frame.heading_x > 0x133 ||
      frame.heading_y < 0x1e || 0x120 - (int)g_tex_ship_list * 2 < frame.heading_y) {
    if (TACTICAL_HEADING_COORD(0) != 0) {
      awayteam_clip_rect_contains(TACTICAL_HEADING_COORD(0), TACTICAL_HEADING_COORD(4),
                                  TACTICAL_HEADING_COORD(8), TACTICAL_HEADING_COORD(12), 0x82);
    }
    return;
  }
  if (TACTICAL_HEADING_COORD(0) != 0) {
    awayteam_clip_rect_contains(TACTICAL_HEADING_COORD(0), TACTICAL_HEADING_COORD(4),
                                TACTICAL_HEADING_COORD(8), TACTICAL_HEADING_COORD(12), 0x82);
  }
  awayteam_clip_rect_contains(frame.screen_x,frame.screen_y,frame.heading_x,frame.heading_y,0x85);
  frame.screen_pixel = (char *)(frame.heading_y * g_screen_width + (int)PTR_DAT_0010534c + frame.heading_x);
  awayteam_3508c(frame.heading_x,frame.heading_y,color);
  TACTICAL_HEADING_COORD(0) = frame.screen_x;
  TACTICAL_HEADING_COORD(4) = frame.screen_y;
  TACTICAL_HEADING_COORD(8) = frame.heading_x;
  TACTICAL_HEADING_COORD(12) = frame.heading_y;
}

#undef TACTICAL_HEADING_COORD
#undef PTR_DAT_0010534c

extern int g_grid_dots[100];          /**< DOS 0x210f28: each torpedo's dot on the grid as x << 16 | y, 0 = none */
extern char *g_torpedoes;              /**< DOS 0x210e98: 100 torpedo records of 0x58 bytes (byte +1 active, position +0x24) */

/** Plot the active torpedoes as dots on the tactical grid: erase each old dot (colour 0x82), then draw (0xa4) and
 *  remember the new one when the torpedo is within the grid and its dot inside the grid area.
 *  @note DOS VA 0x8b3cc [asm]. */
void texture_grid_plot_torpedoes(void)
{
  int depth_px;
  int height_px;
  int height2_px;
  int x_px;
  int x;
  int y;
  int half;
  float scale_x;
  float scale_depth;
  float scale_height;
  float scale_height2;
  float dx;
  float dy;
  float dz;
  TacticalGridView *grid;
  int i;

  i = 0;
  grid = &g_grid_view;
  scale_x = grid->scale_x;
  scale_depth = grid->scale_depth;
  scale_height = grid->scale_height;
  scale_height2 = grid->scale_height2;
  half = grid->size >> 1;
  do {
    if (g_grid_dots[i] != 0)
      awayteam_3508c(g_grid_dots[i] >> 16, g_grid_dots[i] & 0xffff, 0x82);
    if (*(char *)(i * 0x58 + g_torpedoes + 1) != (char)0) {
      dx = *(float *)(i * 0x58 + g_torpedoes + 0x24) - g_grid_previous_position.x;
      dy = *(float *)(i * 0x58 + g_torpedoes + 0x28) - g_grid_previous_position.y;
      dz = *(float *)(i * 0x58 + g_torpedoes + 0x2c) - g_grid_previous_position.z;
      if (half < TEXTURE_FABS(dz) || half < TEXTURE_FABS(dx) || half < TEXTURE_FABS(dy)) {
        g_grid_dots[i] = 0;
        continue;
      }
      depth_px = (half + dz) / scale_depth;
      height_px = dy / scale_height;
      height2_px = dy / scale_height2;
      x_px = dx / scale_x;
      x = x_px + height_px + 0x8d;
      y = 0xf2 - (height2_px + depth_px);
      if (x < 0xc || x > 0x133 || y < 0x1e || 0x120 - g_grid_view.icon_size * 2 < y) {
        g_grid_dots[i] = 0;
        continue;
      }
      awayteam_3508c(x, y, 0xa4);
      g_grid_dots[i] = x << 16 | y & 0xffff;
      continue;
    }
    g_grid_dots[i] = 0;
  } while (++i < 100);
}

/** Steering commands generated during collision avoidance. */
struct CollisionSteering {
  unsigned int flags;
  float axis[3];
  float throttle;
};

/** Current and desired steering inputs followed by their six saved pairs. */
struct SteeringSamples {
  float current[4];
  float desired[4];
  byte history[0x60];
};

/** Double precision work and the single precision value returned in EAX. */
union CollisionNumber {
  double value;
  int return_bits;
  float return_float;
};

/** Scratch values for collision avoidance and impact damage. */
struct CollisionFrame {
  float smaller_radius;
  CollisionNumber arithmetic;
  int roll_negative;
  int roll_sign;
  int pitch_negative;
  int pitch_sign;
  int axis_step;
  int yaw_negative;
  int yaw_sign;
  CollisionSteering *steering;
  SteeringSamples *samples;
  float *steering_axis;
  float collision_radius;
  float separation;
  int copy_steering_history;
  byte player_ship;
  byte padding_after_player[3];
  byte automatic_steering;
  byte padding_after_steering[3];
};

/** Steer away from a nearby target and apply impact effects when their hulls overlap.
 *  @note DOS VA 0x8b634, 1587 bytes. */
void texture_collision_imminent(int ship)
{
  CollisionFrame frame;

  frame.copy_steering_history = 0;
  frame.player_ship = 0;
  frame.automatic_steering = 0;
  if ((*(int *)(ship + 0x15) >> 24) == 2) {
    frame.player_ship = 1;
  }
  if (frame.player_ship == 0 || (frame.player_ship != 0 && *(byte *)(ship + 0x554))) {
    frame.automatic_steering = 1;
  }
  else {
    if (frame.player_ship && *(byte *)(g_space_env_ptr + 0x75)) {
      frame.automatic_steering = 1;
    }
  }

  if (frame.automatic_steering) {
    frame.steering = (CollisionSteering *)(ship + 0x15c);
    frame.steering_axis = frame.steering->axis;
    if (*(int *)(ship + 0x548) != 0 && flight_8e5a1(ship, *(undefined4 *)(ship + 0x548))) {
      mono_print("Collision Imminent\n");
      *(int *)(ship + 0x7bc) = g_game_clock + 0x5af;
      *(int *)(ship + 0x7cc) = g_game_clock + 0x5af;
      *(int *)(ship + 0x7b4) = g_game_clock + 0x5af;
      *(int *)(ship + 0x7d0) = g_game_clock + 0x5af;
      texture_8c55b(ship,*(int *)(ship + 0x548) + 0x12c,frame.steering_axis);
      if ((*(uint *)&frame.steering_axis[0] & 0x7fffffff) == 0) {
        frame.steering_axis[0] = 1.0f;
      }
      if ((*(uint *)&frame.steering_axis[1] & 0x7fffffff) == 0) {
        frame.steering_axis[1] = 1.0f;
      }
      if ((*(uint *)&frame.steering_axis[2] & 0x7fffffff) == 0) {
        frame.steering_axis[2] = 1.0f;
      }
      if (*frame.steering_axis > 0.0f) {
        frame.yaw_sign = 1;
      }
      else {
        if (0.0f > *frame.steering_axis) {
          frame.yaw_negative = -1;
        }
        else {
          frame.yaw_negative = 0;
        }
        frame.yaw_sign = frame.yaw_negative;
      }
      frame.axis_step = -frame.yaw_sign * 100;
      *frame.steering_axis = (float)frame.axis_step;
      if (frame.steering_axis[1] > 0.0f) {
        frame.pitch_sign = 1;
      }
      else {
        if (0.0f > frame.steering_axis[1]) {
          frame.pitch_negative = -1;
        }
        else {
          frame.pitch_negative = 0;
        }
        frame.pitch_sign = frame.pitch_negative;
      }
      frame.axis_step = -frame.pitch_sign * 100;
      frame.steering_axis[1] = (float)frame.axis_step;
      if (frame.steering_axis[2] > 0.0f) {
        frame.roll_sign = 1;
      }
      else {
        if (0.0f > frame.steering_axis[2]) {
          frame.roll_negative = -1;
        }
        else {
          frame.roll_negative = 0;
        }
        frame.roll_sign = frame.roll_negative;
      }
      frame.axis_step = -frame.roll_sign * 100;
      frame.steering_axis[2] = (float)frame.axis_step;
      frame.steering->throttle = 100.0f;
      if (*(float *)(ship + 0x194) < *(double *)&g_collision_speed_low) {
        frame.arithmetic.value = *(float *)(ship + 0x194);
        frame.arithmetic.value = *(float *)&g_space_ratio * *(double *)&g_collision_gain_a + frame.arithmetic.value;
        *(float *)(ship + 0x194) = (float)frame.arithmetic.value;
        frame.arithmetic.value = *(float *)(ship + 0x190);
        frame.arithmetic.value = *(float *)&g_space_ratio * *(double *)&g_collision_gain_b + frame.arithmetic.value;
        *(float *)(ship + 0x190) = (float)frame.arithmetic.value;
      }
      else {
        if (*(float *)(ship + 0x194) > *(double *)&g_collision_speed_high) {
          frame.arithmetic.value = *(float *)(ship + 0x194);
          frame.arithmetic.value = frame.arithmetic.value - *(float *)&g_space_ratio * *(double *)&g_collision_gain_c;
          *(float *)(ship + 0x194) = (float)frame.arithmetic.value;
          frame.arithmetic.value = *(float *)(ship + 0x190);
          frame.arithmetic.value = frame.arithmetic.value - *(float *)&g_space_ratio * *(double *)&g_collision_gain_d;
          *(float *)(ship + 0x190) = (float)frame.arithmetic.value;
        }
        frame.steering->throttle = 0.0f;
      }

      if (*(float *)(ship + 0x2c) < *(float *)(*(int *)(ship + 0x548) + 0x2c)) {
        frame.smaller_radius = *(float *)(ship + 0x2c);
      }
      else {
        frame.smaller_radius = *(float *)(*(int *)(ship + 0x548) + 0x2c);
      }
      frame.collision_radius = frame.smaller_radius;
      frame.arithmetic.return_bits = runtime_b81ec((float *)(ship + 0x12c), (float *)(*(int *)(ship + 0x548) + 0x12c));
      frame.separation = frame.arithmetic.return_float;
      if (frame.collision_radius > frame.separation) {
        scanner_92bc8(*(undefined4 *)(ship + 0x1c),"Collision Imminent");
        if (!!(texture_8ac6f(ship))) {
          damage_shield_holding_at(*(undefined4 *)(ship + 0x564),util_random_below(5),(util_random_below(2000) + 2000));
        }
        else {
          damage_shield_holding_at(*(undefined4 *)(ship + 0x564),util_random_below(5),(util_random_below(200) + 200));
        }
        if (!!(texture_8ac6f(*(undefined4 *)(ship + 0x548)))) {
          damage_shield_holding_at(*(undefined4 *)(*(int *)(ship + 0x548) + 0x564),util_random_below(5),(util_random_below(2000) + 2000));
        }
        else {
          damage_shield_holding_at(*(undefined4 *)(*(int *)(ship + 0x548) + 0x564),util_random_below(5),(util_random_below(200) + 200));
        }
        if (frame.collision_radius > frame.separation * 2.0) {
          if (util_random_below(5) == 2) {
            fx_ship_destroyed(ship);
          }
          else {
            fx_could_create_animated(ship);
          }
          if (util_random_below(5) == 2) {
            fx_ship_destroyed(*(undefined4 *)(ship + 0x548));
          }
          else {
            fx_could_create_animated(*(undefined4 *)(ship + 0x548));
          }
        }
        else {
          fx_could_create_animated(ship);
          fx_could_create_animated(*(undefined4 *)(ship + 0x548));
        }
      }
    }
    else {
      if ((*(signed char *)(ship + 0x1c4) != (signed char)'\0') && (*(int *)(ship + 0x7d0) < (int)g_game_clock)) {
        texture_8c55b(ship,ship + 0x1b8,frame.steering_axis);
      }
    }
    /* The DOS handler keeps the immediate steering history copy disabled. */
    if (frame.copy_steering_history) {
      frame.samples = (SteeringSamples *)(ship + 0x4c8);
      memmove(frame.samples->history, frame.samples, sizeof(frame.samples->history));
      frame.samples->desired[0] = frame.steering_axis[0];
      frame.samples->desired[2] = frame.steering_axis[2];
      frame.samples->current[0] = frame.steering_axis[0];
      frame.samples->current[2] = frame.steering_axis[2];
      frame.samples->desired[1] = frame.steering_axis[1];
      frame.samples->desired[3] = frame.steering->throttle;
      frame.samples->current[1] = frame.steering_axis[1];
      frame.samples->current[3] = frame.steering->throttle;
    }
    else {
      flight_8e045((float *)(ship + 0x4c8), frame.steering_axis, frame.steering_axis + 1, frame.steering_axis + 2, &frame.steering->throttle);
    }
  }
  texture_update_ship_motion(ship, frame.automatic_steering);
}

/** World-space position or displacement in ship coordinates. */

struct Object3D;
extern "C" void vec_to_renderer(float *out, float *in);
extern "C" void object_set_angles(Object3D *object, int yaw, int pitch, int roll);
unsigned char flight_8dbbf(float *speed, float max_speed, float target);
void flight_8dcb5(int ship);
void flight_8e3f7(int motion);

extern const float ship_turn_full_range;            /**< DOS 0xfc257 */
extern const double ship_rotation_input_limit;     /**< DOS 0xfc277 */
extern const double ship_rotation_curve_scale;     /**< DOS 0xfc27f */
extern const double ship_throttle_input_limit;     /**< DOS 0xfc287 */
extern const double ship_throttle_curve_scale;     /**< DOS 0xfc28f */
extern const double ship_turn_throttle_limit;      /**< DOS 0xfc29b */
extern const double ship_turn_throttle_scale;      /**< DOS 0xfc2a3 */

/** A ship's steering input and throttle decay state. */
struct TextureShipSteering {
  unsigned reserved;
  float yaw;
  float pitch;
  float roll;
  float throttle;
  unsigned decay_mode;
};

/** Position, orientation, and operating speeds consumed by the ship update. */
struct TextureShipMotion {
  FlightVec3 position;
  FlightVec3 velocity;
  int yaw_delta;
  int pitch_delta;
  int roll_delta;
  int yaw;
  int pitch;
  int roll;
  TextureShipSteering steering;
  byte reserved_48[0x1c];
  float requested_speed;
  float speed;
  byte reserved_6c[0x10];
  float max_speed;
  byte reserved_80[8];
  int last_update_tick;
  byte reserved_8c[0x10];
};

/** One interpolated ship pose, kept in a rolling history for the renderer. */
struct TextureShipPose {
  FlightVec3 position;
  int yaw;
  int pitch;
  int roll;
};

/** Renderer and flight state used by the ship's texture update. */
struct TextureShip {
  byte reserved_00[0x2c];
  float turn_multiplier_trigger;
  byte reserved_30[0x94];
  Object3D *render_object;
  byte reserved_c8[0x64];
  TextureShipMotion motion;
  TextureShipPose trail[31];    /**< +0x1c8 most recent pose followed by 30 saved poses */
};

/** Intermediate turn-curve lookups and positions used by the ship-motion update. */
struct TextureMotionUpdate {
  float travel_distance;
  FlightVec3 displacement;
  float throttle_turn_scale;
  int throttle_turn_index;
  float target_speed_magnitude;
  float current_speed_magnitude;
  int throttle_index;
  float throttle_direction;
  int throttle_negative_or_zero;
  int throttle_sign;
  int throttle_quantized;
  int roll_index;
  int roll_negative_or_zero;
  int roll_sign;
  int yaw_index;
  int yaw_negative_or_zero;
  int yaw_sign;
  int pitch_index;
  int pitch_negative_or_zero;
  int pitch_sign;
  float fast_decay_magnitude;
  float slow_decay_magnitude;
  unsigned decay_mode;
  double adjusted_turn_scale;
  union {
    double turn_scale_product;
    int curve_step;
  };
  float turn_scale;
  int turn_index;
  int quantized;
  float bounded_speed;
  float turn_speed;
  float elapsed;
  int elapsed_ticks;
  float *axis;
  TextureShipSteering *controls;
  TextureShipMotion *motion;
  float target_speed;
  float pitch_change;
  float roll_change;
  float yaw_change;
};

/** Global ship turn speed limit. [inf] Was Ghidra DAT_00167d28 (DOS 0x167d28). */
#define ship_turn_speed_limit (*(const float *)&DAT_00167d28)
/** Global ship turn at speed. [inf] Was Ghidra DAT_00167d2c (DOS 0x167d2c). */
#define ship_turn_at_speed ((const float *)&DAT_00167d2c)
/** Global ship rotation curve. [inf] Was Ghidra DAT_00167b3c (DOS 0x167b3c). */
#define ship_rotation_curve ((const int *)&DAT_00167b3c)
/** Global ship throttle curve. [inf] Was Ghidra DAT_00167c8c (DOS 0x167c8c). */
#define ship_throttle_curve ((const float *)&DAT_00167c8c)
/** @brief Updates a ship's turn, position and renderer pose for the elapsed game time.
 *  @note DOS VA 0x8bc67, 1950 bytes. */
void texture_update_ship_motion(int ship_address, undefined4 scaled_steering)
{
  TextureMotionUpdate state;
  state.yaw_change = 0.0f;
  state.roll_change = 0.0f;
  state.pitch_change = 0.0f;
  state.target_speed = 0.0f;
  state.motion = &((TextureShip *)ship_address)->motion;
  state.controls = &state.motion->steering;
  state.axis = &state.controls->yaw;
  if ((int)g_game_clock - state.motion->last_update_tick > 0x246)
    state.elapsed_ticks = 0x246;
  else
    state.elapsed_ticks = (int)g_game_clock - state.motion->last_update_tick;
  state.elapsed = (float)(state.elapsed_ticks / *(const double *)&g_motion_tick_divisor);
  if ((signed char)scaled_steering) {
    state.turn_speed = state.motion->speed;
    state.yaw_change = state.axis[0];
    state.pitch_change = state.axis[1];
    state.roll_change = state.axis[2];
    if (state.turn_speed < ship_turn_speed_limit)
      state.bounded_speed = state.turn_speed;
    else
      state.bounded_speed = ship_turn_speed_limit;
    state.turn_speed = state.bounded_speed;
    state.quantized = (int)(state.turn_speed / ship_turn_speed_limit * ship_turn_full_range);
    if ((state.quantized >> 1) > 0)
      state.turn_index = state.quantized >> 1;
    else
      state.turn_index = -(state.quantized >> 1);
    state.turn_scale = ship_turn_at_speed[state.turn_index];
    if (((TextureShip *)ship_address)->turn_multiplier_trigger < *(const float *)&g_motion_turn_trigger) {
      state.turn_scale_product = state.turn_scale;
      state.turn_scale_product *= *(const double *)&g_motion_turn_scale;
      state.turn_scale = (float)state.turn_scale_product;
      if (1.0 > state.turn_scale)
        state.adjusted_turn_scale = state.turn_scale;
      else
        state.adjusted_turn_scale = 1.0;
      state.turn_scale = (float)state.adjusted_turn_scale;
    }
    state.yaw_change *= state.turn_scale;
    state.pitch_change *= state.turn_scale;
    state.roll_change *= state.turn_scale;
  } else {
    if (state.controls->decay_mode) {
      state.decay_mode = state.controls->decay_mode;
      switch (state.decay_mode) {
      case 1:
        state.controls->throttle -= state.controls->throttle * state.elapsed;
        if (0.0f < state.controls->throttle)
          state.slow_decay_magnitude = state.controls->throttle;
        else
          state.slow_decay_magnitude = -state.controls->throttle;
        if (state.slow_decay_magnitude < *(const double *)&g_motion_slow_decay_min) {
          state.controls->throttle = 0.0f;
          state.controls->decay_mode = 0;
        }
        break;
      case 2:
        state.controls->throttle -= state.controls->throttle * state.elapsed;
        if (0.0f < state.controls->throttle)
          state.fast_decay_magnitude = state.controls->throttle;
        else
          state.fast_decay_magnitude = -state.controls->throttle;
        if (state.fast_decay_magnitude < *(const double *)&g_motion_fast_decay_min) {
          state.controls->throttle = 0.0f;
          state.controls->decay_mode = 0;
        }
        break;
      }
      state.pitch_change = 0.0f;
      state.yaw_change = 0.0f;
      state.roll_change = 0.0f;
    }
    state.quantized = (int)(state.axis[1] / ship_rotation_input_limit * ship_rotation_curve_scale);
    if (state.quantized > 0)
      state.pitch_sign = 1;
    else {
      if (state.quantized < 0)
        state.pitch_negative_or_zero = -1;
      else
        state.pitch_negative_or_zero = 0;
      state.pitch_sign = state.pitch_negative_or_zero;
    }
    if (state.quantized > 0)
      state.pitch_index = state.quantized;
    else
      state.pitch_index = -state.quantized;
    state.curve_step = state.pitch_sign * ship_rotation_curve[state.pitch_index];
    state.pitch_change = (float)state.curve_step;
    state.quantized = (int)(state.axis[0] / ship_rotation_input_limit * ship_rotation_curve_scale);
    if (state.quantized > 0)
      state.yaw_sign = 1;
    else {
      if (state.quantized < 0)
        state.yaw_negative_or_zero = -1;
      else
        state.yaw_negative_or_zero = 0;
      state.yaw_sign = state.yaw_negative_or_zero;
    }
    if (state.quantized > 0)
      state.yaw_index = state.quantized;
    else
      state.yaw_index = -state.quantized;
    state.curve_step = state.yaw_sign * ship_rotation_curve[state.yaw_index];
    state.yaw_change = (float)state.curve_step;
    state.quantized = (int)(state.axis[2] / ship_rotation_input_limit * ship_rotation_curve_scale);
    if (state.quantized > 0)
      state.roll_sign = 1;
    else {
      if (state.quantized < 0)
        state.roll_negative_or_zero = -1;
      else
        state.roll_negative_or_zero = 0;
      state.roll_sign = state.roll_negative_or_zero;
    }
    if (state.quantized > 0)
      state.roll_index = state.quantized;
    else
      state.roll_index = -state.quantized;
    state.curve_step = state.roll_sign * ship_rotation_curve[state.roll_index];
    state.roll_change = (float)state.curve_step;
    if (*(const unsigned *)&state.controls->throttle & 0x7fffffff) {
      state.throttle_quantized = (int)(state.controls->throttle / ship_throttle_input_limit * ship_throttle_curve_scale);
      if (state.throttle_quantized > 0)
        state.throttle_sign = 1;
      else {
        if (state.throttle_quantized < 0)
          state.throttle_negative_or_zero = -1;
        else
          state.throttle_negative_or_zero = 0;
        state.throttle_sign = state.throttle_negative_or_zero;
      }
      state.throttle_direction = (float)state.throttle_sign;
      if (state.throttle_quantized > 0)
        state.throttle_index = state.throttle_quantized;
      else
        state.throttle_index = -state.throttle_quantized;
      state.target_speed = state.throttle_direction * ship_throttle_curve[state.throttle_index];
      if (0.0f < state.motion->requested_speed)
        state.current_speed_magnitude = state.motion->requested_speed;
      else
        state.current_speed_magnitude = -state.motion->requested_speed;
      if (0.0f < state.target_speed)
        state.target_speed_magnitude = state.target_speed;
      else
        state.target_speed_magnitude = -state.target_speed;
      if (state.target_speed_magnitude > state.current_speed_magnitude)
        state.target_speed -= state.target_speed * state.elapsed;
      else
        state.target_speed = state.target_speed * state.elapsed + state.target_speed;
      if (state.target_speed < *(const float *)&g_motion_min_speed)
        state.target_speed = -500.0f;
      state.motion->requested_speed = state.target_speed;
      state.quantized = (int)(state.controls->throttle / ship_turn_throttle_limit * ship_turn_throttle_scale);
      if (state.quantized > 0)
        state.throttle_turn_index = state.quantized;
      else
        state.throttle_turn_index = -state.quantized;
      state.throttle_turn_scale = ship_turn_at_speed[state.throttle_turn_index];
      state.yaw_change *= state.throttle_turn_scale;
      state.pitch_change *= state.throttle_turn_scale;
      state.roll_change *= state.throttle_turn_scale;
    }
  }

  state.motion->yaw_delta = (int)state.yaw_change;
  state.motion->pitch_delta = (int)state.pitch_change;
  state.motion->roll_delta = (int)state.roll_change;
  flight_8e3f7((int)state.motion);
  state.motion->yaw &= 0x3fff;
  state.motion->pitch &= 0x3fff;
  state.motion->roll &= 0x3fff;
  state.displacement.x = state.motion->position.x;
  state.displacement.y = state.motion->position.y;
  state.displacement.z = state.motion->position.z;
  if (flight_8dbbf(&state.motion->speed, state.motion->max_speed, state.motion->requested_speed))
    flight_8dcb5(ship_address);
  state.travel_distance = state.motion->speed * state.elapsed;
  runtime_b8190(&state.displacement, state.travel_distance, state.motion->yaw, state.motion->pitch);
  state.motion->position.x += state.displacement.x;
  state.motion->position.y += state.displacement.y;
  state.motion->position.z += state.displacement.z;
  runtime_b8190(&state.displacement, state.motion->speed, state.motion->yaw, state.motion->pitch);
  state.motion->velocity.x = state.displacement.x;
  state.motion->velocity.y = state.displacement.y;
  state.motion->velocity.z = state.displacement.z;
  vec_to_renderer((float *)((TextureShip *)ship_address)->render_object, &state.motion->position.x);
  object_set_angles(((TextureShip *)ship_address)->render_object, state.motion->yaw, state.motion->pitch, state.motion->roll);
  state.motion->last_update_tick = g_game_clock;
  memmove(&((TextureShip *)ship_address)->trail[1], &((TextureShip *)ship_address)->trail[0], 0x2d0);
  ((TextureShip *)ship_address)->trail[0].position.x = ((TextureShip *)ship_address)->motion.position.x;
  ((TextureShip *)ship_address)->trail[0].position.y = ((TextureShip *)ship_address)->motion.position.y;
  ((TextureShip *)ship_address)->trail[0].position.z = ((TextureShip *)ship_address)->motion.position.z;
  ((TextureShip *)ship_address)->trail[0].yaw = ((TextureShip *)ship_address)->motion.yaw;
  ((TextureShip *)ship_address)->trail[0].pitch = ((TextureShip *)ship_address)->motion.pitch;
  ((TextureShip *)ship_address)->trail[0].roll = ((TextureShip *)ship_address)->motion.roll;
}


#undef ship_turn_speed_limit
#undef ship_turn_at_speed
#undef ship_rotation_curve
#undef ship_throttle_curve

int texture_motion_helper_a(...);
int texture_motion_helper_b(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x8c405, 86 bytes. */
void texture_8c405(int param_1)

{
  texture_motion_helper_a(*(undefined4 *)(param_1 + 0xc4),param_1 + 300);
  texture_motion_helper_b(*(undefined4 *)(param_1 + 0xc4),*(undefined4 *)(param_1 + 0x150), *(undefined4 *)(param_1 + 0x154),*(undefined4 *)(param_1 + 0x158));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8c45b, 86 bytes. */
void texture_8c45b(int param_1)

{
  *(float *)(param_1 + 4) = *(float *)(param_1 + 0x10) + *(float *)(param_1 + 4);
  *(float *)(param_1 + 8) = *(float *)(param_1 + 0x14) + *(float *)(param_1 + 8);
  *(float *)(param_1 + 0xc) = *(float *)(param_1 + 0x18) + *(float *)(param_1 + 0xc);
  runtime_bb658(*(undefined4 *)(param_1 + 0xb0),param_1 + 4);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8c4b1, 170 bytes. */
void texture_8c4b1(uint *param_1,float param_2,float param_3,float param_4,float param_5,
                 float param_6,float param_7)

{
  float fVar1;
  
  *param_1 = runtime_b80bc(param_2 - param_5,param_3 - param_6);
  fVar1 = param_4 - param_7;
  param_7 = 0.0;
  param_4 = 0.0;
  param_1[1] = runtime_b80bc(fVar1,runtime_b81ec(&param_2,&param_5));
  *param_1 = *param_1 & 0x3fff;
  param_1[1] = param_1[1] & 0x3fff;
  return;
}

void texture_8c55b(int param_1,float *param_2,float *param_3)

{
  float local_8c;
  float local_88;
  float local_84;
  undefined1 local_7c [12];
  float local_70;
  float local_6c;
  float local_68;
  undefined1 local_64 [48];
  float local_34;
  float local_30;
  float local_2c;
  float local_28;
  float local_24;
  float local_20;
  float *local_1c;
  int local_18;
  int local_14;
  
  local_1c = (float *)(param_1 + 300);
  local_28 = *param_2 - *local_1c;
  local_24 = *(float *)(param_1 + 0x134) - param_2[2];
  local_34 = param_2[1] - *(float *)(param_1 + 0x130);
  local_30 = 0.0;
  local_2c = -local_28;
  local_20 = local_34;
  runtime_b83b8(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_64);
  runtime_b84b8(&local_70,&local_28,local_64);
  runtime_b84b8(local_7c,&local_34,local_64);
  local_28 = local_70;
  local_20 = local_68;
  local_24 = 0.0;
  local_18 = runtime_b80bc(local_70,local_68);
  *param_3 = (float)local_18;
  if ((*(float *)&g_motion_x_hi) < *param_3) {
    *param_3 = *param_3 + (*(float *)&g_motion_x_step);
  }
  if (*param_3 > (*(float *)&g_motion_x_max)) {
    *param_3 = 128.0;
  }
  else {
    if (*param_3 < (*(float *)&g_motion_x_min)) {
      *param_3 = -128.0;
    }
  }
  local_14 = runtime_b80bc(-local_6c,runtime_b8228(&local_28));
  param_3[1] = (float)local_14;
  if ((*(float *)&g_motion_y_hi) < param_3[1]) {
    param_3[1] = param_3[1] + (*(float *)&g_motion_y_step);
  }
  if (param_3[1] > (*(float *)&g_motion_y_max)) {
    param_3[1] = 128.0;
  }
  else {
    if (param_3[1] < (*(float *)&g_motion_y_min)) {
      param_3[1] = -128.0;
    }
  }
  runtime_b83b8(local_18,local_14,0,local_64);
  runtime_b84b8(&local_34,local_7c,local_64);
  param_3[2] = (float)runtime_b80bc(local_30,local_34);
  if ((*(float *)&g_motion_z_hi) < param_3[2]) {
    param_3[2] = param_3[2] + (*(float *)&g_motion_z_step);
  }
  if (param_3[2] > (*(float *)&g_motion_z_max)) {
    param_3[2] = 64.0;
  }
  else {
    if (param_3[2] < (*(float *)&g_motion_z_min)) {
      param_3[2] = -64.0;
    }
  }
  if (*param_3 > 0.0) {
    local_84 = *param_3;
  }
  else {
    local_84 = -*param_3;
  }
  if (local_84 < (*(float *)&g_motion_x_floor)) {
    *param_3 = 0.0;
  }
  if (param_3[1] > 0.0) {
    local_88 = param_3[1];
  }
  else {
    local_88 = -param_3[1];
  }
  if (local_88 < (*(float *)&g_motion_y_floor)) {
    param_3[1] = 0.0;
  }
  if (param_3[2] > 0.0) {
    local_8c = param_3[2];
  }
  else {
    local_8c = -param_3[2];
  }
  if (local_8c < (*(float *)&g_motion_z_floor)) {
    param_3[2] = 0.0;
  }
  return;
}

/** @brief Updates the player's steering and throttle from the current flight commands. */
void space_flight_keys(FlightControlState *controls)
{
  int binding_slot;
  unsigned command;
  unsigned yaw_active;
  unsigned pitch_active;
  unsigned roll_active;
  float *axes;
  unsigned manual_input;
  float throttle_fraction;
  float pitch_fraction;
  float yaw_fraction;
  float roll_fraction;
  undefined *key_event;

  // This declaration order preserves the original Watcom stack slots.
  yaw_active = false;
  pitch_active = false;
  roll_active = false;
  manual_input = false;
  key_event = 0;
  axes = controls->axes;
  key_event = key_read_struct();
  command = (unsigned)key_to_command_code((uint *)key_event);
  if (command != 0 && (command != controls->previous_command || controls->last_command_tick == 0)) {
    throttle_fraction = 0.01;
  }
  else {
    throttle_fraction = (float)(int)(g_game_clock - controls->last_command_tick) / 873.0f;
  }
  controls->last_command_tick = g_game_clock;
  throttle_fraction = throttle_fraction > 0.01 ? throttle_fraction : 0.01;
  throttle_fraction = throttle_fraction < 1.0 ? throttle_fraction : 1.0;
  if (controls->last_pitch_tick != 0) {
    pitch_fraction = (float)(int)(g_game_clock - controls->last_pitch_tick) / 873.0f;
  }
  else {
    pitch_fraction = 0.01;
  }
  if (controls->last_yaw_tick != 0) {
    yaw_fraction = (float)(int)(g_game_clock - controls->last_yaw_tick) / 873.0f;
  }
  else {
    yaw_fraction = 0.01;
  }
  if (controls->last_roll_tick != 0) {
    roll_fraction = (float)(int)(g_game_clock - controls->last_roll_tick) / 873.0f;
  }
  else {
    roll_fraction = 0.01;
  }
  pitch_fraction = pitch_fraction > 0.01 ? pitch_fraction : 0.01;
  pitch_fraction = pitch_fraction < 1.0 ? pitch_fraction : 1.0;
  yaw_fraction = yaw_fraction > 0.01 ? yaw_fraction : 0.01;
  yaw_fraction = yaw_fraction < 1.0 ? yaw_fraction : 1.0;
  roll_fraction = roll_fraction > 0.01 ? roll_fraction : 0.01;
  roll_fraction = roll_fraction < 1.0 ? roll_fraction : 1.0;
  do {
    if (!command)
      break;
    binding_slot = key_to_binding_slot(command);
    if (binding_slot != -1) {
      switch (binding_slot) {
      case 2:
        axes[2] -= roll_fraction * 100.0;
        roll_active = true;
        break;
      case 3:
        axes[2] += roll_fraction * 100.0;
        roll_active = true;
        break;
      case 0:
        axes[1] -= pitch_fraction * 100.0;
        pitch_active = true;
        break;
      case 1:
        axes[1] += pitch_fraction * 100.0;
        pitch_active = true;
        break;
      case 5:
        *axes += yaw_fraction * 100.0;
        yaw_active = true;
        break;
      case 4:
        *axes -= yaw_fraction * 100.0;
        yaw_active = true;
        break;
      case 6:
        controls->throttle += throttle_fraction * 100.0;
        controls->brake_requested = 0;
        manual_input = true;
        break;
      case 7:
        controls->throttle -= throttle_fraction * 100.0;
        controls->brake_requested = 0;
        manual_input = true;
        break;
      case 8:
        sound_cue_play(10,0);
        manual_input = true;
        controls->brake_requested = 1;
        yaw_active = false;
        pitch_active = false;
        roll_active = false;
        axes[1] = 0.0f;
        *axes = 0.0;
        axes[2] = 0.0f;
        break;
      case 9:
        if ((int)g_flightkey_deadline_a < (int)g_game_clock) {
          weapons_engaging_auto_defenses(*(undefined4 *)&g_Combat_211380->field_0xc);
          g_flightkey_deadline_a = g_game_clock + 0x123;
        }
        else {
          if (0x110d < ((int)(g_flightkey_deadline_a - g_game_clock) > 0 ? (int)(g_flightkey_deadline_a - g_game_clock) : -(int)(g_flightkey_deadline_a - g_game_clock))) {
            g_flightkey_deadline_a = g_game_clock;
          }
        }
        break;
      case 10:
        if ((int)g_flightkey_deadline_b < (int)g_game_clock) {
          weapons_target_cloaked_no(*(undefined4 *)&g_Combat_211380->field_0xc,0,0);
          g_flightkey_deadline_b = g_game_clock + 0x123;
        }
        else {
          if (0x110d < ((int)(g_flightkey_deadline_b - g_game_clock) > 0 ? (int)(g_flightkey_deadline_b - g_game_clock) : -(int)(g_flightkey_deadline_b - g_game_clock))) {
            g_flightkey_deadline_b = g_game_clock;
          }
        }
        break;
      case 0xe:
        if ((int)g_flightkey_deadline_c < (int)g_game_clock) {
          texture_grid_zoom_in();
          g_flightkey_deadline_c = g_game_clock + 0x123;
        }
        else {
          if (0x110d < ((int)(g_flightkey_deadline_c - g_game_clock) > 0 ? (int)(g_flightkey_deadline_c - g_game_clock) : -(int)(g_flightkey_deadline_c - g_game_clock))) {
            g_flightkey_deadline_c = g_game_clock;
          }
        }
        break;
      case 0xf:
        if ((int)g_flightkey_deadline_c < (int)g_game_clock) {
          texture_grid_zoom_out();
          g_flightkey_deadline_d = g_game_clock + 0x123;
        }
        else {
          if (0x110d < ((int)(g_flightkey_deadline_d - g_game_clock) > 0 ? (int)(g_flightkey_deadline_d - g_game_clock) : -(int)(g_flightkey_deadline_d - g_game_clock))) {
            g_flightkey_deadline_d = g_game_clock;
          }
        }
        break;
      case 0xb:
        if ((int)g_flightkey_deadline_e < (int)g_game_clock) {
          anim_79bf4(0);
          g_flightkey_deadline_e = g_game_clock + 0x123;
        }
        else {
          if (0x110d < ((int)(g_flightkey_deadline_e - g_game_clock) > 0 ? (int)(g_flightkey_deadline_e - g_game_clock) : -(int)(g_flightkey_deadline_e - g_game_clock))) {
            g_flightkey_deadline_e = g_game_clock;
          }
        }
        break;
      case 0xc:
        camera_8f924();
        break;
      case 0xd:
        if (*(uint *)(key_event + 4) & 3) {
          geoload_cycle_target(0xffffffff);
        }
        else {
          geoload_cycle_target(1);
        }
        break;
      }
    }
    else {
      switch (command) {
      case 0x100:
        exit_esc_menu();
        break;
      case 0x200:
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 0xc);
        break;
      case 0x300:
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 0);
        break;
      case 0x400:
        if (*(int *)&g_Combat_211380->field_0x4 != 0)
          camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0x4, 0xc);
        break;
      case 0x500:
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 0x12);
        break;
      case 0x600:
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 5);
        break;
      case 0x700:
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 7);
        break;
      case 0x800:
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 0x11);
        break;
      case 0x900:
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 9);
        break;
      case 0xa00:
        camera_8fb92((int)(*(float *)&g_space_ratio * 1380.0f));
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 0xe);
        break;
      case 0xb00:
        camera_8fb92(-(int)(*(float *)&g_space_ratio * 1380.0f));
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc, 0xe);
        break;
      case 0x3b00:
        f1_help_screen();
        break;
      case 0:
        break;
      default:
        break;
      }
    }
    if (g_flight_latch_a != 0) {
      if (g_flight_latch_b == 0) {
        g_flight_latch_b = g_game_clock + 0x110d;
        g_flightkey_deadline_f = g_game_clock + 0x48;
      }
      else {
        if (0x110d < ((int)(g_flight_latch_b - g_game_clock) > 0 ? (int)(g_flight_latch_b - g_game_clock) : -(int)(g_flight_latch_b - g_game_clock))) {
          g_flight_latch_b = g_game_clock;
        }
      }
      awayteam_save_draw_state();
      awayteam_select_font(0);
      awayteam_set_text_colors(0xad,0);
      cpputils_fill_rect(10,0x113,0x109,0x122,0);
      awayteam_33e04(10,0x113,(Menu *)0xfc34f);
      g_flightkey_flag_a = '\x01';
      awayteam_update_span_bounds(10,0x113,0x109,0x122);
      if (((int)g_flight_latch_b > (int)g_game_clock) && ((int)g_flightkey_deadline_f < (int)g_game_clock)) {
        switch (command) {
        case 0x2000:
          mono_print("Destroy");
          if (*(int *)&g_Combat_211380->field_0x4 != 0) {
            fx_ship_destroyed(*(undefined4 *)&g_Combat_211380->field_0x4);
            camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0x4,0xc);
          }
          g_flight_latch_a = 0;
          break;
        case 0x2100:
          mono_print("Fix\n");
          if (g_player_ship != 0) {
            int control_index;

            for (control_index = 0; control_index < *(int *)(g_player_ship + 0x24); control_index++) {
              int control = *(int *)(g_player_ship + 0x20) + control_index * 0x9c;
              *(undefined4 *)(control + 0x30) = *(undefined4 *)(control + 0x38);
              *(undefined4 *)(control + 0x60) = 0;
            }
          }
          g_flight_latch_a = 0;
          break;
        case 0x2e00:
          mono_print("Cloak");
          if (*(int *)&g_Combat_211380->field_0xc != 0) {
            *(byte *)(*(int *)&g_Combat_211380->field_0xc + 0x29) |= 0x20;
            camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc,0);
            if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x110) == 0) {
              fx_7c554(*(undefined4 *)&g_Combat_211380->field_0xc);
            }
            else {
              fx_7c5af(*(undefined4 *)&g_Combat_211380->field_0xc);
            }
          }
          g_flight_latch_a = 0;
          break;
        case 0x1100:
          mono_print("Warp");
          flight_combined_reactor_output(*(undefined4 *)&g_Combat_211380->field_0xc);
          g_flight_latch_b = 0;
          g_flightkey_deadline_f = 0;
          break;
        case 0x1f00:
          mono_print("Speed");
          if (*(int *)&g_Combat_211380->field_0xc != 0) {
            *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x1ac) = 0x44e10000;
            *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x1a8) = 0x4479c000;
            *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 400) = 0x4479c000;
          }
          g_flight_latch_a = 0;
          break;
        case 0x1400:
          mono_print("Torps");
          if (*(int *)&g_Combat_211380->field_0xc != 0) {
            *(undefined4 *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x564) + 0xa0) = 999;
          }
          g_flight_latch_a = 0;
          break;
        default:
          mono_print("blood key %d\n", command);
          break;
        }
      }
      if ((g_flight_latch_a == 0) || ((int)g_flight_latch_b < (int)g_game_clock)) {
        g_flight_latch_a = 0;
        g_flight_latch_b = 0;
        g_flightkey_deadline_f = 0;
        cpputils_fill_rect(10,0x113,0x109,0x122,0);
        awayteam_update_span_bounds(10,0x113,0x109,0x122);
        g_flightkey_flag_a = '\0';
      }
      awayteam_restore_draw_state();
    }
    else {
      g_flight_latch_b = 0;
      if (!!(g_flightkey_flag_a)) {
        cpputils_fill_rect(10,0x113,0x109,0x122,0);
        awayteam_update_span_bounds(10,0x113,0x109,0x122);
        g_flightkey_flag_a = '\0';
      }
    }
    command = (unsigned)key_to_command_code((uint *)key_event);
  } while (command != 0);
  if (!pitch_active) {
    if (g_flightkey_flag_b == 0) {
      g_flightkey_flag_b = g_game_clock;
    }
    throttle_fraction = (float)(int)(g_game_clock - g_flightkey_flag_b) / 582.0f;
    if (throttle_fraction >= 1.0) {
      axes[1] = 0.0f;
      g_flightkey_flag_b = 0;
    }
    else {
      axes[1] -= axes[1] * throttle_fraction;
    }
    controls->last_pitch_tick = 0;
  }
  else {
    g_flightkey_flag_b = 0;
    manual_input = true;
    controls->last_pitch_tick = g_game_clock;
  }
  if (!yaw_active) {
    if (g_flightkey_flag_c == 0) {
      g_flightkey_flag_c = g_game_clock;
    }
    throttle_fraction = (float)(int)(g_game_clock - g_flightkey_flag_c) / 582.0f;
    if (throttle_fraction >= 1.0) {
      *axes = 0.0;
      g_flightkey_flag_c = 0;
    }
    else {
      *axes -= *axes * throttle_fraction;
    }
    controls->last_yaw_tick = 0;
  }
  else {
    g_flightkey_flag_c = 0;
    manual_input = true;
    controls->last_yaw_tick = g_game_clock;
  }
  if (!roll_active) {
    if (g_flightkey_flag_d == 0) {
      g_flightkey_flag_d = g_game_clock;
    }
    throttle_fraction = (float)(int)(g_game_clock - g_flightkey_flag_d) / 582.0f;
    if (throttle_fraction >= 1.0) {
      axes[2] = 0.0f;
      g_flightkey_flag_d = 0;
    }
    else {
      axes[2] -= axes[2] * throttle_fraction;
    }
    controls->last_roll_tick = 0;
  }
  else {
    g_flightkey_flag_d = 0;
    manual_input = true;
    controls->last_roll_tick = g_game_clock;
  }
  if ((manual_input) && (*(signed char *)(*(int *)&g_Combat_211380->field_0xc + 0x554) != (signed char)'\0')) {
    int engage_panel = *(int *)(g_space_env_ptr + 0x90);

    exit_engage_command(0);
    if (*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') {
      mech_6b9c3(0);
    }
    if ((g_space_init_mode == 3) && (g_ui_mode == 7)) {
      mech_space_toggle_button(engage_panel);
    }
    else {
      *(undefined4 *)(engage_panel + 0x60) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x3c);
      *(undefined4 *)(engage_panel + 100) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x38);
    }
    if (*(signed char *)(*(int *)&g_Combat_211380->field_0xc + 0x554) == (signed char)'\0') {
      sound_cue_play(0xb,0);
    }
  }
  axes[1] = axes[1] > -100.0 ? axes[1] : -100.0;
  axes[1] = axes[1] < 100.0 ? axes[1] : 100.0;
  axes[0] = axes[0] > -100.0 ? axes[0] : -100.0;
  axes[0] = axes[0] < 100.0 ? axes[0] : 100.0;
  axes[2] = axes[2] > -100.0 ? axes[2] : -100.0;
  axes[2] = axes[2] < 100.0 ? axes[2] : 100.0;
  controls->throttle = controls->throttle > -100.0 ? controls->throttle : -100.0;
  controls->throttle = controls->throttle < 100.0 ? controls->throttle : 100.0;
  controls->previous_command = command;
  return;
}

extern undefined4 DAT_00159554;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x8db70, 79 bytes. */
void texture_8db70(int param_1)

{
  *(undefined4 *)(param_1 + 8) = 0;
  *(undefined4 *)(param_1 + 4) = 0;
  *(undefined4 *)(param_1 + 0xc) = 0;
  *(undefined4 *)(param_1 + 0x10) = 0;
  *(undefined4 *)(param_1 + 0x20) = g_util_clip_limit;
  *(undefined4 *)(param_1 + 0x18) = 0;
  return;
}
