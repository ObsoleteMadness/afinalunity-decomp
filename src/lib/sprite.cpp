/** @file sprite.cpp
 *  @brief Hand-merged sprite routines.
 */

#define NOPROTO_sprite_free_names
#define NOPROTO_sprite_free_sounds
#define NOPROTO_dbgmenu_tools_start_frame_grabs
#define NOPROTO_sprite_debug_stub_a
#define NOPROTO_sprite_debug_stub_b
#define NOPROTO_screen_update_frame
#define NOPROTO_sprite_load_names
#define NOPROTO_sprite_draw
#define NOPROTO_newwins_add_item
#define NOPROTO_newwins_mark_overlapped
#define NOPROTO_newwins_window_init
#define NOPROTO_newwins_window_destroy
#define NOPROTO_sound_is_playing
#define NOPROTO_sounds_play_sprite_sound
#define NOPROTO_sound_name
#define NOPROTO_awaycurs_depth_scale_at
#define NOPROTO_cpputils_set_palette
#define NOPROTO_sprite_debug_stub_c

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* classes.h (the decompiler's class list) has an older Object and WorldObj; this module uses the ones of object.h. */
#define Object DraftObject
#define WorldObj DraftWorldObj
#define PhaserData DraftPhaserData
#define ListNode DraftListNode
#include "classes.h"
#undef Object
#undef WorldObj
#undef PhaserData
#undef ListNode
#include "object.h"
#include "newwins.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
class NewwinsWindow;
int crt_rand(void);
int crt_strcmp(const char *a, const char *b);

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern int g_screen_width;  /**< DOS 0x105340 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern byte g_main_window;  /**< DOS 0x18aa44 */

/** Non-zero when sprite scripts may run (tested in sprite_run_script). [inf] (DOS 0x189538) */
extern int g_admin_sprite;  /**< DOS 0x189538 */

void sprite_free_names(void);
void sprite_free_sounds(void);
void dbgmenu_tools_start_frame_grabs(void);
void sprite_debug_stub_a(void);
void sprite_debug_stub_b(void);
void screen_update_frame(void);

char *crt_strchr(const char *text, int c);
void sprite_load_names(void);
int sprite_draw(NewwinsWindow *window,WinHandler *handler);
int newwins_add_item(void *window,WinHandler *handler);
void newwins_mark_overlapped(void *window,unsigned flags,void *rect,int all);
int *newwins_window_init(NewwinsWindow *self, NewwinsWindow *parent, int left, int top, int right, int bottom, int saves_background);
int *newwins_window_destroy(NewwinsWindow *window, int);
unsigned char sound_is_playing(void *sample);

void *sounds_play_sprite_sound(char *data,int length,char *name);
char *sound_name(void *sample);
int awaycurs_depth_scale_at(char mode,int x,int y,int *region,byte *scale);
void cpputils_set_palette(void *colors,int count,int first,char fade);
void sprite_free_path(Sprite *sprite);
void sprite_update_object(Sprite *sprite);
void sprite_run_script(Sprite *sprite);
void sprite_set_animation(Sprite *sprite,int animation);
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

  g_sprite_lst = (int *)resmgr_load((int)("SPRITE.LST"),(SCRIPT *)(resource_size_unused()));
  name = (char *)g_sprite_lst;
  g_sprite_name_count = *g_sprite_lst;
  name += 4;
  g_sprite_name_table = (char **)mem_alloc(g_sprite_name_count << 2,"SprName","..\\lib\\sprite.cpp",0x3d);
  if (g_sprite_name_table == 0) {
    sttng_fatal_error(6,"SpriteFileName",g_sprite_name_count << 2);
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
    mem_free((int)g_sprite_name_table,(int)("..\\lib\\sprite.cpp"),(int)0x4f);
  }
  if (g_sprite_lst != 0) {
    resmgr_free((Menu *)g_sprite_lst);
  }
}

/** @brief Sets up a sprite, puts it on the list, and with a file runs its script to the first stop.
 *  @param file  the name of the .SPR file, 0 for a sprite that is given its data later
 *  @note [asm] DOS VA 0x23ce6, 645 bytes. */
int *sprite_init(Sprite *sprite,char *file,int saves_background)
{
  char *start;
  WinHandler handler;
  int *data;
  int size;
  Sprite *next;
  Sprite **self_ref;

  sprite = (Sprite *)newwins_window_init((NewwinsWindow *)sprite,(NewwinsWindow *)&g_main_window,0,0,0,0,saves_background);
  self_ref = &sprite;
  next = g_sprite_head;
  g_sprite_head = sprite;
  sprite->next_sprite = next;
  sprite->state = SPRITE_SHOWN;
  sprite->x = 0x140;
  sprite->y = 0xf0;
  sprite->offset_x = 0;
  sprite->offset_y = 0;
  sprite->mouth_x = 0;
  sprite->mouth_y = 0;
  sprite->script_flags = 0;
  newwins_set_layer((int)sprite,(int)0);
  sprite->object = 0;
  sprite->scale = 0;
  sprite->sound = 0;
  sprite->path = 0;
  sprite->image = 0;
  sprite->mark_image = 0;
  sprite->cache = 0;
  sprite->cached_image = 0;
  if (file != 0) {
    sprite->file = (char *)resmgr_load((int)file,(SCRIPT *)&size);
    if (sprite->file == 0) {
    }
    sprite->file_end = sprite->file + size;
    data = (int *)sprite->file;
    if (*data != 'SPRT') {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    *data++;
    data += 2;
    sprite->animations = 0;
    sprite->animation_count = 0;
    if (*data == 'LIST') {
      data += 2;
      sprite->animation_count = *data++;
      sprite->animations = data;
      sprite->cursor = (char *)(data + sprite->animation_count);
    }
    else {
      sprite->cursor = (char *)data;
    }
    start = sprite->cursor;
    sprite_run_script(sprite);
    sprite->cursor = start;
    sprite->state = SPRITE_SHOWN;
  }
  else {
    sprite->state |= SPRITE_NO_FILE;
  }
  sprite->image = 0;
  sprite->animation = -1;
  sprite->wake_time = g_game_clock;
  sprite->frame = 0;
  sprite->width = 0;
  sprite->height = 0;
  handler.event = WIN_DRAW;
  handler.arg = (long)sprite;
  handler.callback = sprite_draw;
  newwins_add_item(sprite,&handler);
  return (int *)sprite;
}

/** @brief Gives a sprite the data of a .SPR file in memory.
 *  @note DOS VA 0x23f6b, 186 bytes. */
void sprite_set_file(Sprite *sprite,char *file)
{
  int *data;

  sprite->file = file;
  data = (int *)sprite->file;
  if (*data != 'SPRT') {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  *data++;
  data += 2;
  sprite->animations = 0;
  sprite->animation_count = 0;
  if (*data == 'LIST') {
    data += 2;
    sprite->animation_count = *data++;
    sprite->animations = data;
    sprite->cursor = (char *)(data + sprite->animation_count);
  }
  else {
    sprite->cursor = (char *)data;
  }
}

/** @brief Gives a sprite the file, animations and place in the script of another.
 *  @note DOS VA 0x24025, 107 bytes. */
void sprite_share_file(Sprite *sprite,Sprite *other)
{
  sprite->file = other->file;
  sprite->file_end = other->file_end;
  sprite->animations = other->animations;
  sprite->animation_count = other->animation_count;
  sprite->animation = other->animation;
  sprite->cursor = other->cursor;
}

/** @brief Hides a sprite and stops its sound.
 *  @note Mac TrekGame.ppc: 0x193aa8. DOS VA 0x24090, 98 bytes. */
void sprite_hide(Sprite *sprite)
{
  sprite->state &= ~SPRITE_SHOWN;
  newwins_mark_overlapped(sprite,4,&sprite->left,1);
  sprite->flags |= 0x228;
  if (sprite->sound != 0) {
    sound_stop((DosSample *)sprite->sound);
  }
  sprite->animation = -1;
}

/** @brief Destroys a sprite: takes it off the list, frees its path, sound, file and cache.
 *  @note [asm] DOS VA 0x240f2, 300 bytes. */
int *sprite_destroy(Sprite *sprite,int)
{
  int found;
  Sprite **link;

  found = 0;
  sprite_free_path(sprite);
  g_sprite_update_deferred = 1;
  for (link = &g_sprite_head; *link != 0; link = &(*link)->next_sprite) {
    if (*link == sprite) {
      found = 1;
      *link = (*link)->next_sprite;
      break;
    }
  }
  if (found == 0) {
    mono_print("%s\n","Couldn\'t find sprite to destroy");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0xec);
    sttng_fatal_error(0,"Couldn\'t find sprite to destroy",config_error_exit_code());
  }
  if (sprite->sound != 0) {
    sound_free_sample((DosSample *)sprite->sound);
  }
  if ((sprite->state & SPRITE_NO_FILE) == 0) {
    resmgr_free((Menu *)sprite->file);
  }
  if (sprite->cache != 0) {
    mem_free((int)sprite->cache,(int)("..\\lib\\sprite.cpp"),(int)0xf6);
  }
  sprite = (Sprite *)newwins_window_destroy((NewwinsWindow *)sprite,1);
  return (int *)sprite;
}

/** @brief Puts a sprite with its feet at (x, y), in the middle of the screen when either is not positive.
 *  @note [asm] DOS VA 0x2421e, 628 bytes. */
void sprite_place(Sprite *sprite,int x,int y,int)
{
  if (x <= 0 || y <= 0) {
    x = 0x140;
    y = 0xf0;
  }
  if (sprite->state & SPRITE_SPEAKING) {
    sprite->speech_x = x + SPRITE_SCALE(sprite, sprite->offset_x);
    sprite->speech_y = y + SPRITE_SCALE(sprite, sprite->offset_y);
  }
  else {
    sprite->x = x + SPRITE_SCALE(sprite, sprite->offset_x);
    sprite->y = y + SPRITE_SCALE(sprite, sprite->offset_y);
  }
  if (sprite->state & SPRITE_IS_SCALED) {
    sprite->width = SPRITE_SCALE(sprite, sprite->image_width);
    sprite->height = SPRITE_SCALE(sprite, sprite->image_height);
    newwins_set_layer((int)sprite,(int)(-(sprite->y + sprite->offset_y)));
  }
  sprite->inner_left = sprite->x - sprite->width / 2;
  sprite->inner_top = sprite->y - sprite->height;
  sprite->inner_right = sprite->inner_left + sprite->width - 1;
  sprite->inner_bottom = sprite->y - 1;
  *(WindowRect *)&sprite->left = *(WindowRect *)&sprite->inner_left;
  sprite->flags |= 0x1c;
}

/** @brief Starts another animation of a sprite, unless it is already running.
 *  @note [asm] DOS VA 0x24492, 695 bytes. */
void sprite_set_animation(Sprite *sprite,int animation)
{
  sprite->frame = 0;
  if (animation >= 0 && animation < sprite->animation_count && sprite->animations[animation] != 0) {
    if (sprite->animation != animation) {
      sprite->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
      if (sprite->state & SPRITE_SPEAKING) {
        sprite->speech_x -= SPRITE_SCALE(sprite, sprite->offset_x);
        sprite->speech_y -= SPRITE_SCALE(sprite, sprite->offset_y);
        sprite->x -= SPRITE_SCALE(sprite, sprite->mark_offset_x);
        sprite->y -= SPRITE_SCALE(sprite, sprite->mark_offset_y);
      }
      else {
        sprite->x -= SPRITE_SCALE(sprite, sprite->offset_x);
        sprite->y -= SPRITE_SCALE(sprite, sprite->offset_y);
      }
      sprite->offset_x = 0;
      sprite->offset_y = 0;
      if (sprite->state & SPRITE_SHOWN) {
        sprite->flags |= 0x1c;
      }
      sprite->animation = animation;
      sprite->cursor = (char *)sprite->animations - 0xc + sprite->animations[animation];
      sprite_update_object(sprite);
    }
  }
}

/** @brief Sets the scale of a sprite in 256ths; anything not between 1 and 255 is full size.
 *  @note [asm] DOS VA 0x24749, 192 bytes. */
void sprite_set_scale(Sprite *sprite,int scale)
{
  if (scale > 0 && scale < 256) {
    sprite->scale = scale;
    sprite->state |= SPRITE_IS_SCALED;
  }
  else {
    sprite->state &= ~SPRITE_IS_SCALED;
  }
  sprite->width = SPRITE_SCALE(sprite, sprite->image_width);
  sprite->height = SPRITE_SCALE(sprite, sprite->image_height);
}

/** @brief Copies what a sprite looks like to a picture, by drawing it on an empty rectangle and restoring the screen.
 *  @param picture  short width, height, then the pixels
 *  @param saved    set to the sprite's saved background
 *  @note [asm] DOS VA 0x24809, 684 bytes. */
void sprite_grab_picture(Sprite *sprite,short *picture,WindowBackingStore **saved)
{
  byte *pixels;
  int size;
  short *out;
  int width;
  int height;

  out = picture;
  out[0] = sprite_get_width(sprite);
  out[1] = sprite_get_height(sprite);
  if (sprite->saved == 0) {
    sprite->flags |= 0x10;
    newwins_run_window_events((int)&g_main_window,(int)5);
  }
  *saved = sprite->saved;
  width = sprite->saved->width - 1;
  height = sprite->saved->height - 1;
  if (width <= 0) {
    width = 1;
  }
  if (height <= 0) {
    height = 1;
  }
  cpputils_fill_rect(sprite->saved->left,sprite->saved->top,sprite->saved->left + width,sprite->saved->top + height,0xd);
  if ((sprite->state & SPRITE_FIXED_IMAGE) == 0) {
    if (sprite->state & SPRITE_IS_SCALED) {
      size = sprite->image_width * sprite->image_height + 4;
      pixels = (byte *)mem_alloc(size + 0x10,"getpic","..\\lib\\sprite.cpp",0x16a);
      image_unpack(sprite->image_width,sprite->image_height,sprite->state & SPRITE_SPEAKING ? sprite->mark_image : sprite->image,pixels);
      screen_draw_scaled(sprite->saved->left,sprite->saved->top,pixels,size,sprite->scale,0,0);
      mem_free((int)pixels,(int)("..\\lib\\sprite.cpp"),(int)0x177);
    }
    else {
      screen_draw_packed(sprite->saved->left,sprite->saved->top,sprite->saved->width,sprite->saved->height,
                     sprite->state & SPRITE_SPEAKING ? sprite->mark_image : sprite->image);
    }
    screen_grab_rect(sprite->saved->left,sprite->saved->top,sprite->width,sprite->height,picture + 2,0);
  }
  screen_draw_image(sprite->saved->left,sprite->saved->top,&sprite->saved->width);
  sprite->flags |= 0xc;
}

/** @brief Has a sprite show a given image (short width, height, then pixels) instead of its animation; 0 to go back to that.
 *  @note DOS VA 0x24ab5, 189 bytes. */
void sprite_set_image(Sprite *sprite,short *image)
{
  int animation;
  short *size;

  if (image != 0) {
    size = image;
    sprite->image = (byte *)image;
    sprite->width = size[0];
    sprite->height = size[1];
    *(long *)&sprite->image_width = *(long *)&sprite->width;
    sprite->state |= SPRITE_FIXED_IMAGE | SPRITE_STOPPED;
  }
  else {
    sprite->image = 0;
    sprite->width = 0;
    sprite->height = 0;
    sprite->image_width = 0;
    sprite->image_height = 0;
    sprite->state &= ~(SPRITE_FIXED_IMAGE | SPRITE_STOPPED | SPRITE_WAITING);
    animation = sprite->animation;
    sprite->animation = -1;
    sprite_set_animation(sprite,animation);
  }
  sprite->flags |= 0xc;
}

/** @brief Has a sprite walk along the given points, from its place to the first.
 *  @param perspective  nonzero: take the scale at each point from the screen's regions
 *  @note [asm] DOS VA 0x24b72, 546 bytes. */
void sprite_set_path(Sprite *sprite,int count,SpriteWaypoint *points,int perspective)
{
  int i;
  SpritePath *path;

  if (sprite->path != 0) {
    util_free(sprite->path->waypoints);
    util_free(sprite->path);
  }
  sprite->path = (SpritePath *)util_alloc_zeroed(0x20,"..\\lib\\sprite.cpp",0x1ae);
  path = sprite->path;
  path->x = sprite->x - SPRITE_SCALE(sprite, sprite->offset_x);
  path->y = sprite->y - SPRITE_SCALE(sprite, sprite->offset_y);
  path->waypoints = (SpriteWaypoint *)util_alloc_zeroed_b((size_t)(count * sizeof(SpriteWaypoint)),(int)("..\\lib\\sprite.cpp"),(int)0x1b3);
  memcpy(path->waypoints,points,count * sizeof(SpriteWaypoint));
  path->next_waypoint = 1;
  path->waypoint_count = count;
  path->waypoints[0].x = path->x;
  path->waypoints[0].y = path->y;
  if (perspective != 0) {
    for (i = 0; i < count; ++i) {
      if (i != 0) {
        byte scale;
        awaycurs_depth_scale_at(2,path->waypoints[i].x,path->waypoints[i].y,0,&scale);
        path->waypoints[i].scale = scale;
      }
      else {
        path->waypoints[i].scale = sprite->scale;
      }
    }
  }
  sprite_set_animation(sprite,path->animation_group * 12 + path->waypoints[1].direction);
}

/** @brief Ends a sprite's walk.
 *  @note DOS 0x24d94 [asm], Mac 0x19450c [dec]. */
void sprite_free_path(Sprite *sprite)
{
  if (sprite->path != 0) {
    util_free(sprite->path->waypoints);
    util_free(sprite->path);
    sprite->path = 0;
  }
}

/** @brief Sets the function that is called when a sprite has walked its path.
 *  @note DOS VA 0x24de3, 47 bytes. */
void sprite_set_path_callback(Sprite *sprite,int data,void (*on_complete)(Object *))
{
  sprite->path->on_complete = on_complete;
  sprite->path->callback_data = data;
}

/** @brief The file name of sprite number id: its name of SPRITE.LST and .SPR, .SPC (kind 1) or .SPT (kind 2).
 *  @note [asm] DOS VA 0x24e12, 194 bytes. */
char *sprite_file_name(void *,int id,unsigned kind)
{
  char *space;

  strcpy(g_sprite_path_buf,g_sprite_name_table[id]);
  space = (char *)crt_strchr(g_sprite_path_buf,' ');
  if (space != 0) {
    *space = 0;
  }
  switch (kind) {
  case 0:
    strcat(g_sprite_path_buf,".SPR");
    break;
  case 1:
    strcat(g_sprite_path_buf,".SPC");
    break;
  case 2:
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
      sound_free_sample((DosSample *)sprite->sound);
      sprite->sound = 0;
    }
  }
}

/** @brief Gives the object of a sprite its position and size.
 *  @note DOS VA 0x24f2f, 250 bytes. */
void sprite_update_object(Sprite *sprite)
{
  Object *object;

  object = sprite->object;
  if (object != 0) {
    object->x = sprite->x - SPRITE_SCALE(sprite, sprite->offset_x);
    object->y = sprite->y - SPRITE_SCALE(sprite, sprite->offset_y);
    if (object->universeX == -1) {
      if (object->width != -1) {
        object->width = sprite->width;
      }
      if (object->height != -1) {
        object->height = sprite->height;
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
void sprite_run_script(Sprite *sprite)
{
  SpritePath *path;
  SpriteBlock *block;
  int length;
  char *cursor;

  path = sprite->path;
  cursor = sprite->cursor;
  while (1) {
    if (path != 0) {
      path->x = sprite->x - SPRITE_SCALE(sprite, sprite->offset_x);
      path->y = sprite->y - SPRITE_SCALE(sprite, sprite->offset_y);
    }
    block = (SpriteBlock *)cursor;
    length = block->length;
    switch (block->type) {
    case 'EXIT':
    case 'PAUS':
      sprite->state |= SPRITE_STOPPED;
      sprite->cursor = cursor;
      return;
    case 'TIME':
      sprite->wake_time = (block->data[0] >> 4) + g_game_clock;
      sprite->state |= SPRITE_WAITING;
      cursor += length;
      sprite->cursor = cursor;
      return;
    case 'OBJS':
      {
        Object *object = sprite->object;
        if (object != 0) {
          object->state = block->data[0];
        }
      }
      cursor += length;
      sprite->cursor = cursor;
      return;
    case 'SETI':
      {
        Object *object = sprite->object;
        if (object != 0) {
          object->anim = *(signed char *)block->data;
        }
      }
      cursor += length;
      sprite->cursor = cursor;
      return;
    case 'UNSE':
      if (block->data[0] > 0x21) {
        mono_print("%s\n","BAD UNSETF in sprite\n");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0x281);
        sttng_fatal_error(0,"BAD UNSETF in sprite\n",config_error_exit_code());
      }
      else {
        switch (block->data[0]) {
        case 0x20:
          sprite->flags &= ~0x200;
          break;
        default:
          sprite->script_flags &= ~(1 << block->data[0]);
          break;
        }
      }
      cursor += length;
      break;
    case 'SETF':
      if (block->data[0] > 0x21) {
        mono_print("%s\n","BAD UNSETF in sprite\n");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0x295);
        sttng_fatal_error(0,"BAD UNSETF in sprite\n",config_error_exit_code());
      }
      else {
        switch (block->data[0]) {
        case 0x20:
          sprite->flags |= 0x200;
          break;
        default:
          sprite->script_flags |= 1 << block->data[0];
          break;
        }
      }
      cursor += length;
      break;
    case 'MPOS':
      sprite->mouth_x = block->data[0];
      sprite->mouth_y = block->data[1];
      cursor += length;
      break;
    case 'RAND':
      sprite->wake_time = block->data[1] >> 4;
      sprite->wake_time += (crt_rand() >> 4) % (block->data[0] >> 4) + g_game_clock;
      sprite->state |= SPRITE_WAITING;
      cursor += length;
      sprite->cursor = cursor;
      return;
    case 'STAT':
      sprite->flags &= ~WIN_SAVES_BACKGROUND;
      cursor += length;
      sprite->cursor = cursor;
      break;
    case 'MASK':
      sprite->flags |= 0x400;
      sprite->flags &= ~WIN_SAVES_BACKGROUND;
      cursor += length;
      sprite->cursor = cursor;
      break;
    case 'BSON':
      sprite->flags |= WIN_SAVES_BACKGROUND;
      sprite->flags &= ~0x400;
      cursor += length;
      sprite->cursor = cursor;
      break;
    case 'SCOM':
      if (sprite->mark_image != 0) {
        sprite->speech_width = block->data[0];
        sprite->speech_height = block->data[1];
        if ((sprite->state & SPRITE_SPEAKING) == 0) {
          *(long *)&sprite->speech_x = *(long *)&sprite->x;
        }
        *(WindowRect *)&sprite->x = *(WindowRect *)&sprite->mark_x;
        sprite->x += SPRITE_SCALE(sprite, sprite->mark_offset_x);
        sprite->y += SPRITE_SCALE(sprite, sprite->mark_offset_y);
        *(long *)&sprite->image_width = *(long *)&sprite->mark_image_width;
        if (sprite->state & SPRITE_IS_SCALED) {
          sprite->width = SPRITE_SCALE(sprite, sprite->image_width);
          sprite->height = SPRITE_SCALE(sprite, sprite->image_height);
        }
        else {
          sprite->width = sprite->image_width;
          sprite->height = sprite->image_height;
        }
        if (path != 0) {
          *(long *)&path->width = *(long *)&sprite->width;
        }
        sprite->state |= SPRITE_SPEAKING;
        sprite->flags |= WIN_REDRAW;
        newwins_mark_overlapped(sprite,4,&sprite->left,0);
        if (sprite->saved != 0) {
          if (sprite->saved->width != sprite->mark_image_width || sprite->saved->height != sprite->mark_image_height ||
              sprite->saved->left != sprite->mark_x || sprite->saved->top != sprite->mark_y) {
            sprite->flags |= 0x18;
          }
          else {
            sprite->state |= SPRITE_SPEECH_ONLY;
          }
        }
        else {
          sprite->state |= SPRITE_SPEECH_ONLY;
        }
        sprite->frame += 1;
        sprite->image = (byte *)&block->data[2];
        cursor += length;
        if (*(long *)cursor == 'COMP' || *(long *)cursor == 'SCOM') {
          sprite->wake_time = g_game_clock;
          sprite->state |= SPRITE_WAITING;
          sprite->cursor = cursor;
          return;
        }
      }
      else {
        cursor += length;
      }
      break;
    case 'COMP':
      sprite->state &= ~SPRITE_SPEAKING;
      sprite->image_width = block->data[0];
      sprite->image_height = block->data[1];
      if (sprite->state & SPRITE_IS_SCALED) {
        sprite->width = SPRITE_SCALE(sprite, sprite->image_width);
        sprite->height = SPRITE_SCALE(sprite, sprite->image_height);
      }
      else {
        sprite->width = sprite->image_width;
        sprite->height = sprite->image_height;
      }
      if (path != 0) {
        path->width = sprite->width;
        path->height = sprite->height;
      }
      if (sprite->saved != 0) {
        sprite->flags |= WIN_REDRAW;
        if (sprite->saved->width != sprite->width || sprite->saved->height != sprite->height || sprite->saved->left != sprite->x ||
            sprite->saved->top != sprite->y) {
          sprite->flags |= 0x18;
        }
      }
      else {
        sprite->flags |= 0x14;
      }
      sprite->frame += 1;
      sprite->image = (byte *)&block->data[2];
      cursor += length;
      sprite_update_object(sprite);
      if (*(long *)cursor == 'COMP' || *(long *)cursor == 'SCOM') {
        sprite->wake_time = g_game_clock;
        sprite->state |= SPRITE_WAITING;
        sprite->cursor = cursor;
        return;
      }
      break;
    case 'MARK':
      sprite->mark_image = sprite->image;
      *(WindowRect *)&sprite->mark_x = *(WindowRect *)&sprite->x;
      sprite->mark_x -= SPRITE_SCALE(sprite, sprite->offset_x);
      sprite->mark_y -= SPRITE_SCALE(sprite, sprite->offset_y);
      *(long *)&sprite->mark_offset_x = *(long *)&sprite->offset_x;
      *(long *)&sprite->mark_image_width = *(long *)&sprite->image_width;
      cursor += length;
      break;
    case 'JUMP':
      if (sprite->animations[block->data[0]] != 0) {
        cursor = (char *)sprite->animations - 0xc + sprite->animations[block->data[0]];
        sprite->animation = block->data[0];
      }
      else {
        cursor += length;
      }
      if (sprite->state & SPRITE_SPEAKING) {
        sprite->speech_x -= SPRITE_SCALE(sprite, sprite->offset_x);
        sprite->speech_y -= SPRITE_SCALE(sprite, sprite->offset_y);
      }
      else {
        sprite->x -= SPRITE_SCALE(sprite, sprite->offset_x);
        sprite->y -= SPRITE_SCALE(sprite, sprite->offset_y);
      }
      if (sprite->offset_x || sprite->offset_y) {
        sprite->flags |= 0x1c;
      }
      sprite->frame = 0;
      sprite->offset_x = 0;
      sprite->offset_y = 0;
      break;
    case 'DIGI':
      if (sprite->sound != 0) {
        sound_free_sample((DosSample *)sprite->sound);
      }
      if (g_admin_sprite == 0) {
        sprite->sound = sounds_play_sprite_sound(cursor + 8,length - 8,sprite->file_end != 0 ? sprite->file_end : "hack");
      }
      else {
        sprite->sound = 0;
      }
      cursor += length;
      break;
    case 'SNDF':
      if (sprite->sound != 0) {
        if (crt_strcmp((const char *)(&block->data[2]),(const char *)(sound_name(sprite->sound))) != 0) {
          sound_free_sample((DosSample *)sprite->sound);
          sprite->sound = 0;
        }
      }
      if (g_admin_sprite == 0) {
        if (sprite->sound == 0) {
          sprite->sound = sound_open_stream(0,&block->data[2],*(signed char *)&block->data[1],0,(block->data[0] * 0x7fff) / 100);
        }
        else {
          sound_stop((DosSample *)sprite->sound);
          sound_play((DosSample *)sprite->sound,sound_get_volume());
        }
      }
      else {
        if (sprite->sound != 0) {
          sound_free_sample((DosSample *)sprite->sound);
        }
        sprite->sound = 0;
      }
      cursor += length;
      break;
    case 'PLAY':
      if (sprite->sound != 0) {
        sound_play((DosSample *)sprite->sound,sound_get_volume());
      }
      cursor += length;
      break;
    case 'SILE':
      if (sprite->sound != 0) {
        sound_free_sample((DosSample *)sprite->sound);
        sprite->sound = 0;
      }
      cursor += length;
      break;
    case 'RGBP':
      cpputils_set_palette(cursor + 8,0x100,0,0);
      cursor += length;
      break;
    case 'SNDW':
      if (sound_is_playing(sprite->sound)) {
        sprite->wake_time = g_game_clock + 0x12;
        sprite->state |= SPRITE_WAITING;
        return;
      }
      cursor += length;
      break;
    case 'LIST':
      sprite->animation_count = block->data[0];
      sprite->animations = (int *)&block->data[1];
      sprite->animation = -1;
      sprite->frame = 0;
      sprite->cursor = (char *)block + sprite->animation_count * 4 + 0xc;
      cursor += (sprite->animation_count + 3) * 4;
      break;
    case 'POSN':
      if (sprite->state & SPRITE_SPEAKING) {
        if (sprite->speech_x != block->data[0] || sprite->speech_y != block->data[1]) {
          sprite->flags |= 0x1c;
        }
        sprite->speech_x = block->data[0];
        sprite->speech_y = block->data[1];
      }
      else {
        if (sprite->x != block->data[0] || sprite->y != block->data[1]) {
          sprite->flags |= 0x1c;
        }
        sprite->x = block->data[0];
        sprite->y = block->data[1];
      }
      cursor += length;
      break;
    case 'RPOS':
      sprite->offset_x = block->data[0];
      sprite->offset_y = block->data[1];
      if (sprite->state & SPRITE_SPEAKING) {
        sprite->speech_x += SPRITE_SCALE(sprite, sprite->offset_x);
        sprite->speech_y += SPRITE_SCALE(sprite, sprite->offset_y);
      }
      else {
        sprite->x += SPRITE_SCALE(sprite, sprite->offset_x);
        sprite->y += SPRITE_SCALE(sprite, sprite->offset_y);
      }
      sprite->flags |= 0x1c;
      cursor += length;
      break;
    case 'MOVE':
      {
        int x = (block->data[0] * sprite->scale + 0x80) / 0x100;
        int y = (block->data[1] * sprite->scale + 0x80) / 0x100;
        if (sprite->state & SPRITE_SPEAKING) {
          sprite->speech_x = x;
          sprite->speech_y = y;
        }
        else {
          sprite->x = x;
          sprite->y = y;
        }
      }
      sprite->flags |= 0x1c;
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
void sprite_step(Sprite *sprite)
{
  sprite_run_script(sprite);
}

/** @brief Unpacks an image into the sprite's cache, unless it is there already or is packed in the way that is drawn directly.
 *  @param always  nonzero: also unpack those, and images over 64 KB
 *  @note [asm] DOS VA 0x261bc, 412 bytes. */
void sprite_cache_image(Sprite *sprite,byte *image,int always)
{
  SpriteCache *cache;
  signed char *type;
  int size;

  type = (signed char *)image;
  if (image != sprite->cached_image) {
    if (*type != 0xd) if (always == 0) {
      if (sprite->cache != 0) {
        mem_free((int)sprite->cache,(int)("..\\lib\\sprite.cpp"),(int)0x3da);
      }
      sprite->cache = 0;
      sprite->cached_image = 0;
      return;
    }
    {
      size = sprite->image_width * sprite->image_height + 0xf;
      cache = sprite->cache;
      if (cache == 0 || cache->capacity < size) {
        if (size > 0x10000) if (always == 0) {
          if (cache != 0) {
            mem_free((int)cache,(int)("..\\lib\\sprite.cpp"),(int)0x3e9);
            sprite->cache = 0;
            sprite->cached_image = 0;
          }
          return;
        }
        if (cache != 0) {
          mem_free((int)cache,(int)("..\\lib\\sprite.cpp"),(int)0x3f1);
        }
        sprite->cache = (SpriteCache *)mem_alloc(size + 0x10,"cache","..\\lib\\sprite.cpp",0x3f3);
        cache = sprite->cache;
        cache->capacity = size;
      }
      cache->width = sprite->image_width;
      cache->height = sprite->image_height;
      image_unpack(sprite->image_width,sprite->image_height,image,&cache->width);
      sprite->cache = cache;
      sprite->cached_image = image;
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
      return -1;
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
    return -1;
  }
  if ((sprite->state & SPRITE_SHOWN) && sprite->image != 0) {
    if (sprite->state & SPRITE_FIXED_IMAGE) {
      screen_draw_image_clipped(width / 2 + left,height / 2 + top,sprite->image);
    }
    else {
      if ((sprite->state & SPRITE_SPEAKING) == 0 || (sprite->state & SPRITE_SPEECH_ONLY) == 0) {
        if (sprite->state & SPRITE_IS_SCALED) {
          size = sprite->image_width * sprite->image_height + 4;
          if (size > 8) {
            sprite_cache_image(sprite,sprite->state & SPRITE_SPEAKING ? sprite->mark_image : sprite->image,1);
            screen_draw_scaled(left,top,&sprite->cache->width,size,sprite->scale,0,0);
          }
        }
        else {
          sprite_cache_image(sprite,sprite->state & SPRITE_SPEAKING ? sprite->mark_image : sprite->image,0);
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
          size = sprite->image_width * sprite->image_height + 4;
          pixels = (byte *)mem_alloc(size + 0x10,"sprt","..\\lib\\sprite.cpp",0x445);
          image_unpack(sprite->speech_width,sprite->speech_height,sprite->image,pixels);
          int speech_width = SPRITE_SCALE(sprite, sprite->speech_width);
          int speech_height = SPRITE_SCALE(sprite, sprite->speech_height);
          if (speech_width > 2 && speech_height > 2) {
            screen_draw_scaled(sprite->speech_x - speech_width / 2,sprite->speech_y - speech_height,pixels,size,sprite->scale,0,0);
          }
          mem_free((int)pixels,(int)("..\\lib\\sprite.cpp"),(int)0x456);
        }
        else {
          screen_draw_packed(sprite->speech_x - sprite->speech_width / 2,sprite->speech_y - sprite->speech_height,sprite->speech_width,
                         sprite->speech_height,sprite->image);
        }
        sprite->state &= ~SPRITE_SPEECH_ONLY;
      }
    }
  }
  return -1;
}

/** @brief Advances active sprite animations and movement paths. */
void sprite_update_all(void * /* table */, int mode)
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
  modifiers = bios_kbd_access(2) & 3;
  if (mode == 5) {
    modifiers = 0;
    mode = 1;
  }
  if (modifiers != 0) {
    g_sprite_update_depth = g_sprite_update_depth + 1;
    if (g_sprite_update_depth > 0x40) {
      g_sprite_update_depth = 0;
      modifiers = 0;
    }
  }
  else {
    g_sprite_update_depth = 0;
  }
  ignore_fast_forward = (mode != 1 && mode != 6) ? 1 : 0;
  sprite = g_sprite_head;
  while (sprite != 0) {
    path = sprite->path;
    if ((modifiers == 0 || path == 0) || ignore_fast_forward) {
      if ((sprite->state & SPRITE_STOPPED) == 0) if (sprite->state & SPRITE_SHOWN) {
        if (sprite->state & SPRITE_WAITING) {
          if ((int)g_game_clock >= sprite->wake_time) {
            sprite->state &= ~SPRITE_WAITING;
            sprite_run_script(sprite);
          }
        }
        else {
          sprite_run_script(sprite);
        }
      }
    }
    else {
      sprite_run_script(sprite);
      sprite->flags |= 4;
    }
    if ((path != 0 && (sprite->width && sprite->height)) &&
        (sprite->state & SPRITE_SHOWN)) {
      switch (mode) {
      case 0: {
        Object *object = sprite->object;
        if (object != 0 && (object->id < 0x10 || (object->flags.packed & 0x8000))) {
          sprite_set_animation(sprite, 0x4e);
        }
        break;
      }
      case 4:
        break;
      case 3:
        if (sprite_get_animation(sprite) >= 0xc) {
          sprite = sprite->next_sprite;
          continue;
        }
        // An idle sprite also uses the animation for its pending waypoint.
      case 2:
        sprite_set_animation(sprite, path->animation_group * 0xc + path->waypoints[path->next_waypoint].direction);
        sprite = sprite->next_sprite;
        continue;
      default:
        if ((sprite->flags & 4) != 0) {
          int difference_x, difference_y, step_x, step_y;
          int speed_divisor;

          difference_x = abs(path->waypoints[path->next_waypoint].x - path->x);
          difference_y = abs(path->waypoints[path->next_waypoint].y - path->y);
          speed_divisor = (int)sprite_get_scale(sprite) < 0x96 ? 8 : 10;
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
            int segment_length = (int)sqrt(segment_x_squared + segment_y_squared);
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
          newwins_set_layer((int)sprite,(int)(-(path->y + SPRITE_SCALE(sprite, sprite->offset_y))));
          if (path->x - (sprite->width / 2) < 0 ||
              (sprite->width / 2) + path->x >= (int)g_screen_width ||
              path->y - sprite->height < 0) {
            if ((path->x > 0x140 && path->x < path->waypoints[path->next_waypoint].x) ||
                (path->x < 0x140 && path->x > path->waypoints[path->next_waypoint].x)) {
              path->x = path->waypoints[path->next_waypoint].x;
              path->y = path->waypoints[path->next_waypoint].y;
            }
          }
          if (sprite->saved != 0) {
            newwins_mark_overlapped(sprite, 2, &sprite->left, 0);
            screen_mark_dirty (sprite->inner_left,sprite->inner_top, sprite->inner_right,sprite->inner_bottom);
          }
          if (0 < path->next_waypoint) {
            sprite->region = path->waypoints[path->next_waypoint - 1].region;
          }
          sprite->last_x = sprite->object->x;
          sprite->last_y = sprite->object->y;
          if (mode == 6) if (sprite->object != 0 && object_find_action_square(sprite->region)) {
            sprite_set_animation(sprite,0x4e);
            break;
          }
          {
            sprite->x = SPRITE_SCALE(sprite, sprite->offset_x) + path->x;
            sprite->y = SPRITE_SCALE(sprite, sprite->offset_y) + path->y;
            sprite_update_object(sprite);
            if (sprite->object != 0) {
              ((Object *)newwins_sprite_get_object((int)sprite))->region = -1;
            }
            if (sprite->x - (sprite->width / 2) < 0) {
              sprite->x =
                   sprite->width / 2;
            }
            if (sprite->y - sprite->height < 0) {
              sprite->y = sprite->height;
            }
            if ((path->y == path->waypoints[path->next_waypoint].y) && (path->x == path->waypoints[path->next_waypoint].x)) {
              newwins_sprite_show((int)sprite);
              path->next_waypoint++;
              if (path->next_waypoint >= path->waypoint_count) {
                if (mode == 6) {
                  path->next_waypoint--;
                  sprite_set_animation(sprite,0x4e);
                }
                else {
                  void (*on_complete)(Object *) = path->on_complete;
                  sprite_free_path(sprite);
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
                int animation = path->animation_group * 0xc + path->waypoints[path->next_waypoint].direction;
                if (sprite_get_animation(sprite) != animation) {
                  sprite_set_animation(sprite, animation);
                  do {
                    pending_frames += -1;
                    if (pending_frames <= 0)
                      break;
                    sprite_run_script(sprite);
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
    sprite->inner_left = sprite->x - (sprite->width / 2);
    sprite->inner_top = sprite->y - sprite->height;
    sprite->inner_right = sprite->inner_left + sprite->width + -1;
    sprite->inner_bottom = sprite->y + -1;
    *(WindowRect *)&sprite->left = *(WindowRect *)&sprite->inner_left;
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
void sprite_shift_clock(void *,int amount)
{
  Sprite *sprite;

  for (sprite = g_sprite_head; sprite != 0; sprite = sprite->next_sprite) {
    sprite->wake_time = sprite->wake_time - amount;
  }
}

/** @brief Runs the window events until the sprite's animation is finished.
 *  @note DOS VA 0x27589, 56 bytes. */
void sprite_wait_animation(int unused,int sprite)

{
  
  while( true ) {
    if ((sprite_get_flags(sprite) & 4) != 0) break;
    newwins_run_window_events((int)&g_main_window,(int)9);
    screen_update_frame();
  }
  return;
}

/** @brief The number of a sprite's animation.
 *  @note DOS VA 0x275d0, 34 bytes. */
int sprite_get_animation(Sprite *sprite)
{
  return sprite->animation;
}

/** @brief The scale of a sprite in 256ths.
 *  @note DOS VA 0x275f4, 34 bytes. */
int sprite_get_scale(Sprite *sprite)
{
  return sprite->scale;
}

/** @brief The height of a sprite on the screen.
 *  @note DOS VA 0x27618, 34 bytes. */
int sprite_get_height(Sprite *sprite)
{
  return sprite->height;
}

/** @brief The width of a sprite on the screen.
 *  @note DOS VA 0x2763c, 34 bytes. */
int sprite_get_width(Sprite *sprite)
{
  return sprite->width;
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
 *  @note DOS VA 0x2769f, 22 bytes. */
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
