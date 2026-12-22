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

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] Was Ghidra DAT_0020f6e8 (DOS 0x20f6e8). */
#define g_palette (DAT_0020f6e8)

/** Green byte of palette colour 0 (g_palette + 1). [asm] Was Ghidra DAT_0020f6e9 (DOS 0x20f6e9). */
#define g_palette_c0_g (DAT_0020f6e9)

/** Blue byte of palette colour 0 (g_palette + 2). [asm] Was Ghidra DAT_0020f6ea (DOS 0x20f6ea). */
#define g_palette_c0_b (DAT_0020f6ea)

/** Red byte of palette colour 0xac (g_palette + 0x204). [asm] Was Ghidra DAT_0020f8ec (DOS 0x20f8ec). */
#define g_palette_c172_r (DAT_0020f8ec)

/** Green byte of palette colour 0xac. [asm] Was Ghidra DAT_0020f8ed (DOS 0x20f8ed). */
#define g_palette_c172_g (DAT_0020f8ed)

/** Blue byte of palette colour 0xac. [asm] Was Ghidra DAT_0020f8ee (DOS 0x20f8ee). */
#define g_palette_c172_b (DAT_0020f8ee)

/** Shield display mode compared with 7 in shields_update. [inf] Was Ghidra DAT_00167744 (DOS 0x167744). */
#define g_shield_mode (DAT_00167744)

#define I(p, off) (*(int *)((char *)(p) + (off)))
#define F(p, off) (*(float *)((char *)(p) + (off)))
/** Tail of Ship3D: only the shield-active flag at +0x710 is named so far. */
struct ShipShieldFlag { char pad[0x710]; char active; };
#define B(p, off) (*(unsigned char *)((char *)(p) + (off)))

int   crt_rand(void);
int  *texture_anim_create(int *a, const char *name);
void  texture_bind_animation(int object, int texture, const char *name);
int   texture_anim_step(int texture);
void  texture_anim_free(int texture);
struct Vec3i { int x, y, z; };
void  texture_angles_to_point(unsigned *out, Vec3i pos, int x, int y, int z);
void  units_control_audio(const char *name, int a, int b, unsigned char c, int d);
int   shiploop_get_dat_102ac4(void);
void  camera_request(int ship, int a, unsigned flags);
void  palette_write(void *p, int a, int b);
void  vec_to_renderer(int obj, void *pos);
void  object_set_angles(int obj, unsigned a, unsigned b, unsigned c);
void  object_draw(int obj);
void  vec_from_angles(float *out, float a, unsigned b, unsigned c);
extern unsigned char DAT_0020f6e8, DAT_0020f6e9, DAT_0020f6ea, DAT_0020f8ec, DAT_0020f8ed, DAT_0020f8ee;
extern int DAT_00167744;

/** @brief Creates the shield bubble on @p ship for side @p side when none is showing.  [dec] 0x93642
 *  @param ship the Ship3D; @param pos the hit position; @param side the shield side index. */
void shields_start(int ship, int pos, int side)
{
  int sys;

  if (I(ship, 0x70c) != 0 && !((ShipShieldFlag *)ship)->active) {
    B(ship, 0x28) = B(ship, 0x28) | 8;
    sys = I(ship, 0x564);
    F(I(ship, 0x70c), 4) = F(ship, 300);
    F(I(ship, 0x70c), 8) = F(ship, 0x130);
    F(I(ship, 0x70c), 0xc) = F(ship, 0x134);
    if (0 < I(I(sys, 0x20) + side * 0x9c, 0x30)) {
      I(I(ship, 0x70c), 0x30) = (int)texture_anim_create((int *)I(I(ship, 0x70c), 0x2c), "SHIELD");
      if (I(I(ship, 0x70c), 0x30) == 0) {
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create shield texture\n", "..\\space\\shields.cpp", 0x92);
      } else {
        units_control_audio("SHELDHT2.MAC", 2, 8, 1, shiploop_get_dat_102ac4());
        camera_request(ship, 3, I(ship, 200) | 0x8000);
        texture_bind_animation(I(I(ship, 0x70c), 0xb0), I(I(ship, 0x70c), 0x30), "SHIELD.LBM");
        if ((I(ship, 0x15) >> 0x18) == 2) if (crt_rand() < 0x4000) {
          g_palette = 0x20;
          g_palette_c0_g = 0x10;
          g_palette_c0_b = 0x10;
          g_palette_c172_r = 0;
          g_palette_c172_g = 0;
          g_palette_c172_b = 0;
          palette_write(&g_palette, 1, 0);
          palette_write(&g_palette, 1, 0xac);
        }
        I(I(I(ship, 0x70c), 0x2c), 0x10) = 0;
        I(I(ship, 0x70c), 0x1c) = pos;
        B(ship, 0x710) = 1;
      }
    }
  }
  return;
}

/** @brief Moves the shield bubble with its ship and removes it when the animation is done.  [dec] 0x93831 */
void shields_update(int ship)
{
  float v[3];
  unsigned abc[3];
  Vec3i q;
  int dummy;

  q.x = *(int *)I(I(ship, 0x70c), 0x1c);
  q.y = I(I(I(ship, 0x70c), 0x1c), 4);
  q.z = I(I(I(ship, 0x70c), 0x1c), 8);
  texture_angles_to_point(abc, q, I(ship, 300), I(ship, 0x130), I(ship, 0x134));
  abc[2] = abc[2] & 0x3fff;
  abc[1] = abc[1] & 0x3fff;
  abc[0] = abc[0] & 0x3fff;
  vec_to_renderer(I(I(ship, 0x70c), 0xb0), (char *)ship + 300);
  object_set_angles(I(I(ship, 0x70c), 0xb0), abc[0], abc[1], abc[2]);
  dummy = I(I(I(ship, 0xc4), 0x18), 8) + 0x10;
  vec_from_angles(v, *(float *)((char *)ship + 0x2c), abc[0], abc[1]);
  *(float *)((char *)I(ship, 0x70c) + 4) = v[0] + *(float *)((char *)ship + 300);
  *(float *)((char *)I(ship, 0x70c) + 8) = v[1] + *(float *)((char *)ship + 0x130);
  *(float *)((char *)I(ship, 0x70c) + 0xc) = v[2] + *(float *)((char *)ship + 0x134);
  vec_to_renderer(I(I(ship, 0x70c), 0xb0), (char *)I(ship, 0x70c) + 4);
  if (texture_anim_step(I(I(ship, 0x70c), 0x30)) == 0) {
    texture_anim_free(I(I(ship, 0x70c), 0x30));
    I(I(ship, 0x70c), 0x30) = 0;
    B(ship, 0x710) = 0;
  } else if (g_shield_mode == 7) {
    object_draw(I(I(ship, 0x70c), 0xb0));
  }
  return;
}
