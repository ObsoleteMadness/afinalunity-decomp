/** @file weapons.cpp */

#define NOPROTO_weapons_create_torpedoes
#define NOPROTO_weapons_free_torpedoes
#define NOPROTO_weapons_fire_torpedo
#define NOPROTO_weapons_torpedoes_update
#define NOPROTO_texture_ship_is_cloaked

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
#include "math3d.h"
#include "tactics.h"
struct Model;
struct Object3D;

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern byte g_weapons_armed;  /**< DOS 0x210d60 */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern int g_alert_level;  /**< DOS 0x210d5c */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_torpedo_spread;  /**< DOS 0x210e94 */

/** Float ratio computed by spcutil_combat_loop. [inf] (DOS 0x210e00) */
extern float g_frame_seconds;  /**< DOS 0x210e00 */

/** Non-zero when the space HUD state is active (spcutil_combat_loop/82ca1). [inf] (DOS 0x210e90) */
extern int g_torpedo_count;  /**< DOS 0x210e90 */

/** Weapons state block (0x2260 bytes, allocated once). [dec] (DOS 0x210e98) */
extern TorpedoFlight *g_torpedoes;  /**< DOS 0x210e98 */

/** Float threshold of the converted value in weapons_fire_torpedo. [inf] (DOS 0xfbc73) */
extern byte g_weapons_cloak_threshold;  /**< DOS 0xfbc73 */

/** Float offset added to the aft positive speed. [inf] (DOS 0xfbca0) */
extern byte g_weapons_speed_offset_aft_pos;  /**< DOS 0xfbca0 */

/** Float limit for the aft positive speed. [inf] (DOS 0xfbca4) */
extern byte g_weapons_speed_limit_aft_pos;  /**< DOS 0xfbca4 */

/** Float offset/limit for the aft negative speed. [inf] (DOS 0xfbcae) */
extern byte g_weapons_speed_limit_aft_neg;  /**< DOS 0xfbcae */

/** Float offset added to the fore negative speed. [inf] (DOS 0xfbcb9) */
extern byte g_weapons_speed_offset_fore_neg;  /**< DOS 0xfbcb9 */

/** Float limit for the fore negative speed. [inf] (DOS 0xfbcbd) */
extern byte g_weapons_speed_limit_fore_neg;  /**< DOS 0xfbcbd */

/** Float offset/limit for the fore positive speed. [inf] (DOS 0xfbcc8) */
extern byte g_weapons_speed_limit_fore_pos;  /**< DOS 0xfbcc8 */

/** Double distance beyond which weapon audio is silent. [inf] (DOS 0xfbcd4) */
extern double g_weapons_audio_max_distance;  /**< DOS 0xfbcd4 */

/** Double range used to scale the weapon audio level by distance. [inf] (DOS 0xfbcdc) */
extern double g_weapons_audio_range;  /**< DOS 0xfbcdc */

/** Float multiplier of the target's radius for the range test in weapons_torpedoes_update. [inf] (DOS 0xfbce4) */
extern float g_weapons_range_scale;  /**< DOS 0xfbce4 */

/** Float minimum distance for auto-defense fire. [inf] (DOS 0xfbd0e) */
extern byte g_autodefense_min_distance;  /**< DOS 0xfbd0e */

/** Double scale applied to the beam length. [inf] (DOS 0xfbd26) */
extern byte g_autodefense_scale;  /**< DOS 0xfbd26 */

/** Double maximum distance for auto-defense fire. [inf] (DOS 0xfbd2e) */
extern byte g_autodefense_max_distance;  /**< DOS 0xfbd2e */

/** Double range used for the auto-defense audio level. [inf] (DOS 0xfbd36) */
extern byte g_autodefense_audio_range;  /**< DOS 0xfbd36 */

/** Phaser bank A primary data table (weapons_load_phasers selects pairs by ship class). [inf] (DOS 0x167858) */
extern byte g_phaser_bank_a_primary;  /**< DOS 0x167858 */

/** Phaser bank A secondary table. [inf] (DOS 0x16787c) */
extern byte g_phaser_bank_a_secondary;  /**< DOS 0x16787c */

/** Phaser bank B primary table. [inf] (DOS 0x1677ec) */
extern byte g_phaser_bank_b_primary;  /**< DOS 0x1677ec */

/** Phaser bank B secondary table. [inf] (DOS 0x167810) */
extern byte g_phaser_bank_b_secondary;  /**< DOS 0x167810 */

/** Phaser bank C primary table. [inf] (DOS 0x167780) */
extern byte g_phaser_bank_c_primary;  /**< DOS 0x167780 */

/** Phaser bank C secondary table. [inf] (DOS 0x1677a4) */
extern byte g_phaser_bank_c_secondary;  /**< DOS 0x1677a4 */

/** Phaser bank D primary table. [inf] (DOS 0x167930) */
extern byte g_phaser_bank_d_primary;  /**< DOS 0x167930 */

/** Phaser bank D secondary table. [inf] (DOS 0x167954) */
extern byte g_phaser_bank_d_secondary;  /**< DOS 0x167954 */

/** Phaser bank E primary table. [inf] (DOS 0x16799c) */
extern byte g_phaser_bank_e_primary;  /**< DOS 0x16799c */

/** Phaser bank E secondary table. [inf] (DOS 0x1679c0) */
extern byte g_phaser_bank_e_secondary;  /**< DOS 0x1679c0 */

/** Phaser bank F primary table. [inf] (DOS 0x1678c4) */
extern byte g_phaser_bank_f_primary;  /**< DOS 0x1678c4 */

/** Phaser bank F secondary table. [inf] (DOS 0x1678e8) */
extern byte g_phaser_bank_f_secondary;  /**< DOS 0x1678e8 */

/** Phaser bank G primary table. [inf] (DOS 0x167a50) */
extern byte g_phaser_bank_g_primary;  /**< DOS 0x167a50 */

/** Phaser bank G secondary table. [inf] (DOS 0x167a08) */
extern byte g_phaser_bank_g_secondary;  /**< DOS 0x167a08 */

/** Phaser bank H primary table. [inf] (DOS 0x167abc) */
extern byte g_phaser_bank_h_primary;  /**< DOS 0x167abc */

/** Phaser bank H secondary table. [inf] (DOS 0x167a74) */
extern byte g_phaser_bank_h_secondary;  /**< DOS 0x167a74 */
extern "C" void euler_to_matrix(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void vec_mul_matrix(float *out, float *v, float *m);
extern "C" void model_release(Model *m);
void weapons_create_torpedoes(void);
void weapons_free_torpedoes(void);

int crt_rand(void);
int crt_sprintf(char *text, const char *format, ...);
extern "C" void sin_cos(float *s, float *c, int a);
extern "C" int angle_atan2(float y, float x);
void vec_from_angles(float *out, float radius, int yaw, int pitch);
float vec_distance(float *a, float *b);
float vec_length(float *v);
extern "C" void euler_to_matrix_zxy(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void mat_mul(float *out, float *a, float *b);
extern "C" void camera_get_position(float *p);
extern "C" Model *model_load(char *name);
extern "C" void material_load(Model *model, char *name);
extern "C" void object_draw(Object3D *obj);
extern "C" void vec_to_renderer(float *out, float *in);
void weapons_fire_torpedo(int firing_ship, char target_lock, int spread);
void weapons_torpedoes_update(void);

void weapons_draw_star(int x,int y,int kind);
bool texture_ship_is_cloaked(CombatShip *ship);
/** Three floats copied as one value. */
struct FloatTriple { float v[3]; };
extern FloatTriple g_axis_x;   /**< DOS 0x167768: (256, 0, 0), the x axis for weapons_matrix_to_angles */
extern FloatTriple g_axis_z;   /**< DOS 0x167774: (0, 0, 256), the z axis */






/** One background star (12 bytes): colour and its position on the 1920 x 1920 sky (wrapped to +-960). */
struct Star {
  int color;
  float x;
  float y;
};

extern float g_star_field_half_x;   /**< DOS 0x167748: 960, half the sky width */
extern float g_star_field_half_y;   /**< DOS 0x16774c: 960 */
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
  yaw = -g_camera->orbit_angles[0];
  pitch = g_camera->orbit_angles[1];
  roll = -g_camera->orbit_angles[2];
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
    if (x >= g_star_field_half_x)
      x += -1920.0f;
    else if (x < -g_star_field_half_x)
      x += 1920.0f;
    if (y >= g_star_field_half_y)
      y += -1920.0f;
    else if (y < -g_star_field_half_y)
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

/** The kinds of background stars; the two points are named after their palette colours. */
enum StarShape {
  DRAW_STAR_FLICKERING = 0, DRAW_STAR_LARGE_CROSS = 1, DRAW_STAR_POINT_A1 = 2, DRAW_STAR_POINT_A9 = 3, DRAW_STAR_DIAGONAL = 4, DRAW_STAR_CROSS = 5,
  DRAW_STAR_WIDE = 6
};

/** @brief Draws a star of one of seven kinds.
 *  @note DOS VA 0x8561c, 620 bytes. */
void weapons_draw_star(int x,int y,int kind)

{
  
  switch(kind) {
  case DRAW_STAR_POINT_A1:
    screen_put_pixel(x,y,0xa1);
    break;
  case DRAW_STAR_POINT_A9:
    screen_put_pixel(x,y,0xa9);
    break;
  case DRAW_STAR_WIDE:
    screen_put_pixel(x,y,0x84);
    screen_put_pixel(x + -1,y,0x82);
    screen_put_pixel(x + 1,y,0x82);
    break;
  case DRAW_STAR_LARGE_CROSS:
    screen_put_pixel(x,y,0x87);
    screen_put_pixel(x + -1,y,0x84);
    screen_put_pixel(x + 1,y,0x84);
    screen_put_pixel(x + -2,y,0x82);
    screen_put_pixel(x + 2,y,0x82);
    screen_put_pixel(x,y + 1,0x82);
    screen_put_pixel(x,y + -1,0x82);
    break;
  case DRAW_STAR_CROSS:
    screen_put_pixel(x,y,0x84);
    screen_put_pixel(x + -1,y,0x82);
    screen_put_pixel(x + 1,y,0x82);
    screen_put_pixel(x,y + 1,0x82);
    screen_put_pixel(x,y + -1,0x82);
    break;
  case DRAW_STAR_DIAGONAL:
    screen_put_pixel(x,y,0x84);
    screen_put_pixel(x + -1,y + -1,0x82);
    screen_put_pixel(x + 1,y + -1,0x82);
    screen_put_pixel(x + -1,y + 1,0x82);
    screen_put_pixel(x + 1,y + 1,0x82);
    break;
  case DRAW_STAR_FLICKERING:
  default:
    if (crt_rand() > 0xfff) {
      screen_put_pixel(x,y,0x84);
    }
    else {
      screen_put_pixel(x,y,0x87);
    }
    break;
  }
  return;
}

/** @brief Turns the camera by a rotation relative to its base angles and stores the resulting angles.
 *  @note DOS VA 0x858a6, 172 bytes. */
extern FloatTriple g_camera_axis_x;   /**< DOS 0x167750: (256, 0, 0), copied but unused by weapons_camera_rotate */
extern FloatTriple g_camera_axis_z;   /**< DOS 0x16775c: (0, 0, 256) */

/** Turn the space camera by a relative rotation: its angles become those of (its base orientation, angles
 *  +4..+0xc) times (the rotation's angles, rot +4..+0xc, applied in camera order by euler_to_matrix_zxy).
 *  @note DOS VA 0x858a6 [asm]. */
void weapons_camera_rotate(Camera *rot)
{
  float out[12];
  float rel[12];
  float base[12];
  FloatTriple z;
  FloatTriple x;

  x = g_camera_axis_x;
  z = g_camera_axis_z;
  euler_to_matrix(g_camera->angle_x, g_camera->angle_y,
                  g_camera->angle_z, base);
  euler_to_matrix_zxy(rot->angle_x, rot->angle_y, rot->angle_z, rel);
  mat_mul(out, base, rel);
  weapons_matrix_to_angles((unsigned *)g_camera->orbit_angles, (unsigned *)&g_camera->orbit_angles[1],
                           (unsigned *)&g_camera->orbit_angles[2], out);
}

/** Turn a rotation matrix into the camera's three 14-bit angles: transforms the two reference axes
 *  (g_axis_x, g_axis_z) by the matrix, takes heading and pitch from the second and roll from the first after
 *  undoing heading and pitch with euler_to_matrix_zxy.
 *  @note DOS VA 0x85952 [asm].
 *  @note DOS VA 0x85952, 287 bytes. */
void weapons_matrix_to_angles(unsigned *heading, unsigned *pitch, unsigned *roll, float *m)
{
  float b[3];
  float a[3];
  FloatTriple flat;
  FloatTriple axis_a;

  axis_a = g_axis_x;
  flat = g_axis_z;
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
  
  g_torpedoes = (TorpedoFlight *)util_alloc_zeroed_array(100 * sizeof(TorpedoFlight),"..\\space\\weapons.cpp",0x166);
  if (g_torpedoes == 0) {
    mono_print("%s\n","Torpedo creation failed.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\weapons.cpp",0x169);
    sttng_fatal_error(0,"Torpedo creation failed.\n",config_error_exit_code());
  }
  memset(g_torpedoes,0,100 * sizeof(TorpedoFlight));
  return;
}

/** @brief Frees the pool of torpedoes in flight.
 *  @note DOS VA 0x85b0f, 41 bytes. */
void weapons_free_torpedoes(void)

{
  util_free(g_torpedoes);
  g_torpedoes = 0x0;
  return;
}

/** Load a ship's photon torpedo graphics: the PHOTON.3DV model in a new object (+0x558) with its PHOTON.MTL
 *  materials, the "TORPEDO" billboard animation (+0x55c, from anim_file) and its animated texture (+0x560),
 *  applied with PHOTON.LBM. Any failure is fatal.
 *  @note DOS VA 0x85b38 [asm]. */
void weapons_load_torpedo(CombatShip *ship, char *anim_file)
{
  ObjectRec *list;
  Model *model;

  ship->torpedo_object = (Object3D *)mem_alloc(sizeof(Object3D), "OBJECT", "..\\space\\weapons.cpp", 0x191);
  model = model_load("PHOTON.3DV");
  if (model == 0) {
    mono_print("%s\n", "Can not load object file!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x194);
    sttng_fatal_error(0, "Can not load object file!", config_error_exit_code());
  }
  list = (ObjectRec *)mem_alloc(2 * sizeof(ObjectRec), "OBJLIST", "..\\space\\weapons.cpp", 0x196);
  list->distance = 0x3e800;
  list->draw_flags = 0x300;
  list->model = model;
  list[1].distance = 0;
  list[1].draw_flags = 0;
  list[1].model = model;
  ship->torpedo_object->lods = list;
  material_load(ship->torpedo_object->lods->model, "PHOTON.MTL");
  ship->torpedo_frames = anim_load(anim_file);
  anim_decompress_frames(ship->torpedo_frames, size_t("TORPEDO"));
  if (ship->torpedo_frames == 0) {
    mono_print("%s\n", "Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x1a7);
    sttng_fatal_error(0, "Torpedo billboard load failed!", config_error_exit_code());
  }
  ship->torpedo_animation = texture_anim_create(ship->torpedo_frames, size_t("e->t_txtr"));
  if (ship->torpedo_animation == 0) {
    mono_print("%s\n", "Torpedo billboard load failed!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x1ac);
    sttng_fatal_error(0, "Torpedo billboard load failed!", config_error_exit_code());
  }
  texture_bind_animation(ship->torpedo_object, ship->torpedo_animation, "PHOTON.LBM");
}

/** @brief Cancels a ship's torpedoes and frees their model, animation and texture.
 *  @note DOS VA 0x85d5c, 190 bytes. */
void weapons_free_torpedo_model(CombatShip *ship,int keep_model)

{
  weapons_torpedoes_cancel_for(ship);
  anim_free(ship->torpedo_frames);
  texture_anim_free(ship->torpedo_animation);
  if (keep_model == 0) {
    model_release(ship->torpedo_object->lods->model);
  }
  mem_free((int)ship->torpedo_object->lods,"..\\space\\weapons.cpp",0x1be);
  mem_free((int)ship->torpedo_object,"..\\space\\weapons.cpp",0x1bf);
  ship->torpedo_object = 0;
  ship->torpedo_frames = 0;
  ship->torpedo_animation = 0;
  return;
}


/** The torpedo launchers, numbered like their gauges on the tactical screen. */
enum { ENTERPRISE_FORE_LAUNCHER = 6, ENTERPRISE_AFT_LAUNCHER = 7 };

/** Bits of CombatShip::flags that a torpedo launch reads or sets. */
enum FiringShipFlag {
  SHIP_ATTACKED = 1, SHIP_UNDER_FIRE = 2, SHIP_ATTACKING = 4, SHIP_WEAPONS_WORK = 0x400,
  SHIP_ATTACK_PENDING = 0x8000000, SHIP_TORPEDO_REFUSED = 0x10000000
};

#define LAUNCH_ABS(x) ((x) > 0.0f ? (x) : -(x))
/** Distance ahead of the ship at which a torpedo appears: grows with the speed. */
#define LAUNCH_OFFSET(speed,add,limit) (LAUNCH_ABS(speed) + (add) > (limit) ? LAUNCH_ABS(speed) + (add) : 525.0f)

/** Queue a torpedo salvo, apply launch spread and update both ships' combat state.
 *  @note DOS VA 0x85e1a, 2772 bytes. */
void weapons_fire_torpedo(CombatShip *ship, char target_lock, int spread)
{
  char player_firing;
  int shots;
  int yaw_offset;
  int yaw_step;
  int launcher;
  SHIPUNIT *power;
  Gauge *loaded;
  uint shot;
  uint slot;
  TorpedoFlight *torpedo;

  shots = 0;
  yaw_offset = 0;
  yaw_step = 0;
  launcher = 0;
  player_firing = 0;
  if (ship != 0 && ship->target != 0 && ship->systems != 0) {
    if (!(!(ship->flags & SHIP_WEAPONS_WORK) ? 1 : 0)) {
      if (ship->ship_class == SHIP_MOTHER && ship->morph_step != 6) {
        ship->flags |= SHIP_TORPEDO_REFUSED;
      }
      else if (ship->target->destroyed == 0 && ship->cloak_level != 0x4000) {
        power = ship->systems;
        if (g_ai_active == 0) {
          anim_tactical_ai_enable();
        }
        if (ship->ship_class == SHIP_ENTERPRISE) {
          player_firing = 1;
          if (ship->target->ship_class == SHIP_STARBASE) {
            if (g_combat_state->player->cutscene_tick == 0) {
              g_combat_state->player->cutscene_tick = g_game_clock + (util_random_below(SECONDS(3)) + SECONDS(5));
            }
            weapons_fire_phasers(g_combat_state->player->target);
          }
        }
        launcher = weapons_torpedo_launcher_for(ship,ship->target);
        if (ship->ship_class == SHIP_ENTERPRISE) {
          loaded = &g_space_env->gauges[launcher];
          shots = loaded->marker < loaded->value ? loaded->marker : loaded->value;
          loaded->marker -= shots;
          loaded->unit->power -= shots;
        }
        else {
          shots = util_random_below(g_difficulty * 2) + 2;
          shots = shots < power->power.torpedoes ? shots : power->power.torpedoes;
          if (launcher == ENTERPRISE_AFT_LAUNCHER) {
            if (power->units[SHIP_AFT_TORPEDO].power == 0) {
              return;
            }
          }
          else {
            if (power->units[SHIP_FORE_TORPEDO].power == 0) {
              return;
            }
          }
          if (shots != 0) {
            power->power.torpedoes -= shots;
            sound_cue_play(0x1a,0);
          }
        }
        if (shots <= 0) {
          if (ship->ship_class == SHIP_ENTERPRISE) {
            if (g_space_env->gauges[ENTERPRISE_FORE_LAUNCHER].marker == 0 && g_space_env->gauges[ENTERPRISE_AFT_LAUNCHER].marker == 0) {
              if (!g_space_env->delegate_on) {
                sound_cue_play(0x20,0);
              }
            }
          }
        }
        else {
          if (vec_distance(ship->position,ship->target->position) < 1000.0f) {
            if (ship->ship_class == SHIP_ENTERPRISE) {
              if (!g_space_env->delegate_on) {
                sound_cue_play(0x27,0);
              }
            }
          }
          else {
            if (shots > 1) {
              if (ship->ship_class == SHIP_ENTERPRISE && g_torpedo_spread > 0) {
                yaw_offset = -(g_torpedo_spread >> 1);
                yaw_step = g_torpedo_spread / (shots - 1);
              }
              else if (spread > 0) {
                yaw_offset = -(spread >> 1);
                yaw_step = spread / (shots - 1);
              }
            }
            if (texture_ship_is_cloaked(ship->target)) {
              mono_print("Target cloaked - no weapons lock.\n");
              target_lock = 0;
            }
            for (shot = 0; shot < shots; shot++) {
              if (g_torpedo_count > 0x62) {
                break;
              }
              g_torpedo_count += 1;
              for (slot = 0; slot < 100; slot++) {
                if (g_torpedoes[slot].active == (char)0) {
                  break;
                }
              }
              torpedo = &g_torpedoes[slot];
              torpedo->lock_on = target_lock;
              torpedo->active = 1;
              torpedo->firing_ship = ship;
              if (launcher == ENTERPRISE_AFT_LAUNCHER) {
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
              weapons_ship_hardpoint(ship,torpedo->position,0);
              torpedo->position[0] = (int)util_random_below(3) + ship->position[0] + torpedo->position[0];
              torpedo->position[1] = (int)util_random_below(3) + ship->position[1] + torpedo->position[1];
              torpedo->position[2] = (int)util_random_below(3) + ship->position[2] + torpedo->position[2];
              torpedo->yaw = ship->angles[0] + yaw_offset;
              if (launcher == ENTERPRISE_AFT_LAUNCHER) {
                torpedo->pitch = ship->angles[1] + 0x2000;
              }
              else {
                torpedo->pitch = ship->angles[1];
              }
              torpedo->roll = ship->angles[2];
              yaw_offset += yaw_step;
              torpedo->yaw &= 0x3fff;
              torpedo->pitch &= 0x3fff;
              torpedo->roll &= 0x3fff;
              torpedo->animation = ship->torpedo_animation;
              torpedo->frame_count = torpedo->animation->source->frame_count;
              torpedo->frame_index = (int)util_random_below(torpedo->frame_count - 1) > 0 ? util_random_below(torpedo->frame_count - 1) : 0;
              if (player_firing) {
                torpedo->lock_on = g_weapons_armed;
              }
              else {
                torpedo->lock_on = 1;
              }
              torpedo->target_ship = ship->target;
              torpedo->weapon_model = ship->torpedo_object;
              torpedo->expiry_tick = g_game_clock + 0x2d81;
              if (torpedo->lock_on) {
                torpedo->impact_tick = g_game_clock + SECONDS(2);
              }
              else {
                torpedo->impact_tick = g_game_clock + 0x640;
              }
              torpedo->launch_tick = shot * (util_random_below(0x1e) + 0x28) + g_game_clock;
            }
            if (!(ship->flags & SHIP_ATTACKING) ? 1 : 0) {
              if (player_firing) {
                ai_run_battle_script(ship,BATTLE_PLAYER_FIRES);
                ai_run_battle_script(ship->target,BATTLE_PLAYER_FIRES);
              }
              else {
                ai_run_battle_script(ship,BATTLE_ENEMY_FIRES);
                ai_run_battle_script(ship->target,BATTLE_ENEMY_FIRES);
              }
              ship->flags |= SHIP_ATTACKING;
            }
            ship->systems->report.state = 1;
            ship->target->systems->report.state = 2;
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
            camera_request(ship,0,ship->view_flags | 0x4000);
            if (ship->ship_class == SHIP_ENTERPRISE) {
              audio_cue_schedule(0x22,0x91,0);
            }
            if (ship->torpedo_sound != 0) {
              float volume;
              float listener[3];
              float distance;

              volume = g_sound_volume;
              camera_get_position(listener);
              distance = vec_distance(ship->position,listener);
              if (distance > g_weapons_audio_max_distance) {
                volume = 0.0;
              }
              else {
                volume = ((g_weapons_audio_range - distance) / g_weapons_audio_range) * g_sound_volume;
              }
              units_control_audio((char *)ship->torpedo_sound,1,8,0,(int)volume);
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
  CombatShip *found;
  float offset[3];
  int heading[3];

  slot = 0;
  seen = 0;
  step = 0;
  do {
    if ((signed char)g_torpedoes[slot].active != (signed char)0) {
      seen++;
      torpedo = &g_torpedoes[slot];
      if ((int)torpedo->launch_tick <= (int)g_game_clock) {
        offset[0] = torpedo->position[0];
        offset[1] = torpedo->position[1];
        offset[2] = torpedo->position[2];
        step = torpedo->launch_offset * g_frame_seconds;
        vec_from_angles(offset, step, torpedo->yaw, torpedo->pitch);
        torpedo->position[0] += offset[0];
        {
          torpedo->position[1] += offset[1];
          torpedo->position[2] += offset[2];
          vec_to_renderer((float *)torpedo->weapon_model, torpedo->position);
          range = vec_distance(torpedo->position, torpedo->target_ship->position);
          if (range < torpedo->launch_offset) {
            offset[0] -= torpedo->target_ship->velocity[0];
            offset[1] -= torpedo->target_ship->velocity[1];
            offset[2] -= torpedo->target_ship->velocity[2];
            if (range - torpedo->target_ship->radius < vec_length(offset)) {
              if ((signed char)torpedo->target_ship->exploding == (signed char)0) {
                fx_explosion_start(torpedo->target_ship);
              }
              if (torpedo->firing_ship->ship_class == SHIP_ENTERPRISE) {
                sound_cue_play(0x21,0);
              }
              int side = texture_ship_side_of_point(torpedo->firing_ship, torpedo->target_ship->position);
              if (torpedo->target_ship->slot != 2) {
                if (side == SIDE_DORSAL_AFT) {
                  side = SIDE_ENGINEERING;
                }
                else if (side == SIDE_VENTRAL_AFT) {
                  side = SIDE_VENTRAL_FORE;
                }
              }
              if ((signed char)torpedo->target_ship->shield_shown == (signed char)0) {
                shields_start(torpedo->target_ship, torpedo->position, side);
              }
              damage_apply_torpedo_hit(torpedo->target_ship->systems, side, 1);
              torpedo->active = 0;
              g_torpedo_count--;
              continue;
            }
          }
          if ((int)g_game_clock > (int)torpedo->expiry_tick || torpedo->target_ship->destroyed != 0) {
            torpedo->active = 0;
            g_torpedo_count--;
            if (torpedo->firing_ship->slot == 2) {
              sound_cue_play(0x1f,0);
            }
            continue;
          }
          torpedo->animation->frame = torpedo->frame_index++;
          if ((int)torpedo->frame_index >= (int)torpedo->frame_count) {
            torpedo->frame_index = 0;
          }
          texture_anim_step(torpedo->animation);
          if (g_ui_mode == 7) {
            object_draw(torpedo->weapon_model);
          }
          if (torpedo->lock_on != (char)0 && ((torpedo->target_ship->flags & 0x80) == 0 ? 1 : 0)) {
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
              texture_angles_to_point((uint *)heading,*(Vec3f *)torpedo->target_ship->position,*(Vec3f *)torpedo->position);
              turn_yaw = heading[0] - torpedo->yaw;
              turn_pitch = heading[1] - torpedo->pitch;
              turn_yaw &= 0x3fff;
              turn_pitch &= 0x3fff;
              if (torpedo->launch_offset < 0x6d6) {
                torpedo->launch_offset += 0x1e;
              }
              if (torpedo->firing_ship->ship_class == SHIP_ENTERPRISE) {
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
                if (range > torpedo->target_ship->radius * g_weapons_range_scale) {
                  if (g_weapons_armed && ((turn_yaw > 0x564 && turn_yaw < 0x3b4c) || (turn_pitch > 0x564 && turn_pitch < 0x3b4c))) {
                    if (g_weapons_armed) {
                      found = weapons_torpedo_find_target(torpedo);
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
          if (seen >= g_torpedo_count) {
            slot = 100;
          }
        }
      }
    }
  } while (++slot < 100);
}

/** Turn step toward a 14-bit relative angle: the angle itself when it is within 0x170 (about 8 degrees) either
 *  way, otherwise 0x2b2 (0x422 beyond a quarter turn), signed toward the shorter side.
 *  @note DOS VA 0x86e55 [asm].
 *  @note DOS VA 0x86e55, 138 bytes. */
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

/** Rotate one of a ship's hardpoint offsets (ship +0x56c, a FloatTriple each) by the ship's orientation (angles
 *  +0x150..+0x158) into out.
 *  @note DOS VA 0x86edf [asm].
 *  @note DOS VA 0x86edf, 90 bytes. */
void weapons_ship_hardpoint(CombatShip *ship, float *out, int index)
{
  float m[12];

  euler_to_matrix(ship->angles[0], ship->angles[1], ship->angles[2], m);
  vec_mul_matrix(out, ship->weapon_mounts[index], m);
}

/** Point a status gauge at an engineering unit of our ship and set its value to the unit's level in tenths
 *  (current / maximum * 10), with the previous value equal so it is not redrawn as a change.
 *  @note DOS VA 0x86f39 [asm].
 *  @note DOS VA 0x86f39, 115 bytes. */
void weapons_gauge_init_tenths(Gauge *gauge, int unit)
{
  EngineeringUnit *units;
  Gauge *unused;

  units = g_player_systems->units;
  unused = units->power_gauge;
  gauge->marker = (float)units[unit].power / units[unit].max_power * 10.0;
  gauge->value = gauge->marker;
  gauge->unit = (EngineeringUnit *)units[unit].name;
}

extern int g_torpedo_gauge_level[2];   /**< DOS 0x210e50: launcher units' levels last shown (gauges 6 and 7) */
extern char g_torpedo_gauge_text[];    /**< DOS 0x210e58: number text for the torpedo gauges */

/** Set (init != 1) or refresh (init == 1) the two torpedo launcher gauges, combat-panel gauges 6 and 7, from
 *  their units' levels. A refresh redraws a gauge whose level changed and prints its previous value (+4) as "%d"
 *  at (0x10c, 0x164) and (0x10c, 0x19e).
 *  @note DOS VA 0x86fac [asm]. */
void weapons_torpedo_gauges_update(int init)
{
  Gauge *gauge;
  EngineeringUnit *unit;

  if (init != 1) {
    g_space_env->gauges[ENTERPRISE_FORE_LAUNCHER].marker = g_space_env->gauges[ENTERPRISE_FORE_LAUNCHER].unit->power;
    g_space_env->gauges[ENTERPRISE_AFT_LAUNCHER].marker = g_space_env->gauges[ENTERPRISE_AFT_LAUNCHER].unit->power;
  }
  else {
    gauge = &g_space_env->gauges[ENTERPRISE_FORE_LAUNCHER];
    unit = gauge->unit;
    gauge->marker = unit->power;
    if (unit->power != g_torpedo_gauge_level[0])
      gauge_draw(gauge);
    g_torpedo_gauge_level[0] = unit->power;
    crt_sprintf(g_torpedo_gauge_text, "%d", gauge->value);
    cpputils_fill_rect(0x10c, 0x164, 0x122, 0x178, 0);
    screen_mark_dirty(0x10c, 0x164, 0x122, 0x178);
    awayteam_draw_panel_text(0x10c, 0x164, g_torpedo_gauge_text);
    gauge = &g_space_env->gauges[ENTERPRISE_AFT_LAUNCHER];
    unit = gauge->unit;
    gauge->marker = unit->power;
    if (unit->power != g_torpedo_gauge_level[1])
      gauge_draw(gauge);
    g_torpedo_gauge_level[1] = unit->power;
    crt_sprintf(g_torpedo_gauge_text, "%d", gauge->value);
    cpputils_fill_rect(0x10c, 0x19e, 0x122, 0x1b2, 0);
    screen_mark_dirty(0x10c, 0x19e, 0x122, 0x1b2);
    awayteam_draw_panel_text(0x10c, 0x19e, g_torpedo_gauge_text);
  }
}

/** Find a ship for a homing torpedo: the first ship other than ours (+0x15 top byte 2) whose bearing from the
 *  torpedo (texture_angles_to_point, from its position +0x24) is within 0x564 (about 30 degrees) of the torpedo's heading
 *  (+0x3c) and pitch (+0x40). Plays sound cue 0x26 when the torpedo's launcher (+0x4c) is of kind 2.
 *  @return the ship, or 0.
 *  @note DOS VA 0x87185 [asm].
 *  @note DOS VA 0x87185, 267 bytes. */
CombatShip *weapons_torpedo_find_target(TorpedoFlight *torpedo)
{
  CombatShip *ship;
  int dpitch;
  unsigned i;
  int dyaw;
  int bearing[3];

  for (i = 0; i < g_combat_state->ship_count; i++) {
    ship = g_combat_state->ships[i];
    if (ship->ship_class != SHIP_ENTERPRISE) {
      texture_angles_to_point((uint *)bearing, *(Vec3f *)ship->position, *(Vec3f *)torpedo->position);
      dyaw = bearing[0] - torpedo->yaw;
      dpitch = bearing[1] - torpedo->pitch;
      dyaw &= 0x3fff;
      dpitch &= 0x3fff;
      if (dyaw < 0x564 || dyaw > 0x3b4c) {
        if (dpitch < 0x564 || dpitch > 0x3b4c) {
          if (torpedo->firing_ship->slot == 2)
            sound_cue_play(0x26, 0);
          return ship;
        }
      }
    }
  }
  return 0;
}

/** Pick the torpedo launcher that faces a target: texture_ship_side_of_point gives the target's side of the ship as three
 *  plane bits; sides 0, 1, 4 and 5 use launcher 6, the others launcher 7.
 *  @note DOS VA 0x87290 [asm].
 *  @note DOS VA 0x87290, 88 bytes. */
int weapons_torpedo_launcher_for(CombatShip *ship, CombatShip *target)
{
  switch (texture_ship_side_of_point(ship, target->position)) {
  case SIDE_DORSAL_FORE:
  case SIDE_VENTRAL_FORE:
  case SIDE_NACELLE_STARBOARD:
  case SIDE_ENGINEERING:
    return ENTERPRISE_FORE_LAUNCHER;
  default:
    return ENTERPRISE_AFT_LAUNCHER;
  }
}

/** Stop every torpedo in flight that ship `ship` fired (pool of 100 TorpedoFlight records at DOS 0x210e98,
 *  owner at +0x4c), then recount the active ones into DOS 0x210e90.
 *  @note DOS VA 0x872ea [asm].
 *  @note DOS VA 0x872ea, 138 bytes. */
void weapons_torpedoes_cancel_for(CombatShip *ship)
{
  TorpedoFlight *torpedo;
  int i;

  for (i = 0; i < 100; i++) {
    torpedo = &g_torpedoes[i];
    if (torpedo->firing_ship == ship)
      torpedo->active = 0;
  }
  g_torpedo_count = 0;
  for (i = 0; i < 100; i++) {
    torpedo = &g_torpedoes[i];
    if (torpedo->active != (char)0)
      g_torpedo_count++;
  }
}

/** Can torpedo launcher `launcher` (0 fore, 1 aft) fire? For our ship (+0x15 top byte 2), when its panel
 *  launcher record (g_space_env +0x94, 0x40 bytes each) has +0x3c clear; for another ship, when it has a target
 *  (+0x548) on that launcher's side (as weapons_torpedo_launcher_for).
 *  @note DOS VA 0x87374 [asm].
 *  @note Mac TrekGame.ppc: 0x15a8a8. */
bool weapons_launcher_can_fire(CombatShip *ship, int launcher)
{
  int side;

  if (ship->ship_class == SHIP_ENTERPRISE)
    return g_space_env->animations[launcher].frame == 0;
  if (ship->target == 0)
    return false;
  switch (texture_ship_side_of_point(ship, ship->target->position)) {
  case SIDE_DORSAL_FORE:
  case SIDE_VENTRAL_FORE:
  case SIDE_NACELLE_STARBOARD:
  case SIDE_ENGINEERING:
    side = SIDE_DORSAL_FORE;
    break;
  default:
    side = SIDE_VENTRAL_FORE;
    break;
  }
  return launcher == side;
}

void weapons_fire_phasers(CombatShip *ship)
{
  Gauge *panel;
  ShipBeam *launcher;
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
  if (ship == 0 || ship->target == 0) {
    return;
  }
  if (ship->target->destroyed != 0) {
    return;
  }
  if (texture_ship_is_cloaked(ship->target) || ship->cloak_level == 0x4000) {
    return;
  }
  if ((!(ship->flags & 0x200)) ? 1 : 0) {
    return;
  }
  if (ship->beams_firing != 0) {
    return;
  }
  by_player = 0;
  if (ship->ship_class == SHIP_ENTERPRISE) {
    by_player = 1;
    if (ship->target->ship_class == SHIP_STARBASE) {
      if (g_combat_state->player->cutscene_tick == 0) {
        g_combat_state->player->cutscene_tick = g_game_clock + (util_random_below(SECONDS(3)) + SECONDS(5));
      }
      weapons_fire_phasers(g_combat_state->player->target);
    }
  }
  else {
    if (ship->ship_class == SHIP_STARBASE) {
      scanner_add_message(ship->slot,"Engaging auto-defenses.");
    }
    if ((char)g_space_env->delegate_on != '\0' && (g_alert_level != ALERT_SHIELDS_UP || g_weapons_armed == 0)) {
      g_weapons_armed = 1;
      anim_set_weapons(g_weapons_armed);
      anim_sliders_full();
      panel = (Gauge *)g_space_env->panels[1].items[43].widget;
      panel->value = 100;
      panel = (Gauge *)g_space_env->panels[1].items[44].widget;
      panel->value = 100;
      if (g_alert_level != ALERT_SHIELDS_UP) {
        fx_set_alert_level_quiet(4);
      }
    }
  }
  hit_chance = texture_hit_chance(ship);
  target_heading = ship->target->angles[0];
  target_pitch = ship->target->angles[1];
  target_radius = ship->target->radius;
  if (g_ai_active == 0) {
    anim_tactical_ai_enable();
  }
  distance = vec_distance(ship->position,ship->target->position);
  if (distance > 11250.0f) {
    if (by_player != 0) {
      sound_cue_play(0x28,0);
    }
    if (ship->ship_class != SHIP_STARBASE) {
      return;
    }
  }
  for (i = 0; i < ship->beam_count; i++) {
    if (by_player != 0) {
      panel = &g_space_env->gauges[i];
    }
    launcher = &ship->beams[i];
    if (launcher->active == 0) {
      launcher->start_time = g_game_clock;
      if (launcher->drain != 0) {
        if (launcher->drain->marker > 0 && launcher->drain->value > 0 && weapons_launcher_can_fire(ship,i)) {
          launcher->active = 1;
        }
      }
      else if (weapons_launcher_can_fire(ship,i) && launcher->unit != 0 && launcher->unit->power > 0x19) {
        launcher->active = 1;
      }
      if (launcher->active != 0) {
        if (by_player != 0) {
          launcher->restore = panel->value;
        }
        else {
          launcher->end_time = g_game_clock + SECONDS(3) + util_random_below(g_difficulty * SECONDS(2));
        }
        launcher->effect = texture_anim_create(ship->beam_frames,size_t("Fp->txtr"));
        if (launcher->effect != 0) {
          texture_bind_animation(launcher->object,launcher->effect,"PHASER1.LBM");
        }
        ship->beams_firing += 1;
        if ((int)util_random_below(100) >= hit_chance) {
          int yaw;
          int pitch;
          float swap;

          missed = 1;
          launcher->timed = 1;
          yaw = 0x564 - util_random_below(0xa80);
          pitch = 0x2b2 - util_random_below(0x564);
          yaw &= 0x3fff;
          pitch &= 0x3fff;
          vec_from_angles(launcher->miss_offset,target_radius * 0.75,yaw,pitch);
          swap = launcher->miss_offset[1];
          launcher->miss_offset[1] = -launcher->miss_offset[2];
          launcher->miss_offset[2] = swap;
          launcher->end_time = g_game_clock + SECONDS(1);
        }
        else {
          launcher->timed = 0;
        }
      }
    }
  }
  if (missed && by_player != 0) {
    audio_cue_schedule(0x1c,0x91,0);
  }
  if (ship->beams_firing != 0) {
    if ((!(ship->flags & 4)) ? 1 : 0) {
      if (by_player != 0) {
        ai_run_battle_script(ship,BATTLE_PLAYER_FIRES);
        ai_run_battle_script(ship->target,BATTLE_PLAYER_FIRES);
      }
      else {
        ai_run_battle_script(ship,BATTLE_ENEMY_FIRES);
        ai_run_battle_script(ship->target,BATTLE_ENEMY_FIRES);
      }
      ship->flags |= 4;
    }
    ship->systems->report.state = 1;
    ship->target->systems->report.state = 2;
    if ((ship->flags & 0x8000000) ? 1 : 0) {
      ship->flags &= ~0x8000000;
    }
    if ((!(ship->target->flags & 1)) ? 1 : 0) {
      ship->target->flags |= 2;
      ship->target->flags |= 1;
    }
    else {
      ship->target->flags &= 0xfffffffd;
    }
    if (by_player != 0) {
      sound_cue_play(0x1e,0);
    }
    else {
      sound_cue_play(0x1a,0);
    }
    if (ship->phaser_sound != 0) {
      float volume = *&g_sound_volume;
      float camera[3];
      float range;

      camera_get_position(camera);
      range = vec_distance(ship->position,camera);
      if (range > 8500.0) {
        volume = 0.0f;
      }
      else {
        volume = *&g_sound_volume * ((8500.0 - range) / 8500.0);
      }
      units_control_audio((char *)ship->phaser_sound,1,8,0,(int)volume);
    }
    camera_request(ship,0,ship->view_flags | 0x4000);
  }
}


/** Run a ship's firing beams for one frame. With no target, a target that texture_ship_is_cloaked rejects or the ship's
 *  +0x110 at 0x4000, every firing beam's effect is dropped. When either ship is cloaked (+0x28 bit 7) the beams
 *  stop. Otherwise a draining beam takes (time since it fired * 0.057, at least 1) from its gauge's value and
 *  previous value (clamped at 0), sets the gauge's unit level to max * value / 100, and stops when the gauge is
 *  empty or a timed beam is past its end; a plain beam stops at its end time. Any beam still firing is then drawn
 *  (weapons_fire_beams).
 *  @note DOS VA 0x87b0c [asm]. */
void weapons_beams_update(CombatShip *ship)
{
  ShipBeam *beam;
  unsigned i;
  char unused;

  unused = 0;
  if (ship->target == 0 || texture_ship_is_cloaked(ship->target) || ship->cloak_level == 0x4000) {
    for (i = 0; i < ship->beam_count; i++) {
      beam = &ship->beams[i];
      if (beam->active != 0) {
        if (beam->effect != 0)
          texture_anim_free(beam->effect);
        beam->effect = 0;
        ship->beams_firing--;
      }
    }
  }
  else if ((ship->flags & 0x80 ? 1 : 0) || (ship->target->flags & 0x80 ? 1 : 0)) {
    for (i = 0; i < ship->beam_count; i++) {
      beam = &ship->beams[i];
      if (beam->active != 0) {
        if (beam->drain != 0)
          beam->drain->value = beam->restore;
        beam->start_time = 0;
        beam->end_time = 0;
        beam->active = 0;
        texture_anim_free(beam->effect);
        beam->effect = 0;
        ship->beams_firing--;
      }
    }
  }
  else {
    for (i = 0; i < ship->beam_count; i++) {
      beam = &ship->beams[i];
      if (beam->active != 0) {
        if (beam->drain != 0) {
          int drain;

          drain = (int)(g_game_clock - beam->start_time) * 0.057214;
          drain = drain > 1 ? drain : 1;
          beam->drain->marker -= drain;
          beam->drain->value -= drain;
          if (beam->drain->value < 0)
            beam->drain->value = 0;
          if (beam->drain->marker < 0)
            beam->drain->marker = 0;
          if (beam->drain->unit->power > 0)
            beam->drain->unit->power = beam->drain->unit->max_power * (beam->drain->marker / 100.0);
          else
            beam->drain->unit->power = 0;
          if (beam->drain->marker == 0 || beam->drain->value == 0 || ((char)beam->timed != (char)0 && beam->end_time < (int)g_game_clock)) {
            beam->drain->value = beam->restore;
            beam->start_time = 0;
            beam->end_time = 0;
            beam->active = 0;
            texture_anim_free(beam->effect);
            beam->effect = 0;
            ship->beams_firing--;
          }
        }
        else if ((int)g_game_clock > beam->end_time) {
          beam->active = 0;
          beam->start_time = 0;
          beam->end_time = 0;
          if (beam->unit != 0)
            beam->unit->power = 0;
          texture_anim_free(beam->effect);
          beam->effect = 0;
          ship->beams_firing--;
        }
      }
    }
    if (ship->beams_firing != 0)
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
void weapons_fire_beams(CombatShip *ship)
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
  ShipBeam *weap;

  dist = vec_distance(ship->position, ship->target->position);
  for (i = 0; i < ship->beam_count; i++) {
    weap = &ship->beams[i];
    if (weap->active) {
      weapons_mount_offset(ship, off, weap);
      pt[0] = ship->position[0] + off[0];
      pt[1] = ship->position[1] + off[2];
      pt[2] = ship->position[2] - off[1];
      vec_to_renderer((float *)weap->object, pt);
      vec = (float *)weap->object->lods->model->polys->data;
      tgt = ship->target->position;
      vec[0] = tgt[0] - pt[0];
      vec[1] = pt[2] - tgt[2];
      vec[2] = tgt[1] - pt[1];
      if ((char)weap->timed != (char)0) {
        vec[0] = *(float *)((int *)weap + 8) + vec[0];
        vec[1] = *(float *)((int *)weap + 9) + vec[1];
        vec[2] = *(float *)((int *)weap + 10) + vec[2];
      }
      if (weap->effect->frame >= weap->effect->source->frame_count) {
        weap->effect->frame = 0;
      }
      int level = texture_anim_step(weap->effect);
      if (level >= 4 && (char)weap->timed == (char)0 &&
          weapons_beam_hit_roll(dist, (int)ship->target->speed) != 0) {
        age = (int)(g_game_clock - weap->start_time) * 0.057214;
        float power = weap->unit->discharge_interval * age;
        if (weap->unit->power < power) {
          power = weap->unit->power;
        }
        damage = weapons_beam_damage(dist, power);
        side = texture_ship_side_of_point(ship, ship->target->position);
        if (2 != ship->target->slot) {
          if (side == SIDE_DORSAL_AFT) {
            side = SIDE_ENGINEERING;
          }
          else if (side == SIDE_VENTRAL_AFT) {
            side = SIDE_VENTRAL_FORE;
          }
        }
        if (4 == level) {
          shields_start(ship->target, ship->position, side);
        }
        tgt = ship->target->shield_bubble->position;
        vec[0] = tgt[0] - pt[0];
        vec[1] = pt[2] - tgt[2];
        vec[2] = tgt[1] - pt[1];
        damage_apply_beam_hit(ship->target->systems, side, damage);
      }
      if (ship->ship_class == SHIP_STARBASE) {
        damage_apply_beam_hit(ship->target->systems, 0, 0x2ee);
        damage_apply_beam_hit(ship->target->systems, 3, 0x2ee);
        damage_apply_beam_hit(ship->target->systems, 5, 0x2ee);
      }
      if (g_ui_mode == 7) {
        object_draw(weap->object);
      }
    }
    weap->start_time = g_game_clock;
  }
}

/** @brief Turns a weapon mount's position with the ship.
 *  @note DOS VA 0x88250, 81 bytes. */
void weapons_mount_offset(CombatShip *ship,void *out,ShipBeam *mount)

{
  byte matrix [48];
  
  euler_to_matrix(ship->angles[0],ship->angles[1], ship->angles[2],(float *)matrix);
  vec_mul_matrix((float *)out,mount->origin,(float *)matrix);
  return;
}


/** Load a ship's phasers: copy the hardpoints and beam origins of its type, then make a 3D object for every beam,
 *  bind it to its engineering unit (and gauge for the player's ship), and load the beam animation `anim_name`.
 *  @return 1, or 0 for an unknown ship type. @note [asm] DOS VA 0x882a1, 1273 bytes. */
bool weapons_load_phasers(CombatShip *ship,char *anim_name)
{
  ObjectRec *node;
  Model *model;
  FloatTriple *hardpoints;
  FloatTriple *origins;
  unsigned hardpoint_count;
  unsigned beam_count;

  hardpoints = 0;
  char *unit;
  unsigned i;

  origins = 0;
  hardpoint_count = 0;
  beam_count = 0;
  switch (ship->ship_class) {
    case SHIP_CHODAK:
      hardpoints = (FloatTriple *)&g_phaser_bank_a_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_a_secondary;
      beam_count = 2;
      break;
    case SHIP_ROMULAN:
      hardpoints = (FloatTriple *)&g_phaser_bank_b_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_b_secondary;
      beam_count = 2;
      break;
    case SHIP_ENTERPRISE:
      hardpoints = (FloatTriple *)&g_phaser_bank_c_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_c_secondary;
      beam_count = 6;
      break;
    case SHIP_KLINGON:
    case SHIP_MOTHER:
      hardpoints = (FloatTriple *)&g_phaser_bank_d_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_d_secondary;
      beam_count = 2;
      break;
    case SHIP_PROBE:
      hardpoints = (FloatTriple *)&g_phaser_bank_e_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_e_secondary;
      beam_count = 2;
      break;
    case SHIP_FERENGI:
      hardpoints = (FloatTriple *)&g_phaser_bank_f_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_f_secondary;
      beam_count = 2;
      break;
    case SHIP_STARBASE:
      hardpoints = (FloatTriple *)&g_phaser_bank_c_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_c_secondary;
      beam_count = 2;
      break;
    case SHIP_GARIDIAN:
      hardpoints = (FloatTriple *)&g_phaser_bank_g_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_g_secondary;
      beam_count = 2;
      break;
    case SHIP_SHUTTLE:
      hardpoints = (FloatTriple *)&g_phaser_bank_h_primary;
      hardpoint_count = 2;
      origins = (FloatTriple *)&g_phaser_bank_h_secondary;
      beam_count = 2;
      break;
    default:
      mono_print("Unknown ship type\n");
      return 0;
  }
  if (hardpoint_count != 0) {
    for (i = 0; i < hardpoint_count; i++) {
      memcpy(&ship->weapon_mounts[i], &hardpoints[i], sizeof(FloatTriple));
    }
  }
  if (beam_count != 0) {
    for (i = 0; i < beam_count; i++) {
      memcpy(&ship->beams[i].origin, &origins[i], sizeof(FloatTriple));
    }
  }
  ship->beam_count = beam_count;
  if (ship->ship_class == SHIP_ENTERPRISE) {
    unit = ship->systems->units[ENT_DORSAL_PHASERS].name;
  }
  else {
    unit = ship->systems->units[SHIP_FORE_PHASERS].name;
  }
  for (i = 0; i < ship->beam_count; i++) {
    ship->beams[i].object = (Object3D *)mem_alloc(sizeof(Object3D), "p->obj", "..\\space\\weapons.cpp", 0x7b0);
    if (ship->beams[i].object == 0) {
      mono_print("%s\n", "No memory");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x7b1);
      sttng_fatal_error(0, "No memory", config_error_exit_code());
    }
    model = (Model *)(int *)model_load("PHASER.3DV");
    if (model == 0) {
      mono_print("%s\n", "Couldn't load PHASER.3DV");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 0x7b4);
      sttng_fatal_error(0, "Couldn't load PHASER.3DV", config_error_exit_code());
    }
    node = (ObjectRec *)mem_alloc(2 * sizeof(ObjectRec), "OBJLIST", "..\\space\\weapons.cpp", 0x7b6);
    node->distance = 0x3e800;
    node->draw_flags = 0x300;
    node->model = model;
    node[1].distance = 0;
    node[1].draw_flags = 0;
    node[1].model = model;
    ship->beams[i].object->lods = node;
    material_load(ship->beams[i].object->lods->model, "PHASER.MTL");
    if (ship->ship_class == SHIP_ENTERPRISE) {
      ship->beams[i].drain = &g_space_env->gauges[i];
    }
    else {
      ship->beams[i].drain = 0;
    }
    ship->beams[i].unit = &((EngineeringUnit *)unit)[i];
    ship->beams[i].effect = 0;
  }
  ship->beam_frames = anim_load((char *)anim_name);
  if (ship->beam_frames == 0) {
    mono_print("%s\n", "Could not load phaser animation");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\weapons.cpp", 2000);
    sttng_fatal_error(0, "Could not load phaser animation", config_error_exit_code());
  }
  anim_decompress_frames(ship->beam_frames, size_t("PHASER"));
  return 1;
}

/** @brief Frees a ship's phaser beam models, animation and textures.
 *  @note DOS VA 0x8879a, 280 bytes. */
void weapons_free_phasers(CombatShip *ship,int keep_model)

{
  uint beam;
  
  dbgmenu_tools_memory_sanity_check();
  if (ship->beam_frames != 0) {
    anim_free(ship->beam_frames);
  }
  ship->beam_frames = 0;
  dbgmenu_tools_memory_sanity_check();
  for (beam = 0; beam < ship->beam_count; beam++) {
    if (ship->beams[beam].effect != 0) {
      texture_anim_free(ship->beams[beam].effect);
      ship->beams[beam].effect = 0;
    }
    ship->beams[beam].drain = 0;
    if (keep_model == 0) {
      model_release(ship->beams[beam].object->lods->model );
    }
    mem_free((int)(ship->beams[beam].object->lods), "..\\space\\weapons.cpp",0x7fb);
    mem_free((int)(ship->beams[beam].object),"..\\space\\weapons.cpp",0x7fc);
  }
  return;
}

/** As weapons_gauge_init_tenths, with the level as a percentage (current / maximum * 100).
 *  @note DOS VA 0x888b2 [asm].
 *  @note DOS VA 0x888b2, 103 bytes. */
void weapons_gauge_init_percent(Gauge *gauge, int unit)
{
  EngineeringUnit *units;

  units = g_player_systems->units;
  gauge->marker = (float)units[unit].power / units[unit].max_power * 100.0;
  gauge->value = gauge->marker;
  gauge->unit = (EngineeringUnit *)units[unit].name;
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
  Gauge *gauge;
  EngineeringUnit *unit;

  if (init != 0) {
    for (i = 0; i < 6; i++) {
      gauge = &g_space_env->gauges[i];
      unit = gauge->unit;
      g_shield_gauge_unit_level[i] = gauge->unit->power;
      gauge->marker = (float)unit->power / unit->max_power * 100.0;
      g_shield_gauge_value[i] = gauge->marker;
      text = g_space_env->labels[i + 10].text;
      crt_sprintf(text, "%3d %%", gauge->marker);
    }
  }
  else {
    for (i = 0; i < 6; i++) {
      gauge = &g_space_env->gauges[i];
      unit = gauge->unit;
      if (unit->power != g_shield_gauge_unit_level[i] || gauge->marker != g_shield_gauge_value[i]) {
        gauge->marker = (float)unit->power / unit->max_power * 100.0;
        g_shield_gauge_unit_level[i] = unit->power;
        g_shield_gauge_value[i] = gauge->marker;
        text = g_space_env->labels[i + 10].text;
        crt_sprintf(text, "%3d %%", gauge->marker);
        label_draw(&g_space_env->labels[i + 10]);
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
