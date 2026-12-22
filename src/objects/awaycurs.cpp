/** @file awaycurs.cpp */

#define NOPROTO_awaycurs_idle_cursor_timer
#define NOPROTO_awaycurs_get_dat_20fdcc
#define NOPROTO_awaycurs_idle_chatter
#define NOPROTO_awaycurs_3d61a
#define NOPROTO_awaycurs_load_cursors

#define NOPROTO_awaycurs_3e793
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "regions.h"

/** A corner, normal or position in a room. */
struct RoomVec { float x, y, z; };
/** The plane through a walkable region: normal and offset. [asm] 0x3f888 */
struct RoomPlane { float x, y, z, offset; };
/** The outline of a walkable region: count, then x, y, depth per corner. [asm] 0x3fa61 */
struct RoomOutline {
  char field_0x0[3];
  signed char count;                /* +0x03 */
  short corners[8][3];              /* +0x04 */
};
struct RoomRegion {
  int id;
  RoomOutline *outline;             /* +0x04 */
};
struct RoomCorner { int x, y, z; };

/** Non-zero while an item is being laid out. [inf] Was Ghidra DAT_0020feac (DOS 0x20feac). */
#define g_window_item_busy (DAT_0020feac)

/** Cursor slot table, stride 8: field +0 = cursor id searched by awaycurs_3cfa9. [inf] Was Ghidra DAT_0015983c (DOS 0x15983c). */
#define g_cursor_slot_ids (DAT_0015983c)

/** Default cursor image record; awaycurs_set_cursor skips reinstalling it. [inf] Was Ghidra DAT_001583e8 (DOS 0x1583e8). */
#define g_cursor_default_image (DAT_001583e8)

/** Argument passed to awayteam_dpmi_int31 when changing the hardware cursor. [inf] Was Ghidra DAT_0020fea4 (DOS 0x20fea4). */
#define g_cursor_dpmi_arg (DAT_0020fea4)

/** Cursor hot-spot X (from the cursor header word). [inf] Was Ghidra DAT_001583a8 (DOS 0x1583a8). */
#define g_cursor_hot_x (DAT_001583a8)

/** Cursor hot-spot Y. [inf] Was Ghidra DAT_001583ac (DOS 0x1583ac). */
#define g_cursor_hot_y (DAT_001583ac)

/** Cursor width. [inf] Was Ghidra DAT_001583b0 (DOS 0x1583b0). */
#define g_cursor_width (DAT_001583b0)

/** Cursor height. [inf] Was Ghidra DAT_001583b4 (DOS 0x1583b4). */
#define g_cursor_height (DAT_001583b4)

/** Allocated 0xc7c8-byte cursor bitmap store ("cursor"). [dec] Was Ghidra DAT_0020fe9c (DOS 0x20fe9c). */
#define g_cursor_bitmaps (DAT_0020fe9c)

/** Per-slot cursor image pointer (stride 0xc). [inf] Was Ghidra DAT_00159890 (DOS 0x159890). */
#define g_cursor_slot_image (DAT_00159890)

/** Per-slot cursor bitmap pointer (stride 0xc). [inf] Was Ghidra DAT_0020fdf0 (DOS 0x20fdf0). */
#define g_cursor_slot_bitmap (DAT_0020fdf0)

/** Per-slot cursor width (0x20 default, stride 0xc). [inf] Was Ghidra DAT_0020fde8 (DOS 0x20fde8). */
#define g_cursor_slot_w (DAT_0020fde8)

/** Per-slot cursor height (0x20). [inf] Was Ghidra DAT_0020fdea (DOS 0x20fdea). */
#define g_cursor_slot_h (DAT_0020fdea)

/** Per-slot cursor hot X (0x10). [inf] Was Ghidra DAT_0020fdec (DOS 0x20fdec). */
#define g_cursor_slot_hot_x (DAT_0020fdec)

/** Per-slot cursor hot Y (0x10). [inf] Was Ghidra DAT_0020fdee (DOS 0x20fdee). */
#define g_cursor_slot_hot_y (DAT_0020fdee)

/** Hot X of the installed cursor. [inf] Was Ghidra DAT_0020feb0 (DOS 0x20feb0). */
#define g_cursor_cur_hot_x (DAT_0020feb0)

/** Hot Y of the installed cursor. [inf] Was Ghidra DAT_0020feb2 (DOS 0x20feb2). */
#define g_cursor_cur_hot_y (DAT_0020feb2)

/** Width of the installed cursor. [inf] Was Ghidra DAT_0020feb4 (DOS 0x20feb4). */
#define g_cursor_cur_width (DAT_0020feb4)

/** Height of the installed cursor. [inf] Was Ghidra DAT_0020feb6 (DOS 0x20feb6). */
#define g_cursor_cur_height (DAT_0020feb6)

/** Image pointer of the installed cursor. [inf] Was Ghidra DAT_0020feb8 (DOS 0x20feb8). */
#define g_cursor_cur_image (DAT_0020feb8)

/** Non-zero when a cursor is installed. [inf] Was Ghidra DAT_0020fec4 (DOS 0x20fec4). */
#define g_cursor_installed (DAT_0020fec4)

/** Cursor lock; -1 = unlocked. [inf] Was Ghidra DAT_001597cc (DOS 0x1597cc). */
#define g_cursor_locked (DAT_001597cc)

/** Cursor slot table (stride 0xc: id, image at +8). [inf] Was Ghidra DAT_00159888 (DOS 0x159888). */
#define g_cursor_slot_table (DAT_00159888)

/** Currently selected cursor slot. [inf] Was Ghidra DAT_0020fea0 (DOS 0x20fea0). */
#define g_cursor_current_slot (DAT_0020fea0)

/** Per-depth saved cursor state (dword array). [inf] Was Ghidra DAT_0020ffc8 (DOS 0x20ffc8). */
#define g_cursor_stack_state (DAT_0020ffc8)

/** Cursor stack entries (stride 0xc, depth g_cursor_depth). [inf] Was Ghidra DAT_0020fed8 (DOS 0x20fed8). */
#define g_cursor_stack (DAT_0020fed8)

/** Image field of each cursor stack entry (+8). [inf] Was Ghidra DAT_0020fee0 (DOS 0x20fee0). */
#define g_cursor_stack_image (DAT_0020fee0)

/** Non-zero when the cursor is hidden. [inf] Was Ghidra DAT_0020fea8 (DOS 0x20fea8). */
#define g_cursor_hidden (DAT_0020fea8)

/** Cleared by awaycurs_install_cursor. [inf] Was Ghidra DAT_0020fed0 (DOS 0x20fed0). */
#define g_cursor_pending (DAT_0020fed0)

/** Idle cursor animation record (frame index at +0xc). [inf] Was Ghidra DAT_0020fdd8 (DOS 0x20fdd8). */
#define g_cursor_idle_anim (DAT_0020fdd8)

/** Idle cursor animation frame, cycles modulo 0xf. [inf] Was Ghidra DAT_0020fde4 (DOS 0x20fde4). */
#define g_cursor_idle_frame (DAT_0020fde4)

/** Capacity of cursor buffer A (compared with the incoming count). [inf] Was Ghidra DAT_00210018 (DOS 0x210018). */
#define g_cursor_buf_a_cap (*(int *)&DAT_00210018)

/** Entry count stored for cursor buffer A. [inf] Was Ghidra DAT_0021001c (DOS 0x21001c). */
#define g_cursor_buf_a_count (DAT_0021001c)

/** Cursor buffer A (16-byte entries). [inf] Was Ghidra DAT_00210028 (DOS 0x210028). */
#define g_cursor_buf_a (DAT_00210028)

/** Source buffer copied (16-byte entries) into A and B. [inf] Was Ghidra DAT_0021002c (DOS 0x21002c). */
#define g_cursor_src_buf (DAT_0021002c)

/** Capacity of cursor buffer B. [inf] Was Ghidra DAT_00210020 (DOS 0x210020). */
#define g_cursor_buf_b_cap (*(int *)&DAT_00210020)

/** Entry count stored for cursor buffer B. [inf] Was Ghidra DAT_00210024 (DOS 0x210024). */
#define g_cursor_buf_b_count (DAT_00210024)

/** Cursor buffer B (16-byte entries). [inf] Was Ghidra DAT_00210030 (DOS 0x210030). */
#define g_cursor_buf_b (DAT_00210030)
/* rand() (DOS 0xb1b57, clib3s.lib) is declared extern "C" in <stdlib.h>. */
undefined4 awaycurs_get_dat_20fdcc(void);
void awaycurs_idle_chatter(void);
void awaycurs_3d61a(void);

int runtime_b1809(...);
int runtime_b186c(...);
int runtime_b55b8(...);
int runtime_b595a(...);
void awaycurs_load_cursors(void);

void awaycurs_bad_timer_val(uint param_1,uint param_2)

{
  int local_20;
  int local_1c;
  uint local_18;

  undefined1 local_14 [4];
  local_18 = 0xffffffff;
  if ((param_1 == 0xffffffff) && (param_2 == 0xffffffff)) {
    return;
  }
  if (param_1 >= 0xfffffffe) {
    if (param_1 != 0xffffffff) {
      DAT_0020fdcc = 0xffffffff;
    }
  }
  else {
    DAT_0020fdcc = param_1;
  }
  if (0xfffffffd < param_2) {
    if (param_2 != 0xffffffff) {
      DAT_0020fdd0 = 0;
      return;
    }
    awaycurs_3cfa9(0xffffffff,*(undefined4 *)&g_vmstate->field_0xe4,local_14,&local_18);
    if (local_18 == 0xffffffff) {
      mono_print("Bad timer val in advice timer for %d\n",param_1);
      return;
    }
    param_2 = local_18;
  }
  if ((*(int *)&g_vmstate->field_0xe4 == 0) && (g_difficulty == 1)) {
    param_2 = param_2 << 1;
  }
  DAT_0020fdd0 = param_2;
  DAT_0020fdd4 = g_game_clock + param_2 * 0x123;
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: return DAT_0020fdcc"
 *  @note DOS VA 0x3cdd5, 30 bytes. */
undefined4 awaycurs_get_dat_20fdcc(void)

{
  return DAT_0020fdcc;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3cdf3, 99 bytes. */
char * awaycurs_find_char_in_line(char *param_1,int param_2)

{
  while (*param_1 != '\n' && *param_1 != '\0') {
    if ((signed char)*param_1 == param_2) {
      return param_1;
    }
    param_1++;
  }
  return ((signed char)*param_1 == param_2) ? param_1 : (char *)0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3ce56, 68 bytes. */
uint awaycurs_skip_line(char **param_1,char *param_2)

{
  for (;;) {
    if (*(*param_1)++ == '\n') {
      return (uint)*param_1;
    }
    if (*param_1 >= param_2) {
      return 0;
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3ce9a, 271 bytes. */
undefined4 awaycurs_find_section(undefined4 param_1,int param_2,undefined4 param_3)

{
  undefined4 local_14;

  local_14 = param_1;
  while (runtime_b55b8(local_14) != param_2) {
    if (awaycurs_skip_line(&local_14,param_3) == 0) {
      return 0;
    }
    while (awaycurs_find_char_in_line(local_14,0x23) == (char *)0x0) {
      if (runtime_b186c(local_14,"EOF",3) == 0) {
        return 0;
      }
      if (awaycurs_skip_line(&local_14,param_3) == 0) {
        return 0;
      }
    }
    if (awaycurs_skip_line(&local_14,param_3) == 0) {
      return 0;
    }
    if (runtime_b186c(local_14,"EOF",3) == 0) {
      return 0;
    }
  }
  if (awaycurs_skip_line(&local_14,param_3) == 0) {
    return 0;
  }
  return local_14;
}

extern char * PTR_s_ANYONE_00159838;
/** @brief (not yet identified)
 *  @note DOS VA 0x3cfa9, 589 bytes. */
char * awaycurs_3cfa9(int param_1,int param_2,undefined4 *param_3,int *param_4)

{
  char *local_2c;
  uint local_28;
  int local_24;
  char *local_20;
  int local_1c;
  int local_18;
  uint local_14;

  if (DAT_0020fdcc == -1) {
    return (char *)0x0;
  }
  local_1c = *(int * ) & g_vmstate->field_0xdc + *(int * ) & g_vmstate->field_0xe0;
  local_20 = (char *)awaycurs_find_section(*(undefined4 *)&g_vmstate->field_0xdc,DAT_0020fdcc,local_1c);
  if (local_20 != (char *)0x0) {
    *param_4 = runtime_b55b8(local_20);
    local_28 = (uint)(param_2 == 2);
    local_14 = local_28;
    if (awaycurs_skip_line(&local_20,local_1c) != 0) {
      local_18 = 0;
      while (local_18 != local_14) {
        while (awaycurs_find_char_in_line(local_20,0x7e) == (char *)0x0) {
          if ((runtime_b186c(local_20,"EOF",3) == 0) || (awaycurs_skip_line(&local_20,local_1c) == 0)) {
            return (char *)0x0;
          }
        }
        local_18++;
        if (awaycurs_skip_line(&local_20,local_1c) == 0) {
          return (char *)0x0;
        }
      }
      local_2c = awaycurs_find_char_in_line(local_20,0x2c);
      if (local_2c == (char *)0x0) {
        return (char *)0x0;
      }
      while ((*local_20 != '#' && (*local_20 != '~'))) {
        for (local_18 = 0; (unsigned)local_18 < 10; ++local_18) {
          if (runtime_b1809(local_20,(&PTR_s_ANYONE_00159838)[local_18 * 2],strlen((&PTR_s_ANYONE_00159838)[local_18 * 2])) == 0) {
            if (*(int *)(&g_cursor_slot_ids + local_18 * 8) == param_1) {
              do {
                local_2c++;
              } while (*local_2c == ' ');
              *param_3 = (undefined4)(awaycurs_find_char_in_line(local_20,10) + (-1 - (int)local_2c));
              return local_2c;
            }
            break;
          }
        }
        if ((awaycurs_skip_line(&local_20,local_1c) == 0) || (local_2c = awaycurs_find_char_in_line(local_20,0x2c), local_2c == (char *)0x0)) {
          return (char *)0x0;
        }
      }
    }
  }
  return (char *)0x0;
}

/** current away-team cursor mode (-1 = inactive). Was Ghidra DAT_0020fdcc (DOS 0x20fdcc). */
#define g_away_cursor_mode     DAT_0020fdcc /**< DOS 0x20fdcc: current away-team cursor mode (-1 = inactive) */
/** idle chatter interval in seconds (0 = disabled). Was Ghidra DAT_0020fdd0 (DOS 0x20fdd0). */
#define g_chatter_interval_sec DAT_0020fdd0 /**< DOS 0x20fdd0: idle chatter interval in seconds (0 = disabled) */
/** next g_game_clock tick to trigger idle chatter. Was Ghidra DAT_0020fdd4 (DOS 0x20fdd4). */
#define g_next_chatter_tick    DAT_0020fdd4 /**< DOS 0x20fdd4: next g_game_clock tick to trigger idle chatter */

enum { AWAYCURS_TICKS_PER_SECOND = 0x123 };
/** @brief Periodic idle chatter trigger for away-team members: when the idle timer expires,
 *  picks a random away-team member who has an eligible idle remark and speaks it via talk_string().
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
    if (awaycurs_3cfa9(party_ids[chosen_idx], *(undefined4 *)((char *)g_vmstate + 0xe4), &screen_x, &screen_y) != 0) {
      break;
    }
    party_ids[chosen_idx] = party_ids[remaining];
  }
  if ((remaining >= 0) & (party_count == 4)) {
    crew_obj = (undefined1 *)object_find(party_ids[chosen_idx]);
    if (crew_obj != (undefined1 *)0x0) {
      talk_string(*(undefined4 *)((char *)g_vmstate + 0x24), crew_obj, party_ids[chosen_idx], "!0", -1, -1, -1);
    }
  }
  g_next_chatter_tick = g_game_clock + g_chatter_interval_sec * AWAYCURS_TICKS_PER_SECOND;
}

void awaycurs_set_cursor(int *param_1)

{
  mouse_hide();
  if (PTR_DAT_001583b8 != &g_cursor_default_image) {
    awayteam_dpmi_int31((Menu *)PTR_DAT_001583b8,g_cursor_dpmi_arg);
  }
  g_cursor_hot_x = (int)(short)*param_1;
  g_cursor_hot_y = *param_1 >> 0x10;
  *(int *)&g_cursor_width = *(int *)((char *)param_1 + 2) >> 0x10;
  *(int *)&g_cursor_height = param_1[1] >> 0x10;
  PTR_DAT_001583b8 = (undefined *)param_1[2];
  g_cursor_dpmi_arg = g_cursor_hot_x * g_cursor_hot_y * 2;
  if ((Menu *)PTR_DAT_001583b8 != (Menu *)&g_cursor_default_image) {
    awayteam_359be((Menu *)PTR_DAT_001583b8,g_cursor_dpmi_arg);
  }
  mouse_show();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3d42f, 84 bytes. */
void awaycurs_3d42f(undefined2 *param_1)

{
  *param_1 = (undefined2)g_cursor_hot_x;
  param_1[1] = (undefined2)g_cursor_hot_y;
  param_1[2] = g_cursor_width;
  param_1[3] = g_cursor_height;
  *(undefined **)(param_1 + 4) = (undefined *)(PTR_DAT_001583b8);
  return;
}

void awaycurs_load_cursors(void)

{
  int local_24;
  undefined1 local_20 [4];
  void *local_1c;
  Menu *local_18;
  Menu *local_14;
  
  g_cursor_bitmaps = (undefined4)(_ncalloc(0xc7c8,"cursor","..\\objects\\awaycurs.cpp",0x80));
  if (g_cursor_bitmaps != 0) {
    local_1c = (void *)(g_cursor_bitmaps);
    local_18 = (Menu *)resmgr_2160c("cursor.dat",(SCRIPT *)local_20);
    local_14 = local_18;
    for (local_24 = 0; local_24 < 0xc; local_24++) {
      *(void **)(&g_cursor_slot_image + local_24 * 0xc) = local_1c;
      awayteam_33cdc(local_14,*(undefined4 *)(&g_cursor_slot_image + local_24 * 0xc));
      local_14 = (Menu *)((int)&local_14->field728_0x354 + 3);
      local_1c = (void *)((int)local_1c + 0x6a6);
    }
    resmgr_free(local_18);
    local_18 = (Menu *)resmgr_2160c("waitcurs.dat",(SCRIPT *)local_20);
    local_14 = local_18;
    for (local_24 = 0; local_24 < 0xf; local_24++) {
      *(void **)(&g_cursor_slot_bitmap + local_24 * 0xc) = local_1c;
      *(undefined2 *)(&g_cursor_slot_w + local_24 * 0xc) = 0x20;
      *(undefined2 *)(&g_cursor_slot_h + local_24 * 0xc) = 0x20;
      *(undefined2 *)(&g_cursor_slot_hot_x + local_24 * 0xc) = 0x10;
      *(undefined2 *)(&g_cursor_slot_hot_y + local_24 * 0xc) = 0x10;
      awayteam_33cdc(local_14,*(undefined4 *)(&g_cursor_slot_bitmap + local_24 * 0xc));
      local_14 = (Menu *)&local_14[1].field_0xac;
      local_1c = (void *)((int)local_1c + 0x800);
    }
    resmgr_free(local_18);
    *(short *)&g_cursor_cur_hot_x = *(short *)&g_cursor_hot_x;
    *(short *)&g_cursor_cur_hot_y = *(short *)&g_cursor_hot_y;
    *(short *)&g_cursor_cur_width = *(short *)&g_cursor_width;
    *(short *)&g_cursor_cur_height = *(short *)&g_cursor_height;
    g_cursor_cur_image = (undefined4)(PTR_DAT_001583b8);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3d61a, 119 bytes. */
void awaycurs_3d61a(void)

{
  if (g_cursor_bitmaps != 0) {
    sprite_free(g_cursor_bitmaps,"..\\objects\\awaycurs.cpp",0xae);
    g_cursor_bitmaps = 0;
    if (g_cursor_installed != 0) {
      sprite_free(g_cursor_installed,"..\\objects\\awaycurs.cpp",0xb3);
      g_cursor_installed = 0;
    }
    awaycurs_set_cursor(&g_cursor_cur_hot_x);
  }
  return;
}

void awaycurs_select_cursor(int param_1,int param_2)

{
  int slot;
  char *entry;
  switch (param_1) {
  case 0:
    slot = 0;
    break;
  case 3:
    slot = 2;
    if (g_cursor_locked != -1) return;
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
    slot = param_1;
    break;
  case -1:
    awaycurs_set_cursor(&g_cursor_cur_hot_x);
    return;
  }
  if (param_2 != 0) {
    slot++;
  }
  entry = (char *)&g_cursor_slot_table + slot * 0xc;
  if (slot == g_cursor_current_slot && PTR_DAT_001583b8 == *(undefined **)(entry + 8)) {
  } else {
    g_cursor_current_slot = slot;
    awaycurs_set_cursor(entry);
  }
  return;
}

/** depth of the pushed-cursor stack (signed). Was Ghidra DAT_0020fed4 (DOS 0x20fed4). */
#define g_cursor_depth (*(int *)&DAT_0020fed4)  /**< DOS 0x20fed4: depth of the pushed-cursor stack (signed) */

/** @brief Push (param_1 > 0) or pop (param_1 == 0) the cursor stack, saving/restoring the idle timer; returns the depth.
 *  @note DOS VA 0x3d791 [asm]. */
int awaycurs_cursor_stack(int param_1)

{
  if (param_1 > 0) {
    if (g_cursor_depth >= 0x14) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    *(int *)(&g_cursor_stack_state + g_cursor_depth * 4) = g_window_item_busy;
    g_window_item_busy = 0;
    awaycurs_3d42f(&g_cursor_stack + g_cursor_depth++ * 0xc);
    if (g_cursor_cur_image != 0) {
      awaycurs_set_cursor(&g_cursor_cur_hot_x);
    }
  }
  else {
    if (param_1 == 0) {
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
/** the cursor being installed. Was Ghidra DAT_0020febc (DOS 0x20febc). */
#define g_cursor_cur (*(CursorImage *)&DAT_0020febc)    /**< DOS 0x20febc: the cursor being installed */
/** copy of the installed cursor. Was Ghidra DAT_0020fec8 (DOS 0x20fec8). */
#define g_cursor_saved (*(CursorImage *)&DAT_0020fec8)  /**< DOS 0x20fec8: copy of the installed cursor */
/** the cursor being installed. Was Ghidra DAT_0020febc (DOS 0x20febc). */
#define CURSOR_W (*(int *)((char *)&DAT_0020febc - 2) >> 16)  /**< g_cursor_cur.w, loaded as the original does */
/** the cursor being installed. Was Ghidra DAT_0020febc (DOS 0x20febc). */
#define CURSOR_H (*(int *)&DAT_0020febc >> 16)                /**< g_cursor_cur.h */

/** @brief Build and install the away-team cursor from sprite param_1 (0 restores the default arrow).
 *  @note DOS VA 0x3d89d [asm]. */
void awaycurs_install_cursor(int param_1,undefined4 param_2)

{
  Menu *self;
  int hot_y;
  int hot_x;
  int *entry_ptr;
  char *pixels;
  int i;

  if (g_cursor_installed != 0) {
    for (i = 0; i < (int)DAT_0020fed4; i = i + 1) {
      if (*(int *)(&g_cursor_stack_image + i * 0xc) == (int)g_cursor_installed) {
        *(undefined4 *)(&g_cursor_stack_image + i * 0xc) = 0;
      }
    }
    sprite_free(g_cursor_installed,"..\\objects\\awaycurs.cpp",0x12e);
    g_cursor_installed = 0;
  }
  g_cursor_locked = param_2;
  if (param_1 != 0) {
    if ((sprite_get_width(param_1) < 5) || (sprite_get_height(param_1) < 5)) {
      sprite_step(param_1);
      if ((sprite_get_width(param_1) <= 5) || (sprite_get_height(param_1) <= 5)) {
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      }
    }
    entry_ptr = (int *)awaycurs_3dcb0(param_1);
    g_cursor_cur.w = (short)sprite_get_width(param_1);
    g_cursor_cur.h = (short)sprite_get_height(param_1);
    if (*(short *)entry_ptr != (short)0) {
      hot_x = *(short *)entry_ptr;
    }
    else {
      hot_x = sprite_get_width(param_1) / 2;
    }
    g_cursor_cur.hot_x = (short)hot_x;
    if (*(short *)((char *)entry_ptr + 2) != (short)0) {
      hot_y = *entry_ptr >> 16;
    }
    else {
      hot_y = sprite_get_height(param_1) / 2;
    }
    g_cursor_cur.hot_y = (short)hot_y;
    g_cursor_installed = (undefined4)_ncalloc(CURSOR_H * CURSOR_W * 2,"cursor image","..\\objects\\awaycurs.cpp",0x140);
    if (g_cursor_installed == 0) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    pixels = (char *)awaycurs_3dc90(param_1);
    if (pixels == 0) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    self = (Menu *)util_alloc_zeroed_b(CURSOR_H * CURSOR_W + 0x14,"..\\objects\\awaycurs.cpp",0x147);
    awayteam_333ad(CURSOR_W,CURSOR_H,pixels,self);
    awayteam_33cdc(self,g_cursor_installed);
    awaycurs_set_cursor(&DAT_0020febc);
    g_cursor_saved = g_cursor_cur;
    util_free(self);
  }
  else {
    if (g_cursor_cur_image == 0) {
      awaycurs_3d42f(&g_cursor_cur_hot_x);
    }
    g_cursor_pending = 0;
    awaycurs_set_cursor(&g_cursor_cur_hot_x);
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
    if (g_window_item_busy != 0 && (int)g_window_item_busy < (int)g_game_clock && awayteam_3575c()) {
          if (*(char *)&g_cursor_hidden == (char)0) {
            awaycurs_3d42f(&g_cursor_idle_anim);
            g_cursor_hidden = 1;
          }
          g_window_item_busy = g_game_clock + 100;
          g_cursor_idle_frame = ((int)g_cursor_idle_frame + 1) % 0xf;
          awaycurs_set_cursor(&g_cursor_slot_w + g_cursor_idle_frame * 0xc);
    }
    break;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3dc90, 31 bytes. */
undefined4 awaycurs_3dc90(int param_1)

{
  return *(undefined4 *)(param_1 + 0x58);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3dcb0, 31 bytes. */
int awaycurs_3dcb0(int param_1)

{
  return param_1 + 100;
}

/** @brief Closest point on a segment (clamped projection) and its distance
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3dcd0, 374 bytes. */
int awaycurs_dist_to_segment(int param_1,int param_2,int param_3,int param_4,int param_5,int param_6,
                int *param_7,int *param_8)

{
  double unused_v;
  double u;
  double len2;
  int d;

  d = param_3 - param_1;
  len2 = (double)(d * d);
  d = param_4 - param_2;
  len2 = (double)(d * d) + len2;
  u = (double)((param_2 - param_6) * (param_2 - param_4) - (param_1 - param_5) * (param_3 - param_1)) / len2;
  unused_v = (double)((param_2 - param_6) * (param_3 - param_1) - (param_1 - param_5) * (param_4 - param_2)) / len2;
  if (0.0 > u) {
    *param_7 = param_1;
    *param_8 = param_2;
  }
  else {
    if (u > 1.0) {
      *param_7 = param_3;
      *param_8 = param_4;
    }
    else {
      *param_7 = (int)((param_3 - param_1) * u + param_1);
      *param_8 = (int)((param_4 - param_2) * u + param_2);
    }
  }
  d = *param_7 - param_5;
  len2 = (double)(d * d);
  d = *param_8 - param_6;
  len2 = (double)(d * d) + len2;
  return (int)sqrt(len2);
}

/** @brief Segment/segment intersection (returns -1,-1 for none)
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3de46, 322 bytes. */
void awaycurs_segment_intersect(int param_1,int param_2,int param_3,int param_4,int param_5,int param_6,
                 int param_7,int param_8,undefined4 *param_9,undefined4 *param_10)

{
  float det;
  float num_u;
  float num_t;
  float u;
  float t;

  det = (float)((param_3 - param_1) * (param_8 - param_6) - (param_4 - param_2) * (param_7 - param_5));
  num_u = (float)((param_2 - param_6) * (param_7 - param_5) - (param_1 - param_5) * (param_8 - param_6));
  num_t = (float)((param_2 - param_6) * (param_3 - param_1) - (param_1 - param_5) * (param_4 - param_2));
  if ((*(unsigned *)&det & 0x7fffffff) == 0) {
    *param_9 = 0xffffffff;
    *param_10 = 0xffffffff;
  }
  else {
    u = num_u / det;
    t = num_t / det;
    if ((((0.0f > u) || (1.0f < u)) || (0.0f > t)) || (1.0f < t)) {
      *param_9 = 0xffffffff;
      *param_10 = 0xffffffff;
    }
    else {
      *param_9 = (int)((param_3 - param_1) * u + param_1);
      *param_10 = (int)((param_4 - param_2) * u + param_2);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3df88, 93 bytes. */
int awaycurs_distance(int param_1,int param_2,int param_3,int param_4)

{
  int dx;
  int dy;
  int sum;

  dx = param_3 - param_1;
  dy = param_4 - param_2;
  sum = dx * dx + dy * dy;
  return (int)sqrt((double)sum);
}

/** Make (x, y) a cell inside the screen's walk region (screen +4: a count byte at +3, then 6-byte cells of
 *  short id, x, y from +2). A listed cell is kept; otherwise the nearest cell within 10 steps that
 *  awaycurs_point_in_polygon accepts replaces it.
 *  @return 1, or 0 when none is found.
 *  @note DOS VA 0x3dfe5 [asm]. */
int awaycurs_3dfe5(int *x, int *y, char *screen)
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
        if ((signed char)awaycurs_point_in_polygon(*(int *)(screen + 4), tx, ty) != 0) {
          *x = tx;
          *y = ty;
          return 1;
        }
      }
  mono_print("Didn't find region.\n");
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3e100, 425 bytes. */
short * awaycurs_nearest_region_edge(undefined4 *param_1,undefined4 *param_2)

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

  list = *(short **)&g_vmstate->field_0xd4;
  region = (short *)0x0;
  best = (short *)0x0;
  x = *param_1;
  y = *param_2;
  best_dist = 999999999;
  i = 0;
  for (; i < *list; ++i) {
    int out_x;
    int out_y;

    flag = (char *)regions_flag_ptr(*(undefined4 *)(list + i * 4 + 1));
    if ((flag != (char *)0x0) && ((signed char)*flag == 1)) {
      region = (short *)((char *)list + 2 + i * 8);
      for (j = 0; j < **(int **)(region + 2) >> 0x18; ++j) {
        dist = awaycurs_dist_to_segment(*(int * )(*(int * )(region + 2) + 2 + j * 6) >> 0x10,*(int * )(j * 6 + *(int * )(region + 2) + 4) >> 0x10,*(int * )(((j + 1) % (* *(int * *)(region + 2) >> 0x18)) * 6 + *(int * )(region + 2) + 2) >> 0x10,*(int * )(*(int * )(region + 2) + ((j + 1) % (* *(int * *)(region + 2) >> 0x18)) * 6 + 4) >> 0x10,*param_1,*param_2,&out_x,&out_y);
        if (dist < best_dist) {
          x = out_x;
          best_dist = dist;
          y = out_y;
          best = region;
          awaycurs_3dfe5(&x,&y,(char *)region);
        }
      }
    }
  }
  *param_1 = x;
  *param_2 = y;
  return best;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3e2a9, 947 bytes. */
int awaycurs_3e2a9(int param_1,int *param_2,int param_3,int param_4,char *param_5,int param_6)

{
  int iVar4;
  uint extraout_var;
  undefined4 uVar1;
  short *local_68;
  int local_64;
  Menu *local_60;
  Menu *local_5c;
  int local_58;
  int local_54;
  int local_50;
  int local_4c;
  int local_48;
  int local_44;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  undefined4 local_30;
  int local_2c;
  int local_28;
  int local_24;
  char *local_20;
  Menu *local_1c;
  undefined4 *local_18;
  Menu *local_14;

  local_24 = 0;
  local_1c = (Menu *)(g_vmstate->awayTeam);
  local_18 = *(undefined4 **)&g_vmstate->field_0xa0;
  local_14 = (Menu *)0x0;
  while ( true ) {
    while (local_1c != (Menu *)0x0) {
      (*(undefined1 *)((char *)&uVar1 + 0)) = local_1c->field0_0x0;
      (*(undefined1 *)((char *)&uVar1 + 1)) = local_1c->field1_0x1;
      (*(undefined2 *)((char *)&uVar1 + 2)) = local_1c->field2_0x2;
      local_14 = (Menu *)lists_push_front(local_14,uVar1);
      local_1c = *(Menu **)((char *)local_1c + 8);
    }
    if (local_18 == (undefined4 *)0x0) {
      break;
    }
    local_1c = (Menu *)local_18;
    local_18 = (undefined4 *)0x0;
  }
  while ( true ) {
    local_50 = 999999999;
    local_5c = (Menu *)0x0;
    local_2c = *(int *)(*param_2 * 0x10 + param_1 + -0x10);
    local_28 = *(int *)(*param_2 * 0x10 + param_1 + -0xc);
    for (local_1c = local_14; local_1c != (Menu *)0x0;
        local_1c = *(Menu **)((int)&local_1c->field5_0x6 + 2)) {
      local_60 = *(Menu **)local_1c;
      (*(undefined1 *)((char *)&iVar4 + 0)) = local_60->field0_0x0;
      (*(undefined1 *)((char *)&iVar4 + 1)) = local_60->field1_0x1;
      (*(undefined2 *)((char *)&iVar4 + 2)) = local_60->field2_0x2;
      if ((iVar4 != param_6) && ((int)(awayteam_sprite_has_path(local_60->field141_0xe8)) == 0)) {
        local_38 = *(int *)&local_60->field8_0x10 - (((int)local_60->field23_0x3c >> 0x10) - ((int)local_60->field23_0x3c >> 0x1f) >> 1);
        local_34 = *(int *)&local_60->field8_0x10 + (((unsigned)local_60->field23_0x3c >> 0x10) - ((int)local_60->field23_0x3c >> 0x1f) >> 1);
        if ((local_38 <= param_3) && (((param_3 <= local_34 && (awaycurs_segment_intersect(local_2c,local_28,param_3,param_4,local_38,local_60->field10_0x14,local_34, local_60->field10_0x14,&local_58,&local_54), local_58 != -1)) && (local_4c = (local_58 - local_2c) * (local_58 - local_2c) + (local_54 - local_28) * (local_54 - local_28), local_4c < local_50)))) {
          if (runtime_b595a(param_3 - local_38) < runtime_b595a(param_3 - local_34)) {
            local_40 = local_38 + -1;
            if (runtime_b595a((local_60->field10_0x14 + -1) - param_4) < runtime_b595a((local_60->field10_0x14 + 1) - param_4)) {
              local_3c = local_60->field10_0x14 + -1;
            }
            else {
              local_3c = local_60->field10_0x14 + 1;
            }
          }
          else {
            local_40 = local_34 + 1;
            if (runtime_b595a((local_60->field10_0x14 + -1) - param_4) < runtime_b595a((local_60->field10_0x14 + 1) - param_4)) {
              local_3c = local_60->field10_0x14 + -1;
            }
            else {
              local_3c = local_60->field10_0x14 + 1;
            }
          }
          if ((local_2c != local_40) || (local_28 != local_3c)) {
            local_68 = awaycurs_3f511(local_40,local_3c,0);
            if (local_68 != (short *)0x0) {
              local_20 = (char *)regions_flag_ptr(*(undefined4 *)local_68);
              if (((local_20 != (char *)0x0) && (*local_20 == '\x01'))) {
                local_50 = local_4c;
                local_48 = local_40;
                local_44 = local_3c;
                local_30 = *(undefined4 *)local_68;
                local_5c = local_60;
              }
              else {
                local_30 = *(undefined4 *)param_5;
              }
            }
            else {
              local_30 = *(undefined4 *)param_5;
            }
          }
        }
      }
    }
    if (local_50 == 999999999) {
      break;
    }
    local_14 = (Menu *)lists_remove(local_14,local_5c);
    if ((*(int * )(*param_2 * 0x10 + param_1 + -0x10) != local_48) || (*(int * )(param_1 + *param_2 * 0x10 + -0xc) != local_44)) {
      *(short *)(*param_2 * 0x10 + param_1 + 0xc) = (short)(signed char)local_30;
      *(undefined4 *)param_5 = local_30;
      *(int *)(*param_2 * 0x10 + param_1) = local_48;
      *(int *)(*param_2 * 0x10 + param_1 + 4) = local_44;
      *param_2 = *param_2 + 1;
      local_24++;
    }
  }
  *(short *)(*param_2 * 0x10 + param_1 + 0xc) = (signed char)*param_5;
  lists_free(local_14,0);
  return local_24;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3e65c, 311 bytes. */
int awaycurs_path_append(int param_1,int *param_2,int param_3,int param_4,undefined4 param_5,
                undefined4 param_6)

{
  int start;
  int j;
  int count;

  if (*param_2 > 1) {
    if (*(int *)(*param_2 * 0x10 + param_1 + -0x10) == param_3 && *(int *)(*param_2 * 0x10 + param_1 + -0xc) == param_4) {
        *(short *)(*param_2 * 0x10 + param_1 + -4) = (short)(signed char)param_5;
      return 0;
    }
  }
  start = *param_2 - 1;
  count = awaycurs_3e2a9(param_1,param_2,param_3,param_4,&param_5,param_6);
  *(short *)(*param_2 * 0x10 + param_1 + 0xc) = (short)(signed char)param_5;
  *(int *)(*param_2 * 0x10 + param_1) = param_3;
  *(int *)(*param_2 * 0x10 + param_1 + 4) = param_4;
  (*param_2)++;
  count++;
  for (j = start; j < *param_2; ++j) {
    *(short *)(j * 0x10 + param_1 + 8) = (short)(signed char)awayteam_facing_for_step(*(undefined4 *)(j * 0x10 + param_1 + -0x10), *(undefined4 *)(j * 0x10 + param_1 + -0xc), *(undefined4 *)(j * 0x10 + param_1), *(undefined4 *)(j * 0x10 + param_1 + 4));
  }
  return count;
}

/** A step of a walking path (0x10 bytes). */
struct CursorPathPoint {
  int x, y;
  short facing;            /**< +0x08 awayteam_facing_for_step */
  short unknown_0a;
  short region;            /**< +0x0c id of the walk region it lies in */
  short unknown_0e;
};

/** The neighbours of a walk region, behind its points: which region each one is, and the edge they share. */
struct RegionLinks {
  signed char count;
  struct { signed char region, edge; } link[1];
};

/** The path tables of the search (DOS 0x210028..0x210030). */
#define g_path_whole (*(CursorPathPoint **)&g_cursor_buf_a)
#define g_path_work (*(CursorPathPoint **)&g_cursor_src_buf)
#define g_path_closest (*(CursorPathPoint **)&g_cursor_buf_b)

/** @brief Searches the walk regions, depth first, for the shortest path to a point.
 *  The shortest complete path is left in g_path_whole; if there is none, g_path_closest has the one that ends nearest to the point.
 *  @param region where the path has got to, @param target the region of the point (to_x, to_y).
 *  @param path the steps so far, *count of them; put back before it returns.
 *  @return 1 when the target region was reached from this region itself.
 *  @note DOS VA 0x3e793, 2308 bytes. */
int awaycurs_3e793(ScreenRegion *region, ScreenRegion *target, int depth, int *count, CursorPathPoint *path, int to_x, int to_y, int person)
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

  regions = *(ScreenRegions **)&g_vmstate->field_0xd4;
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
    if (length < g_cursor_buf_a_cap) {
      g_cursor_buf_a_cap = length;
      g_cursor_buf_a_count = *count;
      memcpy(g_cursor_buf_a, g_cursor_src_buf, *count * sizeof(CursorPathPoint));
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
      if (length < g_cursor_buf_a_cap) {
        g_cursor_buf_a_cap = length;
        g_cursor_buf_a_count = *count;
        memcpy(g_cursor_buf_a, g_cursor_src_buf, *count * sizeof(CursorPathPoint));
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
        awaycurs_3dfe5(&x, &y, (char *)&regions->regions[next]);
        flag = (int *)regions_flag_ptr(regions->regions[next].id);
        if (flag != 0 && (*flag & 1) != 0) {
          region->shape->visited = (char)depth + 1;
          added = awaycurs_path_append((int)path, count, x, y, regions->regions[next].id, person);
          length = awaycurs_distance(x, y, to_x, to_y);
          if (length < g_cursor_buf_b_cap) {
            g_cursor_buf_b_cap = length;
            g_cursor_buf_b_count = *count;
            memcpy(g_cursor_buf_b, g_cursor_src_buf, *count * sizeof(CursorPathPoint));
          }
          if (regions->regions[next].shape->count >= 0) {
            result = awaycurs_3e793(&regions->regions[next], target, depth + 1, count, path, to_x, to_y, person);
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
    if (length < g_cursor_buf_b_cap) {
      g_cursor_buf_b_cap = length;
      memcpy(g_cursor_buf_b, g_cursor_src_buf, *count * sizeof(CursorPathPoint));
      g_cursor_buf_b_count = *count;
      if (awaycurs_3dfe5(&x1, &y1, (char *)region) != 0) {
        extended = 1;
        g_path_closest[*count].x = x1;
        g_path_closest[*count].y = y1;
        g_path_closest[*count].region = (signed char)region->id;
        g_path_closest[*count].facing = (signed char)awayteam_facing_for_step(g_path_closest[*count - 1].x, g_path_closest[*count - 1].y, g_path_closest[*count].x, g_path_closest[*count].y);
      }
    }
  }
  if (extended != 0) {
    g_cursor_buf_b_count++;
  }
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3f097, 102 bytes. */
undefined1 awaycurs_point_in_region(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  int idx;
  int base;

  base = *(int *)&g_vmstate->field_0xd4;
  idx = regions_find_index(param_3);
  if (idx >= 0) {
    if (awaycurs_3dfe5(param_1,param_2,(char *)(base + 2 + idx * 8))) {
      return 1;
    }
  }
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3f0fd, 743 bytes. */
void awaycurs_3f0fd(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 int *param_5,void *param_6,Object *param_7)

{
  short *local_824;
  short *local_820;
  short *psVar1;
  undefined1 local_818 [1024];
  int local_418 [256];
  int local_18;
  int local_14;
  
  g_cursor_buf_a = (undefined4)(param_6);
  g_cursor_src_buf = (undefined4)(local_418);
  g_cursor_buf_a_count = 0;
  g_cursor_buf_a_cap = 999999999;
  *param_5 = 0;
  g_cursor_buf_b = (undefined4)(local_818);
  g_cursor_buf_b_cap = 999999999;
  g_cursor_buf_b_count = 0;
  psVar1 = *(short **)&g_vmstate->field_0xd4;
  if (psVar1 != (short *)0x0) {
    for (local_18 = 0; local_18 < *psVar1; local_18 = local_18 + 1) {
      *(undefined1 *)(*(int *)(psVar1 + local_18 * 4 + 3) + 1) = 0;
    }
    local_820 = (short *)0x0;
    local_14 = -1;
    if (param_7->sprite != (void *)0x0) {
      local_14 = regions_4015c(param_7->sprite);
    }
    if (local_14 != -1) {
      if (awaycurs_point_in_region(&param_1,&param_2,local_14)) {
        local_820 = (short *)((char *)psVar1 + 2 + regions_find_index(local_14) * 8);
      }
    }
    if (local_820 == (short *)0x0) {
      if (param_7->region != 0xffffffff) {
        if (awaycurs_point_in_region(&param_1,&param_2,param_7->region)) {
          local_820 = (short *)((char *)psVar1 + 2 + regions_find_index(param_7->region) * 8);
        }
      }
    }
    if ((local_820 == (short *)0x0) || (((int)param_7->id < 0x10 && ((signed char)*(char *)regions_flag_ptr(*(undefined4 *)local_820) != 1)))) {
      local_820 = awaycurs_3f511(param_1,param_2,2);
    }
    if (local_820 != (short *)0x0) {
      local_824 = awaycurs_3f511(param_3,param_4,0);
      if (local_824 == (short *)0x0) {
        local_824 = awaycurs_nearest_region_edge(&param_3,&param_4);
      }
      *(int *)((char *)local_418 + *param_5 * 0x10) = param_1;
      *(int *)((char *)local_418 + *param_5 * 0x10 + 4) = param_2;
      *(short *)((char *)local_418 + *param_5 * 0x10 + 0xc) = (short)(signed char)*local_820;
      *(short *)((char *)local_418 + *param_5 * 0x10 + 8) = 6;
      *param_5 = *param_5 + 1;
      if (**(int **)(local_820 + 2) >> 0x18 >= 0) {
        awaycurs_3e793((ScreenRegion *)local_820,(ScreenRegion *)local_824,1,param_5,(CursorPathPoint *)local_418,param_3,param_4,param_7->id);
      }
      if (g_cursor_buf_a_count == 0) {
        memcpy(g_cursor_buf_a,local_818,g_cursor_buf_b_count << 4);
        *param_5 = g_cursor_buf_b_count;
      }
      else {
        *param_5 = g_cursor_buf_a_count;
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
int awaycurs_point_in_polygon(int *param_1,int param_2,int param_3)

{
  int local_1c;
  int local_18;
  int bVar1;

  bVar1 = 0;
  local_1c = 0;
  local_18 = (*param_1 >> 0x18) + -1;
  for (; local_1c < *param_1 >> 0x18; local_18 = local_1c++) {
    if ((((*(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10 <= param_3) && (param_3 < *(int *)((int)param_1 + local_18 * 6 + 4) >> 0x10)) || ((*(int *)((int)param_1 + local_18 * 6 + 4) >> 0x10 <= param_3 && (param_3 < *(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10)))) && (param_2 < (*(int *)((int)param_1 + local_1c * 6 + 2) >> 0x10) + ((param_3 - (*(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10)) * ((*(int *)((int)param_1 + local_18 * 6 + 2) >> 0x10) - (*(int *)((int)param_1 + local_1c * 6 + 2) >> 0x10))) / ((*(int *)((int)param_1 + local_18 * 6 + 4) >> 0x10) - (*(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10)))) {
      bVar1 = !bVar1;
    }
  }
  return bVar1;
}

/** @brief Finds the region under a point. Mode 0: a type-1 region that contains it. Mode 1: also a type-0 region. Mode 2: first a type-1 region, otherwise the nearest region within a 10-pixel box, searched in growing rings 1..10
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x134ea8.
 *  @note DOS VA 0x3f511, 676 bytes. */
#pragma pack(1)
struct AwayRegion { int key; int poly; };
struct AwayRegionList { short count; AwayRegion e[1]; };
#pragma pack()
short * awaycurs_3f511(int param_1,int param_2,signed char param_3)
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
  p = *(AwayRegionList **)&g_vmstate->field_0xd4;
  if (p == 0)
    return 0;
  if ((*(char *)&param_3) == (char)0) {
    cand = 0;
    for (i = 0; p->count > i; ++i) {
      f = (signed char *)regions_flag_ptr(p->e[i].key);
      if (f != 0) {
        if (*f == 1) {
          if (awaycurs_point_in_polygon(p->e[i].poly, param_1, param_2) != 0)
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
      if (awaycurs_point_in_polygon(p->e[i].poly, param_1, param_2) != 0) {
        if (*f == 1)
          return (short *)&p->e[i];
        if (*f == 0)
          cand = &p->e[i];
      }
    }
  }
  if ((*(char *)&param_3) == (char)1)
    return (short *)cand;
  cand = 0;
  best = 0;
  for (i = 1; i <= 0xa; ++i) {
    for (dx = -i; dx <= i; ++dx) {
      for (dy = -i; dy <= i; ++dy) {
        x = param_1 + dx;
        y = param_2 + dy;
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

void awaycurs_entrance_slot(int param_1,int param_2,int param_3,int *param_4,int *param_5)

{
  short *list;
  int iVar2;
  int i;

  list = *(short **)&g_vmstate->field_0xd0;
  for (i = 0; *list > i; ++i) {
    if (*(int *)(list + i * 4 + 1) == param_1) {
      iVar2 = *(int *)(list + i * 4 + 3);
      if ((param_2 < (int)(uint)*(byte *)(iVar2 + 0x1c)) && (param_3 < 4)) {
        *param_4 = *(short *)(param_2 * 0x12 + iVar2 + param_3 * 4 + 0x1f);
        *param_5 = *(short *)(param_2 * 0x12 + iVar2 + param_3 * 4 + 0x21);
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
int awaycurs_3f888(int coordinates, int count, int x, int y)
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
undefined4 awaycurs_3fa61(signed char kind,int x,int y,int *region_id,int *scale)
{
  int regions = *(int *)&g_vmstate->field_0xd4;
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
  region = (RoomRegion *)awaycurs_3f511(x,y,kind);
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
      depth = awaycurs_3f888((int)corners,region->outline->count,x,y);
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

