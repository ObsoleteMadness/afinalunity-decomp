/** @file weapons.cpp */

#define NOPROTO_weapons_torpedo_creation_failed
#define NOPROTO_weapons_85b0f
#define NOPROTO_weapons_target_cloaked_no
#define NOPROTO_weapons_868ee
#define NOPROTO_texture_8ac6f

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "math3d.h"
#include "tactics.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Sound volume setting (read by adminmnu_get_dat_102ac4 / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Space animation selector, 0 = none (passed to anim_794f3). [inf] Was Ghidra DAT_00210d60 (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Space effect mode passed to fx_7a025; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Block read/written with the save game by space_81ab1/bad_file_load (4 bytes). [inf] Was Ghidra DAT_00210e94 (DOS 0x210e94). */
#define g_space_saved_block (DAT_00210e94)

/** Float ratio computed by spcutil_827c4. [inf] Was Ghidra DAT_00210e00 (DOS 0x210e00). */
#define g_space_ratio (DAT_00210e00)

/** Non-zero when the space HUD state is active (spcutil_827c4/82ca1). [inf] Was Ghidra DAT_00210e90 (DOS 0x210e90). */
#define g_space_flag_e90 (DAT_00210e90)

/** Weapons state block (0x2260 bytes, allocated once). [dec] Was Ghidra DAT_00210e98 (DOS 0x210e98). */
#define g_weapons_state (DAT_00210e98)

/** Float threshold of the converted value in weapons_target_cloaked_no. [inf] Was Ghidra DAT_000fbc73 (DOS 0xfbc73). */
#define g_weapons_cloak_threshold (DAT_000fbc73)

/** Float offset added to the aft positive speed. [inf] Was Ghidra DAT_000fbca0 (DOS 0xfbca0). */
#define g_weapons_speed_offset_aft_pos (DAT_000fbca0)

/** Float limit for the aft positive speed. [inf] Was Ghidra DAT_000fbca4 (DOS 0xfbca4). */
#define g_weapons_speed_limit_aft_pos (DAT_000fbca4)

/** Float offset/limit for the aft negative speed. [inf] Was Ghidra DAT_000fbcae (DOS 0xfbcae). */
#define g_weapons_speed_limit_aft_neg (DAT_000fbcae)

/** Float offset added to the fore negative speed. [inf] Was Ghidra DAT_000fbcb9 (DOS 0xfbcb9). */
#define g_weapons_speed_offset_fore_neg (DAT_000fbcb9)

/** Float limit for the fore negative speed. [inf] Was Ghidra DAT_000fbcbd (DOS 0xfbcbd). */
#define g_weapons_speed_limit_fore_neg (DAT_000fbcbd)

/** Float offset/limit for the fore positive speed. [inf] Was Ghidra DAT_000fbcc8 (DOS 0xfbcc8). */
#define g_weapons_speed_limit_fore_pos (DAT_000fbcc8)

/** Double distance beyond which weapon audio is silent. [inf] Was Ghidra DAT_000fbcd4 (DOS 0xfbcd4). */
#define g_weapons_audio_max_distance (DAT_000fbcd4)

/** Double range used to scale the weapon audio level by distance. [inf] Was Ghidra DAT_000fbcdc (DOS 0xfbcdc). */
#define g_weapons_audio_range (DAT_000fbcdc)

/** Float multiplier of the target's radius for the range test in weapons_868ee. [inf] Was Ghidra DAT_000fbce4 (DOS 0xfbce4). */
#define g_weapons_range_scale (DAT_000fbce4)

/** Float minimum distance for auto-defense fire. [inf] Was Ghidra DAT_000fbd0e (DOS 0xfbd0e). */
#define g_autodefense_min_distance (DAT_000fbd0e)

/** Double scale applied to the beam length. [inf] Was Ghidra DAT_000fbd26 (DOS 0xfbd26). */
#define g_autodefense_scale (DAT_000fbd26)

/** Double maximum distance for auto-defense fire. [inf] Was Ghidra DAT_000fbd2e (DOS 0xfbd2e). */
#define g_autodefense_max_distance (DAT_000fbd2e)

/** Double range used for the auto-defense audio level. [inf] Was Ghidra DAT_000fbd36 (DOS 0xfbd36). */
#define g_autodefense_audio_range (DAT_000fbd36)

/** Phaser bank A primary data table (weapons_could_load_phaser selects pairs by ship class). [inf] Was Ghidra DAT_00167858 (DOS 0x167858). */
#define g_phaser_bank_a_primary (DAT_00167858)

/** Phaser bank A secondary table. [inf] Was Ghidra DAT_0016787c (DOS 0x16787c). */
#define g_phaser_bank_a_secondary (DAT_0016787c)

/** Phaser bank B primary table. [inf] Was Ghidra DAT_001677ec (DOS 0x1677ec). */
#define g_phaser_bank_b_primary (DAT_001677ec)

/** Phaser bank B secondary table. [inf] Was Ghidra DAT_00167810 (DOS 0x167810). */
#define g_phaser_bank_b_secondary (DAT_00167810)

/** Phaser bank C primary table. [inf] Was Ghidra DAT_00167780 (DOS 0x167780). */
#define g_phaser_bank_c_primary (DAT_00167780)

/** Phaser bank C secondary table. [inf] Was Ghidra DAT_001677a4 (DOS 0x1677a4). */
#define g_phaser_bank_c_secondary (DAT_001677a4)

/** Phaser bank D primary table. [inf] Was Ghidra DAT_00167930 (DOS 0x167930). */
#define g_phaser_bank_d_primary (DAT_00167930)

/** Phaser bank D secondary table. [inf] Was Ghidra DAT_00167954 (DOS 0x167954). */
#define g_phaser_bank_d_secondary (DAT_00167954)

/** Phaser bank E primary table. [inf] Was Ghidra DAT_0016799c (DOS 0x16799c). */
#define g_phaser_bank_e_primary (DAT_0016799c)

/** Phaser bank E secondary table. [inf] Was Ghidra DAT_001679c0 (DOS 0x1679c0). */
#define g_phaser_bank_e_secondary (DAT_001679c0)

/** Phaser bank F primary table. [inf] Was Ghidra DAT_001678c4 (DOS 0x1678c4). */
#define g_phaser_bank_f_primary (DAT_001678c4)

/** Phaser bank F secondary table. [inf] Was Ghidra DAT_001678e8 (DOS 0x1678e8). */
#define g_phaser_bank_f_secondary (DAT_001678e8)

/** Phaser bank G primary table. [inf] Was Ghidra DAT_00167a50 (DOS 0x167a50). */
#define g_phaser_bank_g_primary (DAT_00167a50)

/** Phaser bank G secondary table. [inf] Was Ghidra DAT_00167a08 (DOS 0x167a08). */
#define g_phaser_bank_g_secondary (DAT_00167a08)

/** Phaser bank H primary table. [inf] Was Ghidra DAT_00167abc (DOS 0x167abc). */
#define g_phaser_bank_h_primary (DAT_00167abc)

/** Phaser bank H secondary table. [inf] Was Ghidra DAT_00167a74 (DOS 0x167a74). */
#define g_phaser_bank_h_secondary (DAT_00167a74)
int runtime_b82c0(...);
int runtime_b84b8(...);
int runtime_ba96c(...);
void weapons_torpedo_creation_failed(void);
void weapons_85b0f(void);

int crt_rand(...);
int runtime_b0b03(...);
int runtime_b8004(...);
int runtime_b80bc(...);
int runtime_b8190(...);
int runtime_b81ec(...);
int runtime_b8228(...);
int runtime_b83b8(...);
int runtime_b8510(...);
int runtime_b968c(...);
int runtime_ba4a4(...);
int runtime_baacc(...);
int runtime_bb504(...);
int runtime_bb658(...);
void weapons_target_cloaked_no(int firing_ship, char target_lock, int spread);
void weapons_868ee(void);

void weapons_8561c(int param_1,int param_2,undefined4 param_3);
bool texture_8ac6f(int ship);
/** Three floats copied as one value. */
struct Vec3 { float v[3]; };
extern Vec3 g_axis_a;   /**< DOS 0x167768: (256, 0, 0), the x axis for weapons_matrix_to_angles */
extern Vec3 g_axis_b;   /**< DOS 0x167774: (0, 0, 256), the z axis */

/** A space-panel item (0x14 bytes); +0x10 is its label text. */
struct PanelItem {
  char pad[0x10];
  char *text;
};

/** The part of an engineering unit a gauge reads. */
struct GaugeUnit {
  char pad[0x30];
  int level;             /**< +0x30: current level */
  int pad34;
  int max;               /**< +0x38: maximum level */
};

/** A combat-panel status gauge (0x30 bytes). */
struct StatusGauge {
  int value;             /**< +0x00: the value shown */
  int prev;              /**< +0x04: the value last drawn */
  int pad[9];
  GaugeUnit *unit;       /**< +0x2c: the unit it shows */
};

/** The combat panel's items and gauges, in the space environment. */
struct CombatPanel {
  char pad[0x84];
  PanelItem *items;      /**< +0x84 */
  StatusGauge *gauges;   /**< +0x88 */
};

extern CombatPanel *g_combat_panel;       /**< DOS 0x1896a4: g_space_env */

/** One background star (12 bytes): colour and its position on the 1920 x 1920 sky (wrapped to +-960). */
struct Star {
  int color;
  float x;
  float y;
};

extern float g_star_wrap_x;   /**< DOS 0x167748: 960, half the sky width */
extern float g_star_wrap_y;   /**< DOS 0x16774c: 960 */
extern int g_view_left;       /**< DOS 0x16838c: the space view rectangle */
extern int g_view_top;        /**< DOS 0x168390 */
extern int g_view_right;      /**< DOS 0x168394 */
extern int g_view_bottom;     /**< DOS 0x168398 */
extern int g_view_width;      /**< DOS 0x16839c */
extern int g_view_height;     /**< DOS 0x1683a0 */

/** Move and draw the 1500 background stars for the camera's turn since the last frame: each star shifts by the
 *  camera's yaw and pitch (14-bit angles * 0.117), wraps at +-960, is rotated by its roll, then is centred in the
 *  view (scaled by width / 320 when the view is not 320 wide) and drawn (weapons_8561c) when a 9 x 9 box round it
 *  fits inside the view.
 *  @note DOS VA 0x853ab [asm]. */
void weapons_draw_starfield(Star *stars)
{
  int cy;
  int i;
  float y;
  int sy;
  int x1;
  int y0;
  int x0;
  int sx;
  int y1;
  float x;
  Star * star;
  float dx;
  int cx;
  float dy;
  float scale;
  int yaw;
  int pitch;
  int roll;
  float s;
  float c;

  star = stars;
  yaw = -*(int *)((char *)g_Camera_211344 + 0x10);
  pitch = *(int *)((char *)g_Camera_211344 + 0x14);
  roll = -*(int *)((char *)g_Camera_211344 + 0x18);
  pitch &= 0x3fff;
  yaw &= 0x3fff;
  roll &= 0x3fff;
  dx = yaw * 0.1171731966;
  dy = pitch * 0.1171731966;
  cx = g_view_left + (g_view_width >> 1);
  cy = g_view_top + (g_view_height >> 1);
  scale = g_view_width / 320.0f;
  if (roll != 0)
    runtime_b8004(&s, &c, roll);
  for (i = 0; i < 0x5dc; i++, star++) {
    x = star->x + dx;
    y = star->y + dy;
    if (x >= g_star_wrap_x)
      x += -1920.0f;
    else if (x < -g_star_wrap_x)
      x += 1920.0f;
    if (y >= g_star_wrap_y)
      y += -1920.0f;
    else if (y < -g_star_wrap_y)
      y += 1920.0f;
    if (roll != 0) {
      star->x = x * c - y * s;
      star->y = x * s + y * c;
    } else {
      star->x = x;
      star->y = y;
    }
    sx = star->x;
    sy = star->y;
    if (scale == 1.0) {
      sx += cx;
      sy += cy;
    } else {
      sx = sx * scale + cx;
      sy = sy * scale + cy;
    }
    x0 = sx - 4;
    y0 = sy - 4;
    x1 = sx + 4;
    y1 = sy + 4;
    if (x0 >= g_view_left && x1 <= g_view_right && y0 >= g_view_top && y1 <= g_view_bottom)
      weapons_8561c(sx, sy, star->color);
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8561c, 620 bytes. */
void weapons_8561c(int param_1,int param_2,undefined4 param_3)

{
  
  switch(param_3) {
  case 2:
    awayteam_3508c(param_1,param_2,0xa1);
    break;
  case 3:
    awayteam_3508c(param_1,param_2,0xa9);
    break;
  case 6:
    awayteam_3508c(param_1,param_2,0x84);
    awayteam_3508c(param_1 + -1,param_2,0x82);
    awayteam_3508c(param_1 + 1,param_2,0x82);
    break;
  case 1:
    awayteam_3508c(param_1,param_2,0x87);
    awayteam_3508c(param_1 + -1,param_2,0x84);
    awayteam_3508c(param_1 + 1,param_2,0x84);
    awayteam_3508c(param_1 + -2,param_2,0x82);
    awayteam_3508c(param_1 + 2,param_2,0x82);
    awayteam_3508c(param_1,param_2 + 1,0x82);
    awayteam_3508c(param_1,param_2 + -1,0x82);
    break;
  case 5:
    awayteam_3508c(param_1,param_2,0x84);
    awayteam_3508c(param_1 + -1,param_2,0x82);
    awayteam_3508c(param_1 + 1,param_2,0x82);
    awayteam_3508c(param_1,param_2 + 1,0x82);
    awayteam_3508c(param_1,param_2 + -1,0x82);
    break;
  case 4:
    awayteam_3508c(param_1,param_2,0x84);
    awayteam_3508c(param_1 + -1,param_2 + -1,0x82);
    awayteam_3508c(param_1 + 1,param_2 + -1,0x82);
    awayteam_3508c(param_1 + -1,param_2 + 1,0x82);
    awayteam_3508c(param_1 + 1,param_2 + 1,0x82);
    break;
  case 0:
  default:
    if ((int)crt_rand() > 0xfff) {
      awayteam_3508c(param_1,param_2,0x84);
    }
    else {
      awayteam_3508c(param_1,param_2,0x87);
    }
    break;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x858a6, 172 bytes. */
extern Vec3 g_axis_x2;   /**< DOS 0x167750: (256, 0, 0), copied but unused by weapons_camera_rotate */
extern Vec3 g_axis_z2;   /**< DOS 0x16775c: (0, 0, 256) */

/** Turn the space camera by a relative rotation: its angles become those of (its base orientation, angles
 *  +4..+0xc) times (the rotation's angles, rot +4..+0xc, applied in camera order by euler_to_matrix_zxy).
 *  @note DOS VA 0x858a6 [asm]. */
void weapons_camera_rotate(int *rot)
{
  float out[12];
  float rel[12];
  float base[12];
  Vec3 z;
  Vec3 x;

  x = g_axis_x2;
  z = g_axis_z2;
  euler_to_matrix(*(unsigned *)((char *)g_Camera_211344 + 4), *(unsigned *)((char *)g_Camera_211344 + 8),
                  *(unsigned *)((char *)g_Camera_211344 + 0xc), base);
  euler_to_matrix_zxy(rot[1], rot[2], rot[3], rel);
  mat_mul(out, base, rel);
  weapons_matrix_to_angles((unsigned *)((char *)g_Camera_211344 + 0x10), (unsigned *)((char *)g_Camera_211344 + 0x14),
                           (unsigned *)((char *)g_Camera_211344 + 0x18), out);
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief (not yet identified)
 *  @note DOS VA 0x85952, 287 bytes. */
/** Turn a rotation matrix into the camera's three 14-bit angles: transforms the two reference axes
 *  (g_axis_a, g_axis_b) by the matrix, takes heading and pitch from the second and roll from the first after
 *  undoing heading and pitch with euler_to_matrix_zxy.
 *  @note DOS VA 0x85952 [asm]. */
void weapons_matrix_to_angles(unsigned *heading, unsigned *pitch, unsigned *roll, float *m)
{
  float b[3];
  float a[3];
  Vec3 flat;
  Vec3 axis_a;

  axis_a = g_axis_a;
  flat = g_axis_b;
  vec_mul_matrix(a, axis_a.v, m);
  vec_mul_matrix(b, flat.v, m);
  flat.v[0] = b[0];
  flat.v[2] = b[2];
  flat.v[1] = 0;
  *heading = angle_atan2(b[0], b[2]);
  *pitch = angle_atan2(-b[1], vec_length(flat.v));
  euler_to_matrix_zxy(*heading, *pitch, 0, m);
  vec_mul_matrix(axis_a.v, a, m);
  *roll = angle_atan2(axis_a.v[1], axis_a.v[0]);
  *heading &= 0x3fff;
  *pitch &= 0x3fff;
  *roll &= 0x3fff;
}

void weapons_torpedo_creation_failed(void)

{
  
  g_weapons_state = (undefined4)(util_alloc_zeroed_b(0x2260,"..\\space\\weapons.cpp",0x166));
  if (g_weapons_state == 0) {
    mono_print("%s\n","Torpedo creation failed.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x169);
    sttng_fatal_error(0,"Torpedo creation failed.\n",config_error_exit_code());
  }
  memset(g_weapons_state,0,0x2260);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x85b0f, 41 bytes. */
void weapons_85b0f(void)

{
  util_free(g_weapons_state);
  g_weapons_state = (undefined4)((Menu *)0x0);
  return;
}

/** Load a ship's photon torpedo graphics: the PHOTON.3DV model in a new object (+0x558) with its PHOTON.MTL
 *  materials, the "TORPEDO" billboard animation (+0x55c, from anim_file) and its animated texture (+0x560),
 *  applied with PHOTON.LBM. Any failure is fatal.
 *  @note DOS VA 0x85b38 [asm]. */
void weapons_torpedo_billboard_load(int ship, int anim_file)
{
  int *list;
  int model;

  *(void **)(ship + 0x558) = _ncalloc(0x7c, "OBJECT", "..\\space\\weapons.cpp", 0x191);
  model = runtime_ba4a4("PHOTON.3DV");
  if (model == 0) {
    mono_print("%s\n", "Can not load object file!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x194);
    sttng_fatal_error(0, "Can not load object file!", config_error_exit_code());
  }
  list = (int *)_ncalloc(0x68, "OBJLIST", "..\\space\\weapons.cpp", 0x196);
  list[0] = 0x3e800;
  list[1] = 0x300;
  list[2] = model;
  list[0xd] = 0;
  list[0xe] = 0;
  list[0xf] = model;
  *(int **)(*(int *)(ship + 0x558) + 0x18) = list;
  runtime_baacc(*(int *)(*(int *)(*(int *)(ship + 0x558) + 0x18) + 8), "PHOTON.MTL");
  *(T3DANIM **)(ship + 0x55c) = anim_error_reading_anim(anim_file);
  anim_animation_already_decompressed(*(int *)(ship + 0x55c), "TORPEDO");
  if (*(int *)(ship + 0x55c) == 0) {
    mono_print("%s\n", "Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x1a7);
    sttng_fatal_error(0, "Torpedo billboard load failed!", config_error_exit_code());
  }
  *(int **)(ship + 0x560) = texture_could_create_animtexture(*(int **)(ship + 0x55c), "e->t_txtr");
  if (*(int *)(ship + 0x560) == 0) {
    mono_print("%s\n", "Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x1ac);
    sttng_fatal_error(0, "Torpedo billboard load failed!", config_error_exit_code());
  }
  texture_8927c(*(int *)(ship + 0x558), *(int *)(ship + 0x560), "PHOTON.LBM");
}

/** @brief (not yet identified)
 *  @note DOS VA 0x85d5c, 190 bytes. */
void weapons_85d5c(int param_1,int param_2)

{
  weapons_torpedoes_cancel_for(param_1);
  anim_tried_delete_nonexistent(*(undefined4 *)(param_1 + 0x55c));
  texture_tried_free_null(*(undefined4 *)(param_1 + 0x560));
  if (param_2 == 0) {
    runtime_ba96c(*(undefined4 *)(*(int *)(*(int *)(param_1 + 0x558) + 0x18) + 8));
  }
  sprite_free(*(undefined4 *)(*(int *)(param_1 + 0x558) + 0x18),"..\\space\\weapons.cpp",0x1be);
  sprite_free(*(undefined4 *)(param_1 + 0x558),"..\\space\\weapons.cpp",0x1bf);
  *(undefined4 *)(param_1 + 0x558) = 0;
  *(undefined4 *)(param_1 + 0x55c) = 0;
  *(undefined4 *)(param_1 + 0x560) = 0;
  return;
}

/** Active flight record shared by the torpedo pool. */
struct TorpedoFlight {
  char lock_on;
  char active;
  char reserved_02[6];
  int launch_offset;
  unsigned int frame_index;
  unsigned int frame_count;
  int flight_range;
  unsigned int launch_tick;
  unsigned int impact_tick;
  unsigned int expiry_tick;
  float position[3];
  char reserved_30[12];
  unsigned int yaw;
  unsigned int pitch;
  unsigned int roll;
  int *animation;
  int firing_ship;
  int target_ship;
  int weapon_model;
};

/** Reused slot for float return bits and integer-to-x87 conversions. */
union WeaponNumber {
  int bits;
  float value;
};

/** Salvo selection, flight allocation and launch audio state. */
struct TorpedoLaunchFrame {
  float audio_distance;
  float listener[3];
  float audio_level;
  int mark_target;
  int clear_attack_pending;
  int start_attack;
  uint random_frame;
  float fore_positive_offset;
  float fore_positive_adjusted;
  float fore_positive_speed;
  float fore_negative_offset;
  float fore_negative_adjusted;
  float fore_negative_speed;
  float aft_negative_offset;
  float aft_negative_adjusted;
  float aft_negative_speed;
  float aft_positive_offset;
  float aft_positive_adjusted;
  float aft_positive_speed;
  TorpedoFlight *torpedo;
  uint flight_slot;
  uint shot_index;
  WeaponNumber conversion;
  int ai_salvo;
  int loaded_salvo;
  uint *player_launcher;
  int weapon_state;
  int weapons_disabled;
  char player_firing;
  char padding[3];
  int launcher;
  int yaw_step;
  int yaw_offset;
  int shot_count;
};

/** Queue a torpedo salvo, apply launch spread and update both ships' combat state.
 *  @note DOS VA 0x85e1a, 2772 bytes. */
void weapons_target_cloaked_no(int firing_ship, char target_lock, int spread)
{
  TorpedoLaunchFrame frame;

  frame.shot_count = 0;
  frame.yaw_offset = 0;
  frame.yaw_step = 0;
  frame.launcher = 0;
  frame.player_firing = '\0';
  if (firing_ship != 0 && *(int *)(firing_ship + 0x548) != 0 &&
      *(int *)(firing_ship + 0x564) != 0) {
    if (((int)*(byte *)(firing_ship + 0x29) & 4) == 0) {
      frame.weapons_disabled = 1;
    }
    else {
      frame.weapons_disabled = 0;
    }
    if (frame.weapons_disabled == 0) {
      if ((*(int *)(firing_ship + 0x15) >> 0x18 == 9) && (*(int *)(firing_ship + 0x7e4) != 6)) {
        *(byte *)(firing_ship + 0x2b) |= 0x10;
      }
      else if ((*(int *)(*(int *)(firing_ship + 0x548) + 0x24) == 0) && (*(int *)(firing_ship + 0x110) != 0x4000)) {
        frame.weapon_state = *(int *)(firing_ship + 0x564);
        if (g_ai_active == 0) {
          anim_785e7();
        }
        if ((*(int *)(firing_ship + 0x15) >> 0x18) == 2) {
          frame.player_firing = '\x01';
          if ((*(int *)(*(int *)(firing_ship + 0x548) + 0x15) >> 0x18) == 6) {
            if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) == 0) {
              *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) = g_game_clock + (util_random_below(0x369) + 0x5af);
            }
            weapons_engaging_auto_defenses(*(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548));
          }
        }
        frame.launcher = weapons_torpedo_launcher_for(firing_ship,*(undefined4 *)(firing_ship + 0x548));
        if (*(int *)(firing_ship + 0x15) >> 0x18 == 2) {
          /* The player salvo draws from the selected launcher and its supply. */
          frame.player_launcher = (uint *)(*(int *)(g_space_env_ptr + 0x88) + frame.launcher * 0x30);
          if ((int)*frame.player_launcher < (int)frame.player_launcher[1]) {
            frame.loaded_salvo = *frame.player_launcher;
          }
          else {
            frame.loaded_salvo = frame.player_launcher[1];
          }
          frame.shot_count = frame.loaded_salvo;
          *frame.player_launcher -= frame.shot_count;
          *(int *)(frame.player_launcher[0xb] + 0x30) -= frame.shot_count;
        }
        else {
          frame.shot_count = util_random_below(g_difficulty * 2) + 2;
          if (frame.shot_count < *(int *)(frame.weapon_state + 0xa0)) {
            frame.ai_salvo = frame.shot_count;
          }
          else {
            frame.ai_salvo = *(int *)(frame.weapon_state + 0xa0);
          }
          frame.shot_count = frame.ai_salvo;
          if (frame.launcher == 7) {
            if (*(int *)(*(int *)(frame.weapon_state + 0x20) + 0x6e4) == 0) {
              return;
            }
          }
          else {
            if (*(int *)(*(int *)(frame.weapon_state + 0x20) + 0x648) == 0) {
              return;
            }
          }
          if (frame.shot_count != 0) {
            *(int *)(frame.weapon_state + 0xa0) -= frame.shot_count;
            sound_cue_play(0x1a,0);
          }
        }
        if (frame.shot_count <= 0) {
          if ((((*(int *)(firing_ship + 0x15) >> 0x18 == 2) && (*(int *)(*(int *)(g_space_env_ptr + 0x88) + 0x120) == 0)) && (*(int *)(*(int *)(g_space_env_ptr + 0x88) + 0x150) == 0)) && (*(signed char *)(g_space_env_ptr + 0x75) == (signed char)'\0')) {
            sound_cue_play(0x20,0);
          }
        }
        else {
          frame.conversion.bits = runtime_b81ec((float *)(firing_ship + 0x12c),(float *)(*(int *)(firing_ship + 0x548) + 300)) ;
          if (frame.conversion.value < *(float *)&g_weapons_cloak_threshold) {
            if ((*(int *)(firing_ship + 0x15) >> 0x18 == 2) &&
                (*(byte *)(g_space_env_ptr + 0x75) == 0)) {
              sound_cue_play(0x27, 0);
            }
          }
          else {
            if (1 < (int)frame.shot_count) {
              if ((*(int *)(firing_ship + 0x15) >> 0x18 == 2) && (0 < (int)g_space_saved_block)) {
                frame.yaw_offset = -((int)g_space_saved_block >> 1);
                frame.yaw_step = (int)g_space_saved_block / (int)(frame.shot_count - 1);
              }
              else if (0 < spread) {
                frame.yaw_offset = -(spread >> 1);
                frame.yaw_step = spread / (int)(frame.shot_count - 1);
              }
            }
            if (texture_8ac6f(*(undefined4 *)(firing_ship + 0x548))) {
              mono_print("Target cloaked - no weapons lock.\n");
              target_lock = '\0';
            }
            for (frame.shot_index = 0; frame.shot_index < (uint)frame.shot_count; frame.shot_index++) {
              if ((int)g_space_flag_e90 > 0x62) {
                break;
              }
              g_space_flag_e90 += 1;
              for (frame.flight_slot = 0; frame.flight_slot < 100; frame.flight_slot++) {
                if (((TorpedoFlight *)g_weapons_state)[frame.flight_slot].active == 0) {
                  break;
                }
              }
              frame.torpedo = (TorpedoFlight *)(g_weapons_state + frame.flight_slot * sizeof(TorpedoFlight));
              frame.torpedo->lock_on = (signed char)target_lock;
              frame.torpedo->active = '\x01';
              frame.torpedo->firing_ship = firing_ship;
              /* The launch offset follows the fore or aft launcher and signed ship speed. */
              if (frame.launcher == 7) {
                if (*(float *)(firing_ship + 0x194) > 0.0f) {
                  mono_print("Aft-\n");
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.aft_positive_speed = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.aft_positive_speed = -*(float *)(firing_ship + 0x194);
                  }
                  if (frame.aft_positive_speed + (*(float *)&g_weapons_speed_offset_aft_pos) > (*(float *)&g_weapons_speed_limit_aft_pos)) {
                    if (*(float *)(firing_ship + 0x194) > 0.0f) {
                      frame.aft_positive_adjusted = *(float *)(firing_ship + 0x194);
                    }
                    else {
                      frame.aft_positive_adjusted = -*(float *)(firing_ship + 0x194);
                    }
                    frame.aft_positive_offset = frame.aft_positive_adjusted + (*(float *)&g_weapons_speed_offset_aft_pos);
                  }
                  else {
                    frame.aft_positive_offset = 525.0;
                  }
                  frame.torpedo->launch_offset = (int)frame.aft_positive_offset;
                }
                else {
                  mono_print("Aft+\n");
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.aft_negative_speed = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.aft_negative_speed = -*(float *)(firing_ship + 0x194);
                  }
                  if (frame.aft_negative_speed + (*(float *)&g_weapons_speed_limit_aft_neg) > (*(float *)&g_weapons_speed_limit_aft_neg)) {
                    if (*(float *)(firing_ship + 0x194) > 0.0f) {
                      frame.aft_negative_adjusted = *(float *)(firing_ship + 0x194);
                    }
                    else {
                      frame.aft_negative_adjusted = -*(float *)(firing_ship + 0x194);
                    }
                    frame.aft_negative_offset = frame.aft_negative_adjusted + (*(float *)&g_weapons_speed_limit_aft_neg);
                  }
                  else {
                    frame.aft_negative_offset = 525.0;
                  }
                  frame.torpedo->launch_offset = (int)frame.aft_negative_offset;
                }
              }
              else if (0.0f > *(float *)(firing_ship + 0x194)) {
                mono_print("Fore-\n");
                if (*(float *)(firing_ship + 0x194) > 0.0f) {
                  frame.fore_negative_speed = *(float *)(firing_ship + 0x194);
                }
                else {
                  frame.fore_negative_speed = -*(float *)(firing_ship + 0x194);
                }
                if (frame.fore_negative_speed + (*(float *)&g_weapons_speed_offset_fore_neg) > (*(float *)&g_weapons_speed_limit_fore_neg)) {
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.fore_negative_adjusted = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.fore_negative_adjusted = -*(float *)(firing_ship + 0x194);
                  }
                  frame.fore_negative_offset = frame.fore_negative_adjusted + (*(float *)&g_weapons_speed_offset_fore_neg);
                }
                else {
                  frame.fore_negative_offset = 525.0;
                }
                frame.torpedo->launch_offset = (int)frame.fore_negative_offset;
              }
              else {
                mono_print("Fore+\n");
                if (*(float *)(firing_ship + 0x194) > 0.0f) {
                  frame.fore_positive_speed = *(float *)(firing_ship + 0x194);
                }
                else {
                  frame.fore_positive_speed = -*(float *)(firing_ship + 0x194);
                }
                if (frame.fore_positive_speed + (*(float *)&g_weapons_speed_limit_fore_pos) > (*(float *)&g_weapons_speed_limit_fore_pos)) {
                  if (*(float *)(firing_ship + 0x194) > 0.0f) {
                    frame.fore_positive_adjusted = *(float *)(firing_ship + 0x194);
                  }
                  else {
                    frame.fore_positive_adjusted = -*(float *)(firing_ship + 0x194);
                  }
                  frame.fore_positive_offset = frame.fore_positive_adjusted + (*(float *)&g_weapons_speed_limit_fore_pos);
                }
                else {
                  frame.fore_positive_offset = 525.0;
                }
                frame.torpedo->launch_offset = (int)frame.fore_positive_offset;
              }
              frame.conversion.bits = runtime_b81ec((float *)(firing_ship + 0x12c), (float *)(*(int *)(firing_ship + 0x548) + 300));
              frame.torpedo->flight_range = (int)(frame.conversion.value * 0.5);
              weapons_ship_hardpoint((char *)firing_ship,(float *)frame.torpedo->position,0);
              frame.conversion.bits = util_random_below(3);
              frame.torpedo->position[0] =
                   (float)frame.conversion.bits + *(float *)(firing_ship + 0x12c) + frame.torpedo->position[0];
              frame.conversion.bits = util_random_below(3);
              frame.torpedo->position[1] =
                   (float)frame.conversion.bits + *(float *)(firing_ship + 0x130) + frame.torpedo->position[1];
              frame.conversion.bits = util_random_below(3);
              frame.torpedo->position[2] =
                   (float)frame.conversion.bits + *(float *)(firing_ship + 0x134) + frame.torpedo->position[2];
              frame.torpedo->yaw = *(int *)(firing_ship + 0x150) + frame.yaw_offset;
              if (frame.launcher == 7) {
                frame.torpedo->pitch = *(int *)(firing_ship + 0x154) + 0x2000;
              }
              else {
                frame.torpedo->pitch = *(undefined4 *)(firing_ship + 0x154);
              }
              frame.torpedo->roll = *(undefined4 *)(firing_ship + 0x158);
              frame.yaw_offset += frame.yaw_step;
              frame.torpedo->yaw &= 0x3fff;
              frame.torpedo->pitch &= 0x3fff;
              frame.torpedo->roll &= 0x3fff;
              frame.torpedo->animation = *(int **)(firing_ship + 0x560);
              frame.torpedo->frame_count = *(undefined4 *)(*frame.torpedo->animation + 0xc);
              if ((int)util_random_below(frame.torpedo->frame_count - 1) > 0) {
                frame.random_frame = util_random_below(frame.torpedo->frame_count - 1);
              }
              else {
                frame.random_frame = 0;
              }
              frame.torpedo->frame_index = frame.random_frame;
              if (frame.player_firing) {
                frame.torpedo->lock_on = g_space_anim_a;
              }
              else {
                frame.torpedo->lock_on = '\x01';
              }
              frame.torpedo->target_ship = *(undefined4 *)(firing_ship + 0x548);
              frame.torpedo->weapon_model = *(undefined4 *)(firing_ship + 0x558);
              frame.torpedo->expiry_tick = g_game_clock + 0x2d81;
              if (frame.torpedo->lock_on != '\0') {
                frame.torpedo->impact_tick = g_game_clock + 0x246;
              }
              else {
                frame.torpedo->impact_tick = g_game_clock + 0x640;
              }
              frame.torpedo->launch_tick = frame.shot_index * (util_random_below(0x1e) + 0x28) + g_game_clock;
            }
            if ((*(byte *)(firing_ship + 0x28) & 4) == 0) {
              frame.start_attack = 1;
            }
            else {
              frame.start_attack = 0;
            }
            if (frame.start_attack != 0) {
              if (frame.player_firing) {
                ai_770b2(firing_ship,2);
                ai_770b2(*(undefined4 *)(firing_ship + 0x548),2);
              }
              else {
                ai_770b2(firing_ship,3);
                ai_770b2(*(undefined4 *)(firing_ship + 0x548),3);
              }
              *(byte *)(firing_ship + 0x28) |= 4;
            }
            *(undefined4 *)(*(int *)(firing_ship + 0x564) + 0xc0) = 1;
            *(undefined4 *)(*(int *)(*(int *)(firing_ship + 0x548) + 0x564) + 0xc0) = 2;
            if ((*(byte *)(firing_ship + 0x2b) & 8) != 0) {
              frame.clear_attack_pending = 1;
            }
            else {
              frame.clear_attack_pending = 0;
            }
            if (frame.clear_attack_pending != 0) {
              *(byte *)(firing_ship + 0x2b) &= 0xf7;
            }
            if ((*(byte *)(*(int *)(firing_ship + 0x548) + 0x28) & 1) == 0) {
              frame.mark_target = 1;
            }
            else {
              frame.mark_target = 0;
            }
            if (frame.mark_target != 0) {
              *(byte *)(*(int *)(firing_ship + 0x548) + 0x28) |= 2;
              *(byte *)(*(int *)(firing_ship + 0x548) + 0x28) |= 1;
            }
            else {
              *(byte *)(*(int *)(firing_ship + 0x548) + 0x28) &= 0xfd;
            }
            camera_try_increasing_camera(firing_ship,0,*(uint *)(firing_ship + 0xc8) | 0x4000);
            if (*(int *)(firing_ship + 0x15) >> 0x18 == 2) {
              audio_7515c(0x22,0x91,0);
            }
            if (*(int *)(firing_ship + 0x124) != 0) {
              frame.audio_level = (float)(int)g_sound_volume;
              runtime_b968c(frame.listener);
              frame.conversion.bits = runtime_b81ec((float *)(firing_ship + 0x12c), frame.listener);
              frame.audio_distance = frame.conversion.value;
              if (frame.audio_distance > *(double *)&g_weapons_audio_max_distance) {
                frame.audio_level = 0.0;
              }
              else {
                frame.audio_level = ((*(double *)&g_weapons_audio_range - frame.audio_distance) / *(double *)&g_weapons_audio_range) * (int)g_sound_volume;
              }
              frame.conversion.bits = (int)frame.audio_level;
              units_control_audio(*(undefined4 *)(firing_ship + 0x124),1,8,0,frame.conversion.bits);
            }
          }
        }
      }
    }
  }
  return;
}

void weapons_868ee(void)

{
  int local_4c;
  uint local_58;
  int local_48;
  float local_40;
  float local_3c;
  float local_38;
  char *local_34;
  int local_30;
  uint local_2c;
  uint local_28;
  uint local_24;
  uint local_20;
  uint local_1c;
  float local_18;
  undefined1 local_14;

  local_28 = 0;
  local_2c = 0;
  do {
    if (*(signed char *)(1 + g_weapons_state + local_28 * 0x58) != (signed char)'\0') {
      local_2c++;
      local_34 = (char *)(g_weapons_state + local_28 * 0x58);
      if (*(int *)(local_34 + 0x18) <= g_game_clock) {
        local_40 = *(float *)(local_34 + 0x24);
        local_3c = *(float *)(local_34 + 0x28);
        local_38 = *(float *)(local_34 + 0x2c);
        local_18 = (float)*(int *)(local_34 + 8) * (*(float *)&g_space_ratio);
        runtime_b8190(&local_40,local_18,*(undefined4 *)(local_34 + 0x3c), *(undefined4 *)(local_34 + 0x40));
        *(float *)(local_34 + 0x24) = *(float *)(local_34 + 0x24) + local_40;
        *(float *)(local_34 + 0x28) = *(float *)(local_34 + 0x28) + local_3c;
        *(float *)(local_34 + 0x2c) = *(float *)(local_34 + 0x2c) + local_38;
        runtime_bb658(*(undefined4 *)(local_34 + 0x54),local_34 + 0x24);
        local_30 = (int)ROUND((int)(runtime_b81ec((float *)(local_34 + 0x24),(float *)(*(int *)(local_34 + 0x50) + 300))));
        if (local_30 < *(int *)(local_34 + 8)) {
          local_40 = local_40 - *(float *)(*(int *)(local_34 + 0x50) + 0x138);
          local_3c = local_3c - *(float *)(*(int *)(local_34 + 0x50) + 0x13c);
          local_38 = local_38 - *(float *)(*(int *)(local_34 + 0x50) + 0x140);
          if (((float)local_30) - (*(float *)(*(int *)(local_34 + 0x50) + 0x2c)) < runtime_b8228(&local_40)) {
            if (*(signed char *)(*(int *)(local_34 + 0x50) + 0x708) == (signed char)'\0') {
              fx_could_create_animated(*(undefined4 *)(local_34 + 0x50));
            }
            if (*(int *)(*(int *)(local_34 + 0x4c) + 0x15) >> 0x18 == 2) {
              sound_cue_play(0x21,0);
            }
            local_58 = texture_8aac1(*(undefined4 *)(local_34 + 0x4c),*(int *)(local_34 + 0x50) + 300 );
            if (*(int *)(*(int *)(local_34 + 0x50) + 0x1c) != 2) {
              if (local_58 == 6) {
                local_58 = 5;
              }
              else if (local_58 == 7) {
                local_58 = 1;
              }
            }
            if (*(signed char *)(*(int *)(local_34 + 0x50) + 0x710) == (signed char)'\0') {
              shields_could_create_shield(*(undefined4 *)(local_34 + 0x50),local_34 + 0x24,local_58);
            }
            damage_unit_damaged_by(*(undefined4 *)(*(int *)(local_34 + 0x50) + 0x564),local_58,1);
            local_34[1] = '\0';
            g_space_flag_e90 = g_space_flag_e90 - 1;
            goto weapons_loop_top;
          }
        }
        if ((*(int *)(local_34 + 0x20) < g_game_clock) || (*(int *)(*(int *)(local_34 + 0x50) + 0x24) != 0)) {
          local_34[1] = '\0';
          g_space_flag_e90 = g_space_flag_e90 - 1;
          if (*(int *)(*(int *)(local_34 + 0x4c) + 0x1c) == 2) {
            sound_cue_play(0x1f,0);
          }
        }
        else {
          *(int *)(local_34 + 0xc) = *(int *)(local_34 + 0xc) + 1;
          *(undefined4 *)(*(int *)(local_34 + 0x48) + 0x14) = (*(undefined4 *)(local_34 + 0xc));
          if (*(int * )(local_34 + 0xc) >= *(int * )(local_34 + 0x10)) {
            local_34[0xc] = '\0';
            local_34[0xd] = '\0';
            local_34[0xe] = '\0';
            local_34[0xf] = '\0';
          }
          texture_cannot_play_null(*(undefined4 *)(local_34 + 0x48));
          if (g_ui_mode == 7) {
            runtime_bb504(*(undefined4 *)(local_34 + 0x54));
          }
          if ((*local_34 != '\0') && ((*(unsigned *)(*(int *)(local_34 + 0x50) + 0x28) & 0x80) == 0)) {
            if (*(int *)(local_34 + 8) < 900) {
              *(int *)(local_34 + 8) = *(int *)(local_34 + 8) + 0xf;
            }
            if ((local_30 < *(int *)(local_34 + 0x14)) || (*(int *)(local_34 + 0x1c) < g_game_clock) ) {
              local_14 = 1;
              if ((0x1000 < *(int *)(local_34 + 0x40)) && (*(int *)(local_34 + 0x40) < 0x3000)) {
                *(int *)(local_34 + 0x3c) = *(int *)(local_34 + 0x3c) + 0x2000;
                *(int *)(local_34 + 0x44) = *(int *)(local_34 + 0x44) + 0x2000;
                if (*(int *)(local_34 + 0x40) < 0x2000) {
                  *(int *)(local_34 + 0x40) = 0x2000 - *(int *)(local_34 + 0x40);
                }
                else {
                  *(int *)(local_34 + 0x40) = 0x4000 - (*(int *)(local_34 + 0x40) + -0x2000);
                }
                *(uint *)(local_34 + 0x3c) &= 0x3fff;
                *(uint *)(local_34 + 0x40) &= 0x3fff;
                *(uint *)(local_34 + 0x44) &= 0x3fff;
              }
              texture_8c4b1((uint *)(&local_4c),*(float *)((*(int *)(local_34 + 0x50)) + 300),*(float *)((*(int *)(local_34 + 0x50)) + 0x130),*(float *)((*(int *)(local_34 + 0x50)) + 0x134),*(float *)(local_34 + 0x24),*(float *)(local_34 + 0x28),*(float *)(local_34 + 0x2c));
              local_24 = local_4c - *(int *)(local_34 + 0x3c) & 0x3fff;
              local_20 = local_48 - *(int *)(local_34 + 0x40) & 0x3fff;
              if (*(int *)(local_34 + 8) < 0x6d6) {
                *(int *)(local_34 + 8) = *(int *)(local_34 + 8) + 0x1e;
              }
              if (*(int *)(*(int *)(local_34 + 0x4c) + 0x15) >> 0x18 == 2) {
                sound_cue_play(0x25,0);
              }
              if ((local_24 != 0) || (local_20 != 0)) {
                if (!(texture_8ac6f(*(undefined4 *)(local_34 + 0x50)))) {
                  if (local_30 < 800) {
                    *(uint *)(local_34 + 0x3c) = *(int *)(local_34 + 0x3c) + local_24;
                    *(uint *)(local_34 + 0x40) = *(int *)(local_34 + 0x40) + local_20;
                  }
                  else {
                    *(int *)(local_34 + 0x3c) = *(int *)(local_34 + 0x3c) + weapons_turn_step(local_24);
                    *(int *)(local_34 + 0x40) = *(int *)(local_34 + 0x40) + weapons_turn_step(local_20);
                  }
                }
                if ((((*(float *)(*(int *)(local_34 + 0x50) + 0x2c) * (*(float *)&g_weapons_range_scale) < (float)local_30) && (!!(g_space_anim_a))) && (((0x564 < (int)local_24 && ((int)local_24 < 0x3b4c)) || ((0x564 < (int)local_20 && ((int)local_20 < 0x3b4c)))))) && (!!(g_space_anim_a))) {
                  local_1c = (uint)weapons_torpedo_find_target((char *)local_34);
                  if (local_1c != 0) {
                    *(uint *)(local_34 + 0x50) = local_1c;
                  }
                  else {
                    *local_34 = '\0';
                  }
                }
              }
            }
          }
          if (local_2c >= g_space_flag_e90) {
            local_28 = 100;
          }
        }
      }
    }
  weapons_loop_top:
    local_28++;
    if (99 < local_28) {
      return;
    }
  } while ( true );
}

/** @brief (not yet identified)
 *  @note DOS VA 0x86e55, 138 bytes. */
/** Turn step toward a 14-bit relative angle: the angle itself when it is within 0x170 (about 8 degrees) either
 *  way, otherwise 0x2b2 (0x422 beyond a quarter turn), signed toward the shorter side.
 *  @note DOS VA 0x86e55 [asm]. */
int weapons_turn_step(int angle)
{
  int negative;
  int step;

  if (angle > 0x2000) {
    negative = -1;
    angle = 0x4000 - angle;
  }
  else {
    negative = 0;
  }
  if (angle < 0x170) {
    if (negative != 0)
      return -angle;
    return angle;
  }
  if (angle > 0x1000)
    step = 0x422;
  else
    step = 0x2b2;
  if (negative != 0)
    return -step;
  return step;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x86edf, 90 bytes. */
/** Rotate one of a ship's hardpoint offsets (ship +0x56c, a Vec3 each) by the ship's orientation (angles
 *  +0x150..+0x158) into out.
 *  @note DOS VA 0x86edf [asm]. */
void weapons_ship_hardpoint(char *ship, float *out, int index)
{
  float m[12];

  euler_to_matrix(*(unsigned *)(ship + 0x150), *(unsigned *)(ship + 0x154), *(unsigned *)(ship + 0x158), m);
  vec_mul_matrix(out, ((Vec3 *)(ship + 0x56c))[index].v, m);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x86f39, 115 bytes. */
/** Point a status gauge at an engineering unit of our ship and set its value to the unit's level in tenths
 *  (current / maximum * 10), with the previous value equal so it is not redrawn as a change.
 *  @note DOS VA 0x86f39 [asm]. */
void weapons_gauge_init_tenths(int *gauge, int unit)
{
  char *units;
  int unused;

  units = *(char **)(g_player_ship + 0x20);
  unused = *(int *)(units + 0x88);
  gauge[0] = (float)*(int *)(units + unit * 0x9c + 0x30) / *(int *)(units + unit * 0x9c + 0x38) * 10.0;
  gauge[1] = gauge[0];
  gauge[0xb] = (int)(units + unit * 0x9c);
}

extern int g_torpedo_gauge_level[2];   /**< DOS 0x210e50: launcher units' levels last shown (gauges 6 and 7) */
extern char g_torpedo_gauge_text[];    /**< DOS 0x210e58: number text for the torpedo gauges */

/** Set (init != 1) or refresh (init == 1) the two torpedo launcher gauges, combat-panel gauges 6 and 7, from
 *  their units' levels. A refresh redraws a gauge whose level changed and prints its previous value (+4) as "%d"
 *  at (0x10c, 0x164) and (0x10c, 0x19e).
 *  @note DOS VA 0x86fac [asm]. */
void weapons_torpedo_gauges_update(int init)
{
  StatusGauge * gauge;
  GaugeUnit * unit;

  if (init != 1) {
    g_combat_panel->gauges[6].value = g_combat_panel->gauges[6].unit->level;
    g_combat_panel->gauges[7].value = g_combat_panel->gauges[7].unit->level;
  }
  else {
    gauge = &g_combat_panel->gauges[6];
    unit = gauge->unit;
    gauge->value = unit->level;
    if (unit->level != g_torpedo_gauge_level[0])
      gauge_draw(gauge);
    g_torpedo_gauge_level[0] = unit->level;
    runtime_b0b03(g_torpedo_gauge_text, "%d", gauge->prev);
    cpputils_fill_rect(0x10c, 0x164, 0x122, 0x178, 0);
    awayteam_update_span_bounds(0x10c, 0x164, 0x122, 0x178);
    awayteam_draw_panel_text(0x10c, 0x164, g_torpedo_gauge_text);
    gauge = &g_combat_panel->gauges[7];
    unit = gauge->unit;
    gauge->value = unit->level;
    if (unit->level != g_torpedo_gauge_level[1])
      gauge_draw(gauge);
    g_torpedo_gauge_level[1] = unit->level;
    runtime_b0b03(g_torpedo_gauge_text, "%d", gauge->prev);
    cpputils_fill_rect(0x10c, 0x19e, 0x122, 0x1b2, 0);
    awayteam_update_span_bounds(0x10c, 0x19e, 0x122, 0x1b2);
    awayteam_draw_panel_text(0x10c, 0x19e, g_torpedo_gauge_text);
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87185, 267 bytes. */
/** Find a ship for a homing torpedo: the first ship other than ours (+0x15 top byte 2) whose bearing from the
 *  torpedo (texture_8c4b1, from its position +0x24) is within 0x564 (about 30 degrees) of the torpedo's heading
 *  (+0x3c) and pitch (+0x40). Plays sound cue 0x26 when the torpedo's launcher (+0x4c) is of kind 2.
 *  @return the ship, or 0.
 *  @note DOS VA 0x87185 [asm]. */
char *weapons_torpedo_find_target(char *torpedo)
{
  char * ship;
  int dpitch;
  unsigned i;
  int dyaw;
  int bearing[3];

  for (i = 0; i < ((TacticCombat *)g_Combat_211380)->ship_count; i++) {
    ship = ((TacticCombat *)g_Combat_211380)->ships[i];
    if (*(int *)(ship + 0x15) >> 0x18 != 2) {
      texture_8c4b1((uint *)bearing, *(float *)(ship + 300), *(float *)(ship + 0x130), *(float *)(ship + 0x134),
                    *(float *)(torpedo + 0x24), *(float *)(torpedo + 0x28), *(float *)(torpedo + 0x2c));
      dyaw = bearing[0] - *(int *)(torpedo + 0x3c);
      dpitch = bearing[1] - *(int *)(torpedo + 0x40);
      dyaw &= 0x3fff;
      dpitch &= 0x3fff;
      if (dyaw < 0x564 || dyaw > 0x3b4c) {
        if (dpitch < 0x564 || dpitch > 0x3b4c) {
          if (*(int *)(*(int *)(torpedo + 0x4c) + 0x1c) == 2)
            sound_cue_play(0x26, 0);
          return ship;
        }
      }
    }
  }
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87290, 88 bytes. */
/** Pick the torpedo launcher that faces a target: texture_8aac1 gives the target's side of the ship as three
 *  plane bits; sides 0, 1, 4 and 5 use launcher 6, the others launcher 7.
 *  @note DOS VA 0x87290 [asm]. */
int weapons_torpedo_launcher_for(int ship, int target)
{
  switch (texture_8aac1(ship, target + 300)) {
  case 0:
  case 1:
  case 4:
  case 5:
    return 6;
  default:
    return 7;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x872ea, 138 bytes. */
/** Stop every torpedo in flight that ship `ship` fired (pool of 100 TorpedoFlight records at DOS 0x210e98,
 *  owner at +0x4c), then recount the active ones into DOS 0x210e90.
 *  @note DOS VA 0x872ea [asm]. */
void weapons_torpedoes_cancel_for(int ship)
{
  TorpedoFlight *torpedo;
  int i;

  for (i = 0; i < 100; i++) {
    torpedo = &((TorpedoFlight *)g_weapons_state)[i];
    if (torpedo->firing_ship == ship)
      torpedo->active = 0;
  }
  g_space_flag_e90 = 0;
  for (i = 0; i < 100; i++) {
    torpedo = &((TorpedoFlight *)g_weapons_state)[i];
    if (torpedo->active != (char)0)
      g_space_flag_e90++;
  }
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x15a8a8.
 *  @note DOS VA 0x87374, 199 bytes. */
/** Can torpedo launcher `launcher` (0 fore, 1 aft) fire? For our ship (+0x15 top byte 2), when its panel
 *  launcher record (g_space_env +0x94, 0x40 bytes each) has +0x3c clear; for another ship, when it has a target
 *  (+0x548) on that launcher's side (as weapons_torpedo_launcher_for).
 *  @note DOS VA 0x87374 [asm]. */
bool weapons_launcher_can_fire(int ship, int launcher)
{
  int side;

  if (*(int *)(ship + 0x15) >> 0x18 == 2)
    return *(int *)(*(int *)(g_space_env_ptr + 0x94) + launcher * 0x40 + 0x3c) == 0;
  if (*(int *)(ship + 0x548) == 0)
    return false;
  switch (texture_8aac1(ship, *(int *)(ship + 0x548) + 300)) {
  case 0:
  case 1:
  case 4:
  case 5:
    side = 0;
    break;
  default:
    side = 1;
    break;
  }
  return launcher == side;
}

void weapons_engaging_auto_defenses(int param_1)

{
  byte *pbVar1;
  uint uVar4;
  float local_68 [3];
  float local_5c;
  uint local_58;
  uint local_54;
  uint local_50;
  undefined4 local_4c;
  uint local_48;
  uint local_44;
  float local_40;
  uint local_3c;
  int local_38;
  undefined4 *local_34;
  float local_30;
  uint local_2c;
  undefined4 local_28;
  undefined4 local_24;
  int local_20;
  float local_1c;
  int local_18;
  signed char local_14;
  
  local_38 = 0;
  local_34 = (undefined4 *)0x0;
  local_14 = '\0';
  if (((((param_1 != 0) && (*(int *)(param_1 + 0x548) != 0)) && (*(int *)(*(int *)(param_1 + 0x548) + 0x24) == 0)) && ((!(texture_8ac6f(*(undefined4 *)(param_1 + 0x548))) && (*(int *)(param_1 + 0x110) != 0x4000))))) {
    local_3c = (uint)((*(unsigned *)(param_1 + 0x29) & 2) == 0);
    if ((local_3c == 0 && (*(int *)(param_1 + 0x594) == 0))) {
      local_18 = 0;
      if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
        local_18 = 1;
        if (*(int *)(*(int *)(param_1 + 0x548) + 0x15) >> 0x18 == 6) {
          if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) == 0) {
            *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) = g_game_clock + util_random_below(0x369) + 0x5af;
          }
          weapons_engaging_auto_defenses(*(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548));
        }
      }
      else {
        if (*(int *)(param_1 + 0x15) >> 0x18 == 6) {
          scanner_92bc8(*(undefined4 *)(param_1 + 0x1c),"Engaging auto-defenses.");
        }
        if ((*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') && ((g_space_fx_mode != 4 || (!(g_space_anim_a))))) {
          g_space_anim_a = '\x01';
          anim_794f3(1);
          anim_79164();
          *(undefined4 *)(*(int *)(*(int *)(g_space_env_ptr + 0x28) + 0xe3c) + 4) = 100;
          local_38 = *(int *)(*(int *)(g_space_env_ptr + 0x28) + 0xe90);
          *(undefined4 *)(local_38 + 4) = 100;
          if (g_space_fx_mode != 4) {
            fx_7a2cc(4);
          }
        }
      }
      local_20 = texture_hit_chance(param_1);
      local_28 = *(undefined4 *)(*(int *)(param_1 + 0x548) + 0x150);
      local_24 = *(undefined4 *)(*(int *)(param_1 + 0x548) + 0x154);
      local_1c = *(float *)(*(int *)(param_1 + 0x548) + 0x2c);
      if (g_ai_active == 0) {
        anim_785e7();
      }
      local_40 = runtime_b81ec((float *)(param_1 + 300),(float *)(*(int *)(param_1 + 0x548) + 300));
      local_30 = local_40;
      if ((*(float *)&g_autodefense_min_distance) < local_40) {
        if (local_18 != 0) {
          sound_cue_play(0x28,0);
        }
        if (*(int *)(param_1 + 0x15) >> 0x18 != 6) {
          return;
        }
      }
      for (local_2c = 0; local_2c < *(uint *)(param_1 + 0x590); local_2c++) {
        if (local_18 != 0) {
          local_38 = *(int *)(g_space_env_ptr + 0x88) + local_2c * 0x30;
        }
        local_34 = (undefined4 *)(param_1 + 0x59c + local_2c * 0x3c);
        if (local_34[0xe] == 0) {
          local_34[0xd] = g_game_clock;
          if (local_34[1] == 0) {
            if (((weapons_launcher_can_fire(param_1,local_2c)) && (local_34[3] != 0)) && (0x19 < *(int *)(local_34[3] + 0x30))) {
              local_34[0xe] = 1;
            }
          }
          else if (((0 < *(int *)local_34[1]) && (0 < *(int *)(local_34[1] + 4))) && (weapons_launcher_can_fire(param_1,local_2c))) {
            local_34[0xe] = 1;
          }
          if (local_34[0xe] != 0) {
            if (local_18 != 0) {
              local_34[0xb] = *(undefined4 *)(local_38 + 4);
            }
            else {
              local_34[0xc] = (g_game_clock + 0x369) + util_random_below(g_difficulty * 0x246);
            }
            local_34[2] = (undefined4)(texture_could_create_animtexture(*(int **)(param_1 + 0x598),0xfbd12));
            if (local_34[2] != 0) {
              texture_8927c(*local_34,local_34[2],"PHASER1.LBM");
            }
            *(int *)(param_1 + 0x594) = *(int *)(param_1 + 0x594) + 1;
            if ((int)util_random_below(100) >= local_20) {
              local_14 = '\x01';
              *(undefined1 *)(local_34 + 7) = 1;
              local_44 = util_random_below(0xa80);
              local_44 = 0x564 - local_44;
              uVar4 = util_random_below(0x564);
              local_44 = local_44 & 0x3fff;
              local_48 = 0x2b2 - uVar4 & 0x3fff;
              runtime_b8190((float *)(local_34 + 8),local_1c * (float)(*(double *)&g_autodefense_scale),local_44,local_48);
              local_4c = local_34[9];
              local_34[9] = -(float)local_34[10];
              local_34[10] = local_4c;
              local_34[0xc] = g_game_clock + 0x123;
            }
            else {
              *(undefined1 *)(local_34 + 7) = 0;
            }
          }
        }
      }
      if ((!!(local_14)) && (local_18 != 0)) {
        audio_7515c(0x1c,0x91,0);
      }
      if (*(int *)(param_1 + 0x594) != 0) {
        local_50 = (uint)((*(unsigned *)(param_1 + 0x28) & 4) == 0);
        if (local_50 != 0) {
          if (local_18 != 0) {
            ai_770b2(param_1,2);
            ai_770b2(*(undefined4 *)(param_1 + 0x548),2);
          }
          else {
            ai_770b2(param_1,3);
            ai_770b2(*(undefined4 *)(param_1 + 0x548),3);
          }
          *(byte *)(param_1 + 0x28) |= 4;
        }
        *(undefined4 *)(*(int *)(param_1 + 0x564) + 0xc0) = 1;
        *(undefined4 *)(*(int *)(*(int *)(param_1 + 0x548) + 0x564) + 0xc0) = 2;
        local_54 = (uint)((*(unsigned *)(param_1 + 0x2b) & 8) != 0);
        if (local_54 != 0) {
          *(byte *)(param_1 + 0x2b) &= 0xf7;
        }
        local_58 = (uint)((*(unsigned *)(*(int *)(param_1 + 0x548) + 0x28) & 1) == 0);
        if (local_58 != 0) {
          pbVar1 = (byte *)(*(int *)(param_1 + 0x548) + 0x28);
          *pbVar1 = *pbVar1 | 2;
          pbVar1 = (byte *)(*(int *)(param_1 + 0x548) + 0x28);
          *pbVar1 = *pbVar1 | 1;
        }
        else {
          pbVar1 = (byte *)(*(int *)(param_1 + 0x548) + 0x28);
          *pbVar1 = *pbVar1 & 0xfd;
        }
        if (local_18 != 0) {
          sound_cue_play(0x1e,0);
        }
        else {
          sound_cue_play(0x1a,0);
        }
        if (*(int *)(param_1 + 0x120) != 0) {
          local_5c = (float)g_sound_volume;
          runtime_b968c(local_68);
          local_40 = runtime_b81ec((float *)(param_1 + 300),local_68);
          if (local_40 > (float)(*(double *)&g_autodefense_max_distance)) {
            local_5c = 0.0;
          }
          else {
            local_5c = (float)g_sound_volume * (((float)(*(double *)&g_autodefense_audio_range) - local_40) / (float)(*(double *)&g_autodefense_audio_range));
          }
          local_40 = (float)(int)ROUND(__CHP(g_x87_lost));
          units_control_audio(*(undefined4 *)(param_1 + 0x120),1,8,0,local_40);
        }
        camera_try_increasing_camera(param_1,0,*(uint *)(param_1 + 200) | 0x4000);
      }
      }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87b0c, 955 bytes. */
/** A ship's beam weapon slot (0x3c bytes, ship +0x59c, count at +0x590, number firing at +0x594). */
struct BeamSlot {
  int unknown0;
  StatusGauge *drain;    /**< +0x04: the gauge this beam drains, or 0 */
  int effect;            /**< +0x08: the beam's 3D effect (freed by texture_tried_free_null) */
  char *lock;            /**< +0x0c: object whose +0x30 is cleared when the beam ends */
  char pad10[0xc];
  char timed;            /**< +0x1c: the beam stops at end_time */
  char pad1d[0xf];
  int restore;           /**< +0x2c: the drained gauge's value to restore when the beam ends */
  int end_time;          /**< +0x30: game clock when it stops */
  int start_time;        /**< +0x34: game clock when it last fired */
  int active;            /**< +0x38: firing */
};

/** Run a ship's firing beams for one frame. With no target, a target that texture_8ac6f rejects or the ship's
 *  +0x110 at 0x4000, every firing beam's effect is dropped. When either ship is cloaked (+0x28 bit 7) the beams
 *  stop. Otherwise a draining beam takes (time since it fired * 0.057, at least 1) from its gauge's value and
 *  previous value (clamped at 0), sets the gauge's unit level to max * value / 100, and stops when the gauge is
 *  empty or a timed beam is past its end; a plain beam stops at its end time. Any beam still firing is then drawn
 *  (weapons_fire_beams).
 *  @note DOS VA 0x87b0c [asm]. */
void weapons_beams_update(int ship)
{
  BeamSlot *beam;
  unsigned i;
  char unused;

  unused = 0;
  if (*(int *)(ship + 0x548) == 0 || texture_8ac6f(*(int *)(ship + 0x548)) || *(int *)(ship + 0x110) == 0x4000) {
    for (i = 0; i < *(unsigned *)(ship + 0x590); i++) {
      beam = &((BeamSlot *)(ship + 0x59c))[i];
      if (beam->active != 0) {
        if (beam->effect != 0)
          texture_tried_free_null(beam->effect);
        beam->effect = 0;
        (*(int *)(ship + 0x594))--;
      }
    }
  }
  else if ((*(int *)(ship + 0x28) & 0x80 ? 1 : 0) || (*(int *)(*(int *)(ship + 0x548) + 0x28) & 0x80 ? 1 : 0)) {
    for (i = 0; i < *(unsigned *)(ship + 0x590); i++) {
      beam = &((BeamSlot *)(ship + 0x59c))[i];
      if (beam->active != 0) {
        if (beam->drain != 0)
          beam->drain->prev = beam->restore;
        beam->start_time = 0;
        beam->end_time = 0;
        beam->active = 0;
        texture_tried_free_null(beam->effect);
        beam->effect = 0;
        (*(int *)(ship + 0x594))--;
      }
    }
  }
  else {
    for (i = 0; i < *(unsigned *)(ship + 0x590); i++) {
      beam = &((BeamSlot *)(ship + 0x59c))[i];
      if (beam->active != 0) {
        if (beam->drain != 0) {
          int drain;

          drain = (int)(g_game_clock - beam->start_time) * 0.057214;
          drain = drain > 1 ? drain : 1;
          beam->drain->value -= drain;
          beam->drain->prev -= drain;
          if (beam->drain->prev < 0)
            beam->drain->prev = 0;
          if (beam->drain->value < 0)
            beam->drain->value = 0;
          if (beam->drain->unit->level > 0)
            beam->drain->unit->level = beam->drain->unit->max * (beam->drain->value / 100.0);
          else
            beam->drain->unit->level = 0;
          if (beam->drain->value == 0 || beam->drain->prev == 0 || (beam->timed != (char)0 && beam->end_time < (int)g_game_clock)) {
            beam->drain->prev = beam->restore;
            beam->start_time = 0;
            beam->end_time = 0;
            beam->active = 0;
            texture_tried_free_null(beam->effect);
            beam->effect = 0;
            (*(int *)(ship + 0x594))--;
          }
        }
        else if ((int)g_game_clock > beam->end_time) {
          beam->active = 0;
          beam->start_time = 0;
          beam->end_time = 0;
          if (beam->lock != 0)
            *(int *)(beam->lock + 0x30) = 0;
          texture_tried_free_null(beam->effect);
          beam->effect = 0;
          (*(int *)(ship + 0x594))--;
        }
      }
    }
    if (*(int *)(ship + 0x594) != 0)
      weapons_fire_beams(ship);
  }
}

/** Fire a ship's beam weapons that are active this frame.  For each weapon slot (0x3c bytes at +0x59c; +0x38 active)
 *  the beam's 3D effect is placed at the weapon mount (weapons_88250 gives the mount offset) and aimed at the
 *  target (+0x548), plus the slot's aim offset when +0x1c is set.  Once the beam has charged (level >= 4 from
 *  texture_cannot_play_null), is not offset-aimed and the range check passes (weapons_beam_hit_roll), the damage grows
 *  with the time held (capped by the weapon's maximum), the hit side is chosen (texture_8aac1), the shield
 *  flashes and the damage is applied; the beam is re-aimed at the target's shield point.  Ship type 6 also
 *  hits shields 0, 3 and 5 for 750 each.  The slot's last-fired time (+0x34) is always updated.
 *  @note DOS VA 0x87ec7 [asm]. */
void weapons_fire_beams(int ship)
{
  int side;
  float age;
  float pt[3];
  float off[3];
  float *vec;
  float *tgt;
  int dist;
  int damage;
  unsigned i;
  int *weap;

  dist = vec_distance((float *)(ship + 0x12c), (float *)(*(int *)(ship + 0x548) + 0x12c));
  for (i = 0; i < *(unsigned *)(ship + 0x590); i++) {
    weap = (int *)(ship + 0x59c + i * 0x3c);
    if (weap[0xe]) {
      weapons_88250(ship, off, weap);
      pt[0] = *(float *)(ship + 0x12c) + off[0];
      pt[1] = *(float *)(ship + 0x130) + off[2];
      pt[2] = *(float *)(ship + 0x134) - off[1];
      runtime_bb658(weap[0], pt);
      vec = *(float **)(*(int *)(*(int *)(*(int *)(weap[0] + 0x18) + 8) + 8) + 0xc);
      tgt = (float *)(*(int *)(ship + 0x548) + 0x12c);
      vec[0] = tgt[0] - pt[0];
      vec[1] = pt[2] - tgt[2];
      vec[2] = tgt[1] - pt[1];
      if (*(char *)(weap + 7) != (char)0) {
        vec[0] = *(float *)(weap + 8) + vec[0];
        vec[1] = *(float *)(weap + 9) + vec[1];
        vec[2] = *(float *)(weap + 10) + vec[2];
      }
      if (*(int *)(weap[2] + 0x14) >= *(int *)(*(int *)weap[2] + 0xc)) {
        *(int *)(weap[2] + 0x14) = 0;
      }
      int level = texture_cannot_play_null(weap[2]);
      if (level >= 4 && *(char *)(weap + 7) == (char)0 &&
          weapons_beam_hit_roll(dist, (int)*(float *)(*(int *)(ship + 0x548) + 0x194)) != 0) {
        age = (int)(g_game_clock - weap[0xd]) * 0.057214;
        float power = *(int *)(weap[3] + 0x44) * age;
        if (*(int *)(weap[3] + 0x30) < power) {
          power = *(int *)(weap[3] + 0x30);
        }
        damage = weapons_beam_damage(dist, (int)power);
        side = texture_8aac1(ship, *(int *)(ship + 0x548) + 0x12c);
        if (2 != *(int * )(*(int * )(ship + 0x548) + 0x1c)) {
          if (side == 6) {
            side = 5;
          }
          else if (side == 7) {
            side = 1;
          }
        }
        if (4 == level) {
          shields_could_create_shield(*(int *)(ship + 0x548), ship + 0x12c, side);
        }
        tgt = (float *)(*(int *)(*(int *)(ship + 0x548) + 0x70c) + 4);
        vec[0] = tgt[0] - pt[0];
        vec[1] = pt[2] - tgt[2];
        vec[2] = tgt[1] - pt[1];
        damage_shield_holding_at(*(int *)(*(int *)(ship + 0x548) + 0x564), side, damage);
      }
      if (*(signed char *)(ship + 0x18) == 6) {
        damage_shield_holding_at(*(int *)(*(int *)(ship + 0x548) + 0x564), 0, 0x2ee);
        damage_shield_holding_at(*(int *)(*(int *)(ship + 0x548) + 0x564), 3, 0x2ee);
        damage_shield_holding_at(*(int *)(*(int *)(ship + 0x548) + 0x564), 5, 0x2ee);
      }
      if (g_ui_mode == 7) {
        runtime_bb504(weap[0]);
      }
    }
    weap[0xd] = g_game_clock;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x88250, 81 bytes. */
void weapons_88250(int param_1,undefined4 param_2,int param_3)

{
  undefined1 local_40 [48];
  
  runtime_b82c0(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_40);
  runtime_b84b8(param_2,param_3 + 0x10,local_40);
  return;
}

undefined1 weapons_could_load_phaser(int param_1,undefined4 param_2)

{
  uint local_20;
  undefined4 *puVar3;

  {
  undefined4 *puVar4;
  undefined *local_28;
  undefined *local_2c;
  uint uVar6;
  uint local_24;
  T3DANIM *pTVar5;
  int local_1c;
  void *pvVar1;

  switch (*(undefined1 *)(param_1 + 0x18)) {
    case 0:
      local_2c = &g_phaser_bank_a_primary;
      local_28 = &g_phaser_bank_a_secondary;
      local_20 = 2;
      break;
    case 1:
      local_2c = &g_phaser_bank_b_primary;
      local_28 = &g_phaser_bank_b_secondary;
      local_20 = 2;
      break;
    case 2:
      local_2c = &g_phaser_bank_c_primary;
      local_28 = &g_phaser_bank_c_secondary;
      local_20 = 6;
      break;
    case 3:
    case 9:
      local_2c = &g_phaser_bank_d_primary;
      local_28 = &g_phaser_bank_d_secondary;
      local_20 = 2;
      break;
    case 4:
      local_2c = &g_phaser_bank_e_primary;
      local_28 = &g_phaser_bank_e_secondary;
      local_20 = 2;
      break;
    case 5:
      local_2c = &g_phaser_bank_f_primary;
      local_28 = &g_phaser_bank_f_secondary;
      local_20 = 2;
      break;
    case 6:
      local_2c = &g_phaser_bank_c_primary;
      local_28 = &g_phaser_bank_c_secondary;
      local_20 = 2;
      break;
    case 7:
      local_2c = &g_phaser_bank_g_primary;
      local_28 = &g_phaser_bank_g_secondary;
      local_20 = 2;
      break;
    case 8:
      local_2c = &g_phaser_bank_h_primary;
      local_28 = &g_phaser_bank_h_secondary;
      local_20 = 2;
      break;
    default:
      mono_print("Unknown ship type\n",*(undefined1 *)(param_1 + 0x18),0);
      return 0;
  }
  uVar6 = 2;
  for (local_24 = 0; local_24 < uVar6; local_24++) {
    memcpy((void *)(local_24 * 0xc + param_1 + 0x56c),local_2c + local_24 * 0xc,0xc);
  }
  if (local_20 != 0) {
    for (local_24 = 0; local_24 < local_20; local_24 = local_24 + 1) {
      memcpy((void *)(local_24 * 0x3c + param_1 + 0x5ac),local_28 + local_24 * 0xc,0xc);
    }
  }
  *(uint *)(param_1 + 0x590) = local_20;
  if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
    local_1c = *(int *)(*(int *)(param_1 + 0x564) + 0x20) + 0x7ec;
  }
  else {
    local_1c = *(int *)(*(int *)(param_1 + 0x564) + 0x20) + 0x4e0;
  }
  for (local_24 = 0; local_24 < *(uint *)(param_1 + 0x590); local_24++) {
    pvVar1 = _ncalloc(0x7c,"p->obj","..\\space\\weapons.cpp",0x7b0);
    *(void **)(local_24 * 0x3c + param_1 + 0x59c) = pvVar1;
    if (*(int *)(local_24 * 0x3c + param_1 + 0x59c) == 0) {
      mono_print("%s\n","No memory");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x7b1);
      sttng_fatal_error(0,"No memory",config_error_exit_code());
    }
    puVar3 = (undefined4 *)(runtime_ba4a4("PHASER.3DV"));
    if (puVar3 == (undefined4 *)0x0) {
      mono_print("%s\n","Couldn\'t load PHASER.3DV");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x7b4);
      sttng_fatal_error(0,"Couldn\'t load PHASER.3DV",config_error_exit_code());
    }
    puVar4 = (undefined4 *)(_ncalloc(0x68,"OBJLIST","..\\space\\weapons.cpp",0x7b6));
    *puVar4 = 0x3e800;
    puVar4[1] = 0x300;
    puVar4[2] = (undefined4)(puVar3);
    puVar4[0xd] = 0;
    puVar4[0xe] = 0;
    puVar4[0xf] = (undefined4)(puVar3);
    *(undefined4 **)(*(int *)(local_24 * 0x3c + param_1 + 0x59c) + 0x18) = puVar4;
    runtime_baacc(*(undefined4 *)(*(int *)(*(int *)(local_24 * 0x3c + param_1 + 0x59c) + 0x18) + 8), "PHASER.MTL");
    if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
      *(uint *)(local_24 * 0x3c + param_1 + 0x5a0) = local_24 * 0x30 + *(int *)(g_space_env_ptr + 0x88)
      ;
    }
    else {
      *(undefined4 *)(local_24 * 0x3c + param_1 + 0x5a0) = 0;
    }
    *(uint *)(local_24 * 0x3c + param_1 + 0x5a8) = local_1c + local_24 * 0x9c;
    *(undefined4 *)(local_24 * 0x3c + param_1 + 0x5a4) = 0;
  }
  pTVar5 = anim_error_reading_anim(param_2);
  *(T3DANIM **)(param_1 + 0x598) = pTVar5;
  if (*(int *)(param_1 + 0x598) == 0) {
    mono_print("%s\n","Could not load phaser animation");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",2000);
    sttng_fatal_error(0,"Could not load phaser animation",config_error_exit_code());
  }
  anim_animation_already_decompressed(*(undefined4 *)(param_1 + 0x598),"PHASER");
  return 1;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x8879a, 280 bytes. */
void weapons_8879a(int param_1,int param_2)

{
  uint local_14;
  
  dbgmenu_tools_memory_sanity_check();
  if (*(int *)(param_1 + 0x598) != 0) {
    anim_tried_delete_nonexistent(*(undefined4 *)(param_1 + 0x598));
  }
  *(undefined4 *)(param_1 + 0x598) = 0;
  dbgmenu_tools_memory_sanity_check();
  for (local_14 = 0; local_14 < *(uint *)(param_1 + 0x590); local_14++) {
    if (*(int *)(local_14 * 0x3c + param_1 + 0x5a4) != 0) {
      texture_tried_free_null(*(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a4));
      *(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a4) = 0;
    }
    *(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a0) = 0;
    if (param_2 == 0) {
      runtime_ba96c(*(undefined4 *)(*(int *)(*(int *)(local_14 * 0x3c + param_1 + 0x59c) + 0x18) + 8) );
    }
    sprite_free(*(undefined4 *)(*(int *)(local_14 * 0x3c + param_1 + 0x59c) + 0x18), "..\\space\\weapons.cpp",0x7fb);
    sprite_free(*(undefined4 *)(local_14 * 0x3c + param_1 + 0x59c),"..\\space\\weapons.cpp",0x7fc);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x888b2, 103 bytes. */
/** As weapons_gauge_init_tenths, with the level as a percentage (current / maximum * 100).
 *  @note DOS VA 0x888b2 [asm]. */
void weapons_gauge_init_percent(int *gauge, int unit)
{
  char *units;

  units = *(char **)(g_player_ship + 0x20);
  gauge[0] = (float)*(int *)(units + unit * 0x9c + 0x30) / *(int *)(units + unit * 0x9c + 0x38) * 100.0;
  gauge[1] = gauge[0];
  gauge[0xb] = (int)(units + unit * 0x9c);
}

extern int g_shield_gauge_unit_level[6];  /**< DOS 0x210e60: each shield's unit level last shown */
extern int g_shield_gauge_value[6];       /**< DOS 0x210e78: each shield gauge's percentage last shown */

/** Set (init != 0) or refresh the six shield gauges of the combat panel (g_space_env +0x88, 0x30 bytes each):
 *  each shows its unit's level as a percentage and prints it as "%3d %%" into its label (panel item 10 + i).
 *  On refresh, a gauge whose unit level or value changed is recomputed, its label redrawn (label_draw) and the
 *  gauge redrawn (gauge_draw).
 *  @note DOS VA 0x88919 [asm]. */
void weapons_shield_gauges_update(int init)
{
  unsigned i;
  char * text;
  StatusGauge * gauge;
  GaugeUnit * unit;

  if (init != 0) {
    for (i = 0; i < 6; i++) {
      gauge = &g_combat_panel->gauges[i];
      unit = gauge->unit;
      g_shield_gauge_unit_level[i] = gauge->unit->level;
      gauge->value = (float)unit->level / unit->max * 100.0;
      g_shield_gauge_value[i] = gauge->value;
      text = g_combat_panel->items[i + 10].text;
      runtime_b0b03(text, "%3d %%", gauge->value);
    }
  }
  else {
    for (i = 0; i < 6; i++) {
      gauge = &g_combat_panel->gauges[i];
      unit = gauge->unit;
      if (unit->level != g_shield_gauge_unit_level[i] || gauge->value != g_shield_gauge_value[i]) {
        gauge->value = (float)unit->level / unit->max * 100.0;
        g_shield_gauge_unit_level[i] = unit->level;
        g_shield_gauge_value[i] = gauge->value;
        text = g_combat_panel->items[i + 10].text;
        runtime_b0b03(text, "%3d %%", gauge->value);
        label_draw(&g_combat_panel->items[i + 10]);
        gauge_draw(gauge);
      }
    }
  }
}

/** Roll whether a beam hits: the chance in percent is (18000 - range) / 18000 * (6000 - evasion) / 6000 * 100
 *  (evasion: the target's +0x194, e.g. its speed), against util_random_below(100).
 *  @note DOS VA 0x88af2 [asm]. */
short weapons_beam_hit_roll(int range, int evasion)
{
  float chance;

  chance = (18000.0 - range) / 18000.0;
  chance *= (6000.0 - evasion) / 6000.0;
  chance *= 100.0;
  if ((int)util_random_below(100) < (int)chance)
    return 1;
  else
    return 0;
}

/** Beam damage at a range: none beyond 11250; else ((11250 - range) / 714 + K)^2 * power / 250.
 *  @note DOS VA 0x88b7d [asm]. */
int weapons_beam_damage(int range, int power)
{
  int d;

  if (range > 0x2bf2)
    return 0;
  d = (0x2bf2 - range) / 0x2ca + 6.75;
  d *= d;
  d *= power;
  d /= 0xfa;
  return d;
}
