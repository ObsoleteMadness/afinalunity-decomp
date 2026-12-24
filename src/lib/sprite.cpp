/** @file sprite.cpp
 *  @brief Hand-merged sprite routines.
 */


#include "fatal.h"
#include "colors.h"
#include "codes.h"
#include "clock.h"
#include "regions.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "classes.h"
#include "object.h"
#include "newwins.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "awaycurs.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "fvfaudio.h"
#include "lowlevel.h"
#include "resmgr.h"
#include "sounds.h"
#include "sprite.h"
#include "sttng.h"
#include "trace.h"
#include "util.h"
#include "draft_compat.h"
#include "screen_size.h"
#define FAR_SPEED 8                      /**< divisors of a walker's step */
#define NEAR_SPEED 10
#define SPRITE_ANIMATIONS_AT 12          /**< a sprite file: where the table of animations starts; its offsets count from the file's start */
#define BLOCK_HEADER 8                   /**< a block's kind and length come before its data */
#define PICTURE_HEADER 4                 /**< a picture's width and height */
#define BIG_PICTURE 0x10000              /**< larger ones are not kept between frames */
#define FAR_SCALE 150                    /**< a walker smaller than this moves more slowly */
#define IMAGE_BY_LINES 0xd              /**< first byte of an image that is packed line by line [inf] */
#define SHIFT_KEYS 3                    /**< of the BIOS shift state: either shift key, which makes walkers hurry */
#define LONGEST_HURRY 0x40              /**< updates that the shift key can skip in a row */
#define WALK_DIRECTIONS 12
#define SCREEN_CENTRE 320
#define FULL_SCALE 256
/* Two more modes of sprite_update_all. */
#define SPRITES_RUN_UNHURRIED 5         /**< run them; the shift key does nothing */
#define SPRITES_RUN_AWAY 6              /**< run them on an away screen: walkers set off action squares */

/** SETF and UNSE: this number stands for the window flag 0x200 (not drawn); 0 to 31 are bits of script_flags. */
#define SPRITE_FLAG_HIDDEN 0x20
#define SPRITE_FLAG_LAST 0x21

/** Copies two neighbouring shorts (x and y, or width and height) in one move, as the original does. */
#define COPY_PAIR(to, from) (*(long *)&(to) = *(long *)&(from))
/** Copies four neighbouring shorts: x, y, width and height. */
#define COPY_BOX(to, from) (*(WindowRect *)&(to) = *(WindowRect *)&(from))
class NewwinsWindow;

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Non-zero when sprite scripts may run (tested in sprite_run_script). [inf] (DOS 0x189538) */
extern Sprite *g_admin_sprite;  /**< DOS 0x189538 */

void sprite_free_sounds(void);
void sprite_debug_stub_a(void);
void sprite_debug_stub_b(void);


extern int *g_sprite_lst;                  /**< DOS 0x20fa04 the file SPRITE.LST: the count, then the names */
extern int g_sprite_name_count;            /**< DOS 0x20fa08 */
extern char **g_sprite_name_table;         /**< DOS 0x20fa0c */
extern Sprite *g_sprite_head;              /**< DOS 0x20fa18 all sprites */
extern int g_sprite_update_deferred;       /**< DOS 0x20fa14 set when a sprite is destroyed: sprite_update_all starts again */
extern char g_sprite_path_buf[20];         /**< DOS 0x20f9e8 the file name made by sprite_file_name */
extern int g_sprite_update_busy;           /**< DOS 0x20f9fc */
extern int g_sprite_update_depth;          /**< DOS 0x20fa00 updates since a shift key went down, at most 0x40 */

/** A block of a sprite's script: a four-letter name, the length of the whole block, and its data. */
struct SpriteBlock {
  long type;
  int length;
  long data[4];
};


/** @brief Loads SPRITE.LST, the names of the sprite files by number.
 *  @note [asm] DOS VA 0x23bcc, 211 bytes. */
void sprite_load_names(void)
{
  char *name;
  int i;

  g_sprite_lst = (int *)resmgr_load("SPRITE.LST",resource_size_unused());
  name = (char *)g_sprite_lst;
  g_sprite_name_count = FILE_32(*g_sprite_lst);
  name += sizeof(int);
  g_sprite_name_table = (char **)mem_alloc(g_sprite_name_count * sizeof(char *),"SprName","..\\lib\\sprite.cpp",0x3d);
  if (g_sprite_name_table == 0) {
    sttng_fatal_error(EXIT_OUT_OF_MEMORY,"SpriteFileName",g_sprite_name_count << 2);
  }
  for (i = 0; i < g_sprite_name_count; ++i) {
    g_sprite_name_table[i] = name;
    name += strlen(g_sprite_name_table[i]);
    ++name;
  }
}

/** @brief Frees the names of the sprite files.
 *  @note DOS VA 0x23c9f, 71 bytes. */
void sprite_free_names(void)
{
  if (g_sprite_name_table != 0) {
    mem_free(g_sprite_name_table,"..\\lib\\sprite.cpp",0x4f);
  }
  if (g_sprite_lst != 0) {
    resmgr_free(g_sprite_lst);
  }
}

/** Reads the head of a .SPR file: its mark, the list of animations when it has one, and where the script starts. */
#define READ_SPRITE_HEADER(data) \
  if (FILE_32(*data) != 'SPRT') { \
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code()); \
  } \
  *data++; \
  data += 2; \
  this->animations = 0; \
  this->animation_count = 0; \
  if (FILE_32(*data) == 'LIST') { \
    data += 2; \
    this->animation_count = FILE_32(*data++); \
    this->animations = data; \
    this->cursor = (char *)(data + this->animation_count); \
  } \
  else { \
    this->cursor = (char *)data; \
  }

/** @brief Sets up a sprite, puts it on the list, and with a file runs its script to the first stop.
 *  @param file  the name of the .SPR file, 0 for a sprite that is given its data later
 *  @note [asm] DOS VA 0x23ce6, 645 bytes. */
Sprite::Sprite(char *file, int saves_background)
    : NewwinsWindow(&g_main_window,0,0,0,0,saves_background)
{
  Sprite *next;
  next = g_sprite_head;
  g_sprite_head = this;
  this->next_sprite = next;
  this->state = SPRITE_SHOWN;
  this->x = SCREEN_CENTRE_X;
  this->y = SCREEN_CENTRE_Y;
  this->offset_x = 0;
  this->offset_y = 0;
  this->mouth_x = 0;
  this->mouth_y = 0;
  this->script_flags = 0;
  this->set_layer(0);
  this->object = 0;
  this->scale = 0;
  this->sound = 0;
  this->path = 0;
  this->image = 0;
  this->mark_image = 0;
  this->cache = 0;
  this->cached_image = 0;
  if (file != 0) {
    int size;
    this->file = (char *)resmgr_load(file,&size);
    if (this->file == 0) {
    }
    this->file_end = this->file + size;
    int *data = (int *)this->file;
    READ_SPRITE_HEADER(data);
    char *start = this->cursor;
    this->run_script();
    this->cursor = start;
    this->state = SPRITE_SHOWN;
  }
  else {
    this->state |= SPRITE_NO_FILE;
  }
  this->image = 0;
  this->animation = -1;
  this->wake_time = g_game_clock;
  this->frame = 0;
  this->width = 0;
  this->height = 0;
  WinHandler handler;
  ADD_HANDLER(this, handler, WIN_DRAW, this, sprite_draw);
}

/** @brief Gives a sprite the data of a .SPR file in memory.
 *  @note DOS VA 0x23f6b, 186 bytes. */
void Sprite::set_file(char *file)
{
  int *data;

  this->file = file;
  data = (int *)this->file;
  READ_SPRITE_HEADER(data);
}

/** @brief Gives a sprite the file, animations and place in the script of another.
 *  @note DOS VA 0x24025, 107 bytes. */
void Sprite::share_file(Sprite *other)
{
  this->file = other->file;
  this->file_end = other->file_end;
  this->animations = other->animations;
  this->animation_count = other->animation_count;
  this->animation = other->animation;
  this->cursor = other->cursor;
}

/** @brief Hides a sprite and stops its sound.
 *  @note Mac TrekGame.ppc: 0x193aa8. DOS VA 0x24090, 98 bytes. */
void Sprite::hide_sprite()
{
  this->state &= ~SPRITE_SHOWN;
  this->mark_overlapped(WIN_REDRAW,&this->rect,1);
  this->flags |= WIN_RESTORE | WIN_FREE_SAVED | WIN_HIDDEN;
  if (this->sound != 0) {
    sound_stop(this->sound);
  }
  this->animation = -1;
}

/** @brief Destroys a sprite: takes it off the list, frees its path, sound, file and cache.
 *  @note [asm] DOS VA 0x240f2, 300 bytes. */
Sprite::~Sprite()
{
  int found;
  Sprite **link;

  found = 0;
  this->free_path();
  g_sprite_update_deferred = 1;
  for (link = &g_sprite_head; *link != 0; link = &(*link)->next_sprite) {
    if (*link == this) {
      found = 1;
      *link = (*link)->next_sprite;
      break;
    }
  }
  if (found == 0) {
    FATAL_ERROR("Couldn\'t find sprite to destroy", "..\\lib\\sprite.cpp", 0xec);
  }
  if (this->sound != 0) {
    sound_free_sample(this->sound);
  }
  if ((this->state & SPRITE_NO_FILE) == 0) {
    resmgr_free(this->file);
  }
  if (this->cache != 0) {
    mem_free(this->cache,"..\\lib\\sprite.cpp",0xf6);
  }
}

/** @brief Puts a sprite with its feet at (x, y), in the middle of the screen when either is not positive.
 *  @note [asm] DOS VA 0x2421e, 628 bytes. */
void Sprite::place_at(int x,int y,int)
{
  if (x <= 0 || y <= 0) {
    x = SCREEN_CENTRE_X;
    y = SCREEN_CENTRE_Y;
  }
  if (this->state & SPRITE_SPEAKING) {
    this->speech_x = x + SPRITE_SCALE(this, this->offset_x);
    this->speech_y = y + SPRITE_SCALE(this, this->offset_y);
  }
  else {
    this->x = x + SPRITE_SCALE(this, this->offset_x);
    this->y = y + SPRITE_SCALE(this, this->offset_y);
  }
  if (this->state & SPRITE_IS_SCALED) {
    this->width = SPRITE_SCALE(this, this->image_width);
    this->height = SPRITE_SCALE(this, this->image_height);
    this->set_layer(-(this->y + this->offset_y));
  }
  this->inner.left = this->x - this->width / 2;
  this->inner.top = this->y - this->height;
  this->inner.right = this->inner.left + this->width - 1;
  this->inner.bottom = this->y - 1;
  this->rect = this->inner;
  this->flags |= WIN_MOVED;
}

/** @brief Starts another animation of a sprite, unless it is already running.
 *  @note [asm] DOS VA 0x24492, 695 bytes. */
void Sprite::set_animation(int animation)
{
  this->frame = 0;
  if (animation >= 0 && animation < this->animation_count && this->animations[animation] != 0) {
    if (this->animation != animation) {
      this->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
      if (this->state & SPRITE_SPEAKING) {
        this->speech_x -= SPRITE_SCALE(this, this->offset_x);
        this->speech_y -= SPRITE_SCALE(this, this->offset_y);
        this->x -= SPRITE_SCALE(this, this->mark_offset_x);
        this->y -= SPRITE_SCALE(this, this->mark_offset_y);
      }
      else {
        this->x -= SPRITE_SCALE(this, this->offset_x);
        this->y -= SPRITE_SCALE(this, this->offset_y);
      }
      this->offset_x = 0;
      this->offset_y = 0;
      if (this->state & SPRITE_SHOWN) {
        this->flags |= WIN_MOVED;
      }
      this->animation = animation;
      this->cursor = (char *)this->animations - SPRITE_ANIMATIONS_AT + FILE_32(this->animations[animation]);
      this->update_object();
    }
  }
}

/** @brief Sets the scale of a sprite in 256ths; anything not between 1 and 255 is full size.
 *  @note [asm] DOS VA 0x24749, 192 bytes. */
void Sprite::set_scale(int scale)
{
  if (scale > 0 && scale < FULL_SCALE) {
    this->scale = scale;
    this->state |= SPRITE_IS_SCALED;
  }
  else {
    this->state &= ~SPRITE_IS_SCALED;
  }
  this->width = SPRITE_SCALE(this, this->image_width);
  this->height = SPRITE_SCALE(this, this->image_height);
}

/** @brief Copies what a sprite looks like to a picture, by drawing it on an empty rectangle and restoring the screen.
 *  @param picture  short width, height, then the pixels
 *  @param saved    set to the sprite's saved background
 *  @note [asm] DOS VA 0x24809, 684 bytes. */
void Sprite::grab_picture(short *picture,WindowBackingStore **saved)
{
  byte *pixels;
  int size;
  short *out;
  int width;
  int height;

  out = picture;
  out[0] = this->get_width();
  out[1] = this->get_height();
  if (this->saved == 0) {
    this->flags |= WIN_CAPTURE;
    newwins_run_window_events(&g_main_window,RUN_ONCE_NO_UPDATE);
  }
  *saved = this->saved;
  width = this->saved->width - 1;
  height = this->saved->height - 1;
  if (width <= 0) {
    width = 1;
  }
  if (height <= 0) {
    height = 1;
  }
  cpputils_fill_rect(this->saved->left,this->saved->top,this->saved->left + width,this->saved->top + height,TRANSPARENT_COLOR);
  if ((this->state & SPRITE_FIXED_IMAGE) == 0) {
    if (this->state & SPRITE_IS_SCALED) {
      size = this->image_width * this->image_height + PICTURE_HEADER;
      pixels = (byte *)mem_alloc(size + 0x10,"getpic","..\\lib\\sprite.cpp",0x16a);
      image_unpack(this->image_width,this->image_height,this->state & SPRITE_SPEAKING ? this->mark_image : this->image,pixels);
      screen_draw_scaled(this->saved->left,this->saved->top,pixels,size,this->scale,0,0);
      mem_free(pixels,"..\\lib\\sprite.cpp",0x177);
    }
    else {
      screen_draw_packed(this->saved->left,this->saved->top,this->saved->width,this->saved->height,
                     this->state & SPRITE_SPEAKING ? this->mark_image : this->image);
    }
    screen_grab_rect(this->saved->left,this->saved->top,this->width,this->height,picture + 2,0);
  }
  screen_draw_image(this->saved->left,this->saved->top,&this->saved->width);
  this->flags |= WIN_REDRAW | WIN_RESTORE;
}

/** @brief Has a sprite show a given image (short width, height, then pixels) instead of its animation; 0 to go back to that.
 *  @note DOS VA 0x24ab5, 189 bytes. */
void Sprite::set_image(short *image)
{
  int animation;
  short *size;

  if (image != 0) {
    size = image;
    this->image = (byte *)image;
    this->width = size[0];
    this->height = size[1];
    COPY_PAIR(this->image_width, this->width);
    this->state |= SPRITE_FIXED_IMAGE | SPRITE_STOPPED;
  }
  else {
    this->image = 0;
    this->width = 0;
    this->height = 0;
    this->image_width = 0;
    this->image_height = 0;
    this->state &= ~(SPRITE_FIXED_IMAGE | SPRITE_STOPPED | SPRITE_WAITING);
    animation = this->animation;
    this->animation = -1;
    this->set_animation(animation);
  }
  this->flags |= WIN_REDRAW | WIN_RESTORE;
}

/** @brief Has a sprite walk along the given points, from its place to the first.
 *  @param perspective  nonzero: take the scale at each point from the screen's regions
 *  @note [asm] DOS VA 0x24b72, 546 bytes. */
void Sprite::set_path(int count,SpriteWaypoint *points,int perspective)
{
  int i;
  SpritePath *path;

  if (this->path != 0) {
    util_free(this->path->waypoints);
    util_free(this->path);
  }
  this->path = (SpritePath *)util_alloc_zeroed(sizeof(SpritePath),"..\\lib\\sprite.cpp",0x1ae);
  path = this->path;
  path->x = this->x - SPRITE_SCALE(this, this->offset_x);
  path->y = this->y - SPRITE_SCALE(this, this->offset_y);
  path->waypoints = (SpriteWaypoint *)util_alloc_zeroed_array(size_t(count * sizeof(SpriteWaypoint)),"..\\lib\\sprite.cpp",0x1b3);
  memcpy(path->waypoints,points,count * sizeof(SpriteWaypoint));
  path->next_waypoint = 1;
  path->waypoint_count = count;
  path->waypoints[0].x = path->x;
  path->waypoints[0].y = path->y;
  if (perspective != 0) {
    for (i = 0; i < count; ++i) {
      if (i != 0) {
        int scale;
        awaycurs_depth_scale_at(REGION_NEAREST,path->waypoints[i].x,path->waypoints[i].y,0,&scale);
        path->waypoints[i].scale = (byte)scale;
      }
      else {
        path->waypoints[i].scale = this->scale;
      }
    }
  }
  this->set_animation(path->animation_group * ANIMATION_GROUP + path->waypoints[1].direction);
}

/** @brief Ends a sprite's walk.
 *  @note DOS 0x24d94 [asm], Mac 0x19450c [dec]. */
void Sprite::free_path()
{
  if (this->path != 0) {
    util_free(this->path->waypoints);
    util_free(this->path);
    this->path = 0;
  }
}

/** @brief Sets the function that is called when a sprite has walked its path.
 *  @note DOS VA 0x24de3, 47 bytes. */
void Sprite::set_path_callback(int data,void (*on_complete)(Object *))
{
  this->path->on_complete = on_complete;
  this->path->callback_data = data;
}

/** @brief The file name of sprite number id: its name of SPRITE.LST and .SPR, .SPC (kind 1) or .SPT (kind 2).
 *  @note [asm] DOS VA 0x24e12, 194 bytes. */
char *SpriteTable::file_name(int id,unsigned kind)
{
  char *space;

  strcpy(g_sprite_path_buf,g_sprite_name_table[id]);
  space = crt_strchr(g_sprite_path_buf,' ');
  if (space != 0) {
    *space = 0;
  }
  switch (kind) {
  case SPRITE_FILE_SPR:
    strcat(g_sprite_path_buf,".SPR");
    break;
  case SPRITE_FILE_SPC:
    strcat(g_sprite_path_buf,".SPC");
    break;
  case SPRITE_FILE_SPT:
    strcat(g_sprite_path_buf,".SPT");
    break;
  }
  return g_sprite_path_buf;
}

/** @brief Frees the sounds of all sprites.
 *  @note DOS VA 0x24ed4, 91 bytes. */
void sprite_free_sounds(void)
{
  Sprite *sprite;

  for (sprite = g_sprite_head; sprite != 0; sprite = sprite->next_sprite) {
    if (sprite->sound != 0) {
      sound_free_sample(sprite->sound);
      sprite->sound = 0;
    }
  }
}

/** @brief Gives the object of a sprite its position and size.
 *  @note DOS VA 0x24f2f, 250 bytes. */
void Sprite::update_object()
{
  Object *object;

  object = this->object;
  if (object != 0) {
    object->x = this->x - SPRITE_SCALE(this, this->offset_x);
    object->y = this->y - SPRITE_SCALE(this, this->offset_y);
    if (object->universe.x == -1) {
      if (object->width != -1) {
        object->width = this->width;
      }
      if (object->height != -1) {
        object->height = this->height;
      }
    }
  }
}

/** @brief Runs a sprite's script from its cursor until a block stops it.
 *  @details A block is a four-letter name, a length and data (see AFU/Sprite.py).  EXIT and PAUS stop the sprite; TIME and RAND wait;
 *  COMP and SCOM show an image, the latter over the frame kept by MARK while the sprite speaks; POSN, RPOS and MOVE place it; JUMP
 *  goes to another animation and LIST has their offsets; DIGI, SNDF, PLAY, SNDW and SILE handle its sound; RGBP sets the palette;
 *  SETF and UNSE change script_flags, STAT, MASK and BSON how the background is kept, OBJS and SETI the object.
 *  @note DOS VA 0x25029 [asm], 4470 bytes (Ghidra split its switch cases into sprite_25105..sprite_26198). */
void Sprite::run_script()
{
  SpritePath *path;
  SpriteBlock *block;
  int length;
  char *cursor;

  path = this->path;
  cursor = this->cursor;
  while (1) {
    if (path != 0) {
      path->x = this->x - SPRITE_SCALE(this, this->offset_x);
      path->y = this->y - SPRITE_SCALE(this, this->offset_y);
    }
    block = (SpriteBlock *)cursor;
    length = FILE_32(block->length);
    switch (FILE_32(block->type)) {
    case 'EXIT':
    case 'PAUS':
      this->state |= SPRITE_STOPPED;
      this->cursor = cursor;
      return;
    case 'TIME':
      this->wake_time = (FILE_32(block->data[0]) >> 4) + g_game_clock;
      this->state |= SPRITE_WAITING;
      cursor += length;
      this->cursor = cursor;
      return;
    case 'OBJS':
      {
        Object *object = this->object;
        if (object != 0) {
          object->state = FILE_32(block->data[0]);
        }
      }
      cursor += length;
      this->cursor = cursor;
      return;
    case 'SETI':
      {
        Object *object = this->object;
        if (object != 0) {
          object->anim = *(signed char *)block->data;
        }
      }
      cursor += length;
      this->cursor = cursor;
      return;
    case 'UNSE':
      if (FILE_32(block->data[0]) > SPRITE_FLAG_LAST) {
        FATAL_ERROR("BAD UNSETF in sprite\n", "..\\lib\\sprite.cpp", 0x281);
      }
      else {
        switch (FILE_32(block->data[0])) {
        case SPRITE_FLAG_HIDDEN:
          this->flags &= ~WIN_HIDDEN;
          break;
        default:
          this->script_flags &= ~(1 << FILE_32(block->data[0]));
          break;
        }
      }
      cursor += length;
      break;
    case 'SETF':
      if (FILE_32(block->data[0]) > SPRITE_FLAG_LAST) {
        FATAL_ERROR("BAD UNSETF in sprite\n", "..\\lib\\sprite.cpp", 0x295);
      }
      else {
        switch (FILE_32(block->data[0])) {
        case SPRITE_FLAG_HIDDEN:
          this->flags |= WIN_HIDDEN;
          break;
        default:
          this->script_flags |= 1 << FILE_32(block->data[0]);
          break;
        }
      }
      cursor += length;
      break;
    case 'MPOS':
      this->mouth_x = FILE_32(block->data[0]);
      this->mouth_y = FILE_32(block->data[1]);
      cursor += length;
      break;
    case 'RAND':
      this->wake_time = FILE_32(block->data[1]) >> 4;
      this->wake_time += (crt_rand() >> 4) % (FILE_32(block->data[0]) >> 4) + g_game_clock;
      this->state |= SPRITE_WAITING;
      cursor += length;
      this->cursor = cursor;
      return;
    case 'STAT':
      this->flags &= ~WIN_SAVES_BACKGROUND;
      cursor += length;
      this->cursor = cursor;
      break;
    case 'MASK':
      this->flags |= WIN_MASKED;
      this->flags &= ~WIN_SAVES_BACKGROUND;
      cursor += length;
      this->cursor = cursor;
      break;
    case 'BSON':
      this->flags |= WIN_SAVES_BACKGROUND;
      this->flags &= ~WIN_MASKED;
      cursor += length;
      this->cursor = cursor;
      break;
    case 'SCOM':
      if (this->mark_image != 0) {
        this->speech_width = FILE_32(block->data[0]);
        this->speech_height = FILE_32(block->data[1]);
        if ((this->state & SPRITE_SPEAKING) == 0) {
          COPY_PAIR(this->speech_x, this->x);
        }
        COPY_BOX(this->x, this->mark_x);
        this->x += SPRITE_SCALE(this, this->mark_offset_x);
        this->y += SPRITE_SCALE(this, this->mark_offset_y);
        COPY_PAIR(this->image_width, this->mark_image_width);
        if (this->state & SPRITE_IS_SCALED) {
          this->width = SPRITE_SCALE(this, this->image_width);
          this->height = SPRITE_SCALE(this, this->image_height);
        }
        else {
          this->width = this->image_width;
          this->height = this->image_height;
        }
        if (path != 0) {
          COPY_PAIR(path->width, this->width);
        }
        this->state |= SPRITE_SPEAKING;
        this->flags |= WIN_REDRAW;
        this->mark_overlapped(WIN_REDRAW,&this->rect,0);
        if (this->saved != 0) {
          if (this->saved->width != this->mark_image_width || this->saved->height != this->mark_image_height ||
              this->saved->left != this->mark_x || this->saved->top != this->mark_y) {
            this->flags |= WIN_RESTORE | WIN_CAPTURE;
          }
          else {
            this->state |= SPRITE_SPEECH_ONLY;
          }
        }
        else {
          this->state |= SPRITE_SPEECH_ONLY;
        }
        this->frame += 1;
        this->image = (byte *)&block->data[2];
        cursor += length;
        if (FILE_32(*(long *)cursor) == 'COMP' || FILE_32(*(long *)cursor) == 'SCOM') {
          this->wake_time = g_game_clock;
          this->state |= SPRITE_WAITING;
          this->cursor = cursor;
          return;
        }
      }
      else {
        cursor += length;
      }
      break;
    case 'COMP':
      this->state &= ~SPRITE_SPEAKING;
      this->image_width = FILE_32(block->data[0]);
      this->image_height = FILE_32(block->data[1]);
      if (this->state & SPRITE_IS_SCALED) {
        this->width = SPRITE_SCALE(this, this->image_width);
        this->height = SPRITE_SCALE(this, this->image_height);
      }
      else {
        this->width = this->image_width;
        this->height = this->image_height;
      }
      if (path != 0) {
        path->width = this->width;
        path->height = this->height;
      }
      if (this->saved != 0) {
        this->flags |= WIN_REDRAW;
        if (this->saved->width != this->width || this->saved->height != this->height || this->saved->left != this->x ||
            this->saved->top != this->y) {
          this->flags |= WIN_RESTORE | WIN_CAPTURE;
        }
      }
      else {
        this->flags |= WIN_REDRAW | WIN_CAPTURE;
      }
      this->frame += 1;
      this->image = (byte *)&block->data[2];
      cursor += length;
      this->update_object();
      if (FILE_32(*(long *)cursor) == 'COMP' || FILE_32(*(long *)cursor) == 'SCOM') {
        this->wake_time = g_game_clock;
        this->state |= SPRITE_WAITING;
        this->cursor = cursor;
        return;
      }
      break;
    case 'MARK':
      this->mark_image = this->image;
      COPY_BOX(this->mark_x, this->x);
      this->mark_x -= SPRITE_SCALE(this, this->offset_x);
      this->mark_y -= SPRITE_SCALE(this, this->offset_y);
      COPY_PAIR(this->mark_offset_x, this->offset_x);
      COPY_PAIR(this->mark_image_width, this->image_width);
      cursor += length;
      break;
    case 'JUMP':
      if (this->animations[FILE_32(block->data[0])] != 0) {
        cursor = (char *)this->animations - SPRITE_ANIMATIONS_AT + FILE_32(this->animations[FILE_32(block->data[0])]);
        this->animation = FILE_32(block->data[0]);
      }
      else {
        cursor += length;
      }
      if (this->state & SPRITE_SPEAKING) {
        this->speech_x -= SPRITE_SCALE(this, this->offset_x);
        this->speech_y -= SPRITE_SCALE(this, this->offset_y);
      }
      else {
        this->x -= SPRITE_SCALE(this, this->offset_x);
        this->y -= SPRITE_SCALE(this, this->offset_y);
      }
      if (this->offset_x || this->offset_y) {
        this->flags |= WIN_MOVED;
      }
      this->frame = 0;
      this->offset_x = 0;
      this->offset_y = 0;
      break;
    case 'DIGI':
      if (this->sound != 0) {
        sound_free_sample(this->sound);
      }
      if (g_admin_sprite == 0) {
        this->sound = sounds_play_sprite_sound((int *)(cursor + BLOCK_HEADER),length - BLOCK_HEADER,this->file_end != 0 ? this->file_end : (char *)"hack");
      }
      else {
        this->sound = 0;
      }
      cursor += length;
      break;
    case 'SNDF':
      if (this->sound != 0) {
        if (crt_strcmp((const char *)(&block->data[2]),sound_name(this->sound)) != 0) {
          sound_free_sample(this->sound);
          this->sound = 0;
        }
      }
      if (g_admin_sprite == 0) {
        if (this->sound == 0) {
          this->sound = sound_open_stream(0,(char *)&block->data[2],FILE_32(*&block->data[1]),0,(FILE_32(block->data[0]) * FULL_VOLUME) / 100);
        }
        else {
          sound_stop(this->sound);
          sound_play(this->sound,sound_get_volume());
        }
      }
      else {
        if (this->sound != 0) {
          sound_free_sample(this->sound);
        }
        this->sound = 0;
      }
      cursor += length;
      break;
    case 'PLAY':
      if (this->sound != 0) {
        sound_play(this->sound,sound_get_volume());
      }
      cursor += length;
      break;
    case 'SILE':
      if (this->sound != 0) {
        sound_free_sample(this->sound);
        this->sound = 0;
      }
      cursor += length;
      break;
    case 'RGBP':
      cpputils_set_palette(cursor + BLOCK_HEADER,PALETTE_COLORS,0,0);
      cursor += length;
      break;
    case 'SNDW':
      if (sound_is_playing(this->sound)) {
        this->wake_time = g_game_clock + SECOND_PART(16);
        this->state |= SPRITE_WAITING;
        return;
      }
      cursor += length;
      break;
    case 'LIST':
      this->animation_count = FILE_32(block->data[0]);
      this->animations = (int *)&block->data[1];
      this->animation = -1;
      this->frame = 0;
      this->cursor = (char *)block + this->animation_count * sizeof(int) + SPRITE_ANIMATIONS_AT;
      cursor += (this->animation_count + SPRITE_ANIMATIONS_AT / sizeof(int)) * sizeof(int);
      break;
    case 'POSN':
      if (this->state & SPRITE_SPEAKING) {
        if (this->speech_x != FILE_32(block->data[0]) || this->speech_y != FILE_32(block->data[1])) {
          this->flags |= WIN_MOVED;
        }
        this->speech_x = FILE_32(block->data[0]);
        this->speech_y = FILE_32(block->data[1]);
      }
      else {
        if (this->x != FILE_32(block->data[0]) || this->y != FILE_32(block->data[1])) {
          this->flags |= WIN_MOVED;
        }
        this->x = FILE_32(block->data[0]);
        this->y = FILE_32(block->data[1]);
      }
      cursor += length;
      break;
    case 'RPOS':
      this->offset_x = FILE_32(block->data[0]);
      this->offset_y = FILE_32(block->data[1]);
      if (this->state & SPRITE_SPEAKING) {
        this->speech_x += SPRITE_SCALE(this, this->offset_x);
        this->speech_y += SPRITE_SCALE(this, this->offset_y);
      }
      else {
        this->x += SPRITE_SCALE(this, this->offset_x);
        this->y += SPRITE_SCALE(this, this->offset_y);
      }
      this->flags |= WIN_MOVED;
      cursor += length;
      break;
    case 'MOVE':
      {
        int x = (FILE_32(block->data[0]) * this->scale + 0x80) / 0x100;
        int y = (FILE_32(block->data[1]) * this->scale + 0x80) / 0x100;
        if (this->state & SPRITE_SPEAKING) {
          this->speech_x = x;
          this->speech_y = y;
        }
        else {
          this->x = x;
          this->y = y;
        }
      }
      this->flags |= WIN_MOVED;
      cursor += length;
      break;
    default:
      cursor += length;
      break;
    }
  }
}

/** @brief Runs a sprite's script to the next stop.
 *  @note DOS VA 0x2619f, 29 bytes. */
void Sprite::step_script()
{
  this->run_script();
}

/** @brief Unpacks an image into the sprite's cache, unless it is there already or is packed in the way that is drawn directly.
 *  @param always  nonzero: also unpack those, and images over 64 KB
 *  @note [asm] DOS VA 0x261bc, 412 bytes. */
void Sprite::cache_image(byte *image,int always)
{
  SpriteCache *cache;
  signed char *type;
  int size;

  type = (signed char *)image;
  if (image != this->cached_image) {
    if (*type != IMAGE_BY_LINES) if (always == 0) {
      if (this->cache != 0) {
        mem_free(this->cache,"..\\lib\\sprite.cpp",0x3da);
      }
      this->cache = 0;
      this->cached_image = 0;
      return;
    }
    {
      size = this->image_width * this->image_height + 0xf;
      cache = this->cache;
      if (cache == 0 || cache->capacity < size) {
        if (size > BIG_PICTURE) if (always == 0) {
          if (cache != 0) {
            mem_free(cache,"..\\lib\\sprite.cpp",0x3e9);
            this->cache = 0;
            this->cached_image = 0;
          }
          return;
        }
        if (cache != 0) {
          mem_free(cache,"..\\lib\\sprite.cpp",0x3f1);
        }
        this->cache = (SpriteCache *)mem_alloc(size + 0x10,"cache","..\\lib\\sprite.cpp",0x3f3);
        cache = this->cache;
        cache->capacity = size;
      }
      cache->width = this->image_width;
      cache->height = this->image_height;
      image_unpack(this->image_width,this->image_height,image,&cache->width);
      this->cache = cache;
      this->cached_image = image;
    }
  }
}

/** @brief Draws a sprite: its image, scaled when it has to be, and the speech image over it.
 *  @note [asm] DOS VA 0x26358, 1074 bytes. */
int sprite_draw(NewwinsWindow *,WinHandler *handler)
{
  Sprite *sprite;
  int size;
  int left;
  int top;
  int width;
  int height;

  sprite = (Sprite *)handler->arg;
  if (sprite->flags & WIN_SAVES_BACKGROUND) {
    if (sprite->saved == 0) {
      return EVENT_PASS_ON;
    }
    left = sprite->saved->left;
    top = sprite->saved->top;
    width = sprite->saved->width;
    height = sprite->saved->height;
  }
  else {
    left = sprite->x - sprite->width / 2;
    top = sprite->y - sprite->height;
    width = sprite->width;
    height = sprite->height;
  }
  if (width == 0 || height == 0) {
    return EVENT_PASS_ON;
  }
  if ((sprite->state & SPRITE_SHOWN) && sprite->image != 0) {
    if (sprite->state & SPRITE_FIXED_IMAGE) {
      screen_draw_image_clipped(width / 2 + left,height / 2 + top,sprite->image);
    }
    else {
      if ((sprite->state & SPRITE_SPEAKING) == 0 || (sprite->state & SPRITE_SPEECH_ONLY) == 0) {
        if (sprite->state & SPRITE_IS_SCALED) {
          size = sprite->image_width * sprite->image_height + PICTURE_HEADER;
          if (size > PICTURE_HEADER + 4 /* more than a dot */) {
            sprite->cache_image(sprite->state & SPRITE_SPEAKING ? sprite->mark_image : sprite->image,1);
            screen_draw_scaled(left,top,&sprite->cache->width,size,sprite->scale,0,0);
          }
        }
        else {
          sprite->cache_image(sprite->state & SPRITE_SPEAKING ? sprite->mark_image : sprite->image,0);
          if (sprite->cache != 0) {
            screen_draw_transparent(left,top,&sprite->cache->width);
          }
          else {
            screen_draw_packed(left,top,width,height,sprite->state & SPRITE_SPEAKING ? sprite->mark_image : sprite->image);
          }
        }
      }
      if (sprite->state & SPRITE_SPEAKING) {
        byte *pixels;
        if (sprite->state & SPRITE_IS_SCALED) {
          size = sprite->image_width * sprite->image_height + PICTURE_HEADER;
          pixels = (byte *)mem_alloc(size + 0x10,"sprt","..\\lib\\sprite.cpp",0x445);
          image_unpack(sprite->speech_width,sprite->speech_height,sprite->image,pixels);
          int speech_width = SPRITE_SCALE(sprite, sprite->speech_width);
          int speech_height = SPRITE_SCALE(sprite, sprite->speech_height);
          if (speech_width > 2 && speech_height > 2) {
            screen_draw_scaled(sprite->speech_x - speech_width / 2,sprite->speech_y - speech_height,pixels,size,sprite->scale,0,0);
          }
          mem_free(pixels,"..\\lib\\sprite.cpp",0x456);
        }
        else {
          screen_draw_packed(sprite->speech_x - sprite->speech_width / 2,sprite->speech_y - sprite->speech_height,sprite->speech_width,
                         sprite->speech_height,sprite->image);
        }
        sprite->state &= ~SPRITE_SPEECH_ONLY;
      }
    }
  }
  return EVENT_PASS_ON;
}

/** @brief Advances active sprite animations and movement paths. */
void SpriteTable::update_all(int mode)
{
  Object *object_find_action_square(int region);
  Sprite *sprite;
  SpritePath *path;
  int previous_update;
  unsigned deferred_update;
  unsigned modifiers;
  int ignore_fast_forward;

  previous_update = g_sprite_update_busy;
  if (g_sprite_update_busy == 0) {
    g_sprite_update_deferred = 0;
    deferred_update = g_sprite_update_deferred;
    g_sprite_update_busy = 1;
  }
  modifiers = bios_kbd_access(2) & SHIFT_KEYS;
  if (mode == SPRITES_RUN_UNHURRIED) {
    modifiers = 0;
    mode = 1;
  }
  if (modifiers != 0) {
    g_sprite_update_depth = g_sprite_update_depth + 1;
    if (g_sprite_update_depth > LONGEST_HURRY) {
      g_sprite_update_depth = 0;
      modifiers = 0;
    }
  }
  else {
    g_sprite_update_depth = 0;
  }
  ignore_fast_forward = mode != 1 && mode != SPRITES_RUN_AWAY;
  sprite = g_sprite_head;
  while (sprite != 0) {
    path = sprite->path;
    if ((modifiers == 0 || path == 0) || ignore_fast_forward) {
      if ((sprite->state & SPRITE_STOPPED) == 0) if (sprite->state & SPRITE_SHOWN) {
        if (sprite->state & SPRITE_WAITING) {
          if (g_game_clock >= sprite->wake_time) {
            sprite->state &= ~SPRITE_WAITING;
            sprite->run_script();
          }
        }
        else {
          sprite->run_script();
        }
      }
    }
    else {
      sprite->run_script();
      sprite->flags |= WIN_REDRAW;
    }
    if ((path != 0 && (sprite->width && sprite->height)) &&
        (sprite->state & SPRITE_SHOWN)) {
      switch (mode) {
      case SPRITES_REST: {
        Object *object = sprite->object;
        if (object != 0 && (object->id < CREW_ID_LIMIT || (object->flags.packed & OBJ_STUNNED))) {
          sprite->set_animation(ANIM_STANDING);
        }
        break;
      }
      case SPRITES_HOLD:
        break;
      case SPRITES_FACE_PATH_IDLE:
        if (sprite->get_animation() >= WALK_DIRECTIONS) {
          sprite = sprite->next_sprite;
          continue;
        }
        // An idle sprite also uses the animation for its pending waypoint.
      case SPRITES_FACE_PATH:
        sprite->set_animation(path->animation_group * ANIMATION_GROUP + path->waypoints[path->next_waypoint].direction);
        sprite = sprite->next_sprite;
        continue;
      default:
        if ((sprite->flags & WIN_REDRAW) != 0) {
          int difference_x, difference_y, step_x, step_y;
          int speed_divisor;

          difference_x = abs(path->waypoints[path->next_waypoint].x - path->x);
          difference_y = abs(path->waypoints[path->next_waypoint].y - path->y);
          speed_divisor = (int)sprite->get_scale() < FAR_SCALE ? FAR_SPEED : NEAR_SPEED;
          if (difference_x >= difference_y) {
            if (difference_x == 0) {
              step_y = 0;
              step_x = step_y;
            }
            else {
              step_x = sprite->width / speed_divisor;
              if (step_x < 1) {
                step_x = 1;
              }
              step_y = (difference_y * step_x) / difference_x;
            }
          }
          else {
            step_y = sprite->width / speed_divisor;
            if (step_y < 1) {
              step_y = 1;
            }
            step_x = (difference_x * step_y) / difference_y;
          }
          if (path->waypoints[path->next_waypoint].x < path->x) {
            step_x = -step_x;
          }
          if (path->waypoints[path->next_waypoint].y < path->y) {
            step_y = -step_y;
          }
          if (path->next_waypoint != 0) {
            difference_x = path->waypoints[path->next_waypoint].x - path->waypoints[path->next_waypoint - 1].x;
            difference_y = path->waypoints[path->next_waypoint].y - path->waypoints[path->next_waypoint - 1].y;
            if ((difference_x != 0) || (difference_y != 0)) {
              if (abs(difference_x) > abs(difference_y)) {
                path->x += step_x;
                path->y = path->waypoints[path->next_waypoint - 1].y + difference_y *
                    abs(path->x - path->waypoints[path->next_waypoint - 1].x) / abs(difference_x);
              }
              else {
                path->y += step_y;
                path->x = path->waypoints[path->next_waypoint - 1].x + difference_x *
                    abs(path->y - path->waypoints[path->next_waypoint - 1].y) / abs(difference_y);
              }
            }
          }
          if (step_x < 0) {
            if (path->x < path->waypoints[path->next_waypoint].x) {
              path->x = path->waypoints[path->next_waypoint].x;
            }
          }
          else if (0 < step_x) {
            if (path->waypoints[path->next_waypoint].x < path->x) {
              path->x = path->waypoints[path->next_waypoint].x;
            }
          }
          if (step_y < 0) {
            if (path->y < path->waypoints[path->next_waypoint].y) {
              path->y = path->waypoints[path->next_waypoint].y;
            }
          }
          else if (0 < step_y) {
            if (path->waypoints[path->next_waypoint].y < path->y) {
              path->y = path->waypoints[path->next_waypoint].y;
            }
          }
          if (path->next_waypoint != 0) {
            int segment_x = path->waypoints[path->next_waypoint].x - path->waypoints[path->next_waypoint - 1].x;
            int segment_x_squared = segment_x * segment_x;
            int segment_y = path->waypoints[path->next_waypoint].y - path->waypoints[path->next_waypoint - 1].y;
            int segment_y_squared = segment_y * segment_y;
            int progress_x = path->x - path->waypoints[path->next_waypoint - 1].x;
            int progress_x_squared = progress_x * progress_x;
            int progress_y = path->y - path->waypoints[path->next_waypoint - 1].y;
            int progress_y_squared = progress_y * progress_y;
            int scale_change = path->waypoints[path->next_waypoint].scale
                - path->waypoints[path->next_waypoint - 1].scale;
            int segment_length = sqrt(segment_x_squared + segment_y_squared);
            int scale_adjustment;

            if (scale_change && segment_length) {
              scale_adjustment = (int)(sqrt(progress_x_squared + progress_y_squared) * scale_change /
                                       sqrt(segment_x_squared + segment_y_squared));
            }
            else {
              scale_adjustment = 0;
            }
            sprite->scale = scale_adjustment + path->waypoints[path->next_waypoint - 1].scale;
          }
          else {
            sprite->scale = path->waypoints->scale;
          }
          sprite->width = SPRITE_SCALE(sprite, sprite->image_width);
          sprite->height = SPRITE_SCALE(sprite, sprite->image_height);
          sprite->set_layer(-(path->y + SPRITE_SCALE(sprite, sprite->offset_y)));
          if (path->x - (sprite->width / 2) < 0 ||
              (sprite->width / 2) + path->x >= g_screen_width ||
              path->y - sprite->height < 0) {
            if ((path->x > SCREEN_CENTRE && path->x < path->waypoints[path->next_waypoint].x) ||
                (path->x < SCREEN_CENTRE && path->x > path->waypoints[path->next_waypoint].x)) {
              path->x = path->waypoints[path->next_waypoint].x;
              path->y = path->waypoints[path->next_waypoint].y;
            }
          }
          if (sprite->saved != 0) {
            sprite->mark_overlapped(WIN_UNCOVERED, &sprite->rect, 0);
            screen_mark_dirty (sprite->inner.left,sprite->inner.top, sprite->inner.right,sprite->inner.bottom);
          }
          if (0 < path->next_waypoint) {
            sprite->region = path->waypoints[path->next_waypoint - 1].region;
          }
          sprite->last_x = sprite->object->x;
          sprite->last_y = sprite->object->y;
          if (mode == SPRITES_RUN_AWAY) if (sprite->object != 0 && object_find_action_square(sprite->region)) {
            sprite->set_animation(ANIM_STANDING);
            break;
          }
          {
            sprite->x = SPRITE_SCALE(sprite, sprite->offset_x) + path->x;
            sprite->y = SPRITE_SCALE(sprite, sprite->offset_y) + path->y;
            sprite->update_object();
            if (sprite->object != 0) {
              sprite->get_object()->region = -1;
            }
            if (sprite->x - (sprite->width / 2) < 0) {
              sprite->x =
                   sprite->width / 2;
            }
            if (sprite->y - sprite->height < 0) {
              sprite->y = sprite->height;
            }
            if ((path->y == path->waypoints[path->next_waypoint].y) && (path->x == path->waypoints[path->next_waypoint].x)) {
              sprite->show_sprite();
              path->next_waypoint++;
              if (path->next_waypoint >= path->waypoint_count) {
                if (mode == SPRITES_RUN_AWAY) {
                  path->next_waypoint--;
                  sprite->set_animation(ANIM_STANDING);
                }
                else {
                  void (*on_complete)(Object *) = path->on_complete;
                  sprite->free_path();
                  int previous_screen = g_vmstate->screen;
                  if (on_complete != 0) {
                    on_complete(sprite->object);
                  }
                  if (g_vmstate->screen != previous_screen)
                    break;
                }
              }
              else {
                int pending_frames = sprite->frame;
                int animation = path->animation_group * ANIMATION_GROUP + path->waypoints[path->next_waypoint].direction;
                if (sprite->get_animation() != animation) {
                  sprite->set_animation(animation);
                  do {
                    pending_frames += -1;
                    if (pending_frames <= 0)
                      break;
                    sprite->run_script();
                  } while (true);
                }
              }
            }
          }
        }
        break;
      }
      if (g_sprite_update_deferred != 0) {
        g_sprite_update_deferred = 0;
        deferred_update = 1;
        sprite = g_sprite_head;
        continue;
      }
    }
    sprite->inner.left = sprite->x - (sprite->width / 2);
    sprite->inner.top = sprite->y - sprite->height;
    sprite->inner.right = sprite->inner.left + sprite->width + -1;
    sprite->inner.bottom = sprite->y + -1;
    sprite->rect = sprite->inner;
    sprite = sprite->next_sprite;
  }
  g_sprite_update_busy = previous_update;
  if (g_sprite_update_busy != 0) {
    deferred_update = 1;
  }
  g_sprite_update_deferred = deferred_update;
}

/** @brief Moves the waiting times of all sprites after the game clock was put back.
 *  @note Mac TrekGame.ppc: 0x196e50. DOS VA 0x2754c, 61 bytes. */
void SpriteTable::shift_clock(int amount)
{
  Sprite *sprite;

  for (sprite = g_sprite_head; sprite != 0; sprite = sprite->next_sprite) {
    sprite->wake_time = sprite->wake_time - amount;
  }
}

/** @brief Runs the window events until the sprite's animation is finished.
 *  @note DOS VA 0x27589, 56 bytes. */
void SpriteTable::wait_animation(Sprite *sprite)

{
  
  while( true ) {
    if ((sprite->get_flags() & SPRITE_STOPPED) != 0) break;
    newwins_run_window_events(&g_main_window,RUN_ONCE_SPRITES_6);
    screen_update_frame();
  }
  return;
}

/** @brief The number of a sprite's animation.
 *  @note DOS VA 0x275d0, 34 bytes. */
int Sprite::get_animation()
{
  return this->animation;
}

/** @brief The scale of a sprite in 256ths.
 *  @note DOS VA 0x275f4, 34 bytes. */
int Sprite::get_scale()
{
  return this->scale;
}

/** @brief The height of a sprite on the screen.
 *  @note DOS VA 0x27618, 34 bytes. */
int Sprite::get_height()
{
  return this->height;
}

/** @brief The width of a sprite on the screen.
 *  @note DOS VA 0x2763c, 34 bytes. */
int Sprite::get_width()
{
  return this->width;
}

void dbgmenu_tools_start_frame_grabs(void)

{
  return;
}

/** @brief Does nothing in this build.
 *  @note DOS VA 0x2767d, 17 bytes. */
void sprite_debug_stub_a(void)

{
  return;
}

/** @brief Does nothing in this build.
 *  @note DOS VA 0x2768e, 17 bytes. */
void sprite_debug_stub_b(void)

{
  return;
}

/** @brief Copies the changed parts of the screen to the display.
 *  @note Mac TrekGame.ppc: 0x1876f4.
 *  @note DOS VA 0x2769f, 22 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void screen_update_frame(void)

{
  display_update();
  return;
}

/** @brief Does nothing with its argument in this build.
 *  @note DOS VA 0x276b5, 21 bytes. */
void sprite_debug_stub_c(int value)
{
  if (value == 0) {
  }
}

/* ---- the globals that this module owns ---- */
char g_sprite_path_buf[20];
int g_sprite_update_busy;
int g_sprite_update_depth;
int *g_sprite_lst;
int g_sprite_name_count;
char **g_sprite_name_table;
int g_sprite_update_deferred;
Sprite *g_sprite_head;
