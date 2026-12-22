/** @file texture.cpp */

#define NOPROTO_flight_smooth_value
#define NOPROTO_texture_nop
#define NOPROTO_texture_grid_init
#define NOPROTO_texture_grid_draw
#define NOPROTO_texture_grid_zoom_out
#define NOPROTO_texture_grid_zoom_in
#define NOPROTO_texture_grid_plot_torpedoes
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
int image_read_img(...);
int image_read_lbm(...);
int image_read_pcx(...);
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

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] Was Ghidra DAT_00210d60 (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] Was Ghidra DAT_00167f91 (DOS 0x167f91). */
#define g_space_menu_enabled (DAT_00167f91)

/** Lower clip bound compared against param+4 in button_press/28e39/28f0f. [inf] Was Ghidra DAT_00159554 (DOS 0x159554). */
#define g_util_clip_limit (DAT_00159554)

/** Non-zero when a ship selection is active in the space screen. [inf] Was Ghidra DAT_00167f94 (DOS 0x167f94). */
#define g_space_selection_active (DAT_00167f94)

/** Float ratio computed by spcutil_combat_loop. [inf] Was Ghidra DAT_00210e00 (DOS 0x210e00). */
#define g_space_ratio (DAT_00210e00)

/** Per-ship table passed to texture_grid_init_ship (combat ship records). [inf] Was Ghidra DAT_00167b08 (DOS 0x167b08). */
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

/** Flag tested by texture_grid_plot_ships. [inf] Was Ghidra DAT_00167ae5 (DOS 0x167ae5). */
#define g_tex_flash_b_on (DAT_00167ae5)

/** Ship list passed to screen_draw_vline when drawing ship icons. [inf] Was Ghidra DAT_00167b04 (DOS 0x167b04). */
#define g_tex_ship_list (DAT_00167b04)

/** Double lower speed threshold in texture_avoid_collision. [inf] Was Ghidra DAT_000fc204 (DOS 0xfc204). */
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

/** Runtime helper (float compare/convert) called by texture_update_ship_motion/8c405. [inf] Was Ghidra vec_to_renderer (DOS 0xbb658). */
#define texture_motion_helper_a vec_to_renderer

/** Second runtime helper called by texture_update_ship_motion/8c405. [inf] Was Ghidra object_set_angles (DOS 0xbb69c). */
#define texture_motion_helper_b object_set_angles
}

bool exit_esc_menu(void);
void exit_engage_command(undefined4 command);
void f1_help_screen(void);
undefined *key_read_struct(void);
undefined *key_to_command_code(uint *event);
int key_to_binding_slot(int command);
void camera_step_orbit(int angle);
void sound_cue_play(int cue, unsigned char flags);

int vec_to_renderer(...);
void texture_nop(void);

int crt_strnicmp(...);
int crt_strcmp(...);
int angle_atan2(float a, float b);
int vec_from_angles(...);
float vec_distance(float *a, float *b);
float vec_length(Vec3f *v);   /**< DOS 0xb8228 */
int euler_to_matrix(...);
int euler_to_matrix_zxy(...);
int vec_mul_matrix(...);
int vec_dot_sign(...);
int object_set_angles(...);
void *mem_alloc(size_t size, const char *tag, const char *file, int line);
void texture_grid_init(void);
void texture_grid_draw(void);
void texture_grid_zoom_out(void);
void texture_grid_zoom_in(void);
void texture_grid_plot_torpedoes(void);
void texture_update_ship_motion(int ship_address, char scaled_steering);

/** |x|, written out with x evaluated again in each branch (as the original). */
#define TEXTURE_FABS(x) ((x) > 0 ? (x) : -(x))

/** Percent chance (0-100) that a ship's shot hits its target (+0x548): less for a fast target (speed +0x194 / 1000),
 *  more for a large one (radius +0x2c / 2460, 0.7-1.0) and a near one (range 0-11255 gives 1.0-0.9).
 *  @note DOS VA 0x88bfa [asm]; weapons.cpp calls it. */
int texture_hit_chance(int ship)
{
  int unused;                 /**< never used; it shifts the stack slots as in the original */
  float speed_abs;
  float range_factor;
  float size_factor;
  int chance;
  float radius;

  float distance = vec_distance((float *)(ship + 0x12c), (float *)(*(int *)(ship + 0x548) + 0x12c));
  radius = *(float *)(*(int *)(ship + 0x548) + 0x2c);
  {
    float speed;

    speed = *(float *)(*(int *)(ship + 0x548) + 0x194) / 1000.0;
    size_factor = radius / 2460.0 * 0.3 + 0.7;
    range_factor = (11255.0 - distance) / 11255.0 * 0.1 + 0.9;
    speed_abs = TEXTURE_FABS(speed);
    chance = TEXTURE_FABS(1 - speed_abs * TEXTURE_FABS(1 - size_factor * range_factor)) * 100.0;
  }
  return chance;
}

/** An image loaded as a texture (0x1c bytes). */
struct TextureImage {
  int unknown_00;
  int unknown_04[2];
  int width, height;       /**< +0x0c */
  void *pixels;            /**< +0x14 */
  int unknown_18;
};

/** What the image readers of lib3d fill in (image_read_img .IMG, image_read_lbm .LBM, image_read_pcx .PCX). */
struct LoadedImage {
  short width, height;
  int unknown_04[2];
  void *palette;           /**< +0x0c allocated by the reader, freed here */
  void *pixels;            /**< +0x10 */
};

/** Loads an .IMG, .LBM or .PCX file as a texture. @return 0 when it cannot be read.
 *  @note DOS VA 0x88da0, 432 bytes. */
TextureImage *texture_load_file(char *file)
{
  LoadedImage image;
  TextureImage *texture;
  int at;
  unsigned int i;
  char extension[4];
  int error;

  texture = 0;
  if (sttng3d_file_handle_has(file,"rb") == 0) {
    return 0;
  }
  at = strlen(file) - 3;
  for (i = 0; i < 3; at++, i++) {
    extension[i] = (signed char)toupper((signed char)file[at]);
  }
  image.palette = 0;
  image.pixels = 0;
  if (crt_strnicmp(extension,"IMG",3) == 0) {
    error = image_read_img(&image);
  }
  else if (crt_strnicmp(extension,"LBM",3) == 0) {
    error = image_read_lbm(&image);
  }
  else if (crt_strnicmp(extension,"PCX",3) == 0) {
    error = image_read_pcx(&image);
  }
  if ((short)error == 0) {
    texture = (TextureImage *)mem_alloc(0x1c,(const char *)file,"..\\space\\texture.cpp",0x94);
    if (texture == 0) {
      mem_free(image.palette,"..\\space\\texture.cpp",0x98);
      return 0;
    }
    mem_free(image.palette,"..\\space\\texture.cpp",0x9c);
    texture->unknown_00 = 0;
    texture->width = image.width;
    texture->height = image.height;
    texture->pixels = image.pixels;
    texture->unknown_18 = 0;
  }
  sttng3d_close();
  return texture;
}

/** @brief Frees a texture and its pixels.
 *  @note DOS VA 0x88f50, 84 bytes. */
void texture_free(int param_1)

{
  if (*(int *)(param_1 + 0x14) != 0) {
    mem_free(*(undefined4 *)(param_1 + 0x14),"..\\space\\texture.cpp",0xae);
  }
  *(undefined4 *)(param_1 + 0x14) = 0;
  mem_free(param_1,"..\\space\\texture.cpp",0xb2);
  return;
}

/** @brief Searches a 3D mesh's material table (0x24-byte entries) for the named texture slot.
 *  @note [asm] DOS VA 0x88fa4, 100 bytes. */
struct MaterialSlot {
  undefined4 field_0x0;
  undefined4 field_0x4;
  undefined4 field_0x8;
  undefined4 tex;
  char name[0x14];
};
/** @brief Finds a mesh's material slot by name; 0 when it has none. */
int texture_find_slot(int mesh, undefined4 name)
{
  MaterialSlot *found;
  MaterialSlot *entry;

  found = (MaterialSlot *)0;
  entry = (MaterialSlot *)0;
  entry = *(MaterialSlot **)(mesh + 0xc);
  while (entry->tex != 0) {
    if (crt_strcmp(entry->name, name) == 0) {
      found = entry;
      break;
    }
    entry++;
  }
  return (int)found;
}

/** @brief Replaces a named texture on a 3D object's mesh, optionally returning the previous texture.
 *  @note [asm] DOS VA 0x89008, 88 bytes. */
void texture_replace(int obj_wrapper, undefined4 new_tex, undefined4 *old_tex_out, undefined4 name)
{
  int obj;
  int mesh;
  int entry;

  obj = *(int *)(obj_wrapper + 0x18);
  mesh = *(int *)(obj + 8);
  entry = texture_find_slot(mesh, name);
  if (entry != 0) {
    if (old_tex_out != (undefined4 *)0) {
      *old_tex_out = *(undefined4 *)(entry + 0xc);
    }
    *(undefined4 *)(entry + 0xc) = new_tex;
  }
}

/** @brief Assigns a non-null texture pointer to a named material slot on a 3D object's mesh.
 *  @note [asm] DOS VA 0x89060, 79 bytes. */
void texture_assign(int obj_wrapper, int new_tex, undefined4 name)
{
  int obj;
  int mesh;
  int entry;

  obj = *(int *)(obj_wrapper + 0x18);
  mesh = *(int *)(obj + 8);
  entry = texture_find_slot(mesh, name);
  if (entry != 0 && new_tex != 0) {
    *(int *)(entry + 0xc) = new_tex;
  }
}

/** @brief No-op stub.
 *  @note [asm] DOS VA 0x890af, 17 bytes. */
void texture_nop(void)
{
}

/** @brief Allocates and initializes an ANIMTEXTURE wrapper around a validated 'SPRT' animation asset.
 *  @note [asm] DOS VA 0x890c0, 444 bytes. */
int * texture_anim_create(int *sprt, size_t tag)
{
  int *anim;

  if (*sprt != 0x53505254) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\texture.cpp", 0x165);
    return (int *)0;
  }
  anim = (int *)mem_alloc(0x20, (const char *)tag, "..\\space\\texture.cpp", 0x16a);
  if (*(byte *)((char *)sprt + 0x84)) {
    anim[6] = (int)mem_alloc(sprt[5] * sprt[6] + 0x14, "expand", "..\\space\\texture.cpp", 0x16e);
    *(byte *)(anim + 7) = 1;
  } else {
    anim[6] = 0;
    *(byte *)(anim + 7) = 0;
  }
  if (anim == (int *)0) {
    mono_print("Could not create ANIMTEXTURE struct! \n");
    return (int *)0;
  }
  anim[2] = (int)mem_alloc(0x1c, (const char *)tag, "..\\space\\texture.cpp", 0x17d);
  if (anim[2] == 0) {
    mono_print("Could not create ANIMTEXTURE struct! \n");
    mem_free(anim, "..\\space\\texture.cpp", 0x182);
    return (int *)0;
  }
  *anim = (int)sprt;
  anim[3] = 0;
  anim[5] = 0;
  anim[4] = 0;
  *(undefined4 *)anim[2] = 0;
  *(undefined4 *)(anim[2] + 4) = 0;
  *(undefined4 *)(anim[2] + 8) = 0;
  *(int *)(anim[2] + 0xc) = sprt[5];
  *(int *)(anim[2] + 0x10) = sprt[6];
  *(undefined4 *)(anim[2] + 0x14) = *(undefined4 *)(*anim + 0x1c);
  return anim;
}

/** @brief Binds an animated texture object to a named material slot on a 3D ship mesh.
 *  @note [asm] Mac TrekGame.ppc: 0x158b64; DOS VA 0x8927c, 134 bytes. */
bool texture_bind_animation(int obj_wrapper, int anim_tex, undefined4 name)
{
  int obj;
  int mesh;
  int entry;

  obj = 0;
  mesh = 0;
  entry = 0;
  obj = *(int *)(obj_wrapper + 0x18);
  mesh = *(int *)(obj + 8);
  entry = texture_find_slot(mesh, name);
  if (entry != 0) {
    *(undefined4 *)(anim_tex + 0xc) = *(undefined4 *)(entry + 0xc);
    *(int *)(anim_tex + 4) = entry + 0xc;
    **(undefined4 **)(anim_tex + 4) = *(undefined4 *)(anim_tex + 8);
    return 1;
  }
  return 0;
}

/** @brief Advances an animated texture to its next frame when its frame timer elapses.
 *  @note [asm] DOS VA 0x89302, 281 bytes. */
int texture_anim_step(int *anim)
{
  if (anim == (int *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Cannot play null texture.\n", "..\\space\\texture.cpp", 0x1c2);
    return 0;
  }
  if (*(byte *)((char *)anim + 0x1c)) {
    image_unpack(*(undefined4 *)(*anim + 0x14), *(undefined4 *)(*anim + 0x18), *(undefined4 *)(*anim + anim[5] * 4 + 0x1c), (Menu *)anim[6]);
    *(int *)(anim[2] + 0x14) = anim[6];
  } else {
    *(undefined4 *)(anim[2] + 0x14) = *(undefined4 *)(*anim + 0x1c + anim[5] * 4);
  }
  if ((int)(anim[4] + *(int *)(*anim + 4)) < (int)g_game_clock) {
    anim[5]++;
    anim[4] = g_game_clock;
  }
  if (anim[5] < 0 || anim[5] >= *(int *)(*anim + 0xc)) {
    anim[5] = 0;
  }
  if (anim[1] != 0) {
    *(int *)anim[1] = anim[2];
  }
  return anim[5];
}

/** @brief Frees an animated texture.
 *  @note DOS VA 0x8941b, 140 bytes. */
void texture_anim_free(int param_1)

{
  if (param_1 == 0) {
    mono_print("Tried to free a null texture!\n");
  }
  else {
    if (*(int *)(param_1 + 0x18) != 0) {
      mem_free(*(undefined4 *)(param_1 + 0x18),"..\\space\\texture.cpp",0x1eb);
    }
    if (*(int *)(param_1 + 8) != 0) {
      mem_free(*(undefined4 *)(param_1 + 8),"..\\space\\texture.cpp",0x1ee);
    }
    *(undefined4 *)(param_1 + 8) = 0;
    mem_free(param_1,"..\\space\\texture.cpp",0x1f2);
  }
  return;
}

/** @brief Initializes tactical grid tracking state for all combat ships and resets grid lines.
 *  @note [asm] DOS VA 0x894b4, 167 bytes. */
void texture_grid_init(void)
{
  uint idx;
  int color;

  for (idx = 0; idx < *(uint *)g_Combat_211380; idx++) {
    color = *(int *)(&g_tex_ship_table + (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + idx * 4) + 0x15) >> 0x18) * 4);
    texture_grid_init_ship(*(undefined4 *)(&g_Combat_211380->field_0x10 + idx * 4), color, color);
  }
  memset(&DAT_002110d0, 0, 0x1a4);
  memcpy(&DAT_002110b8, (void *)(*(int *)&g_Combat_211380->field_0xc + 300), 0xc);
}

/** @brief Sets a ship's starting state on the tactical grid. */
void texture_grid_init_ship(int param_1,undefined4 param_2,undefined4 param_3)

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

/** @brief Draws the tactical grid; it flickers or fails when the sensors lack power.
 *  @note DOS VA 0x895f9, 425 bytes. */
void texture_grid_draw(void)
{
  char **ships;
  uint count;

  ships = (char **)&g_Combat_211380->field_0x10;
  count = *(uint *)g_Combat_211380;
  if (((int)(g_tex_flash_deadline_a - g_game_clock) > 0 ? (int)(g_tex_flash_deadline_a - g_game_clock) : -(int)(g_tex_flash_deadline_a - g_game_clock)) > 0xb5e) {
    g_tex_flash_deadline_a = g_game_clock;
  }
  if ((int)g_tex_flash_deadline_a < (int)g_game_clock) {
    g_tex_power_percent = ship_units08_12_percent(0);
    if ((int)g_tex_power_percent > 0x4b) {
      g_tex_power_percent = 100;
    }
    else if ((int)g_tex_power_percent < 0xf) {
      g_tex_power_percent = 0;
    }
    if ((int)g_tex_power_percent < 0x28) {
      if ((int)g_tex_power_percent < 0x1e) {
        if (g_space_anim_a) {
          g_space_anim_a = 0;
          anim_set_weapons(g_space_anim_a);
        }
      }
      g_space_selection_active = 0;
      g_space_menu_enabled = 0;
      g_tex_flash_a_on = 0;
      if (g_tex_power_percent == 0) {
        *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x28) |= 0x800000;
      }
      else {
        *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x28) |= 0x1000000;
      }
    }
    else {
      *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x28) &= ~0x800000;
      *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x28) &= ~0x1000000;
      g_space_selection_active = 1;
      g_tex_flash_a_on = 1;
    }
    g_tex_flash_deadline_a = g_game_clock + 0xb5e;
  }
  texture_draw_tactical_grid(ships,count);
  if (g_tex_flash_a_on || (int)util_random_below(100) < (int)g_tex_power_percent) {
    texture_grid_place_ships((char **)ships,count);
    texture_grid_plot_ships(ships,count);
    texture_grid_plot_torpedoes();
  }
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
  FlightVec3 position;
  int cell_count;
  int spacing;
  int line_count;
  int depth_inset;
  int depth_row;
};

/** Update the tactical grid as the ship moves and redraw its projected depth rows.
 *  @note DOS VA 0x897a2, 1193 bytes. */
void texture_draw_tactical_grid(int view, undefined4 scene)
{
  TacticalGridFrame frame;

  frame.line_count = 0;
  frame.depth_inset = 0;
  frame.depth_row = 0;
  texture_grid_erase_ships(view,scene);
  cpputils_fill_rect(0x51,0x1c,0x111,0xdc,0x82);
  while (g_tactical_grid[frame.line_count].y != 0) {
    screen_draw_hline(g_tactical_grid[frame.line_count].y, g_tactical_grid[frame.line_count].left, g_tactical_grid[frame.line_count].right,0x82);
    frame.line_count++;
  }
  memset(g_tactical_grid, 0, 35 * sizeof(TacticalGridLine));
  frame.spacing = g_tactical_grid_spacing;
  frame.cell_count = 0xc1 / frame.spacing;
  memcpy(&frame.position, (const void *)(*(int *)&g_Combat_211380->field_0xc + 0x12c), sizeof(frame.position));
  g_grid_camera_delta.x = g_grid_previous_position.x - frame.position.x;
  g_grid_camera_delta.y = g_grid_previous_position.y - frame.position.y;
  g_grid_camera_delta.z = g_grid_previous_position.z - frame.position.z;
  g_grid_offset_x -= g_grid_camera_delta.x * *(double *)&g_grid_scale_x * frame.spacing;
  {
    g_grid_offset_y -= g_grid_camera_delta.z * *(double *)&g_grid_scale_x * frame.spacing;
    g_grid_offset_depth -= g_grid_camera_delta.y / *(double *)&g_grid_scale_y * frame.spacing;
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
    for (unsigned int index = 0; index < frame.cell_count; index++) {
      screen_draw_vline(index * frame.spacing + 0x51 + g_grid_pixel_x,0x1c,0xdc,0x83);
      screen_draw_hline(index * frame.spacing + 0x1c + g_grid_pixel_y,0x51,0x111,0x83);
    }
    frame.line_count = 0;
    for (index = 0; index < (frame.cell_count >> 1); index++) {
      frame.depth_row = index * (frame.spacing >> 1) + (g_grid_pixel_depth >> 1);
      frame.depth_inset = (int)(frame.depth_row * 1.6041666);
      frame.depth_row = frame.depth_row + 0xdc;
      if (frame.depth_row >= 0xdd) {
        if (0x10a < frame.depth_row) {
          break;
        }
        g_tactical_grid[frame.line_count].left = 0x53 - frame.depth_inset;
        g_tactical_grid[frame.line_count].right = 0x10e - frame.depth_inset;
        g_tactical_grid[frame.line_count].y = frame.depth_row;
        screen_draw_hline(g_tactical_grid[frame.line_count].y, g_tactical_grid[frame.line_count].left, g_tactical_grid[frame.line_count].right,0x83);
        frame.line_count++;
        if (frame.line_count >= 0x23) {
          break;
        }
      }
    }
    g_tactical_grid[frame.line_count].y = 0;
    g_tactical_grid[frame.line_count].left = 0;
    g_tactical_grid[frame.line_count].right = 0;
    screen_draw_vline(0x51,0x1c,0xdc,0x83);
    screen_draw_vline(0x111,0x1c,0xdc,0x83);
    screen_draw_hline(0x1c,0x51,0x111,0x83);
    screen_draw_hline(0xdc,0x51,0x111,0x83);
    screen_draw_line(0x50,0xdd,6,0x10a,0x83);
    screen_draw_line(0xc6,0x10a,0x110,0xdd,0x83);
    screen_draw_line(5,0x4a,0x50,0x1d,0x83);
    screen_mark_dirty(4,0x17,0x111,0x10b);
    memcpy(&g_grid_previous_position, &frame.position, sizeof(frame.position));
  }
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

/** The part of a combat ship that draws it on the tactical grid. */
struct TacticalMark {
  byte unknown_000[0x12c];
  FlightVec3 position;                 /**< +0x12c */
  byte unknown_138[0x5d9];
  byte drawn;                          /**< +0x711 */
  byte unknown_712[2];
  union { int color; byte color_byte; }; /**< +0x714 */
  int own_color;                       /**< +0x718 */
  int x;                               /**< +0x71c: marker position on the screen */
  int y;                               /**< +0x720 */
  int unknown_724;
  int ground_y;                        /**< +0x728: foot of the marker's stem */
  FlightVec3 trail[5];                 /**< +0x72c: earlier positions, newest last */
  byte unknown_768[0x3c];
  signed char visible;                 /**< +0x7a4 */
  byte unknown_7a5[0xb];
  int next_trail_tick;                 /**< +0x7b0 */
};

/** Place each ship on the tactical grid: relative to the grid centre (the camera ship), a ship outside half the grid
 *  size or rejected by texture_ship_is_cloaked is hidden (+0x7a4 = 0); otherwise its marker rectangle (+0x71c..+0x728) is set and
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
    } else if (texture_ship_is_cloaked(ships[i])) {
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

/** @brief Draws the ships' marks and tracks on the tactical grid; the target's mark blinks.
 *  @note DOS VA 0x89ef5, 1455 bytes. */
void texture_grid_plot_ships(TacticalMark **ships, uint count)

{
  uint i;
  int wait;
  
  if ((int)(g_tex_flash_deadline_b - g_game_clock) > 0) {
    wait = g_tex_flash_deadline_b - g_game_clock;
  }
  else {
    wait = -(g_tex_flash_deadline_b - g_game_clock);
  }
  if (0x110d < wait) {
    g_tex_flash_deadline_b = g_game_clock;
  }
  for (i = 0; i < count; i++) {
    if (ships[i]->visible != (signed char)'\0') {
      if ((int)ships[i] == *(int *)&g_Combat_211380->field_0x4) {
        if (g_tex_flash_b_on != (undefined1)0) {
          screen_draw_vline(ships[i]->x, ships[i]->y + g_tex_ship_list, ships[i]->ground_y, ships[i]->color);
          cpputils_fill_rect(ships[i]->x - g_tex_ship_list, ships[i]->y - g_tex_ship_list, ships[i]->x + g_tex_ship_list, ships[i]->y + g_tex_ship_list, ships[i]->color);
        }
        else {
          screen_draw_vline(ships[i]->x, ships[i]->y + g_tex_ship_list, ships[i]->ground_y,0x85);
          cpputils_fill_rect(ships[i]->x - g_tex_ship_list, ships[i]->y - g_tex_ship_list, ships[i]->x + g_tex_ship_list, ships[i]->y + g_tex_ship_list,0x85) ;
        }
      }
      else {
        screen_draw_vline(ships[i]->x, ships[i]->y + g_tex_ship_list, ships[i]->ground_y, ships[i]->own_color);
        screen_draw_vline(ships[i]->x - g_tex_ship_list, ships[i]->y - g_tex_ship_list, ships[i]->y + g_tex_ship_list, ships[i]->color);
        screen_draw_vline(ships[i]->x + g_tex_ship_list, ships[i]->y - g_tex_ship_list, ships[i]->y + g_tex_ship_list, ships[i]->color);
        screen_draw_hline(ships[i]->y - g_tex_ship_list, ships[i]->x - g_tex_ship_list, ships[i]->x + g_tex_ship_list, ships[i]->color);
        screen_draw_hline(ships[i]->y + g_tex_ship_list, ships[i]->x - g_tex_ship_list, ships[i]->x + g_tex_ship_list, ships[i]->color);
      }
      screen_mark_dirty (ships[i]->x - g_tex_ship_list, ships[i]->y - g_tex_ship_list, ships[i]->x + g_tex_ship_list, ships[i]->ground_y);
      ships[i]->drawn = 1;
      texture_draw_tactical_track((int)ships[i],(int)ships[i]->trail, (uint)ships[i]->color_byte);
      if (ships[i]->next_trail_tick < (int)g_game_clock) {
        memmove(&ships[i]->trail[0], &ships[i]->trail[1],0x30);
        ships[i]->trail[4].x = ships[i]->position.x;
        ships[i]->trail[4].y = ships[i]->position.y;
        ships[i]->trail[4].z = ships[i]->position.z;
        ships[i]->next_trail_tick = g_game_clock + 0x123;
      }
    }
  }
  if ((int)g_game_clock > (int)g_tex_flash_deadline_b) {
    g_tex_flash_b_on = g_tex_flash_b_on ^ 1;
    g_tex_flash_deadline_b = g_game_clock + 0x48;
  }
  return;
}

/** @brief Erases ship icon markers on the tactical grid for all visible ships.
 *  @note [asm] DOS VA 0x8a4a4, 315 bytes. */
void texture_grid_erase_ships(int ships, uint count)
{
  uint idx;
  int icon_sz;
  int half_sz;

  icon_sz = g_tex_ship_list;
  half_sz = (int)g_tex_ship_list >> 1;
  for (idx = 0; idx < count; idx++) {
    if (*(signed char *)(*(int *)(idx * 4 + ships) + 0x7a4) != (signed char)'\0') {
      if (*(signed char *)(*(int *)(idx * 4 + ships) + 0x711) != (signed char)'\0') {
        screen_draw_vline(*(undefined4 *)(*(int *)(idx * 4 + ships) + 0x71c), *(int *)(*(int *)(idx * 4 + ships) + 0x720) + g_tex_ship_list, *(undefined4 *)(*(int *)(idx * 4 + ships) + 0x728), 0x82);
        cpputils_fill_rect(*(int *)(*(int *)(idx * 4 + ships) + 0x71c) - g_tex_ship_list, *(int *)(*(int *)(idx * 4 + ships) + 0x720) - g_tex_ship_list, *(int *)(*(int *)(idx * 4 + ships) + 0x71c) + g_tex_ship_list, *(int *)(*(int *)(idx * 4 + ships) + 0x720) + g_tex_ship_list, 0x82);
      }
      *(undefined1 *)(*(int *)(idx * 4 + ships) + 0x711) = 0;
    }
  }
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
      texture_grid_erase_ships(&g_Combat_211380->field_0x10, *(int *)g_Combat_211380);
    }
    g_grid_view.zoom = 2.0f;
    g_grid_view.size = g_grid_view.size * g_grid_view.zoom;
    g_grid_view.detail = g_grid_view.detail * (1.0f / g_grid_view.zoom);
    g_grid_view.scale_x = g_grid_view.zoom * g_grid_view.scale_x;
    g_grid_view.scale_depth = g_grid_view.zoom * g_grid_view.scale_depth;
    g_grid_view.scale_height = g_grid_view.zoom * g_grid_view.scale_height;
    g_grid_view.scale_height2 = g_grid_view.zoom * g_grid_view.scale_height2;
    g_grid_view.icon_size--;
    for (n = 0; (unsigned)n < *(unsigned *)g_Combat_211380; n++) {
      ship = ((char **)&g_Combat_211380->field_0x10)[n];
      marks = (int *)(ship + 0x768);
      for (i = 0; i < 5; i++)
        screen_put_pixel(marks[i * 2], marks[i * 2 + 1], 0x82);
      i = 10;
      if (marks[i] != 0)
        screen_draw_line(marks[i], marks[i + 1], marks[i + 2], marks[i + 3], 0x82);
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
      texture_grid_erase_ships(&g_Combat_211380->field_0x10, *(int *)g_Combat_211380);
    }
    g_grid_view.zoom = 0.5f;
    g_grid_view.size = g_grid_view.size * g_grid_view.zoom;
    g_grid_view.detail = g_grid_view.detail * (1.0f / g_grid_view.zoom);
    g_grid_view.scale_x = g_grid_view.zoom * g_grid_view.scale_x;
    g_grid_view.scale_depth = g_grid_view.zoom * g_grid_view.scale_depth;
    g_grid_view.scale_height = g_grid_view.zoom * g_grid_view.scale_height;
    g_grid_view.scale_height2 = g_grid_view.zoom * g_grid_view.scale_height2;
    g_grid_view.icon_size++;
    for (n = 0; (unsigned)n < *(unsigned *)g_Combat_211380; n++) {
      ship = ((char **)&g_Combat_211380->field_0x10)[n];
      marks = (int *)(ship + 0x768);
      for (i = 0; i < 5; i++)
        screen_put_pixel(marks[i * 2], marks[i * 2 + 1], 0x82);
      i = 10;
      if (marks[i] != 0)
        screen_draw_line(marks[i], marks[i + 1], marks[i + 2], marks[i + 3], 0x82);
      memset(ship + 0x72c, 0, 0x3c);
      memset(ship + 0x768, 0, 0x3c);
    }
    g_grid_turn = g_grid_turn + -0.75f;
  }
}

/** @brief Erases a single ship's tactical grid marker when the tactical display is active.
 *  @note [asm] DOS VA 0x8a9c5, 252 bytes. */
void texture_grid_erase_ship(int ship)
{
  int icon_sz;
  int half_sz;

  icon_sz = g_tex_ship_list;
  half_sz = (int)g_tex_ship_list >> 1;
  if (*(signed char *)(ship + 0x7a4) != (signed char)'\0') {
    if (*(signed char *)(ship + 0x711) != (signed char)'\0' && *(byte *)(g_space_env_ptr + 0x74) == 1 && g_ui_mode == 7) {
      screen_draw_vline(*(undefined4 *)(ship + 0x71c), *(int *)(ship + 0x720) + g_tex_ship_list, *(undefined4 *)(ship + 0x728), 0x82);
      cpputils_fill_rect(*(int *)(ship + 0x71c) - g_tex_ship_list, *(int *)(ship + 0x720) - g_tex_ship_list, *(int *)(ship + 0x71c) + g_tex_ship_list, *(int *)(ship + 0x720) + g_tex_ship_list, 0x82);
    }
    *(undefined1 *)(ship + 0x711) = 0;
    screen_mark_dirty(4, 0x17, 0x111, 0x10b);
  }
}

/** Which side of a ship a point lies on: the point relative to the ship (x, -z, y) is tested
 *  (vec_dot_sign) against three plane normals at 45 degrees, rotated by the ship's orientation (+0x150), giving
 *  bits 4, 2 and 1. weapons_torpedo_launcher_for maps 0, 1, 4 and 5 to the fore launcher.
 *  @note DOS VA 0x8aac1 [asm]. */
uint texture_ship_side_of_point(char *ship, float *point)
{
  float rel[3];
  float planes[3][3];
  float m[12];
  float normals[3][3];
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
  vec_mul_matrix(normals[0], planes[0], m);
  vec_mul_matrix(normals[1], planes[1], m);
  vec_mul_matrix(normals[2], planes[2], m);
  rel[0] = *(float *)(ship + 0x12c);
  rel[1] = *(float *)(ship + 0x130);
  rel[2] = *(float *)(ship + 0x134);
  rel[0] -= point[0];
  rel[1] -= point[1];
  rel[2] -= point[2];
  swap = rel[1];
  rel[1] = -rel[2];
  rel[2] = swap;
  if (vec_dot_sign(normals[0], rel) == 1) {
    side |= 4;
  }
  if (vec_dot_sign(normals[1], rel) == 1) {
    side |= 2;
  }
  if (vec_dot_sign(normals[2], rel) == 1) {
    side |= 1;
  }
  return side;
}

/** @brief Returns 1 if the ship is cloaked/invisible to enemy sensors.
 *  @note [asm] Mac TrekGame.ppc: 0x14b8d0; DOS VA 0x8ac6f, 104 bytes. */
char texture_ship_is_cloaked(int ship)
{
  if (*(int *)(ship + 0x110) != 0x4000) {
    return 0;
  }
  if (*(int *)(ship + 0x15) >> 0x18 == 2) {
    return 0;
  }
  if (((*(unsigned *)(ship + 0x29) & 0x20) == 0) ? 1 : 0) {
    return 0;
  }
  return 1;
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

/** Where a ship is and where it is heading (record +300). */
struct FlightBody {
  float x, y, z;
  byte unknown_0c[0x18];
  int yaw, pitch, roll;    /**< +0x24 */
  byte unknown_30[0x38];
  float speed;             /**< +0x68 */
};

/** Absolute value as the original writes it: 0 goes through the negation. */
#define TACTICAL_ABS(v) (0.0F < (v) ? (v) : -(v))

extern const TacticalProjection tactical_projection; /* DOS 0x167ae8 */
extern const float tactical_direction_scale;           /* DOS 0xfc1e4 */
extern const double tactical_minimum_direction;       /* DOS 0xfc1e8 */
extern float tactical_origin_x;                       /* DOS 0x2110b8 */
extern float tactical_origin_y;                       /* DOS 0x2110bc */
extern float tactical_origin_z;                       /* DOS 0x2110c0 */
void vec_from_angles(FlightVec3 *out, float distance, int yaw, int pitch);


/** Redraws up to five tactical track points and the ship's heading marker.
 *      if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], 0x82);
    }
    return;
param ship the ship record: its last drawn points are at +0x768 (five x, y pairs, then the ends of the heading line).
 *      if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], 0x82);
    }
    return;
param points the five new positions in space.
 *      if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], 0x82);
    }
    return;
note DOS VA 0x8acd7, 1781 bytes.
 */
void texture_draw_tactical_track(int ship, int points, unsigned char color)
{
  int *track = (int *)(ship + 0x768);
  const TacticalProjection *projection = &tactical_projection;
  int half_range = projection->range >> 1;
  float x_divisor = projection->x_divisor;
  float z_divisor = projection->z_divisor;
  float y_horizontal_divisor = projection->y_horizontal_divisor;
  float y_vertical_divisor = projection->y_vertical_divisor;
  int i;
  char *pixel;
  float x;
  float y;
  float z;
  int vertical_depth;
  int horizontal_skew;
  int projected_y;
  int projected_x;
  int screen_x;
  int screen_y;
  FlightBody *body;
  float heading_length;
  FlightVec3 offset;
  int heading_x;
  int heading_y;

  for (i = 0; i < 5; i++) {
    pixel = (char *)(PTR_DAT_0010534c + track[i * 2 + 1] * g_screen_width + track[i * 2]);
    screen_put_pixel(track[i * 2], track[i * 2 + 1], 0x82);
    if (((Vec3f *)points)[i].x == 0.0 && ((Vec3f *)points)[i].y == 0.0) {
      continue;
    }
    x = ((Vec3f *)points)[i].x - tactical_origin_x;
    y = ((Vec3f *)points)[i].y - tactical_origin_y;
    z = ((Vec3f *)points)[i].z - tactical_origin_z;
    if (TACTICAL_ABS(z) <= half_range && TACTICAL_ABS(x) <= half_range && TACTICAL_ABS(y) <= half_range) {
      vertical_depth = (int)((half_range + z) / z_divisor);
      horizontal_skew = (int)(y / y_horizontal_divisor);
      projected_y = (int)(y / y_vertical_divisor);
      projected_x = (int)(x / x_divisor);
      screen_x = projected_x + horizontal_skew + 0x8d;
      screen_y = 0xf2 - (projected_y + vertical_depth);
      if (screen_x >= 0xc && screen_x <= 0x133 && screen_y >= 0x1e && 0x120 - (int)g_tex_ship_list * 2 >= screen_y) {
        pixel = (char *)(screen_y * g_screen_width + (int)PTR_DAT_0010534c + screen_x);
        screen_put_pixel(screen_x, screen_y, color);
        track[i * 2] = screen_x;
        track[i * 2 + 1] = screen_y;
      }
    }
  }
  // The heading line occupies the four words after the five track points.
  i = 10;
  body = (FlightBody *)(ship + 300);
  heading_length = body->speed * tactical_direction_scale > tactical_minimum_direction ? body->speed * tactical_direction_scale : 200.0;
  vec_from_angles(&offset, heading_length, body->yaw, body->pitch);
  x = body->x + offset.x - tactical_origin_x;
  y = body->y + offset.y - tactical_origin_y;
  z = body->z + offset.z - tactical_origin_z;
  if (TACTICAL_ABS(z) > half_range || TACTICAL_ABS(x) > half_range || TACTICAL_ABS(y) > half_range) {
    if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], 0x82);
    }
    return;
  }
  vertical_depth = (int)((half_range + z) / z_divisor);
  horizontal_skew = (int)(y / y_horizontal_divisor);
  projected_y = (int)(y / y_vertical_divisor);
  projected_x = (int)(x / x_divisor);
  heading_x = projected_x + horizontal_skew + 0x8d;
  heading_y = 0xf2 - (projected_y + vertical_depth);
  x = body->x - tactical_origin_x;
  y = body->y - tactical_origin_y;
  z = body->z - tactical_origin_z;
  if (TACTICAL_ABS(z) > half_range || TACTICAL_ABS(x) > half_range || TACTICAL_ABS(y) > half_range) {
    if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], 0x82);
    }
    return;
  }
  vertical_depth = (int)((half_range + z) / z_divisor);
  horizontal_skew = (int)(y / y_horizontal_divisor);
  projected_y = (int)(y / y_vertical_divisor);
  projected_x = (int)(x / x_divisor);
  screen_x = projected_x + horizontal_skew + 0x8d;
  screen_y = 0xf2 - (projected_y + vertical_depth);
  if (heading_x < 0xc || heading_x > 0x133 || heading_y < 0x1e || 0x120 - (int)g_tex_ship_list * 2 < heading_y) {
    if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], 0x82);
    }
    return;
  }
  if (track[i] != 0) {
    screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], 0x82);
  }
  screen_draw_line(screen_x, screen_y, heading_x, heading_y, 0x85);
  pixel = (char *)(heading_y * g_screen_width + (int)PTR_DAT_0010534c + heading_x);
  screen_put_pixel(heading_x, heading_y, color);
  track[i] = screen_x;
  track[i + 1] = screen_y;
  track[i + 2] = heading_x;
  track[i + 3] = heading_y;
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
      screen_put_pixel(g_grid_dots[i] >> 16, g_grid_dots[i] & 0xffff, 0x82);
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
      screen_put_pixel(x, y, 0xa4);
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
void texture_avoid_collision(int ship)
{
  CollisionFrame frame;

  frame.copy_steering_history = 0;
  frame.player_ship = 0;
  frame.automatic_steering = 0;
  if ((*(int *)(ship + 0x15) >> 24) == 2) {
    frame.player_ship = 1;
  }
  if ((!frame.player_ship || (frame.player_ship && *(byte *)(ship + 0x554))) ||
      (frame.player_ship && *(byte *)(g_space_env_ptr + 0x75))) {
    frame.automatic_steering = 1;
  }

  if (frame.automatic_steering) {
    frame.steering = (CollisionSteering *)(ship + 0x15c);
    frame.steering_axis = frame.steering->axis;
    if (*(int *)(ship + 0x548) != 0 && flight_ships_too_close(ship, *(undefined4 *)(ship + 0x548))) {
      mono_print("Collision Imminent\n");
      *(int *)(ship + 0x7bc) = g_game_clock + 0x5af;
      *(int *)(ship + 0x7cc) = g_game_clock + 0x5af;
      *(int *)(ship + 0x7b4) = g_game_clock + 0x5af;
      *(int *)(ship + 0x7d0) = g_game_clock + 0x5af;
      texture_turn_towards(ship,*(int *)(ship + 0x548) + 0x12c,frame.steering_axis);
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
        *(float *)(ship + 0x194) += *(float *)&g_space_ratio * *(double *)&g_collision_gain_a;
        *(float *)(ship + 0x190) += *(float *)&g_space_ratio * *(double *)&g_collision_gain_b;
      }
      else {
        if (*(float *)(ship + 0x194) > *(double *)&g_collision_speed_high) {
          *(float *)(ship + 0x194) -= *(float *)&g_space_ratio * *(double *)&g_collision_gain_c;
          *(float *)(ship + 0x190) -= *(float *)&g_space_ratio * *(double *)&g_collision_gain_d;
        }
        frame.steering->throttle = 0.0f;
      }

      frame.collision_radius = *(float *)(ship + 0x2c) < *(float *)(*(int *)(ship + 0x548) + 0x2c) ? *(float *)(ship + 0x2c) : *(float *)(*(int *)(ship + 0x548) + 0x2c);
      frame.separation = vec_distance((float *)(ship + 0x12c), (float *)(*(int *)(ship + 0x548) + 0x12c));
      if (frame.collision_radius > frame.separation) {
        scanner_add_message(*(undefined4 *)(ship + 0x1c),"Collision Imminent");
        if (!!(texture_ship_is_cloaked(ship))) {
          damage_apply_beam_hit(*(undefined4 *)(ship + 0x564),util_random_below(5),(util_random_below(2000) + 2000));
        }
        else {
          damage_apply_beam_hit(*(undefined4 *)(ship + 0x564),util_random_below(5),(util_random_below(200) + 200));
        }
        if (!!(texture_ship_is_cloaked(*(undefined4 *)(ship + 0x548)))) {
          damage_apply_beam_hit(*(undefined4 *)(*(int *)(ship + 0x548) + 0x564),util_random_below(5),(util_random_below(2000) + 2000));
        }
        else {
          damage_apply_beam_hit(*(undefined4 *)(*(int *)(ship + 0x548) + 0x564),util_random_below(5),(util_random_below(200) + 200));
        }
        if (frame.collision_radius > frame.separation * 2.0) {
          if (util_random_below(5) == 2) {
            fx_ship_destroyed(ship);
          }
          else {
            fx_explosion_start(ship);
          }
          if (util_random_below(5) == 2) {
            fx_ship_destroyed(*(undefined4 *)(ship + 0x548));
          }
          else {
            fx_explosion_start(*(undefined4 *)(ship + 0x548));
          }
        }
        else {
          fx_explosion_start(ship);
          fx_explosion_start(*(undefined4 *)(ship + 0x548));
        }
      }
    }
    else {
      if ((*(signed char *)(ship + 0x1c4) != (signed char)'\0') && (*(int *)(ship + 0x7d0) < (int)g_game_clock)) {
        texture_turn_towards(ship,ship + 0x1b8,frame.steering_axis);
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
      flight_smooth_controls((float *)(ship + 0x4c8), frame.steering_axis, frame.steering_axis + 1, frame.steering_axis + 2, &frame.steering->throttle);
    }
  }
  texture_update_ship_motion(ship, frame.automatic_steering);
}

/** World-space position or displacement in ship coordinates. */

struct Object3D;
extern "C" void vec_to_renderer(float *out, float *in);
extern "C" void object_set_angles(Object3D *object, int yaw, int pitch, int roll);
unsigned char flight_smooth_value(float *speed, float max_speed, float target);
void flight_update_engine_draw(int ship);
void flight_apply_rotation(int motion);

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
/** Size and sign of a number, as the original's macros evaluate them. */
#define MOTION_ABS(x) ((x) > 0 ? (x) : -(x))
#define MOTION_FABS(x) (0.0f < (x) ? (x) : -(x))
#define MOTION_SIGN(x) ((x) > 0 ? 1 : ((x) < 0 ? -1 : 0))

/** Global ship throttle curve. [inf] Was Ghidra DAT_00167c8c (DOS 0x167c8c). */
#define ship_throttle_curve ((const float *)&DAT_00167c8c)
/** @brief Updates a ship's turn, position and renderer pose for the elapsed game time.
 *  @note DOS VA 0x8bc67, 1950 bytes. */
void texture_update_ship_motion(int ship_address, char scaled_steering)
{
  float travel_distance;
  float throttle_turn_scale;
  float throttle_direction;
  int throttle_quantized;
  float turn_scale;
  int quantized;
  float turn_speed;
  float elapsed;
  FlightVec3 displacement;
  float *axis;
  TextureShipSteering *controls;
  TextureShipMotion *motion;
  float target_speed;
  float pitch_change;
  float roll_change;
  float yaw_change;

  yaw_change = 0.0f;
  roll_change = 0.0f;
  pitch_change = 0.0f;
  target_speed = 0.0f;
  motion = &((TextureShip *)ship_address)->motion;
  controls = &motion->steering;
  axis = &controls->yaw;
  elapsed = ((int)g_game_clock - motion->last_update_tick > 0x246 ? 0x246 : (int)g_game_clock - motion->last_update_tick) / *(const double *)&g_motion_tick_divisor;
  if (scaled_steering) {
    turn_speed = motion->speed;
    yaw_change = axis[0];
    pitch_change = axis[1];
    roll_change = axis[2];
    turn_speed = turn_speed < ship_turn_speed_limit ? turn_speed : ship_turn_speed_limit;
    quantized = (int)(turn_speed / ship_turn_speed_limit * ship_turn_full_range);
    turn_scale = ship_turn_at_speed[MOTION_ABS(quantized >> 1)];
    if (((TextureShip *)ship_address)->turn_multiplier_trigger < *(const float *)&g_motion_turn_trigger) {
      turn_scale *= *(const double *)&g_motion_turn_scale;
      turn_scale = 1.0 > turn_scale ? turn_scale : 1.0;
    }
    yaw_change *= turn_scale;
    pitch_change *= turn_scale;
    roll_change *= turn_scale;
  } else {
    if (controls->decay_mode) {
      switch (controls->decay_mode) {
      case 1:
        controls->throttle -= controls->throttle * elapsed;
        if (MOTION_FABS(controls->throttle) < *(const double *)&g_motion_slow_decay_min) {
          controls->throttle = 0.0f;
          controls->decay_mode = 0;
        }
        break;
      case 2:
        controls->throttle -= controls->throttle * elapsed;
        if (MOTION_FABS(controls->throttle) < *(const double *)&g_motion_fast_decay_min) {
          controls->throttle = 0.0f;
          controls->decay_mode = 0;
        }
        break;
      }
      pitch_change = 0.0f;
      yaw_change = 0.0f;
      roll_change = 0.0f;
    }
    quantized = (int)(axis[1] / ship_rotation_input_limit * ship_rotation_curve_scale);
    pitch_change = MOTION_SIGN(quantized) * ship_rotation_curve[MOTION_ABS(quantized)];
    quantized = (int)(axis[0] / ship_rotation_input_limit * ship_rotation_curve_scale);
    yaw_change = MOTION_SIGN(quantized) * ship_rotation_curve[MOTION_ABS(quantized)];
    quantized = (int)(axis[2] / ship_rotation_input_limit * ship_rotation_curve_scale);
    roll_change = MOTION_SIGN(quantized) * ship_rotation_curve[MOTION_ABS(quantized)];
    if (*(const unsigned *)&controls->throttle & 0x7fffffff) {
      throttle_quantized = (int)(controls->throttle / ship_throttle_input_limit * ship_throttle_curve_scale);
      throttle_direction = MOTION_SIGN(throttle_quantized);
      target_speed = throttle_direction * ship_throttle_curve[MOTION_ABS(throttle_quantized)];
      if (MOTION_FABS(target_speed) > MOTION_FABS(motion->requested_speed))
        target_speed -= target_speed * elapsed;
      else
        target_speed += target_speed * elapsed;
      if (target_speed < *(const float *)&g_motion_min_speed)
        target_speed = -500.0f;
      motion->requested_speed = target_speed;
      quantized = (int)(controls->throttle / ship_turn_throttle_limit * ship_turn_throttle_scale);
      throttle_turn_scale = ship_turn_at_speed[MOTION_ABS(quantized)];
      yaw_change *= throttle_turn_scale;
      pitch_change *= throttle_turn_scale;
      roll_change *= throttle_turn_scale;
    }
  }

  motion->yaw_delta = (int)yaw_change;
  motion->pitch_delta = (int)pitch_change;
  motion->roll_delta = (int)roll_change;
  flight_apply_rotation((int)motion);
  motion->yaw &= 0x3fff;
  motion->pitch &= 0x3fff;
  motion->roll &= 0x3fff;
  displacement.x = motion->position.x;
  displacement.y = motion->position.y;
  displacement.z = motion->position.z;
  if (flight_smooth_value(&motion->speed, motion->max_speed, motion->requested_speed))
    flight_update_engine_draw(ship_address);
  travel_distance = motion->speed * elapsed;
  vec_from_angles(&displacement, travel_distance, motion->yaw, motion->pitch);
  motion->position.x += displacement.x;
  motion->position.y += displacement.y;
  motion->position.z += displacement.z;
  vec_from_angles(&displacement, motion->speed, motion->yaw, motion->pitch);
  motion->velocity.x = displacement.x;
  motion->velocity.y = displacement.y;
  motion->velocity.z = displacement.z;
  vec_to_renderer((float *)((TextureShip *)ship_address)->render_object, &motion->position.x);
  object_set_angles(((TextureShip *)ship_address)->render_object, motion->yaw, motion->pitch, motion->roll);
  motion->last_update_tick = g_game_clock;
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
/** @brief Syncs a ship's position and Euler angles into its 3D render object.
 *  @note [asm] DOS VA 0x8c405, 86 bytes. */
void texture_sync_ship_model(int ship)
{
  int motion;

  motion = ship + 300;
  texture_motion_helper_a(*(undefined4 *)(ship + 0xc4), motion);
  texture_motion_helper_b(*(undefined4 *)(ship + 0xc4), *(undefined4 *)(motion + 0x24), *(undefined4 *)(motion + 0x28), *(undefined4 *)(motion + 0x2c));
}

/** @brief Moves a billboard by its velocity.
 *  @note DOS VA 0x8c45b, 86 bytes. */
void texture_move_billboard(int param_1)

{
  *(float *)(param_1 + 4) = *(float *)(param_1 + 0x10) + *(float *)(param_1 + 4);
  *(float *)(param_1 + 8) = *(float *)(param_1 + 0x14) + *(float *)(param_1 + 8);
  *(float *)(param_1 + 0xc) = *(float *)(param_1 + 0x18) + *(float *)(param_1 + 0xc);
  vec_to_renderer(*(undefined4 *)(param_1 + 0xb0),param_1 + 4);
  return;
}

/** @brief Computes masked 14-bit yaw and pitch angles from one point to another.
 *  @note [asm] DOS VA 0x8c4b1, 170 bytes. */
void texture_angles_to_point(uint *out_angles, Vec3f from, Vec3f to)
{
  float dx;
  float dy;

  dx = from.x - to.x;
  dy = from.y - to.y;
  *out_angles = angle_atan2(dx, dy);
  dx = from.z - to.z;
  from.z = to.z = 0.0f;
  dy = vec_distance(&from.x, &to.x);
  out_angles[1] = angle_atan2(dx, dy);
  *out_angles &= 0x3fff;
  out_angles[1] &= 0x3fff;
}

/** Turn (yaw, pitch, roll) that brings a ship towards a point, at most 128, 128 and 64 units a step; steps below 32 become 0.
 *  @note DOS VA 0x8c55b, 785 bytes. */
void texture_turn_towards(int ship, Vec3f *target, float *angles)
{
  FlightBody *body = (FlightBody *)(ship + 300);
  Vec3f ahead;
  Vec3f side;
  Vec3f ahead_local;
  Vec3f side_local;
  float matrix[12];
  int yaw;
  int pitch;

  ahead.x = target->x - body->x;
  ahead.y = body->z - target->z;
  ahead.z = target->y - body->y;
  side.x = ahead.z;
  side.y = 0;
  side.z = -ahead.x;
  euler_to_matrix_zxy(body->yaw, body->pitch, body->roll, matrix);
  vec_mul_matrix(&ahead_local, &ahead, matrix);
  vec_mul_matrix(&side_local, &side, matrix);
  ahead.x = ahead_local.x;
  ahead.z = ahead_local.z;
  ahead.y = 0;
  yaw = angle_atan2(ahead_local.x, ahead_local.z);
  angles[0] = yaw;
  if (angles[0] > 8192.0F) {
    angles[0] += -16384.0F;
  }
  if (angles[0] > 128.0F) {
    angles[0] = 128.0F;
  }
  else if (angles[0] < -128.0F) {
    angles[0] = -128.0F;
  }
  pitch = angle_atan2(-ahead_local.y, vec_length(&ahead));
  angles[1] = pitch;
  if (angles[1] > 8192.0F) {
    angles[1] += -16384.0F;
  }
  if (angles[1] > 128.0F) {
    angles[1] = 128.0F;
  }
  else if (angles[1] < -128.0F) {
    angles[1] = -128.0F;
  }
  euler_to_matrix_zxy(yaw, pitch, 0, matrix);
  vec_mul_matrix(&side, &side_local, matrix);
  angles[2] = angle_atan2(side.y, side.x);
  if (angles[2] > 8192.0F) {
    angles[2] += -16384.0F;
  }
  if (angles[2] > 64.0F) {
    angles[2] = 64.0F;
  }
  else if (angles[2] < -64.0F) {
    angles[2] = -64.0F;
  }
  if (TACTICAL_ABS(angles[0]) < 32.0F) {
    angles[0] = 0;
  }
  if (TACTICAL_ABS(angles[1]) < 32.0F) {
    angles[1] = 0;
  }
  if (TACTICAL_ABS(angles[2]) < 32.0F) {
    angles[2] = 0;
  }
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
          weapons_fire_phasers(*(undefined4 *)&g_Combat_211380->field_0xc);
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
          weapons_fire_torpedo(*(undefined4 *)&g_Combat_211380->field_0xc,0,0);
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
          anim_toggle_full_view(0);
          g_flightkey_deadline_e = g_game_clock + 0x123;
        }
        else {
          if (0x110d < ((int)(g_flightkey_deadline_e - g_game_clock) > 0 ? (int)(g_flightkey_deadline_e - g_game_clock) : -(int)(g_flightkey_deadline_e - g_game_clock))) {
            g_flightkey_deadline_e = g_game_clock;
          }
        }
        break;
      case 0xc:
        camera_auto_cycle();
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
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0xc);
        break;
      case 0x300:
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0);
        break;
      case 0x400:
        if (*(int *)&g_Combat_211380->field_0x4 != 0)
          camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0x4, 0xc);
        break;
      case 0x500:
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0x12);
        break;
      case 0x600:
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 5);
        break;
      case 0x700:
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 7);
        break;
      case 0x800:
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0x11);
        break;
      case 0x900:
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 9);
        break;
      case 0xa00:
        camera_step_orbit((int)(*(float *)&g_space_ratio * 1380.0f));
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0xe);
        break;
      case 0xb00:
        camera_step_orbit(-(int)(*(float *)&g_space_ratio * 1380.0f));
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0xe);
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
      screen_save_text_state();
      screen_select_font(0);
      screen_set_text_colors(0xad,0);
      cpputils_fill_rect(10,0x113,0x109,0x122,0);
      screen_draw_string(10,0x113,(Menu *)"<C>loak <T>orps <D>estroy <F>ix <W>arp <S>peed");
      g_flightkey_flag_a = '\x01';
      screen_mark_dirty(10,0x113,0x109,0x122);
      if (((int)g_flight_latch_b > (int)g_game_clock) && ((int)g_flightkey_deadline_f < (int)g_game_clock)) {
        switch (command) {
        case 0x2000:
          mono_print("Destroy");
          if (*(int *)&g_Combat_211380->field_0x4 != 0) {
            fx_ship_destroyed(*(undefined4 *)&g_Combat_211380->field_0x4);
            camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0x4,0xc);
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
            camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc,0);
            if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x110) == 0) {
              fx_cloak_begin(*(undefined4 *)&g_Combat_211380->field_0xc);
            }
            else {
              fx_decloak_begin(*(undefined4 *)&g_Combat_211380->field_0xc);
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
        screen_mark_dirty(10,0x113,0x109,0x122);
        g_flightkey_flag_a = '\0';
      }
      screen_restore_text_state();
    }
    else {
      g_flight_latch_b = 0;
      if (!!(g_flightkey_flag_a)) {
        cpputils_fill_rect(10,0x113,0x109,0x122,0);
        screen_mark_dirty(10,0x113,0x109,0x122);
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
      mech_toggle_tactical_delegate(0);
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
/** @brief Clears a flight smoothing record. [inf]
 *  @note DOS VA 0x8db70, 79 bytes. */
void texture_flight_history_init(int param_1)

{
  *(undefined4 *)(param_1 + 8) = 0;
  *(undefined4 *)(param_1 + 4) = 0;
  *(undefined4 *)(param_1 + 0xc) = 0;
  *(undefined4 *)(param_1 + 0x10) = 0;
  *(undefined4 *)(param_1 + 0x20) = g_util_clip_limit;
  *(undefined4 *)(param_1 + 0x18) = 0;
  return;
}
