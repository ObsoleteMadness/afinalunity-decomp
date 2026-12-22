/** @file shields.cpp
 *  @brief space\shields.cpp: the shield bubble drawn around a ship in space combat.
 *
 *  DOS STTNG.OVL 0x93642-0x93a0c.  A ship (struct Ship3D, offsets below) owns a shield effect record at +0x70c holding a 3D position, the
 *  texture of the bubble ("SHIELD.LBM") and the 3D object (+0xb0).  shields_start builds the effect when a hit lands on a shielded side;
 *  shields_update moves it with the ship and drops it when the texture animation has finished.  Compiled with Watcom 10.0a
 *  `-3s -od -d2 -s`, compared by tools/src/verify_trek.py.  Logic identical on DOS and Mac (3D calls go through the renderer layer). */

#include "platform.h"
#include "types.h"
#include "trace.h"

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] (DOS 0x20f6e8) */
extern undefined1 g_palette;  /**< DOS 0x20f6e8 */

/** Green byte of palette colour 0 (g_palette + 1). [asm] (DOS 0x20f6e9) */
extern undefined1 g_palette_c0_g;  /**< DOS 0x20f6e9 */

/** Blue byte of palette colour 0 (g_palette + 2). [asm] (DOS 0x20f6ea) */
extern undefined1 g_palette_c0_b;  /**< DOS 0x20f6ea */

/** Red byte of palette colour 0xac (g_palette + 0x204). [asm] (DOS 0x20f8ec) */
extern undefined1 g_palette_c172_r;  /**< DOS 0x20f8ec */

/** Green byte of palette colour 0xac. [asm] (DOS 0x20f8ed) */
extern undefined1 g_palette_c172_g;  /**< DOS 0x20f8ed */

/** Blue byte of palette colour 0xac. [asm] (DOS 0x20f8ee) */
extern unsigned char g_palette, g_palette_c0_g, g_palette_c0_b, g_palette_c172_r, g_palette_c172_g, g_palette_c172_b;  /**< DOS 0x20f8ee */

/** Shield display mode compared with 7 in shields_update. [inf] (DOS 0x167744) */
extern int g_ui_mode;  /**< DOS 0x167744 */

/** Tail of Ship3D: only the shield-active flag at +0x710 is named so far. */
struct ShipShieldFlag { char pad[0x710]; char active; };

int   crt_rand(void);
class T3DANIM;
struct AnimTexture;
AnimTexture *texture_anim_create(T3DANIM *a, const char *name);
struct Object3D;
void  texture_bind_animation(Object3D *object, AnimTexture *texture, const char *name);
int   texture_anim_step(AnimTexture *texture);
void  texture_anim_free(AnimTexture *texture);
struct Vec3i { int x, y, z; };
void  texture_angles_to_point(unsigned *out, Vec3i pos, int x, int y, int z);
void  units_control_audio(const char *name, int a, int b, unsigned char c, int d);
int   shiploop_get_sound_volume(void);
struct CombatShip;
void  camera_request(CombatShip *ship, int a, unsigned flags);
void  palette_write(void *p, int a, int b);
void  vec_to_renderer(int obj, void *pos);
void  object_set_angles(int obj, unsigned a, unsigned b, unsigned c);
void  object_draw(int obj);
void  vec_from_angles(float *out, float a, unsigned b, unsigned c);

/** @brief Creates the shield bubble on @p ship for side @p side when none is showing.  [dec] 0x93642
 *  @param ship the Ship3D; @param pos the hit position; @param side the shield side index. */
void shields_start(CombatShip *ship, int pos, int side)
{
  int sys;

  if (*(int *)((char *)ship + 0x70c) != 0 && !((ShipShieldFlag *)ship)->active) {
    *(unsigned char *)((char *)ship + 0x28) = *(unsigned char *)((char *)ship + 0x28) | 8;
    sys = *(int *)((char *)ship + 0x564);
    *(float *)((char *)(*(int *)((char *)ship + 0x70c)) + 4) = *(float *)((char *)ship + 300);
    *(float *)((char *)(*(int *)((char *)ship + 0x70c)) + 8) = *(float *)((char *)ship + 0x130);
    *(float *)((char *)(*(int *)((char *)ship + 0x70c)) + 0xc) = *(float *)((char *)ship + 0x134);
    if (0 < *(int *)((char *)(*(int *)((char *)sys + 0x20) + side * 0x9c) + 0x30)) {
      *(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x30) = (int)texture_anim_create((T3DANIM *)(int *)*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x2c), "SHIELD");
      if (*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x30) == 0) {
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create shield texture\n", "..\\space\\shields.cpp", 0x92);
      } else {
        units_control_audio("SHELDHT2.MAC", 2, 8, 1, shiploop_get_sound_volume());
        camera_request(ship, 3, *(int *)((char *)ship + 200) | 0x8000);
        texture_bind_animation((Object3D *)*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0xb0), (AnimTexture *)*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x30), "SHIELD.LBM");
        if ((*(int *)((char *)ship + 0x15) >> 0x18) == 2) if (crt_rand() < 0x4000) {
          g_palette = 0x20;
          g_palette_c0_g = 0x10;
          g_palette_c0_b = 0x10;
          g_palette_c172_r = 0;
          g_palette_c172_g = 0;
          g_palette_c172_b = 0;
          palette_write(&g_palette, 1, 0);
          palette_write(&g_palette, 1, 0xac);
        }
        *(int *)((char *)(*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x2c)) + 0x10) = 0;
        *(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x1c) = pos;
        *(unsigned char *)((char *)ship + 0x710) = 1;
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
  Vec3i q;
  int dummy;

  q.x = *(int *)*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x1c);
  q.y = *(int *)((char *)(*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x1c)) + 4);
  q.z = *(int *)((char *)(*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x1c)) + 8);
  texture_angles_to_point(abc, q, *(int *)((char *)ship + 300), *(int *)((char *)ship + 0x130), *(int *)((char *)ship + 0x134));
  abc[2] = abc[2] & 0x3fff;
  abc[1] = abc[1] & 0x3fff;
  abc[0] = abc[0] & 0x3fff;
  vec_to_renderer(*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0xb0), (char *)ship + 300);
  object_set_angles(*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0xb0), abc[0], abc[1], abc[2]);
  dummy = *(int *)((char *)(*(int *)((char *)(*(int *)((char *)ship + 0xc4)) + 0x18)) + 8) + 0x10;
  vec_from_angles(v, *(float *)((char *)ship + 0x2c), abc[0], abc[1]);
  *(float *)((char *)*(int *)((char *)ship + 0x70c) + 4) = v[0] + *(float *)((char *)ship + 300);
  *(float *)((char *)*(int *)((char *)ship + 0x70c) + 8) = v[1] + *(float *)((char *)ship + 0x130);
  *(float *)((char *)*(int *)((char *)ship + 0x70c) + 0xc) = v[2] + *(float *)((char *)ship + 0x134);
  vec_to_renderer(*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0xb0), (char *)*(int *)((char *)ship + 0x70c) + 4);
  if (texture_anim_step((AnimTexture *)*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x30)) == 0) {
    texture_anim_free((AnimTexture *)*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x30));
    *(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0x30) = 0;
    *(unsigned char *)((char *)ship + 0x710) = 0;
  } else if (g_ui_mode == 7) {
    object_draw(*(int *)((char *)(*(int *)((char *)ship + 0x70c)) + 0xb0));
  }
  return;
}
