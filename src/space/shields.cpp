/** @file shields.cpp
 *  @brief space\shields.cpp: the shield bubble drawn around a ship in space combat.
 *
 *  DOS STTNG.OVL 0x93642-0x93a0c.  A CombatShip owns a shield effect record at +0x70c holding a 3D position, the
 *  texture of the bubble ("SHIELD.LBM") and the 3D object (+0xb0).  shields_start builds the effect when a hit lands on a shielded side;
 *  shields_update moves it with the ship and drops it when the texture animation has finished.  Compiled with Watcom 10.0a
 *  `-3s -od -d2 -s`, compared by tools/src/verify_trek.py.  Logic identical on DOS and Mac (3D calls go through the renderer layer). */

#include "codes.h"
#include "platform.h"
#include "types.h"
#include "trace.h"
#include "classes.h"

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] (DOS 0x20f6e8) */
extern byte g_palette;  /**< DOS 0x20f6e8 */

/** Green byte of palette colour 0 (g_palette + 1). [asm] (DOS 0x20f6e9) */
extern byte g_palette_first_green;  /**< DOS 0x20f6e9 */

/** Blue byte of palette colour 0 (g_palette + 2). [asm] (DOS 0x20f6ea) */
extern byte g_palette_first_blue;  /**< DOS 0x20f6ea */

/** Red byte of palette colour 0xac (g_palette + 0x204). [asm] (DOS 0x20f8ec) */
extern byte g_palette_shield_red;  /**< DOS 0x20f8ec */

/** Green byte of palette colour 0xac. [asm] (DOS 0x20f8ed) */
extern byte g_palette_shield_green;  /**< DOS 0x20f8ed */

/** Blue byte of palette colour 0xac. [asm] (DOS 0x20f8ee) */
extern unsigned char g_palette, g_palette_first_green, g_palette_first_blue, g_palette_shield_red, g_palette_shield_green, g_palette_shield_blue;  /**< DOS 0x20f8ee */

/** Shield display mode compared with 7 in shields_update. [inf] (DOS 0x167744) */
extern int g_ui_mode;  /**< DOS 0x167744 */


int   crt_rand(void);
class T3DANIM;
struct AnimTexture;
AnimTexture *texture_anim_create(T3DANIM *a, const char *name);
struct Object3D;
void  texture_bind_animation(Object3D *object, AnimTexture *texture, const char *name);
int   texture_anim_step(AnimTexture *texture);
void  texture_anim_free(AnimTexture *texture);
void  texture_angles_to_point(unsigned *out, Vec3f from, Vec3f to);
void  units_control_audio(const char *name, int a, int b, unsigned char c, int d);
int   shiploop_get_sound_volume(void);
struct CombatShip;
void  camera_request(CombatShip *ship, int a, unsigned flags);
void  palette_write(void *p, int a, int b);
void  vec_to_renderer(Object3D *obj, void *pos);
void  object_set_angles(Object3D *obj, unsigned a, unsigned b, unsigned c);
void  object_draw(Object3D *obj);
void  vec_from_angles(float *out, float a, unsigned b, unsigned c);

/** @brief Creates the shield bubble on @p ship for side @p side when none is showing.  [dec] 0x93642
 *  @param ship the Ship3D; @param pos the hit position; @param side the shield side index. */
void shields_start(CombatShip *ship, float *pos, int side)
{
  SHIPUNIT *sys;

  if (ship->shield_bubble != 0 && !ship->shield_shown) {
    ship->flags |= 8;
    sys = ship->systems;
    ship->shield_bubble->position[0] = ship->position[0];
    ship->shield_bubble->position[1] = ship->position[1];
    ship->shield_bubble->position[2] = ship->position[2];
    if (0 < sys->units[side].power) {
      ship->shield_bubble->animation = texture_anim_create(ship->shield_bubble->source, "SHIELD");
      if (ship->shield_bubble->animation == 0) {
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create shield texture\n", "..\\space\\shields.cpp", 0x92);
      } else {
        units_control_audio("SHELDHT2.MAC", 2, 8, 1, shiploop_get_sound_volume());
        camera_request(ship, 3, ship->view_flags | 0x8000);
        texture_bind_animation(ship->shield_bubble->object, ship->shield_bubble->animation, "SHIELD.LBM");
        if (ship->ship_class == SHIP_ENTERPRISE) if (crt_rand() < 0x4000) {
          g_palette = 0x20;
          g_palette_first_green = 0x10;
          g_palette_first_blue = 0x10;
          g_palette_shield_red = 0;
          g_palette_shield_green = 0;
          g_palette_shield_blue = 0;
          palette_write(&g_palette, 1, 0);
          palette_write(&g_palette, 1, 0xac);
        }
        ship->shield_bubble->source->frame = 0;
        ship->shield_bubble->hit_position = (Vec3f *)pos;
        ship->shield_shown = 1;
      }
    }
  }
  return;
}

/** @brief Moves the shield bubble with its ship and removes it when the animation is done.  [dec] 0x93831 */
void shields_update(CombatShip *ship)
{
  float v[3];
  unsigned abc[3];
  Vec3f q;
  int dummy;

  q.x = ship->shield_bubble->hit_position->x;
  q.y = ship->shield_bubble->hit_position->y;
  q.z = ship->shield_bubble->hit_position->z;
  texture_angles_to_point(abc, q, *(Vec3f *)ship->position);
  abc[2] = abc[2] & 0x3fff;
  abc[1] = abc[1] & 0x3fff;
  abc[0] = abc[0] & 0x3fff;
  vec_to_renderer(ship->shield_bubble->object, ship->position);
  object_set_angles(ship->shield_bubble->object, abc[0], abc[1], abc[2]);
  dummy = (int)ship->model->lods->model->centre;
  vec_from_angles(v, ship->radius, abc[0], abc[1]);
  ship->shield_bubble->position[0] = v[0] + ship->position[0];
  ship->shield_bubble->position[1] = v[1] + ship->position[1];
  ship->shield_bubble->position[2] = v[2] + ship->position[2];
  vec_to_renderer(ship->shield_bubble->object, ship->shield_bubble->position);
  if (texture_anim_step(ship->shield_bubble->animation) == 0) {
    texture_anim_free(ship->shield_bubble->animation);
    ship->shield_bubble->animation = 0;
    ship->shield_shown = 0;
  } else if (g_ui_mode == 7) {
    object_draw(ship->shield_bubble->object);
  }
  return;
}
