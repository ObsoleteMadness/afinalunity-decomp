/** @file util.cpp */

#define NOPROTO_util_28090
#define NOPROTO_util_28149
#define NOPROTO_util_28274
#define NOPROTO_util_28294
#define NOPROTO_util_28007
#define NOPROTO_key_read_one
#define NOPROTO_key_read_last
#define NOPROTO_key_read_scancode
#define NOPROTO_key_read_struct
#define NOPROTO_key_poll_raw

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Mouse pointer X. [asm] Was Ghidra DAT_00158384 (DOS 0x158384). */
#define g_mouse_x (DAT_00158384)

/** Mouse pointer Y. [asm] Was Ghidra DAT_00158388 (DOS 0x158388). */
#define g_mouse_y (DAT_00158388)

/** Flag latched by flight_combined_reactor_output (also tested there). Note: this function mixes movie, palette and window code that has little to do with reactor output. [inf] Was Ghidra DAT_0020fb74 (DOS 0x20fb74). */
#define g_flight_latch_a (DAT_0020fb74)

/** Flag cleared by flight_combined_reactor_output. [inf] Was Ghidra DAT_0020fb78 (DOS 0x20fb78). */
#define g_flight_latch_b (DAT_0020fb78)

/** Selected menu item, 0xffffffff = none. [inf] Was Ghidra DAT_001680f0 (DOS 0x1680f0). */
#define g_menu_selected (DAT_001680f0)

/** Non-zero when the monochrome debug monitor output is enabled. [asm] Was Ghidra DAT_001896ac (DOS 0x1896ac). */
#define g_mono_enabled (DAT_001896ac)

/** Text buffer formatted by mono_print (runtime_b6f28 = vsprintf). [asm] Was Ghidra DAT_0020fa5c (DOS 0x20fa5c). */
#define g_mono_print_buf (DAT_0020fa5c)

/** Cursor column on the monochrome monitor (2 bytes per cell). [asm] Was Ghidra DAT_0020fb5c (DOS 0x20fb5c). */
#define g_mono_cursor_x (DAT_0020fb5c)

/** Cursor row on the monochrome monitor (0xa0 bytes per row, page at 0xb0000). [asm] Was Ghidra DAT_0020fb5d (DOS 0x20fb5d). */
#define g_mono_cursor_y (DAT_0020fb5d)

/** Saved text attribute byte for the monochrome monitor. [inf] Was Ghidra DAT_001032b8 (DOS 0x1032b8). */
#define g_mono_saved_attr (DAT_001032b8)

/** Set to 1 while key_poll_raw is waiting on the keyboard. [inf] Was Ghidra DAT_0020fb68 (DOS 0x20fb68). */
#define g_key_polling (DAT_0020fb68)

/** Last scan code from key_poll_raw (0 = none). [inf] Was Ghidra DAT_0020fb7c (DOS 0x20fb7c). */
#define g_key_last_scan (DAT_0020fb7c)

/** Keyboard struct field cleared by key_read_struct. [inf] Was Ghidra DAT_0020fb80 (DOS 0x20fb80). */
#define g_key_struct_shift (DAT_0020fb80)

/** Keyboard struct field cleared by key_read_struct. [inf] Was Ghidra DAT_0020fb84 (DOS 0x20fb84). */
#define g_key_struct_ctrl (DAT_0020fb84)

/** Keyboard struct field; takes the g_key_override value when set. [inf] Was Ghidra DAT_0020fb88 (DOS 0x20fb88). */
#define g_key_struct_override (DAT_0020fb88)

/** High byte of the last key code (key_to_command_code). [inf] Was Ghidra DAT_001032bc (DOS 0x1032bc). */
#define g_key_command_high (DAT_001032bc)

/** Cheat-word matcher active flag (1 = collecting letters). [inf] Was Ghidra DAT_0020fb64 (DOS 0x20fb64). */
#define g_cheat_active (DAT_0020fb64)

/** Cheat enable flag, copied from g_flight_latch_a state. [inf] Was Ghidra DAT_0020fb70 (DOS 0x20fb70). */
#define g_cheat_enabled (DAT_0020fb70)

/** Index of the cheat word being matched (-1 = none). [inf] Was Ghidra DAT_0010332c (DOS 0x10332c). */
#define g_cheat_match_index (DAT_0010332c)

/** Position in the current cheat word. [inf] Was Ghidra DAT_0020fb60 (DOS 0x20fb60). */
#define g_cheat_pos (DAT_0020fb60)

/** Cheat word table scanned by cheat_word_matcher (dword per letter, top byte = char). [inf] Was Ghidra DAT_00103309 (DOS 0x103309). */
#define g_cheat_words (DAT_00103309)

/** Lower clip bound compared against param+4 in util_28d24/28e39/28f0f. [inf] Was Ghidra DAT_00159554 (DOS 0x159554). */
#define g_util_clip_limit (DAT_00159554)
void util_28090(void);
void util_28149(void);
void util_28274(void);
void util_28294(void);

int crt_rand(...);
int runtime_b6f28(...);
int util_28007(void);
uint key_read_one(void);
uint key_read_last(void);
uint key_read_scancode(void);
undefined * key_read_struct(void);
uint key_poll_raw(void);

void mono_mouse_reset(undefined1 *param_1)

{
  *(undefined4 *)(param_1 + 0xc) = 0x140;
  *(undefined4 *)(param_1 + 0x10) = 0xf0;
  *(undefined4 *)(param_1 + 0x1c) = 0;
  param_1[1] = 0;
  param_1[2] = 0;
  *param_1 = 1;
  param_1[5] = 1;
  *(undefined4 *)(param_1 + 0x24) = 0;
  *(undefined4 *)(param_1 + 0x20) = 0;
  *(undefined4 *)(param_1 + 0x2c) = 0;
  *(undefined4 *)(param_1 + 0x28) = 0;
  util_27e66(param_1);
  awayteam_35498(0,0x27f);
  awayteam_354b3(0,0x1df);
  return;
}

void util_27af4(undefined4 param_1)

{
  int local_24;
  undefined1 local_20 [4];
  int local_1c;
  undefined1 local_18 [4];
  undefined1 local_14 [4];
  
  local_1c = 0;
  do {
    local_1c++;
    if ((g_mouse_buttons == 0) && (mouse_press_info(3,(ushort *)(local_18),(ushort *)(local_14),(undefined4 *)(local_20)) == 0)) break;
  } while (local_1c < 500);
  util_27b5e(param_1);
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1903cc.
 *  @note DOS VA 0x27b5e, 161 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 94% identical). Mac call -> DOS call: compat_mac_197788 -> mouse_press_info. Constants that differ (DOS vs Mac, usually __LINE__ of the allocator/error call): 2 vs 4, 2 vs 4, 12 vs 4.
 */
void util_27b5e(int param_1)

{
  int local_20;
  undefined1 local_1c [4];
  undefined1 local_18 [4];
  undefined1 local_14 [4];
  
  mouse_press_info(3,(ushort *)(local_18),(ushort *)(local_14),(undefined4 *)(local_1c));
  mouse_press_info(3,(ushort *)(local_18),(ushort *)(local_14),(undefined4 *)(local_1c));
  *(undefined4 *)(param_1 + 0x1c) = 0;
  *(undefined1 *)(param_1 + 1) = 0;
  *(undefined1 *)(param_1 + 3) = 0;
  *(undefined4 *)(param_1 + 8) = 0;
  *(undefined4 *)(param_1 + 0x24) = 0;
  *(undefined4 *)(param_1 + 0x20) = 0;
  *(undefined4 *)(param_1 + 0x2c) = 0;
  *(undefined4 *)(param_1 + 0x28) = 0;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x27e1f, 71 bytes. */
void util_27e1f(char *param_1)

{
  awayteam_354ce((uint)*(ushort *)(param_1 + 0xc),(uint)*(ushort *)(param_1 + 0x10));
  if (*param_1 != '\0') {
    mouse_show();
  }
  else {
    mouse_hide();
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1906ec.
 *  @note DOS VA 0x27e66, 28 bytes. */
void util_27e66(undefined1 *param_1)

{
  *param_1 = 1;
  mouse_show();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x27e82, 28 bytes. */
void util_27e82(undefined1 *param_1)

{
  *param_1 = 0;
  mouse_hide();
  return;
}

#define g_mono_print_window (*(WinWINDOW **)&g_mono_print_window)
void mono_print(int param_1,...)

{
  undefined1 *puVar1;
  undefined1 uStack00000008;
  undefined1 *local_20;
  undefined1 *local_1c;
  int local_18;
  int local_14;
  
  local_18 = 0;
  local_20 = &uStack00000008;
  if ((param_1 != 0) && (g_mono_enabled != 0)) {
    local_14 = runtime_b6f28(&g_mono_print_buf,param_1,&local_20);
    if (0xff < local_14) {
      sttng_fatal_error(7,"MonoPrint buffer compromised.",7);
    }
    local_20 = (undefined1 *)0x0;
    if (g_mono_stdio_buf != 0) {
      local_1c = (undefined1 *) (g_mono_stdio_buf + (uint)g_mono_cursor_x * 2 + (uint)g_mono_cursor_y * 0xa0);
    }
    else {
      local_1c = (undefined1 *)((uint)g_mono_cursor_x * 2 + (uint)g_mono_cursor_y * 0xa0 + 0xb0000);
    }
    while (!!((&g_mono_print_buf)[local_18])) {
      if ((&g_mono_print_buf)[local_18] == '\n') {
        local_1c = (undefined1 *)util_28007();
      }
      else {
        puVar1 = local_1c + 1;
        *local_1c = (&g_mono_print_buf)[local_18];
        local_1c = local_1c + 2;
        *puVar1 = g_mono_saved_attr;
      }
      local_18 = local_18 + 1;
      g_mono_cursor_x = g_mono_cursor_x + 1;
      if (0x4f < g_mono_cursor_x) {
        local_1c = (undefined1 *)util_28007();
      }
    }
    if (g_mono_print_window->field13_0x34 == 0) {
      win_2cc33(g_mono_print_window);
    }
    if (!(g_mono_print_window->field18_0x3c)) {
      win_2eb41(g_mono_print_window,0);
    }
  }
  return;
}
#undef g_mono_print_window

/** @brief (not yet identified)
 *  @note DOS VA 0x28007, 137 bytes. */
int util_28007(void)

{
  int local_14;
  
  g_mono_cursor_x = 0;
  g_mono_cursor_y = g_mono_cursor_y + 1;
  if (0x18 < g_mono_cursor_y) {
    util_28090();
    g_mono_cursor_y = 0x18;
  }
  if (g_mono_stdio_buf != 0) {
    local_14 = g_mono_stdio_buf + (uint)g_mono_cursor_x * 2 + (uint)g_mono_cursor_y * 0xa0;
  }
  else {
    local_14 = (uint)g_mono_cursor_x * 2 + (uint)g_mono_cursor_y * 0xa0 + 0xb0000;
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x28090, 127 bytes. */
void util_28090(void)

{
  if (g_mono_stdio_buf != 0) {
    memmove(g_mono_stdio_buf,(void *)((int)g_mono_stdio_buf + 0xa0),0xf00);
    memset((void *)((int)g_mono_stdio_buf + 0xf00),0,0xa0);
  }
  else {
    memmove((void *)0xb0000,(void *)0xb00a0,0xf00);
    memset((void *)0xb0f00,0,0xa0);
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2810f, 33 bytes. */
void util_2810f(undefined1 param_1,undefined1 param_2)

{
  g_mono_cursor_x = param_1;
  g_mono_cursor_y = param_2;
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x28130, 25 bytes. */
void util_28130(undefined1 param_1)

{
  g_mono_saved_attr = param_1;
  return;
}

#define g_mono_print_window (*(WinWINDOW **)&g_mono_print_window)
/** @brief (not yet identified)
 *  @note DOS VA 0x28149, 148 bytes. */
void util_28149(void)

{
  if (g_mono_enabled != 0) {
    if (g_mono_stdio_buf != 0) {
      memset(g_mono_stdio_buf,0,4000);
    }
    else {
      memset((void *)0xb0000,0,4000);
    }
    g_mono_cursor_x = 0;
    g_mono_cursor_y = 0;
    if (g_mono_print_window->field13_0x34 == 0) {
      win_2cc33(g_mono_print_window);
    }
    if (!(g_mono_print_window->field18_0x3c)) {
      win_2eb41(g_mono_print_window,0);
    }
  }
  return;
}
#undef g_mono_print_window

uint util_random_below(uint param_1)

{
  uint uVar1;
  
  uVar1 = crt_rand();
  uVar1 = (uVar1 & 0xff) * param_1 + 0x80 >> 8;
  if (param_1 < uVar1) {
    mono_print("%s\n","Rog was right, but...  we will never see self.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\util.cpp",0xd7);
    sttng_fatal_error(0,"Rog was right, but...  we will never see self.",config_error_exit_code());
  }
  return uVar1;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1996f8.
 *  @note DOS VA 0x28274, 32 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 90% identical). Mac call -> DOS call: compat_mac_199390 -> awayteam_36b7e.
 */
void util_28274(void)

{
  g_key_polling = 1;
  awayteam_36b7e();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x28294, 32 bytes. */
void util_28294(void)

{
  g_key_polling = 0;
  awayteam_set_dat_1595f6();
  return;
}

uint key_read_one(void)

{
  uint local_14;
  
  if (bios_kbd_access(1) == 0) {
    local_14 = 0;
  }
  else {
    local_14 = bios_kbd_access(0);
    if (local_14 != 0) {
      cheat_word_matcher(local_14 & 0xff);
    }
  }
  return local_14;
}

uint key_read_last(void)

{
  uint local_18;
  int local_14;
  
  local_18 = 0;
  while (bios_kbd_access(1) != 0) {
    local_18 = bios_kbd_access(0);
    if (local_18 != 0) {
      cheat_word_matcher(local_18 & 0xff);
    }
  }
  return local_18;
}

#define DAT_0020fb6c (*(int **)&DAT_0020fb6c)
uint key_read_scancode(void)

{
  uint local_1c;
  uint local_18;
  int local_14;
  
  local_18 = key_poll_raw();
  if (local_18 == 0) {
    local_1c = 0;
  }
  else {
    if (local_18 >> 0x10 == 0xfedc) {
      local_18 = (uint)*DAT_0020fb6c;
    }
    local_1c = (int)local_18 >> 0x10 & 0xff00;
  }
  return local_1c;
}
#undef DAT_0020fb6c

undefined * key_read_struct(void)

{
  g_key_last_scan = key_poll_raw();
  if (g_key_last_scan == (undefined1)0) {
    g_key_struct_shift = 0;
    g_key_struct_ctrl = 0;
    g_key_last_scan = 0;
    g_key_struct_override = 0;
  }
  else if (g_key_last_scan >> 0x10 == 0xfedc) {
    g_key_struct_shift = 0;
    g_key_struct_ctrl = 0;
    g_key_last_scan = g_key_last_scan & 0xffff;
    g_key_struct_override = DAT_0020fb6c;
  }
  else {
    g_key_struct_shift = g_key_last_scan & 0xff;
    g_key_struct_ctrl = (int)g_key_last_scan >> 0x10 & 0xff00;
    g_key_last_scan = (int)g_key_last_scan >> 0x10 & 0xff;
    g_key_struct_override = 0;
  }
  return (undefined1 *)&g_key_last_scan;
}

#define DAT_0020fb6c (*(int **)&DAT_0020fb6c)
uint key_poll_raw(void)

{
  uint uVar1;
  uint local_18;
  uint local_14;
  
  DAT_0020fb6c = (undefined4)((char *)0x0);
  if (g_key_polling == 0) {
    uVar1 = key_read_one();
    local_18 = bios_kbd_access(2);
    local_18 = (int)(short)uVar1 << 0x10 | local_18;
  }
  else {
    DAT_0020fb6c = (int *)((undefined4)(keypad_held_list()));
    if ((DAT_0020fb6c == 0) || (*DAT_0020fb6c == -1)) {
      uVar1 = key_read_last();
      local_14 = bios_kbd_access(2);
      local_14 = (int)(short)uVar1 << 0x10 | local_14;
    }
    else {
      local_14 = key_read_last() & 0xffff | 0xfedc0000;
    }
    local_18 = local_14;
  }
  return local_18;
}
#undef DAT_0020fb6c

undefined * key_to_command_code(uint *param_1)

{
  char *pcVar1;
  
  if (param_1[3] != 0) {
    pcVar1 = (char *)param_1[3];
    param_1[3] = param_1[3] + 1;
    if (*pcVar1 == -1) {
      if (*param_1 != 0) {
        g_key_command_high = (undefined4)((undefined *)(*param_1 & 0xff00));
      }
      else {
        g_key_command_high = (undefined4)((undefined *)0x0);
      }
      param_1[3] = 0;
    }
    else {
      g_key_command_high = (undefined4)((&PTR_DAT_001031a4)[*pcVar1]);
    }
  }
  else {
    if (param_1[2] != 0) {
      g_key_command_high = (undefined4)((undefined *)param_1[2]);
      param_1[2] = 0;
    }
    else {
      g_key_command_high = (undefined4)((undefined *)0x0);
    }
  }
  return (undefined *)(g_key_command_high);
}

extern char * PTR_s_august13_00103330;
void cheat_word_matcher(int param_1)

{
  int iVar1;
  int local_14;
  
  iVar1 = tolower(param_1);
  if (((0x60 < iVar1) && (iVar1 <= 0x7a)) || ((0x2f < iVar1 && (iVar1 <= 0x39)))) {
    if (g_cheat_active == 1) {
      g_flight_latch_a = 0;
      g_cheat_enabled = 0;
      g_cheat_match_index = -1;
      g_cheat_pos = 0;
      g_cheat_active = 0;
    }
    else {
      if (g_cheat_active == 2) {
        for (local_14 = 0; local_14 < 7; local_14++) {
          if ((signed char)*(&PTR_s_august13_00103330)[local_14] == iVar1) {
            strcpy("makeitso",(&PTR_s_august13_00103330)[local_14]);
            g_cheat_active = 0;
            g_cheat_match_index = local_14;
            break;
          }
        }
        if (g_cheat_match_index == -1) {
          g_cheat_active = 1;
        }
      }
      if (*(int *)(&g_cheat_words + g_cheat_pos) >> 0x18 != iVar1) {
        strcpy("makeitso","makeitso");
        if (g_cheat_words >> 0x18 == iVar1) {
          g_cheat_pos = 1;
        }
        else if (g_flight_latch_b < g_game_clock) {
          g_cheat_active = 1;
        }
      }
      else {
        g_cheat_pos++;
        mono_print("%c\n",iVar1);
        if (strlen("makeitso") <= g_cheat_pos) {
          if (g_flight_latch_a == 0) {
            g_cheat_active = 2;
          }
          g_cheat_enabled = (uint)(g_flight_latch_a != 0);
          g_flight_latch_a = 1;
          g_flight_latch_b = 0;
          g_cheat_pos = 0;
        }
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x28834, 203 bytes. */
void util_28834(undefined1 *param_1)

{
  *param_1 = 1;
  *(undefined4 *)(param_1 + 4) = 0;
  *(undefined4 *)(param_1 + 8) = 0;
  *(undefined4 *)(param_1 + 0xc) = 0;
  *(undefined4 *)(param_1 + 0x10) = 0;
  *(undefined4 *)(param_1 + 0x1c) = 0;
  *(undefined4 *)(param_1 + 0x20) = 0;
  *(undefined4 *)(param_1 + 0x24) = 0;
  param_1[0x2c] = 0;
  param_1[0x2d] = 0;
  *(undefined4 *)(param_1 + 0x30) = 0;
  *(undefined4 *)(param_1 + 0x34) = 0;
  *(undefined4 *)(param_1 + 0x38) = 0;
  *(undefined4 *)(param_1 + 0x3c) = 0;
  *(undefined4 *)(param_1 + 0x40) = 0;
  *(undefined4 *)(param_1 + 0x44) = 0;
  *(undefined2 *)(param_1 + 0x50) = 0;
  *(undefined4 *)(param_1 + 0x28) = 0;
  param_1[0x48] = 0;
  *(undefined4 *)(param_1 + 0x4c) = 0;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x288ff, 31 bytes. */
undefined4 util_288ff(int param_1)

{
  return *(undefined4 *)(param_1 + 0xc);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2891e, 56 bytes. */
void util_2891e(int param_1,uint param_2)

{
  uint local_14;
  
  for (local_14 = 0; local_14 < param_2; local_14++) {
    *(undefined1 *)(local_14 * 0x40 + param_1) = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x28956, 136 bytes. */
void util_28956(undefined1 *param_1)

{
  int local_14;
  
  if (*(int *)(param_1 + 0x18) - g_game_clock < 1) {
    local_14 = -(*(int *)(param_1 + 0x18) - g_game_clock);
  }
  else {
    local_14 = *(int *)(param_1 + 0x18) - g_game_clock;
  }
  if (0x110d < local_14) {
    *(int *)(param_1 + 0x18) = g_game_clock;
  }
  if (*(int *)(param_1 + 0x18) <= g_game_clock) {
    *param_1 = 0;
    *(int *)(param_1 + 0x18) = g_game_clock + 0x24;
    awayteam_32073(param_1);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x289de, 136 bytes. */
void util_289de(undefined1 *param_1)

{
  int local_14;
  
  if (*(int *)(param_1 + 0x18) - g_game_clock < 1) {
    local_14 = -(*(int *)(param_1 + 0x18) - g_game_clock);
  }
  else {
    local_14 = *(int *)(param_1 + 0x18) - g_game_clock;
  }
  if (0x110d < local_14) {
    *(int *)(param_1 + 0x18) = g_game_clock;
  }
  if (*(int *)(param_1 + 0x18) <= g_game_clock) {
    *param_1 = 1;
    *(int *)(param_1 + 0x18) = g_game_clock + 0x24;
    awayteam_32073(param_1);
  }
  return;
}

void util_28a66(int param_1)
{
  int a;
  int b;
  float t;
  a = *(int *)&g_mouse_x;
  b = *(int *)&g_mouse_y;
  if (a <= *(int *)(param_1 + 0x10)) {
    *(int *)(param_1 + 4) = 0;
  } else if (*(int *)(param_1 + 0x10) + 0x71 <= a) {
    *(int *)(param_1 + 4) = 100;
  } else {
    a -= *(int *)(param_1 + 0x10);
    t = a / 113.0 * 100.0;
    *(int *)(param_1 + 4) = (int)t;
  }
  awayteam_3228c(param_1);
}

void util_28aef(int param_1)
{
  int a;
  int b;
  float t;
  a = *(int *)&g_mouse_x;
  b = *(int *)&g_mouse_y;
  if (a <= *(int *)(param_1 + 0x10)) {
    *(int *)(param_1 + 4) = 0;
  } else if (*(int *)(param_1 + 0x10) + 3 >= a) {
    *(int *)(param_1 + 4) = 1;
  } else {
    a -= *(int *)(param_1 + 0x10);
    t = a / 113.0 * 10.0;
    *(int *)(param_1 + 4) = (int)t;
  }
  awayteam_3228c(param_1);
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x28b78, 137 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
void util_28b78(int param_1)
{
  int a;
  int b;
  float t;
  a = *(int *)&g_mouse_x;
  b = *(int *)&g_mouse_y;
  if (a <= *(int *)(param_1 + 0x10)) {
    *(int *)(param_1 + 4) = 0;
  } else if (*(int *)(param_1 + 0x10) + 0x60 <= a) {
    *(int *)(param_1 + 4) = 10;
  } else {
    a -= *(int *)(param_1 + 0x10);
    t = a / 95.0 * 10.0;
    *(int *)(param_1 + 4) = (int)t;
  }
  awayteam_3228c(param_1);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x28c01, 161 bytes. */
undefined1 util_28c01(char *param_1)

{
  int local_18;
  undefined1 local_14;
  
  if (!(param_1[1])) {
    local_14 = 0;
  }
  else if (*param_1 != '\0') {
    local_14 = 0;
  }
  else {
    if (*(int *)(param_1 + 4) - g_game_clock > 0) {
      local_18 = *(int *)(param_1 + 4) - g_game_clock;
    }
    else {
      local_18 = -(*(int *)(param_1 + 4) - g_game_clock);
    }
    if (0x110d < local_18) {
      *(int *)(param_1 + 4) = g_game_clock;
    }
    if (g_game_clock < *(int *)(param_1 + 4)) {
      local_14 = 0;
    }
    else {
      util_28ca2(param_1);
      local_14 = 1;
    }
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x28ca2, 130 bytes. */
void util_28ca2(int param_1)

{
  cpputils_fill_rect(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14),0);
  awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x38));
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
  *(int *)(param_1 + 4) = g_game_clock + 0x48;
  *(undefined1 *)(param_1 + 1) = 0;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x28d24, 277 bytes. */
void util_28d24(char *param_1)

{
  if (*param_1 == '\0') {
    awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x3c));
    awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(int *)(param_1 + 0xc) + -1, *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
    param_1[1] = '\x01';
  }
  else if (*(int *)(param_1 + 4) < g_game_clock) {
    if (!!(param_1[1])) {
      awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x38));
      awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(int *)(param_1 + 0xc) + -1, *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
      param_1[1] = '\0';
    }
    else {
      awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x3c));
      awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(int *)(param_1 + 0xc) + -1, *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
      param_1[1] = '\x01';
    }
  }
  *(int *)(param_1 + 4) = g_game_clock + 0x91;
  return;
}

int util_28f0f(...);
extern undefined4 DAT_00159554;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x28e39, 214 bytes. */
undefined1 util_28e39(char *param_1)

{
  int iStack_18;
  undefined1 uStack_14;
  
  if (!(param_1[1])) {
    uStack_14 = 0;
  }
  else {
    if (*(int *)(param_1 + 4) - g_util_clip_limit <= 0) {
      iStack_18 = -(*(int *)(param_1 + 4) - g_util_clip_limit);
    }
    else {
      iStack_18 = *(int *)(param_1 + 4) - g_util_clip_limit;
    }
    if (0x110d < iStack_18) {
      *(int *)(param_1 + 4) = g_util_clip_limit;
    }
    if (g_util_clip_limit < *(int *)(param_1 + 4)) {
      uStack_14 = 0;
    }
    else {
      if (*(int *)(param_1 + 0x48) == 0) {
        if (*(int *)(*(int *)(param_1 + 0x40) + 4) != 0) {
          menu_96ea7(*(undefined4 *)(param_1 + 0x40));
        }
        else {
          menu_96e6e(*(undefined4 *)(param_1 + 0x40));
        }
      }
      else if (*param_1 != '\0') {
        return 0;
      }
      util_28f0f(param_1);
      uStack_14 = 1;
    }
  }
  return uStack_14;
}

int thunk_FUN_00033e06(...);
extern undefined4 DAT_00159554;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x28f0f, 255 bytes. */
void util_28f0f(int param_1)

{
  int iStack_14;
  
  if (*(int *)(param_1 + 4) - g_util_clip_limit > 0) {
    iStack_14 = *(int *)(param_1 + 4) - g_util_clip_limit;
  }
  else {
    iStack_14 = -(*(int *)(param_1 + 4) - g_util_clip_limit);
  }
  if (0x110d < iStack_14) {
    *(int *)(param_1 + 4) = g_util_clip_limit;
  }
  awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x38));
  if (*(int *)(param_1 + 0x4c) != 0) {
    awayteam_select_font(2);
    if (*(int *)(param_1 + 0x48) != 0) {
      thunk_FUN_00033e06(*(int *)(param_1 + 0x50) + 0xf,*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
    }
    else {
      thunk_FUN_00033e06(*(undefined4 *)(param_1 + 0x50),*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
    }
  }
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
  *(int *)(param_1 + 4) = g_util_clip_limit + 0x48;
  *(undefined1 *)(param_1 + 1) = 0;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2900e, 702 bytes. */
void util_2900e(char *param_1)

{
  int local_14;
  
  if (*(int *)(param_1 + 4) - g_game_clock > 0) {
    local_14 = *(int *)(param_1 + 4) - g_game_clock;
  }
  else {
    local_14 = -(*(int *)(param_1 + 4) - g_game_clock);
  }
  if (0x110d < local_14) {
    *(int *)(param_1 + 4) = g_game_clock;
  }
  if (*(int *)(param_1 + 0x48) == 0) {
    if (*(int *)(param_1 + 4) < g_game_clock) {
      if (*(int *)(*(int *)(param_1 + 0x40) + 4) != 0) {
        menu_96ea7(*(undefined4 *)(param_1 + 0x40));
      }
      else {
        menu_96e6e(*(undefined4 *)(param_1 + 0x40));
      }
      awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x38));
      if (*(int *)(param_1 + 0x4c) != 0) {
        awayteam_select_font(2);
        if (*(int *)(param_1 + 0x48) != 0) {
          awayteam_33e04(*(int *)(param_1 + 0x50) + 0xf,*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
        }
        else {
          awayteam_33e04(*(undefined4 *)(param_1 + 0x50),*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
        }
      }
      *(int *)(param_1 + 4) = g_game_clock + 0x48;
      param_1[1] = '\0';
      awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
      g_menu_selected = 0xffffffff;
    }
  }
  else {
    if (*param_1 == '\0') {
      awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x3c));
      awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
      param_1[1] = '\x01';
    }
    else if (*(int *)(param_1 + 4) < g_game_clock) {
      if (!!(param_1[1])) {
        awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x38));
        awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
        param_1[1] = '\0';
        exit_error_unknown_engage(0);
      }
      else {
        awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x3c));
        awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
        param_1[1] = '\x01';
      }
    }
    if (*(int *)(param_1 + 0x4c) != 0) {
      awayteam_select_font(2);
      if (*(int *)(param_1 + 0x48) != 0) {
        awayteam_33e04(*(int *)(param_1 + 0x50) + 0xf,*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
      }
      else {
        awayteam_33e04(*(undefined4 *)(param_1 + 0x50),*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
      }
    }
    *(int *)(param_1 + 4) = g_game_clock + 0x48;
    g_menu_selected = *(undefined4 *)(param_1 + 0x44);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x292cc, 143 bytes. */
undefined1 util_292cc(char *param_1)

{
  int local_18;
  undefined1 local_14;
  
  if (*(int *)(param_1 + 4) - g_game_clock <= 0) {
    local_18 = -(*(int *)(param_1 + 4) - g_game_clock);
  }
  else {
    local_18 = *(int *)(param_1 + 4) - g_game_clock;
  }
  if (0x110d < local_18) {
    *(int *)(param_1 + 4) = g_game_clock;
  }
  if (*param_1 == '\0') {
    local_14 = 0;
  }
  else if (g_game_clock < *(int *)(param_1 + 4)) {
    local_14 = 0;
  }
  else {
    util_2935b(param_1);
    local_14 = 1;
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x192040.
 *  @note DOS VA 0x2935b, 117 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 96% identical). Mac call -> DOS call: compat_mac_19a068 -> awayteam_update_span_bounds, cpputils_183cfc -> awayteam_36113.
 */
void util_2935b(undefined1 *param_1)

{
  awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x48));
  awayteam_36113(*(undefined4 *)(param_1 + 0x18),*(undefined4 *)(param_1 + 0x1c), *(undefined4 *)(param_1 + 0x60));
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
  *(undefined4 *)(param_1 + 4) = 0;
  *param_1 = 0;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x293d0, 125 bytes. */
void util_293d0(undefined1 *param_1)

{
  awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x4c));
  awayteam_36113(*(int *)(param_1 + 0x18) + -1,*(int *)(param_1 + 0x1c) + 1, *(undefined4 *)(param_1 + 100));
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
  *(int *)(param_1 + 4) = g_game_clock + 0x24;
  *param_1 = 1;
  return;
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2944d, 146 bytes. */
void util_2944d(int param_1)

{
  *(bool *)(g_space_env_ptr + 0x75) = *(signed char *)(g_space_env_ptr + 0x75) == (signed char)'\0';
  if (*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') {
    *(BLK_8 *)(param_1 + 0x60) = *(BLK_8 *)(*(int *)(g_space_env_ptr + 0xc) + 0x38);
  }
  else {
    *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x3c);
    *(undefined4 *)(param_1 + 100) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x38);
  }
  util_2935b(param_1);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x294df, 322 bytes. */
void util_294df(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint uStack_18;
  undefined1 *local_14;
  
  for (uStack_18 = param_2; uStack_18 <= param_3; uStack_18++) {
    local_14 = (undefined1 *)(uStack_18 * 0x68 + *(int *)(g_space_env_ptr + 0x90));
    *local_14 = 0;
    *(undefined4 *)(local_14 + 4) = 0;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 7;
    *(undefined1 **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x20) = local_14;
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 4) =
         *(undefined4 *)(*(int *)(g_space_env_ptr + 0x90) + uStack_18 * 0x68 + 0x30);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 8) =
         *(undefined4 *)(uStack_18 * 0x68 + *(int *)(g_space_env_ptr + 0x90) + 0x34);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0xc) =
         *(undefined4 *)(*(int *)(g_space_env_ptr + 0x90) + uStack_18 * 0x68 + 0x38);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(undefined4 *)(*(int *)(g_space_env_ptr + 0x90) + uStack_18 * 0x68 + 0x3c);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Toggle";
    *(code **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = (code *)(util_293d0);
    *param_4 = *param_4 + 1;
  }
  return;
}
