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
#include "globe.h"

/** Array form of the tagged allocator (util_alloc_zeroed_array). */
void *operator new[](size_t size, const char *file, int line);

/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] (DOS 0x21035c) */
extern PlanetGlobe g_globe_gen_params;  /**< DOS 0x21035c */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern int g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern int g_screen_height;  /**< DOS 0x105344 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Global object constructed by the static initialiser phasanim_static_init (crt_wcpp_2_mod_register). Unrelated to phaser animation: C++ static-initialisation code placed in this module. [inf] (DOS 0x159d5c) */
extern byte g_phasanim_static_obj;  /**< DOS 0x159d5c */

/** Static-initialisation progress counter (1..3) written by phasanim_static_init (CRT-style init guard; unrelated to phaser animation). [inf] (DOS 0x159d64) */
extern int g_static_init_stage;  /**< DOS 0x159d64 */

/** Global astromap_pos built by the static initialiser phasanim_static_init. [inf] (DOS 0x2102f0) */
extern int g_astro_selected_pos;  /**< DOS 0x2102f0 */

/** Second global astromap_pos built by phasanim_static_init. [inf] (DOS 0x210310) */
extern ushort g_astro_skip_pos;  /**< DOS 0x210310 */

/** Global coordinate pair (astro_coord_pair_init_defaults) built by phasanim_static_init. [inf] (DOS 0x210338) */
extern byte g_static_coord_pair;  /**< DOS 0x210338 */

int crt_wcpp_2_mod_register(void *module);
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
  ListNode **impact_images;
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
  item.callback = tricord_draw_phaser_beam;
  window->add_item(&item);
  return window;
}

/** @brief Constructor of the phaser beam: constructs its two end points and clears the loaded, active and skip flags.
 *  @note [asm] DOS VA 0x41eb9, 91 bytes. */
PhaserBeam *phasanim_beam_ctor(PhaserBeam *self)
{
  self = (PhaserBeam *)((char *)screen_point_init((ushort *)((char *)self + 0x1c)) - 0x1c);
  self = (PhaserBeam *)((char *)screen_point_init((ushort *)((char *)self + 0x20)) - 0x20);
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
  self->impact_image_count = mrg_entry_count((MrgArchive *)images);
  self->impact_images = (ListNode **)util_alloc_zeroed_array(size_t(self->impact_image_count * 4),"..\\movement\\phasanim.cpp",0x1dd);
  if (self->impact_images == 0) {
    sttng_fatal_error(6,"PhaserAnimCl::Initialize() - blast_bm_table",config_error_exit_code());
  }
  for (i = 0; i < self->impact_image_count; i++) {
    self->impact_images[i] = (ListNode *)resmgr_entry_ptr(images,i);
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
    screen_point_assign((ushort *)(&self->source),(ListNode *)from);
    screen_point_assign((ushort *)(&self->target),(ListNode *)to);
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
        screen_point_set_x((ushort *)(&self->samples[i]),(short)(self->start_x + i * (self->end_x - self->start_x) / self->sample_count));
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
      switch (beam->pulse) {   /* plain numbers: the four steps of the flicker */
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
      if (defer_next_draw) {
        beam->skip_next_draw = 1;
      }
      ++beam->pulse;
      if (beam->pulse >= 4) {
        beam->pulse = 0;
        ++beam->cycle;
      }
      if (beam->cycle >= 4) {
        beam->active = 0;
        util_free((ListNode *)beam->samples);
      }
    }
  }
  return;
}


/** @brief Destructor of the phaser beam: destroys its two end points.
 *  @note [asm] DOS VA 0x42d34, 74 bytes. */
PhaserBeam *phasanim_beam_dtor(PhaserBeam *self)
{
  self = (PhaserBeam *)(screen_point_destructor((char *)self + 0x20,0) - 0x20);
  self = (PhaserBeam *)(screen_point_destructor((char *)self + 0x1c,0) - 0x1c);
  return self;
}

/** @brief Returns the number of entries of an .MRG archive.
 *  @note DOS VA 0x42d80, 32 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
ushort mrg_entry_count(MrgArchive *archive)

{
  return archive->entry_count;
}

/** @brief Copies a screen point.
 *  @note DOS VA 0x42da0, 54 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
ushort * screen_point_assign(ushort *self,ListNode *other)

{
  *self = *(ushort *)other;
  self[1] = ((unsigned short *)other)[1];
  return self;
}

/** @brief Sets the y of a screen point.
 *  @note DOS VA 0x42dd8, 27 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void screen_point_set_y(ScreenPoint *self,int y)

{
  self->y = y;
  return;
}

/** @brief Sets the x of a screen point.
 *  @note DOS VA 0x42df4, 26 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void screen_point_set_x(ushort *self,int x)

{
  *self = x;
  return;
}

/** @brief Returns the y of a screen point.
 *  @relates Menu
 *  @note DOS VA 0x42e10, 32 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
short screen_point_get_y(ListNode *self)

{
  return ((unsigned short *)self)[1];
}

/** @brief Returns the x of a screen point.
 *  @relates Menu
 *  @note DOS VA 0x42e30, 31 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
short screen_point_get_x(ListNode *self)

{
  return *(short *)self;
}

/** @brief Destructor of a screen point: does nothing and returns it.
 *  @note DOS VA 0x42e50, 28 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int screen_point_destructor(void *self,int flags)

{
  return (int)self;
}

/** @brief Constructor of a screen point: (0,0).
 *  @note DOS VA 0x42e6c, 45 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
ushort * screen_point_init(ushort *self)

{
  *self = 0;
  self[1] = 0;
  return self;
}

/** @brief Returns the sprite's y on the screen.
 *  @note DOS VA 0x42e9c, 34 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::get_sprite_y()

{
  return this->y;
}

/** @brief Returns the sprite's x on the screen.
 *  @note DOS VA 0x42ec0, 34 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::get_sprite_x()

{
  return this->x;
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

  crt_wcpp_2_mod_register(&g_phasanim_static_obj);
  a = astromap_pos_construct((AstroPos *)&g_astro_selected_pos);
  made_a = a;
  g_static_init_stage = 1;
  b = astromap_pos_construct((AstroPos *)&g_astro_skip_pos);
  made_b = b;
  g_static_init_stage = 2;
  c = (void *)astro_coord_pair_init_defaults((int)&g_static_coord_pair);
  made_c = c;
  g_static_init_stage = 3;
  encountr_globe_params_init(&g_globe_gen_params);
}
