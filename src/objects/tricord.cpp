/** @file tricord.cpp */

#define NOPROTO_tricord_result_close
#define NOPROTO_tricord_draw_phaser_beam
#define NOPROTO_tricord_mode_switch
#define NOPROTO_tricord_page_up
#define NOPROTO_tricord_page_down
#define NOPROTO_tricord_log_prev
#define NOPROTO_tricord_log_next
#define NOPROTO_tricord_draw_page
#define NOPROTO_tricord_static_init
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_univrtns_cvt_string

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "newwins.h"
#include "resmgr.h"
#include "sprite.h"
#include "win_handler.h"
#include "protos_loose.h"
#include "draft_compat.h"
extern undefined4 g_tricord_picture;  /**< DOS 0x21008c */

/** Phaser/beam animation state block initialised by phasanim_load_impact_images at start-up. [inf] (DOS 0x2101c0) */
extern undefined1 g_phaser_beam;  /**< DOS 0x2101c0 */

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] (DOS 0x210924) */
extern undefined4 g_sound_click;  /**< DOS 0x210924 */

/** Value copied into the sub-record at +0xc. [inf] (DOS 0x21092c) */
extern undefined4 g_sound_button;  /**< DOS 0x21092c */

/** Computer (library) screen record; +0x20 holds the click sound sample. [inf] (DOS 0x2107d8) */
extern undefined4 g_computer_screen;  /**< DOS 0x2107d8 */

/** Non-zero while the tricorder log screen is open. [inf] (DOS 0x21007c) */
extern undefined4 g_tricord_active;  /**< DOS 0x21007c */

/** Resource block of the tricorder screen (resmgr_entry_ptr index 1). [inf] (DOS 0x21004c) */
extern undefined4 g_tricord_resource;  /**< DOS 0x21004c */

/** Number of log rows visible in the window. [inf] (DOS 0x2101bc) */
extern undefined4 g_tricord_visible_rows;  /**< DOS 0x2101bc */

/** Log text window record. [inf] (DOS 0x210078) */
extern undefined4 g_tricord_log_window;  /**< DOS 0x210078 */

/** Log scroll offset. [inf] (DOS 0x2101b8) */
extern undefined4 g_tricord_scroll;  /**< DOS 0x2101b8 */

/** Index of the last log entry (count - 1). [inf] (DOS 0x2101b4) */
extern undefined4 g_tricord_last_index;  /**< DOS 0x2101b4 */

/** List of tricorder log entries. [inf] (DOS 0x2114f0) */
extern undefined4 g_replay_list;  /**< DOS 0x2114f0 */

/** Number of entries in the current log page. [inf] (DOS 0x210094) */
extern undefined4 g_tricord_entry_count;  /**< DOS 0x210094 */

/** First entry index of the current page. [inf] (DOS 0x210080) */
extern undefined4 g_tricord_page_top;  /**< DOS 0x210080 */

/** Item pointer at the top of the page. [inf] (DOS 0x210084) */
extern undefined4 g_tricord_page_item;  /**< DOS 0x210084 */

/** Previous page-top index (change detection). [inf] (DOS 0x2101b0) */
extern undefined4 g_tricord_page_prev;  /**< DOS 0x2101b0 */

/** Title window of the tricorder screen. [inf] (DOS 0x210068) */
extern undefined4 g_tricord_title_win;  /**< DOS 0x210068 */

/** 'Previous' button window. [inf] (DOS 0x21006c) */
extern undefined4 g_tricord_btn_prev_win;  /**< DOS 0x21006c */

/** 'Next' button window. [inf] (DOS 0x210070) */
extern undefined4 g_tricord_btn_next_win;  /**< DOS 0x210070 */

/** 'Close' button window. [inf] (DOS 0x210074) */
extern undefined4 g_tricord_btn_close_win;  /**< DOS 0x210074 */

/** Button record A (flags +0x14 |= 0x1004). [inf] (DOS 0x210054) */
extern undefined4 g_tricord_page_up_button;  /**< DOS 0x210054 */

/** Button record B. [inf] (DOS 0x210058) */
extern undefined4 g_tricord_page_down_button;  /**< DOS 0x210058 */

/** Button record C. [inf] (DOS 0x21005c) */
extern undefined4 g_tricord_log_prev_button;  /**< DOS 0x21005c */

/** Button record D. [inf] (DOS 0x210060) */
extern undefined4 g_tricord_log_next_button;  /**< DOS 0x210060 */

/** Display mode byte of the tricorder screen. [inf] (DOS 0x210064) */
extern undefined4 g_tricord_mode_byte;  /**< DOS 0x210064 */

/** Non-zero when an entry is selected. [inf] (DOS 0x210090) */
extern undefined4 g_tricord_has_selection;  /**< DOS 0x210090 */

/** Entry pair table (stride 8), first field. [inf] (DOS 0x210098) */
extern undefined4 g_tricord_entry_first;  /**< DOS 0x210098 */

/** Entry pair table (stride 8), second field. [inf] (DOS 0x21009c) */
extern undefined4 g_tricord_entry_second;  /**< DOS 0x21009c */

/** Tricorder cursor/selection pointer. [inf] (DOS 0x210050) */
extern undefined4 g_tricord_cursor;  /**< DOS 0x210050 */

/** Global object constructed by tricord_static_init (static init). [inf] (DOS 0x159918) */
extern undefined1 g_tricord_static_obj;  /**< DOS 0x159918 */

/** Table of 6-byte cells (0x48 per row); first word doubles as an init stage. [inf] (DOS 0x159920) */
extern undefined4 g_tricord_cell_table;  /**< DOS 0x159920 */

/** Field +2 of a tricorder cell (>>16 = X). [inf] (DOS 0x159922) */
extern undefined1 g_tricord_cell_a;  /**< DOS 0x159922 */

/** Field +4 of a tricorder cell (>>16 = Y). [inf] (DOS 0x159924) */
extern undefined1 g_tricord_cell_b;  /**< DOS 0x159924 */

/** Field +6 of a tricorder cell (>>16 = Z). [inf] (DOS 0x159926) */
extern undefined1 g_tricord_cell_c;  /**< DOS 0x159926 */
undefined4 tricord_result_close(void);
undefined4 tricord_draw_phaser_beam(void);

int crt_sprintf(...);
int crt_wcpp_2_mod_register(...);
int resmgr_entry_ptr(int res, short idx);
void *univrtns_cvt_string(char *str, char font, short width);
undefined4 tricord_mode_switch(int param_1,char *param_2);
undefined4 tricord_page_up(void);
undefined4 tricord_page_down(void);
undefined4 tricord_log_prev(void);
undefined4 tricord_log_next(void);
undefined4 tricord_draw_page(void);
void tricord_static_init(void);

/** @brief The A/B switch: readings or the conversation replay log ("No available conversations.")
 *  @see docs/engine/vm-functions.md
 *  @note DOS VA 0x4021c, 529 bytes. */
undefined4 tricord_mode_switch(int param_1,char *param_2)

{
  if (*param_2 == '\b') {
    screen_draw_image(*(int *)(param_1 + 0x1e) >> 0x10, *(int *)(param_1 + 0x20) >> 0x10,
                   g_tricord_active != 0 ? resmgr_entry_ptr(g_tricord_resource, 1) : resmgr_entry_ptr(g_tricord_resource, 0));
  }
  else {
    sound_play(g_sound_click,sound_get_volume());
    if (g_tricord_topics != (Doab *)0x0) {
      univrtns_free_lines(g_tricord_topics);
    }
    g_tricord_topics = (Doab *)0x0;
    g_tricord_picture = 0;
    g_tricord_visible_rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
    g_tricord_active = (g_tricord_active == 0);
    if (g_tricord_active != 0) {
      char * local_20;

      g_tricord_scroll = 0;
      g_tricord_last_index = lists_count(g_replay_list) + -1;
      local_20 = (char *)converse_run_chorus(g_tricord_scroll);
      if (local_20 == (char *)0x0) {
        g_tricord_last_index = 0;
        g_tricord_topics = (Doab *)(mem_alloc(8,"doab","..\\objects\\tricord.cpp",0x89));
        g_tricord_topics->field0_0x0 = (int)util_strdup("No available conversations.");
        *(undefined4 *)&g_tricord_topics->field_0x4 = 0;
      }
      else {
        g_tricord_topics = (Doab *)univrtns_cvt_string(local_20,8,(*(short *)(g_tricord_log_window + 0x1c) - *(short *)(g_tricord_log_window + 0x18)) + -8);
        mem_free(local_20,"..\\objects\\tricord.cpp",0x8f);
      }
      regions_count_replay_pages();
    }
    else {
      g_tricord_scroll = 0;
      tricord_show_reading(0xffffffff,0xffffffff);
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

    sound_play(g_sound_button,sound_get_volume());
    g_tricord_page_top--;
    item = (int *)g_tricord_topics;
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
    sound_play(g_sound_button,sound_get_volume());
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
  sound_play(g_sound_button,sound_get_volume());
  if (g_tricord_active != 0) {
    if (g_tricord_topics != (Doab *)0x0) {
      univrtns_free_lines(g_tricord_topics);
      g_tricord_topics = (Doab *)0x0;
      g_tricord_picture = 0;
      g_tricord_visible_rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
    }
    g_tricord_topics = (Doab *)univrtns_cvt_string((char *)converse_run_chorus(g_tricord_scroll),8,((*(short *)(g_tricord_log_window + 0x1c) - *(short *)(g_tricord_log_window + 0x18)) + -8));
    regions_count_replay_pages();
  }
  else {
    tricord_show_reading(g_tricord_log[g_tricord_scroll].code / 10000, g_tricord_log[g_tricord_scroll].code % 10000);
  }
  *(byte *)(g_tricord_log_window + 0x14) |= 4;
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x4070f, 319 bytes. */
undefined4 tricord_log_next(void)

{
  
  if ((int)g_tricord_scroll < (int)g_tricord_last_index) {
    sound_play(g_sound_button,sound_get_volume());
    g_tricord_scroll++;
    if (g_tricord_active != 0) {
      if (g_tricord_topics != (Doab *)0x0) {
        univrtns_free_lines(g_tricord_topics);
        g_tricord_topics = (Doab *)0x0;
        g_tricord_picture = 0;
        g_tricord_visible_rows = (((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10)) + -0x10) / 0x14 + 1;
      }
      g_tricord_topics = (Doab *)univrtns_cvt_string((char *)converse_run_chorus(g_tricord_scroll),8,((*(short *)(g_tricord_log_window + 0x1c) - *(short *)(g_tricord_log_window + 0x18)) + -8));
      regions_count_replay_pages();
    }
    else {
      tricord_show_reading(g_tricord_log[g_tricord_scroll].code / 10000, g_tricord_log[g_tricord_scroll].code % 10000);
    }
    *(byte *)(g_tricord_log_window + 0x14) |= 4;
  }
  return 0xffffffff;
}

/** Width and height at the start of a picture. */
struct TricordPicture { short width, height; };

/** @brief Button callback: ends the tricorder's window loop with result 0.
 *  @note DOS VA 0x4084e, 29 bytes. */
undefined4 tricord_result_close(void)

{
  return 0;
}

/** @brief Draws the visible page of the tricorder: picture, text lines, page numbers and the state of the arrow buttons. */
undefined4 tricord_draw_page(void)
{
  char **line;
  int y;
  int rows;
  int row;
  int half_width;

  cpputils_fill_rect((*(NewwinsWindow **)&g_tricord_log_window)->rect.left,(*(NewwinsWindow **)&g_tricord_log_window)->rect.top,(*(NewwinsWindow **)&g_tricord_log_window)->rect.right,(*(NewwinsWindow **)&g_tricord_log_window)->rect.bottom,0x80);
  screen_mark_dirty((*(NewwinsWindow **)&g_tricord_log_window)->rect.left,(*(NewwinsWindow **)&g_tricord_log_window)->rect.top,(*(NewwinsWindow **)&g_tricord_log_window)->rect.right,(*(NewwinsWindow **)&g_tricord_log_window)->rect.bottom);
  line = (char **)g_tricord_page_item;
  if (line == 0) {
    return -1;
  }
  y = (*(NewwinsWindow **)&g_tricord_log_window)->rect.top + 8;
  rows = ((*(NewwinsWindow **)&g_tricord_log_window)->inner.bottom - (*(NewwinsWindow **)&g_tricord_log_window)->inner.top - 0x10) / 0x14 + 1;
  if ((*(int **)&g_tricord_picture) != 0 && g_tricord_page_top == 0) {
    TricordPicture *picture;
    int width;
    int height;
    int x;

    picture = (TricordPicture *)(*(int **)&g_tricord_picture);
    width = picture->width;
    height = picture->height;
    x = ((*(NewwinsWindow **)&g_tricord_log_window)->rect.left + (*(NewwinsWindow **)&g_tricord_log_window)->rect.right - width) / 2;
    screen_draw_image(x,y - 2,(*(int **)&g_tricord_picture));
    y += height + 6;
    rows = *(int *)&g_tricord_visible_rows;
  }
  else {
    rows = ((*(NewwinsWindow **)&g_tricord_log_window)->inner.bottom - (*(NewwinsWindow **)&g_tricord_log_window)->inner.top - 0x10) / 0x14 + 1;
  }
  for (row = 0; row < rows; ++row) {
    if (*line == 0) {
      break;
    }
    screen_draw_text((*(NewwinsWindow **)&g_tricord_log_window)->rect.left + 4,y,*line++);
    y += 0x14;
  }
  {
  char text[12];
  crt_sprintf(text,"%d",g_tricord_page_top + 1);
  screen_select_font(3);
  half_width = ((*(NewwinsWindow **)&g_tricord_title_win)->rect.right - (*(NewwinsWindow **)&g_tricord_title_win)->rect.left) / 2;
  screen_draw_text((*(NewwinsWindow **)&g_tricord_title_win)->rect.left + half_width - (strlen(text) * 8) / 2,(*(NewwinsWindow **)&g_tricord_title_win)->rect.top + 3,text);
  crt_sprintf(text,"%d",g_tricord_page_prev + 1);
  screen_draw_text(half_width + (*(NewwinsWindow **)&g_tricord_btn_prev_win)->rect.left - (strlen(text) * 8) / 2,(*(NewwinsWindow **)&g_tricord_btn_prev_win)->rect.top + 3,text);
  screen_mark_dirty(0x32,0xa5,0x46,0xb6);
  screen_mark_dirty(0x32,0x104,0x46,0x115);
  if (g_tricord_page_top == 0) {
    (*(NewwinsWindow **)&g_tricord_page_up_button)->flags |= 0x1004;
  }
  else {
    (*(NewwinsWindow **)&g_tricord_page_up_button)->flags &= ~0x1000;
    (*(NewwinsWindow **)&g_tricord_page_up_button)->flags |= 4;
  }
  if (g_tricord_page_top == g_tricord_page_prev) {
    (*(NewwinsWindow **)&g_tricord_page_down_button)->flags |= 0x1004;
  }
  else {
    (*(NewwinsWindow **)&g_tricord_page_down_button)->flags &= ~0x1000;
    (*(NewwinsWindow **)&g_tricord_page_down_button)->flags |= 4;
  }
  crt_sprintf(text,"%d",g_tricord_scroll + 1);
  screen_draw_text((*(NewwinsWindow **)&g_tricord_btn_next_win)->rect.left + half_width - (strlen(text) * 8) / 2,(*(NewwinsWindow **)&g_tricord_btn_next_win)->rect.top + 3,text);
  crt_sprintf(text,"%d",g_tricord_last_index + 1);
  screen_draw_text(half_width + (*(NewwinsWindow **)&g_tricord_btn_close_win)->rect.left - (strlen(text) * 8) / 2,(*(NewwinsWindow **)&g_tricord_btn_close_win)->rect.top + 3,text);
  screen_mark_dirty((*(NewwinsWindow **)&g_tricord_btn_next_win)->rect.left,(*(NewwinsWindow **)&g_tricord_btn_next_win)->rect.top,(*(NewwinsWindow **)&g_tricord_btn_next_win)->rect.right,(*(NewwinsWindow **)&g_tricord_btn_next_win)->rect.bottom);
  screen_mark_dirty((*(NewwinsWindow **)&g_tricord_btn_close_win)->rect.left,(*(NewwinsWindow **)&g_tricord_btn_close_win)->rect.top,(*(NewwinsWindow **)&g_tricord_btn_close_win)->rect.right,(*(NewwinsWindow **)&g_tricord_btn_close_win)->rect.bottom);
  if (g_tricord_scroll == 0) {
    (*(NewwinsWindow **)&g_tricord_log_prev_button)->flags |= 0x1004;
  }
  else {
    (*(NewwinsWindow **)&g_tricord_log_prev_button)->flags &= ~0x1000;
    (*(NewwinsWindow **)&g_tricord_log_prev_button)->flags |= 4;
  }
  if (g_tricord_scroll == g_tricord_last_index) {
    (*(NewwinsWindow **)&g_tricord_log_next_button)->flags |= 0x1004;
  }
  else {
    (*(NewwinsWindow **)&g_tricord_log_next_button)->flags &= ~0x1000;
    (*(NewwinsWindow **)&g_tricord_log_next_button)->flags |= 4;
  }
  screen_select_font(2);
  }
  return -1;
}

/** @brief Creates the tricorder's buttons and windows. */
void tricord_create_controls(undefined4 parent)
{
  NewwinsWindow *title;

  *(NewwinsButton **)&g_tricord_page_up_button = new ("..\\objects\\tricord.cpp",0x18a) NewwinsButton((void *)parent,0x30,0x76,0x4a,0x9c,resmgr_entry_ptr(g_tricord_resource,3),resmgr_entry_ptr(g_tricord_resource,4),resmgr_entry_ptr(g_tricord_resource,2),(void *)tricord_page_up);
  *(NewwinsButton **)&g_tricord_page_down_button = new ("..\\objects\\tricord.cpp",0x190) NewwinsButton((void *)parent,0x30,0xc0,0x4a,0xe6,resmgr_entry_ptr(g_tricord_resource,6),resmgr_entry_ptr(g_tricord_resource,7),resmgr_entry_ptr(g_tricord_resource,5),(void *)tricord_page_down);
  *(NewwinsButton **)&g_tricord_log_prev_button = new ("..\\objects\\tricord.cpp",0x196) NewwinsButton((void *)parent,0xb3,0x145,0xd8,0x160,resmgr_entry_ptr(g_tricord_resource,9),resmgr_entry_ptr(g_tricord_resource,10),resmgr_entry_ptr(g_tricord_resource,8),(void *)tricord_log_prev);
  *(NewwinsButton **)&g_tricord_log_next_button = new ("..\\objects\\tricord.cpp",0x19c) NewwinsButton((void *)parent,0x103,0x145,0x128,0x160,resmgr_entry_ptr(g_tricord_resource,12),resmgr_entry_ptr(g_tricord_resource,13),resmgr_entry_ptr(g_tricord_resource,11),(void *)tricord_log_next);
  *(NewwinsButton **)&g_tricord_mode_byte = new ("..\\objects\\tricord.cpp",0x1a2) NewwinsButton((void *)parent,0x100,0x1b3,0x178,0x1dc,resmgr_entry_ptr(g_tricord_resource,14),resmgr_entry_ptr(g_tricord_resource,15),0,(void *)tricord_result_close);
  WinHandler handler;
  title = new ("..\\objects\\tricord.cpp",0x1a9) NewwinsWindow((void *)parent,0x31,0x12a,0x48,0x169,0);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)tricord_mode_switch;
  newwins_add_item(title,&handler);
  handler.event = WIN_DRAW;
  handler.arg = 0;
  handler.callback = (void *)tricord_mode_switch;
  newwins_add_item(title,&handler);
  *(NewwinsWindow **)&g_tricord_title_win = new ("..\\objects\\tricord.cpp",0x1ad) NewwinsWindow((void *)parent,0x32,0xa5,0x46,0xb6,0);
  *(NewwinsWindow **)&g_tricord_btn_prev_win = new ("..\\objects\\tricord.cpp",0x1ae) NewwinsWindow((void *)parent,0x32,0x104,0x46,0x115,0);
  *(NewwinsWindow **)&g_tricord_btn_next_win = new ("..\\objects\\tricord.cpp",0x1af) NewwinsWindow((void *)parent,0xe2,0x149,0xf6,0x15a,0);
  *(NewwinsWindow **)&g_tricord_btn_close_win = new ("..\\objects\\tricord.cpp",0x1b0) NewwinsWindow((void *)parent,0x14e,0x149,0x162,0x15a,0);
  for (int i = 0; i <= 3; ++i) {
    (*(NewwinsWindow **)&(&g_tricord_page_up_button)[i])->flags |= 0x3000;
    (*(NewwinsWindow **)&(&g_tricord_title_win)[i])->flags |= 0x2000;
  }
  *(NewwinsWindow **)&g_tricord_log_window = new ("..\\objects\\tricord.cpp",0x1b8) NewwinsWindow((void *)parent,0x79,0x61,0x157,0x11f,0);
  (*(NewwinsWindow **)&g_tricord_log_window)->flags |= 0x2000;
  handler.event = WIN_DRAW;
  handler.arg = 0;
  handler.callback = (void *)tricord_draw_page;
  newwins_add_item(g_tricord_log_window,&handler);
}

/** A line of the tricorder log: what it is about and the computer record it opens. */
struct TricordEntry { int subject; int record; };
struct TricordEntryList { int count; TricordEntry entries[1]; };
#define g_tricord_entries ((TricordEntry *)&g_tricord_entry_first)
/** @brief Loads a reading's computer entry (computer_record_reading), refreshes the world's list and wraps the text.
 *  @see docs/engine/vm-functions.md
 *  @note [asm] DOS VA 0x4132a, 611 bytes. */
void tricord_show_reading(int world_id, int entry_id)
{
  int idx;
  TricordEntryList *list;

  if (g_tricord_has_selection != 0) {
    mem_free(g_tricord_has_selection, "..\\objects\\tricord.cpp", 0x1c3);
    g_tricord_has_selection = 0;
  }
  *(int *)&g_tricord_last_index = *(int *)&g_tricord_entry_count - 1;
  if (entry_id != -1) {
    entry_id += world_id * 10000;
    g_tricord_has_selection = (undefined4)(computer_record_reading(g_computer_screen, entry_id));
    list = (TricordEntryList *)computer_entry_list(g_computer_screen);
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
  if (g_tricord_topics != 0) {
    univrtns_free_lines(g_tricord_topics);
    g_tricord_topics = 0;
    (*(int **)&g_tricord_picture) = 0;
    g_tricord_visible_rows = ((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10) - 0x10) / 0x14 + 1;
  }
  if (g_tricord_has_selection != 0) {
    g_tricord_topics = (Doab *)computer_wrap_tricorder_text(
        g_computer_screen, (const ComputerTextSource *)g_tricord_has_selection,
        (*(int *)(g_tricord_log_window + 0x1a) >> 16) - (*(int *)(g_tricord_log_window + 0x16) >> 16) - 8);
    (*(int **)&g_tricord_picture) = *(int **)((char *)g_tricord_has_selection + 0x10);
  }
  g_tricord_visible_rows = ((*(int *)(g_tricord_log_window + 0x1c) >> 0x10) - (*(int *)(g_tricord_log_window + 0x18) >> 0x10) - 0x10) / 0x14 + 1;
  if ((*(int **)&g_tricord_picture) != 0) {
    int *picture = (*(int **)&g_tricord_picture);
    int height = *picture >> 0x10;
    g_tricord_visible_rows -= (height + 0x16) / 0x14;
  }
  regions_count_replay_pages();
}


/** @brief Opens the tricorder on a world's readings, runs it until it is closed, and frees it. */
void tricord_run(int world_id, int entry)
{
  int result;
  int i;
  *(Sprite **)&g_tricord_cursor = new ("..\\objects\\tricord.cpp",0x209) Sprite("tricord.spr",1);
  *(MrgFile **)&g_tricord_resource = new ("..\\objects\\tricord.cpp",0x20a) MrgFile("tricord.mrg");
  adminmnu_set_layer(g_tricord_cursor,-2000);
  g_tricord_active = 0;
  g_tricord_scroll = 0;
  tricord_create_controls(g_tricord_cursor);
  (*(NewwinsWindow **)&g_tricord_cursor)->flags |= 0x2800;
  screen_save_text_state();
  screen_select_font(2);
  screen_set_text_colors(0x92,0);
  TricordEntryList *list = (TricordEntryList *)computer_entry_list(g_computer_screen);
  int group;
  g_tricord_entry_count = 0;
  for (i = 0; i < list->count; i++) {
    if (list->entries[i].record / 10000 == world_id) {
      g_tricord_entries[g_tricord_entry_count++] = list->entries[i];
    }
  }
  if (entry != 0x8000) {
    group = entry > 0 ? entry : -entry;
    for (int k = 9; k >= 0; k--) {
      if (computer_has_reading(g_computer_screen,world_id * 10000 + group * 10 + k)) {
        tricord_show_reading(world_id,group * 10 + k);
      }
    }
  }
  else {
    tricord_show_reading(world_id,-1);
  }
  if (entry >= 0) {
    awaycurs_cursor_stack(1);
    result = newwins_run_window_events(g_tricord_cursor,1);
    awaycurs_cursor_stack(0);
  }
  for (i = 0; i < 5; ++i) {
    delete (*(NewwinsButton **)&(&g_tricord_page_up_button)[i]);
  }
  delete *(MrgFile **)&g_tricord_resource;
  (*(NewwinsWindow **)&g_tricord_cursor)->flags &= ~0x2000;
  delete *(Sprite **)&g_tricord_cursor;
  if (g_tricord_topics != 0) {
    univrtns_free_lines(g_tricord_topics);
  }
  g_tricord_topics = 0;
  if (g_tricord_has_selection != 0) {
    mem_free(g_tricord_has_selection,"..\\objects\\tricord.cpp",0x241);
    g_tricord_has_selection = 0;
  }
  screen_restore_text_state();
}

/** @brief Returns the address of the computer's list of entries (+0x22c).
 *  @note DOS VA 0x41abc, 33 bytes. */
int computer_entry_list(int param_1)

{
  return param_1 + 0x22c;
}

/** @brief Static initializer constructing the tricorder phaser animation state.
 *  @note [asm] DOS VA 0x41ae0, 66 bytes. */
void tricord_static_init(void)
{
  void *tmp_a;
  void *tmp_b;

  crt_wcpp_2_mod_register(&g_tricord_static_obj);
  tmp_a = phasanim_beam_ctor(&g_phaser_beam);
  tmp_b = tmp_a;
  g_tricord_cell_table = 1;
}

/** @brief Window callback: draws the phaser beam.
 *  @note DOS VA 0x41b22, 49 bytes. */
undefined4 tricord_draw_phaser_beam(void)

{
  phasanim_draw_beam((PhaserBeam *)&g_phaser_beam, true);
  return 0xffffffff;
}

/** @brief Works out where a phaser beam starts or ends on a person or an object, and which picture frame goes with it.
 *  @note DOS VA 0x41b53, 496 bytes. */
void tricord_phaser_origin(undefined4 param_1,int *param_2,undefined4 param_3,int *param_4,int param_5)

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
  
  local_2c = screen_point_init(local_30);
  local_14 = 6;
  iVar1 = *param_2;
  if (iVar1 <= 0xf) {
    local_18 = sprite_get_scale(param_1);
    local_28 = sprite_get_x(param_1);
    local_24 = sprite_get_y(param_1);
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
  screen_point_set_x(param_3,(int)(short)local_28);
  screen_point_set_y(param_3,(int)(short)local_24);
  return;
}
