/** @file phasanim.cpp */


#include "exit_codes.h"
#include "colors.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "astro.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "encountr.h"
#include "lowlevel.h"
#include "phasanim.h"
#include "sttng.h"
#include "tricord.h"
#include "util.h"
#include "draft_compat.h"
#include "screen_point.h"
#include "newwins.h"
#include "resmgr.h"
#include "globe.h"
#include "phaser_beam.h"
/** The flicker of a beam: three strokes or one, each time with every fourth piece of the jagged line lit. */
enum BeamPulse { PULSE_WIDE_A, PULSE_THIN_A, PULSE_WIDE_B, PULSE_THIN_B, PULSE_COUNT };
#define PULSE_CYCLES 4                   /**< the whole flicker runs this many times */
#define FLASH_HALF_WIDTH 56              /**< the beam's window reaches at least this far around its start */
#define FLASH_HALF_HEIGHT 48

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
AstroBox *astro_box_ctor(AstroBox *box);   /* DOS 0x51f64: the constructor of AstroBox, called by address below */
extern AstroBox g_selected;  /**< DOS 0x2102f0 */

/** Second global astromap_pos built by phasanim_static_init. [inf] (DOS 0x210310) */
extern AstroBox g_astro_skip_place;  /**< DOS 0x210310 */

/** Global coordinate pair (astro_coord_pair_init_defaults) built by phasanim_static_init. [inf] (DOS 0x210338) */
AstroPlace *astro_place_ctor(AstroPlace *place);   /* DOS 0x509c8: the constructor of AstroPlace, called by address below */
extern AstroPlace g_static_coord_pair;  /**< DOS 0x210338 */


/** @brief Opens a child window over the area the phaser beam can cover (both ends, and at least 0x38 x 0x30 pixels around its start) and hooks its redraw.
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
  min_x = origin_x - FLASH_HALF_WIDTH;
  max_x = origin_x + FLASH_HALF_WIDTH;
  min_y = origin_y - FLASH_HALF_HEIGHT;
  max_y = origin_y + FLASH_HALF_HEIGHT;
  if (left > min_x)
    left = min_x;
  if (right < max_x)
    right = max_x;
  if (top > min_y)
    top = min_y;
  if (bottom < max_y)
    bottom = max_y;
  window = new("..\\movement\\phasanim.cpp",0x1b8) NewwinsWindow(&g_main_window,left - 1,top - 1,right + 1,bottom + 1,1);
  ADD_HANDLER(window, item, WIN_DRAW, 0, tricord_draw_phaser_beam);
  return window;
}

/** @brief Constructor of the phaser beam: constructs its two end points and clears the loaded, active and skip flags.
 *  @note [asm] DOS VA 0x41eb9, 91 bytes. */
PhaserBeam::PhaserBeam()
{
  this->image_initialized = 0;
  this->active = 0;
  this->skip_next_draw = 0;
}

/** @brief Loads the impact images from phaser.anm, once.
 *  @note [asm] DOS VA 0x41f14, 266 bytes (PhaserAnimCl::Initialize). */
void PhaserBeam::load_impact_images()
{
  MrgFile *images;
  short i;

  if (this->image_initialized) {
    return;
  }
  images = new("..\\movement\\phasanim.cpp",0x1d9) MrgFile("phaser.anm");
  this->impact_image_count = images->count();
  this->impact_images = (void **)util_alloc_zeroed_array(size_t(this->impact_image_count * sizeof(void *)),"..\\movement\\phasanim.cpp",0x1dd);
  if (this->impact_images == 0) {
    sttng_fatal_error(EXIT_OUT_OF_MEMORY,"PhaserAnimCl::Initialize() - blast_bm_table",config_error_exit_code());
  }
  for (i = 0; i < this->impact_image_count; i++) {
    this->impact_images[i] = images->entry(i);
  }
  this->image_initialized = 1;
}

/** @brief Aims the phaser beam: stores both ends, the dirty rectangle, the side-line offset and the sample points along the line, and starts it.
 *  @note [asm] DOS VA 0x4201e, 907 bytes (PhaserAnimCl). */
void PhaserBeam::start(ScreenPoint *from,ScreenPoint *to)
{
  this->clipping_bounds.left = 0;
  this->clipping_bounds.top = 0;
  this->clipping_bounds.right = g_screen_width - 1;
  this->clipping_bounds.bottom = g_screen_height - 1;
  screen_set_clip(&this->clipping_bounds);
  {
    this->source = *from;
    this->target = *to;
    this->start_x = this->source.get_x();
    short i;

    {
      short length;

      this->start_y = this->source.get_y();
      this->end_x = this->target.get_x();
      this->end_y = this->target.get_y();
      if (this->start_x < this->end_x) {
        length = this->end_x - this->start_x;
        this->dirty_left = this->start_x;
        this->dirty_right = this->end_x;
      }
      else {
        length = this->start_x - this->end_x;
        this->dirty_left = this->end_x;
        this->dirty_right = this->start_x;
      }
      if (this->start_y < this->end_y) {
        length += this->end_y - this->start_y;
        this->dirty_top = this->start_y;
        this->dirty_bottom = this->end_y;
      }
      else {
        length += this->start_y - this->end_y;
        this->dirty_top = this->end_y;
        this->dirty_bottom = this->start_y;
      }
      this->dirty_width = this->dirty_right - this->dirty_left;
      this->dirty_height = this->dirty_bottom - this->dirty_top;
      if (this->dirty_width > this->dirty_height) {
        this->offset_x = 0;
        this->offset_y = 1;
      }
      else {
        this->offset_x = 1;
        this->offset_y = 0;
      }
      if (length > 480) {
        this->sample_count = 64;
      }
      else if (length > 240) {
        this->sample_count = 32;
      }
      else if (length > 120) {
        this->sample_count = 16;
      }
      else {
        this->sample_count = 8;
      }
      this->samples = new("..\\movement\\phasanim.cpp",0x235) ScreenPoint[this->sample_count + 1];
      for (i = 0; i <= this->sample_count; i++) {
        this->samples[i].set_x(this->start_x + i * (this->end_x - this->start_x) / this->sample_count);
        this->samples[i].set_y(this->start_y + i * (this->end_y - this->start_y) / this->sample_count);
      }
      this->pulse = 0;
      this->cycle = 0;
      this->start_tick = g_game_clock;
      this->active = 1;
    }
  }
}

/** Draw one phaser pulse and advance its four-step beam and impact animation.
 *  @note DOS VA 0x423a9, 2366 bytes. */
void PhaserBeam::draw(char defer_next_draw)
{
  short impact_frame;
  int segment;

  if (this->active) {
    if (this->skip_next_draw) {
      this->skip_next_draw = 0;
    }
    else {
      screen_set_clip(&this->clipping_bounds);
      /* Alternate solid beam strokes and offset highlights every pulse. */
      switch (this->pulse) {
        case PULSE_WIDE_A:
          screen_draw_line(
          this->start_x - this->offset_x, - this->offset_y + this->start_y,
          this->end_x - this->offset_x, this->end_y - this->offset_y, COLOR_RED_6);
          screen_draw_line(
          this->start_x, this->start_y,
          this->end_x, this->end_y, COLOR_FIRE_5);
          screen_draw_line(
          this->start_x + this->offset_x, this->start_y + this->offset_y,
          this->end_x + this->offset_x, this->end_y + this->offset_y, COLOR_RED_6);
          for (segment = 0; (short)segment <= this->sample_count + -2; segment = segment + PULSE_COUNT) {
            screen_draw_line(
            this->samples[(short)segment].get_x() - this->offset_x, this->samples[(short)segment].get_y() - this->offset_y,
            this->samples[(short)segment + 1].get_x() - this->offset_x, this->samples[(short)segment + 1].get_y() - this->offset_y, COLOR_RED_7);
            screen_draw_line(
            this->samples[(short)segment].get_x(), this->samples[(short)segment].get_y(),
            this->samples[(short)segment + 1].get_x(), this->samples[(short)segment + 1].get_y(), COLOR_RED_5);
            screen_draw_line(this->samples[(short)segment].get_x() + this->offset_x,this->samples[(short)segment].get_y() + this->offset_y,this->samples[(short)segment + 1].get_x() + this->offset_x,this->samples[(short)segment + 1].get_y() + this->offset_y,COLOR_RED_7);
          }
          break;
        case PULSE_THIN_A:
          screen_draw_line(
          this->start_x, this->start_y,
          this->end_x, this->end_y, COLOR_FIRE_5);
          for (segment = 1; (short)segment <= this->sample_count + -2; segment = segment + PULSE_COUNT) {
            screen_draw_line(
            this->samples[(short)segment].get_x(), this->samples[(short)segment].get_y(),
            this->samples[(short)segment + 1].get_x(), this->samples[(short)segment + 1].get_y(), COLOR_RED_5);
          }
          break;
        case PULSE_WIDE_B:
          screen_draw_line(
          this->start_x - this->offset_x, - this->offset_y + this->start_y,
          this->end_x - this->offset_x, this->end_y - this->offset_y, COLOR_RED_6);
          screen_draw_line(
          this->start_x, this->start_y,
          this->end_x, this->end_y, COLOR_FIRE_5);
          screen_draw_line(
          this->start_x + this->offset_x, this->start_y + this->offset_y,
          this->end_x + this->offset_x, this->end_y + this->offset_y, COLOR_RED_6);
          for (segment = 2; (short)segment <= this->sample_count + -2; segment = segment + PULSE_COUNT) {
            screen_draw_line(
            this->samples[(short)segment].get_x() - this->offset_x, this->samples[(short)segment].get_y() - this->offset_y,
            this->samples[(short)segment + 1].get_x() - this->offset_x, this->samples[(short)segment + 1].get_y() - this->offset_y, COLOR_RED_7);
            screen_draw_line(
            this->samples[(short)segment].get_x(), this->samples[(short)segment].get_y(),
            this->samples[(short)segment + 1].get_x(), this->samples[(short)segment + 1].get_y(), COLOR_RED_5);
            screen_draw_line(this->samples[(short)segment].get_x() + this->offset_x,this->samples[(short)segment].get_y() + this->offset_y,this->samples[(short)segment + 1].get_x() + this->offset_x,this->samples[(short)segment + 1].get_y() + this->offset_y,COLOR_RED_7);
          }
          break;
        case PULSE_THIN_B:
          screen_draw_line(
          this->start_x, this->start_y,
          this->end_x, this->end_y, COLOR_FIRE_5);
          for (segment = 3; (short)segment <= this->sample_count + -2; segment = segment + PULSE_COUNT) {
            screen_draw_line(
            this->samples[(short)segment].get_x(), this->samples[(short)segment].get_y(),
            this->samples[(short)segment + 1].get_x(), this->samples[(short)segment + 1].get_y(), COLOR_RED_5);
          }
          break;
      }
      /* Draw the impact sprite and mark both touched rectangles for refresh. */
      impact_frame = (this->cycle * PULSE_COUNT + this->pulse) * this->impact_image_count / (PULSE_COUNT * PULSE_CYCLES);
      cpputils_update_rect(0,0,g_screen_width - 1,g_screen_height - 1);
      screen_draw_scaled(this->start_x,this->start_y,this->impact_images[impact_frame], this->impact_blend,0x80, -0x38, -0x30);
      screen_mark_dirty (this->start_x + -FLASH_HALF_WIDTH,this->start_y + -FLASH_HALF_HEIGHT,this->start_x + FLASH_HALF_WIDTH, this->start_y + FLASH_HALF_HEIGHT);
      screen_mark_dirty(this->dirty_left,this->dirty_top,this->dirty_right,this->dirty_bottom);
      if (defer_next_draw) {
        this->skip_next_draw = 1;
      }
      ++this->pulse;
      if (this->pulse >= PULSE_COUNT) {
        this->pulse = 0;
        ++this->cycle;
      }
      if (this->cycle >= PULSE_CYCLES) {
        this->active = 0;
        util_free(this->samples);
      }
    }
  }
  return;
}


/** @brief Destructor of the phaser beam: destroys its two end points.
 *  @note [asm] DOS VA 0x42d34, 74 bytes. */
PhaserBeam::~PhaserBeam()
{
}

/** @brief Returns the number of entries of an .MRG archive.
 *  @note DOS VA 0x42d80, 32 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
short MrgFile::count()

{
  return this->entry_count;
}

/** @brief Copies a screen point.
 *  @note DOS VA 0x42da0, 54 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
ScreenPoint &ScreenPoint::operator=(const ScreenPoint &source)
{
  this->x = source.x;
  this->y = source.y;
  return *this;
}

/** @brief Sets the y of a screen point.
 *  @note DOS VA 0x42dd8, 27 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void ScreenPoint::set_y(short value)
{
  this->y = value;
  return;
}

/** @brief Sets the x of a screen point.
 *  @note DOS VA 0x42df4, 26 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void ScreenPoint::set_x(short value)
{
  this->x = value;
  return;
}

/** @brief Returns the y of a screen point.
 *  @relates Menu
 *  @note DOS VA 0x42e10, 32 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
short ScreenPoint::get_y()
{
  return this->y;
}

/** @brief Returns the x of a screen point.
 *  @relates Menu
 *  @note DOS VA 0x42e30, 31 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
short ScreenPoint::get_x()
{
  return this->x;
}

/* The compiler puts the inline destructor ~ScreenPoint (0x42e50), defined in screen_point.h, here. */

/** @brief Constructor of a screen point: (0,0).
 *  @note DOS VA 0x42e6c, 45 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
ScreenPoint::ScreenPoint()
{
  this->x = 0;
  this->y = 0;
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
  a = astro_box_ctor(&g_selected);
  made_a = a;
  g_static_init_stage = 1;
  b = astro_box_ctor(&g_astro_skip_place);
  made_b = b;
  g_static_init_stage = 2;
  c = astro_place_ctor(&g_static_coord_pair);
  made_c = c;
  g_static_init_stage = 3;
  encountr_globe_params_init(&g_globe_gen_params);
}
