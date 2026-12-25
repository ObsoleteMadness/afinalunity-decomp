/** @file shields.cpp
 *  @brief space\shields.cpp: the shield bubble drawn around a ship in space combat.
 *
 *  DOS STTNG.OVL 0x93642-0x93a0c.  A CombatShip owns a shield effect record at +0x70c holding a 3D position, the
 *  texture of the bubble ("SHIELD.LBM") and the 3D object (+0xb0).  shields_start builds the effect when a hit lands on a shielded side;
 *  shields_update moves it with the ship and drops it when the texture animation has finished.  Compiled with Watcom 10.0
 *  `-3s -od -d2 -s`, compared by tools/src/verify_trek.py.  Logic identical on DOS and Mac (3D calls go through the renderer layer). */

#include "math3d.h"
#include "codes.h"
#include "geoload.h"
#include "platform.h"
#include "types.h"
#include "trace.h"
#include "classes.h"
#include "palette.h"
#include "camera.h"
#include "crt.h"
#include "diff.h"
#include "lib3d_api.h"
#include "lowlevel.h"
#include "shields.h"
#include "shiploop.h"
#include "texture.h"
#include "units.h"

/** Shield display mode compared with 7 in shields_update. [inf] (DOS 0x167744) */
extern int g_ui_mode;  /**< DOS 0x167744 */


class T3DANIM;
struct AnimTexture;
struct Object3D;
struct CombatShip;

/** @brief Creates the shield bubble on @p ship for side @p side when none is showing.  [dec] 0x93642
 *  @param ship the Ship3D; @param pos the hit position; @param side the shield side index. */
void shields_start(CombatShip *ship, Vec3f *pos, int side)
{
  SHIPUNIT *sys;

  if (ship->shield_bubble != 0 && !ship->shield_shown) {
    ship->flags |= SHIP_FLAG_8;
    sys = ship->systems;
    ship->shield_bubble->position.x = ship->motion.position.x;
    ship->shield_bubble->position.y = ship->motion.position.y;
    ship->shield_bubble->position.z = ship->motion.position.z;
    if (0 < sys->units[side].power) {
      ship->shield_bubble->animation = texture_anim_create(ship->shield_bubble->source, "sheild");
      if (ship->shield_bubble->animation == 0) {
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create shield texture\n", "..\\space\\shields.cpp", 0x92);
      } else {
        units_control_audio("SHELDHT2.MAC", UNIT_AUDIO_STREAM, SPEAKER_SOUND, 1, shiploop_get_sound_volume());
        camera_request(ship, CAMERA_ON_SHIP_HIT, ship->view_flags | CAMERA_RANK_HIT);
        texture_bind_animation(ship->shield_bubble->object, ship->shield_bubble->animation, "SHIELD.LBM");
        if (ship->ship_class == SHIP_ENTERPRISE) if (rand() < 0x4000) {
          g_palette[0].r = 0x20;
          g_palette[0].g = 0x10;
          g_palette[0].b = 0x10;
          g_palette[PALETTE_SHIELD].r = 0;
          g_palette[PALETTE_SHIELD].g = 0;
          g_palette[PALETTE_SHIELD].b = 0;
          palette_write(g_palette, 1, 0);
          palette_write(g_palette, 1, PALETTE_SHIELD);   /* the original sends colour 0 here too, not the shield colour just set [asm] */
        }
        ship->shield_bubble->source->frame = 0;
        ship->shield_bubble->hit_position = pos;
        ship->shield_shown = 1;
      }
    }
  }
  return;
}

/** @brief Moves the shield bubble with its ship and removes it when the animation is done.  [dec] 0x93831 */
void shields_update(CombatShip *ship)
{
  Vec3f v;
  Angles turn;
  Vec3f q;
  intptr dummy;

  q.x = ship->shield_bubble->hit_position->x;
  q.y = ship->shield_bubble->hit_position->y;
  q.z = ship->shield_bubble->hit_position->z;
  texture_angles_to_point(&turn, q, ship->motion.position);
  turn.roll = turn.roll & ANGLE_MASK;
  turn.pitch = turn.pitch & ANGLE_MASK;
  turn.yaw = turn.yaw & ANGLE_MASK;
  vec_to_renderer(&ship->shield_bubble->object->pos, &ship->motion.position);
  object_set_angles(ship->shield_bubble->object, turn.yaw, turn.pitch, turn.roll);
  dummy = (intptr)&ship->model->lods->model->centre;
  vec_from_angles(&v, ship->radius, turn.yaw, turn.pitch);
  ship->shield_bubble->position.x = v.x + ship->motion.position.x;
  ship->shield_bubble->position.y = v.y + ship->motion.position.y;
  ship->shield_bubble->position.z = v.z + ship->motion.position.z;
  vec_to_renderer(&ship->shield_bubble->object->pos, &ship->shield_bubble->position);
  if (texture_anim_step(ship->shield_bubble->animation) == 0) {
    texture_anim_free(ship->shield_bubble->animation);
    ship->shield_bubble->animation = 0;
    ship->shield_shown = 0;
  } else if (g_ui_mode == SCREEN_TACTICAL) {
    object_draw(ship->shield_bubble->object);
  }
  return;
}
