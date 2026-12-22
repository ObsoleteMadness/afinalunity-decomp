/** @file win.cpp */

#define NOPROTO_mono_debug_shutdown
#define NOPROTO_mono_draw_background
#define NOPROTO_win_2cc8a
#define NOPROTO_win_read_key_into_field
#define NOPROTO_win_2efe3
#define NOPROTO_dbgmenu_file_quit_startrek
#define NOPROTO_dbgmenu_file_view_file
#define NOPROTO_dbgmenu_windows_update_changes
#define NOPROTO_debug_save_alert_level
#define NOPROTO_debug_load_object
#define NOPROTO_debug_load_screen
#define NOPROTO_win_306f0
#define NOPROTO_dbgmenu_combat_target_table
#define NOPROTO_dbgmenu_combat_target_stun
#define NOPROTO_dbgmenu_combat_target_kill
#define NOPROTO_dbgmenu_combat_enterprise_table
#define NOPROTO_dbgmenu_combat_enterprise_stun
#define NOPROTO_mono_debug_init
#define NOPROTO_mono_redraw_all
#define NOPROTO_mono_menu_modal_loop
#define NOPROTO_mono_window_at_pointer
#define NOPROTO_win_2f03c
#define NOPROTO_mono_poll_ui
#define NOPROTO_win_2fd5e
#define NOPROTO_mono_text_entry
#define NOPROTO_dbgmenu_file_save_to_file
#define NOPROTO_dbgmenu_windows_refresh_data
#define NOPROTO_dbgmenu_tools_memory_find_name
#define NOPROTO_dbgmenu_tools_memory_find_min
#define NOPROTO_dbgmenu_tools_memory_find_max
#define NOPROTO_debug_load_world
#define NOPROTO_mono_debug_enabled
#define NOPROTO_win_30781
#define NOPROTO_dbgmenu_objects_display_object_name

#include "platform.h"
#include "types.h"
#include "mouse_poll.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Flag: the mono-monitor debug menu is active. [asm] Was Ghidra DAT_0020fc6c (DOS 0x20fc6c). */
#define g_mono_menu_in (DAT_0020fc6c)

/** Non-zero when the monochrome debug monitor output is enabled. [asm] Was Ghidra DAT_001896ac (DOS 0x1896ac). */
#define g_mono_enabled (DAT_001896ac)

/** Mono debug menu title/item 0 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2c20 (DOS 0xf2c20). */
#define g_mono_menu_title_0 (DAT_000f2c20)

/** Mono debug menu title/item 1 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2c6c (DOS 0xf2c6c). */
#define g_mono_menu_title_1 (DAT_000f2c6c)

/** Mono debug menu title/item 2 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2ca8 (DOS 0xf2ca8). */
#define g_mono_menu_title_2 (DAT_000f2ca8)

/** Mono debug menu title/item 3 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2ce4 (DOS 0xf2ce4). */
#define g_mono_menu_title_3 (DAT_000f2ce4)

/** Mono debug menu title/item 4 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2d11 (DOS 0xf2d11). */
#define g_mono_menu_title_4 (DAT_000f2d11)

/** Mono debug menu title/item 5 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2d36 (DOS 0xf2d36). */
#define g_mono_menu_title_5 (DAT_000f2d36)

/** Mono debug menu title/item 6 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2d75 (DOS 0xf2d75). */
#define g_mono_menu_title_6 (DAT_000f2d75)

/** Mono debug menu title/item 7 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2da8 (DOS 0xf2da8). */
#define g_mono_menu_title_7 (DAT_000f2da8)

/** Mono debug menu title/item 8 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2dc3 (DOS 0xf2dc3). */
#define g_mono_menu_title_8 (DAT_000f2dc3)

/** Mono debug menu title/item 9 added by mono_debug_init (mono_menu_add). Debug-menu code; unrelated to the generic window code in this module. [inf] Was Ghidra DAT_000f2dd2 (DOS 0xf2dd2). */
#define g_mono_menu_title_9 (DAT_000f2dd2)

/** Head of the mono-monitor debug menu list (walked by mono_menu_add/mono_menubar_click/mono_debug_shutdown). [dec] Was Ghidra DAT_0020fc64 (DOS 0x20fc64). */
#define g_mono_menu_list (DAT_0020fc64)

/** Set to 1 when the mono screen needs a full redraw. [inf] Was Ghidra DAT_0020fca0 (DOS 0x20fca0). */
#define g_mono_redraw_pending (DAT_0020fca0)

/** Number of text rows of the mono screen (0x18 = 24). [inf] Was Ghidra DAT_0020fca4 (DOS 0x20fca4). */
#define g_mono_rows (DAT_0020fca4)

/** Text attribute used for mono drawing (0x70 = black on white). [asm] Was Ghidra DAT_00103370 (DOS 0x103370). */
#define g_mono_attr (DAT_00103370)

/** String appended to the mono window title in win_2cd5d. [inf] Was Ghidra DAT_000f2e96 (DOS 0xf2e96). */
#define g_mono_str_suffix (DAT_000f2e96)

/** Box-drawing character set A (bytes at +1). [inf] Was Ghidra DAT_0010338d (DOS 0x10338d). */
#define g_mono_box_chars_a (DAT_0010338d)

/** Box-drawing character set B (corner bytes). [inf] Was Ghidra DAT_00103385 (DOS 0x103385). */
#define g_mono_box_chars_b (DAT_00103385)

/** Box-drawing character set C. [inf] Was Ghidra DAT_00103389 (DOS 0x103389). */
#define g_mono_box_chars_c (DAT_00103389)

/** Box-drawing character set D. [inf] Was Ghidra DAT_00103391 (DOS 0x103391). */
#define g_mono_box_chars_d (DAT_00103391)

/** Table of per-label widths (dword) used by win_label_too_large. [inf] Was Ghidra DAT_0010339c (DOS 0x10339c). */
#define g_mono_label_widths (DAT_0010339c)

/** Box-drawing character set E (top byte used). [inf] Was Ghidra DAT_00103377 (DOS 0x103377). */
#define g_mono_box_chars_e (DAT_00103377)

/** Box-drawing character set F. [inf] Was Ghidra DAT_00103371 (DOS 0x103371). */
#define g_mono_box_chars_f (DAT_00103371)

/** 0x4f-byte line buffer A of the mono text entry. [inf] Was Ghidra DAT_0020fb90 (DOS 0x20fb90). */
#define g_mono_line_buf_a (DAT_0020fb90)

/** 0x4f-byte line buffer B of the mono text entry. [inf] Was Ghidra DAT_0020fbe0 (DOS 0x20fbe0). */
#define g_mono_line_buf_b (DAT_0020fbe0)

/** Single box-drawing character used by win_2fa69. [inf] Was Ghidra DAT_00103395 (DOS 0x103395). */
#define g_mono_box_char_g (DAT_00103395)

/** Mono cursor column. [inf] Was Ghidra DAT_0020fc30 (DOS 0x20fc30). */
#define g_mono_cursor_col (DAT_0020fc30)

/** Mono cursor row. [inf] Was Ghidra DAT_0020fc34 (DOS 0x20fc34). */
#define g_mono_cursor_row (DAT_0020fc34)

/** Saved attribute written back to the previous cursor cell. [inf] Was Ghidra DAT_0020fc41 (DOS 0x20fc41). */
#define g_mono_saved_attr_b (DAT_0020fc41)

/** Attribute of the cell under the cursor. [inf] Was Ghidra DAT_0020fc40 (DOS 0x20fc40). */
#define g_mono_cell_attr (DAT_0020fc40)

/** Format string 0 written by dbgmenu_file_save_to_file (runtime_b1af5 = fprintf). Debug-menu code in the window module. [inf] Was Ghidra DAT_000f319d (DOS 0xf319d). */
#define g_save_fmt_0 (DAT_000f319d)

/** Format string 1 written by dbgmenu_file_save_to_file (runtime_b1af5 = fprintf). Debug-menu code in the window module. [inf] Was Ghidra DAT_000f31cb (DOS 0xf31cb). */
#define g_save_fmt_1 (DAT_000f31cb)

/** Format string 2 written by dbgmenu_file_save_to_file (runtime_b1af5 = fprintf). Debug-menu code in the window module. [inf] Was Ghidra DAT_000f31f1 (DOS 0xf31f1). */
#define g_save_fmt_2 (DAT_000f31f1)

/** Format string 3 written by dbgmenu_file_save_to_file (runtime_b1af5 = fprintf). Debug-menu code in the window module. [inf] Was Ghidra DAT_000f3220 (DOS 0xf3220). */
#define g_save_fmt_3 (DAT_000f3220)

/** Format string 4 written by dbgmenu_file_save_to_file (runtime_b1af5 = fprintf). Debug-menu code in the window module. [inf] Was Ghidra DAT_000f325a (DOS 0xf325a). */
#define g_save_fmt_4 (DAT_000f325a)

/** Text buffer ("%4d") for the mono counter in win_30846 (first character byte). [asm] Was Ghidra DAT_0020fc44 (DOS 0x20fc44). */
#define g_mono_counter_text (DAT_0020fc44)

/** Second character of the 4-digit counter text, written to mono memory 0xb0002. [asm] Was Ghidra DAT_0020fc45 (DOS 0x20fc45). */
#define g_mono_counter_c1 (DAT_0020fc45)

/** Third character, written to 0xb0004. [asm] Was Ghidra DAT_0020fc46 (DOS 0x20fc46). */
#define g_mono_counter_c2 (DAT_0020fc46)

/** Fourth character, written to 0xb0006. [asm] Was Ghidra DAT_0020fc47 (DOS 0x20fc47). */
#define g_mono_counter_c3 (DAT_0020fc47)

/** Terminator/fifth byte, written to 0xb0008. [asm] Was Ghidra DAT_0020fc48 (DOS 0x20fc48). */
#define g_mono_counter_c4 (DAT_0020fc48)

/** Pointer to mono text memory (0xb000a). [asm] Was Ghidra DAT_0020fc4c (DOS 0x20fc4c). */
#define g_mono_counter_ptr (DAT_0020fc4c)

/** Sixth byte, written to 0xb000a. [asm] Was Ghidra DAT_0020fc49 (DOS 0x20fc49). */
#define g_mono_counter_c5 (DAT_0020fc49)
int runtime_b0b03(...);
int runtime_b0d1e(...);
int runtime_b0f7e(...);
int runtime_b1794(...);
int runtime_b55b8(...);
extern "C" int getch(void); /**< DOS 0xb6fd1 (clib3s.lib): DOS int 21h/AH=08h read char without echo */
void mono_debug_shutdown(void);
void mono_draw_background(void);
void win_2cc8a(void);
void win_read_key_into_field(int widget);
void win_2efe3(int param_1);
void dbgmenu_file_quit_startrek(void);
void dbgmenu_file_view_file(void);
void dbgmenu_windows_update_changes(void);
void debug_save_alert_level(void);
void debug_load_object(void);
void debug_load_screen(void);
void win_306f0(void);
void dbgmenu_combat_target_table(void);
void dbgmenu_combat_target_stun(void);
void dbgmenu_combat_target_kill(void);
void dbgmenu_combat_enterprise_table(void);
void dbgmenu_combat_enterprise_stun(void);

int runtime_b1af5(...);
int runtime_b5935(...);
double runtime_b6fa1(...);
int runtime_b6fec(...);
int runtime_b6ff1(...);
int runtime_b6ffb(...);
void mono_debug_init(void);
void mono_redraw_all(void);
undefined1 mono_menu_modal_loop(void);
int * mono_window_at_pointer(void);
void win_2f03c(void);
void mono_poll_ui(void);
bool win_2fd5e(void);
bool mono_text_entry(int param_1,int param_2,char *param_3,char *param_4,int param_5);
void dbgmenu_file_save_to_file(void);
void dbgmenu_windows_refresh_data(void);
void dbgmenu_tools_memory_find_name(void);
void dbgmenu_tools_memory_find_min(void);
void dbgmenu_tools_memory_find_max(void);
void debug_load_world(void);
undefined1 mono_debug_enabled(void);
void win_30781(void);
void dbgmenu_objects_display_object_name(void);

extern undefined4 _g_mono_frame_grab_item;
#define g_mono_print_window (*(int **)&g_mono_print_window)

void mono_debug_init(void)

{
  undefined4 *local_18;
  MENU *local_14;

  if (!!(mono_debug_enabled())) {
    g_WinSCREEN_20fc58 = (WinSCREEN *)(_ncalloc(8,"winSCREEN","..\\lib\\win.cpp",0x214));
    *(undefined4 *)g_WinSCREEN_20fc58 = 0;
    *(undefined4 *)&g_WinSCREEN_20fc58->field_0x4 = 0;
    local_18 = (undefined4 *)(_ncalloc(0xc,"winDATA","..\\lib\\win.cpp",0x219));
    local_18[2] = (undefined4)(_ncalloc(0x400,"winPOOL","..\\lib\\win.cpp",0x21b));
    memset((void *)local_18[2],0,0x400);
    *local_18 = 0x400;
    local_18[1] = local_18[2];
    *(int **)&g_WinSCREEN_20fc58->field_0x4 = lists_push_front(*(Menu **)&g_WinSCREEN_20fc58->field_0x4,local_18);
    g_mono_print_window = (int *)((undefined4)(mono_create_window(3,2,0x4c,0x15,"MonoPrint()")));
    *(undefined1 *)((char *)g_mono_print_window + 0x3e) = 2;
    g_mono_print_window[10] = 0x5a;
    g_mono_print_window[9] = 0;
    g_mono_stdio_buf = (undefined4)(_ncalloc(4000,"Stdio","..\\lib\\win.cpp",0x22b));
    local_14 = mono_menu_add("File",0,(MENU *)0x0);
    mono_menu_add("Save to file",dbgmenu_file_save_to_file,local_14);
    mono_menu_add("View file",dbgmenu_file_view_file,local_14);
    mono_menu_add(&g_mono_menu_title_0,0,local_14);
    mono_menu_add("Quit Startrek",dbgmenu_file_quit_startrek,local_14);
    local_14 = mono_menu_add("Windows",0,(MENU *)0x0);
    mono_menu_add("Update changes",dbgmenu_windows_update_changes,local_14);
    mono_menu_add("Refresh data",dbgmenu_windows_refresh_data,local_14);
    local_14 = mono_menu_add("Tools",0,(MENU *)0x0);
    _g_mono_frame_grab_item = (undefined4)(mono_menu_add("Start frame grabs",dbgmenu_tools_start_frame_grabs,local_14));
    mono_menu_add(&g_mono_menu_title_1,0,local_14);
    mono_menu_add("Memory Dump",dbgmenu_tools_memory_dump,local_14);
    mono_menu_add("Memory Sanity Check",dbgmenu_tools_memory_sanity_check,local_14);
    mono_menu_add("Memory Usage",dbgmenu_tools_memory_usage,local_14);
    mono_menu_add("Memory Avail",dbgmenu_tools_memory_avail,local_14);
    mono_menu_add(&g_mono_menu_title_2,0,local_14);
    mono_menu_add("Memory find name...",dbgmenu_tools_memory_find_name,local_14);
    mono_menu_add("Memory find min...",dbgmenu_tools_memory_find_min,local_14);
    mono_menu_add("Memory find max...",dbgmenu_tools_memory_find_max,local_14);
    mono_menu_add(&g_mono_menu_title_3,0,local_14);
    local_14 = mono_menu_add("Objects",0,(MENU *)0x0);
    mono_menu_add("Display Object",dbgmenu_objects_display_object,local_14);
    mono_menu_add("Display Object Name",dbgmenu_objects_display_object_name,local_14);
    mono_menu_add(&g_mono_menu_title_4,0,local_14);
    mono_menu_add("Load World",debug_load_world,local_14);
    mono_menu_add("Load Screen",debug_load_screen,local_14);
    mono_menu_add("Load Object",debug_load_object,local_14);
    mono_menu_add(&g_mono_menu_title_5,0,local_14);
    mono_menu_add("Save alert level",debug_save_alert_level,local_14);
    local_14 = mono_menu_add("Combat",0,(MENU *)0x0);
    mono_menu_add("Target Table",dbgmenu_combat_target_table,local_14);
    mono_menu_add("Target Kill",dbgmenu_combat_target_kill,local_14);
    mono_menu_add("Target Stun",dbgmenu_combat_target_stun,local_14);
    mono_menu_add(&g_mono_menu_title_6,0,local_14);
    mono_menu_add("Enterprise Table",dbgmenu_combat_enterprise_table,local_14);
    mono_menu_add("Enterprise Kill",dbgmenu_combat_enterprise_kill,local_14);
    mono_menu_add("Enterprise Stun",dbgmenu_combat_enterprise_stun,local_14);
    mono_menu_add(&g_mono_menu_title_7,0,local_14);
    mono_menu_add("Exit Result",dbgmenu_combat_exit_result,local_14);
    mono_menu_add("Enter Result",dbgmenu_combat_enter_result,local_14);
    mono_menu_add(&g_mono_menu_title_8,0,local_14);
    mono_menu_add("Toggle debug",dbgmenu_combat_toggle_debug,local_14);
    mono_menu_add(&g_mono_menu_title_9,0,local_14);
    mono_menu_add("Break-out",dbgmenu_break_out,local_14);
    mono_redraw_all();
  }
  return;
}
#undef g_mono_print_window

void mono_debug_shutdown(void)

{
  undefined4 *local_14;
  
  if (g_WinSCREEN_20fc58 != (WinSCREEN *)0x0) {
    for (local_14 = *(undefined4 **)&g_WinSCREEN_20fc58->field_0x4; local_14 != (undefined4 *)0x0;
        local_14 = (undefined4 *)local_14[2]) {
      win_2c033(*local_14);
    }
    lists_free(*(Menu **)&g_WinSCREEN_20fc58->field_0x4,0);
    *(undefined4 *)&g_WinSCREEN_20fc58->field_0x4 = 0;
    for (local_14 = *(undefined4 **)g_WinSCREEN_20fc58; local_14 != (undefined4 *)0x0;
        local_14 = (undefined4 *)local_14[2]) {
      win_2cb56((WinWINDOW *)*local_14);
    }
    lists_free(*(Menu **)g_WinSCREEN_20fc58,0);
    for (local_14 = (undefined4 *)(g_mono_menu_list); local_14 != (undefined4 *)0x0;
        local_14 = (undefined4 *)local_14[2]) {
      win_2ef65(*local_14,0);
    }
    *(undefined4 *)g_WinSCREEN_20fc58 = 0;
    g_mono_print_window = 0;
    g_mono_stdio_buf = 0;
    sprite_free(g_WinSCREEN_20fc58,"..\\lib\\win.cpp",0x290);
    memset((void *)0xb0000,0,4000);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2c033, 94 bytes. */
void win_2c033(undefined4 *param_1)

{
  sprite_free(param_1[2],"..\\lib\\win.cpp",0x298);
  param_1[2] = 0;
  *param_1 = 0;
  param_1[1] = 0;
  sprite_free(param_1,"..\\lib\\win.cpp",0x29e);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2c091, 212 bytes. */
uint win_2c091(uint param_1)

{
  undefined4 *local_1c;
  uint *local_18;
  uint local_20;

  local_18 = (uint *)**(undefined4 **)&g_WinSCREEN_20fc58->field_0x4;
  if (*local_18 < param_1) {
    local_1c = (undefined4 *)(_ncalloc(0xc,"winDATA","..\\lib\\win.cpp",0x2ad));
    local_1c[2] = (undefined4)(_ncalloc(0x400,"winPOOL","..\\lib\\win.cpp",0x2af));
    *local_1c = 0x400;
    local_1c[1] = local_1c[2];
    *(int **)&g_WinSCREEN_20fc58->field_0x4 = (lists_push_front(*(Menu **)&g_WinSCREEN_20fc58->field_0x4,local_1c));
    local_18 = (uint *)**(undefined4 **)&g_WinSCREEN_20fc58->field_0x4;
  }
  local_20 = local_18[1];
  local_18[1] = local_18[1] + param_1;
  *local_18 = *local_18 - param_1;
  return local_20;
}

void mono_redraw_all(void)

{
  undefined4 *local_18;
  WinWINDOW *local_14;

  local_14 = (WinWINDOW *)0x0;
  if (g_WinSCREEN_20fc58 != (WinSCREEN *)0x0) {
    mono_draw_background();
    g_mono_redraw_pending = 1;
    g_mono_rows = 0x18;
    for (local_18 = *(undefined4 **)g_WinSCREEN_20fc58; local_18 != (undefined4 *)0x0;
        local_18 = (undefined4 *)local_18[2]) {
      local_14 = (WinWINDOW *)*local_18;
      if (*(int *)&local_14->field_0x3b >> 0x18 == 1) {
        win_2e292(local_14,0);
      }
      else {
        win_2cd5d(local_14,0);
      }
      local_14->field13_0x34 = 0;
    }
    if (local_14 != (WinWINDOW * )0x0) {
      if (!(local_14->field18_0x3c)) {
        local_14->field13_0x34 = 1;
        if (*(int *)&local_14->field_0x3b >> 0x18 == 1) {
          win_2e292(local_14,1);
        }
        else {
          win_2cd5d(local_14,1);
        }
      }
    }
    win_2f03c();
  }
  return;
}

void mono_draw_background(void)

{
  int local_14;
  
  for (local_14 = 0; local_14 < 4000; local_14 = local_14 + 2) {
    *(undefined1 *)(local_14 + 0xb0001) = 7;
    *(undefined1 *)(local_14 + 0xb0000) = 0xb1;
  }
  for (local_14 = 0; local_14 < 0xa0; local_14 = local_14 + 2) {
    *(undefined1 *)(local_14 + 0xb0001) = 7;
    *(undefined1 *)(local_14 + 0xb0000) = 0xdb;
  }
  g_mono_attr = 0x70;
  win_2f4f2(0x47,0,"[RETURN]");
  return;
}

/** Click positions and active windows while the monochrome menu owns input. */
struct MonoMenuFrame {
  int collapse_or_scroll_end;
  int *node;
  WinWINDOW *window;
  WinWINDOW *clicked_window;
  int *field;
  int key;
  int column;
  int row;
  int hit;
  int close_button;
  int scroll_down;
  int expand_control;
  int resize_handle;
  int row_slider;
  int column_slider;
  int scroll_up;
  int exit_code;
  int scroll_left;
  int scroll_right;
};

extern MousePollState *mono_pointer; /* DOS 0x10336c */

/** Routes monochrome mouse and keyboard input until the menu is dismissed.
 *  @note DOS VA 0x2c2ce, 1529 bytes.
 */
undefined1 mono_menu_modal_loop(void)
{
  MonoMenuFrame frame;

  frame.window = 0;
  frame.clicked_window = 0;
  frame.field = 0;
  frame.exit_code = 0;
  if (!g_WinSCREEN_20fc58) {
    return 0;
  }
  for (frame.node = *(int **)g_WinSCREEN_20fc58; frame.node != 0;
       frame.node = (int *)frame.node[2]) {
    frame.window = (WinWINDOW *)*frame.node;
  }
  if (!frame.window) {
    return 0;
  }
  g_mono_menu_in = 1;
  mono_mouse_reset(mono_pointer);
  util_27af4(mono_pointer);
  mouse_hide();
  do {
    mono_poll_ui();
    frame.column = (int)mono_pointer->x / 8;
    frame.row = (int)mono_pointer->y / 19;
    frame.hit = frame.row | (frame.column << 16);
    if (mono_pointer->active) {
      frame.clicked_window = (WinWINDOW *)mono_window_at_pointer();
      if (frame.clicked_window != 0) {
        if (frame.clicked_window != frame.window) {
          win_2cc33(frame.clicked_window);
          frame.window = frame.clicked_window;
          if (frame.window->field18_0x3c) {
            win_2cd0e(frame.window);
          }
          do {
            mono_poll_ui();
          } while (mono_pointer->buttons != 0);
        }
        else if (frame.window->field18_0x3c) {
          frame.collapse_or_scroll_end = (frame.window->field4_0x10 << 16) | frame.window->field5_0x14;
          frame.expand_control = ((frame.window->field4_0x10 + frame.window->field6_0x18) << 16) | frame.window->field5_0x14;
          if (frame.hit >= frame.collapse_or_scroll_end && frame.hit <= frame.expand_control) {
            win_2cd0e(frame.window);
            do {
              mono_poll_ui();
            } while (mono_pointer->buttons != 0);
          }
        }
        else {
          frame.close_button = ((frame.window->field0_0x0 + 2) << 16) | frame.window->field1_0x4;
          frame.collapse_or_scroll_end = ((frame.window->field0_0x0 + frame.window->field2_0x8 - 2) << 16) | frame.window->field1_0x4;
          frame.expand_control = ((frame.window->field0_0x0 + frame.window->field2_0x8 - 3) << 16) | frame.window->field1_0x4;
          frame.resize_handle = ((frame.window->field0_0x0 + frame.window->field2_0x8 - 1) << 16) |
                                (frame.window->field1_0x4 + frame.window->field3_0xc);
          // The DOS modal loop also calculates both current slider positions.
          frame.row_slider = ((frame.window->field0_0x0 + frame.window->field2_0x8) << 16) | (frame.window->field1_0x4 + frame.window->field12_0x30 + 2);
          frame.column_slider = ((frame.window->field0_0x0 + frame.window->field11_0x2c + 2) << 16) |
                                (frame.window->field1_0x4 + frame.window->field3_0xc);
          frame.scroll_up = ((frame.window->field0_0x0 + frame.window->field2_0x8) << 16) | (frame.window->field1_0x4 + 1);
          frame.scroll_down = (frame.window->field1_0x4 + frame.window->field3_0xc - 1) |
                              ((frame.window->field0_0x0 + frame.window->field2_0x8) << 16);
          frame.scroll_right = ((frame.window->field0_0x0 + frame.window->field2_0x8 - 2) << 16) |
                               (frame.window->field1_0x4 + frame.window->field3_0xc);
          frame.scroll_left = (frame.window->field1_0x4 + frame.window->field3_0xc) |
                              ((frame.window->field0_0x0 + 1) << 16);
          if (frame.window->field0_0x0 + frame.window->field2_0x8 == frame.column &&
              frame.window->field13_0x34 != 0 &&
              (*(int *)&frame.window->field_0x3b >> 24) != 1 &&
              frame.window->field1_0x4 + 3 < frame.row &&
              frame.row < frame.window->field1_0x4 + frame.window->field3_0xc - 2) {
            win_2f64c(frame.window,2);
          }
          if (frame.window->field1_0x4 + frame.window->field3_0xc == frame.row &&
              frame.window->field13_0x34 != 0 &&
              (*(int *)&frame.window->field_0x3b >> 24) != 1 &&
              frame.window->field0_0x0 + 3 < frame.column &&
              frame.column < frame.window->field0_0x0 + frame.window->field2_0x8 - 3) {
            win_2f64c(frame.window,1);
          }
          if (frame.hit == frame.scroll_up) {
            --frame.window->field10_0x28;
            if (frame.window->field10_0x28 < 0) {
              frame.window->field10_0x28 = 0;
            }
            win_2f836(frame.window);
            win_2cbdf(frame.window);
          }
          if (frame.hit == frame.scroll_down) {
            ++frame.window->field10_0x28;
            if (frame.window->field10_0x28 > 100) {
              frame.window->field10_0x28 = 100;
            }
            win_2f836(frame.window);
            win_2cbdf(frame.window);
          }
          if (frame.hit == frame.scroll_left) {
            --frame.window->field9_0x24;
            if (frame.window->field9_0x24 < 0) {
              frame.window->field9_0x24 = 0;
            }
            win_2f836(frame.window);
            win_2cbdf(frame.window);
          }
          if (frame.hit == frame.scroll_right) {
            ++frame.window->field9_0x24;
            if (frame.window->field9_0x24 > 100) {
              frame.window->field9_0x24 = 100;
            }
            win_2f836(frame.window);
            win_2cbdf(frame.window);
          }
          if (frame.hit == frame.close_button && (*(int *)&frame.window->field_0x3b >> 24) == 0) {
            win_save_changes_before(frame.window);
          }
          if (frame.hit == frame.collapse_or_scroll_end) {
            win_2cd0e(frame.window);
          }
          if (frame.hit == frame.expand_control) {
            win_2cce5(frame.window);
          }
          if (frame.hit == frame.resize_handle || frame.resize_handle + 0x10000 == frame.hit) {
            win_2d9ab(frame.window);
          }
          if (frame.hit > frame.close_button && frame.hit < frame.collapse_or_scroll_end &&
              frame.row == frame.window->field1_0x4) {
            win_2daab(frame.window);
          }
          frame.field = win_2ecbb(frame.window);
          if (frame.field != 0) {
            if (mono_pointer->double_click) {
              win_2eaac(frame.window,frame.field);
              win_2eafb(frame.window,frame.field);
            }
            else {
              win_2eaac(frame.window,frame.field);
            }
          }
        }
      }
      else {
        if (frame.row == 0) {
          mono_menubar_click(frame.column);
        }
        if (frame.column > 0x48 && frame.row == 0) {
          frame.exit_code = 1;
        }
      }
    }
    frame.key = key_read();
    if (frame.key != 0 && frame.exit_code == 0) {
      if (g_mono_print_window != 0) {
        if (*(int *)(g_mono_print_window + 0x34) != 0) {
          frame.key = 0x100;
          frame.exit_code = frame.key;
        }
      }
      else {
        frame.exit_code = 0;
      }
    }
  } while (frame.exit_code == 0);
  mouse_show();
  g_mono_menu_in = 0;
  // The original caller receives only the low byte of the modal result.
  return (undefined1)frame.exit_code;
}
/** @brief Creates a window on the monochrome debug screen and redraws it.
 *  @note DOS VA 0x2c8c7, 110 bytes. */
WinWINDOW *mono_create_window(int x, int y, int width, int height, char *title)
{
  WinWINDOW *window;

  if (g_WinSCREEN_20fc58 == 0)
    return 0;

  window = win_2c935(x, y, width, height, title);
  *(undefined4 **)g_WinSCREEN_20fc58 = lists_append(*(Menu **)g_WinSCREEN_20fc58, window);
  mono_redraw_all();
  return window;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2c935, 404 bytes. */
WinWINDOW * win_2c935(int param_1,int param_2,int param_3,int param_4,char *param_5)

{
  WinWINDOW *local_18;
  
  local_18 = (WinWINDOW *)(_ncalloc(0x58,"winWINDOW","..\\lib\\win.cpp",0x413));
  if (local_18 == (WinWINDOW *)0x0) {
    local_18 = (WinWINDOW *)0x0;
  }
  else {
    if (0x4f < param_1) {
      param_1 = 0x4f;
    }
    if (param_1 < 0) {
      param_1 = 0;
    }
    if (0x18 < param_2) {
      param_2 = 0x18;
    }
    if (param_2 < 0) {
      param_2 = 0;
    }
    if (0x4f - param_1 < param_3) {
      param_3 = 0x4f - param_1;
    }
    if (0x18 - param_2 < param_4) {
      param_4 = 0x18 - param_2;
    }
    if (param_3 < 0xc) {
      param_3 = 0xc;
    }
    if (param_4 < 3) {
      param_4 = 3;
    }
    local_18->field0_0x0 = param_1;
    local_18->field1_0x4 = param_2;
    local_18->field2_0x8 = param_3;
    local_18->field3_0xc = param_4;
    local_18->field9_0x24 = 0;
    local_18->field10_0x28 = 0;
    local_18->field4_0x10 = 0;
    local_18->field5_0x14 = 0;
    local_18->field6_0x18 = 0;
    local_18->field7_0x1c = 0;
    local_18->field8_0x20 = 0;
    local_18->field11_0x2c = 0;
    local_18->field12_0x30 = 0;
    local_18->field19_0x3d = 0;
    local_18->field18_0x3c = 0;
    local_18->field_0x3e = 0;
    local_18->field42_0x54 = (Menu *)0x0;
    if (param_5 == (char *)0x0) {
      memset(&local_18->field21_0x3f,0,0x12);
    }
    else {
      strcpy(&local_18->field21_0x3f,param_5);
    }
  }
  return local_18;
}

/** @brief (inferred [inf]) contains the string "Save changes before exiting?"
 *  @relates WinWINDOW
 *  @note DOS VA 0x2cac9, 141 bytes. */
void win_save_changes_before(WinWINDOW *self)

{
  signed char local_14 [4];
  
  local_14[0] = '\0';
  if (!!(self->field19_0x3d)) {
    win_2dbec("Save changes before exiting?",local_14);
    if (!!(local_14[0])) {
      win_2d61c(self);
    }
  }
  win_2cb56(self);
  if ((uint)(self) == (uint)(g_mono_print_window)) {
    g_mono_print_window = (undefined4)((WinWINDOW *)0x0);
    sprite_free(g_mono_stdio_buf,"..\\lib\\win.cpp",0x460);
    g_mono_stdio_buf = 0;
  }
  mono_redraw_all();
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2cb56, 137 bytes. */
void win_2cb56(WinWINDOW *self)

{
  undefined4 uVar1;
  Menu *local_14;
  
  for (local_14 = self->field42_0x54; local_14 != (Menu *)0x0;
      local_14 = *(Menu **)((int)&local_14->field5_0x6 + 2)) {
    (*(undefined1 *)((char *)&uVar1 + 0)) = local_14->field0_0x0;
    (*(undefined1 *)((char *)&uVar1 + 1)) = local_14->field1_0x1;
    (*(undefined2 *)((char *)&uVar1 + 2)) = local_14->field2_0x2;
    win_sprite_free_wrapper(uVar1);
  }
  lists_free(self->field42_0x54,0);
  self->field42_0x54 = (Menu *)0x0;
  *(int **)g_WinSCREEN_20fc58 = lists_remove(*(Menu **)g_WinSCREEN_20fc58,(Menu *)self);
  sprite_free(self,"..\\lib\\win.cpp",0x476);
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2cbdf, 84 bytes. */
void win_2cbdf(WinWINDOW *self)

{
  if (self->field13_0x34 == 0) {
    win_2cc33(self);
  }
  else if (*(int *)&self->field_0x3b >> 0x18 == 1) {
    win_2e292(self,1);
  }
  else {
    win_2cd5d(self,1);
  }
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2cc33, 87 bytes. */
void win_2cc33(WinWINDOW *self)

{
  
  if (*(int *)g_WinSCREEN_20fc58 != 0) {
    *(int **)g_WinSCREEN_20fc58 = lists_remove(*(Menu **)g_WinSCREEN_20fc58,(Menu *)self);
    *(undefined4 **)g_WinSCREEN_20fc58 = lists_append(*(Menu **)g_WinSCREEN_20fc58,self);
    mono_redraw_all();
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2cc8a, 91 bytes. */
void win_2cc8a(void)

{
  Menu *pMVar1;
  
  pMVar1 = (Menu *)**(undefined4 **)g_WinSCREEN_20fc58;
  *(int **)g_WinSCREEN_20fc58 = (int *)(Menu::lists_remove(*(Menu **)g_WinSCREEN_20fc58,pMVar1));
  *(undefined4 **)g_WinSCREEN_20fc58 = (undefined4 *)(Menu::lists_append(*(Menu **)g_WinSCREEN_20fc58,pMVar1));
  mono_redraw_all();
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2cce5, 41 bytes. */
void win_2cce5(WinWINDOW *self)

{
  self->field18_0x3c = 1;
  win_2d5c5(self);
  mono_redraw_all();
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2cd0e, 79 bytes. */
void win_2cd0e(WinWINDOW *self)

{
  if (!!(self->field18_0x3c)) {
    self->field18_0x3c = 0;
  }
  else {
    self->field0_0x0 = 0;
    self->field1_0x4 = 1;
    self->field2_0x8 = 0x4f;
    self->field3_0xc = 0x17;
  }
  mono_redraw_all();
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2cd5d, 1061 bytes. */
void win_2cd5d(WinWINDOW *self,int param_2)

{
  size_t sVar1;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  signed char local_2c;
  undefined1 local_2b [16];
  undefined1 local_1b;
  uint local_18;
  int local_14;
  
  if (g_WinSCREEN_20fc58 != (WinSCREEN *)0x0) {
    if (!!(self->field18_0x3c)) {
      local_2c = '[';
      memcpy(local_2b,&self->field21_0x3f,0x10);
      local_1b = 0;
      strcat(&local_2c,&g_mono_str_suffix);
      g_mono_attr = 0x70;
      win_2f4f2(g_mono_redraw_pending,g_mono_rows,&local_2c);
      self->field4_0x10 = g_mono_redraw_pending;
      self->field5_0x14 = g_mono_rows;
      sVar1 = strlen(&local_2c);
      self->field6_0x18 = sVar1;
      sVar1 = strlen(&local_2c);
      g_mono_redraw_pending = g_mono_redraw_pending + sVar1 + 2;
      if (0x3c < g_mono_redraw_pending) {
        g_mono_rows = g_mono_rows + -1;
        g_mono_redraw_pending = 1;
      }
    }
    else {
      win_2d289(self,&local_3c);
      if (param_2 != 0) {
        g_mono_attr = 0x70;
      }
      else {
        g_mono_attr = 7;
      }
      win_2f5cf(local_3c,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 1)),local_34);
      for (local_14 = 1; local_14 < local_30; local_14 = local_14 + 1) {
        win_2f5cf(local_3c + 1,local_38 + local_14,0x20,local_34 + -1);
        win_2f570(local_3c,local_38 + local_14,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 2)));
        win_2f570(local_3c + local_34,local_38 + local_14,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 2)));
      }
      win_2f5cf(local_3c,local_38 + local_30,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 1)),local_34);
      win_2f570(local_3c,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_b + 3)));
      win_2f570(local_3c + local_34,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 1)));
      win_2f570(local_3c,local_38 + local_30,(int)(signed char)g_mono_box_chars_c);
      win_2f570(local_3c + local_34,local_38 + local_30,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 2)));
      if (*(int *)&self->field_0x3b >> 0x18 == 0) {
        win_2f570(local_3c + 1,local_38,(int)(signed char)g_mono_box_chars_a);
        win_2f570(local_3c + 2,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_d + 1)));
        win_2f570(local_3c + 3,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 3)));
      }
      win_2f570(local_3c + local_34 + -4,local_38,(int)(signed char)g_mono_box_chars_a);
      win_2f570(local_3c + local_34 + -2,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 3)));
      win_2f570(local_3c + local_34 + -3,local_38,(int)(signed char)g_mono_box_chars_d);
      win_2f570(local_3c + local_34 + -1,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 3)));
      win_2f570(local_3c + local_34 + -1,local_38 + local_30,(int)(*(undefined1 *)((char *)&g_mono_box_chars_d + 2)));
      sVar1 = strlen(&self->field21_0x3f);
      local_18 = sVar1 >> 1;
      if (((int)(local_18 + 0xc) < local_34) && (local_18 != 0)) {
        local_14 = local_34 / 2 + -1;
        win_2f570((local_3c - local_18) + local_14,local_38,(int)(signed char)g_mono_box_chars_a);
        sVar1 = strlen(&self->field21_0x3f);
        if ((sVar1 & 1) != 0) {
          win_2f570(local_3c + local_18 + local_14 + 2,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 3)));
        }
        else {
          win_2f570(local_3c + local_18 + local_14 + 1,local_38,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 3)));
        }
        win_2f4f2((local_3c - local_18) + 1 + local_14,local_38,&self->field21_0x3f);
      }
      if (*(int *)&self->field_0x3b >> 0x18 == 0) {
        win_2e7cf(self,param_2);
      }
      else if (*(int *)&self->field_0x3b >> 0x18 == 2) {
        win_2eb41(self,param_2);
      }
    }
  }
  return;
}

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** The debug-monitor window under the mouse: the mouse position in text cells (x / 8, y / 19) is tested against
 *  each window on the screen list, by its frame (+0..+0xc) or, for a title-bar window (+0x3c set), its title row
 *  (+0x10..+0x18). The last one that matches wins.
 *  @return the window, or 0.
 *  @note DOS VA 0x2d182 [asm]. */
int *mono_window_at_pointer(void)
{
  int **node;
  int *w;
  int *found;
  int col;
  int row;

  w = 0;
  found = 0;
  col = *(int *)(PTR_DAT_0010336c + 0xc) / 8;
  row = *(int *)(PTR_DAT_0010336c + 0x10) / 0x13;
  for (node = *(int ***)g_WinSCREEN_20fc58; node != 0; node = (int **)node[2]) {
    w = node[0];
    if (*(char *)(w + 0xf) == (char)0) {
      if (col >= w[0] && w[0] + w[2] >= col && row >= w[1] && w[1] + w[3] >= row)
        found = w;
    }
    else if (col >= w[4] && w[4] + w[6] >= col && row == w[5])
      found = w;
  }
  return found;
}
#undef PTR_DAT_0010336c

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2d289, 177 bytes. */
void win_2d289(WinWINDOW *self,int *param_2)

{
  if (self->field0_0x0 < 0) {
    *param_2 = 0;
  }
  else {
    *param_2 = self->field0_0x0;
  }
  if (self->field1_0x4 < 0) {
    param_2[1] = 0;
  }
  else {
    param_2[1] = self->field1_0x4;
  }
  if (self->field2_0x8 + self->field0_0x0 > 0x50) {
    param_2[2] = 0x50 - self->field0_0x0;
  }
  else {
    param_2[2] = self->field2_0x8;
  }
  if (self->field3_0xc + self->field1_0x4 > 0x19) {
    param_2[3] = 0x19 - self->field1_0x4;
  }
  else {
    param_2[3] = self->field3_0xc;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2d33a, 651 bytes. */
int * win_2d33a(undefined4 *param_1,int param_2)

{
  int iVar1;
  WinWINDOW *local_30;
  int local_2c;
  int local_28;
  int local_24;
  FIELD *local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = 0;
  if (g_WinSCREEN_20fc58 == (WinSCREEN *)0x0) {
    local_30 = (WinWINDOW *)0x0;
  }
  else if ((param_1 == (undefined4 *)0x0) || (param_2 == 0)) {
    mono_print("Can\'t create window template!\n");
    local_30 = (WinWINDOW *)0x0;
  }
  else {
    local_14 = 2;
    local_30 = win_2c935(5,5,0x14,10,*param_1);
    if (local_30 == (WinWINDOW *)0x0) {
      local_30 = (WinWINDOW *)0x0;
    }
    else {
      iVar1 = param_1[1];
      for (local_2c = 1; local_2c < iVar1; local_2c++) {
        if (param_1[local_2c * 6 + 1] == 10) {
          local_20 = win_label_too_large(2,local_14,0x41,param_1[local_2c * 6]);
        }
        else {
          local_20 = win_label_too_large(2,local_14, *(int *)(&g_mono_label_widths + param_1[local_2c * 6 + 1] * 4) * param_1[local_2c * 6 + 2] * 4,param_1[local_2c * 6]);
        }
        local_14++;
        local_30->field42_0x54 = (Menu *)lists_append(local_30->field42_0x54,local_20);
        if ((param_1[local_2c * 6 + 1] == 0) && (1 < (int)param_1[local_2c * 6 + 2])) {
          win_2ec73(local_20,8,local_1c + param_2);
        }
        else if (param_1[local_2c * 6 + 1] == 8) {
          win_2ec73(local_20,param_1[local_2c * 6 + 1],*(undefined4 *)(local_1c + param_2) );
        }
        else if ((param_1[local_2c * 6 + 1] == 10) && (param_1[local_2c * 6 + 4] != 0)) {
          win_2ec73(local_20,param_1[local_2c * 6 + 1],local_1c + param_2);
          *(undefined4 *)&local_20->field_0x3c = param_1[local_2c * 6 + 4];
        }
        else {
          win_2ec73(local_20,param_1[local_2c * 6 + 1],local_1c + param_2);
        }
        strcpy(&local_20->field_0x48,(char *)param_1[local_2c * 6 + 3]);
        local_20->field_0x40 = *(undefined1 *)(param_1 + local_2c * 6 + 5);
        local_1c = local_1c + *(int *)(&g_mono_label_widths + param_1[local_2c * 6 + 1] * 4) * param_1[local_2c * 6 + 2];
      }
      win_2d752(local_30);
      *(undefined4 **)g_WinSCREEN_20fc58 = lists_append(*(Menu **)g_WinSCREEN_20fc58,local_30);
      mono_redraw_all();
    }
  }
  return &local_30->field0_0x0;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2d5c5, 87 bytes. */
void win_2d5c5(WinWINDOW *self)

{
  
  if (*(int *)g_WinSCREEN_20fc58 != 0) {
    *(int **)g_WinSCREEN_20fc58 = lists_remove(*(Menu **)g_WinSCREEN_20fc58,(Menu *)self);
    *(int **)g_WinSCREEN_20fc58 = lists_push_front(*(Menu **)g_WinSCREEN_20fc58,self);
    mono_redraw_all();
  }
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2d61c, 308 bytes. */
void win_2d61c(WinWINDOW *self)
{
  int *rec;
  Menu *item;
  if (g_WinSCREEN_20fc58 == 0)
    return;
  for (item = self->field42_0x54; item != 0; item = *(Menu **)((int)&item->field5_0x6 + 2)) {
    rec = *(int **)item;
    if (rec[0x38 / 4] == 0)
      continue;
    switch ((unsigned int)rec[0x34 / 4]) {
    case 7:
      runtime_b5935(rec[0xc / 4], "%x", rec[0x38 / 4]);
      break;
    case 3:
    case 4:
      **(int **)(rec + 0x38 / 4) = runtime_b55b8(rec[0xc / 4]);
      break;
    case 0:
      **(char **)(rec + 0x38 / 4) = (char)runtime_b55b8(rec[0xc / 4]);
      break;
    case 5:
      **(float **)(rec + 0x38 / 4) = (float)runtime_b6fa1(rec[0xc / 4]);
      break;
    case 8:
      strcpy((char *)rec[0x38 / 4], (char *)rec[0xc / 4]);
      break;
    }
  }
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2d752, 551 bytes. */
void win_2d752(WinWINDOW *self)

{
  int iVar1;
  uint *puVar2;
  Menu *local_18;
  uint local_14;

  if (self->field42_0x54 != (Menu * )0x0) {
    if (g_WinSCREEN_20fc58 != (WinSCREEN * )0x0) {
      for (local_18 = self->field42_0x54;
        (local_18 != (Menu *)0x0 && (iVar1 = *(int *)local_18, *(int *)(iVar1 + 0x38) != 0));
        local_18 = *(Menu **)((int)&local_18->field5_0x6 + 2)) {
        switch (*(undefined4 *)(iVar1 + 0x34)) {
          case 0:
            runtime_b0b03(*(undefined4 *)(iVar1 + 0xc),iVar1 + 0x48,(int)**(char **)(iVar1 + 0x38));
            break;
          case 1:
            if (**(char **)(iVar1 + 0x38) != '\0') {
              strcpy(*(char **)(iVar1 + 0xc),"TRUE");
            }
            else {
              strcpy(*(char **)(iVar1 + 0xc),"FALSE");
            }
            break;
          case 2:
            runtime_b0b03(*(undefined4 *)(iVar1 + 0xc),iVar1 + 0x48,(int)**(short **)(iVar1 + 0x38));
            break;
          case 3:
          case 4:
          case 5:
          case 9:
          case 0xb:
            runtime_b0b03(*(undefined4 *)(iVar1 + 0xc),iVar1 + 0x48,**(undefined4 **)(iVar1 + 0x38));
            break;
          case 6:
            runtime_b0b03(*(undefined4 *)(iVar1 + 0xc),iVar1 + 0x48,**(undefined4 **)(iVar1 + 0x38), (*(undefined4 **)(iVar1 + 0x38))[1]);
            break;
          case 7:
            if (*(int *)(iVar1 + 0x38) != 0) {
              runtime_b0b03(*(undefined4 *)(iVar1 + 0xc),iVar1 + 0x48,**(undefined4 **)(iVar1 + 0x38));
            }
            else {
              strcpy(*(char **)(iVar1 + 0xc),"NULL");
            }
            break;
          case 8:
            if (*(int *)(iVar1 + 0x38) != 0) {
              runtime_b0b03(*(undefined4 *)(iVar1 + 0xc),"%s",*(undefined4 *)(iVar1 + 0x38));
            }
            break;
          case 10:
            if ((*(int *)(iVar1 + 0x38) != 0) && (*(int *)(iVar1 + 0x3c) != 0)) {
              puVar2 = *(uint **)(iVar1 + 0x3c);
              **(undefined1 **)(iVar1 + 0xc) = 0;
              for (local_14 = 1; local_14 < *puVar2; local_14++) {
                if (((int) * *(char * *)(iVar1 + 0x38) & puVar2[local_14 * 6]) != 0) {
                  strcat(*(char **)(iVar1 + 0xc),(char *)(puVar2 + local_14 * 6 + 1));
                }
              }
            }
        }
      }
    }
  }
  return;
}

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2d9ab, 256 bytes. */
void win_2d9ab(WinWINDOW *self)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_18 = 0;
  local_14 = 0;
  mono_poll_ui();
  while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0) {
    local_20 = (int)((*(int *)(PTR_DAT_0010336c + 0xc) + (*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) * -8) - (uint)((*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) << 2 < 0)) >> 3;
    if (0x50 < local_20) {
      local_20 = 0x50;
    }
    local_1c = (int)((int)(*(undefined4 *)(PTR_DAT_0010336c + 0x10)) / 0x13);
    if (0x18 < local_1c) {
      local_1c = 0x18;
    }
    self->field2_0x8 = local_20 - self->field0_0x0;
    self->field3_0xc = local_1c - self->field1_0x4;
    if (self->field2_0x8 < 8) {
      self->field2_0x8 = 8;
    }
    if (self->field3_0xc < 2) {
      self->field3_0xc = 2;
    }
    if ((self->field2_0x8 != local_18) || (self->field3_0xc != local_14)) {
      mono_redraw_all();
    }
    local_18 = self->field2_0x8;
    local_14 = self->field3_0xc;
    mono_poll_ui();
  }
  return;
}
#undef PTR_DAT_0010336c

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2daab, 321 bytes. */
void win_2daab(WinWINDOW *self)

{
  int iVar5;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = 0;
  local_18 = 0;
  local_14 = 0;
  mono_poll_ui();
  while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0) {
    iVar5 = *(int *)(PTR_DAT_0010336c + 0x10);
    self->field0_0x0 = ((int)((*(int *)(PTR_DAT_0010336c + 0xc) + (*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) * -8) - (uint)((*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) << 2 < 0)) >> 3) - (((int)(((*(int *)(PTR_DAT_0010336c + 0xc)) + ((*(int *)(PTR_DAT_0010336c + 0xc)) >> 0x1f) * -8) - (uint)(((*(int *)(PTR_DAT_0010336c + 0xc)) >> 0x1f) << 2 < 0)) >> 3) - self->field0_0x0);
    self->field1_0x4 = (int)((int)((*(undefined4 *)(PTR_DAT_0010336c + 0x10))) / 0x13);
    if (self->field0_0x0 < 0) {
      self->field0_0x0 = 0;
    }
    if (self->field1_0x4 < 1) {
      self->field1_0x4 = 1;
    }
    if (0x4f < self->field0_0x0 + self->field2_0x8) {
      self->field0_0x0 = 0x4f - self->field2_0x8;
    }
    if (0x18 < self->field1_0x4 + self->field3_0xc) {
      self->field1_0x4 = 0x18 - self->field3_0xc;
    }
    if ((self->field0_0x0 != local_1c) || (self->field1_0x4 != local_18)) {
      mono_redraw_all();
    }
    local_1c = self->field0_0x0;
    local_18 = self->field1_0x4;
    mono_poll_ui();
  }
  return;
}
#undef PTR_DAT_0010336c

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @note DOS VA 0x2dbec, 573 bytes. */
void win_2dbec(char *param_1,int param_2)

{
  size_t sVar2;
  int iVar3;
  FIELD *pFVar4;
  signed char local_40 [32];
  WinWINDOW *local_20;
  int local_1c;
  size_t local_18;
  int local_14;
  
  if (g_WinSCREEN_20fc58 != (WinSCREEN *)0x0) {
    local_20 = win_2c935(0x14,5,0x28,strlen(param_1) / 0x1e + 6,("xxx"));
    local_20->field_0x3e = 1;
    local_1c = 0;
    do {
      memset(local_40,0,0x1e);
      if (strlen(param_1) > 0x1e) {
        local_18 = 0x1e;
        sVar2 = local_18;
        do {
          local_18 = sVar2;
          if (param_1[local_18] == ' ') break;
          sVar2 = local_18 - 1;
        } while (-1 < (int)(local_18 - 1));
        memcpy(local_40,param_1,local_18);
        local_40[local_18] = '\0';
        sVar2 = local_18;
      }
      else {
        strcpy(local_40,param_1);
        sVar2 = strlen(param_1);
      }
      param_1 = param_1 + sVar2;
      local_14 = 0x14 - (strlen(local_40) >> 1);
      sVar2 = strlen(local_40);
      iVar3 = local_1c + 2;
      local_1c++;
      pFVar4 = win_label_too_large(local_14,iVar3,sVar2,0);
      strcpy(*(char **)&pFVar4->field_0xc,local_40);
      local_20->field42_0x54 = (Menu *)lists_append(local_20->field42_0x54,pFVar4);
    } while (strlen(param_1) != 0);
    pFVar4 = win_label_too_large(5,local_1c + 4,0,"[ OK ]");
    *(undefined4 *)&pFVar4->field_0x44 = 1;
    local_20->field42_0x54 = (Menu *)lists_append(local_20->field42_0x54,pFVar4);
    pFVar4 = win_label_too_large(0x1c,local_1c + 4,0,"[CANCEL]");
    *(undefined4 *)&pFVar4->field_0x44 = 2;
    local_20->field42_0x54 = (Menu *)lists_append(local_20->field42_0x54,pFVar4);
    *(undefined4 **)g_WinSCREEN_20fc58 = lists_append(*(Menu **)g_WinSCREEN_20fc58,local_20);
    mono_redraw_all();
    do {
      mono_poll_ui();
    } while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0);
    if (param_2 != 0) {
      *(bool *)param_2 = win_2fd5e();
    }
    else {
      win_2fd5e();
    }
    win_save_changes_before(local_20);
  }
  return;
}
#undef PTR_DAT_0010336c

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @note DOS VA 0x2de29, 489 bytes. */
void win_2de29(char *param_1)

{
  size_t sVar1;
  int iVar2;
  FIELD *pFVar3;
  signed char local_40 [32];
  WinWINDOW *local_20;
  int local_1c;
  size_t local_18;
  int local_14;
  
  if (g_WinSCREEN_20fc58 != (WinSCREEN *)0x0) {
    local_20 = win_2c935(0x14,5,0x28,strlen(param_1) / 0x1e + 6,("xxx"));
    local_20->field_0x3e = 1;
    local_1c = 0;
    do {
      memset(local_40,0,0x1e);
      if (strlen(param_1) > 0x1e) {
        local_18 = 0x1e;
        sVar1 = local_18;
        do {
          local_18 = sVar1;
          if (param_1[local_18] == ' ') break;
          sVar1 = local_18 - 1;
        } while (-1 < (int)(local_18 - 1));
        memcpy(local_40,param_1,local_18);
        local_40[local_18] = '\0';
        sVar1 = local_18;
      }
      else {
        strcpy(local_40,param_1);
        sVar1 = strlen(param_1);
      }
      param_1 = param_1 + sVar1;
      local_14 = 0x14 - (strlen(local_40) >> 1);
      sVar1 = strlen(local_40);
      iVar2 = local_1c + 2;
      local_1c++;
      pFVar3 = win_label_too_large(local_14,iVar2,sVar1,0);
      strcpy(*(char **)&pFVar3->field_0xc,local_40);
      local_20->field42_0x54 = (Menu *)lists_append(local_20->field42_0x54,pFVar3);
    } while (strlen(param_1) != 0);
    pFVar3 = win_label_too_large(0x11,local_1c + 4,0,"[ OK ]");
    *(undefined4 *)&pFVar3->field_0x44 = 1;
    local_20->field42_0x54 = (Menu *)lists_append(local_20->field42_0x54,pFVar3);
    *(undefined4 **)g_WinSCREEN_20fc58 = lists_append(*(Menu **)g_WinSCREEN_20fc58,local_20);
    mono_redraw_all();
    do {
      mono_poll_ui();
    } while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0);
    win_2fd5e();
    win_save_changes_before(local_20);
  }
  return;
}
#undef PTR_DAT_0010336c

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
undefined4 mono_prompt(char *param_1,undefined4 param_2,undefined4 param_3,int param_4)

{
  WinWINDOW *local_2c;
  size_t sVar2;
  int iVar3;
  uint extraout_var;

  signed char local_4c [32];
  undefined4 local_28;
  int local_24;
  int local_20;
  size_t local_1c;
  FIELD *local_18;
  undefined4 local_14;

  if (g_WinSCREEN_20fc58 == (WinSCREEN *)0x0) {
    local_28 = 0;
  }
  else {
    local_2c = win_2c935(0x14,5,0x28,strlen(param_1) / 0x1e + 8,("xxx"));
    local_2c->field_0x3e = 1;
    local_20 = 0;
    do {
      memset(local_4c,0,0x1e);
      if (strlen(param_1) > 0x1e) {
        local_1c = 0x1e;
        sVar2 = local_1c;
        do {
          local_1c = sVar2;
          if (param_1[local_1c] == ' ') {
            break;
          }
          sVar2 = local_1c - 1;
        } while (-1 < (int)(local_1c - 1));
        memcpy(local_4c,param_1,local_1c);
        local_4c[local_1c] = '\0';
        sVar2 = local_1c;
      }
      else {
        strcpy(local_4c,param_1);
        sVar2 = strlen(param_1);
      }
      param_1 = param_1 + sVar2;
      local_24 = 0x14 - (strlen(local_4c) >> 1);
      sVar2 = strlen(local_4c);
      iVar3 = local_20 + 2;
      local_20++;
      local_18 = win_label_too_large(local_24,iVar3,sVar2,0);
      strcpy(*(char **)&local_18->field_0xc,local_4c);
      local_2c->field42_0x54 = (Menu *)lists_append(local_2c->field42_0x54,local_18);
    } while (strlen(param_1) != 0);
    local_18 = win_label_too_large(5,local_20 + 6,0,"[ OK ]");
    *(undefined4 *)&local_18->field_0x44 = 1;
    local_2c->field42_0x54 = (Menu *)lists_append(local_2c->field42_0x54,local_18);
    local_18 = win_label_too_large(0x1c,local_20 + 6,0,"[CANCEL]");
    *(undefined4 *)&local_18->field_0x44 = 2;
    local_2c->field42_0x54 = (Menu *)lists_append(local_2c->field42_0x54,local_18);
    *(undefined4 **)g_WinSCREEN_20fc58 = lists_append(*(Menu **)g_WinSCREEN_20fc58,local_2c);
    mono_redraw_all();
    g_mono_attr = 7;
    local_24 = 0x14 - param_4 / 2;
    do {
      mono_poll_ui();
    } while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0);
    local_14 = (int)(mono_text_entry(local_2c->field0_0x0 + local_24,local_2c->field1_0x4 + local_20 + 4,(char *)(param_2),(char *)(param_3),param_4));
    win_save_changes_before(local_2c);
    local_28 = local_14;
  }
  return local_28;
}
#undef PTR_DAT_0010336c

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2e292, 361 bytes. */
void win_2e292(WinWINDOW *self,int param_2)

{
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  win_2d289(self,&local_20);
  if (param_2 != 0) {
    g_mono_attr = 0x70;
  }
  else {
    g_mono_attr = 7;
  }
  win_2f5cf(local_20,local_1c,g_mono_box_chars_e >> 0x18,local_18);
  for (local_24 = 1; local_24 < local_14; local_24++) {
    win_2f5cf(local_20 + 1,local_1c + local_24,0x20,local_18 + -1);
    win_2f570(local_20,local_1c + local_24,(int)(*(char *)0x10337b));
    win_2f570(local_20 + local_18,local_1c + local_24,(int)(*(char *)0x10337b));
  }
  win_2f5cf(local_20,local_1c + local_14,g_mono_box_chars_e >> 0x18,local_18);
  win_2f570(local_20,local_1c,(int)(*(undefined1 *)((char *)&g_mono_box_chars_f + 3)));
  win_2f570(local_20 + local_18,local_1c,(int)(*(char *)0x103376));
  win_2f570(local_20,local_1c + local_14,(int)(*(char *)0x103375));
  win_2f570(local_20 + local_18,local_1c + local_14,(int)(signed char)g_mono_box_chars_e);
  win_2e7cf(self,param_2);
  return;
}

/** @brief (inferred [inf]) contains the string "Label (%s) too large!\\n"
 *  @note DOS VA 0x2e3fb, 352 bytes. */
FIELD * win_label_too_large(undefined4 param_1,undefined4 param_2,undefined4 param_3,char *param_4)

{
  int local_1c;
  uint local_20;
  FIELD *local_18;

  local_18 = (FIELD *)(_ncalloc(0x54,"FIELD","..\\lib\\win.cpp",0x7c5));
  if (local_18 == (FIELD *)0x0) {
    local_18 = (FIELD *)0x0;
  }
  else {
    *(undefined4 *)local_18 = param_1;
    *(undefined4 *)&local_18->field_0x4 = param_2;
    *(undefined4 *)&local_18->field_0x8 = param_3;
    *(undefined4 *)&local_18->field_0x44 = 0;
    if (*(int *)&local_18->field_0x8 > 0xa) {
      local_20 = *(int *)&local_18->field_0x8 + 1;
    }
    else {
      local_20 = 10;
    }
    *(uint *)&local_18->field_0xc = win_2c091(local_20);
    if (*(int *)&local_18->field_0x8 > 0xa) {
      local_1c = *(int *)&local_18->field_0x8 + 1;
    }
    else {
      local_1c = 10;
    }
    *(int *)&local_18->field_0x10 = local_1c;
    memset(*(void **)&local_18->field_0xc,0,*(int *)&local_18->field_0x8 + 1);
    if (param_4 != (char *)0x0) {
      if (strlen(param_4) > 0x11) {
        mono_print("Label (%s) too large!\n",param_4);
        *(undefined4 *)&local_18->field_0x30 = 0;
      }
      else {
        strcpy(&local_18->field_0x14,param_4);
        *(size_t *)&local_18->field_0x30 = strlen(param_4) + 1;
      }
    }
    else {
      local_18->field_0x14 = 0;
      *(undefined4 *)&local_18->field_0x30 = 0;
    }
    local_18->field52_0x34 = 0;
    local_18->field53_0x38 = 0;
  }
  return local_18;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: sprite_free(param_1,"..\\\\lib\\\\win.cpp",0x7f5)"
 *  @note DOS VA 0x2e55b, 40 bytes. */
void win_sprite_free_wrapper(undefined4 param_1)

{
  sprite_free(param_1,"..\\lib\\win.cpp",0x7f5);
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2e583, 588 bytes. */
void win_2e583(WinWINDOW *self,int *param_2,int param_3)

{
  int iVar1;
  int iVar2;
  size_t local_14;

  memset(&g_mono_line_buf_a,0,0x4f);
  if ((param_3 != 0) && (*(int *)&self->field_0x3b >> 0x18 != 1)) {
    win_2fa69(self);
  }
  if ((*param_2 - self->field7_0x1c < self->field2_0x8) && (param_2[1] - self->field8_0x20 < self->field3_0xc)) {
    int iVar4;

    iVar4 = (self->field0_0x0 + *param_2) - self->field7_0x1c;
    int iVar5 = (self->field1_0x4 + param_2[1]) - self->field8_0x20;
    if (self->field1_0x4 <= iVar5) {
      iVar1 = iVar4 + param_2[0xc];
      if (self->field0_0x0 + self->field2_0x8 < iVar4 + param_2[0xc]) {
        strcat(&g_mono_line_buf_a,(char *)(param_2 + 5));
        iVar2 = (self->field0_0x0 + self->field2_0x8) - iVar4;
        if (iVar2 < 1) {
          return;
        }
        (&g_mono_line_buf_a)[iVar2] = 0;
      }
      else {
        strcpy(&g_mono_line_buf_a,(char *)(param_2 + 5));
      }
      if (iVar4 < self->field0_0x0 + 1) {
        if ((uint)(self->field0_0x0 - iVar4) < strlen(&g_mono_line_buf_a)) {
          win_2f4f2(self->field0_0x0 + 1,iVar5,&g_mono_line_buf_a + (self->field0_0x0 - iVar4));
        }
      }
      else {
        win_2f4f2(iVar4,iVar5,&g_mono_line_buf_a);
      }
      local_14 = strlen((char *)param_2[3]);
      win_2f570(strlen(&g_mono_line_buf_a) + iVar4,iVar5,0x20);
      if (self->field0_0x0 + self->field2_0x8 < (int)(iVar1 + local_14)) {
        strcpy(&g_mono_line_buf_a,(char *)param_2[3]);
        local_14 = (self->field0_0x0 + self->field2_0x8) - iVar1;
        if ((int)local_14 < 1) {
          return;
        }
        (&g_mono_line_buf_a)[local_14] = 0;
      }
      else {
        strcpy(&g_mono_line_buf_a,(char *)param_2[3]);
      }
      if ((param_2[3] != 0) && (local_14 != 0)) {
        win_2f4f2(iVar1,iVar5,&g_mono_line_buf_a);
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2e7cf, 733 bytes. */
void win_2e7cf(WinWINDOW *self,int param_2)

{
  int iVar3;
  int *piVar1;
  size_t sVar4;
  int iVar5;
  int iVar6;
  int iVar2;
  undefined4 uVar7;
  Menu *local_2c;
  size_t local_14;

  memset(&g_mono_line_buf_b,0,0x4f);
  if ((param_2 != 0) && (*(int *)&self->field_0x3b >> 0x18 != 1)) {
    win_2fa69(self);
  }
  if (self->field42_0x54 != (Menu *)0x0) {
    for (local_2c = self->field42_0x54; local_2c != (Menu *)0x0;
        local_2c = *(Menu **)((int)&local_2c->field5_0x6 + 2)) {
      piVar1 = *(int **)local_2c;
      iVar5 = (self->field0_0x0 + *piVar1) - self->field7_0x1c;
      iVar6 = (self->field1_0x4 + piVar1[1]) - self->field8_0x20;
      if (((*piVar1 - self->field7_0x1c < self->field2_0x8) && (piVar1[1] - self->field8_0x20 < self->field3_0xc)) && (self->field1_0x4 < iVar6)) {
        iVar2 = iVar5 + piVar1[0xc];
        if (self->field0_0x0 + self->field2_0x8 < iVar5 + piVar1[0xc]) {
          strcpy(&g_mono_line_buf_b,(char *)(piVar1 + 5));
          iVar3 = (self->field0_0x0 + self->field2_0x8) - iVar5;
          if (iVar3 < 1) {
            goto win_loop_e82e;
          }
          (&g_mono_line_buf_b)[iVar3] = 0;
        }
        else {
          strcpy(&g_mono_line_buf_b,(char *)(piVar1 + 5));
        }
        if (iVar5 < self->field0_0x0 + 1) {
          iVar3 = self->field0_0x0;
          sVar4 = strlen(&g_mono_line_buf_b);
          if ((uint)(iVar3 - iVar5) < sVar4) {
            win_2f4f2(self->field0_0x0 + 1,iVar6,&g_mono_line_buf_b + (self->field0_0x0 - iVar5));
          }
        }
        else {
          win_2f4f2(iVar5,iVar6,&g_mono_line_buf_b);
        }
        local_14 = strlen((char *)piVar1[3]);
        uVar7 = 0x20;
        iVar3 = iVar6;
        sVar4 = strlen(&g_mono_line_buf_b);
        win_2f570(sVar4 + iVar5,iVar3,uVar7);
        if (self->field0_0x0 + self->field2_0x8 < (int)(iVar2 + local_14)) {
          strcpy(&g_mono_line_buf_b,(char *)piVar1[3]);
          local_14 = (self->field0_0x0 + self->field2_0x8) - iVar2;
          if ((int)local_14 < 1) {
            goto win_loop_e82e;
          }
          (&g_mono_line_buf_b)[local_14] = 0;
        }
        else {
          strcpy(&g_mono_line_buf_b,(char *)piVar1[3]);
        }
        if ((piVar1[3] != 0) && (local_14 != 0)) {
          if (iVar2 < self->field0_0x0 + 1) {
            iVar5 = self->field0_0x0;
            sVar4 = strlen(&g_mono_line_buf_b);
            if ((uint)(iVar5 - iVar2) < sVar4) {
              win_2f4f2(self->field0_0x0 + 1,iVar6,&g_mono_line_buf_b + (self->field0_0x0 - iVar2));
            }
          }
          else {
            win_2f4f2(iVar2,iVar6,&g_mono_line_buf_b);
          }
        }
      }
    win_loop_e82e:
      ;
    }
  }
  return;
}

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2eaac, 79 bytes. */
void win_2eaac(WinWINDOW *self,undefined4 param_2)

{
  g_mono_attr = 0x70;
  win_2e7cf(self,1);
  g_mono_attr = 7;
  win_2e583(self,param_2,1);
  do {
    mono_poll_ui();
  } while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0);
  return;
}
#undef PTR_DAT_0010336c

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2eafb, 70 bytes. */
void win_2eafb(WinWINDOW *self,int param_2)

{
  
  if (*(signed char *)(param_2 + 0x40) == (signed char)'\0') {
    if (mono_prompt(param_2 + 0x14,*(undefined4 *)(param_2 + 0xc),*(undefined4 *)(param_2 + 0xc) ,*(undefined4 *)(param_2 + 0x10)) != 0) {
      self->field19_0x3d = 1;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2eb41, 274 bytes. */
void win_2eb41(WinWINDOW *self,int param_2)

{
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  undefined1 *local_18;
  undefined1 *local_14;

  if ((param_2 != 0) && (*(int *)&self->field_0x3b >> 0x18 != 1)) {
    win_2fa69(self);
  }
  win_2d289(self,&local_30);
  for (local_1c = 1; local_1c < local_24; local_1c++) {
    for (local_20 = 1; local_20 < local_28; local_20++) {
      local_18 = (undefined1 * )(local_2c * 0xa0 + (local_30 * 2 + 0xb0000) + local_20 * 2 + local_1c * 0xa0);
      local_14 = (undefined1 *) (g_mono_stdio_buf + self->field7_0x1c * 2 + self->field8_0x20 * 0xa0 + local_20 * 2 + local_1c * 0xa0);
      if (((int)local_18 < 0xb0000) || (0xb0fa0 < (int)local_18)) {
        mono_print("Illegal memory write averted.\n");
      }
      else {
        *local_18 = *local_14;
        local_18[1] = g_mono_attr;
      }
    }
  }
  return;
}

/** @brief Reads one keystroke via C runtime getch() and writes the byte to the widget's target buffer pointer (+0x0c).
 *  @param widget  pointer to the debug window input field struct; target char* is stored at offset +0x0c.
 *  @note [asm] DOS VA 0x2ec53, 32 bytes. */
void win_read_key_into_field(int widget)

{
  **(char **)(widget + 0xc) = (char)getch();
  return;
}

/** @brief (not yet identified)
 *  @relates FIELD
 *  @note DOS VA 0x2ec73, 35 bytes. */
void win_2ec73(FIELD *self,undefined4 param_2,undefined4 param_3)

{
  self->field52_0x34 = param_2;
  self->field53_0x38 = param_3;
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2ec96, 37 bytes. */
void win_2ec96(int param_1)

{
  *(undefined4 *)(param_1 + 0x34) = 0;
  *(undefined4 *)(param_1 + 0x38) = 0;
  return;
}

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2ecbb, 334 bytes. */
int * win_2ecbb(WinWINDOW *self)

{
  int local_38;
  Menu *local_30;
  int local_28;
  int local_14;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;

  int local_40 [2];
  local_30 = self->field42_0x54;
  while ( true ) {
    int * local_2c;

    if (local_30 == (Menu *)0x0) {
      return (int *)0x0;
    }
    local_2c = *(int **)local_30;
    local_24 = (self->field0_0x0 + *local_2c) - self->field7_0x1c;
    local_20 = (self->field1_0x4 + local_2c[1]) - self->field8_0x20;
    local_1c = local_24 + local_2c[0xc];
    if (local_2c[3] != 0) {
      local_1c = local_1c + strlen((char *)local_2c[3]);
    }
    if (local_24 < self->field0_0x0) {
      local_1c = local_1c - (self->field0_0x0 - local_24);
      local_24 = self->field0_0x0;
    }
    if (self->field0_0x0 + self->field2_0x8 < local_1c) {
      local_1c = self->field0_0x0 + self->field2_0x8;
    }
    local_18 = (int)((*(int *)(PTR_DAT_0010336c + 0xc) + (*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) * -8) - (uint)((*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) << 2 < 0)) >> 3;
    local_14 = (int)((int)(*(undefined4 *)(PTR_DAT_0010336c + 0x10)) / 0x13);
    win_2d289(self,local_40);
    if (local_40[0] + local_38 == local_18) {
      break;
    }
    if (((local_14 == local_20) && (local_18 >= local_24)) && (local_18 <= local_1c)) {
      return local_2c;
    }
    local_30 = *(Menu **)((int)&local_30->field5_0x6 + 2);
  }
  return (int *)0x0;
}
#undef PTR_DAT_0010336c

MENU * mono_menu_add(char *param_1,undefined4 param_2,MENU *param_3)

{
  MENU *local_18;
  
  if (g_WinSCREEN_20fc58 == (WinSCREEN *)0x0) {
    local_18 = (MENU *)0x0;
  }
  else {
    local_18 = (MENU *)(_ncalloc(0x20,"MENU","..\\lib\\win.cpp",0x95c));
    if (local_18 == (MENU *)0x0) {
      mono_print("%s\n","Could not allocate menu item.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\win.cpp",0x95f);
      sttng_fatal_error(0,"Could not allocate menu item.",config_error_exit_code());
    }
    if (0x1b < strlen(param_1)) {
      mono_print("%s\n","Menu label too long!");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\win.cpp",0x962);
      sttng_fatal_error(0,"Menu label too long!",config_error_exit_code());
    }
    strcpy((char *)local_18,param_1);
    *(undefined4 *)&local_18->field_0x18 = param_2;
    local_18->field28_0x1c = (Menu *)0x0;
    *(size_t *)&local_18->field_0x14 = strlen(param_1);
    if (param_3 != (MENU *)0x0) {
      param_3->field28_0x1c = (Menu *)lists_append(param_3->field28_0x1c,local_18);
    }
    else {
      g_mono_menu_list = (undefined4)((Menu *)lists_append(g_mono_menu_list,local_18));
    }
  }
  return local_18;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2ef65, 126 bytes. */
void win_2ef65(Menu *param_1,int param_2)

{
  
  if (param_2 != 0) {
    *(int **)(param_2 + 0x1c) = lists_remove(*(Menu **)(param_2 + 0x1c),param_1);
  }
  else {
    if (lists_find_node(g_mono_menu_list,(Object *)param_1) != (int *)0x0) {
      lists_free((Menu *)param_1->field12_0x1c,win_2efe3);
      param_1->field12_0x1c = (undefined *)0x0;
      g_mono_menu_list = (undefined4)((Menu *)lists_remove(g_mono_menu_list,param_1));
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2efe3, 89 bytes. */
void win_2efe3(int param_1)

{
  *(undefined4 *)(param_1 + 0x18) = 0;
  if (*(int *)(param_1 + 0x1c) != 0) {
    lists_free(*(Menu **)(param_1 + 0x1c),win_2efe3);
  }
  *(undefined4 *)(param_1 + 0x1c) = 0;
  sprite_free(param_1,"..\\lib\\win.cpp",0x98e);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2f03c, 122 bytes. */
void win_2f03c(void)

{
  int *local_18;
  int local_14;

  local_14 = 1;
  if ((g_mono_menu_list != 0) && (0 != g_WinSCREEN_20fc58)) {
    g_mono_attr = 0x70;
    for (local_18 = (int *)(g_mono_menu_list); local_18 != (int *)0x0; local_18 = (int *)local_18[2]) {
      int iVar1 = *local_18;
      win_2f4f2(local_14,0,iVar1);
      local_14 = local_14 + *(int *)(iVar1 + 0x14) + 3;
      if (local_14 >= 61) {
        return;
      }
    }
  }
  return;
}

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
void mono_menubar_click(int param_1)
{
  int m;
  int sel;
  int *node;
  int pos;
  sel = 0;
  pos = 1;
  for (node = (int *)g_mono_menu_list; node != 0; node = (int *)node[2]) {
    m = *node;
    if (param_1 >= pos && pos + *(int *)(m + 0x14) >= param_1) {
      sel = m;
      g_mono_attr = 7;
      win_2f4f2(pos, 0, sel);
      break;
    }
    pos += *(int *)(m + 0x14) + 3;
  }
  if (sel != 0) {
    if (*(int *)(sel + 0x18) != 0)
      (**(code **)(sel + 0x18))(sel);
    if (*(int *)(sel + 0x1c) != 0)
      mono_dropdown(sel, pos);
  }
  do {
    mono_poll_ui();
  } while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0);
  mono_redraw_all();
}
#undef PTR_DAT_0010336c

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
void mono_dropdown(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  char *local_18;
  undefined4 *local_14;
  
  local_1c = 0;
  win_2f2b8(param_1,param_2,&local_28,&local_24);
  do {
    mono_poll_ui();
  } while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0);
  do {
    mono_poll_ui();
    if (!!(PTR_DAT_0010336c[1])) {
      iVar1 = (int)((*(int *)(PTR_DAT_0010336c + 0xc) + (*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) * -8) - (uint)((*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) << 2 < 0)) >> 3;
      iVar2 = (int)((int)(*(undefined4 *)(PTR_DAT_0010336c + 0x10)) / 0x13);
      if (iVar1 < param_2) {
        return;
      }
      if (param_2 + local_28 < iVar1) {
        return;
      }
      if (iVar2 < 2) {
        return;
      }
      if (local_24 + 2 < iVar2) {
        return;
      }
      local_20 = iVar2 + -2;
      local_14 = (undefined4 *)lists_nth(*(Menu **)(param_1 + 0x1c),local_20);
      if (local_14 == (undefined4 *)0x0) {
        return;
      }
      g_mono_attr = 7;
      local_18 = (char *)*local_14;
      if (*local_18 != '-') {
        win_2f4f2(param_2 + 1,iVar2,local_18);
        if (*(int *)(local_18 + 0x18) != 0) {
          (**(code **)(local_18 + 0x18))(local_18);
        }
        local_1c = 1;
      }
    }
    if (local_1c != 0) {
      return;
    }
  } while( true );
}
#undef PTR_DAT_0010336c

/** @brief (not yet identified)
 *  @note DOS VA 0x2f2b8, 570 bytes. */
void win_2f2b8(int param_1,int param_2,int *param_3,int *param_4)

{
  int local_28;
  int local_24;
  int *local_20;
  int local_1c;
  int local_18;
  int local_14;

  local_18 = 0;
  local_14 = 1;
  for (local_20 = *(int **)(param_1 + 0x1c); local_20 != (int *)0x0; local_20 = (int *)local_20[2]) {
    if (local_18 > *(int * )(*local_20 + 0x14)) {
      local_28 = local_18;
    }
    else {
      local_28 = *(int *)(*local_20 + 0x14);
    }
    local_18 = local_28;
    local_14++;
  }
  local_18 = local_18 + 2;
  *param_3 = local_18;
  *param_4 = local_14;
  g_mono_attr = 0x70;
  win_2f5cf(param_2,1,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 1)),local_18);
  win_2f570(param_2,1,(int)(*(undefined1 *)((char *)&g_mono_box_chars_b + 3)));
  win_2f570(param_2 + local_18,1,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 1)));
  for (local_1c = 2; local_1c <= local_14; local_1c++) {
    win_2f5cf(param_2,local_1c,0x20,local_18);
    win_2f570(param_2,local_1c,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 2)));
    win_2f570(param_2 + local_18,local_1c,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 2)));
  }
  win_2f5cf(param_2,local_14 + 1,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 1)),local_18);
  win_2f570(param_2,local_14 + 1,(int)(signed char)g_mono_box_chars_c);
  win_2f570(param_2 + local_18,local_14 + 1,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 2)));
  local_14 = 2;
  for (local_20 = (int *)(*(int **)(param_1 + 0x1c)); local_20 != 0;
      local_20 = (int *)local_20[2]) {
    if (*(signed char *)*local_20 == '-') {
      win_2f5cf(param_2,local_14,(int)(*(undefined1 *)((char *)&g_mono_box_chars_a + 1)),local_18);
      win_2f570(param_2,local_14,(int)(*(undefined1 *)((char *)&g_mono_box_chars_c + 3)));
      win_2f570(param_2 + local_18,local_14,(int)(signed char)g_mono_box_chars_a);
    }
    else {
      win_2f4f2(param_2 + 1,local_14,(char *)*local_20);
    }
    local_14++;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2f4f2, 126 bytes. */
void win_2f4f2(int param_1,int param_2,char *param_3)

{
  int local_18;
  char *local_14;

  local_18 = 0;
  local_14 = (char *)(param_2 * 0xa0 + 0xb0000 + param_1 * 2);
  while ((*param_3 != '\0' && (local_18 < 0x50))) {
    if ((int)local_14 > 0xb0fa0) {
      mono_print("Illegal memory write averted.\n");
    }
    else {
      *local_14 = *param_3;
      local_14[1] = g_mono_attr;
      local_14 = local_14 + 2;
      local_18++;
      param_3 = param_3 + 1;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2f570, 95 bytes. */
void win_2f570(int param_1,int param_2,undefined4 param_3)

{
  undefined1 *puVar2;

  puVar2 = (undefined1 * )((param_1 * 2 + param_2 * 0xa0) + 0xb0000);
  if (((int)puVar2 < 0xb0000) || (0xb0fa0 < (int)puVar2)) {
    mono_print("Illegal memory write averted.\n");
  }
  else {
    *puVar2 = (undefined1)param_3;
    *(undefined1 *)((param_2 * 0xa0 + param_1 * 2) + 0xb0001) = g_mono_attr;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2f5cf, 125 bytes. */
void win_2f5cf(int param_1,int param_2,undefined4 param_3,int param_4)

{
  undefined1 *puVar2;
  int local_14;

  for (local_14 = 0; local_14 < param_4; local_14++) {
    puVar2 = (undefined1 * )(((local_14 + param_1) * 2 + param_2 * 0xa0) + 0xb0000);
    if (((int)puVar2 < 0xb0000) || (0xb0fa0 < (int)puVar2)) {
      mono_print("Illegal memory write averted.\n");
    }
    else {
      *puVar2 = (undefined1)param_3;
      *(undefined1 *)((param_2 * 0xa0 + (local_14 + param_1) * 2) + 0xb0001) = g_mono_attr;
    }
  }
  return;
}

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2f64c, 490 bytes. */
void win_2f64c(WinWINDOW *self,int param_2)

{
  int extraout_EAX_00;
  int extraout_EAX;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;

  local_28 = 0;
  local_24 = 0;
  local_20 = 0;
  local_1c = 0;
  if (param_2 == 1) {
    local_28 = self->field0_0x0 + 2;
    local_24 = self->field0_0x0 + self->field2_0x8 + -2;
  }
  else {
    local_20 = self->field1_0x4 + 2;
    local_1c = self->field1_0x4 + self->field3_0xc + -2;
  }
  mono_poll_ui();
  while (*(int *)(PTR_DAT_0010336c + 0x1c) != 0) {
    local_30 = self->field9_0x24;
    local_2c = self->field10_0x28;
    local_38 = (int)((*(int *)(PTR_DAT_0010336c + 0xc) + (*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) * -8) - (uint)((*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) << 2 < 0)) >> 3;
    if (0x50 < local_38) {
      local_38 = 0x50;
    }
    local_34 = (int)((int)(*(undefined4 *)(PTR_DAT_0010336c + 0x10)) / 0x13);
    if (0x18 < local_34) {
      local_34 = 0x18;
    }
    if (param_2 == 1) {
      if (local_38 < local_28) {
        self->field9_0x24 = 0;
      }
      else if (local_38 > local_24) {
        self->field9_0x24 = 100;
      }
      else {
        *(int *)(extraout_EAX + 0x24) = (int)ROUND(__CHP(g_x87_lost));
      }
    }
    else if (local_34 < local_20) {
      self->field10_0x28 = 0;
    }
    else if (local_1c < local_34) {
      self->field10_0x28 = 100;
    }
    else {
      *(int *)(extraout_EAX_00 + 0x28) = (int)ROUND(__CHP(g_x87_lost));
    }
    if ((local_30 != self->field9_0x24) || (local_2c != self->field10_0x28)) {
      win_2fa69(self);
    }
    mono_poll_ui();
  }
  win_2cbdf(self);
  return;
}
#undef PTR_DAT_0010336c

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2f836, 563 bytes. */
uint win_2f836(WinWINDOW *self)

{
  int extraout_EAX_02;
  int local_38;
  int extraout_EAX_01;
  int extraout_EAX_00;
  int extraout_EAX;
  int local_3c;
  int local_14;
  uint local_34;
  Menu *local_30;
  int local_2c;
  uint local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  float10 fVar3;

  local_28 = 0;
  local_24 = 0;
  local_20 = 0;
  local_18 = 0;
  local_14 = 0;
  if (*(int *)&self->field_0x3b >> 0x18 == 2) {
    local_24 = 0x50;
    local_20 = 0x19;
  }
  else {
    for (local_30 = self->field42_0x54; local_30 != (Menu *)0x0;
        local_30 = *(Menu **)((int)&local_30->field5_0x6 + 2)) {
      local_1c = *(int *)local_30;
      local_38 = strlen(*(char **)(local_1c + 0xc)) + *(int *)(local_1c + 0x30) + 2;
      if (local_38 < local_24) {
        local_38 = local_24;
      }
      local_24 = local_38;
      local_20++;
    }
    if (0x50 < local_24) {
      local_24 = 0x50;
    }
  }
  if ((local_20 < self->field3_0xc) && (local_24 < self->field2_0x8)) {
    self->field7_0x1c = 0;
    self->field8_0x20 = 0;
    self->field11_0x2c = 0;
    self->field12_0x30 = 0;
    self->field9_0x24 = 0;
    self->field10_0x28 = 0;
    local_34 = 0;
  }
  else {
    if (local_20 > self->field3_0xc) {
      local_28 = 2;
      fVar3 = __CHP(g_x87_lost);
      *(int *)(extraout_EAX + 0x20) = (int)ROUND(fVar3);
      fVar3 = __CHP(g_x87_lost);
      *(int *)(extraout_EAX_00 + 0x30) = (int)ROUND(fVar3);
    }
    else {
      self->field8_0x20 = 0;
      self->field12_0x30 = 0;
      self->field10_0x28 = 0;
    }
    if (local_24 > self->field0_0x0) {
      local_28 = local_28 | 1;
      fVar3 = __CHP(g_x87_lost);
      *(int *)(extraout_EAX_01 + 0x1c) = (int)ROUND(fVar3);
      fVar3 = __CHP(g_x87_lost);
      *(int *)(extraout_EAX_02 + 0x2c) = (int)ROUND(fVar3);
    }
    else {
      self->field7_0x1c = 0;
      self->field11_0x2c = 0;
      self->field9_0x24 = 0;
    }
    local_34 = local_28;
  }
  return local_34;
}

/** @brief (not yet identified)
 *  @relates WinWINDOW
 *  @note DOS VA 0x2fa69, 428 bytes. */
void win_2fa69(WinWINDOW *self)

{
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  undefined4 local_24;
  undefined4 local_20;
  uint local_1c;
  int local_18;
  undefined1 local_14;
  
  local_24 = 0;
  local_20 = 0;
  win_2d289(self,&local_34);
  local_1c = win_2f836(self);
  local_14 = g_mono_attr;
  g_mono_attr = 0x70;
  if ((local_1c & 2) != 0) {
    for (local_18 = 1; local_18 < local_28; local_18++) {
      win_2f570(local_34 + local_2c,local_30 + local_18,(int)(*(char *)0x103399));
    }
    win_2f570(local_34 + local_2c,local_30 + 1,(int)(*(undefined1 *)((char *)&g_mono_box_chars_d + 3)));
    win_2f570(local_34 + local_2c,local_30 + local_28 + -1,(int)(signed char)g_mono_box_char_g);
    win_2f570(local_34 + local_2c,local_30 + self->field12_0x30 + 2,(int)(*(undefined1 *)((char *)&g_mono_box_char_g + 3)));
  }
  if ((local_1c & 1) != 0) {
    for (local_18 = 1; local_18 < local_2c + -1; local_18++) {
      win_2f570(local_34 + local_18,local_30 + local_28,(int)(*(char *)0x103399));
    }
    win_2f570(local_34 + 1,local_30 + local_28,(int)(*(undefined1 *)((char *)&g_mono_box_char_g + 2)));
    win_2f570(local_34 + local_2c + -2,local_30 + local_28,(int)(*(undefined1 *)((char *)&g_mono_box_char_g + 1)));
    win_2f570(local_34 + self->field11_0x2c + 2,local_30 + local_28,(int)(*(undefined1 *)((char *)&g_mono_box_char_g + 3)));
  }
  g_mono_attr = local_14;
  return;
}

#define DAT_0020fc38 (*(int **)&DAT_0020fc38)
#define DAT_0020fc3c (*(char **)&DAT_0020fc3c)
#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
void mono_poll_ui(void)

{
  mouse_poll(PTR_DAT_0010336c);
  g_mono_cursor_col = (int)((*(int *)(PTR_DAT_0010336c + 0xc) + (*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) * -8) - (uint)((*(int *)(PTR_DAT_0010336c + 0xc) >> 0x1f) << 2 < 0)) >> 3;
  g_mono_cursor_row = (int)ROUND(__CHP(g_x87_lost));
  DAT_0020fc38 = (int * )((undefined4)((char * )(g_mono_cursor_row * 0xa0 + g_mono_cursor_col * 2 + 0xb0001)));
  if ((uint)DAT_0020fc38 != (uint)DAT_0020fc3c) {
    if (DAT_0020fc3c != (char * )0x0) {
      if ((*DAT_0020fc3c == 'y' || (*DAT_0020fc3c == 'x'))) {
        *DAT_0020fc3c = g_mono_saved_attr_b;
      }
    }
    g_mono_saved_attr_b = *DAT_0020fc38;
    if ((*DAT_0020fc38 == 'x') || (*DAT_0020fc38 == 'p')) {
      *DAT_0020fc38 = 'y';
    }
    else {
      *DAT_0020fc38 = 'x';
    }
    g_mono_cell_attr = *DAT_0020fc38;
    DAT_0020fc3c = (char *)(DAT_0020fc38);
  }
  else if (g_mono_cell_attr != *DAT_0020fc3c) {
    g_mono_saved_attr_b = *DAT_0020fc3c;
    if (g_mono_cell_attr == 'x') {
      *DAT_0020fc3c = 'y';
    }
    else {
      *DAT_0020fc3c = 'x';
    }
    g_mono_cell_attr = *DAT_0020fc3c;
  }
  return;
}
#undef DAT_0020fc38
#undef DAT_0020fc3c
#undef PTR_DAT_0010336c

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
/** @brief (not yet identified)
 *  @note DOS VA 0x2fd5e, 296 bytes. */
bool win_2fd5e(void)

{
  uint local_24;
  undefined4 *local_20;
  int local_1c;
  WinWINDOW *local_18;
  int *local_14;

  do {
    mono_poll_ui();
    if (!!(PTR_DAT_0010336c[1])) {
      local_18 = (WinWINDOW *)0x0;
      for (local_20 = *(undefined4 **)g_WinSCREEN_20fc58; local_20 != (undefined4 *)0x0;
          local_20 = (undefined4 *)local_20[2]) {
        local_18 = (WinWINDOW *)*local_20;
      }
      if (local_18 == (WinWINDOW *)0x0) {
        return false;
      }
      local_14 = win_2ecbb(local_18);
      if (local_14 != (int *)0x0) {
        if (local_14[0x11] == 1) {
          g_mono_attr = 7;
          win_2e583(local_18,local_14,0);
          runtime_b6fec(0x32);
          return true;
        }
        if (local_14[0x11] == 2) {
          g_mono_attr = 7;
          win_2e583(local_18,local_14,0);
          runtime_b6fec(0x32);
          return false;
        }
      }
    }
    local_24 = key_read();
    if (local_24 != 0) {
      if ((local_24 == 0xd || (local_24 == 0x1b))) {
        return local_24 == 0xd;
      }
    }
  } while ( true );
}
#undef PTR_DAT_0010336c

#define PTR_DAT_0010336c (*(char **)&PTR_DAT_0010336c)
bool mono_text_entry(int param_1,int param_2,char *param_3,char *param_4,int param_5)

{
  uint uVar1;
  bool bVar2;

  signed char acStack_8d [81];
  size_t local_3c;
  int local_38;
  int local_34;
  uint local_30;
  uint local_2c;
  uint local_28;
  undefined4 local_24;
  char *local_20;
  int *local_18;
  WinWINDOW *local_1c;
  undefined4 *local_14;

  local_3c = 0;
  local_24 = 0;
  local_38 = 0;
  local_34 = 0;
  local_30 = 0;
  local_2c = 0;
  local_28 = 0;
  memset(acStack_8d + 1,0x2e,param_5 - 1);
  acStack_8d[param_5] = '\0';
  g_mono_attr = 7;
  win_2f4f2(param_1,param_2,acStack_8d + 1);
  if (param_3 != (char *)0x0) {
    strcpy(acStack_8d + 1,param_3);
    local_3c = strlen(param_3);
    win_2f4f2(param_1,param_2,acStack_8d + 1);
  }
  g_mono_attr = -0x79;
  do {
    mono_poll_ui();
    local_20 = (char *)((param_1 + local_3c) * 2 + 0xb0000 + param_2 * 0xa0);
    local_38 = (int)*local_20;
    *local_20 = -2;
    local_20[1] = g_mono_attr;
    local_24 = 1;
    local_30 = 0;
    local_2c = 0;
    uVar1 = key_read();
    local_30 = uVar1;
    if (uVar1 != 0) {
      if (((int)uVar1 < 0x20) || (0x7e < (int)uVar1)) {
        local_2c = uVar1;
        local_30 = 0;
      }
      if ((local_2c == 0xd) || (local_2c == 0x1b)) {
        local_28 = (uint)(local_2c == 0xd);
        local_34 = 1;
      }
      else {
        if ((local_30 != 0) && ((int)local_3c <= param_5)) {
          *local_20 = (signed char)local_30;
          local_20[1] = '\a';
          acStack_8d[local_3c + 1] = (signed char)local_30;
          acStack_8d[local_3c + 2] = '\0';
          local_3c++;
        }
        if ((local_2c == 8) && (local_3c != 0)) {
          *local_20 = '.';
          local_20[1] = '\a';
          acStack_8d[local_3c + 1] = '\0';
          local_3c = local_3c - 1;
        }
      }
    }
    if (!!(PTR_DAT_0010336c[1])) {
      local_1c = (WinWINDOW *)0x0;
      for (local_14 = *(undefined4 **)g_WinSCREEN_20fc58; local_14 != (undefined4 *)0x0;
          local_14 = (undefined4 *)local_14[2]) {
        local_1c = (WinWINDOW *)*local_14;
      }
      if (local_1c == (WinWINDOW *)0x0) {
        local_34 = 1;
        local_28 = 0;
      }
      else {
        local_18 = win_2ecbb(local_1c);
        if (local_18 != (int *)0x0) {
          if (local_18[0x11] == 1) {
            g_mono_attr = '\a';
            win_2e583(local_1c,local_18,0);
            runtime_b6fec(0x32);
            local_34 = 1;
            local_28 = 1;
          }
          if (local_18[0x11] == 2) {
            g_mono_attr = '\a';
            win_2e583(local_1c,local_18,0);
            runtime_b6fec(0x32);
            local_34 = 1;
            local_28 = 0;
          }
        }
      }
    }
  } while (local_34 == 0);
  bVar2 = local_28 != 0;
  if (bVar2) {
    strcpy(param_4,acStack_8d + 1);
  }
  return bVar2;
}
#undef PTR_DAT_0010336c

void dbgmenu_file_quit_startrek(void)

{
  signed char local_14 [4];
  
  g_mono_modal_flag = 1;
  win_2dbec("Are you sure you want to exit?",local_14);
  if (!!(local_14[0])) {
    win_2de29("Oh go ahead, you haven\'t listened so far!");
    sttng_fatal_error(0,"Bye! - Exit through mono_windows()",config_error_exit_code());
  }
  return;
}

void dbgmenu_file_view_file(void)

{
  undefined1 local_68 [80];
  int local_18;
  signed char local_14;
  
  if (g_mono_print_window != 0) {
    local_14 = (signed char)mono_prompt("File name to read","SAVE0001.TXT","SAVE0001.TXT",0xc);
    if (!!(local_14)) {
      local_18 = runtime_b0d1e("SAVE0001.TXT","rt");
      if (local_18 == 0) {
        win_2de29("Could not open file!");
      }
      else {
        do {
          if (runtime_b1794(local_68,0x50,local_18) != 0) {
            mono_print("%s",local_68);
          }
        } while ((*(unsigned *)(local_18 + 0xc) & 0x10) == 0);
        runtime_b0f7e(local_18);
      }
    }
  }
  return;
}

void dbgmenu_file_save_to_file(void)

{
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int *local_1c;
  int local_18;
  undefined4 local_14;

  local_14 = mono_prompt("File name to save to","SAVE0001.TXT","SAVE0001.TXT",0xc);
  if ((signed char)local_14 != '\0') {
    for (local_1c = *(int **)g_WinSCREEN_20fc58; local_1c != (int *)0x0;
        local_1c = (int *)local_1c[2]) {
      local_18 = *local_1c;
    }
    if (*(int *)(local_18 + 0x34) != 0) {
      local_30 = runtime_b0d1e("SAVE0001.TXT","w+t");
      if (local_30 == 0) {
        win_2de29("Could not open file!");
      }
      else {
        runtime_b1af5(local_30,&g_save_fmt_0);
        runtime_b1af5(local_30,&g_save_fmt_1,local_18 + 0x3f);
        runtime_b1af5(local_30,&g_save_fmt_2);
        runtime_b1af5(local_30,&g_save_fmt_3);
        if (*(int *)(local_18 + 0x3b) >> 0x18 == 0) {
          for (local_1c = *(int **)(local_18 + 0x54); local_1c != (int *)0x0;
              local_1c = (int *)local_1c[2]) {
            runtime_b1af5(local_30,"%s %s\n",*local_1c + 0x14,*(undefined4 *)(*local_1c + 0xc));
          }
        }
        else if (*(int *)(local_18 + 0x3b) >> 0x18 == 2) {
          for (local_20 = 0; local_20 < 0x19; local_20++) {
            for (local_24 = 0; local_24 < 0x50; local_24++) {
              runtime_b1af5(local_30,"%c",(int) * (signed char * )(local_24 * 2 + (g_mono_stdio_buf + local_20 * 0xa0)));
            }
            runtime_b1af5(local_30,&g_save_fmt_4);
          }
        }
        runtime_b0f7e(local_30);
      }
    }
  }
  return;
}

void dbgmenu_windows_update_changes(void)

{
  undefined4 *local_1c;
  WinWINDOW *local_18;
  signed char local_14 [4];
  
  win_2dbec("Make changes permanent?",local_14);
  if (!!(local_14[0])) {
    for (local_1c = *(undefined4 **)g_WinSCREEN_20fc58; local_1c != (undefined4 *)0x0;
        local_1c = (undefined4 *)local_1c[2]) {
      local_18 = (WinWINDOW *)*local_1c;
    }
    if (local_18->field13_0x34 != 0) {
      win_2d61c(local_18);
    }
  }
  return;
}

void dbgmenu_windows_refresh_data(void)

{
  undefined4 *local_18;
  WinWINDOW *local_14;

  for (local_18 = *(undefined4 **)g_WinSCREEN_20fc58; local_18 != (undefined4 *)0x0;
      local_18 = (undefined4 *)local_18[2]) {
    local_14 = (WinWINDOW *)*local_18;
  }
  if (local_14 != (WinWINDOW * )0x0) {
    if (local_14->field13_0x34 != 0) {
      win_2d752(local_14);
      win_2cd5d(local_14,1);
    }
  }
  return;
}

void dbgmenu_tools_memory_find_name(void)

{
  undefined1 local_28 [24];
  
  if (mono_prompt("Allocation name to find?",0,local_28,0x17) != 0) {
    util_278a4();
  }
  return;
}

void dbgmenu_tools_memory_find_min(void)

{
  undefined1 local_28 [24];
  
  if (mono_prompt("Allocation sizes less than...",0,local_28,0x17) != 0) {
    runtime_b55b8(local_28);
    util_278a4();
  }
  return;
}

void dbgmenu_tools_memory_find_max(void)

{
  undefined1 local_28 [24];
  
  if (mono_prompt("Allocation sizes greater than...",0,local_28,0x17) != 0) {
    runtime_b55b8(local_28);
    util_278a4();
  }
  return;
}

void debug_save_alert_level(void)

{
  undefined1 local_1c [8];
  int local_14;
  
  if (mono_prompt("Which level?",0,local_1c,7) != 0) {
    local_14 = runtime_b55b8(local_1c);
    if ((local_14 < 0) || (4 < local_14)) {
      win_2de29("Only levels 0-4 are supported");
    }
    else {
      stars_save_level_file(local_14);
    }
  }
  return;
}

extern char * PTR_s_OBJECT_STRUCT_00103b4c;
void debug_load_object(void)

{
  undefined1 local_2c [24];
  int *local_14;
  
  if (mono_prompt("Object file?",0,local_2c,0x17) != 0) {
    local_14 = object_load(runtime_b55b8(local_2c));
  }
  win_2d33a(&PTR_s_OBJECT_STRUCT_00103b4c,local_14);
  return;
}

void debug_load_world(void)

{
  undefined1 local_28 [24];
  
  if (mono_prompt("Which world?",0,local_28,0x17) != 0) {
    load_world(runtime_b55b8(local_28),0);
  }
  return;
}

void debug_load_screen(void)

{
  undefined1 local_28 [24];
  
  if (mono_prompt("Which screen?",0,local_28,0x17) != 0) {
    load_screen(runtime_b55b8(local_28),0);
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x306f0, 17 bytes. */
void win_306f0(void)

{
  return;
}

undefined1 mono_debug_enabled(void)

{
  uint extraout_var_00;
  uint extraout_var;
  uint local_18;
  undefined1 local_14;
  
  if (g_mono_enabled == 0) {
    local_14 = 0;
  }
  else {
    runtime_b6ff1(0x3b4,0xf);
    local_18 = runtime_b6ffb(0x3b5);
    runtime_b6ff1(0x3b5,0x2a);
    if ((int)(runtime_b6ffb(0x3b5)) == 0x2a) {
      local_14 = 1;
    }
    else {
      runtime_b6ff1(0x3b5,(int)(local_18));
      local_14 = 0;
    }
  }
  return local_14;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x30781, 66 bytes. */
void win_30781(void)

{
  int *piVar1;
  
  piVar1 = win_2d33a(0x1034bc,*(undefined4 *)g_WinSCREEN_20fc58);
  win_2d33a(0x103504,piVar1);
  mono_menu_modal_loop();
  return;
}

void dbgmenu_objects_display_object_name(void)

{
  undefined1 local_58 [64];
  undefined4 local_18;
  int *local_14;

  if (g_WinSCREEN_20fc58 != (WinSCREEN * )0x0) {
    if (mono_prompt("Which object ?",0,local_58,0x18) != 0) {
      runtime_b5935(local_58,"%x",&local_18);
      local_14 = object_find(local_18);
      if (local_14 != (int *)0x0) {
        mono_print("[OBJECT %lx -- %s ] \n");
      }
      else {
        win_2de29("Couldn\'t find the object");
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x30846, 237 bytes. */
void win_30846(int param_1)

{
  if (((g_mono_enabled != 0) && (-1 < param_1)) && (param_1 <= 0x123)) {
    if (param_1 != 0) {
      param_1 = (int)(0x123 / param_1);
    }
    runtime_b0b03(&g_mono_counter_text,"%4d",param_1);
                    /* WARNING: Read-only address (ram,0x000b0000) is written */
    (*(uint *)0xb0000) = g_mono_counter_text;
                    /* WARNING: Read-only address (ram,0x000b0002) is written */
    (*(uint *)0xb0002) = g_mono_counter_c1;
                    /* WARNING: Read-only address (ram,0x000b0004) is written */
    (*(uint *)0xb0004) = g_mono_counter_c2;
                    /* WARNING: Read-only address (ram,0x000b0006) is written */
    (*(uint *)0xb0006) = g_mono_counter_c3;
                    /* WARNING: Read-only address (ram,0x000b0008) is written */
    (*(uint *)0xb0008) = g_mono_counter_c4;
    g_mono_counter_ptr = 0xb000a;
                    /* WARNING: Read-only address (ram,0x000b000a) is written */
    (*(uint *)0xb000a) = g_mono_counter_c5;
  }
  return;
}

extern char * _DAT_0020fc50;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x30933, 107 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
void win_30933(char *param_1)

{
  int iStack_14;

  iStack_14 = 0;
  if (g_mono_enabled != 0) {
    while ((0x28 > iStack_14 && (*param_1 != '\0'))) {
      _DAT_0020fc50 = (char *)((undefined1 *)(iStack_14 * 2 + 0xb0001));
      *(signed char * )(0xb0000 + iStack_14 * 2) = *param_1;
      *_DAT_0020fc50 = 7;
      param_1++;
      iStack_14++;
    }
  }
  return;
}

void dbgmenu_combat_target_table(void)

{
  undefined1 local_1c [8];
  int local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x4 == 0) {
    win_2de29("ERROR: No selected target.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0) {
    win_2de29("ERROR: Target is already dead.");
  }
  else {
    if (mono_prompt("Which result order (1-12)?",0,local_1c,4) != 0) {
      local_14 = runtime_b55b8(local_1c);
      if ((local_14 < 1) || (0xc < local_14)) {
        win_2de29("ERROR: Order must be between 1 & 12");
      }
      else {
        ai_770b2(*(undefined4 *)&g_Combat_211380->field_0x4,local_14);
      }
    }
  }
  return;
}

void dbgmenu_combat_target_stun(void)

{
  undefined1 local_64 [60];
  undefined1 local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x4 == 0) {
    win_2de29("ERROR: No selected target.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0) {
    win_2de29("ERROR: Target is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) == 0) {
      win_2de29("ERROR: Target has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) + 0x44) == 0) {
      win_2de29("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      win_2de29(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_7703a(local_28);
    }
  }
  return;
}

void dbgmenu_combat_target_kill(void)

{
  undefined1 local_64 [60];
  undefined1 local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x4 == 0) {
    win_2de29("ERROR: No selected target.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0) {
    win_2de29("ERROR: Target is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) == 0) {
      win_2de29("ERROR: Target has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) + 0x44) == 0) {
      win_2de29("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      win_2de29(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_76fb9(local_28);
    }
  }
  return;
}

void dbgmenu_combat_enterprise_table(void)

{
  undefined1 local_1c [8];
  int local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0xc == 0) {
    win_2de29("ERROR: No enterprise.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0) {
    win_2de29("ERROR: Enterprise is already dead.");
  }
  else {
    if (mono_prompt("Which result order (1-12)?",0,local_1c,4) != 0) {
      local_14 = runtime_b55b8(local_1c);
      if ((local_14 < 1) || (0xc < local_14)) {
        win_2de29("ERROR: Order must be between 1 & 12");
      }
      else {
        ai_770b2(*(undefined4 *)&g_Combat_211380->field_0xc,runtime_b55b8(local_1c));
      }
    }
  }
  return;
}

void dbgmenu_combat_enterprise_stun(void)

{
  undefined1 local_64 [60];
  undefined1 local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0xc == 0) {
    win_2de29("ERROR: No selected enterprise.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0) {
    win_2de29("ERROR: enterprise is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) == 0) {
      win_2de29("ERROR: enterprise has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) + 0x44) == 0) {
      win_2de29("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      win_2de29(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_7703a(local_28);
    }
  }
  return;
}
