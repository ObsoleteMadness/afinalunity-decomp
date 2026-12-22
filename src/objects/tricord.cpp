/** @file tricord.cpp */

#define NOPROTO_tricord_4084e
#define NOPROTO_tricord_41b22
#define NOPROTO_tricord_4021c
#define NOPROTO_tricord_page_up
#define NOPROTO_tricord_page_down
#define NOPROTO_tricord_log_prev
#define NOPROTO_tricord_log_next
#define NOPROTO_tricord_4086b
#define NOPROTO_tricord_41ae0
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_univrtns_cvt_string

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Phaser/beam animation state block initialised by phasanim_41f14 at start-up. [inf] Was Ghidra DAT_002101c0 (DOS 0x2101c0). */
#define g_phasanim_state (DAT_002101c0)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Computer (library) screen record; +0x20 holds the click sound sample. [inf] Was Ghidra DAT_002107d8 (DOS 0x2107d8). */
#define g_computer_screen (DAT_002107d8)

/** Non-zero while the tricorder log screen is open. [inf] Was Ghidra DAT_0021007c (DOS 0x21007c). */
#define g_tricord_active (DAT_0021007c)

/** Resource block of the tricorder screen (resmgr_entry_ptr index 1). [inf] Was Ghidra DAT_0021004c (DOS 0x21004c). */
#define g_tricord_resource (DAT_0021004c)

/** Number of log rows visible in the window. [inf] Was Ghidra DAT_002101bc (DOS 0x2101bc). */
#define g_tricord_visible_rows (DAT_002101bc)

/** Log text window record. [inf] Was Ghidra DAT_00210078 (DOS 0x210078). */
#define g_tricord_log_window (DAT_00210078)

/** Log scroll offset. [inf] Was Ghidra DAT_002101b8 (DOS 0x2101b8). */
#define g_tricord_scroll (DAT_002101b8)

/** Index of the last log entry (count - 1). [inf] Was Ghidra DAT_002101b4 (DOS 0x2101b4). */
#define g_tricord_last_index (DAT_002101b4)

/** List of tricorder log entries. [inf] Was Ghidra DAT_002114f0 (DOS 0x2114f0). */
#define g_tricord_log_list (DAT_002114f0)

/** Number of entries in the current log page. [inf] Was Ghidra DAT_00210094 (DOS 0x210094). */
#define g_tricord_entry_count (DAT_00210094)

/** First entry index of the current page. [inf] Was Ghidra DAT_00210080 (DOS 0x210080). */
#define g_tricord_page_top (DAT_00210080)

/** Item pointer at the top of the page. [inf] Was Ghidra DAT_00210084 (DOS 0x210084). */
#define g_tricord_page_item (DAT_00210084)

/** Previous page-top index (change detection). [inf] Was Ghidra DAT_002101b0 (DOS 0x2101b0). */
#define g_tricord_page_prev (DAT_002101b0)

/** Title window of the tricorder screen. [inf] Was Ghidra DAT_00210068 (DOS 0x210068). */
#define g_tricord_title_win (DAT_00210068)

/** 'Previous' button window. [inf] Was Ghidra DAT_0021006c (DOS 0x21006c). */
#define g_tricord_btn_prev_win (DAT_0021006c)

/** 'Next' button window. [inf] Was Ghidra DAT_00210070 (DOS 0x210070). */
#define g_tricord_btn_next_win (DAT_00210070)

/** 'Close' button window. [inf] Was Ghidra DAT_00210074 (DOS 0x210074). */
#define g_tricord_btn_close_win (DAT_00210074)

/** Button record A (flags +0x14 |= 0x1004). [inf] Was Ghidra DAT_00210054 (DOS 0x210054). */
#define g_tricord_button_a (DAT_00210054)

/** Button record B. [inf] Was Ghidra DAT_00210058 (DOS 0x210058). */
#define g_tricord_button_b (DAT_00210058)

/** Button record C. [inf] Was Ghidra DAT_0021005c (DOS 0x21005c). */
#define g_tricord_button_c (DAT_0021005c)

/** Button record D. [inf] Was Ghidra DAT_00210060 (DOS 0x210060). */
#define g_tricord_button_d (DAT_00210060)

/** Display mode byte of the tricorder screen. [inf] Was Ghidra DAT_00210064 (DOS 0x210064). */
#define g_tricord_mode_byte (DAT_00210064)

/** Non-zero when an entry is selected. [inf] Was Ghidra DAT_00210090 (DOS 0x210090). */
#define g_tricord_has_selection (DAT_00210090)

/** Entry pair table (stride 8), first field. [inf] Was Ghidra DAT_00210098 (DOS 0x210098). */
#define g_tricord_entry_first (DAT_00210098)

/** Entry pair table (stride 8), second field. [inf] Was Ghidra DAT_0021009c (DOS 0x21009c). */
#define g_tricord_entry_second (DAT_0021009c)

/** Tricorder cursor/selection pointer. [inf] Was Ghidra DAT_00210050 (DOS 0x210050). */
#define g_tricord_cursor (DAT_00210050)

/** Global object constructed by tricord_41ae0 (static init). [inf] Was Ghidra DAT_00159918 (DOS 0x159918). */
#define g_tricord_static_obj (DAT_00159918)

/** Table of 6-byte cells (0x48 per row); first word doubles as an init stage. [inf] Was Ghidra DAT_00159920 (DOS 0x159920). */
#define g_tricord_cell_table (DAT_00159920)

/** Field +2 of a tricorder cell (>>16 = X). [inf] Was Ghidra DAT_00159922 (DOS 0x159922). */
#define g_tricord_cell_a (DAT_00159922)

/** Field +4 of a tricorder cell (>>16 = Y). [inf] Was Ghidra DAT_00159924 (DOS 0x159924). */
#define g_tricord_cell_b (DAT_00159924)

/** Field +6 of a tricorder cell (>>16 = Z). [inf] Was Ghidra DAT_00159926 (DOS 0x159926). */
#define g_tricord_cell_c (DAT_00159926)
undefined4 tricord_4084e(void);
undefined4 tricord_41b22(void);

int runtime_b0b03(...);
int runtime_b58b5(...);
int resmgr_entry_ptr(int res, short idx);
void *univrtns_cvt_string(char *str, char font, short width);
undefined4 tricord_4021c(int param_1,char *param_2);
undefined4 tricord_page_up(void);
undefined4 tricord_page_down(void);
undefined4 tricord_log_prev(void);
undefined4 tricord_log_next(void);
undefined4 tricord_4086b(void);
void tricord_41ae0(void);

/** @brief The A/B switch: readings or the conversation replay log ("No available conversations.")
 *  @see docs/engine/vm-functions.md
 *  @note DOS VA 0x4021c, 529 bytes. */
undefined4 tricord_4021c(int param_1,char *param_2)

{
  if (*param_2 == '\b') {
    screen_draw_image(*(int *)(param_1 + 0x1e) >> 0x10, *(int *)(param_1 + 0x20) >> 0x10,
                   g_tricord_active != 0 ? resmgr_entry_ptr(g_tricord_resource, 1) : resmgr_entry_ptr(g_tricord_resource, 0));
  }
  else {
    sound_play(g_space_env_a,adminmnu_get_dat_102ac4());
    if (g_Doab_210088 != (Doab *)0x0) {
      univrtns_5f262(g_Doab_210088);
    }
    g_Doab_210088 = (Doab *)0x0;
    DAT_0021008c = 0;
    g_tricord_visible_rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
    g_tricord_active = (g_tricord_active == 0);
    if (g_tricord_active != 0) {
      char * local_20;

      g_tricord_scroll = 0;
      g_tricord_last_index = lists_count(g_tricord_log_list) + -1;
      local_20 = (char *)converse_run_chorus(g_tricord_scroll);
      if (local_20 == (char *)0x0) {
        g_tricord_last_index = 0;
        g_Doab_210088 = (Doab *)(_ncalloc(8,"doab","..\\objects\\tricord.cpp",0x89));
        g_Doab_210088->field0_0x0 = (int)util_27a08("No available conversations.");
        *(undefined4 *)&g_Doab_210088->field_0x4 = 0;
      }
      else {
        g_Doab_210088 = (Doab *)univrtns_cvt_string(local_20,8,(*(short *)(g_tricord_log_window + 0x1c) - *(short *)(g_tricord_log_window + 0x18)) + -8);
        sprite_free(local_20,"..\\objects\\tricord.cpp",0x8f);
      }
      regions_40180();
    }
    else {
      g_tricord_scroll = 0;
      tricord_4132a(0xffffffff,0xffffffff);
      g_tricord_last_index = g_tricord_entry_count + -1;
    }
    *(byte *)(param_1 + 0x14) |= 4;
  }
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x4042d, 215 bytes. */
undefined4 tricord_page_up(void)

{
  int rows;

  rows = ((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10) + -0x10) / 0x14 + 1;
  if ((int)g_tricord_page_top >= 0) {
    int *item;
    int n;
    int pages;

    sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
    g_tricord_page_top--;
    item = (int *)g_Doab_210088;
    n = 0;
    pages = g_tricord_page_top;
    while (pages != 0 && *item != 0) {
      n++;
      if (n >= rows) {
        n = 0;
        pages--;
      }
      item++;
    }
    g_tricord_page_item = (undefined4)item;
    *(byte *)(g_tricord_log_window + 0x14) |= 4;
  }
  else {
    g_tricord_page_top = 0;
  }
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x40504, 200 bytes. */
undefined4 tricord_page_down(void)

{
  int rows;

  rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
  if (g_tricord_page_top == 0) {
    rows = g_tricord_visible_rows;
  }
  else {
    rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
  }
  if (g_tricord_page_top != g_tricord_page_prev) {
    sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
    while (rows-- != 0) {
      g_tricord_page_item = g_tricord_page_item + 4;
    }
    g_tricord_page_top++;
    *(byte *)(g_tricord_log_window + 0x14) |= 4;
  }
  return 0xffffffff;
}

/** One entry of the tricorder reading log (8 bytes); `code` packs two numbers as a*10000+b. */
struct TricordLogEntry {
  int code;
  int extra;
};
extern TricordLogEntry g_tricord_log[]; /**< DOS 0x21009c: the reading log */

/** @brief (not yet identified)
 *  @note DOS VA 0x405cc, 323 bytes. */
undefined4 tricord_log_prev(void)

{
  
  if (g_tricord_scroll == 0) {
    return 0xffffffff;
  }
  g_tricord_scroll--;
  sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
  if (g_tricord_active != 0) {
    if (g_Doab_210088 != (Doab *)0x0) {
      univrtns_5f262(g_Doab_210088);
      g_Doab_210088 = (Doab *)0x0;
      DAT_0021008c = 0;
      g_tricord_visible_rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
    }
    g_Doab_210088 = (Doab *)univrtns_cvt_string((char *)converse_run_chorus(g_tricord_scroll),8,((*(short *)(g_tricord_log_window + 0x1c) - *(short *)(g_tricord_log_window + 0x18)) + -8));
    regions_40180();
  }
  else {
    tricord_4132a(g_tricord_log[g_tricord_scroll].code / 10000, g_tricord_log[g_tricord_scroll].code % 10000);
  }
  *(byte *)(g_tricord_log_window + 0x14) |= 4;
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x4070f, 319 bytes. */
undefined4 tricord_log_next(void)

{
  
  if ((int)g_tricord_scroll < (int)g_tricord_last_index) {
    sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
    g_tricord_scroll++;
    if (g_tricord_active != 0) {
      if (g_Doab_210088 != (Doab *)0x0) {
        univrtns_5f262(g_Doab_210088);
        g_Doab_210088 = (Doab *)0x0;
        DAT_0021008c = 0;
        g_tricord_visible_rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
      }
      g_Doab_210088 = (Doab *)univrtns_cvt_string((char *)converse_run_chorus(g_tricord_scroll),8,((*(short *)(g_tricord_log_window + 0x1c) - *(short *)(g_tricord_log_window + 0x18)) + -8));
      regions_40180();
    }
    else {
      tricord_4132a(g_tricord_log[g_tricord_scroll].code / 10000, g_tricord_log[g_tricord_scroll].code % 10000);
    }
    *(byte *)(g_tricord_log_window + 0x14) |= 4;
  }
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x4084e, 29 bytes. */
undefined4 tricord_4084e(void)

{
  return 0;
}

#define DAT_0021008c (*(int **)&DAT_0021008c)
/** @brief Draws the pane: picture on page 0, 20 px font-2 lines, font-3 counters; disables buttons at the ends
 *  @see docs/engine/vm-functions.md
 *  @note DOS VA 0x4086b, 1217 bytes. */
undefined4 tricord_4086b(void)

{
  signed char local_44 [12];
  int *local_24;
  int local_20;
  undefined4 *local_1c;
  short *local_18;
  int local_14;

  cpputils_fill_rect(*(int *)(g_tricord_log_window + 0x1e) >> 0x10,*(int *)(g_tricord_log_window + 0x20) >> 0x10, *(int *)(g_tricord_log_window + 0x22) >> 0x10,*(int *)(g_tricord_log_window + 0x24) >> 0x10, 0x80);
  awayteam_update_span_bounds (*(int *)(g_tricord_log_window + 0x1e) >> 0x10,*(int *)(g_tricord_log_window + 0x20) >> 0x10, *(int *)(g_tricord_log_window + 0x22) >> 0x10,*(int *)(g_tricord_log_window + 0x24) >> 0x10);
  local_24 = (int *)(g_tricord_page_item);
  if (local_24 == (int *)0x0) {
    return 0xffffffff;
  }
  local_20 = (*(int *)(g_tricord_log_window + 0x20) >> 0x10) + 8;
  local_1c = (undefined4 *) ((((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1);
  if (((DAT_0021008c != (int *)0x0) && ((uint)(g_tricord_page_top) == (uint)(0)))) {
    int local_34;
    int local_30;
    int local_2c;
    int * local_38;

    local_38 = (int *)(DAT_0021008c);
    local_34 = *(short *)local_38;
    local_30 = *local_38 >> 0x10;
    local_2c = (((*(int *)(g_tricord_log_window + 0x1e) >> 0x10) + (*(int *)(g_tricord_log_window + 0x22) >> 0x10) ) - local_34) / 2;
    screen_draw_image(local_2c,local_20 - 2,DAT_0021008c);
    local_20 += local_30 + 6;
    local_1c = (undefined4 *)(g_tricord_visible_rows);
  }
  else {
    local_1c = (undefined4 *) ((((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1);
  }
  local_18 = (short *)0x0;
  for (; ((int)local_18 < (int)local_1c && (*local_24 != 0)); local_18 = (short *)((int)local_18 + 1)) {
    screen_draw_text((*(int *)(g_tricord_log_window + 0x1e) >> 0x10) + 4,local_20,(Menu *)*local_24++);
    local_20 = local_20 + 0x14;
  }
  runtime_b0b03(local_44,"%d",g_tricord_page_top + 1);
  awayteam_select_font(3);
  local_14 = ((*(int *)(g_tricord_title_win + 0x22) >> 0x10) - (*(int *)(g_tricord_title_win + 0x1e) >> 0x10)) / 2;
  screen_draw_text(((*(int *)(g_tricord_title_win + 0x1e) >> 0x10) + local_14) - (strlen(local_44) * 8) / 2,((*(int *)(g_tricord_title_win + 0x20) >> 0x10) + 3),((Menu *)local_44));
  runtime_b0b03(local_44,"%d",g_tricord_page_prev + 1);
  screen_draw_text((local_14 + (*(int *)(g_tricord_btn_prev_win + 0x1e) >> 0x10)) - (strlen(local_44) * 8) / 2,((*(int *)(g_tricord_btn_prev_win + 0x20) >> 0x10) + 3),((Menu *)local_44));
  awayteam_update_span_bounds(0x32,0xa5,0x46,0xb6);
  awayteam_update_span_bounds(0x32,0x104,0x46,0x115);
  if (g_tricord_page_top == 0) {
    *(ushort *)(g_tricord_button_a + 0x14) |= 0x1004;
  }
  else {
    *(byte *)(g_tricord_button_a + 0x15) &= 0xef;
    *(byte *)(g_tricord_button_a + 0x14) |= 4;
  }
  if (g_tricord_page_top == g_tricord_page_prev) {
    {
      *(ushort *)(g_tricord_button_b + 0x14) |= 0x1004;
    }
  }
  else {
    *(byte *)(g_tricord_button_b + 0x15) &= 0xef;
    *(byte *)(g_tricord_button_b + 0x14) |= 4;
  }
  runtime_b0b03(local_44,"%d",g_tricord_scroll + 1);
  screen_draw_text(((*(int *)(g_tricord_btn_next_win + 0x1e) >> 0x10) + local_14) - (strlen(local_44) * 8) / 2,((*(int *)(g_tricord_btn_next_win + 0x20) >> 0x10) + 3),((Menu *)local_44));
  runtime_b0b03(local_44,"%d",g_tricord_last_index + 1);
  screen_draw_text((local_14 + (*(int *)(g_tricord_btn_close_win + 0x1e) >> 0x10)) - (strlen(local_44) * 8) / 2,((*(int *)(g_tricord_btn_close_win + 0x20) >> 0x10) + 3),((Menu *)local_44));
  awayteam_update_span_bounds (*(int *)(g_tricord_btn_next_win + 0x1e) >> 0x10,*(int *)(g_tricord_btn_next_win + 0x20) >> 0x10, *(int *)(g_tricord_btn_next_win + 0x22) >> 0x10,*(int *)(g_tricord_btn_next_win + 0x24) >> 0x10);
  awayteam_update_span_bounds (*(int *)(g_tricord_btn_close_win + 0x1e) >> 0x10,*(int *)(g_tricord_btn_close_win + 0x20) >> 0x10, *(int *)(g_tricord_btn_close_win + 0x22) >> 0x10,*(int *)(g_tricord_btn_close_win + 0x24) >> 0x10);
  if (g_tricord_scroll == 0) {
    *(ushort *)(g_tricord_button_c + 0x14) |= 0x1004;
  }
  else {
    *(byte *)(g_tricord_button_c + 0x15) &= 0xef;
    *(byte *)(g_tricord_button_c + 0x14) |= 4;
  }
  if (g_tricord_scroll == g_tricord_last_index) {
    *(ushort *)(g_tricord_button_d + 0x14) |= 0x1004;
  }
  else {
    *(byte *)(g_tricord_button_d + 0x15) &= 0xef;
    *(byte *)(g_tricord_button_d + 0x14) |= 4;
  }
  awayteam_select_font(2);
  return 0xffffffff;
}
#undef DAT_0021008c

void tricord_40d2c(undefined4 param_1)

{
  int *local_98;
  undefined4 local_a0;
  code *local_9c;

  undefined1 local_ac [12];
  void *local_90;
  void *local_94;
  void *local_8c;
  void *local_84;
  void *local_88;
  void *local_7c;
  void *local_80;
  void *local_74;
  void *local_78;
  void *local_70;
  void *local_68;
  void *local_6c;
  void *local_60;
  void *local_64;
  void *local_58;
  void *local_5c;
  void *local_50;
  void *local_54;
  void *local_48;
  void *local_4c;
  int local_44;
  void *local_3c;
  void *local_40;
  int *local_38;
  int *local_34;
  int *local_30;
  int *local_2c;
  int *local_28;
  int *local_24;
  int *local_20;
  int *local_1c;
  int *local_b0;
  int *local_14;

  local_94 = util_alloc_zeroed(0x4c,"..\\objects\\tricord.cpp",0x18a);
  local_90 = local_94;
  if (local_94 != (void *)0x0) {
    local_38 = newwins_button_init(local_90,param_1,0x30,0x76,0x4a,0x9c,resmgr_entry_ptr(g_tricord_resource,3),resmgr_entry_ptr(g_tricord_resource,4),resmgr_entry_ptr(g_tricord_resource,2),tricord_page_up);
  }
  else {
    local_38 = (int *)0x0;
  }
  g_tricord_button_a = (undefined4)(local_38);
  local_8c = util_alloc_zeroed(0x4c,"..\\objects\\tricord.cpp",400);
  local_70 = local_8c;
  if (local_8c != (void *)0x0) {
    local_34 = newwins_button_init(local_8c,param_1,0x30,0xc0,0x4a,0xe6,resmgr_entry_ptr(g_tricord_resource,6),resmgr_entry_ptr(g_tricord_resource,7),resmgr_entry_ptr(g_tricord_resource,5),tricord_page_down);
  }
  else {
    local_34 = (int *)0x0;
  }
  g_tricord_button_b = (undefined4)(local_34);
  local_88 = util_alloc_zeroed(0x4c,"..\\objects\\tricord.cpp",0x196);
  local_84 = local_88;
  if (local_88 != (void *)0x0) {
    local_30 = newwins_button_init(local_84,param_1,0xb3,0x145,0xd8,0x160,resmgr_entry_ptr(g_tricord_resource,9),resmgr_entry_ptr(g_tricord_resource,10),resmgr_entry_ptr(g_tricord_resource,8),tricord_log_prev);
  }
  else {
    local_30 = (int *)0x0;
  }
  g_tricord_button_c = (undefined4)(local_30);
  local_80 = util_alloc_zeroed(0x4c,"..\\objects\\tricord.cpp",0x19c);
  local_7c = local_80;
  if (local_80 != (void *)0x0) {
    local_2c = newwins_button_init(local_7c,param_1,0x103,0x145,0x128,0x160,resmgr_entry_ptr(g_tricord_resource,0xc),resmgr_entry_ptr(g_tricord_resource,0xd),resmgr_entry_ptr(g_tricord_resource,0xb),tricord_log_next);
  }
  else {
    local_2c = (int *)0x0;
  }
  g_tricord_button_d = (undefined4)(local_2c);
  local_78 = util_alloc_zeroed(0x4c,"..\\objects\\tricord.cpp",0x1a2);
  local_74 = local_78;
  if (local_78 != (void *)0x0) {
    local_28 = newwins_button_init(local_74,param_1,0x100,0x1b3,0x178,0x1dc,resmgr_entry_ptr(g_tricord_resource,0xe),resmgr_entry_ptr(g_tricord_resource,0xf),0,tricord_4084e);
  }
  else {
    local_28 = (int *)0x0;
  }
  g_tricord_mode_byte = (int)(local_28);
  local_6c = util_alloc_zeroed(0x38,"..\\objects\\tricord.cpp",0x1a9);
  local_68 = local_6c;
  if (local_6c != (void *)0x0) {
    local_24 = newwins_window_init(local_6c,param_1,0x31,0x12a,0x48,0x169,0);
  }
  else {
    local_24 = (int *)0x0;
  }
  local_98 = local_24;
  local_ac[0] = 3;
  local_a0 = 0;
  local_9c = (code *)(tricord_4021c);
  newwins_add_item(local_24,local_ac);
  local_ac[0] = 8;
  local_a0 = 0;
  local_9c = (code *)(tricord_4021c);
  newwins_add_item(local_98,local_ac);
  local_64 = util_alloc_zeroed(0x38,"..\\objects\\tricord.cpp",0x1ad);
  local_60 = local_64;
  if (local_64 != (void *)0x0) {
    local_20 = newwins_window_init(local_64,param_1,0x32,0xa5,0x46,0xb6,0);
  }
  else {
    local_20 = (int *)0x0;
  }
  g_tricord_title_win = (undefined4)(local_20);
  {
    int *local_18;

    local_5c = util_alloc_zeroed(0x38,"..\\objects\\tricord.cpp",0x1ae);
    local_58 = local_5c;
    if (local_5c != (void *)0x0) {
      local_1c = newwins_window_init(local_5c,param_1,0x32,0x104,0x46,0x115,0);
    }
    else {
      local_1c = (int *)0x0;
    }
    g_tricord_btn_prev_win = (undefined4)(local_1c);
    local_54 = util_alloc_zeroed(0x38,"..\\objects\\tricord.cpp",0x1af);
    local_50 = local_54;
    if (local_54 != (void *)0x0) {
      local_18 = newwins_window_init(local_54,param_1,0xe2,0x149,0xf6,0x15a,0);
    }
    else {
      local_18 = (int *)0x0;
    }
    g_tricord_btn_next_win = (undefined4)(local_18);
    local_4c = util_alloc_zeroed(0x38,"..\\objects\\tricord.cpp",0x1b0);
    local_48 = local_4c;
    if (local_4c != (void *)0x0) {
      local_14 = newwins_window_init(local_4c,param_1,0x14e,0x149,0x162,0x15a,0);
    }
    else {
      local_14 = (int *)0x0;
    }
    g_tricord_btn_close_win = (undefined4)(local_14);
    for (local_44 = 0; local_44 < 4; local_44 = local_44 + 1) {
      *(byte *)((int)(&g_tricord_button_a)[local_44] + 0x15) =
         *(byte *)((int)(&g_tricord_button_a)[local_44] + 0x15) | 0x30;
      *(byte *)((int)(&g_tricord_title_win)[local_44] + 0x15) =
         *(byte *)((int)(&g_tricord_title_win)[local_44] + 0x15) | 0x20;
    }
    local_40 = util_alloc_zeroed(0x38,"..\\objects\\tricord.cpp",0x1b8);
    local_3c = local_40;
    if (local_40 != (void *)0x0) {
      local_b0 = newwins_window_init(local_40,param_1,0x79,0x61,0x157,0x11f,0);
    }
    else {
      local_b0 = (int *)0x0;
    }
    g_tricord_log_window = (undefined4)(local_b0);
    *(byte *)((char *)local_b0 + 0x15) |= 0x20;
    local_ac[0] = 8;
    local_a0 = 0;
    local_9c = (code *)(tricord_4086b);
    newwins_add_item(g_tricord_log_window,local_ac);
  }
  return;
}

#define DAT_0021008c (*(int **)&DAT_0021008c)
/** A line of the tricorder log: what it is about and the computer record it opens. */
struct TricordEntry { int subject; int record; };
struct TricordEntryList { int count; TricordEntry entries[1]; };
#define g_tricord_entries ((TricordEntry *)&g_tricord_entry_first)
/** @brief Loads a reading's computer entry (computer_record_reading), refreshes the world's list and wraps the text.
 *  @see docs/engine/vm-functions.md
 *  @note [asm] DOS VA 0x4132a, 611 bytes. */
void tricord_4132a(int world_id, int entry_id)
{
  int idx;
  TricordEntryList *list;

  if (g_tricord_has_selection != 0) {
    sprite_free(g_tricord_has_selection, "..\\objects\\tricord.cpp", 0x1c3);
    g_tricord_has_selection = 0;
  }
  *(int *)&g_tricord_last_index = *(int *)&g_tricord_entry_count - 1;
  if (entry_id != -1) {
    entry_id += world_id * 10000;
    g_tricord_has_selection = (undefined4)(computer_record_reading(g_computer_screen, entry_id));
    list = (TricordEntryList *)tricord_41abc(g_computer_screen);
    g_tricord_entry_count = 0;
    for (idx = 0; idx < list->count; idx++) {
      if (list->entries[idx].record / 10000 == world_id) {
        g_tricord_entries[g_tricord_entry_count++] = list->entries[idx];
      }
    }
    g_tricord_scroll = -1;
    for (idx = 0; idx <= *(int *)&g_tricord_last_index; ++idx) {
      if (g_tricord_entries[idx].record == entry_id) {
        g_tricord_scroll = idx;
        break;
      }
    }
  }
  else {
    g_tricord_has_selection = (undefined4)(computer_record_reading(g_computer_screen, g_tricord_entries[g_tricord_scroll].record));
  }
  *(int *)&g_tricord_last_index = *(int *)&g_tricord_entry_count - 1;
  if (g_Doab_210088 != 0) {
    univrtns_5f262(g_Doab_210088);
    g_Doab_210088 = 0;
    DAT_0021008c = 0;
    g_tricord_visible_rows = ((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10) - 0x10) / 0x14 + 1;
  }
  if (g_tricord_has_selection != 0) {
    g_Doab_210088 = (Doab *)computer_wrap_tricorder_text(
        g_computer_screen, (const ComputerTextSource *)g_tricord_has_selection,
        (*(int *)(g_tricord_log_window + 0x1a) >> 16) - (*(int *)(g_tricord_log_window + 0x16) >> 16) - 8);
    DAT_0021008c = *(int **)((char *)g_tricord_has_selection + 0x10);
  }
  g_tricord_visible_rows = ((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10) - 0x10) / 0x14 + 1;
  if (DAT_0021008c != 0) {
    int *picture = DAT_0021008c;
    int height = *picture >> 0x10;
    g_tricord_visible_rows -= (height + 0x16) / 0x14;
  }
  regions_40180();
}

#undef DAT_0021008c

void tricord_4158d(int param_1,int param_2)

{
  int *piVar4;
  void *pvVar3;
  int iVar1;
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
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int *local_18;
  int local_14;
  
  pvVar3 = util_alloc_zeroed(0xb8,"..\\objects\\tricord.cpp",0x209);
  if (pvVar3 != (void *)0x0) {
    local_18 = sprite_init(pvVar3,"tricord.spr",1);
  }
  else {
    local_18 = (int *)0x0;
  }
  g_tricord_cursor = (undefined4)(local_18);
  pvVar3 = util_alloc_zeroed(0x10,"..\\objects\\tricord.cpp",0x20a);
  if (pvVar3 != (void *)0x0) {
    local_14 = resmgr_21aa9(pvVar3,"tricord.mrg");
  }
  else {
    local_14 = 0;
  }
  g_tricord_resource = local_14;
  adminmnu_set_layer(g_tricord_cursor,0xfffff830);
  g_tricord_active = 0;
  g_tricord_scroll = 0;
  tricord_40d2c(g_tricord_cursor);
  *(byte *)((char *)g_tricord_cursor + 0x15) |= 0x28;
  awayteam_save_draw_state();
  awayteam_select_font(2);
  awayteam_set_text_colors(0x92,0);
  piVar4 = (int *)tricord_41abc(g_computer_screen);
  g_tricord_entry_count = 0;
  for (local_3c = 0; iVar1 = g_tricord_entry_count, local_3c < *piVar4; local_3c++) {
    if ((short)((int)(piVar4[local_3c * 2 + 2]) / 10000) == param_1) {
      g_tricord_entry_count++;
      (&g_tricord_entry_first)[iVar1 * 2] = piVar4[local_3c * 2 + 1];
      (&g_tricord_entry_second)[iVar1 * 2] = piVar4[local_3c * 2 + 2];
    }
  }
  if (param_2 != 0x8000) {
    if (param_2 > 0) {
      local_44 = param_2;
    }
    else {
      local_44 = -param_2;
    }
    for (local_48 = 9; -1 < local_48; local_48--) {
      if (!!(computer_54cef(g_computer_screen,param_1 * 10000 + local_44 * 10 + local_48))) {
        tricord_4132a(param_1,local_44 * 10 + local_48);
      }
    }
  }
  else {
    tricord_4132a(param_1,0xffffffff);
  }
  if (-1 < param_2) {
    awaycurs_cursor_stack(1);
    newwins_run_window_events(g_tricord_cursor,1);
    awaycurs_cursor_stack(0);
  }
  for (local_3c = 0; local_3c < 5; ++local_3c) {
    if ((&g_tricord_button_a)[local_3c] != 0) {
      util_free((Menu *)newwins_button_destroy((&g_tricord_button_a)[local_3c],0));
    }
  }
  if (g_tricord_resource != 0) {
    util_free((Menu *)resmgr_free_entry_data(g_tricord_resource,0));
  }
  *(byte *)((char *)g_tricord_cursor + 0x15) &= 0xdf;
  if (g_tricord_cursor != 0) {
    util_free((Menu *)sprite_destroy(g_tricord_cursor,0));
  }
  if (g_Doab_210088 != (Doab *)0x0) {
    univrtns_5f262(g_Doab_210088);
  }
  g_Doab_210088 = (Doab *)0x0;
  if (g_tricord_has_selection != 0) {
    sprite_free(g_tricord_has_selection,"..\\objects\\tricord.cpp",0x241);
    g_tricord_has_selection = 0;
  }
  awayteam_restore_draw_state();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x41abc, 33 bytes. */
int tricord_41abc(int param_1)

{
  return param_1 + 0x22c;
}

/** @brief Static initializer constructing the tricorder phaser animation state.
 *  @note [asm] DOS VA 0x41ae0, 66 bytes. */
void tricord_41ae0(void)
{
  void *tmp_a;
  void *tmp_b;

  runtime_b58b5(&g_tricord_static_obj);
  tmp_a = phasanim_beam_ctor(&g_phasanim_state);
  tmp_b = tmp_a;
  g_tricord_cell_table = 1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x41b22, 49 bytes. */
undefined4 tricord_41b22(void)

{
  phasanim_draw_beam((PhaserBeam *)&g_phasanim_state, true);
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x41b53, 496 bytes. */
void tricord_41b53(undefined4 param_1,int *param_2,undefined4 param_3,int *param_4,int param_5)

{
  int iVar1;
  struct CellOffset { short x, y, frame; };   /* 12 to a person at DOS 0x159924 */
  undefined1 local_30 [4];
  undefined2 *local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  undefined4 local_14;
  
  local_2c = phasanim_42e6c(local_30);
  local_14 = 6;
  iVar1 = *param_2;
  if (iVar1 <= 0xf) {
    local_18 = sprite_get_scale(param_1);
    local_28 = phasanim_42ec0(param_1);
    local_24 = phasanim_42e9c(param_1);
    *param_4 = ((CellOffset (*)[12])(&g_tricord_cell_a + 2))[iVar1][param_5].frame;
    local_20 = ((CellOffset (*)[12])(&g_tricord_cell_a + 2))[iVar1][param_5].x;
    local_1c = ((CellOffset (*)[12])(&g_tricord_cell_a + 2))[iVar1][param_5].y;
    local_20 = (local_18 * local_20) >> 8;
    local_1c = (local_18 * local_1c) >> 8;
    local_28 = local_28 + local_20;
    local_24 = local_24 - local_1c;
  }
  else {
    if (((param_2[7] != -1) && (param_2[8] != -1))) {
      local_28 = param_2[7] + param_2[4];
      local_24 = param_2[8] + param_2[5];
    }
    else {
      if (param_2[0x3a] != 0) {
        local_28 = ((*(int *)(param_2[0x3a] + 0x22) >> 0x10) - (*(int *)(param_2[0x3a] + 0x1e) >> 0x10)) / 2 + (*(int *)(param_2[0x3a] + 0x1e) >> 0x10);
        local_24 = ((*(int *)(param_2[0x3a] + 0x24) >> 0x10) - (*(int *)(param_2[0x3a] + 0x20) >> 0x10)) / 2 + (*(int *)(param_2[0x3a] + 0x20) >> 0x10);
      }
      else {
        local_28 = param_2[4];
        local_24 = param_2[5] - (*(int *)((char *)param_2 + 0x3e) >> 0x10) / 2;
      }
    }
    *param_4 = local_14;
  }
  phasanim_42df4(param_3,(int)(short)local_28);
  phasanim_42dd8(param_3,(int)(short)local_24);
  return;
}
