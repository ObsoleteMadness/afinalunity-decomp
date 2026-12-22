/** @file awaycurs.cpp */

#define NOPROTO_awaycurs_idle_cursor_timer
#define NOPROTO_awaycurs_get_hint_section
#define NOPROTO_awaycurs_idle_chatter
#define NOPROTO_awaycurs_free_cursors
#define NOPROTO_awaycurs_load_cursors

#define NOPROTO_awaycurs_search_regions
#define NOPROTO_awayteam_sprite_has_path
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
int awayteam_sprite_has_path(...);
#include "draft_compat.h"
#include "regions.h"
extern void *g_cursor_shape;  /**< DOS 0x1583b8 */
extern char *g_text_anyone;  /**< DOS 0x159838 */
extern undefined4 g_away_cursor_mode;
extern undefined4 g_chatter_interval_sec;
extern undefined4 g_next_chatter_tick;

/** A corner, normal or position in a room. */
struct RoomVec { float x, y, z; };
/** The plane through a walkable region: normal and offset. [asm] 0x3f888 */
struct RoomPlane { float x, y, z, offset; };
/** The outline of a walkable region: count, then x, y, depth per corner. [asm] 0x3fa61 */
struct RoomOutline {
  char reserved_00[3];
  signed char count;                /* +0x03 */
  short corners[8][3];              /* +0x04 */
};
struct RoomRegion {
  int id;
  RoomOutline *outline;             /* +0x04 */
};
struct RoomCorner { int x, y, z; };
/** A step of a walking path (0x10 bytes). */
struct WalkPathPoint {
  int x, y;
  short facing;            /**< +0x08 awayteam_facing_for_step */
  short reserved_0a;
  short region;            /**< +0x0c id of the walk region it lies in */
  short reserved_0e;
};
/** A person walking in the room, as the path finder sees it. [asm] 0x3e2a9 */
struct Walker {
  int id;
  char reserved_04[0xc];
  int x;                   /**< +0x10 feet */
  int y;                   /**< +0x14 */
  char reserved_18[0x26];
  short width;             /**< +0x3e */
  char reserved_40[0xa8];
  int sprite;              /**< +0xe8 */
};
struct WalkerNode {
  Walker *walker;
  int reserved_04;
  WalkerNode *next;        /**< +0x08 */
};


/** Non-zero while an item is being laid out. [inf] (DOS 0x20feac) */
extern undefined4 g_window_item_busy;  /**< DOS 0x20feac */

/** Cursor slot table, stride 8: field +0 = cursor id searched by awaycurs_find_hint. [inf] (DOS 0x15983c) */
extern undefined1 g_cursor_slot_ids;  /**< DOS 0x15983c */

/** Default cursor image record; awaycurs_set_cursor skips reinstalling it. [inf] (DOS 0x1583e8) */
extern undefined1 g_cursor_default_image;  /**< DOS 0x1583e8 */

/** Argument passed to unlock_data_region when changing the hardware cursor. [inf] (DOS 0x20fea4) */
extern undefined4 g_cursor_dpmi_arg;  /**< DOS 0x20fea4 */

/** Width of the pointer image. [asm] cursor_draw multiplies rows by it (DOS 0x1583a8) */
extern undefined4 g_cursor_width;  /**< DOS 0x1583a8 */

/** Height of the pointer image. [asm] (DOS 0x1583ac) */
extern undefined4 g_cursor_height;  /**< DOS 0x1583ac */

/** Hotspot column: cursor_draw subtracts it from the pointer position. [asm] (DOS 0x1583b0) */
extern undefined2 g_cursor_hotspot_x;  /**< DOS 0x1583b0 */

/** Hotspot row. [asm] (DOS 0x1583b4) */
extern undefined2 g_cursor_hotspot_y;  /**< DOS 0x1583b4 */

/** Allocated 0xc7c8-byte cursor bitmap store ("cursor"). [dec] (DOS 0x20fe9c) */
extern undefined4 g_cursor_bitmaps;  /**< DOS 0x20fe9c */

/** Per-slot cursor image pointer (stride 0xc). [inf] (DOS 0x159890) */
extern undefined1 g_cursor_slot_image;  /**< DOS 0x159890 */

/** Per-slot cursor bitmap pointer (stride 0xc). [inf] (DOS 0x20fdf0) */
extern undefined1 g_cursor_slot_bitmap;  /**< DOS 0x20fdf0 */

/** Per-slot cursor width (0x20 default, stride 0xc). [inf] (DOS 0x20fde8) */
extern undefined1 g_cursor_slot_w;  /**< DOS 0x20fde8 */

/** Per-slot cursor height (0x20). [inf] (DOS 0x20fdea) */
extern undefined1 g_cursor_slot_h;  /**< DOS 0x20fdea */

/** Per-slot cursor hot X (0x10). [inf] (DOS 0x20fdec) */
extern undefined1 g_cursor_slot_hot_x;  /**< DOS 0x20fdec */

/** Per-slot cursor hot Y (0x10). [inf] (DOS 0x20fdee) */
extern undefined1 g_cursor_slot_hot_y;  /**< DOS 0x20fdee */

/** Width of the installed cursor. [inf] (DOS 0x20feb0) */
extern undefined2 g_cursor_cur_width;  /**< DOS 0x20feb0 */

/** Height of the installed cursor. [inf] (DOS 0x20feb2) */
extern undefined2 g_cursor_cur_height;  /**< DOS 0x20feb2 */

/** Hotspot x of the installed cursor. [inf] (DOS 0x20feb4) */
extern undefined2 g_cursor_cur_hotspot_x;  /**< DOS 0x20feb4 */

/** Hotspot y of the installed cursor. [inf] (DOS 0x20feb6) */
extern undefined2 g_cursor_cur_hotspot_y;  /**< DOS 0x20feb6 */

/** Image pointer of the installed cursor. [inf] (DOS 0x20feb8) */
extern undefined4 g_cursor_cur_image;  /**< DOS 0x20feb8 */

/** Non-zero when a cursor is installed. [inf] (DOS 0x20fec4) */
extern undefined4 g_cursor_installed;  /**< DOS 0x20fec4 */

/** Cursor lock; -1 = unlocked. [inf] (DOS 0x1597cc) */
extern undefined4 g_away_locked_cursor;  /**< DOS 0x1597cc */

/** Cursor slot table (stride 0xc: id, image at +8). [inf] (DOS 0x159888) */
extern undefined1 g_cursor_slot_table;  /**< DOS 0x159888 */

/** Currently selected cursor slot. [inf] (DOS 0x20fea0) */
extern undefined4 g_cursor_current_slot;  /**< DOS 0x20fea0 */

/** Per-depth saved cursor state (dword array). [inf] (DOS 0x20ffc8) */
extern undefined1 g_cursor_stack_state;  /**< DOS 0x20ffc8 */

/** Cursor stack entries (stride 0xc, depth g_cursor_depth). [inf] (DOS 0x20fed8) */
extern undefined1 g_cursor_stack;  /**< DOS 0x20fed8 */

/** Image field of each cursor stack entry (+8). [inf] (DOS 0x20fee0) */
extern undefined1 g_cursor_stack_image;  /**< DOS 0x20fee0 */

/** Non-zero when the cursor is hidden. [inf] (DOS 0x20fea8) */
extern undefined1 g_cursor_hidden;  /**< DOS 0x20fea8 */

/** Cleared by awaycurs_install_cursor. [inf] (DOS 0x20fed0) */
extern undefined4 g_cursor_pending;  /**< DOS 0x20fed0 */

/** Idle cursor animation record (frame index at +0xc). [inf] (DOS 0x20fdd8) */
extern undefined1 g_cursor_idle_anim;  /**< DOS 0x20fdd8 */

/** Idle cursor animation frame, cycles modulo 0xf. [inf] (DOS 0x20fde4) */
extern undefined4 g_cursor_idle_frame;  /**< DOS 0x20fde4 */

/** Capacity of cursor buffer A (compared with the incoming count). [inf] (DOS 0x210018) */
extern int g_walk_whole_length;  /**< DOS 0x210018 */

/** Entry count stored for cursor buffer A. [inf] (DOS 0x21001c) */
extern undefined4 g_walk_whole_count;  /**< DOS 0x21001c */

/** Cursor buffer A (16-byte entries). [inf] (DOS 0x210028) */
extern undefined4 g_walk_whole_path;  /**< DOS 0x210028 */

/** Source buffer copied (16-byte entries) into A and B. [inf] (DOS 0x21002c) */
extern undefined4 g_cursor_src_buf;  /**< DOS 0x21002c */

/** Capacity of cursor buffer B. [inf] (DOS 0x210020) */
extern int g_walk_closest_length;  /**< DOS 0x210020 */

/** Entry count stored for cursor buffer B. [inf] (DOS 0x210024) */
extern undefined4 g_walk_closest_count;  /**< DOS 0x210024 */

/** Cursor buffer B (16-byte entries). [inf] (DOS 0x210030) */
extern undefined4 g_walk_closest_path;  /**< DOS 0x210030 */
/* rand() (DOS 0xb1b57, clib3s.lib) is declared extern "C" in <stdlib.h>. */
undefined4 awaycurs_get_hint_section(void);
void awaycurs_idle_chatter(void);
void awaycurs_free_cursors(void);

int crt_strnicmp(...);
int crt_strncmp(...);
int crt_atoi(...);
int crt_abs(...);
void awaycurs_load_cursors(void);

/** @brief Chooses the hint section and the delay before the next hint; -1 keeps a value, -2 clears it. */
void awaycurs_set_hint_timer(int section,int seconds)
{
  int listed = -1;
  int length;

  if (section == -1 && seconds == -1) return;
  switch (section) {
  case -2:
    g_away_cursor_mode = 0xffffffff;
    break;
  case -1:
    break;
  default:
    *(int *)&g_away_cursor_mode = section;
    break;
  }
  switch (seconds) {
  case -2:
    g_chatter_interval_sec = 0;
    return;
  case -1:
    awaycurs_find_hint(-1,*(int *)&g_vmstate->hintLevel,&length,&listed);
    if (listed == -1) {
      mono_print("Bad timer val in advice timer for %d\n",section);
      return;
    }
    seconds = listed;
  default:
    if (*(int *)&g_vmstate->hintLevel == 0 && g_difficulty == 1) {
      seconds <<= 1;
    }
    *(int *)&g_chatter_interval_sec = seconds;
    *(int *)&g_next_chatter_tick = *(int *)&g_game_clock + seconds * 0x123;
  }
}

/** @brief Returns the current section of the hint file, -1 for none.
 *  @note DOS VA 0x3cdd5, 30 bytes. */
undefined4 awaycurs_get_hint_section(void)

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
  return ((signed char)*text == wanted) ? text : (char *)0;
}

/** @brief Moves the read position to the next line; returns 0 at the end of the text.
 *  @note DOS VA 0x3ce56, 68 bytes. */
uint awaycurs_skip_line(char **cursor,char *end)

{
  for (;;) {
    if (*(*cursor)++ == '\n') {
      return (uint)*cursor;
    }
    if (*cursor >= end) {
      return 0;
    }
  }
}

/** @brief Finds a numbered section of a text file whose sections start with '#' lines; returns its first line or 0.
 *  @note DOS VA 0x3ce9a, 271 bytes. */
undefined4 awaycurs_find_section(undefined4 text,int section,undefined4 end)

{
  undefined4 cursor;

  cursor = text;
  while (crt_atoi(cursor) != section) {
    if (awaycurs_skip_line(&cursor,end) == 0) {
      return 0;
    }
    while (awaycurs_find_char_in_line(cursor,0x23) == (char *)0x0) {
      if (crt_strncmp(cursor,"EOF",3) == 0) {
        return 0;
      }
      if (awaycurs_skip_line(&cursor,end) == 0) {
        return 0;
      }
    }
    if (awaycurs_skip_line(&cursor,end) == 0) {
      return 0;
    }
    if (crt_strncmp(cursor,"EOF",3) == 0) {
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

  if (*(int *)&g_away_cursor_mode == -1) {
    return 0;
  }
  end = *(char **)&g_vmstate->advice + *(int *)&g_vmstate->adviceLength;
  line = (char *)awaycurs_find_section(*(undefined4 *)&g_vmstate->advice,g_away_cursor_mode,(int)end);
  if (line != 0) {
    *seconds = crt_atoi(line);
    skip = level == 2 ? 1 : 0;
    if (awaycurs_skip_line(&line,(int)end) != 0) {
      i = 0;
      while (i != skip) {
        while (awaycurs_find_char_in_line(line,'~') == 0) {
          if (crt_strncmp(line,"EOF",3) == 0 || awaycurs_skip_line(&line,(int)end) == 0) {
            return 0;
          }
        }
        i++;
        if (awaycurs_skip_line(&line,(int)end) == 0) {
          return 0;
        }
      }
      char *comma = awaycurs_find_char_in_line(line,',');
      if (comma == 0) {
        return 0;
      }
      while (*line != '#' && *line != '~') {
        for (i = 0; (uint)i < 10; ++i) {
          if (crt_strnicmp(line,(&g_text_anyone)[i * 2],strlen((char *)(&g_text_anyone)[i * 2])) == 0) {
            if (*(int *)(&g_cursor_slot_ids + i * 8) == speaker) {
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
        if (awaycurs_skip_line(&line,(int)end) == 0 || (comma = awaycurs_find_char_in_line(line,',')) == 0) {
          return 0;
        }
      }
    }
  }
  return 0;
}

/** current away-team cursor mode (-1 = inactive). (DOS 0x20fdcc) */
extern undefined4 g_away_cursor_mode;  /**< DOS 0x20fdcc: current away-team cursor mode (-1 = inactive) */
/** idle chatter interval in seconds (0 = disabled). (DOS 0x20fdd0) */
extern undefined4 g_chatter_interval_sec;  /**< DOS 0x20fdd0: idle chatter interval in seconds (0 = disabled) */
/** next g_game_clock tick to trigger idle chatter. (DOS 0x20fdd4) */
extern undefined4 g_next_chatter_tick;  /**< DOS 0x20fdd4: next g_game_clock tick to trigger idle chatter */

enum { AWAYCURS_TICKS_PER_SECOND = 0x123 };
/** @brief Periodic idle chatter trigger for away-team members: when the idle timer expires,
 *  picks a random away-team member who has an eligible idle remark and speaks it via talk_dispatch_line().
 *  @note [asm] DOS VA 0x3d1f6, 379 bytes. */
void awaycurs_idle_chatter(void)

{
  signed char party_ids[16];
  int unused_zero;
  int screen_x;
  int party_count;
  undefined4 *crew_node;
  int chosen_idx;
  uint current_tick;
  undefined1 *crew_obj;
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
  for (crew_node = *(undefined4 **)((char *)g_vmstate + 0x7c); crew_node != (undefined4 *)0x0; crew_node = (undefined4 *)crew_node[2], party_count++) {
    crew_obj = (undefined1 *)*crew_node;
    party_ids[party_count] = (signed char)*crew_obj;
  }
  for (remaining = party_count - 1; remaining >= 0; --remaining) {
    chosen_idx = rand() % (remaining + 1);
    if (awaycurs_find_hint(party_ids[chosen_idx], *(undefined4 *)((char *)g_vmstate + 0xe4), &screen_x, &screen_y) != 0) {
      break;
    }
    party_ids[chosen_idx] = party_ids[remaining];
  }
  if ((remaining >= 0) & (party_count == 4)) {
    crew_obj = (undefined1 *)object_find(party_ids[chosen_idx]);
    if (crew_obj != (undefined1 *)0x0) {
      talk_dispatch_line(*(undefined4 *)((char *)g_vmstate + 0x24), crew_obj, party_ids[chosen_idx], "!0", -1, -1, -1);
    }
  }
  g_next_chatter_tick = g_game_clock + g_chatter_interval_sec * AWAYCURS_TICKS_PER_SECOND;
}

void awaycurs_set_cursor(int *record)

{
  mouse_hide();
  if (g_cursor_shape != &g_cursor_default_image) {
    unlock_data_region((Menu *)g_cursor_shape,g_cursor_dpmi_arg);
  }
  g_cursor_width = (int)(short)*record;
  g_cursor_height = *record >> 0x10;
  *(int *)&g_cursor_hotspot_x = *(int *)((char *)record + 2) >> 0x10;
  *(int *)&g_cursor_hotspot_y = record[1] >> 0x10;
  g_cursor_shape = (undefined *)record[2];
  g_cursor_dpmi_arg = g_cursor_width * g_cursor_height * 2;
  if ((Menu *)g_cursor_shape != (Menu *)&g_cursor_default_image) {
    lock_data_region((Menu *)g_cursor_shape,g_cursor_dpmi_arg);
  }
  mouse_show();
  return;
}

/** @brief Copies the current cursor (hot spot, size and picture) to a cursor record.
 *  @note DOS VA 0x3d42f, 84 bytes. */
void awaycurs_save_cursor(undefined2 *record)

{
  *record = (undefined2)g_cursor_width;
  record[1] = (undefined2)g_cursor_height;
  record[2] = g_cursor_hotspot_x;
  record[3] = g_cursor_hotspot_y;
  *(undefined **)(record + 4) = (undefined *)(g_cursor_shape);
  return;
}

void awaycurs_load_cursors(void)

{
  int slot;
  undefined1 size [4];
  void *words;
  Menu *file;
  Menu *picture;
  
  g_cursor_bitmaps = (undefined4)(mem_alloc(0xc7c8,"cursor","..\\objects\\awaycurs.cpp",0x80));
  if (g_cursor_bitmaps != 0) {
    words = (void *)(g_cursor_bitmaps);
    file = (Menu *)resmgr_load("cursor.dat",(SCRIPT *)size);
    picture = file;
    for (slot = 0; slot < 0xc; slot++) {
      *(void **)(&g_cursor_slot_image + slot * 0xc) = words;
      image_to_masked_words(picture,*(undefined4 *)(&g_cursor_slot_image + slot * 0xc));
      picture = (Menu *)((char *)picture + 0x357);
      words = (void *)((int)words + 0x6a6);
    }
    resmgr_free(file);
    file = (Menu *)resmgr_load("waitcurs.dat",(SCRIPT *)size);
    picture = file;
    for (slot = 0; slot < 0xf; slot++) {
      *(void **)(&g_cursor_slot_bitmap + slot * 0xc) = words;
      *(undefined2 *)(&g_cursor_slot_w + slot * 0xc) = 0x20;
      *(undefined2 *)(&g_cursor_slot_h + slot * 0xc) = 0x20;
      *(undefined2 *)(&g_cursor_slot_hot_x + slot * 0xc) = 0x10;
      *(undefined2 *)(&g_cursor_slot_hot_y + slot * 0xc) = 0x10;
      image_to_masked_words(picture,*(undefined4 *)(&g_cursor_slot_bitmap + slot * 0xc));
      picture = (Menu *)((char *)picture + 0x404);
      words = (void *)((int)words + 0x800);
    }
    resmgr_free(file);
    *(short *)&g_cursor_cur_width = *(short *)&g_cursor_width;
    *(short *)&g_cursor_cur_height = *(short *)&g_cursor_height;
    *(short *)&g_cursor_cur_hotspot_x = *(short *)&g_cursor_hotspot_x;
    *(short *)&g_cursor_cur_hotspot_y = *(short *)&g_cursor_hotspot_y;
    g_cursor_cur_image = (undefined4)(g_cursor_shape);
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
    if (g_cursor_installed != 0) {
      mem_free(g_cursor_installed,"..\\objects\\awaycurs.cpp",0xb3);
      g_cursor_installed = 0;
    }
    awaycurs_set_cursor(&g_cursor_cur_width);
  }
  return;
}

void awaycurs_select_cursor(int kind,int highlighted)

{
  int slot;
  char *entry;
  switch (kind) {
  case 0:
    slot = 0;
    break;
  case 3:
    slot = 2;
    if (g_away_locked_cursor != -1) return;
    break;
  case 2:
    slot = 4;
    break;
  case 1:
    slot = 6;
    break;
  case 8:
  case 9:
  case 10:
  case 0xb:
    slot = kind;
    break;
  case -1:
    awaycurs_set_cursor(&g_cursor_cur_width);
    return;
  }
  if (highlighted != 0) {
    slot++;
  }
  entry = (char *)&g_cursor_slot_table + slot * 0xc;
  if (slot == g_cursor_current_slot && g_cursor_shape == *(undefined **)(entry + 8)) {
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
    if (g_cursor_depth >= 0x14) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    *(int *)(&g_cursor_stack_state + g_cursor_depth * 4) = g_window_item_busy;
    g_window_item_busy = 0;
    awaycurs_save_cursor(&g_cursor_stack + g_cursor_depth++ * 0xc);
    if (g_cursor_cur_image != 0) {
      awaycurs_set_cursor(&g_cursor_cur_width);
    }
  }
  else {
    if (push == 0) {
      if (0 < g_cursor_depth) {
        g_cursor_depth = g_cursor_depth + -1;
        if (*(int *)(&g_cursor_stack_image + g_cursor_depth * 0xc) != 0) {
          awaycurs_set_cursor(&g_cursor_stack + g_cursor_depth * 0xc);
        }
        g_window_item_busy = *(int *)(&g_cursor_stack_state + g_cursor_depth * 4);
        if (g_window_item_busy != 0 && !*(char *)&g_cursor_hidden) {
          g_window_item_busy = 0;
        }
      }
    }
  }
  return g_cursor_depth;
}

/** A cursor image header: size, hotspot and the pixel buffer (12 bytes, copied whole). */
struct CursorImage {
  short w;       /**< width in pixels */
  short h;       /**< height in pixels */
  short hot_x;   /**< hotspot x */
  short hot_y;   /**< hotspot y */
  void *pixels;  /**< pixel data */
};
/** the cursor being installed. (DOS 0x20febc) */
extern CursorImage g_cursor_cur;  /**< DOS 0x20febc: the cursor being installed */
/** copy of the installed cursor. (DOS 0x20fec8) */
extern CursorImage g_cursor_saved;  /**< DOS 0x20fec8: copy of the installed cursor */
/** the cursor being installed. (DOS 0x20febc) */
#define CURSOR_W (*(int *)((char *)((undefined4 *)&g_cursor_cur) - 2) >> 16)  /**< g_cursor_cur.w, loaded as the original does */
/** the cursor being installed. (DOS 0x20febc) */
#define CURSOR_H (*(int *)((undefined4 *)&g_cursor_cur) >> 16)                /**< g_cursor_cur.h */

/** @brief Build and install the away-team cursor from sprite sprite (0 restores the default arrow).
 *  @note DOS VA 0x3d89d [asm]. */
void awaycurs_install_cursor(int sprite,undefined4 locked_item)

{
  Menu *self;
  int hot_y;
  int hot_x;
  int *entry_ptr;
  char *pixels;
  int i;

  if (g_cursor_installed != 0) {
    for (i = 0; i < (int)(*(undefined4 *)&g_cursor_depth); i = i + 1) {
      if (*(int *)(&g_cursor_stack_image + i * 0xc) == (int)g_cursor_installed) {
        *(undefined4 *)(&g_cursor_stack_image + i * 0xc) = 0;
      }
    }
    mem_free(g_cursor_installed,"..\\objects\\awaycurs.cpp",0x12e);
    g_cursor_installed = 0;
  }
  g_away_locked_cursor = locked_item;
  if (sprite != 0) {
    if ((sprite_get_width(sprite) < 5) || (sprite_get_height(sprite) < 5)) {
      sprite_step(sprite);
      if ((sprite_get_width(sprite) <= 5) || (sprite_get_height(sprite) <= 5)) {
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      }
    }
    entry_ptr = (int *)sprite_get_hot_spot(sprite);
    g_cursor_cur.w = (short)sprite_get_width(sprite);
    g_cursor_cur.h = (short)sprite_get_height(sprite);
    if (*(short *)entry_ptr != (short)0) {
      hot_x = *(short *)entry_ptr;
    }
    else {
      hot_x = sprite_get_width(sprite) / 2;
    }
    g_cursor_cur.hot_x = (short)hot_x;
    if (*(short *)((char *)entry_ptr + 2) != (short)0) {
      hot_y = *entry_ptr >> 16;
    }
    else {
      hot_y = sprite_get_height(sprite) / 2;
    }
    g_cursor_cur.hot_y = (short)hot_y;
    g_cursor_installed = (undefined4)mem_alloc(CURSOR_H * CURSOR_W * 2,"cursor image","..\\objects\\awaycurs.cpp",0x140);
    if (g_cursor_installed == 0) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    pixels = (char *)sprite_get_pixels(sprite);
    if (pixels == 0) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    self = (Menu *)util_alloc_zeroed_b(CURSOR_H * CURSOR_W + 0x14,"..\\objects\\awaycurs.cpp",0x147);
    image_unpack(CURSOR_W,CURSOR_H,pixels,self);
    image_to_masked_words(self,g_cursor_installed);
    awaycurs_set_cursor(((undefined4 *)&g_cursor_cur));
    g_cursor_saved = g_cursor_cur;
    util_free(self);
  }
  else {
    if (g_cursor_cur_image == 0) {
      awaycurs_save_cursor(&g_cursor_cur_width);
    }
    g_cursor_pending = 0;
    awaycurs_set_cursor(&g_cursor_cur_width);
  }
}

void awaycurs_idle_cursor_timer(unsigned char mode)

{
  switch (mode) {
  case 0:
    if (*(char *)&g_cursor_hidden != (char)0) {
      awaycurs_set_cursor(&g_cursor_idle_anim);
      g_cursor_hidden = 0;
    }
    g_window_item_busy = 0;
    break;
  case 1:
    if (g_window_item_busy == 0) {
      g_window_item_busy = g_game_clock + 100;
    }
    break;
  case 2:
    if (g_window_item_busy != 0 && (int)g_window_item_busy < (int)g_game_clock && mouse_is_visible()) {
          if (*(char *)&g_cursor_hidden == (char)0) {
            awaycurs_save_cursor(&g_cursor_idle_anim);
            g_cursor_hidden = 1;
          }
          g_window_item_busy = g_game_clock + 100;
          g_cursor_idle_frame = ((int)g_cursor_idle_frame + 1) % 0xf;
          awaycurs_set_cursor(&g_cursor_slot_w + g_cursor_idle_frame * 0xc);
    }
    break;
  }
}

/** @brief Returns the address of the sprite's picture (+0x58).
 *  @note DOS VA 0x3dc90, 31 bytes. */
undefined4 sprite_get_pixels(int sprite)

{
  return *(undefined4 *)(sprite + 0x58);
}

/** @brief Returns the address of the sprite's hot spot (+0x64).
 *  @note DOS VA 0x3dcb0, 31 bytes. */
int sprite_get_hot_spot(int sprite)

{
  return sprite + 100;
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
  len2 = (double)(d * d);
  d = y2 - y1;
  len2 = (double)(d * d) + len2;
  u = (double)((y1 - py) * (y1 - y2) - (x1 - px) * (x2 - x1)) / len2;
  unused_v = (double)((y1 - py) * (x2 - x1) - (x1 - px) * (y2 - y1)) / len2;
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
      *near_x = (int)((x2 - x1) * u + x1);
      *near_y = (int)((y2 - y1) * u + y1);
    }
  }
  d = *near_x - px;
  len2 = (double)(d * d);
  d = *near_y - py;
  len2 = (double)(d * d) + len2;
  return (int)sqrt(len2);
}

/** @brief Segment/segment intersection (returns -1,-1 for none)
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3de46, 322 bytes. */
void awaycurs_segment_intersect(int ax1,int ay1,int ax2,int ay2,int bx1,int by1,
                 int bx2,int by2,undefined4 *hit_x,undefined4 *hit_y)

{
  float det;
  float num_u;
  float num_t;
  float u;
  float t;

  det = (float)((ax2 - ax1) * (by2 - by1) - (ay2 - ay1) * (bx2 - bx1));
  num_u = (float)((ay1 - by1) * (bx2 - bx1) - (ax1 - bx1) * (by2 - by1));
  num_t = (float)((ay1 - by1) * (ax2 - ax1) - (ax1 - bx1) * (ay2 - ay1));
  if ((*(unsigned *)&det & 0x7fffffff) == 0) {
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
      *hit_x = (int)((ax2 - ax1) * u + ax1);
      *hit_y = (int)((ay2 - ay1) * u + ay1);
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
  return (int)sqrt((double)sum);
}

/** Make (x, y) a cell inside the screen's walk region (screen +4: a count byte at +3, then 6-byte cells of
 *  short id, x, y from +2). A listed cell is kept; otherwise the nearest cell within 10 steps that
 *  awaycurs_point_in_polygon accepts replaces it.
 *  @return 1, or 0 when none is found.
 *  @note DOS VA 0x3dfe5 [asm]. */
int awaycurs_snap_to_region_cell(int *x, int *y, char *screen)
{
  int i;
  int dx;
  int dy;
  int tx;
  int ty;

  for (i = 0; (*(int *)(*(char **)(screen + 4)) >> 24) > i; ++i)
    if ((*(int *)(*(char **)(screen + 4) + 2 + i * 6) >> 16) == *x && (*(int *)(*(char **)(screen + 4) + 4 + i * 6) >> 16) == *y)
      return 1;
  for (i = 1; i <= 10; ++i)
    for (dx = -i; dx <= i; ++dx)
      for (dy = -i; dy <= i; ++dy) {
        tx = *x + dx;
        ty = *y + dy;
        if (awaycurs_point_in_polygon(*(int **)(screen + 4), tx, ty) != 0) {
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
short * awaycurs_nearest_region_edge(undefined4 *x_ptr,undefined4 *y_ptr)

{
  int i;
  int j;
  short *list;
  short *region;
  short *best;
  int best_dist;
  int dist;
  int x;
  int y;
  char *flag;

  list = *(short **)&g_vmstate->screenData;
  region = (short *)0x0;
  best = (short *)0x0;
  x = *x_ptr;
  y = *y_ptr;
  best_dist = 999999999;
  i = 0;
  for (; i < *list; ++i) {
    int out_x;
    int out_y;

    flag = (char *)regions_flag_ptr(*(undefined4 *)(list + i * 4 + 1));
    if ((flag != (char *)0x0) && ((signed char)*flag == 1)) {
      region = (short *)((char *)list + 2 + i * 8);
      for (j = 0; j < **(int **)(region + 2) >> 0x18; ++j) {
        dist = awaycurs_dist_to_segment(((RoomRegion *)region)->outline->corners[j][0],((RoomRegion *)region)->outline->corners[j][1],((RoomRegion *)region)->outline->corners[(j + 1) % ((RoomRegion *)region)->outline->count][0],((RoomRegion *)region)->outline->corners[(j + 1) % ((RoomRegion *)region)->outline->count][1],*x_ptr,*y_ptr,&out_x,&out_y);
        if (dist < best_dist) {
          best_dist = dist;
          x = out_x;
          y = out_y;
          best = region;
          awaycurs_snap_to_region_cell(&x,&y,(char *)best);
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
int awaycurs_avoid_walkers(WalkPathPoint *path,int *count,int to_x,int to_y,int *depth,int walker_id)
{
  Walker *walker;
  Walker *nearest;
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
  WalkerNode *node;
  WalkerNode *more;
  WalkerNode *obstacles;

  added = 0;
  node = (WalkerNode *)g_vmstate->awayTeam;
  more = *(WalkerNode **)&g_vmstate->scaledObjects;
  obstacles = 0;
  while (1) {
    if (node == 0) {
      if (more == 0) break;
      node = more;
      more = 0;
    }
    else {
      obstacles = (WalkerNode *)lists_push_front(obstacles,node->walker);
      node = node->next;
    }
  }
  while (1) {
    best_distance = 999999999;
    nearest = 0;
    from_x = path[*count - 1].x;
    from_y = path[*count - 1].y;
    for (node = obstacles; node != 0; node = node->next) {
      walker = node->walker;
      if (walker->id == walker_id || awayteam_sprite_has_path(walker->sprite) != 0) continue;
      left = walker->x - walker->width / 2;
      right = walker->x + walker->width / 2;
      if (to_x < left || to_x > right) continue;
      awaycurs_segment_intersect(from_x,from_y,to_x,to_y,left,walker->y,right,walker->y,&hit_x,&hit_y);
      if (hit_x != -1) {
        distance = (hit_x - from_x) * (hit_x - from_x) + (hit_y - from_y) * (hit_y - from_y);
        if (distance < best_distance) {
          if (crt_abs(to_x - left) < crt_abs(to_x - right)) {
            x = left - 1;
            if (crt_abs(walker->y - 1 - to_y) < crt_abs(walker->y + 1 - to_y)) {
              y = walker->y - 1;
            }
            else {
              y = walker->y + 1;
            }
          }
          else {
            x = right + 1;
            if (crt_abs(walker->y - 1 - to_y) < crt_abs(walker->y + 1 - to_y)) {
              y = walker->y - 1;
            }
            else {
              y = walker->y + 1;
            }
          }
          if (from_x != x || from_y != y) {
            RoomRegion *region = (RoomRegion *)awaycurs_find_region_at(x,y,0);
            if (region != 0) {
              flag = (signed char *)regions_flag_ptr(region->id);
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
    if (best_distance != 999999999) {
      obstacles = (WalkerNode *)lists_remove(obstacles,nearest);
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
int awaycurs_path_append(int path,int *length,int x,int y,undefined4 region,
                undefined4 person)

{
  int start;
  int j;
  int count;

  if (*length > 1) {
    if (*(int *)(*length * 0x10 + path + -0x10) == x && *(int *)(*length * 0x10 + path + -0xc) == y) {
        *(short *)(*length * 0x10 + path + -4) = (short)(signed char)region;
      return 0;
    }
  }
  start = *length - 1;
  count = awaycurs_avoid_walkers((WalkPathPoint *)path,length,x,y,(int *)&region,person);
  *(short *)(*length * 0x10 + path + 0xc) = (short)(signed char)region;
  *(int *)(*length * 0x10 + path) = x;
  *(int *)(*length * 0x10 + path + 4) = y;
  (*length)++;
  count++;
  for (j = start; j < *length; ++j) {
    *(short *)(j * 0x10 + path + 8) = (short)(signed char)awayteam_facing_for_step(*(undefined4 *)(j * 0x10 + path + -0x10), *(undefined4 *)(j * 0x10 + path + -0xc), *(undefined4 *)(j * 0x10 + path), *(undefined4 *)(j * 0x10 + path + 4));
  }
  return count;
}



/** The neighbours of a walk region, behind its points: which region each one is, and the edge they share. */
struct RegionLinks {
  signed char count;
  struct { signed char region, edge; } link[1];
};

/** The path tables of the search (DOS 0x210028..0x210030). */
#define g_path_whole (*(WalkPathPoint **)&g_walk_whole_path)
#define g_path_work (*(WalkPathPoint **)&g_cursor_src_buf)
#define g_path_closest (*(WalkPathPoint **)&g_walk_closest_path)

/** @brief Searches the walk regions, depth first, for the shortest path to a point.
 *  The shortest complete path is left in g_path_whole; if there is none, g_path_closest has the one that ends nearest to the point.
 *  @param region where the path has got to, @param target the region of the point (to_x, to_y).
 *  @param path the steps so far, *count of them; put back before it returns.
 *  @return 1 when the target region was reached from this region itself.
 *  @note DOS VA 0x3e793, 2308 bytes. */
int awaycurs_search_regions(ScreenRegion *region, ScreenRegion *target, int depth, int *count, WalkPathPoint *path, int to_x, int to_y, int person)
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

  regions = *(ScreenRegions **)&g_vmstate->screenData;
  links = (RegionLinks *)&region->shape->points[region->shape->count];
  added = 0;
  if (region->id == target->id) {
    flag = (int *)regions_flag_ptr(target->id);
    if (flag == 0 || (*flag & 1) == 0) {
      return 0;
    }
    added = awaycurs_path_append((int)path, count, to_x, to_y, target->id, person);
    length = 0;
    for (i = 0; i < *count - 1; ++i) {
      length += awaycurs_distance(path[i].x, path[i].y, path[i + 1].x, path[i + 1].y);
    }
    if (length < g_walk_whole_length) {
      g_walk_whole_length = length;
      g_walk_whole_count = *count;
      memcpy(g_walk_whole_path, g_cursor_src_buf, *count * sizeof(WalkPathPoint));
    }
    *count -= added;
    return 1;
  }
  for (i = 0; i < links->count; ++i) {
    if (links->link[i].region == target->id) {
      x1 = region->shape->points[links->link[i].edge].x;
      y1 = region->shape->points[links->link[i].edge].y;
      x2 = region->shape->points[(links->link[i].edge + 1) % region->shape->count].x;
      y2 = region->shape->points[(links->link[i].edge + 1) % region->shape->count].y;
      awaycurs_segment_intersect(path[*count - 1].x, path[*count - 1].y, to_x, to_y, x1, y1, x2, y2, &x, &y);
      if (x < 0 || y < 0) {
        int by_first;
        int by_second;
        by_first = awaycurs_distance(path[*count - 1].x, path[*count - 1].y, x1, y1);
        by_first += awaycurs_distance(x1, y1, to_x, to_y);
        by_second = awaycurs_distance(path[*count - 1].x, path[*count - 1].y, x2, y2);
        by_second += awaycurs_distance(x2, y2, to_x, to_y);
        if (by_first < by_second) {
          x = x1;
          y = y1;
        }
        else {
          x = x2;
          y = y2;
        }
        added += awaycurs_path_append((int)path, count, x, y, target->id, person);
      }
      added += awaycurs_path_append((int)path, count, to_x, to_y, target->id, person);
      length = 0;
      for (j = 0; j < *count - 1; ++j) {
        length += awaycurs_distance(path[j].x, path[j].y, path[j + 1].x, path[j + 1].y);
      }
      if (length < g_walk_whole_length) {
        g_walk_whole_length = length;
        g_walk_whole_count = *count;
        memcpy(g_walk_whole_path, g_cursor_src_buf, *count * sizeof(WalkPathPoint));
      }
      *count -= added;
      return 1;
    }
  }
  for (i = 0; i < links->count; ++i) {
    next = regions_find_index(links->link[i].region);
    if (next >= 0) {
      if (regions->regions[next].shape->visited == '\0') {
        x1 = region->shape->points[links->link[i].edge].x;
        y1 = region->shape->points[links->link[i].edge].y;
        x2 = region->shape->points[(links->link[i].edge + 1) % region->shape->count].x;
        y2 = region->shape->points[(links->link[i].edge + 1) % region->shape->count].y;
        awaycurs_segment_intersect(path[*count - 1].x, path[*count - 1].y, to_x, to_y, x1, y1, x2, y2, &x, &y);
        if (x < 0 || y < 0) {
          int by_first;
          int by_second;
          by_first = awaycurs_distance(path[*count - 1].x, path[*count - 1].y, x1, y1);
          by_first += awaycurs_distance(x1, y1, to_x, to_y);
          by_second = awaycurs_distance(path[*count - 1].x, path[*count - 1].y, x2, y2);
          by_second += awaycurs_distance(x2, y2, to_x, to_y);
          if (by_first < by_second) {
            x = x1;
            y = y1;
          }
          else {
            x = x2;
            y = y2;
          }
        }
        awaycurs_snap_to_region_cell(&x, &y, (char *)&regions->regions[next]);
        flag = (int *)regions_flag_ptr(regions->regions[next].id);
        if (flag != 0 && (*flag & 1) != 0) {
          region->shape->visited = (char)depth + 1;
          added = awaycurs_path_append((int)path, count, x, y, regions->regions[next].id, person);
          length = awaycurs_distance(x, y, to_x, to_y);
          if (length < g_walk_closest_length) {
            g_walk_closest_length = length;
            g_walk_closest_count = *count;
            memcpy(g_walk_closest_path, g_cursor_src_buf, *count * sizeof(WalkPathPoint));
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
      memcpy(g_walk_closest_path, g_cursor_src_buf, *count * sizeof(WalkPathPoint));
      g_walk_closest_count = *count;
      if (awaycurs_snap_to_region_cell(&x1, &y1, (char *)region) != 0) {
        extended = 1;
        g_path_closest[*count].x = x1;
        g_path_closest[*count].y = y1;
        g_path_closest[*count].region = (signed char)region->id;
        g_path_closest[*count].facing = (signed char)awayteam_facing_for_step(g_path_closest[*count - 1].x, g_path_closest[*count - 1].y, g_path_closest[*count].x, g_path_closest[*count].y);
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
undefined1 awaycurs_point_in_region(undefined4 x_ptr,undefined4 y_ptr,undefined4 region)

{
  int idx;
  int base;

  base = *(int *)&g_vmstate->screenData;
  idx = regions_find_index(region);
  if (idx >= 0) {
    if (awaycurs_snap_to_region_cell(x_ptr,y_ptr,(char *)(base + 2 + idx * 8))) {
      return 1;
    }
  }
  return 0;
}

/** @brief Plans a walk from one point to another over the screen's walk regions.
 *  @note DOS VA 0x3f0fd, 743 bytes. */
void awaycurs_plan_path(undefined4 from_x,undefined4 from_y,undefined4 to_x,undefined4 to_y,
                 int *length,void *path,Object *walker)

{
  short *target;
  short *source;
  short *regions;
  undefined1 closest [1024];
  int work [256];
  int i;
  int region;
  
  g_walk_whole_path = (undefined4)(path);
  g_cursor_src_buf = (undefined4)(work);
  g_walk_whole_count = 0;
  g_walk_whole_length = 999999999;
  *length = 0;
  g_walk_closest_path = (undefined4)(closest);
  g_walk_closest_length = 999999999;
  g_walk_closest_count = 0;
  regions = *(short **)&g_vmstate->screenData;
  if (regions != (short *)0x0) {
    for (i = 0; i < *regions; i = i + 1) {
      *(undefined1 *)(*(int *)(regions + i * 4 + 3) + 1) = 0;
    }
    source = (short *)0x0;
    region = -1;
    if (walker->sprite != (void *)0x0) {
      region = sprite_get_region(walker->sprite);
    }
    if (region != -1) {
      if (awaycurs_point_in_region(&from_x,&from_y,region)) {
        source = (short *)((char *)regions + 2 + regions_find_index(region) * 8);
      }
    }
    if (source == (short *)0x0) {
      if (walker->region != 0xffffffff) {
        if (awaycurs_point_in_region(&from_x,&from_y,walker->region)) {
          source = (short *)((char *)regions + 2 + regions_find_index(walker->region) * 8);
        }
      }
    }
    if ((source == (short *)0x0) || (((int)walker->id < 0x10 && ((signed char)*(char *)regions_flag_ptr(*(undefined4 *)source) != 1)))) {
      source = awaycurs_find_region_at(from_x,from_y,2);
    }
    if (source != (short *)0x0) {
      target = awaycurs_find_region_at(to_x,to_y,0);
      if (target == (short *)0x0) {
        target = awaycurs_nearest_region_edge(&to_x,&to_y);
      }
      *(int *)((char *)work + *length * 0x10) = from_x;
      *(int *)((char *)work + *length * 0x10 + 4) = from_y;
      *(short *)((char *)work + *length * 0x10 + 0xc) = (short)(signed char)*source;
      *(short *)((char *)work + *length * 0x10 + 8) = 6;
      *length = *length + 1;
      if (**(int **)(source + 2) >> 0x18 >= 0) {
        awaycurs_search_regions((ScreenRegion *)source,(ScreenRegion *)target,1,length,(WalkPathPoint *)work,to_x,to_y,walker->id);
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
int awaycurs_point_in_polygon(int *polygon,int x,int y)

{
  int i;
  int previous;
  int inside;

  inside = 0;
  i = 0;
  previous = (*polygon >> 0x18) + -1;
  for (; i < *polygon >> 0x18; previous = i++) {
    if ((((*(int *)((int)polygon + i * 6 + 4) >> 0x10 <= y) && (y < *(int *)((int)polygon + previous * 6 + 4) >> 0x10)) || ((*(int *)((int)polygon + previous * 6 + 4) >> 0x10 <= y && (y < *(int *)((int)polygon + i * 6 + 4) >> 0x10)))) && (x < (*(int *)((int)polygon + i * 6 + 2) >> 0x10) + ((y - (*(int *)((int)polygon + i * 6 + 4) >> 0x10)) * ((*(int *)((int)polygon + previous * 6 + 2) >> 0x10) - (*(int *)((int)polygon + i * 6 + 2) >> 0x10))) / ((*(int *)((int)polygon + previous * 6 + 4) >> 0x10) - (*(int *)((int)polygon + i * 6 + 4) >> 0x10)))) {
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
struct AwayRegion { int key; int poly; };
struct AwayRegionList { short count; AwayRegion e[1]; };
#pragma pack()
/** @brief Finds the walk region at a point; the mode says whether closed regions and the 10 pixels around count. */
short * awaycurs_find_region_at(int px,int py,signed char mode)
{
  int j;
  int y;
  int x;
  int dy;
  int dx;
  AwayRegion *best;
  signed char *f;
  AwayRegion *cand;
  int i;
  AwayRegionList *p;
  p = *(AwayRegionList **)&g_vmstate->screenData;
  if (p == 0)
    return 0;
  if ((*(char *)&mode) == (char)0) {
    cand = 0;
    for (i = 0; p->count > i; ++i) {
      f = (signed char *)regions_flag_ptr(p->e[i].key);
      if (f != 0) {
        if (*f == 1) {
          if (awaycurs_point_in_polygon(p->e[i].poly, px, py) != 0)
            return (short *)&p->e[i];
        }
      }
    }
    return 0;
  }
  cand = 0;
  for (i = 0; p->count > i; ++i) {
    f = (signed char *)regions_flag_ptr(p->e[i].key);
    if (f != 0) {
      if (awaycurs_point_in_polygon(p->e[i].poly, px, py) != 0) {
        if (*f == 1)
          return (short *)&p->e[i];
        if (*f == 0)
          cand = &p->e[i];
      }
    }
  }
  if ((*(char *)&mode) == (char)1)
    return (short *)cand;
  cand = 0;
  best = 0;
  for (i = 1; i <= 0xa; ++i) {
    for (dx = -i; dx <= i; ++dx) {
      for (dy = -i; dy <= i; ++dy) {
        x = px + dx;
        y = py + dy;
        for (j = 0; p->count > j; ++j) {
          if (awaycurs_point_in_polygon(p->e[j].poly, x, y) != 0) {
            f = (signed char *)regions_flag_ptr(p->e[j].key);
            if (f != 0) {
              if (*f == 1) {
                cand = &p->e[j];
                return (short *)cand;
              }
              if (best == 0)
                best = &p->e[j];
            }
          }
        }
      }
    }
  }
  if (cand == 0 && best != 0)
    cand = best;
  return (short *)cand;
}

/** @brief Looks up where person n stands for one of an entrance's four positions. */
void awaycurs_entrance_position(int entrance,int person,int position,int *out_x,int *out_y)

{
  short *list;
  int info;
  int i;

  list = *(short **)&g_vmstate->screens;
  for (i = 0; *list > i; ++i) {
    if (*(int *)(list + i * 4 + 1) == entrance) {
      info = *(int *)(list + i * 4 + 3);
      if ((person < (int)(uint)*(byte *)(info + 0x1c)) && (position < 4)) {
        *out_x = *(short *)(person * 0x12 + info + position * 4 + 0x1f);
        *out_y = *(short *)(person * 0x12 + info + position * 4 + 0x21);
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
int awaycurs_region_depth(int coordinates, int count, int x, int y)
{
  int i;
  RoomPlane plane;
  RoomVec sum;
  float length;
  RoomCorner *a;
  RoomCorner *b;
  RoomVec normal;

  normal.x = 0;
  normal.y = 0;
  normal.z = 0;
  sum.x = 0;
  sum.y = 0;
  sum.z = 0;
  for (i = 0; i < count; ++i) {
    a = (RoomCorner *)(coordinates + i * 0xc);
    b = (RoomCorner *)(coordinates + (i + 1) % count * 0xc);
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
  return (int)((int)(-plane.offset - x * plane.x - y * plane.y) / plane.z);
}

/** @brief The same lookup, also returning the region id and a **depth scale**
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x135540.
 *  @note DOS VA 0x3fa61, 342 bytes. */
undefined4 awaycurs_depth_scale_at(signed char kind,int x,int y,int *region_id,int *scale)
{
  int regions = *(int *)&g_vmstate->screenData;
  RoomRegion *region;

  if (regions == 0) {
    if (region_id != 0) {
      *region_id = -1;
    }
    if (scale != 0) {
      *scale = 0x100;
    }
    return 1;
  }
  region = (RoomRegion *)awaycurs_find_region_at(x,y,kind);
  if (region != 0) {
    if (region_id != 0) {
      *region_id = region->id;
    }
    if (scale != 0) {
      int i;
      RoomCorner corners[8];
      int depth;

      for (i = 0; region->outline->count > i; ++i) {
        corners[i].x = region->outline->corners[i][0];
        corners[i].y = region->outline->corners[i][1];
        corners[i].z = region->outline->corners[i][2];
      }
      depth = awaycurs_region_depth((int)corners,region->outline->count,x,y);
      if (depth > 300) {
        depth = 0x100;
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

