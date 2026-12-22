/** @file weapons.cpp */

#define NOPROTO_weapons_create_torpedoes
#define NOPROTO_weapons_free_torpedoes
#define NOPROTO_weapons_fire_torpedo
#define NOPROTO_weapons_torpedoes_update
#define NOPROTO_texture_ship_is_cloaked

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "space_env.h"
#include "math3d.h"
#include "tactics.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Sound volume setting (read by sound_get_volume / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] Was Ghidra DAT_00210d60 (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] Was Ghidra DAT_00210e94 (DOS 0x210e94). */
#define g_space_saved_block (DAT_00210e94)

/** Float ratio computed by spcutil_combat_loop. [inf] Was Ghidra DAT_00210e00 (DOS 0x210e00). */
#define g_space_ratio (DAT_00210e00)

/** Non-zero when the space HUD state is active (spcutil_combat_loop/82ca1). [inf] Was Ghidra DAT_00210e90 (DOS 0x210e90). */
#define g_space_flag_e90 (DAT_00210e90)

/** Weapons state block (0x2260 bytes, allocated once). [dec] Was Ghidra DAT_00210e98 (DOS 0x210e98). */
#define g_weapons_state (DAT_00210e98)

/** Float threshold of the converted value in weapons_fire_torpedo. [inf] Was Ghidra DAT_000fbc73 (DOS 0xfbc73). */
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

/** Float multiplier of the target's radius for the range test in weapons_torpedoes_update. [inf] Was Ghidra DAT_000fbce4 (DOS 0xfbce4). */
#define g_weapons_range_scale (DAT_000fbce4)

/** Float minimum distance for auto-defense fire. [inf] Was Ghidra DAT_000fbd0e (DOS 0xfbd0e). */
#define g_autodefense_min_distance (DAT_000fbd0e)

/** Double scale applied to the beam length. [inf] Was Ghidra DAT_000fbd26 (DOS 0xfbd26). */
#define g_autodefense_scale (DAT_000fbd26)

/** Double maximum distance for auto-defense fire. [inf] Was Ghidra DAT_000fbd2e (DOS 0xfbd2e). */
#define g_autodefense_max_distance (DAT_000fbd2e)

/** Double range used for the auto-defense audio level. [inf] Was Ghidra DAT_000fbd36 (DOS 0xfbd36). */
#define g_autodefense_audio_range (DAT_000fbd36)

/** Phaser bank A primary data table (weapons_load_phasers selects pairs by ship class). [inf] Was Ghidra DAT_00167858 (DOS 0x167858). */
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
int euler_to_matrix(...);
int vec_mul_matrix(...);
int model_release(...);
void weapons_create_torpedoes(void);
void weapons_free_torpedoes(void);

int crt_rand(...);
int crt_sprintf(...);
int sin_cos(...);
int angle_atan2(...);
void vec_from_angles(float *out, float radius, int yaw, int pitch);
float vec_distance(float *a, float *b);
float vec_length(float *v);
int euler_to_matrix_zxy(...);
int mat_mul(...);
int camera_get_position(...);
int model_load(...);
int runtime_baacc(...);
int object_draw(...);
int vec_to_renderer(...);
void weapons_fire_torpedo(int firing_ship, char target_lock, int spread);
void weapons_torpedoes_update(void);

void weapons_draw_star(int param_1,int param_2,undefined4 param_3);
bool texture_ship_is_cloaked(int ship);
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
struct GaugePanel {
  char pad[0x84];
  PanelItem *items;      /**< +0x84 */
  StatusGauge *gauges;   /**< +0x88 */
};

extern GaugePanel *g_combat_panel;       /**< DOS 0x1896a4: g_space_env */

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
 *  view (scaled by width / 320 when the view is not 320 wide) and drawn (weapons_draw_star) when a 9 x 9 box round it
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
    sin_cos(&s, &c, roll);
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
      weapons_draw_star(sx, sy, star->color);
  }
}

/** @brief Draws a star of one of seven kinds.
 *  @note DOS VA 0x8561c, 620 bytes. */
void weapons_draw_star(int param_1,int param_2,undefined4 param_3)

{
  
  switch(param_3) {
  case 2:
    screen_put_pixel(param_1,param_2,0xa1);
    break;
  case 3:
    screen_put_pixel(param_1,param_2,0xa9);
    break;
  case 6:
    screen_put_pixel(param_1,param_2,0x84);
    screen_put_pixel(param_1 + -1,param_2,0x82);
    screen_put_pixel(param_1 + 1,param_2,0x82);
    break;
  case 1:
    screen_put_pixel(param_1,param_2,0x87);
    screen_put_pixel(param_1 + -1,param_2,0x84);
    screen_put_pixel(param_1 + 1,param_2,0x84);
    screen_put_pixel(param_1 + -2,param_2,0x82);
    screen_put_pixel(param_1 + 2,param_2,0x82);
    screen_put_pixel(param_1,param_2 + 1,0x82);
    screen_put_pixel(param_1,param_2 + -1,0x82);
    break;
  case 5:
    screen_put_pixel(param_1,param_2,0x84);
    screen_put_pixel(param_1 + -1,param_2,0x82);
    screen_put_pixel(param_1 + 1,param_2,0x82);
    screen_put_pixel(param_1,param_2 + 1,0x82);
    screen_put_pixel(param_1,param_2 + -1,0x82);
    break;
  case 4:
    screen_put_pixel(param_1,param_2,0x84);
    screen_put_pixel(param_1 + -1,param_2 + -1,0x82);
    screen_put_pixel(param_1 + 1,param_2 + -1,0x82);
    screen_put_pixel(param_1 + -1,param_2 + 1,0x82);
    screen_put_pixel(param_1 + 1,param_2 + 1,0x82);
    break;
  case 0:
  default:
    if ((int)crt_rand() > 0xfff) {
      screen_put_pixel(param_1,param_2,0x84);
    }
    else {
      screen_put_pixel(param_1,param_2,0x87);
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

/** @brief Creates the pool of 100 torpedoes in flight. */
void weapons_create_torpedoes(void)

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

/** @brief Frees the pool of torpedoes in flight.
 *  @note DOS VA 0x85b0f, 41 bytes. */
void weapons_free_torpedoes(void)

{
  util_free(g_weapons_state);
  g_weapons_state = (undefined4)((Menu *)0x0);
  return;
}

/** Load a ship's photon torpedo graphics: the PHOTON.3DV model in a new object (+0x558) with its PHOTON.MTL
 *  materials, the "TORPEDO" billboard animation (+0x55c, from anim_file) and its animated texture (+0x560),
 *  applied with PHOTON.LBM. Any failure is fatal.
 *  @note DOS VA 0x85b38 [asm]. */
void weapons_load_torpedo(int ship, int anim_file)
{
  int *list;
  int model;

  *(void **)(ship + 0x558) = mem_alloc(0x7c, "OBJECT", "..\\space\\weapons.cpp", 0x191);
  model = model_load("PHOTON.3DV");
  if (model == 0) {
    mono_print("%s\n", "Can not load object file!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x194);
    sttng_fatal_error(0, "Can not load object file!", config_error_exit_code());
  }
  list = (int *)mem_alloc(0x68, "OBJLIST", "..\\space\\weapons.cpp", 0x196);
  list[0] = 0x3e800;
  list[1] = 0x300;
  list[2] = model;
  list[0xd] = 0;
  list[0xe] = 0;
  list[0xf] = model;
  *(int **)(*(int *)(ship + 0x558) + 0x18) = list;
  runtime_baacc(*(int *)(*(int *)(*(int *)(ship + 0x558) + 0x18) + 8), "PHOTON.MTL");
  *(T3DANIM **)(ship + 0x55c) = anim_load(anim_file);
  anim_decompress_frames(*(int *)(ship + 0x55c), "TORPEDO");
  if (*(int *)(ship + 0x55c) == 0) {
    mono_print("%s\n", "Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x1a7);
    sttng_fatal_error(0, "Torpedo billboard load failed!", config_error_exit_code());
  }
  *(int **)(ship + 0x560) = texture_anim_create(*(int **)(ship + 0x55c), "e->t_txtr");
  if (*(int *)(ship + 0x560) == 0) {
    mono_print("%s\n", "Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x1ac);
    sttng_fatal_error(0, "Torpedo billboard load failed!", config_error_exit_code());
  }
  texture_bind_animation(*(int *)(ship + 0x558), *(int *)(ship + 0x560), "PHOTON.LBM");
}

/** @brief Cancels a ship's torpedoes and frees their model, animation and texture.
 *  @note DOS VA 0x85d5c, 190 bytes. */
void weapons_free_torpedo_model(int param_1,int param_2)

{
  weapons_torpedoes_cancel_for(param_1);
  anim_free(*(undefined4 *)(param_1 + 0x55c));
  texture_anim_free(*(undefined4 *)(param_1 + 0x560));
  if (param_2 == 0) {
    model_release(*(undefined4 *)(*(int *)(*(int *)(param_1 + 0x558) + 0x18) + 8));
  }
  mem_free(*(undefined4 *)(*(int *)(param_1 + 0x558) + 0x18),"..\\space\\weapons.cpp",0x1be);
  mem_free(*(undefined4 *)(param_1 + 0x558),"..\\space\\weapons.cpp",0x1bf);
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

struct ShipPowerBlock;
struct LauncherUnits;
/** Bits of FiringShip::flags that a torpedo launch reads or sets. */
enum FiringShipFlag {
  SHIP_ATTACKED = 1, SHIP_UNDER_FIRE = 2, SHIP_ATTACKING = 4, SHIP_WEAPONS_WORK = 0x400,
  SHIP_ATTACK_PENDING = 0x8000000, SHIP_TORPEDO_REFUSED = 0x10000000
};
/** The fields of a combat ship that a torpedo launch uses. */
struct FiringShip {
  byte unknown_000[0x15];
  int class_dword;                     /**< +0x15: ship type in the top byte (2 = the player's) */
  byte unknown_019[0xb];
  int disabled;                        /**< +0x24 */
  uint flags;                          /**< +0x28: FiringShipFlag */
  byte unknown_02c[0x9c];
  uint camera_flags;                   /**< +0xc8 */
  byte unknown_0cc[0x44];
  int cloak_level;                     /**< +0x110: 0x4000 = fully cloaked */
  byte unknown_114[0x10];
  char *audio;                         /**< +0x124 */
  byte unknown_128[4];
  float position[3];                   /**< +0x12c */
  byte unknown_138[0x18];
  int yaw, pitch, roll;                /**< +0x150 */
  byte unknown_15c[0x38];
  float speed;                         /**< +0x194: negative astern */
  byte unknown_198[0x3b0];
  FiringShip *target;                  /**< +0x548 */
  byte unknown_54c[0xc];
  int weapon_model;                    /**< +0x558 */
  byte unknown_55c[4];
  int *torpedo_animation;              /**< +0x560 */
  ShipPowerBlock *power;        /**< +0x564 */
  byte unknown_568[0x25c];
  int auto_defense_tick;               /**< +0x7c4 */
  byte unknown_7c8[0x1c];
  int mission_role;                    /**< +0x7e4 */
};
/** The part of a ship's engineering state that holds its torpedo supply. */
struct ShipPowerBlock {
  byte unknown_00[0x20];
  LauncherUnits *units;         /**< +0x20 */
  byte unknown_24[0x7c];
  int torpedoes;                       /**< +0xa0 */
  byte unknown_a4[0x1c];
  int battle_state;                    /**< +0xc0: 1 attacker, 2 attacked */
};
/** Power of the two launcher units in a ship's unit table. */
struct LauncherUnits { byte unknown_000[0x648]; int fore_power; byte unknown_64c[0x98]; int aft_power; };
/** The launcher unit's own stock. */
struct LauncherSupply { byte unknown_00[0x30]; int supply; };
/** The player's launcher on the tactical panel (0x30 bytes). */
struct PlayerLauncher { int selected; int loaded; byte unknown_08[0x24]; LauncherSupply *unit; };

#define SHIP_KIND(s) ((s)->class_dword >> 0x18)
#define COMBAT_PLAYER (*(FiringShip **)&g_Combat_211380->field_0xc)
#define SPACE_LAUNCHERS (*(PlayerLauncher **)(g_space_env_ptr + 0x88))
#define LAUNCH_ABS(x) ((x) > 0.0f ? (x) : -(x))
/** Distance ahead of the ship at which a torpedo appears: grows with the speed. */
#define LAUNCH_OFFSET(speed,add,limit) (LAUNCH_ABS(speed) + (add) > (limit) ? LAUNCH_ABS(speed) + (add) : 525.0f)

/** Queue a torpedo salvo, apply launch spread and update both ships' combat state.
 *  @note DOS VA 0x85e1a, 2772 bytes. */
void weapons_fire_torpedo(FiringShip *ship, char target_lock, int spread)
{
  char player_firing;
  int shots;
  int yaw_offset;
  int yaw_step;
  int launcher;
  ShipPowerBlock *power;
  PlayerLauncher *loaded;
  uint shot;
  uint slot;
  TorpedoFlight *torpedo;

  shots = 0;
  yaw_offset = 0;
  yaw_step = 0;
  launcher = 0;
  player_firing = 0;
  if (ship != 0 && ship->target != 0 && ship->power != 0) {
    if (!(!(ship->flags & SHIP_WEAPONS_WORK) ? 1 : 0)) {
      if (SHIP_KIND(ship) == 9 && ship->mission_role != 6) {
        ship->flags |= SHIP_TORPEDO_REFUSED;
      }
      else if (ship->target->disabled == 0 && ship->cloak_level != 0x4000) {
        power = ship->power;
        if (g_ai_active == 0) {
          anim_tactical_ai_enable();
        }
        if (SHIP_KIND(ship) == 2) {
          player_firing = 1;
          if (SHIP_KIND(ship->target) == 6) {
            if (COMBAT_PLAYER->auto_defense_tick == 0) {
              COMBAT_PLAYER->auto_defense_tick = g_game_clock + (util_random_below(0x369) + 0x5af);
            }
            weapons_fire_phasers((int)COMBAT_PLAYER->target);
          }
        }
        launcher = weapons_torpedo_launcher_for((int)ship,(int)ship->target);
        if (SHIP_KIND(ship) == 2) {
          loaded = &SPACE_LAUNCHERS[launcher];
          shots = loaded->selected < loaded->loaded ? loaded->selected : loaded->loaded;
          loaded->selected -= shots;
          loaded->unit->supply -= shots;
        }
        else {
          shots = util_random_below(g_difficulty * 2) + 2;
          shots = shots < power->torpedoes ? shots : power->torpedoes;
          if (launcher == 7) {
            if (power->units->aft_power == 0) {
              return;
            }
          }
          else {
            if (power->units->fore_power == 0) {
              return;
            }
          }
          if (shots != 0) {
            power->torpedoes -= shots;
            sound_cue_play(0x1a,0);
          }
        }
        if (shots <= 0) {
          if (SHIP_KIND(ship) == 2) {
            if (SPACE_LAUNCHERS[6].selected == 0 && SPACE_LAUNCHERS[7].selected == 0) {
              if (!*(byte *)(g_space_env_ptr + 0x75)) {
                sound_cue_play(0x20,0);
              }
            }
          }
        }
        else {
          if (vec_distance(ship->position,ship->target->position) < 1000.0f) {
            if (SHIP_KIND(ship) == 2) {
              if (!*(byte *)(g_space_env_ptr + 0x75)) {
                sound_cue_play(0x27,0);
              }
            }
          }
          else {
            if (shots > 1) {
              if (SHIP_KIND(ship) == 2 && (int)g_space_saved_block > 0) {
                yaw_offset = -((int)g_space_saved_block >> 1);
                yaw_step = (int)g_space_saved_block / (shots - 1);
              }
              else if (spread > 0) {
                yaw_offset = -(spread >> 1);
                yaw_step = spread / (shots - 1);
              }
            }
            if (texture_ship_is_cloaked((int)ship->target)) {
              mono_print("Target cloaked - no weapons lock.\n");
              target_lock = 0;
            }
            for (shot = 0; shot < shots; shot++) {
              if ((int)g_space_flag_e90 > 0x62) {
                break;
              }
              g_space_flag_e90 += 1;
              for (slot = 0; slot < 100; slot++) {
                if ((*(TorpedoFlight **)&g_weapons_state)[slot].active == (char)0) {
                  break;
                }
              }
              torpedo = &((TorpedoFlight *)g_weapons_state)[slot];
              torpedo->lock_on = target_lock;
              torpedo->active = 1;
              torpedo->firing_ship = (int)ship;
              if (launcher == 7) {
                if (ship->speed > 0.0f) {
                  mono_print("Aft-\n");
                  torpedo->launch_offset = LAUNCH_OFFSET(ship->speed,-525.0f,525.0f);
                }
                else {
                  mono_print("Aft+\n");
                  torpedo->launch_offset = LAUNCH_OFFSET(ship->speed,525.0f,525.0f);
                }
              }
              else if (0.0f > ship->speed) {
                mono_print("Fore-\n");
                torpedo->launch_offset = LAUNCH_OFFSET(ship->speed,-525.0f,525.0f);
              }
              else {
                mono_print("Fore+\n");
                torpedo->launch_offset = LAUNCH_OFFSET(ship->speed,525.0f,525.0f);
              }
              torpedo->flight_range = vec_distance(ship->position,ship->target->position) * 0.5;
              weapons_ship_hardpoint((char *)ship,torpedo->position,0);
              torpedo->position[0] = (int)util_random_below(3) + ship->position[0] + torpedo->position[0];
              torpedo->position[1] = (int)util_random_below(3) + ship->position[1] + torpedo->position[1];
              torpedo->position[2] = (int)util_random_below(3) + ship->position[2] + torpedo->position[2];
              torpedo->yaw = ship->yaw + yaw_offset;
              if (launcher == 7) {
                torpedo->pitch = ship->pitch + 0x2000;
              }
              else {
                torpedo->pitch = ship->pitch;
              }
              torpedo->roll = ship->roll;
              yaw_offset += yaw_step;
              torpedo->yaw &= 0x3fff;
              torpedo->pitch &= 0x3fff;
              torpedo->roll &= 0x3fff;
              torpedo->animation = ship->torpedo_animation;
              torpedo->frame_count = *(undefined4 *)(*torpedo->animation + 0xc);
              torpedo->frame_index = (int)util_random_below(torpedo->frame_count - 1) > 0 ? (int)util_random_below(torpedo->frame_count - 1) : 0;
              if (player_firing) {
                torpedo->lock_on = g_space_anim_a;
              }
              else {
                torpedo->lock_on = 1;
              }
              torpedo->target_ship = (int)ship->target;
              torpedo->weapon_model = ship->weapon_model;
              torpedo->expiry_tick = g_game_clock + 0x2d81;
              if (torpedo->lock_on) {
                torpedo->impact_tick = g_game_clock + 0x246;
              }
              else {
                torpedo->impact_tick = g_game_clock + 0x640;
              }
              torpedo->launch_tick = shot * (util_random_below(0x1e) + 0x28) + g_game_clock;
            }
            if (!(ship->flags & SHIP_ATTACKING) ? 1 : 0) {
              if (player_firing) {
                ai_run_battle_script(ship,2);
                ai_run_battle_script(ship->target,2);
              }
              else {
                ai_run_battle_script(ship,3);
                ai_run_battle_script(ship->target,3);
              }
              ship->flags |= SHIP_ATTACKING;
            }
            ship->power->battle_state = 1;
            ship->target->power->battle_state = 2;
            if ((ship->flags & SHIP_ATTACK_PENDING) ? 1 : 0) {
              ship->flags &= ~SHIP_ATTACK_PENDING;
            }
            if (!(ship->target->flags & SHIP_ATTACKED) ? 1 : 0) {
              ship->target->flags |= SHIP_UNDER_FIRE;
              ship->target->flags |= SHIP_ATTACKED;
            }
            else {
              ship->target->flags &= ~SHIP_UNDER_FIRE;
            }
            camera_request(ship,0,ship->camera_flags | 0x4000);
            if (SHIP_KIND(ship) == 2) {
              audio_cue_schedule(0x22,0x91,0);
            }
            if (ship->audio != 0) {
              float volume;
              float listener[3];
              float distance;

              volume = (int)g_sound_volume;
              camera_get_position(listener);
              distance = vec_distance(ship->position,listener);
              if (distance > *(double *)&g_weapons_audio_max_distance) {
                volume = 0.0;
              }
              else {
                volume = ((*(double *)&g_weapons_audio_range - distance) / *(double *)&g_weapons_audio_range) * (int)g_sound_volume;
              }
              units_control_audio(ship->audio,1,8,0,(int)volume);
            }
          }
        }
      }
    }
  }
}

/** @brief Moves every torpedo in flight by one step.  A torpedo that reaches its target shows the hit on the shield, damages the
 *  facing that was struck and frees its slot; one that expires, or whose target is dead, just frees its slot.  The rest
 *  speed up, animate and, while locked on, turn towards the target (or look for a new one when they overshoot).
 *  @note [asm] DOS 0x868ee, 1383 bytes. */
void weapons_torpedoes_update(void)
{
  unsigned slot;
  unsigned seen;
  TorpedoFlight *torpedo;
  int range;
  float step;
  char homing;
  int turn_yaw;
  int turn_pitch;
  int found;
  float offset[3];
  int heading[3];

  slot = 0;
  seen = 0;
  step = 0;
  do {
    if ((signed char)(*(TorpedoFlight **)&g_weapons_state)[slot].active != (signed char)0) {
      seen++;
      torpedo = &(*(TorpedoFlight **)&g_weapons_state)[slot];
      if ((int)torpedo->launch_tick <= (int)g_game_clock) {
        offset[0] = torpedo->position[0];
        offset[1] = torpedo->position[1];
        offset[2] = torpedo->position[2];
        step = (float)torpedo->launch_offset * *(float *)&g_space_ratio;
        vec_from_angles(offset, step, torpedo->yaw, torpedo->pitch);
        torpedo->position[0] += offset[0];
        {
          torpedo->position[1] += offset[1];
          torpedo->position[2] += offset[2];
          vec_to_renderer(torpedo->weapon_model, torpedo->position);
          range = (int)vec_distance(torpedo->position, (float *)(torpedo->target_ship + 0x12c));
          if (range < torpedo->launch_offset) {
            offset[0] -= *(float *)(torpedo->target_ship + 0x138);
            offset[1] -= *(float *)(torpedo->target_ship + 0x13c);
            offset[2] -= *(float *)(torpedo->target_ship + 0x140);
            if ((float)range - *(float *)(torpedo->target_ship + 0x2c) < vec_length(offset)) {
              if (*(signed char *)(torpedo->target_ship + 0x708) == (signed char)0) {
                fx_explosion_start(torpedo->target_ship);
              }
              if (*(int *)(torpedo->firing_ship + 0x15) >> 0x18 == 2) {
                sound_cue_play(0x21,0);
              }
              int side = texture_ship_side_of_point(torpedo->firing_ship, torpedo->target_ship + 0x12c);
              if (*(int *)(torpedo->target_ship + 0x1c) != 2) {
                if (side == 6) {
                  side = 5;
                }
                else if (side == 7) {
                  side = 1;
                }
              }
              if (*(signed char *)(torpedo->target_ship + 0x710) == (signed char)0) {
                shields_could_create_shield(torpedo->target_ship, torpedo->position, side);
              }
              damage_apply_torpedo_hit(*(undefined4 *)(torpedo->target_ship + 0x564), side, 1);
              torpedo->active = 0;
              g_space_flag_e90--;
              continue;
            }
          }
          if ((int)g_game_clock > (int)torpedo->expiry_tick || *(int *)(torpedo->target_ship + 0x24) != 0) {
            torpedo->active = 0;
            g_space_flag_e90--;
            if (*(int *)(torpedo->firing_ship + 0x1c) == 2) {
              sound_cue_play(0x1f,0);
            }
            continue;
          }
          torpedo->animation[5] = torpedo->frame_index++;
          if ((int)torpedo->frame_index >= (int)torpedo->frame_count) {
            torpedo->frame_index = 0;
          }
          texture_anim_step(torpedo->animation);
          if (g_ui_mode == 7) {
            object_draw(torpedo->weapon_model);
          }
          if (torpedo->lock_on != (char)0 && ((*(unsigned *)(torpedo->target_ship + 0x28) & 0x80) == 0 ? 1 : 0)) {
            if (torpedo->launch_offset < 900) {
              torpedo->launch_offset += 0xf;
            }
            if (range < torpedo->flight_range || (int)g_game_clock > (int)torpedo->impact_tick) {
              homing = 1;
              if ((int)torpedo->pitch > 0x1000 && (int)torpedo->pitch < 0x3000) {
                torpedo->yaw += 0x2000;
                torpedo->roll += 0x2000;
                if ((int)torpedo->pitch < 0x2000) {
                  torpedo->pitch = 0x2000 - torpedo->pitch;
                }
                else {
                  torpedo->pitch = 0x4000 - (torpedo->pitch - 0x2000);
                }
                torpedo->yaw &= 0x3fff;
                torpedo->pitch &= 0x3fff;
                torpedo->roll &= 0x3fff;
              }
              texture_angles_to_point((uint *)heading,*(Vec3f *)(torpedo->target_ship + 0x12c),*(Vec3f *)torpedo->position);
              turn_yaw = heading[0] - torpedo->yaw;
              turn_pitch = heading[1] - torpedo->pitch;
              turn_yaw &= 0x3fff;
              turn_pitch &= 0x3fff;
              if (torpedo->launch_offset < 0x6d6) {
                torpedo->launch_offset += 0x1e;
              }
              if (*(int *)(torpedo->firing_ship + 0x15) >> 0x18 == 2) {
                sound_cue_play(0x25,0);
              }
              if (turn_yaw != 0 || turn_pitch != 0) {
                if (!texture_ship_is_cloaked(torpedo->target_ship)) {
                  if (range < 800) {
                    torpedo->yaw += turn_yaw;
                    torpedo->pitch += turn_pitch;
                  }
                  else {
                    torpedo->yaw += weapons_turn_step(turn_yaw);
                    torpedo->pitch += weapons_turn_step(turn_pitch);
                  }
                }
                if ((float)range > *(float *)(torpedo->target_ship + 0x2c) * *(float *)&g_weapons_range_scale) {
                  if (g_space_anim_a && ((turn_yaw > 0x564 && turn_yaw < 0x3b4c) || (turn_pitch > 0x564 && turn_pitch < 0x3b4c))) {
                    if (g_space_anim_a) {
                      found = (int)weapons_torpedo_find_target((char *)torpedo);
                      if (found != 0) {
                        torpedo->target_ship = found;
                      }
                      else {
                        {
                          torpedo->lock_on = 0;
                        }
                      }
                    }
                  }
                }
              }
            }
          }
          if (seen >= g_space_flag_e90) {
            slot = 100;
          }
        }
      }
    }
  } while (++slot < 100);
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
    crt_sprintf(g_torpedo_gauge_text, "%d", gauge->prev);
    cpputils_fill_rect(0x10c, 0x164, 0x122, 0x178, 0);
    screen_mark_dirty(0x10c, 0x164, 0x122, 0x178);
    awayteam_draw_panel_text(0x10c, 0x164, g_torpedo_gauge_text);
    gauge = &g_combat_panel->gauges[7];
    unit = gauge->unit;
    gauge->value = unit->level;
    if (unit->level != g_torpedo_gauge_level[1])
      gauge_draw(gauge);
    g_torpedo_gauge_level[1] = unit->level;
    crt_sprintf(g_torpedo_gauge_text, "%d", gauge->prev);
    cpputils_fill_rect(0x10c, 0x19e, 0x122, 0x1b2, 0);
    screen_mark_dirty(0x10c, 0x19e, 0x122, 0x1b2);
    awayteam_draw_panel_text(0x10c, 0x19e, g_torpedo_gauge_text);
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87185, 267 bytes. */
/** Find a ship for a homing torpedo: the first ship other than ours (+0x15 top byte 2) whose bearing from the
 *  torpedo (texture_angles_to_point, from its position +0x24) is within 0x564 (about 30 degrees) of the torpedo's heading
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
      texture_angles_to_point((uint *)bearing, *(Vec3f *)(ship + 300), *(Vec3f *)(torpedo + 0x24));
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
/** Pick the torpedo launcher that faces a target: texture_ship_side_of_point gives the target's side of the ship as three
 *  plane bits; sides 0, 1, 4 and 5 use launcher 6, the others launcher 7.
 *  @note DOS VA 0x87290 [asm]. */
int weapons_torpedo_launcher_for(int ship, int target)
{
  switch (texture_ship_side_of_point(ship, target + 300)) {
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
  switch (texture_ship_side_of_point(ship, *(int *)(ship + 0x548) + 300)) {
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

void weapons_fire_phasers(int ship)
{
  int panel;
  int *launcher;
  char missed;
  int i;
  int target_heading;
  int target_pitch;
  int hit_chance;
  float distance;
  float target_radius;
  int by_player;

  panel = 0;
  launcher = 0;
  missed = 0;
  if (ship == 0 || *(int *)(ship + 0x548) == 0) {
    return;
  }
  if (*(int *)(*(int *)(ship + 0x548) + 0x24) != 0) {
    return;
  }
  if (texture_ship_is_cloaked(*(undefined4 *)(ship + 0x548)) || *(int *)(ship + 0x110) == 0x4000) {
    return;
  }
  if ((!(bool)(*(int *)(ship + 0x29) & 2)) ? 1 : 0) {
    return;
  }
  if (*(int *)(ship + 0x594) != 0) {
    return;
  }
  by_player = 0;
  if (*(int *)(ship + 0x15) >> 0x18 == 2) {
    by_player = 1;
    if (*(int *)(*(int *)(ship + 0x548) + 0x15) >> 0x18 == 6) {
      if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) == 0) {
        *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x7c4) = *(int *)&g_game_clock + (util_random_below(0x369) + 0x5af);
      }
      weapons_fire_phasers(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x548));
    }
  }
  else {
    if (*(int *)(ship + 0x15) >> 0x18 == 6) {
      scanner_add_message(*(undefined4 *)(ship + 0x1c),"Engaging auto-defenses.");
    }
    if (*(char *)(g_space_env_ptr + 0x75) != '\0' && (g_space_fx_mode != 4 || (int)g_space_anim_a == 0)) {
      g_space_anim_a = 1;
      anim_set_weapons(g_space_anim_a);
      anim_sliders_full();
      panel = *(int *)(*(int *)(g_space_env_ptr + 0x28) + 0xe3c);
      *(int *)(panel + 4) = 100;
      panel = *(int *)(*(int *)(g_space_env_ptr + 0x28) + 0xe90);
      *(int *)(panel + 4) = 100;
      if (g_space_fx_mode != 4) {
        fx_set_alert_level_quiet(4);
      }
    }
  }
  hit_chance = texture_hit_chance(ship);
  target_heading = *(int *)(*(int *)(ship + 0x548) + 0x150);
  target_pitch = *(int *)(*(int *)(ship + 0x548) + 0x154);
  *(int *)&target_radius = *(int *)(*(int *)(ship + 0x548) + 0x2c);
  if (g_ai_active == 0) {
    anim_tactical_ai_enable();
  }
  distance = vec_distance((float *)(ship + 300),(float *)(*(int *)(ship + 0x548) + 300));
  if (distance > 11250.0f) {
    if (by_player != 0) {
      sound_cue_play(0x28,0);
    }
    if (*(int *)(ship + 0x15) >> 0x18 != 6) {
      return;
    }
  }
  for (i = 0; i < *(uint *)(ship + 0x590); i++) {
    if (by_player != 0) {
      panel = *(int *)(g_space_env_ptr + 0x88) + i * 0x30;
    }
    launcher = (int *)(ship + 0x59c + i * 0x3c);
    if (launcher[0xe] == 0) {
      launcher[0xd] = *(int *)&g_game_clock;
      if (launcher[1] != 0) {
        if (*(int *)launcher[1] > 0 && *(int *)(launcher[1] + 4) > 0 && weapons_launcher_can_fire(ship,i)) {
          launcher[0xe] = 1;
        }
      }
      else if (weapons_launcher_can_fire(ship,i) && launcher[3] != 0 && *(int *)(launcher[3] + 0x30) > 0x19) {
        launcher[0xe] = 1;
      }
      if (launcher[0xe] != 0) {
        if (by_player != 0) {
          launcher[0xb] = *(int *)(panel + 4);
        }
        else {
          launcher[0xc] = *(int *)&g_game_clock + 0x369 + util_random_below(g_difficulty * 0x246);
        }
        launcher[2] = (int)texture_anim_create(*(int **)(ship + 0x598),"Fp->txtr");
        if (launcher[2] != 0) {
          texture_bind_animation(launcher[0],launcher[2],"PHASER1.LBM");
        }
        *(int *)(ship + 0x594) += 1;
        if ((int)util_random_below(100) >= hit_chance) {
          int yaw;
          int pitch;
          int swap;

          missed = 1;
          *(char *)(launcher + 7) = 1;
          yaw = 0x564 - util_random_below(0xa80);
          pitch = 0x2b2 - util_random_below(0x564);
          yaw &= 0x3fff;
          pitch &= 0x3fff;
          vec_from_angles((float *)(launcher + 8),target_radius * 0.75,yaw,pitch);
          swap = launcher[9];
          *(float *)&launcher[9] = -*(float *)&launcher[10];
          launcher[10] = swap;
          launcher[0xc] = *(int *)&g_game_clock + 0x123;
        }
        else {
          *(char *)(launcher + 7) = 0;
        }
      }
    }
  }
  if (missed && by_player != 0) {
    audio_cue_schedule(0x1c,0x91,0);
  }
  if (*(int *)(ship + 0x594) != 0) {
    if ((!(bool)(*(int *)(ship + 0x28) & 4)) ? 1 : 0) {
      if (by_player != 0) {
        ai_run_battle_script(ship,2);
        ai_run_battle_script(*(undefined4 *)(ship + 0x548),2);
      }
      else {
        ai_run_battle_script(ship,3);
        ai_run_battle_script(*(undefined4 *)(ship + 0x548),3);
      }
      *(byte *)(ship + 0x28) |= 4;
    }
    *(int *)(*(int *)(ship + 0x564) + 0xc0) = 1;
    *(int *)(*(int *)(*(int *)(ship + 0x548) + 0x564) + 0xc0) = 2;
    if (((bool)(*(int *)(ship + 0x2b) & 8)) ? 1 : 0) {
      *(byte *)(ship + 0x2b) &= 0xf7;
    }
    if ((!(bool)(*(int *)(*(int *)(ship + 0x548) + 0x28) & 1)) ? 1 : 0) {
      *(byte *)(*(int *)(ship + 0x548) + 0x28) |= 2;
      *(byte *)(*(int *)(ship + 0x548) + 0x28) |= 1;
    }
    else {
      *(byte *)(*(int *)(ship + 0x548) + 0x28) &= 0xfd;
    }
    if (by_player != 0) {
      sound_cue_play(0x1e,0);
    }
    else {
      sound_cue_play(0x1a,0);
    }
    if (*(int *)(ship + 0x120) != 0) {
      float volume = *(int *)&g_sound_volume;
      float camera[3];
      float range;

      camera_get_position(camera);
      range = vec_distance((float *)(ship + 300),camera);
      if (range > 8500.0) {
        volume = 0.0f;
      }
      else {
        volume = *(int *)&g_sound_volume * ((8500.0 - range) / 8500.0);
      }
      units_control_audio(*(char **)(ship + 0x120),1,8,0,(int)volume);
    }
    camera_request(ship,0,*(uint *)(ship + 200) | 0x4000);
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x87b0c, 955 bytes. */
/** A ship's beam weapon slot (0x3c bytes, ship +0x59c, count at +0x590, number firing at +0x594). */
struct BeamSlot {
  int unknown0;
  StatusGauge *drain;    /**< +0x04: the gauge this beam drains, or 0 */
  int effect;            /**< +0x08: the beam's 3D effect (freed by texture_anim_free) */
  char *lock;            /**< +0x0c: object whose +0x30 is cleared when the beam ends */
  char pad10[0xc];
  char timed;            /**< +0x1c: the beam stops at end_time */
  char pad1d[0xf];
  int restore;           /**< +0x2c: the drained gauge's value to restore when the beam ends */
  int end_time;          /**< +0x30: game clock when it stops */
  int start_time;        /**< +0x34: game clock when it last fired */
  int active;            /**< +0x38: firing */
};

/** Run a ship's firing beams for one frame. With no target, a target that texture_ship_is_cloaked rejects or the ship's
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
  if (*(int *)(ship + 0x548) == 0 || texture_ship_is_cloaked(*(int *)(ship + 0x548)) || *(int *)(ship + 0x110) == 0x4000) {
    for (i = 0; i < *(unsigned *)(ship + 0x590); i++) {
      beam = &((BeamSlot *)(ship + 0x59c))[i];
      if (beam->active != 0) {
        if (beam->effect != 0)
          texture_anim_free(beam->effect);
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
        texture_anim_free(beam->effect);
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
            texture_anim_free(beam->effect);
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
          texture_anim_free(beam->effect);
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
 *  the beam's 3D effect is placed at the weapon mount (weapons_mount_offset gives the mount offset) and aimed at the
 *  target (+0x548), plus the slot's aim offset when +0x1c is set.  Once the beam has charged (level >= 4 from
 *  texture_anim_step), is not offset-aimed and the range check passes (weapons_beam_hit_roll), the damage grows
 *  with the time held (capped by the weapon's maximum), the hit side is chosen (texture_ship_side_of_point), the shield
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
      weapons_mount_offset(ship, off, weap);
      pt[0] = *(float *)(ship + 0x12c) + off[0];
      pt[1] = *(float *)(ship + 0x130) + off[2];
      pt[2] = *(float *)(ship + 0x134) - off[1];
      vec_to_renderer(weap[0], pt);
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
      int level = texture_anim_step(weap[2]);
      if (level >= 4 && *(char *)(weap + 7) == (char)0 &&
          weapons_beam_hit_roll(dist, (int)*(float *)(*(int *)(ship + 0x548) + 0x194)) != 0) {
        age = (int)(g_game_clock - weap[0xd]) * 0.057214;
        float power = *(int *)(weap[3] + 0x44) * age;
        if (*(int *)(weap[3] + 0x30) < power) {
          power = *(int *)(weap[3] + 0x30);
        }
        damage = weapons_beam_damage(dist, (int)power);
        side = texture_ship_side_of_point(ship, *(int *)(ship + 0x548) + 0x12c);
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
        damage_apply_beam_hit(*(int *)(*(int *)(ship + 0x548) + 0x564), side, damage);
      }
      if (*(signed char *)(ship + 0x18) == 6) {
        damage_apply_beam_hit(*(int *)(*(int *)(ship + 0x548) + 0x564), 0, 0x2ee);
        damage_apply_beam_hit(*(int *)(*(int *)(ship + 0x548) + 0x564), 3, 0x2ee);
        damage_apply_beam_hit(*(int *)(*(int *)(ship + 0x548) + 0x564), 5, 0x2ee);
      }
      if (g_ui_mode == 7) {
        object_draw(weap[0]);
      }
    }
    weap[0xd] = g_game_clock;
  }
}

/** @brief Turns a weapon mount's position with the ship.
 *  @note DOS VA 0x88250, 81 bytes. */
void weapons_mount_offset(int param_1,undefined4 param_2,int param_3)

{
  undefined1 local_40 [48];
  
  euler_to_matrix(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_40);
  vec_mul_matrix(param_2,param_3 + 0x10,local_40);
  return;
}

/** One engineering unit of the ship's list, as far as the weapons use it. */
struct UnitRecord9c { byte unknown_00[0x9c]; };
/** The 3D object drawn for a beam (0x7c bytes). */
struct PhaserObject { byte unknown_00[0x18]; undefined4 *node; byte unknown_1c[0x60]; };
/** A ship's beam weapon as it is loaded (same record as BeamSlot). */
struct PhaserSlot {
  PhaserObject *object;
  PanelGauge *gauge;             /**< +0x04: charge gauge, player's ship only */
  int effect;                    /**< +0x08 */
  UnitRecord9c *unit;            /**< +0x0c */
  Vec3 origin;                   /**< +0x10 */
  byte unknown_1c[0x20];
};
/** The weapon part of a combat ship (offsets from the ship record). [asm] weapons_load_phasers */
struct CombatShipWeapons {
  byte unknown_000[0x564];
  char *body;                    /**< +0x564: owner; its +0x20 is the engineering unit list */
  byte unknown_568[4];
  Vec3 hardpoints[3];            /**< +0x56c: where the beams end up on the hull */
  unsigned beam_count;           /**< +0x590 */
  int beams_firing;              /**< +0x594 */
  T3DANIM *beam_texture;         /**< +0x598 */
  PhaserSlot beams[1];           /**< +0x59c: beam_count entries */
};

/** Load a ship's phasers: copy the hardpoints and beam origins of its type, then make a 3D object for every beam,
 *  bind it to its engineering unit (and gauge for the player's ship), and load the beam animation `anim_name`.
 *  @return 1, or 0 for an unknown ship type. @note [asm] DOS VA 0x882a1, 1273 bytes. */
undefined1 weapons_load_phasers(int param_1,undefined4 anim_name)
{
  undefined4 *node;
  undefined4 *model;
  Vec3 *hardpoints;
  Vec3 *origins;
  unsigned hardpoint_count;
  unsigned beam_count;

  hardpoints = 0;
  char *unit;
  unsigned i;

  origins = 0;
  hardpoint_count = 0;
  beam_count = 0;
  switch (*(byte *)(param_1 + 0x18)) {
    case 0:
      hardpoints = (Vec3 *)&g_phaser_bank_a_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_a_secondary;
      beam_count = 2;
      break;
    case 1:
      hardpoints = (Vec3 *)&g_phaser_bank_b_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_b_secondary;
      beam_count = 2;
      break;
    case 2:
      hardpoints = (Vec3 *)&g_phaser_bank_c_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_c_secondary;
      beam_count = 6;
      break;
    case 3:
    case 9:
      hardpoints = (Vec3 *)&g_phaser_bank_d_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_d_secondary;
      beam_count = 2;
      break;
    case 4:
      hardpoints = (Vec3 *)&g_phaser_bank_e_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_e_secondary;
      beam_count = 2;
      break;
    case 5:
      hardpoints = (Vec3 *)&g_phaser_bank_f_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_f_secondary;
      beam_count = 2;
      break;
    case 6:
      hardpoints = (Vec3 *)&g_phaser_bank_c_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_c_secondary;
      beam_count = 2;
      break;
    case 7:
      hardpoints = (Vec3 *)&g_phaser_bank_g_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_g_secondary;
      beam_count = 2;
      break;
    case 8:
      hardpoints = (Vec3 *)&g_phaser_bank_h_primary;
      hardpoint_count = 2;
      origins = (Vec3 *)&g_phaser_bank_h_secondary;
      beam_count = 2;
      break;
    default:
      mono_print("Unknown ship type\n");
      return 0;
  }
  if (hardpoint_count != 0) {
    for (i = 0; i < hardpoint_count; i++) {
      memcpy(&((CombatShipWeapons *)param_1)->hardpoints[i], &hardpoints[i], sizeof(Vec3));
    }
  }
  if (beam_count != 0) {
    for (i = 0; i < beam_count; i++) {
      memcpy(&((CombatShipWeapons *)param_1)->beams[i].origin, &origins[i], sizeof(Vec3));
    }
  }
  ((CombatShipWeapons *)param_1)->beam_count = beam_count;
  if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
    unit = *(char **)(((CombatShipWeapons *)param_1)->body + 0x20) + 0x7ec;
  }
  else {
    unit = *(char **)(((CombatShipWeapons *)param_1)->body + 0x20) + 0x4e0;
  }
  for (i = 0; i < ((CombatShipWeapons *)param_1)->beam_count; i++) {
    ((CombatShipWeapons *)param_1)->beams[i].object = (PhaserObject *)mem_alloc(0x7c, "p->obj", "..\\space\\weapons.cpp", 0x7b0);
    if (((CombatShipWeapons *)param_1)->beams[i].object == 0) {
      mono_print("%s\n", "No memory");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x7b1);
      sttng_fatal_error(0, "No memory", config_error_exit_code());
    }
    model = (undefined4 *)model_load("PHASER.3DV");
    if (model == 0) {
      mono_print("%s\n", "Couldn't load PHASER.3DV");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x7b4);
      sttng_fatal_error(0, "Couldn't load PHASER.3DV", config_error_exit_code());
    }
    node = (undefined4 *)mem_alloc(0x68, "OBJLIST", "..\\space\\weapons.cpp", 0x7b6);
    node[0] = 0x3e800;
    node[1] = 0x300;
    node[2] = (undefined4)model;
    node[0xd] = 0;
    node[0xe] = 0;
    node[0xf] = (undefined4)model;
    ((CombatShipWeapons *)param_1)->beams[i].object->node = node;
    runtime_baacc(((CombatShipWeapons *)param_1)->beams[i].object->node[2], "PHASER.MTL");
    if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
      ((CombatShipWeapons *)param_1)->beams[i].gauge = &g_space->gauges[i];
    }
    else {
      ((CombatShipWeapons *)param_1)->beams[i].gauge = 0;
    }
    ((CombatShipWeapons *)param_1)->beams[i].unit = &((UnitRecord9c *)unit)[i];
    ((CombatShipWeapons *)param_1)->beams[i].effect = 0;
  }
  ((CombatShipWeapons *)param_1)->beam_texture = anim_load(anim_name);
  if (((CombatShipWeapons *)param_1)->beam_texture == 0) {
    mono_print("%s\n", "Could not load phaser animation");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 2000);
    sttng_fatal_error(0, "Could not load phaser animation", config_error_exit_code());
  }
  anim_decompress_frames((undefined4)((CombatShipWeapons *)param_1)->beam_texture, "PHASER");
  return 1;
}

/** @brief Frees a ship's phaser beam models, animation and textures.
 *  @note DOS VA 0x8879a, 280 bytes. */
void weapons_free_phasers(int param_1,int param_2)

{
  uint local_14;
  
  dbgmenu_tools_memory_sanity_check();
  if (*(int *)(param_1 + 0x598) != 0) {
    anim_free(*(undefined4 *)(param_1 + 0x598));
  }
  *(undefined4 *)(param_1 + 0x598) = 0;
  dbgmenu_tools_memory_sanity_check();
  for (local_14 = 0; local_14 < *(uint *)(param_1 + 0x590); local_14++) {
    if (*(int *)(local_14 * 0x3c + param_1 + 0x5a4) != 0) {
      texture_anim_free(*(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a4));
      *(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a4) = 0;
    }
    *(undefined4 *)(local_14 * 0x3c + param_1 + 0x5a0) = 0;
    if (param_2 == 0) {
      model_release(*(undefined4 *)(*(int *)(*(int *)(local_14 * 0x3c + param_1 + 0x59c) + 0x18) + 8) );
    }
    mem_free(*(undefined4 *)(*(int *)(local_14 * 0x3c + param_1 + 0x59c) + 0x18), "..\\space\\weapons.cpp",0x7fb);
    mem_free(*(undefined4 *)(local_14 * 0x3c + param_1 + 0x59c),"..\\space\\weapons.cpp",0x7fc);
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
      crt_sprintf(text, "%3d %%", gauge->value);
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
        crt_sprintf(text, "%3d %%", gauge->value);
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
