/** @file phasanim.cpp */

#define NOPROTO_phasanim_static_init

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "screen_point.h"
#include "newwins.h"
#include "resmgr.h"

/** Array form of the tagged allocator (util_alloc_zeroed_b). */
void *operator new[](size_t size, const char *file, int line);

/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] Was Ghidra DAT_0021035c (DOS 0x21035c). */
#define g_globe_gen_params (DAT_0021035c)

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Global object constructed by the static initialiser phasanim_static_init (crt_wcpp_2_mod_register). Unrelated to phaser animation: C++ static-initialisation code placed in this module. [inf] Was Ghidra DAT_00159d5c (DOS 0x159d5c). */
#define g_static_obj_a (DAT_00159d5c)

/** Static-initialisation progress counter (1..3) written by phasanim_static_init (CRT-style init guard; unrelated to phaser animation). [inf] Was Ghidra DAT_00159d64 (DOS 0x159d64). */
#define g_static_init_stage (DAT_00159d64)

/** Global astromap_pos built by the static initialiser phasanim_static_init. [inf] Was Ghidra DAT_002102f0 (DOS 0x2102f0). */
#define g_static_astromap_pos_a (DAT_002102f0)

/** Second global astromap_pos built by phasanim_static_init. [inf] Was Ghidra DAT_00210310 (DOS 0x210310). */
#define g_static_astromap_pos_b (DAT_00210310)

/** Global coordinate pair (astro_coord_pair_init_defaults) built by phasanim_static_init. [inf] Was Ghidra DAT_00210338 (DOS 0x210338). */
#define g_static_coord_pair (DAT_00210338)

int crt_wcpp_2_mod_register(...);
int crt_wcpp_2_ctor_array(...);
void phasanim_static_init(void);

/** Screen coordinates and animation state for an active phaser beam. */
struct PhaserBeam {
  short start_x;                  /**< +0x00 source end of the beam */
  short start_y;
  short end_x;                    /**< +0x04 target end */
  short end_y;
  short offset_x;                 /**< +0x08 step to the parallel side lines: one pixel across the longer axis */
  short offset_y;
  short pad_0c;
  short sample_count;             /**< +0x0e points on the line less one: 8 to 0x40 by length */
  char image_initialized;         /**< +0x10 */
  char pad_11[3];
  Menu **impact_images;
  short impact_image_count;
  bool active;
  unsigned char reserved_1b;
  ScreenPoint source;
  ScreenPoint target;
  ScreenPoint *samples;
  unsigned int start_tick;
  int pulse;
  int cycle;
  int dirty_left;
  int dirty_top;
  int dirty_bottom;
  int dirty_right;
  int dirty_width;
  int dirty_height;
  int impact_blend;
  char reserved_50[8];
  int clipping_bounds[4];
  bool skip_next_draw;
};
typedef char CheckPhaserBeamSize[sizeof(PhaserBeam) == 0x69 ? 1 : -1];

/** @brief Opens a child window over the area the phaser beam can cover (both ends, and at least 0x38 x 0x30 pixels around the target) and hooks its redraw.
 *  @return the window.
 *  @note [asm] DOS VA 0x41d43, 374 bytes. */
NewwinsWindow *phasanim_open_beam_window(ScreenPoint *from,ScreenPoint *to)
{
  WinHandler item;
  int max_y;
  int min_y;
  int max_x;
  int min_x;
  int swap_y;
  int swap_x;
  int origin_y;
  int origin_x;
  int bottom;
  int right;
  int top;
  int left;
  NewwinsWindow *window;

  left = from->get_x();
  top = from->get_y();
  right = to->get_x();
  bottom = to->get_y();
  origin_x = left;
  origin_y = top;
  if (right < left) {
    swap_x = left;
    left = right;
    right = swap_x;
  }
  if (bottom < top) {
    swap_y = top;
    top = bottom;
    bottom = swap_y;
  }
  min_x = origin_x - 0x38;
  max_x = origin_x + 0x38;
  min_y = origin_y - 0x30;
  max_y = origin_y + 0x30;
  if (left > min_x)
    left = min_x;
  if (right < max_x)
    right = max_x;
  if (top > min_y)
    top = min_y;
  if (bottom < max_y)
    bottom = max_y;
  window = new("..\\movement\\phasanim.cpp",0x1b8) NewwinsWindow(&g_main_window,left - 1,top - 1,right + 1,bottom + 1,1);
  item.event = WIN_DRAW;
  item.arg = 0;
  item.callback = (void *)tricord_draw_phaser_beam;
  newwins_add_item(window,&item);
  return window;
}

/** @brief Constructor of the phaser beam: constructs its two end points and clears the loaded, active and skip flags.
 *  @note [asm] DOS VA 0x41eb9, 91 bytes. */
PhaserBeam *phasanim_beam_ctor(PhaserBeam *self)
{
  self = (PhaserBeam *)((char *)screen_point_init((char *)self + 0x1c) - 0x1c);
  self = (PhaserBeam *)((char *)screen_point_init((char *)self + 0x20) - 0x20);
  self->image_initialized = 0;
  self->active = 0;
  self->skip_next_draw = 0;
  return self;
}

/** @brief Loads the impact images from phaser.anm, once.
 *  @note [asm] DOS VA 0x41f14, 266 bytes (PhaserAnimCl::Initialize). */
void phasanim_load_impact_images(PhaserBeam *self)
{
  MrgFile *images;
  short i;

  if (self->image_initialized) {
    return;
  }
  images = new("..\\movement\\phasanim.cpp",0x1d9) MrgFile("phaser.anm");
  self->impact_image_count = mrg_entry_count(images);
  self->impact_images = (Menu **)util_alloc_zeroed_b(self->impact_image_count * 4,"..\\movement\\phasanim.cpp",0x1dd);
  if (self->impact_images == 0) {
    sttng_fatal_error(6,"PhaserAnimCl::Initialize() - blast_bm_table",config_error_exit_code());
  }
  for (i = 0; i < self->impact_image_count; i++) {
    self->impact_images[i] = (Menu *)resmgr_entry_ptr(images,i);
  }
  self->image_initialized = 1;
}

/** @brief Aims the phaser beam: stores both ends, the dirty rectangle, the side-line offset and the sample points along the line, and starts it.
 *  @note [asm] DOS VA 0x4201e, 907 bytes (PhaserAnimCl). */
void phasanim_start_beam(PhaserBeam *self,ScreenPoint *from,ScreenPoint *to)
{
  self->clipping_bounds[0] = 0;
  self->clipping_bounds[1] = 0;
  self->clipping_bounds[2] = g_screen_width - 1;
  self->clipping_bounds[3] = g_screen_height - 1;
  screen_set_clip(self->clipping_bounds);
  {
    screen_point_assign(&self->source,from);
    screen_point_assign(&self->target,to);
    self->start_x = self->source.get_x();
    short i;

    {
      short length;

      self->start_y = self->source.get_y();
      self->end_x = self->target.get_x();
      self->end_y = self->target.get_y();
      if (self->start_x < self->end_x) {
        length = self->end_x - self->start_x;
        self->dirty_left = self->start_x;
        self->dirty_right = self->end_x;
      }
      else {
        length = self->start_x - self->end_x;
        self->dirty_left = self->end_x;
        self->dirty_right = self->start_x;
      }
      if (self->start_y < self->end_y) {
        length += self->end_y - self->start_y;
        self->dirty_top = self->start_y;
        self->dirty_bottom = self->end_y;
      }
      else {
        length += self->start_y - self->end_y;
        self->dirty_top = self->end_y;
        self->dirty_bottom = self->start_y;
      }
      self->dirty_width = self->dirty_right - self->dirty_left;
      self->dirty_height = self->dirty_bottom - self->dirty_top;
      if (self->dirty_width > self->dirty_height) {
        self->offset_x = 0;
        self->offset_y = 1;
      }
      else {
        self->offset_x = 1;
        self->offset_y = 0;
      }
      if (length > 0x1e0) {
        self->sample_count = 0x40;
      }
      else if (length > 0xf0) {
        self->sample_count = 0x20;
      }
      else if (length > 0x78) {
        self->sample_count = 0x10;
      }
      else {
        self->sample_count = 8;
      }
      self->samples = new("..\\movement\\phasanim.cpp",0x235) ScreenPoint[self->sample_count + 1];
      for (i = 0; i <= self->sample_count; i++) {
        screen_point_set_x(&self->samples[i],(short)(self->start_x + i * (self->end_x - self->start_x) / self->sample_count));
        screen_point_set_y(&self->samples[i],(short)(self->start_y + i * (self->end_y - self->start_y) / self->sample_count));
      }
      self->pulse = 0;
      self->cycle = 0;
      self->start_tick = g_game_clock;
      self->active = 1;
    }
  }
}

/** Draw one phaser pulse and advance its four-step beam and impact animation.
 *  @note DOS VA 0x423a9, 2366 bytes. */
void phasanim_draw_beam(PhaserBeam *beam, char defer_next_draw)
{
  short impact_frame;
  int segment;

  if (beam->active) {
    if (beam->skip_next_draw) {
      beam->skip_next_draw = 0;
    }
    else {
      screen_set_clip(beam->clipping_bounds);
      /* Alternate solid beam strokes and offset highlights every pulse. */
      switch (beam->pulse) {
        case 0:
          screen_draw_line(
          beam->start_x - beam->offset_x, - beam->offset_y + beam->start_y,
          beam->end_x - beam->offset_x, beam->end_y - beam->offset_y, 0xa6);
          screen_draw_line(
          beam->start_x, beam->start_y,
          beam->end_x, beam->end_y, 0xcd);
          screen_draw_line(
          beam->start_x + beam->offset_x, beam->start_y + beam->offset_y,
          beam->end_x + beam->offset_x, beam->end_y + beam->offset_y, 0xa6);
          for (segment = 0; (short)segment <= beam->sample_count + -2; segment = segment + 4) {
            screen_draw_line(
            beam->samples[(short)segment].get_x() - beam->offset_x, beam->samples[(short)segment].get_y() - beam->offset_y,
            beam->samples[(short)segment + 1].get_x() - beam->offset_x, beam->samples[(short)segment + 1].get_y() - beam->offset_y, 0xa7);
            screen_draw_line(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
            screen_draw_line(beam->samples[(short)segment].get_x() + beam->offset_x,beam->samples[(short)segment].get_y() + beam->offset_y,beam->samples[(short)segment + 1].get_x() + beam->offset_x,beam->samples[(short)segment + 1].get_y() + beam->offset_y,0xa7);
          }
          break;
        case 1:
          screen_draw_line(
          beam->start_x, beam->start_y,
          beam->end_x, beam->end_y, 0xcd);
          for (segment = 1; (short)segment <= beam->sample_count + -2; segment = segment + 4) {
            screen_draw_line(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
          }
          break;
        case 2:
          screen_draw_line(
          beam->start_x - beam->offset_x, - beam->offset_y + beam->start_y,
          beam->end_x - beam->offset_x, beam->end_y - beam->offset_y, 0xa6);
          screen_draw_line(
          beam->start_x, beam->start_y,
          beam->end_x, beam->end_y, 0xcd);
          screen_draw_line(
          beam->start_x + beam->offset_x, beam->start_y + beam->offset_y,
          beam->end_x + beam->offset_x, beam->end_y + beam->offset_y, 0xa6);
          for (segment = 2; (short)segment <= beam->sample_count + -2; segment = segment + 4) {
            screen_draw_line(
            beam->samples[(short)segment].get_x() - beam->offset_x, beam->samples[(short)segment].get_y() - beam->offset_y,
            beam->samples[(short)segment + 1].get_x() - beam->offset_x, beam->samples[(short)segment + 1].get_y() - beam->offset_y, 0xa7);
            screen_draw_line(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
            screen_draw_line(beam->samples[(short)segment].get_x() + beam->offset_x,beam->samples[(short)segment].get_y() + beam->offset_y,beam->samples[(short)segment + 1].get_x() + beam->offset_x,beam->samples[(short)segment + 1].get_y() + beam->offset_y,0xa7);
          }
          break;
        case 3:
          screen_draw_line(
          beam->start_x, beam->start_y,
          beam->end_x, beam->end_y, 0xcd);
          for (segment = 3; (short)segment <= beam->sample_count + -2; segment = segment + 4) {
            screen_draw_line(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
          }
          break;
      }
      /* Draw the impact sprite and mark both touched rectangles for refresh. */
      impact_frame = (beam->cycle * 4 + beam->pulse) * beam->impact_image_count / 16;
      cpputils_update_rect(0,0,g_screen_width - 1,g_screen_height - 1);
      screen_draw_scaled(beam->start_x,beam->start_y,beam->impact_images[(short)impact_frame], beam->impact_blend,0x80, -0x38, -0x30);
      screen_mark_dirty (beam->start_x + -0x38,beam->start_y + -0x30,beam->start_x + 0x38, beam->start_y + 0x30);
      screen_mark_dirty(beam->dirty_left,beam->dirty_top,beam->dirty_right,beam->dirty_bottom);
      if (*(bool *)&defer_next_draw) {
        beam->skip_next_draw = 1;
      }
      ++beam->pulse;
      if (beam->pulse >= 4) {
        beam->pulse = 0;
        ++beam->cycle;
      }
      if (beam->cycle >= 4) {
        beam->active = 0;
        util_free((Menu *)beam->samples);
      }
    }
  }
  return;
}


/** @brief Destructor of the phaser beam: destroys its two end points.
 *  @note [asm] DOS VA 0x42d34, 74 bytes. */
PhaserBeam *phasanim_beam_dtor(PhaserBeam *self)
{
  self = (PhaserBeam *)((char *)screen_point_destructor((char *)self + 0x20,0) - 0x20);
  self = (PhaserBeam *)((char *)screen_point_destructor((char *)self + 0x1c,0) - 0x1c);
  return self;
}

/** @brief Returns the number of entries of an .MRG archive.
 *  @note DOS VA 0x42d80, 32 bytes. */
undefined2 mrg_entry_count(int param_1)

{
  return *(undefined2 *)(param_1 + 4);
}

/** @brief Copies a screen point.
 *  @note DOS VA 0x42da0, 54 bytes. */
undefined2 * screen_point_assign(undefined2 *param_1,Menu *param_2)

{
  *param_1 = *(undefined2 *)param_2;
  param_1[1] = param_2->field2_0x2;
  return param_1;
}

/** @brief Sets the y of a screen point.
 *  @note DOS VA 0x42dd8, 27 bytes. */
void screen_point_set_y(int param_1,undefined4 param_2)

{
  *(undefined2 *)(param_1 + 2) = (undefined2)param_2;
  return;
}

/** @brief Sets the x of a screen point.
 *  @note DOS VA 0x42df4, 26 bytes. */
void screen_point_set_x(undefined2 *param_1,undefined4 param_2)

{
  *param_1 = (undefined2)param_2;
  return;
}

/** @brief Returns the y of a screen point.
 *  @relates Menu
 *  @note DOS VA 0x42e10, 32 bytes. */
short screen_point_get_y(Menu *self)

{
  return self->field2_0x2;
}

/** @brief Returns the x of a screen point.
 *  @relates Menu
 *  @note DOS VA 0x42e30, 31 bytes. */
short screen_point_get_x(Menu *self)

{
  return *(short *)self;
}

/** @brief Destructor of a screen point: does nothing and returns it.
 *  @note DOS VA 0x42e50, 28 bytes. */
undefined4 screen_point_destructor(undefined4 param_1,undefined4 param_2)

{
  return param_1;
}

/** @brief Constructor of a screen point: (0,0).
 *  @note DOS VA 0x42e6c, 45 bytes. */
undefined2 * screen_point_init(undefined2 *param_1)

{
  *param_1 = 0;
  param_1[1] = 0;
  return param_1;
}

/** @brief Returns the sprite's y on the screen.
 *  @note DOS VA 0x42e9c, 34 bytes. */
int sprite_get_y(int param_1)

{
  return *(int *)(param_1 + 0x50) >> 0x10;
}

/** @brief Returns the sprite's x on the screen.
 *  @note DOS VA 0x42ec0, 34 bytes. */
int sprite_get_x(int param_1)

{
  return *(int *)(param_1 + 0x4e) >> 0x10;
}

/** @brief Compiler-generated static initialiser of the astro map module's global objects.
 *  @note [asm] DOS VA 0x42ee4, 146 bytes. */
void phasanim_static_init(void)
{
  void *a;
  void *b;
  void *c;
  void *made_a;
  void *made_b;
  void *made_c;

  crt_wcpp_2_mod_register(&g_static_obj_a);
  a = (void *)astromap_pos_construct(&g_static_astromap_pos_a);
  made_a = a;
  g_static_init_stage = 1;
  b = (void *)astromap_pos_construct(&g_static_astromap_pos_b);
  made_b = b;
  g_static_init_stage = 2;
  c = (void *)astro_coord_pair_init_defaults(&g_static_coord_pair);
  made_c = c;
  g_static_init_stage = 3;
  encountr_globe_params_init(&g_globe_gen_params);
}
