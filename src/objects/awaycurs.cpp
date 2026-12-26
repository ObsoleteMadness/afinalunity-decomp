/** @file awaycurs.cpp */


#include "exit_codes.h"
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "awaycurs.h"
#include "awayteam.h"
#include "config.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "object.h"
#include "resmgr.h"
#include "sttng.h"
#include "talk.h"
#include "trace.h"
#include "util.h"
#include "string_casts.h"
#include "regions.h"
#include "screen_point.h"
#include "object_codes.h"
#define PARTY_SIZE 4                     /**< those who can stand in a room */
#define CURSOR_SIZE 32
#define SLOT_USE 2                       /**< places in g_cursor_images; the highlighted cursor follows each */
#define SLOT_TALK 4
#define SLOT_WALK 6
#define CURSOR_STACK_SIZE 20
#define CURSOR_SPARE_BYTES 20
#define SEARCH_RADIUS 10                 /**< pixels round a click in which a place to walk to is looked for */
#define FULL_SCALE 256                   /**< a walker's size at the front of a room, */
#define TOO_NEAR 300                     /**< and the size from which a corner's value is not believed */
#define ADVICE_SPEAKERS 10              /**< entries of g_advice_speakers */
#define NO_PATH_LENGTH 999999999        /**< longer than any path */
extern "C" void *g_cursor_shape;  /**< DOS 0x1583b8: the picture of the pointer */
/** The names that a line of advice may start with. [data] */
struct AdviceSpeaker { char *name; int id; };
extern AdviceSpeaker g_advice_speakers[ADVICE_SPEAKERS];  /**< DOS 0x159838 */
extern int g_away_cursor_mode;
extern int g_chatter_interval_sec;
extern int g_next_chatter_tick;

/** The plane through a walkable region: normal and offset. [asm] 0x3f888 */
struct RoomPlane { float x, y, z, offset; };
/** A corner of a walk region with the size of a person there. [asm] 0x3fa61 */
struct RoomCorner { int x, y, z; };

/** A cursor image header: size, hotspot and the pixel buffer (12 bytes, copied whole). */
struct CursorImage {
  short w;       /**< width in pixels */
  short h;       /**< height in pixels */
  short hot_x;   /**< hotspot x */
  short hot_y;   /**< hotspot y */
  void *pixels;  /**< pixel data */
};

/** Non-zero while an item is being laid out. [inf] (DOS 0x20feac) */
extern int g_window_item_busy;  /**< DOS 0x20feac */

/** Default cursor image record; awaycurs_set_cursor skips reinstalling it. [inf] (DOS 0x1583e8) */
extern unsigned short g_cursor_default_image[256];  /**< DOS 0x1583e8 */

/** Argument passed to unlock_data_region when changing the hardware cursor. [inf] (DOS 0x20fea4) */
extern int g_cursor_dpmi_arg;  /**< DOS 0x20fea4 */

/** Width of the pointer image. [asm] cursor_draw multiplies rows by it (DOS 0x1583a8) */
extern "C" int g_cursor_width;  /**< DOS 0x1583a8 */

/** Height of the pointer image. [asm] (DOS 0x1583ac) */
extern "C" int g_cursor_height;  /**< DOS 0x1583ac */

/** Hotspot column: cursor_draw subtracts it from the pointer position. [asm] (DOS 0x1583b0) */
extern "C" int g_cursor_hotspot_x;  /**< DOS 0x1583b0 */

/** Hotspot row. [asm] (DOS 0x1583b4) */
extern "C" int g_cursor_hotspot_y;  /**< DOS 0x1583b4 */

/** Allocated 0xc7c8-byte cursor bitmap store ("cursor"). [dec] (DOS 0x20fe9c) */
extern void *g_cursor_bitmaps;  /**< DOS 0x20fe9c */

/** The pictures of the turning wait cursor. [inf] (DOS 0x20fde8) */
extern CursorImage g_cursor_idle_images[15];  /**< DOS 0x20fde8 */

/** The plain pointer, as it was before the first cursor was set. [inf] (DOS 0x20feb0) */
extern CursorImage g_cursor_arrow;  /**< DOS 0x20feb0 */


extern CursorImage g_cursor_cur;  /**< DOS 0x20febc: the cursor being installed */
extern CursorImage g_cursor_saved;  /**< DOS 0x20fec8: copy of the installed cursor */

/** Cursor lock; -1 = unlocked. [inf] (DOS 0x1597cc) */
extern int g_away_locked_cursor;  /**< DOS 0x1597cc */

/** The verb and exit cursors, each plain and highlighted. [inf] (DOS 0x159888) */
extern CursorImage g_cursor_images[12];  /**< DOS 0x159888 */

/** Currently selected cursor slot. [inf] (DOS 0x20fea0) */
extern int g_cursor_current_slot;  /**< DOS 0x20fea0 */

/** Per-depth saved cursor state (dword array). [inf] (DOS 0x20ffc8) */
extern int g_cursor_stack_state[20];  /**< DOS 0x20ffc8 */

/** Cursor stack entries (stride 0xc, depth g_cursor_depth). [inf] (DOS 0x20fed8) */
extern CursorImage g_cursor_stack[20];  /**< DOS 0x20fed8 */

/** Non-zero when the cursor is hidden. [inf] (DOS 0x20fea8) */
extern byte g_cursor_hidden;  /**< DOS 0x20fea8 */


/** The cursor that the wait cursor replaced. [inf] (DOS 0x20fdd8) */
extern CursorImage g_cursor_idle_anim;  /**< DOS 0x20fdd8 */

/** Idle cursor animation frame, cycles modulo 0xf. [inf] (DOS 0x20fde4) */
extern int g_cursor_idle_frame;  /**< DOS 0x20fde4 */

/** Capacity of cursor buffer A (compared with the incoming count). [inf] (DOS 0x210018) */
extern int g_walk_whole_length;  /**< DOS 0x210018 */

/** Entry count stored for cursor buffer A. [inf] (DOS 0x21001c) */
extern int g_walk_whole_count;  /**< DOS 0x21001c */

/** Cursor buffer A (16-byte entries). [inf] (DOS 0x210028) */
extern SpriteWaypoint *g_walk_whole_path;  /**< DOS 0x210028 */

/** Source buffer copied (16-byte entries) into A and B. [inf] (DOS 0x21002c) */
extern SpriteWaypoint *g_walk_work_path;  /**< DOS 0x21002c */

/** Capacity of cursor buffer B. [inf] (DOS 0x210020) */
extern int g_walk_closest_length;  /**< DOS 0x210020 */

/** Entry count stored for cursor buffer B. [inf] (DOS 0x210024) */
extern int g_walk_closest_count;  /**< DOS 0x210024 */

/** Cursor buffer B (16-byte entries). [inf] (DOS 0x210030) */
extern SpriteWaypoint *g_walk_closest_path;  /**< DOS 0x210030 */
/* rand() (DOS 0xb1b57, clib3s.lib) is declared extern "C" in <stdlib.h>. */


/** @brief Chooses the hint section and the delay before the next hint; -1 keeps a value, -2 clears it. */
void awaycurs_set_hint_timer(int section,int seconds)
{
  int listed = -1;
  int length;

  if (section == -1 && seconds == -1) return;
  switch (section) {
  case HINT_CLEAR:
    g_away_cursor_mode = -1;
    break;
  case HINT_KEEP:
    break;
  default:
    g_away_cursor_mode = section;
    break;
  }
  switch (seconds) {
  case HINT_CLEAR:
    g_chatter_interval_sec = 0;
    return;
  case HINT_KEEP:
    awaycurs_find_hint(-1,*&g_vmstate->hintLevel,&length,&listed);
    if (listed == -1) {
      mono_print("Bad timer val in advice timer for %d\n",section);
      return;
    }
    seconds = listed;
  default:
    if (*&g_vmstate->hintLevel == 0 && g_difficulty == DIFFICULTY_NORMAL) {
      seconds <<= 1;
    }
    g_chatter_interval_sec = seconds;
    g_next_chatter_tick = g_game_clock + SECONDS(seconds);
  }
}

/** @brief Returns the current section of the hint file, -1 for none.
 *  @note DOS VA 0x3cdd5, 30 bytes. */
int awaycurs_get_hint_section(void)

{
  return g_away_cursor_mode;
}

/** @brief Finds a character in the current line of a text; 0 when the line ends first.
 *  @note DOS VA 0x3cdf3, 99 bytes. */
char * awaycurs_find_char_in_line(char *text,int wanted)

{
  while (*text != '\n' && *text != '\0') {
    if ((signed char)*text == wanted) {
      return text;
    }
    text++;
  }
  return ((signed char)*text == wanted) ? text : 0;
}

/** @brief Moves the read position to the next line; returns 0 at the end of the text.
 *  @note DOS VA 0x3ce56, 68 bytes. */
char *awaycurs_skip_line(char **cursor,char *end)

{
  for (;;) {
    if (*(*cursor)++ == '\n') {
      return *cursor;
    }
    if (*cursor >= end) {
      return 0;
    }
  }
}

/** @brief Finds a numbered section of a text file whose sections start with '#' lines; returns its first line or 0.
 *  @note DOS VA 0x3ce9a, 271 bytes. */
char *awaycurs_find_section(char *text,int section,char *end)

{
  char *cursor;

  cursor = text;
  while (atoi(cursor) != section) {
    if (awaycurs_skip_line(&cursor,end) == 0) {
      return 0;
    }
    while (awaycurs_find_char_in_line(cursor,'#') == 0x0) {
      if (strncmp(cursor,"EOF",3) == 0) {
        return 0;
      }
      if (awaycurs_skip_line(&cursor,end) == 0) {
        return 0;
      }
    }
    if (awaycurs_skip_line(&cursor,end) == 0) {
      return 0;
    }
    if (strncmp(cursor,"EOF",3) == 0) {
      return 0;
    }
  }
  if (awaycurs_skip_line(&cursor,end) == 0) {
    return 0;
  }
  return cursor;
}

/** @brief Finds a speaker's hint line for the current section of the hint file, at the given help level; returns its text, length and delay.
 *  @note DOS VA 0x3cfa9, 589 bytes. */
char * awaycurs_find_hint(int speaker,int level,int *length,int *seconds)
{
  char *line;
  char *end;
  int i;
  int skip;

  if (g_away_cursor_mode == -1) {
    return 0;
  }
  end = (char *)g_vmstate->advice + g_vmstate->adviceLength;
  line = awaycurs_find_section((char *)g_vmstate->advice,g_away_cursor_mode,end);
  if (line != 0) {
    *seconds = atoi(line);
    skip = level == 2;
    if (awaycurs_skip_line(&line,end) != 0) {
      i = 0;
      while (i != skip) {
        while (awaycurs_find_char_in_line(line,'~') == 0) {
          if (strncmp(line,"EOF",3) == 0 || awaycurs_skip_line(&line,end) == 0) {
            return 0;
          }
        }
        i++;
        if (awaycurs_skip_line(&line,end) == 0) {
          return 0;
        }
      }
      char *comma = awaycurs_find_char_in_line(line,',');
      if (comma == 0) {
        return 0;
      }
      while (*line != '#' && *line != '~') {
        for (i = 0; (uint)i < ADVICE_SPEAKERS; ++i) {
          if (strnicmp(line,g_advice_speakers[i].name,strlen(g_advice_speakers[i].name)) == 0) {
            if (g_advice_speakers[i].id == speaker) {
              comma++;
              while (*comma == ' ') {
                comma++;
              }
              *length = awaycurs_find_char_in_line(line,'\n') - comma - 1;
              return comma;
            }
            break;
          }
        }
        if (awaycurs_skip_line(&line,end) == 0 || (comma = awaycurs_find_char_in_line(line,',')) == 0) {
          return 0;
        }
      }
    }
  }
  return 0;
}

/** current away-team cursor mode (-1 = inactive). (DOS 0x20fdcc) */
extern int g_away_cursor_mode;  /**< DOS 0x20fdcc: current away-team cursor mode (-1 = inactive) */
/** idle chatter interval in seconds (0 = disabled). (DOS 0x20fdd0) */
extern int g_chatter_interval_sec;  /**< DOS 0x20fdd0: idle chatter interval in seconds (0 = disabled) */
/** next g_game_clock tick to trigger idle chatter. (DOS 0x20fdd4) */
extern int g_next_chatter_tick;  /**< DOS 0x20fdd4: next g_game_clock tick to trigger idle chatter */

enum { AWAYCURS_TICKS_PER_SECOND = SECONDS(1) };
/** @brief Periodic idle chatter trigger for away-team members: when the idle timer expires,
 *  picks a random away-team member who has an eligible idle remark and speaks it via talk_dispatch_line().
 *  @note [asm] DOS VA 0x3d1f6, 379 bytes. */
void awaycurs_idle_chatter(void)

{
  signed char party_ids[16];
  int unused_zero;
  int screen_x;
  int party_count;
  ListNode *crew_node;
  int chosen_idx;
  uint current_tick;
  Object *crew_obj;
  int remaining;
  int screen_y;

  if (g_chatter_interval_sec == 0 || g_away_cursor_mode == -1) {
    return;
  }
  current_tick = g_game_clock;
  if (current_tick < g_next_chatter_tick) {
    return;
  }
  unused_zero = 0;
  party_count = 0;
  for (crew_node = g_vmstate->awayTeam; crew_node != 0x0; crew_node = crew_node->next, party_count++) {
    crew_obj = (Object *)crew_node->data;
    party_ids[party_count] = crew_obj->id;
  }
  for (remaining = party_count - 1; remaining >= 0; --remaining) {
    chosen_idx = rand() % (remaining + 1);
    if (awaycurs_find_hint(party_ids[chosen_idx], g_vmstate->hintLevel, &screen_x, &screen_y) != 0) {
      break;
    }
    party_ids[chosen_idx] = party_ids[remaining];
  }
  if ((remaining >= 0) & (party_count == PARTY_SIZE)) {
    crew_obj = object_find(party_ids[chosen_idx]);
    if (crew_obj != 0x0) {
      talk_dispatch_line(g_vmstate->world, crew_obj, party_ids[chosen_idx], "!0", -1, -1, -1);
    }
  }
  g_next_chatter_tick = g_game_clock + g_chatter_interval_sec * AWAYCURS_TICKS_PER_SECOND;
}

/** @brief Makes a picture the mouse pointer; its memory is locked while it is in use. */
void awaycurs_set_cursor(CursorImage *record)

{
  mouse_hide();
  if (g_cursor_shape != g_cursor_default_image) {
    unlock_data_region(g_cursor_shape,g_cursor_dpmi_arg);
  }
  g_cursor_width = record->w;
  g_cursor_height = record->h;
  g_cursor_hotspot_x = record->hot_x;
  g_cursor_hotspot_y = record->hot_y;
  g_cursor_shape = record->pixels;
  g_cursor_dpmi_arg = g_cursor_width * g_cursor_height * 2;
  if (g_cursor_shape != g_cursor_default_image) {
    lock_data_region(g_cursor_shape,g_cursor_dpmi_arg);
  }
  mouse_show();
  return;
}

/** cursor.dat: 12 pictures of 23 x 37; waitcurs.dat: 15 of 32 x 32.  Each has a 4-byte size, then one byte per pixel; unpacked it is two. */
#define CURSOR_COUNT 12
#define CURSOR_PIXELS (23 * 37)
#define WAIT_CURSOR_COUNT 15
#define WAIT_CURSOR_PIXELS (32 * 32)

/** @brief Copies the current cursor (hot spot, size and picture) to a cursor record.
 *  @note DOS VA 0x3d42f, 84 bytes. */
void awaycurs_save_cursor(CursorImage *record)

{
  record->w = g_cursor_width;
  record->h = g_cursor_height;
  record->hot_x = g_cursor_hotspot_x;
  record->hot_y = g_cursor_hotspot_y;
  record->pixels = g_cursor_shape;
  return;
}

void awaycurs_load_cursors(void)

{
  int slot;
  int size;
  void *words;
  char *file;
  char *picture;
  
  g_cursor_bitmaps = mem_alloc((CURSOR_COUNT * CURSOR_PIXELS + WAIT_CURSOR_COUNT * WAIT_CURSOR_PIXELS) * sizeof(short),"cursor","..\\objects\\awaycurs.cpp",0x80);
  if (g_cursor_bitmaps != 0) {
    words = g_cursor_bitmaps;
    file = (char *)resmgr_load("cursor.dat",&size);
    picture = file;
    for (slot = 0; slot < CURSOR_COUNT; slot++) {
      g_cursor_images[slot].pixels = words;
      image_to_masked_words(picture,g_cursor_images[slot].pixels);
      picture = picture + 2 * sizeof(short) + CURSOR_PIXELS;
      words = (void *)((intptr)words + CURSOR_PIXELS * sizeof(short));
    }
    resmgr_free(file);
    file = (char *)resmgr_load("waitcurs.dat",&size);
    picture = file;
    for (slot = 0; slot < WAIT_CURSOR_COUNT; slot++) {
      g_cursor_idle_images[slot].pixels = words;
      g_cursor_idle_images[slot].w = CURSOR_SIZE;
      g_cursor_idle_images[slot].h = CURSOR_SIZE;
      g_cursor_idle_images[slot].hot_x = 0x10;
      g_cursor_idle_images[slot].hot_y = 0x10;
      image_to_masked_words(picture,g_cursor_idle_images[slot].pixels);
      picture = picture + 2 * sizeof(short) + WAIT_CURSOR_PIXELS;
      words = (void *)((intptr)words + WAIT_CURSOR_PIXELS * sizeof(short));
    }
    resmgr_free(file);
    g_cursor_arrow.w = g_cursor_width;
    g_cursor_arrow.h = g_cursor_height;
    g_cursor_arrow.hot_x = g_cursor_hotspot_x;
    g_cursor_arrow.hot_y = g_cursor_hotspot_y;
    g_cursor_arrow.pixels = g_cursor_shape;
  }
  return;
}

/** @brief Frees the cursor pictures and restores the previous cursor.
 *  @note DOS VA 0x3d61a, 119 bytes. */
void awaycurs_free_cursors(void)

{
  if (g_cursor_bitmaps != 0) {
    mem_free(g_cursor_bitmaps,"..\\objects\\awaycurs.cpp",0xae);
    g_cursor_bitmaps = 0;
    if (g_cursor_cur.pixels != 0) {
      mem_free(g_cursor_cur.pixels,"..\\objects\\awaycurs.cpp",0xb3);
      g_cursor_cur.pixels = 0;
    }
    awaycurs_set_cursor(&g_cursor_arrow);
  }
  return;
}

void awaycurs_select_cursor(int kind,int highlighted)

{
  int slot;
  CursorImage *entry;
  switch (kind) {
  case VERB_LOOK:
    slot = 0;
    break;
  case VERB_USE:
    slot = SLOT_USE;
    if (g_away_locked_cursor != -1) return;
    break;
  case VERB_TALK:
    slot = SLOT_TALK;
    break;
  case VERB_WALK:
    slot = SLOT_WALK;
    break;
  case CURSOR_EXIT_0:
  case CURSOR_EXIT_1:
  case CURSOR_EXIT_2:
  case CURSOR_EXIT_3:
    slot = kind;
    break;
  case CURSOR_ARROW:
    awaycurs_set_cursor(&g_cursor_arrow);
    return;
  }
  if (highlighted != 0) {
    slot++;
  }
  entry = &g_cursor_images[slot];
  if (slot == g_cursor_current_slot && g_cursor_shape == entry->pixels) {
  } else {
    g_cursor_current_slot = slot;
    awaycurs_set_cursor(entry);
  }
  return;
}

/** depth of the pushed-cursor stack (signed). (DOS 0x20fed4) */
extern int g_cursor_depth;  /**< DOS 0x20fed4: depth of the pushed-cursor stack (signed) */

/** @brief Push (push > 0) or pop (push == 0) the cursor stack, saving/restoring the idle timer; returns the depth.
 *  @note DOS VA 0x3d791 [asm]. */
int awaycurs_cursor_stack(int push)

{
  if (push > 0) {
    if (g_cursor_depth >= CURSOR_STACK_SIZE) {
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
    }
    g_cursor_stack_state[g_cursor_depth] = g_window_item_busy;
    g_window_item_busy = 0;
    awaycurs_save_cursor(&g_cursor_stack[g_cursor_depth++]);
    if (g_cursor_arrow.pixels != 0) {
      awaycurs_set_cursor(&g_cursor_arrow);
    }
  }
  else {
    if (push == 0) {
      if (0 < g_cursor_depth) {
        g_cursor_depth = g_cursor_depth + -1;
        if (g_cursor_stack[g_cursor_depth].pixels != 0) {
          awaycurs_set_cursor(&g_cursor_stack[g_cursor_depth]);
        }
        g_window_item_busy = g_cursor_stack_state[g_cursor_depth];
        if (g_window_item_busy != 0 && !g_cursor_hidden) {
          g_window_item_busy = 0;
        }
      }
    }
  }
  return g_cursor_depth;
}

/** the cursor being installed. (DOS 0x20febc) */
/** copy of the installed cursor. (DOS 0x20fec8) */

/** @brief Build and install the away-team cursor from sprite sprite (0 restores the default arrow).
 *  @note DOS VA 0x3d89d [asm]. */
void awaycurs_install_cursor(Sprite *sprite,int locked_item)

{
  void *picture;
  int hot_y;
  int hot_x;
  ScreenPoint *hot_spot;
  char *pixels;
  int i;

  if (g_cursor_cur.pixels != 0) {
    for (i = 0; i < g_cursor_depth; i = i + 1) {
      if (g_cursor_stack[i].pixels == g_cursor_cur.pixels) {
        g_cursor_stack[i].pixels = 0;
      }
    }
    mem_free(g_cursor_cur.pixels,"..\\objects\\awaycurs.cpp",0x12e);
    g_cursor_cur.pixels = 0;
  }
  g_away_locked_cursor = locked_item;
  if (sprite != 0) {
    if ((sprite->get_width() < 5) || (sprite->get_height() < 5)) {
      sprite->step_script();
      if ((sprite->get_width() <= 5) || (sprite->get_height() <= 5)) {
        sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
      }
    }
    hot_spot = (ScreenPoint *)sprite->get_hot_spot();
    g_cursor_cur.w = sprite->get_width();
    g_cursor_cur.h = sprite->get_height();
    if (hot_spot->x != (short)0) {
      hot_x = hot_spot->x;
    }
    else {
      hot_x = sprite->get_width() / 2;
    }
    g_cursor_cur.hot_x = hot_x;
    if (hot_spot->y != (short)0) {
      hot_y = hot_spot->y;
    }
    else {
      hot_y = sprite->get_height() / 2;
    }
    g_cursor_cur.hot_y = hot_y;
    g_cursor_cur.pixels = mem_alloc(g_cursor_cur.w * g_cursor_cur.h * 2,"cursor image","..\\objects\\awaycurs.cpp",0x140);
    if (g_cursor_cur.pixels == 0) {
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
    }
    pixels = sprite->get_pixels();
    if (pixels == 0) {
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
    }
    picture = util_alloc_zeroed_array(size_t(g_cursor_cur.w * g_cursor_cur.h + CURSOR_SPARE_BYTES),"..\\objects\\awaycurs.cpp",0x147);
    image_unpack(g_cursor_cur.w,g_cursor_cur.h,pixels,picture);
    image_to_masked_words(picture,g_cursor_cur.pixels);
    awaycurs_set_cursor(&g_cursor_cur);
    g_cursor_saved = g_cursor_cur;
    util_free(picture);
  }
  else {
    if (g_cursor_arrow.pixels == 0) {
      awaycurs_save_cursor(&g_cursor_arrow);
    }
    g_cursor_saved.pixels = 0;
    awaycurs_set_cursor(&g_cursor_arrow);
  }
}

void awaycurs_idle_cursor_timer(unsigned char mode)

{
  switch (mode) {
  case IDLE_CURSOR_SHOW:
    if ((char)g_cursor_hidden != (char)0) {
      awaycurs_set_cursor(&g_cursor_idle_anim);
      g_cursor_hidden = 0;
    }
    g_window_item_busy = 0;
    break;
  case IDLE_CURSOR_START:
    if (g_window_item_busy == 0) {
      g_window_item_busy = g_game_clock + 100;
    }
    break;
  case IDLE_CURSOR_CHECK:
    if (g_window_item_busy != 0 && g_window_item_busy < g_game_clock && mouse_is_visible()) {
          if ((char)g_cursor_hidden == (char)0) {
            awaycurs_save_cursor(&g_cursor_idle_anim);
            g_cursor_hidden = 1;
          }
          g_window_item_busy = g_game_clock + 100;
          g_cursor_idle_frame = (g_cursor_idle_frame + 1) % 0xf;
          awaycurs_set_cursor(&g_cursor_idle_images[g_cursor_idle_frame]);
    }
    break;
  }
}

/** @brief Returns the address of the sprite's picture (+0x58).
 *  @note DOS VA 0x3dc90, 31 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
char *Sprite::get_pixels()

{
  return (char *)this->image;
}

/** @brief Returns the address of the sprite's hot spot (+0x64).
 *  @note DOS VA 0x3dcb0, 31 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
short *Sprite::get_hot_spot()

{
  return &this->mouth_x;
}

/** @brief Closest point on a segment (clamped projection) and its distance
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3dcd0, 374 bytes. */
int awaycurs_dist_to_segment(int x1,int y1,int x2,int y2,int px,int py,
                int *near_x,int *near_y)

{
  double unused_v;
  double u;
  double len2;
  int d;

  d = x2 - x1;
  len2 = d * d;
  d = y2 - y1;
  len2 = (d * d) + len2;
  u = ((y1 - py) * (y1 - y2) - (x1 - px) * (x2 - x1)) / len2;
  unused_v = ((y1 - py) * (x2 - x1) - (x1 - px) * (y2 - y1)) / len2;
  if (0.0 > u) {
    *near_x = x1;
    *near_y = y1;
  }
  else {
    if (u > 1.0) {
      *near_x = x2;
      *near_y = y2;
    }
    else {
      *near_x = (x2 - x1) * u + x1;
      *near_y = (y2 - y1) * u + y1;
    }
  }
  d = *near_x - px;
  len2 = d * d;
  d = *near_y - py;
  len2 = (d * d) + len2;
  return sqrt(len2);
}

/** @brief Segment/segment intersection (returns -1,-1 for none)
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3de46, 322 bytes. */
void awaycurs_segment_intersect(int ax1,int ay1,int ax2,int ay2,int bx1,int by1,
                 int bx2,int by2,int *hit_x,int *hit_y)

{
  float det;
  float num_u;
  float num_t;
  float u;
  float t;

  det = (ax2 - ax1) * (by2 - by1) - (ay2 - ay1) * (bx2 - bx1);
  num_u = (ay1 - by1) * (bx2 - bx1) - (ax1 - bx1) * (by2 - by1);
  num_t = (ay1 - by1) * (ax2 - ax1) - (ax1 - bx1) * (ay2 - ay1);
  if (det == 0.0f) {
    *hit_x = 0xffffffff;
    *hit_y = 0xffffffff;
  }
  else {
    u = num_u / det;
    t = num_t / det;
    if ((((0.0f > u) || (1.0f < u)) || (0.0f > t)) || (1.0f < t)) {
      *hit_x = 0xffffffff;
      *hit_y = 0xffffffff;
    }
    else {
      *hit_x = (ax2 - ax1) * u + ax1;
      *hit_y = (ay2 - ay1) * u + ay1;
    }
  }
  return;
}

/** @brief Distance between two points.
 *  @note DOS VA 0x3df88, 93 bytes. */
int awaycurs_distance(int x1,int y1,int x2,int y2)

{
  int dx;
  int dy;
  int sum;

  dx = x2 - x1;
  dy = y2 - y1;
  sum = dx * dx + dy * dy;
  return sqrt(sum);
}

/** Make (x, y) a cell inside the screen's walk region (screen +4: a count byte at +3, then 6-byte cells of
 *  short id, x, y from +2). A listed cell is kept; otherwise the nearest cell within 10 steps that
 *  awaycurs_point_in_polygon accepts replaces it.
 *  @return 1, or 0 when none is found.
 *  @note DOS VA 0x3dfe5 [asm]. */
int awaycurs_snap_to_region_cell(int *x, int *y, ScreenRegion *region)
{
  int i;
  int dx;
  int dy;
  int tx;
  int ty;

  for (i = 0; region->shape->count > i; ++i)
    if (region->shape->points[i].x == *x && region->shape->points[i].y == *y)
      return 1;
  for (i = 1; i <= SEARCH_RADIUS; ++i)
    for (dx = -i; dx <= i; ++dx)
      for (dy = -i; dy <= i; ++dy) {
        tx = *x + dx;
        ty = *y + dy;
        if (awaycurs_point_in_polygon(region->shape, tx, ty) != 0) {
          *x = tx;
          *y = ty;
          return 1;
        }
      }
  mono_print("Didn't find region.\n");
  return 0;
}

/** @brief Moves a point to the nearest edge of an open walk region and returns that region.
 *  @note DOS VA 0x3e100, 425 bytes. */
ScreenRegion *awaycurs_nearest_region_edge(int *x_ptr,int *y_ptr)

{
  int i;
  int j;
  ScreenRegions *list;
  ScreenRegion *region;
  ScreenRegion *best;
  int best_dist;
  int dist;
  int x;
  int y;
  signed char *flag;

  list = g_vmstate->screenData;
  region = 0x0;
  best = 0x0;
  x = *x_ptr;
  y = *y_ptr;
  best_dist = NO_PATH_LENGTH;
  i = 0;
  for (; i < list->count; ++i) {
    int out_x;
    int out_y;

    flag = regions_flag_ptr(list->regions[i].id);
    if ((flag != 0x0) && (*flag == 1)) {
      region = &list->regions[i];
      for (j = 0; j < region->shape->count; ++j) {
        dist = awaycurs_dist_to_segment(region->shape->points[j].x,region->shape->points[j].y,region->shape->points[(j + 1) % region->shape->count].x,region->shape->points[(j + 1) % region->shape->count].y,*x_ptr,*y_ptr,&out_x,&out_y);
        if (dist < best_dist) {
          best_dist = dist;
          x = out_x;
          y = out_y;
          best = region;
          awaycurs_snap_to_region_cell(&x,&y,best);
        }
      }
    }
  }
  *x_ptr = x;
  *y_ptr = y;
  return best;
}

/** @brief Adds points to a path so that it goes round the standing people between its last point and the goal; returns how many.
 *  @note DOS VA 0x3e2a9, 947 bytes. */
int awaycurs_avoid_walkers(SpriteWaypoint *path,int *count,int to_x,int to_y,int *depth,int walker_id)
{
  Object *walker;
  Object *nearest;
  int hit_x;
  int hit_y;
  int best_distance;
  int distance;
  int best_x;
  int best_y;
  int x;
  int y;
  int left;
  int right;
  int best_depth;
  int from_x;
  int from_y;
  int added;
  signed char *flag;
  ListNode *node;
  ListNode *more;
  ListNode *obstacles;

  added = 0;
  node = g_vmstate->awayTeam;
  more = g_vmstate->lists[L_SCALED];
  obstacles = 0;
  while (1) {
    if (node == 0) {
      if (more == 0) break;
      node = more;
      more = 0;
    }
    else {
      obstacles = lists_push_front(obstacles,node->data);
      node = node->next;
    }
  }
  while (1) {
    best_distance = NO_PATH_LENGTH;
    nearest = 0;
    from_x = path[*count - 1].x;
    from_y = path[*count - 1].y;
    for (node = obstacles; node != 0; node = node->next) {
      walker = (Object *)node->data;
#if defined(FIX_1995_BUGS)
      if (!walker->sprite) continue;      /* carried when the game was saved; DOS reads address 0xf0 */
#endif
      if (walker->id == walker_id || walker->sprite->has_path() != 0) continue;
      left = walker->x - walker->width / 2;
      right = walker->x + walker->width / 2;
      if (to_x < left || to_x > right) continue;
      awaycurs_segment_intersect(from_x,from_y,to_x,to_y,left,walker->y,right,walker->y,&hit_x,&hit_y);
      if (hit_x != -1) {
        distance = (hit_x - from_x) * (hit_x - from_x) + (hit_y - from_y) * (hit_y - from_y);
        if (distance < best_distance) {
          if (abs(to_x - left) < abs(to_x - right)) {
            x = left - 1;
            if (abs(walker->y - 1 - to_y) < abs(walker->y + 1 - to_y)) {
              y = walker->y - 1;
            }
            else {
              y = walker->y + 1;
            }
          }
          else {
            x = right + 1;
            if (abs(walker->y - 1 - to_y) < abs(walker->y + 1 - to_y)) {
              y = walker->y - 1;
            }
            else {
              y = walker->y + 1;
            }
          }
          if (from_x != x || from_y != y) {
            ScreenRegion *region = awaycurs_find_region_at(x,y,REGION_WALKABLE_ONLY);
            if (region != 0) {
              flag = regions_flag_ptr(region->id);
              if (flag != 0 && *flag == 1) {
                nearest = walker;
                best_distance = distance;
                best_x = x;
                best_y = y;
                best_depth = region->id;
              }
              else {
                best_depth = *depth;
              }
            }
            else {
              best_depth = *depth;
            }
          }
        }
      }
    }
    if (best_distance != NO_PATH_LENGTH) {
      obstacles = lists_remove(obstacles,nearest);
      if (path[*count - 1].x != best_x || path[*count - 1].y != best_y) {
        path[*count].region = (signed char)best_depth;
        *depth = best_depth;
        path[*count].x = best_x;
        path[*count].y = best_y;
        ++*count;
        added++;
      }
    }
    else {
      path[*count].region = *(signed char *)depth;
      break;
    }
  }
  lists_free(obstacles,0);
  return added;
}

/** @brief Adds a point to a walk path, going round other walkers, and sets the facing of each step; returns the points added.
 *  @note DOS VA 0x3e65c, 311 bytes. */
int awaycurs_path_append(SpriteWaypoint *path,int *length,int x,int y,int region,
                int person)

{
  int start;
  int j;
  int count;

  if (*length > 1) {
    if (path[*length - 1].x == x && path[*length - 1].y == y) {
        path[*length - 1].region = (signed char)region;
      return 0;
    }
  }
  start = *length - 1;
  count = awaycurs_avoid_walkers(path,length,x,y,&region,person);
  path[*length].region = (signed char)region;
  path[*length].x = x;
  path[*length].y = y;
  (*length)++;
  count++;
#if defined(FIX_1995_BUGS)                 /* the original takes the first point's facing from what is ahead of the path */
  if (start == 0) start = 1;
#endif
  for (j = start; j < *length; ++j) {
    path[j].direction = (signed char)awayteam_facing_for_step(path[j - 1].x, path[j - 1].y, path[j].x, path[j].y);
  }
  return count;
}


/** Keeps the path found when it is the shortest that arrives. */
#define KEEP_WHOLE_PATH() \
  if (length < g_walk_whole_length) { \
    g_walk_whole_length = length; \
    g_walk_whole_count = *count; \
    memcpy(g_walk_whole_path, g_walk_work_path, *count * sizeof(SpriteWaypoint)); \
  }

/** Goes by the end of the edge that makes the shorter way. */
#define TAKE_NEARER_CORNER() \
  int by_first; \
  int by_second; \
  by_first = awaycurs_distance(path[*count - 1].x, path[*count - 1].y, x1, y1); \
  by_first += awaycurs_distance(x1, y1, to_x, to_y); \
  by_second = awaycurs_distance(path[*count - 1].x, path[*count - 1].y, x2, y2); \
  by_second += awaycurs_distance(x2, y2, to_x, to_y); \
  if (by_first < by_second) { \
    x = x1; \
    y = y1; \
  } \
  else { \
    x = x2; \
    y = y2; \
  }

/** Where the straight way to the goal crosses an edge of the region; negative when it does not. */
#define CROSS_EDGE(edge_, x, y) \
  x1 = region->shape->points[edge_].x; \
  y1 = region->shape->points[edge_].y; \
  x2 = region->shape->points[(edge_ + 1) % region->shape->count].x; \
  y2 = region->shape->points[(edge_ + 1) % region->shape->count].y; \
  awaycurs_segment_intersect(path[*count - 1].x, path[*count - 1].y, to_x, to_y, x1, y1, x2, y2, &x, &y)

/** The neighbours of a walk region, behind its points: which region each one is, and the edge they share. */
struct RegionLinks {
  signed char count;
  struct { signed char region, edge; } link[1];
};

/** @brief Searches the walk regions, depth first, for the shortest path to a point.
 *  The shortest complete path is left in g_walk_whole_path; if there is none, g_walk_closest_path has the one that ends nearest to the point.
 *  @param region where the path has got to, @param target the region of the point (to_x, to_y).
 *  @param path the steps so far, *count of them; put back before it returns.
 *  @return 1 when the target region was reached from this region itself.
 *  @note DOS VA 0x3e793, 2308 bytes. */
int awaycurs_search_regions(ScreenRegion *region, ScreenRegion *target, int depth, int *count, SpriteWaypoint *path, int to_x, int to_y, int person)
{
  int i;
  int j;
  int next;
  int x;
  int y;
  int x1;
  int y1;
  int x2;
  int y2;
  int added;
  int length;
  int result;
  int *flag;
  ScreenRegions *regions;
  RegionLinks *links;
  int extended;

  regions = g_vmstate->screenData;
  links = (RegionLinks *)&region->shape->points[region->shape->count];
  added = 0;
  if (region->id == target->id) {
    flag = (int *)regions_flag_ptr(target->id);
    if (flag == 0 || (*flag & 1) == 0) {
      return 0;
    }
    added = awaycurs_path_append(path, count, to_x, to_y, target->id, person);
    length = 0;
    for (i = 0; i < *count - 1; ++i) {
      length += awaycurs_distance(path[i].x, path[i].y, path[i + 1].x, path[i + 1].y);
    }
    KEEP_WHOLE_PATH();
    *count -= added;
    return 1;
  }
  for (i = 0; i < links->count; ++i) {
    if (links->link[i].region == target->id) {
      CROSS_EDGE(links->link[i].edge, x, y);
      if (x < 0 || y < 0) {
        TAKE_NEARER_CORNER();
        added += awaycurs_path_append(path, count, x, y, target->id, person);
      }
      added += awaycurs_path_append(path, count, to_x, to_y, target->id, person);
      length = 0;
      for (j = 0; j < *count - 1; ++j) {
        length += awaycurs_distance(path[j].x, path[j].y, path[j + 1].x, path[j + 1].y);
      }
      KEEP_WHOLE_PATH();
      *count -= added;
      return 1;
    }
  }
  for (i = 0; i < links->count; ++i) {
    next = regions_find_index(links->link[i].region);
    if (next >= 0) {
      if (regions->regions[next].shape->visited == '\0') {
        CROSS_EDGE(links->link[i].edge, x, y);
        if (x < 0 || y < 0) {
          TAKE_NEARER_CORNER();
        }
        awaycurs_snap_to_region_cell(&x, &y, &regions->regions[next]);
        flag = (int *)regions_flag_ptr(regions->regions[next].id);
        if (flag != 0 && (*flag & 1) != 0) {
          region->shape->visited = depth + 1;
          added = awaycurs_path_append(path, count, x, y, regions->regions[next].id, person);
          length = awaycurs_distance(x, y, to_x, to_y);
          if (length < g_walk_closest_length) {
            g_walk_closest_length = length;
            g_walk_closest_count = *count;
            memcpy(g_walk_closest_path, g_walk_work_path, *count * sizeof(SpriteWaypoint));
          }
          if (regions->regions[next].shape->count >= 0) {
            result = awaycurs_search_regions(&regions->regions[next], target, depth + 1, count, path, to_x, to_y, person);
          }
          *count -= added;
          region->shape->visited = 0;
        }
      }
    }
    else {
      mono_print("Couldn\'t find region\n");
    }
  }
  extended = 0;
  for (j = 0; j < region->shape->count; ++j) {
    x1 = region->shape->points[j].x;
    y1 = region->shape->points[j].y;
    length = awaycurs_distance(x1, y1, to_x, to_y);
    if (length < g_walk_closest_length) {
      g_walk_closest_length = length;
      memcpy(g_walk_closest_path, g_walk_work_path, *count * sizeof(SpriteWaypoint));
      g_walk_closest_count = *count;
      if (awaycurs_snap_to_region_cell(&x1, &y1, region) != 0) {
        extended = 1;
        g_walk_closest_path[*count].x = x1;
        g_walk_closest_path[*count].y = y1;
        g_walk_closest_path[*count].region = (signed char)region->id;
        g_walk_closest_path[*count].direction = (signed char)awayteam_facing_for_step(g_walk_closest_path[*count - 1].x, g_walk_closest_path[*count - 1].y, g_walk_closest_path[*count].x, g_walk_closest_path[*count].y);
      }
    }
  }
  if (extended != 0) {
    g_walk_closest_count++;
  }
  return 0;
}

/** @brief Snaps a point into the walk region with the given number; 1 when that worked.
 *  @note DOS VA 0x3f097, 102 bytes. */
bool awaycurs_point_in_region(int *x_ptr,int *y_ptr,int region)

{
  int idx;
  ScreenRegions *regions;

  regions = g_vmstate->screenData;
  idx = regions_find_index(region);
  if (idx >= 0) {
    if (awaycurs_snap_to_region_cell(x_ptr,y_ptr,&regions->regions[idx])) {
      return 1;
    }
  }
  return 0;
}

/** @brief Plans a walk from one point to another over the screen's walk regions.
 *  @note DOS VA 0x3f0fd, 743 bytes. */
void awaycurs_plan_path(int from_x,int from_y,int to_x,int to_y,
                 int *length,void *path,Object *walker)

{
  ScreenRegion *target;
  ScreenRegion *source;
  ScreenRegions *regions;
  SpriteWaypoint closest [64];
  SpriteWaypoint work [64];
  int i;
  int region;
  
  g_walk_whole_path = (SpriteWaypoint *)path;
  g_walk_work_path = work;
  g_walk_whole_count = 0;
  g_walk_whole_length = NO_PATH_LENGTH;
  *length = 0;
  g_walk_closest_path = closest;
  g_walk_closest_length = NO_PATH_LENGTH;
  g_walk_closest_count = 0;
  regions = g_vmstate->screenData;
  if (regions != 0x0) {
    for (i = 0; i < regions->count; i = i + 1) {
      regions->regions[i].shape->visited = 0;
    }
    source = 0x0;
    region = -1;
    if (walker->sprite != 0x0) {
      region = walker->sprite->get_region();
    }
    if (region != -1) {
      if (awaycurs_point_in_region(&from_x,&from_y,region)) {
        source = &regions->regions[regions_find_index(region)];
      }
    }
    if (source == 0x0) {
      if (walker->region != -1) {
        if (awaycurs_point_in_region(&from_x,&from_y,walker->region)) {
          source = &regions->regions[regions_find_index(walker->region)];
        }
      }
    }
    if ((source == 0x0) || (walker->id < CREW_ID_LIMIT && (*regions_flag_ptr(source->id) != 1))) {
      source = awaycurs_find_region_at(from_x,from_y,REGION_NEAREST);
    }
    if (source != 0x0) {
      target = awaycurs_find_region_at(to_x,to_y,REGION_WALKABLE_ONLY);
      if (target == 0x0) {
        target = awaycurs_nearest_region_edge(&to_x,&to_y);
      }
      work[*length].x = from_x;
      work[*length].y = from_y;
      work[*length].region = (signed char)source->id;
      work[*length].direction = WALK_TO_VIEWER;
      *length = *length + 1;
      if (source->shape->count >= 0) {
        awaycurs_search_regions(source,target,1,length,work,to_x,to_y,walker->id);
      }
      if (g_walk_whole_count == 0) {
        memcpy(g_walk_whole_path,closest,g_walk_closest_count << 4);
        *length = g_walk_closest_count;
      }
      else {
        *length = g_walk_whole_count;
      }
    }
    else {
      mono_print("No src region found.\n");
    }
  }
  return;
}

/** @brief Point in polygon, even-odd rule with an edge-crossing test
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x134d8c.
 *  @note DOS VA 0x3f3e4, 301 bytes. */
int awaycurs_point_in_polygon(RegionShape *polygon,int x,int y)

{
  int i;
  int previous;
  int inside;

  inside = 0;
  i = 0;
  previous = polygon->count - 1;
  for (; i < polygon->count; previous = i++) {
    if ((((polygon->points[i].y <= y) && (y < polygon->points[previous].y)) || (polygon->points[previous].y <= y && (y < polygon->points[i].y))) && (x < polygon->points[i].x + ((y - polygon->points[i].y) * (polygon->points[previous].x - polygon->points[i].x)) / (polygon->points[previous].y - polygon->points[i].y))) {
      inside = !inside;
    }
  }
  return inside;
}

/** @brief Finds the region under a point. Mode 0: a type-1 region that contains it. Mode 1: also a type-0 region. Mode 2: first a type-1 region, otherwise the nearest region within a 10-pixel box, searched in growing rings 1..10
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x134ea8.
 *  @note DOS VA 0x3f511, 676 bytes. */
#pragma pack(1)
#pragma pack()
/** @brief Finds the walk region at a point; the mode says whether closed regions and the 10 pixels around count. */
ScreenRegion *awaycurs_find_region_at(int px,int py,signed char mode)
{
  int j;
  int y;
  int x;
  int dy;
  int dx;
  ScreenRegion *best;
  signed char *f;
  ScreenRegion *cand;
  int i;
  ScreenRegions *p;
  p = g_vmstate->screenData;
  if (p == 0)
    return 0;
  if (((char)mode) == (char)REGION_WALKABLE_ONLY) {
    cand = 0;
    for (i = 0; p->count > i; ++i) {
      f = regions_flag_ptr(p->regions[i].id);
      if (f != 0) {
        if (*f == 1) {
          if (awaycurs_point_in_polygon(p->regions[i].shape, px, py) != 0)
            return &p->regions[i];
        }
      }
    }
    return 0;
  }
  cand = 0;
  for (i = 0; p->count > i; ++i) {
    f = regions_flag_ptr(p->regions[i].id);
    if (f != 0) {
      if (awaycurs_point_in_polygon(p->regions[i].shape, px, py) != 0) {
        if (*f == 1)
          return &p->regions[i];
        if (*f == 0)
          cand = &p->regions[i];
      }
    }
  }
  if (((char)mode) == (char)REGION_AT_POINT)
    return cand;
  cand = 0;
  best = 0;
  for (i = 1; i <= SEARCH_RADIUS; ++i) {
    for (dx = -i; dx <= i; ++dx) {
      for (dy = -i; dy <= i; ++dy) {
        x = px + dx;
        y = py + dy;
        for (j = 0; p->count > j; ++j) {
          if (awaycurs_point_in_polygon(p->regions[j].shape, x, y) != 0) {
            f = regions_flag_ptr(p->regions[j].id);
            if (f != 0) {
              if (*f == 1) {
                cand = &p->regions[j];
                return cand;
              }
              if (best == 0)
                best = &p->regions[j];
            }
          }
        }
      }
    }
  }
  if (cand == 0 && best != 0)
    cand = best;
  return cand;
}

/** @brief Looks up where person n stands for one of an entrance's four positions. */
void awaycurs_entrance_position(int screen,int entrance,int slot,int *out_x,int *out_y)

{
  WorldEntrances *list;
  ScreenEntrances *info;
  int i;

  list = g_vmstate->screens;
  for (i = 0; list->count > i; ++i) {
    if (list->screens[i].screen == screen) {
      info = list->screens[i].entrances;
      if ((entrance < info->count) && (slot < PARTY_SIZE)) {
        *out_x = info->entrances[entrance].places[slot].x;
        *out_y = info->entrances[entrance].places[slot].y;
      }
      else {
        mono_print("Bad slot/position in screen info");
      }
      return;
    }
  }
  mono_print("Cannot find entrance\n");
}

/** Evaluate the region's depth plane at the sprite's position. DOS 0x3f888 [asm]. */
int awaycurs_region_depth(void *coordinates, int count, int x, int y)
{
  int i;
  RoomPlane plane;
  Vec3f sum;
  float length;
  RoomCorner *a;
  RoomCorner *b;
  Vec3f normal;

  normal.x = 0;
  normal.y = 0;
  normal.z = 0;
  sum.x = 0;
  sum.y = 0;
  sum.z = 0;
  for (i = 0; i < count; ++i) {
    a = (RoomCorner *)((intptr)coordinates + i * sizeof(RoomCorner));
    b = (RoomCorner *)((intptr)coordinates + (i + 1) % count * sizeof(RoomCorner));
    normal.x += (a->y - b->y) * (a->z + b->z);
    normal.y += (a->z - b->z) * (a->x + b->x);
    normal.z += (a->x - b->x) * (a->y + b->y);
    sum.x += a->x;
    sum.y += a->y;
    sum.z += a->z;
  }
  length = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
  if (0.0f > length) {
    length = 0;
  }
  length = sqrt(length);
  plane.x = normal.x / length;
  plane.y = normal.y / length;
  plane.z = normal.z / length;
  length = count * length;
  plane.offset = (int)-(sum.x * normal.x + sum.y * normal.y + sum.z * normal.z) / length;
  return (int)(-plane.offset - x * plane.x - y * plane.y) / plane.z;
}

/** @brief The same lookup, also returning the region id and a **depth scale**
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x135540.
 *  @note DOS VA 0x3fa61, 342 bytes. */
int awaycurs_depth_scale_at(signed char kind,int x,int y,dword *region_id,int *scale)
{
  ScreenRegions *regions = g_vmstate->screenData;
  ScreenRegion *region;

  if (regions == 0) {
    if (region_id != 0) {
      *region_id = -1;
    }
    if (scale != 0) {
      *scale = FULL_SCALE;
    }
    return 1;
  }
  region = awaycurs_find_region_at(x,y,kind);
  if (region != 0) {
    if (region_id != 0) {
      *region_id = region->id;
    }
    if (scale != 0) {
      int i;
      RoomCorner corners[8];
      int depth;

      for (i = 0; region->shape->count > i; ++i) {
        corners[i].x = region->shape->points[i].x;
        corners[i].y = region->shape->points[i].y;
        corners[i].z = region->shape->points[i].depth;
      }
      depth = awaycurs_region_depth(corners,region->shape->count,x,y);
      if (depth > TOO_NEAR) {
        depth = FULL_SCALE;
      }
      else if (depth < 2) {
        depth = 2;
      }
      *scale = depth;
    }
    return 1;
  }
  return 0;
}

/* ---- the globals that this module owns ---- */
int g_cursor_width = 16;
int g_cursor_height = 16;
int g_cursor_hotspot_x;
int g_cursor_hotspot_y;
/** The arrow pointer, 16 x 16: each word is an "and" byte for the screen and an "or" byte with the colour. (DOS 0x1583e8) */
unsigned short g_cursor_default_image[256] = {
    0x8f00, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8f00, 0x8f00, 0x8f00, 0x8f00, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8000, 0x8f00, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8000, 0x8f00, 0x00ff, 0x8f00, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x8f00, 0x8f00, 0x00ff, 0x00ff, 0x8f00, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x8f00, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x8f00, 0x8000, 0x8000, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
    0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x8f00, 0x8f00, 0x8f00, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff, 0x00ff,
};
void *g_cursor_shape = g_cursor_default_image;
int g_game_clock;
AdviceSpeaker g_advice_speakers[ADVICE_SPEAKERS] = {{"ANYONE", 15}, {"PICARD"}, {"RIKER", 1}, {"DATA", 2}, {"TROI", 3}, {"WORF", 4},
    {"CRUSHER", 5}, {"LAFORGE", 6}, {"CARLSTROM", 7}, {"BUTLER", 8}};
CursorImage g_cursor_images[12] = {{37, 23, 18, 11}, {37, 23, 18, 11}, {37, 23, 33, 11}, {37, 23, 33, 11}, {37, 23, 4, 4}, {37, 23, 4,
    4}, {37, 23, 33, 22}, {37, 23, 33, 22}, {37, 23, 36, 22}, {37, 23, 36, 22}, {37, 23, 36, 22}, {37, 23, 36, 22}};
int g_away_cursor_mode;
int g_chatter_interval_sec;
int g_next_chatter_tick;
CursorImage g_cursor_idle_anim;
int g_cursor_idle_frame;
CursorImage g_cursor_idle_images[15];
void *g_cursor_bitmaps;
int g_cursor_current_slot;
int g_cursor_dpmi_arg;
byte g_cursor_hidden;
int g_window_item_busy;
CursorImage g_cursor_arrow;
CursorImage g_cursor_cur;
CursorImage g_cursor_saved;
int g_cursor_depth;
CursorImage g_cursor_stack[20];
int g_cursor_stack_state[20];
int g_walk_whole_length;
int g_walk_whole_count;
int g_walk_closest_length;
int g_walk_closest_count;
SpriteWaypoint *g_walk_whole_path;
SpriteWaypoint *g_walk_work_path;
SpriteWaypoint *g_walk_closest_path;
