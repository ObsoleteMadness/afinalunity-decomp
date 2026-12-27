/** @file tricord.cpp */


#include "colors.h"
#include "screen_point.h"
#include "codes.h"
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
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "awaycurs.h"
#include "converse.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "phasanim.h"
#include "regions.h"
#include "sounds.h"
#include "tricord.h"
#include "univrtns.h"
#include "util.h"
#include "string_casts.h"
#include "computer.h"
#include "phaser_beam.h"

/* Rectangles of the screen: left, top, right, bottom. */
#define DIGIT_WIDTH 8
#define PAGE_NUMBER 0x32, 0xa5, 0x46, 0xb6
#define PAGE_COUNT 0x32, 0x104, 0x46, 0x115
struct TricordPicture;
extern TricordPicture *g_tricord_picture;  /**< DOS 0x21008c */

/** Phaser/beam animation state block initialised by phasanim_load_impact_images at start-up. [inf] (DOS 0x2101c0) */

#include "bridge_sounds.h"
#define PAGE_BUTTONS 4
#define READINGS_PER_GROUP 10
#define FRAME_NO_CREW 6
#define FACINGS 12                       /**< frames of a walker's sprite with a phaser in the hand */
#define TRICORDER_ROW_HEIGHT 20          /**< a line of the tricorder's text */
/** How many lines fit in the tricorder's text window. */
#define TRICORDER_ROWS ((g_tricord_log_window->inner.bottom - g_tricord_log_window->inner.top - 16) / TRICORDER_ROW_HEIGHT + 1)
#define PICTURE_SPACE 22                 /**< room left around a picture, so the text below starts on a whole line */
#define READINGS_PER_WORLD 10000         /**< a reading is world * this + its number */

/* Places on the screen: left, top, right, bottom (or left, top). */
#define PAGE_UP_BUTTON 0x30, 0x76, 0x4a, 0x9c
#define PAGE_DOWN_BUTTON 0x30, 0xc0, 0x4a, 0xe6
#define READING_BACK_BUTTON 0xb3, 0x145, 0xd8, 0x160
#define READING_ON_BUTTON 0x103, 0x145, 0x128, 0x160
#define RESUME_BUTTON 0x100, 0x1b3, 0x178, 0x1dc
#define MODE_SWITCH 0x31, 0x12a, 0x48, 0x169     /**< A or B */
#define READING_NUMBER 0xe2, 0x149, 0xf6, 0x15a
#define READING_COUNT 0x14e, 0x149, 0x162, 0x15a
#define TEXT_WINDOW 0x79, 0x61, 0x157, 0x11f

/** Pictures of the tricorder's archive. */
enum TricorderPicture {
  PIC_MODE_OFF, PIC_MODE_ON, PIC_PAGE_UP_DISABLED, PIC_PAGE_UP, PIC_PAGE_UP_PRESSED,
  PIC_PAGE_DOWN_DISABLED, PIC_PAGE_DOWN, PIC_PAGE_DOWN_PRESSED, PIC_LOG_BACK_DISABLED, PIC_LOG_BACK,
  PIC_LOG_BACK_PRESSED, PIC_LOG_ON_DISABLED, PIC_LOG_ON, PIC_LOG_ON_PRESSED, PIC_RESUME,
  PIC_RESUME_PRESSED
};
#define TRICORD_BUTTONS 5               /**< buttons of the tricorder */


/** Computer (library) screen record; +0x20 holds the click sound sample. [inf] (DOS 0x2107d8) */
extern Computer *g_computer_screen;  /**< DOS 0x2107d8 */

/** Non-zero while the tricorder log screen is open. [inf] (DOS 0x21007c) */
extern int g_tricord_active;  /**< DOS 0x21007c */

/** Resource block of the tricorder screen (entry 1 of the archive). [inf] (DOS 0x21004c) */
extern MrgFile *g_tricord_resource;  /**< DOS 0x21004c */

/** Number of log rows visible in the window. [inf] (DOS 0x2101bc) */
extern int g_tricord_visible_rows;  /**< DOS 0x2101bc */

/** Log text window record. [inf] (DOS 0x210078) */
extern NewwinsWindow *g_tricord_log_window;  /**< DOS 0x210078 */

/** Log scroll offset. [inf] (DOS 0x2101b8) */
extern int g_tricord_scroll;  /**< DOS 0x2101b8 */

/** Index of the last log entry (count - 1). [inf] (DOS 0x2101b4) */
extern int g_tricord_last_index;  /**< DOS 0x2101b4 */

/** List of tricorder log entries. [inf] (DOS 0x2114f0) */
extern ListNode *g_replay_list;  /**< DOS 0x2114f0 */

/** Number of entries in the current log page. [inf] (DOS 0x210094) */
extern int g_tricord_entry_count;  /**< DOS 0x210094 */

/** First entry index of the current page. [inf] (DOS 0x210080) */
extern int g_tricord_page_top;  /**< DOS 0x210080 */

/** Item pointer at the top of the page. [inf] (DOS 0x210084) */
extern char **g_tricord_page_item;  /**< DOS 0x210084 */

/** Previous page-top index (change detection). [inf] (DOS 0x2101b0) */
extern int g_tricord_page_prev;  /**< DOS 0x2101b0 */

/** The four numbers under the log: the page and how many there are, the entry and how many there are. */
enum TricordNumber { TRICORD_PAGE, TRICORD_PAGES, TRICORD_ENTRY, TRICORD_ENTRIES };
extern NewwinsWindow *g_tricord_numbers[4];  /**< DOS 0x210068 */


enum TricordButton { TRICORD_PAGE_UP, TRICORD_PAGE_DOWN, TRICORD_LOG_BACK, TRICORD_LOG_ON, TRICORD_RESUME };
extern NewwinsButton *g_tricord_buttons[TRICORD_BUTTONS];  /**< DOS 0x210054 */


/** Non-zero when an entry is selected. [inf] (DOS 0x210090) */
extern ComputerDbEntry *g_tricord_reading;  /**< DOS 0x210090 */


/** Tricorder cursor/selection pointer. [inf] (DOS 0x210050) */
extern Sprite *g_tricord_cursor;  /**< DOS 0x210050 */




/** Field +4 of a tricorder cell (>>16 = Y). [inf] (DOS 0x159924) */
/** Where the phaser of a person ends in each picture of aiming it, from the feet up, and the picture. */
struct CellOffset { short x, y, frame; };
#define SHOOTERS 15
extern CellOffset g_phaser_muzzle_offsets[SHOOTERS][FACINGS];  /**< DOS 0x159924 */


/** @brief The A/B switch: readings or the conversation replay log ("No available conversations.")
 *  @see docs/engine/vm-functions.md
 *  @note DOS VA 0x4021c, 529 bytes. */
int tricord_mode_switch(NewwinsWindow *window,WinHandler *event)

{
  if (event->event == WIN_DRAW) {
    screen_draw_image(window->rect.left, window->rect.top,
                   g_tricord_active != 0 ? g_tricord_resource->entry(PIC_MODE_ON) : g_tricord_resource->entry(PIC_MODE_OFF));
  }
  else {
    sound_play(g_bridge_sounds[SOUND_CLICK],sound_get_volume());
    if (g_tricord_topics != 0x0) {
      univrtns_free_lines(g_tricord_topics);
    }
    g_tricord_topics = 0x0;
    g_tricord_picture = 0;
    g_tricord_visible_rows = TRICORDER_ROWS;
    g_tricord_active = g_tricord_active == 0;
    if (g_tricord_active != 0) {
      char * text;

      g_tricord_scroll = 0;
      g_tricord_last_index = lists_count(g_replay_list) + -1;
      text = converse_replay_text(g_tricord_scroll);
      if (text == 0x0) {
        g_tricord_last_index = 0;
        g_tricord_topics = (char **)mem_alloc(2 * sizeof(char *),"doab","..\\objects\\tricord.cpp",0x89);
        g_tricord_topics[0] = util_strdup("No available conversations.");
        g_tricord_topics[1] = 0;
      }
      else {
        g_tricord_topics = univrtns_wrap_text(text,8,(g_tricord_log_window->inner.right - g_tricord_log_window->inner.left) + -8);
        mem_free(text,"..\\objects\\tricord.cpp",0x8f);
      }
      regions_count_replay_pages();
    }
    else {
      g_tricord_scroll = 0;
      tricord_show_reading(-1,-1);
      g_tricord_last_index = g_tricord_entry_count + -1;
    }
    window->flags |= WIN_REDRAW;
  }
  return EVENT_PASS_ON;
}

/** @brief Tricorder button: shows the previous page of the list.
 *  @note DOS VA 0x4042d, 215 bytes. */
int tricord_page_up(void)

{
  int rows;

  rows = TRICORDER_ROWS;
  if (g_tricord_page_top >= 0) {
    char **item;
    int n;
    int pages;

    sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
    g_tricord_page_top--;
    item = g_tricord_topics;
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
    g_tricord_page_item = item;
    g_tricord_log_window->flags |= WIN_REDRAW;
  }
  else {
    g_tricord_page_top = 0;
  }
  return EVENT_PASS_ON;
}

/** @brief Tricorder button: shows the next page of the list.
 *  @note DOS VA 0x40504, 200 bytes. */
int tricord_page_down(void)

{
  int rows;

  rows = TRICORDER_ROWS;
  if (g_tricord_page_top == 0) {
    rows = g_tricord_visible_rows;
  }
  else {
    rows = TRICORDER_ROWS;
  }
  if (g_tricord_page_top != g_tricord_page_prev) {
    sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
    while (rows-- != 0) {
      g_tricord_page_item++;
    }
    g_tricord_page_top++;
    g_tricord_log_window->flags |= WIN_REDRAW;
  }
  return EVENT_PASS_ON;
}

/** Shows the log entry at the scroll position: a page of a replayed conversation, or a reading. */
#define SHOW_LOG_ENTRY() \
  if (g_tricord_active != 0) { \
    CLEAR_TOPICS(); \
    g_tricord_topics = univrtns_wrap_text(converse_replay_text(g_tricord_scroll),8,(g_tricord_log_window->inner.right - g_tricord_log_window->inner.left) + -8); \
    regions_count_replay_pages(); \
  } \
  else { \
    tricord_show_reading(g_tricord_entries[g_tricord_scroll].record / READINGS_PER_WORLD, g_tricord_entries[g_tricord_scroll].record % 10000); \
  }

/** Drops the text in the log window and shows as many rows as fit. */
#define CLEAR_TOPICS() \
  if (g_tricord_topics != 0x0) { \
    univrtns_free_lines(g_tricord_topics); \
    g_tricord_topics = 0x0; \
    g_tricord_picture = 0; \
    g_tricord_visible_rows = TRICORDER_ROWS; \
  }

/** A line of the tricorder log: what it is about and the computer record it opens (world * 10000 + number). */
struct TricordEntry { int subject; int record; };
extern TricordEntry g_tricord_entries[];  /**< DOS 0x210098: the entries of the log */

/** @brief Tricorder button: shows the previous log entry, a reading or a replayed conversation.
 *  @note DOS VA 0x405cc, 323 bytes. */
int tricord_log_prev(void)

{
  
  if (g_tricord_scroll == 0) {
    return EVENT_PASS_ON;
  }
  g_tricord_scroll--;
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  SHOW_LOG_ENTRY();
  g_tricord_log_window->flags |= WIN_REDRAW;
  return EVENT_PASS_ON;
}

/** @brief Tricorder button: shows the next log entry, a reading or a replayed conversation.
 *  @note DOS VA 0x4070f, 319 bytes. */
int tricord_log_next(void)

{
  
  if (g_tricord_scroll < g_tricord_last_index) {
    sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
    g_tricord_scroll++;
    SHOW_LOG_ENTRY();
    g_tricord_log_window->flags |= WIN_REDRAW;
  }
  return EVENT_PASS_ON;
}

/** Width and height at the start of a picture. */
struct TricordPicture { short width, height; };

/** @brief Button callback: ends the tricorder's window loop with result 0.
 *  @note DOS VA 0x4084e, 29 bytes. */
int tricord_result_close(void)

{
  return 0;
}

/** @brief Draws the visible page of the tricorder: picture, text lines, page numbers and the state of the arrow buttons. */
int tricord_draw_page(void)
{
  char **line;
  int y;
  int rows;
  int row;
  int half_width;

  cpputils_fill_rect(g_tricord_log_window->rect.left,g_tricord_log_window->rect.top,g_tricord_log_window->rect.right,g_tricord_log_window->rect.bottom,COLOR_BLACK);
  screen_mark_dirty(g_tricord_log_window->rect.left,g_tricord_log_window->rect.top,g_tricord_log_window->rect.right,g_tricord_log_window->rect.bottom);
  line = g_tricord_page_item;
  if (line == 0) {
    return EVENT_PASS_ON;
  }
  y = g_tricord_log_window->rect.top + 8;
  rows = TRICORDER_ROWS;
  if (g_tricord_picture != 0 && g_tricord_page_top == 0) {
    TricordPicture *picture;
    int width;
    int height;
    int x;

    picture = g_tricord_picture;
    width = picture->width;
    height = picture->height;
    x = (g_tricord_log_window->rect.left + g_tricord_log_window->rect.right - width) / 2;
    screen_draw_image(x,y - 2,g_tricord_picture);
    y += height + 6;
    rows = g_tricord_visible_rows;
  }
  else {
    rows = TRICORDER_ROWS;
  }
  for (row = 0; row < rows; ++row) {
    if (*line == 0) {
      break;
    }
    screen_draw_text(g_tricord_log_window->rect.left + 4,y,*line++);
    y += TRICORDER_ROW_HEIGHT;
  }
  {
  char text[12];
  sprintf(text,"%d",g_tricord_page_top + 1);
  screen_select_font(FONT_GREY);
  half_width = (g_tricord_numbers[TRICORD_PAGE]->rect.right - g_tricord_numbers[TRICORD_PAGE]->rect.left) / 2;
  screen_draw_text(g_tricord_numbers[TRICORD_PAGE]->rect.left + half_width - (strlen(text) * DIGIT_WIDTH) / 2,g_tricord_numbers[TRICORD_PAGE]->rect.top + 3,text);
  sprintf(text,"%d",g_tricord_page_prev + 1);
  screen_draw_text(half_width + g_tricord_numbers[TRICORD_PAGES]->rect.left - (strlen(text) * DIGIT_WIDTH) / 2,g_tricord_numbers[TRICORD_PAGES]->rect.top + 3,text);
  screen_mark_dirty(PAGE_NUMBER);
  screen_mark_dirty(PAGE_COUNT);
  if (g_tricord_page_top == 0) {
    DISABLE_BUTTON(g_tricord_buttons[TRICORD_PAGE_UP]);
  }
  else {
    ENABLE_BUTTON(g_tricord_buttons[TRICORD_PAGE_UP]);
  }
  if (g_tricord_page_top == g_tricord_page_prev) {
    DISABLE_BUTTON(g_tricord_buttons[TRICORD_PAGE_DOWN]);
  }
  else {
    ENABLE_BUTTON(g_tricord_buttons[TRICORD_PAGE_DOWN]);
  }
  sprintf(text,"%d",g_tricord_scroll + 1);
  screen_draw_text(g_tricord_numbers[TRICORD_ENTRY]->rect.left + half_width - (strlen(text) * DIGIT_WIDTH) / 2,g_tricord_numbers[TRICORD_ENTRY]->rect.top + 3,text);
  sprintf(text,"%d",g_tricord_last_index + 1);
  screen_draw_text(half_width + g_tricord_numbers[TRICORD_ENTRIES]->rect.left - (strlen(text) * DIGIT_WIDTH) / 2,g_tricord_numbers[TRICORD_ENTRIES]->rect.top + 3,text);
  screen_mark_dirty(g_tricord_numbers[TRICORD_ENTRY]->rect.left,g_tricord_numbers[TRICORD_ENTRY]->rect.top,g_tricord_numbers[TRICORD_ENTRY]->rect.right,g_tricord_numbers[TRICORD_ENTRY]->rect.bottom);
  screen_mark_dirty(g_tricord_numbers[TRICORD_ENTRIES]->rect.left,g_tricord_numbers[TRICORD_ENTRIES]->rect.top,g_tricord_numbers[TRICORD_ENTRIES]->rect.right,g_tricord_numbers[TRICORD_ENTRIES]->rect.bottom);
  if (g_tricord_scroll == 0) {
    DISABLE_BUTTON(g_tricord_buttons[TRICORD_LOG_BACK]);
  }
  else {
    ENABLE_BUTTON(g_tricord_buttons[TRICORD_LOG_BACK]);
  }
  if (g_tricord_scroll == g_tricord_last_index) {
    DISABLE_BUTTON(g_tricord_buttons[TRICORD_LOG_ON]);
  }
  else {
    ENABLE_BUTTON(g_tricord_buttons[TRICORD_LOG_ON]);
  }
  screen_select_font(FONT_BLUE);
  }
  return EVENT_PASS_ON;
}

/** @brief Creates the tricorder's buttons and windows. */
void tricord_create_controls(NewwinsWindow *parent)
{
  NewwinsWindow *title;

  g_tricord_buttons[TRICORD_PAGE_UP] = new ("..\\objects\\tricord.cpp",0x18a) NewwinsButton(parent,PAGE_UP_BUTTON,g_tricord_resource->entry(PIC_PAGE_UP),g_tricord_resource->entry(PIC_PAGE_UP_PRESSED),g_tricord_resource->entry(PIC_PAGE_UP_DISABLED),(void *)tricord_page_up);
  g_tricord_buttons[TRICORD_PAGE_DOWN] = new ("..\\objects\\tricord.cpp",0x190) NewwinsButton(parent,PAGE_DOWN_BUTTON,g_tricord_resource->entry(PIC_PAGE_DOWN),g_tricord_resource->entry(PIC_PAGE_DOWN_PRESSED),g_tricord_resource->entry(PIC_PAGE_DOWN_DISABLED),(void *)tricord_page_down);
  g_tricord_buttons[TRICORD_LOG_BACK] = new ("..\\objects\\tricord.cpp",0x196) NewwinsButton(parent,READING_BACK_BUTTON,g_tricord_resource->entry(PIC_LOG_BACK),g_tricord_resource->entry(PIC_LOG_BACK_PRESSED),g_tricord_resource->entry(PIC_LOG_BACK_DISABLED),(void *)tricord_log_prev);
  g_tricord_buttons[TRICORD_LOG_ON] = new ("..\\objects\\tricord.cpp",0x19c) NewwinsButton(parent,READING_ON_BUTTON,g_tricord_resource->entry(PIC_LOG_ON),g_tricord_resource->entry(PIC_LOG_ON_PRESSED),g_tricord_resource->entry(PIC_LOG_ON_DISABLED),(void *)tricord_log_next);
  g_tricord_buttons[TRICORD_RESUME] = new ("..\\objects\\tricord.cpp",0x1a2) NewwinsButton(parent,RESUME_BUTTON,g_tricord_resource->entry(PIC_RESUME),g_tricord_resource->entry(PIC_RESUME_PRESSED),0,(void *)tricord_result_close);
  WinHandler handler;
  title = new ("..\\objects\\tricord.cpp",0x1a9) NewwinsWindow(parent,MODE_SWITCH,0);
  ADD_HANDLER(title, handler, WIN_PRESS, 0, tricord_mode_switch);
  ADD_HANDLER(title, handler, WIN_DRAW, 0, tricord_mode_switch);
  g_tricord_numbers[TRICORD_PAGE] = new ("..\\objects\\tricord.cpp",0x1ad) NewwinsWindow(parent,PAGE_NUMBER,0);
  g_tricord_numbers[TRICORD_PAGES] = new ("..\\objects\\tricord.cpp",0x1ae) NewwinsWindow(parent,PAGE_COUNT,0);
  g_tricord_numbers[TRICORD_ENTRY] = new ("..\\objects\\tricord.cpp",0x1af) NewwinsWindow(parent,READING_NUMBER,0);
  g_tricord_numbers[TRICORD_ENTRIES] = new ("..\\objects\\tricord.cpp",0x1b0) NewwinsWindow(parent,READING_COUNT,0);
  for (int i = 0; i <= PAGE_BUTTONS - 1; ++i) {
    g_tricord_buttons[i]->flags |= WIN_DISABLED | WIN_OPAQUE;
    g_tricord_numbers[i]->flags |= WIN_OPAQUE;
  }
  g_tricord_log_window = new ("..\\objects\\tricord.cpp",0x1b8) NewwinsWindow(parent,TEXT_WINDOW,0);
  g_tricord_log_window->flags |= WIN_OPAQUE;
  ADD_HANDLER(g_tricord_log_window, handler, WIN_DRAW, 0, tricord_draw_page);
}

struct TricordEntryList { int count; TricordEntry entries[1]; };
/** @brief Loads a reading's computer entry (computer_record_reading), refreshes the world's list and wraps the text.
 *  @see docs/engine/vm-functions.md
 *  @note [asm] DOS VA 0x4132a, 611 bytes. */
void tricord_show_reading(int world_id, int entry_id)
{
  int idx;
  TricordEntryList *list;

  if (g_tricord_reading != 0) {
    mem_free(g_tricord_reading, "..\\objects\\tricord.cpp", 0x1c3);
    g_tricord_reading = 0;
  }
  g_tricord_last_index = g_tricord_entry_count - 1;
  if (entry_id != -1) {
    entry_id += world_id * READINGS_PER_WORLD;
    g_tricord_reading = (ComputerDbEntry *)g_computer_screen->record_reading(entry_id);
    list = (TricordEntryList *)g_computer_screen->reading_list();
    g_tricord_entry_count = 0;
    for (idx = 0; idx < list->count; idx++) {
      if (list->entries[idx].record / READINGS_PER_WORLD == world_id) {
        g_tricord_entries[g_tricord_entry_count++] = list->entries[idx];
      }
    }
    g_tricord_scroll = -1;
    for (idx = 0; idx <= *&g_tricord_last_index; ++idx) {
      if (g_tricord_entries[idx].record == entry_id) {
        g_tricord_scroll = idx;
        break;
      }
    }
  }
  else {
    g_tricord_reading = (ComputerDbEntry *)g_computer_screen->record_reading(g_tricord_entries[g_tricord_scroll].record);
  }
  g_tricord_last_index = g_tricord_entry_count - 1;
  if (g_tricord_topics != 0) {
    univrtns_free_lines(g_tricord_topics);
    g_tricord_topics = 0;
    g_tricord_picture = 0;
    g_tricord_visible_rows = TRICORDER_ROWS;
  }
  if (g_tricord_reading != 0) {
    g_tricord_topics = (char **)g_computer_screen->wrap_tricorder_text(g_tricord_reading,
        g_tricord_log_window->inner.right - g_tricord_log_window->inner.left - 8);
    g_tricord_picture = (TricordPicture *)g_tricord_reading->picture;
  }
  g_tricord_visible_rows = TRICORDER_ROWS;
  if (g_tricord_picture != 0) {
    TricordPicture *picture = g_tricord_picture;
    int height = picture->height;
    g_tricord_visible_rows -= (height + PICTURE_SPACE) / TRICORDER_ROW_HEIGHT;
  }
  regions_count_replay_pages();
}


/** @brief Opens the tricorder on a world's readings, runs it until it is closed, and frees it. */
void tricord_run(int world_id, int entry)
{
  int result;
  int i;
  g_tricord_cursor = new ("..\\objects\\tricord.cpp",0x209) Sprite("tricord.spr",1);
  g_tricord_resource = new ("..\\objects\\tricord.cpp",0x20a) MrgFile("tricord.mrg");
  g_tricord_cursor->set_layer(LAYER_CURSOR);
  g_tricord_active = 0;
  g_tricord_scroll = 0;
  tricord_create_controls(g_tricord_cursor);
  g_tricord_cursor->flags |= WIN_MODAL | WIN_OPAQUE;
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  screen_set_text_colors(COLOR_MINT,0);
  TricordEntryList *list = (TricordEntryList *)g_computer_screen->reading_list();
  int group;
  g_tricord_entry_count = 0;
  for (i = 0; i < list->count; i++) {
    if (list->entries[i].record / READINGS_PER_WORLD == world_id) {
      g_tricord_entries[g_tricord_entry_count++] = list->entries[i];
    }
  }
  if (entry != TRICORD_NO_ENTRY) {
    group = entry > 0 ? entry : -entry;
    for (int k = READINGS_PER_GROUP - 1; k >= 0; k--) {
      if (g_computer_screen->has_reading(world_id * READINGS_PER_WORLD + group * READINGS_PER_GROUP + k)) {
        tricord_show_reading(world_id,group * READINGS_PER_GROUP + k);
      }
    }
  }
  else {
    tricord_show_reading(world_id,-1);
  }
  if (entry >= 0) {
    awaycurs_cursor_stack(1);
    result = newwins_run_window_events(g_tricord_cursor,RUN_LOOP_RESTING);
    awaycurs_cursor_stack(0);
  }
  for (i = 0; i < TRICORD_BUTTONS; ++i) {
    delete g_tricord_buttons[i];
  }
  delete g_tricord_resource;
  g_tricord_cursor->flags &= ~WIN_OPAQUE;
  delete g_tricord_cursor;
  if (g_tricord_topics != 0) {
    univrtns_free_lines(g_tricord_topics);
  }
  g_tricord_topics = 0;
  if (g_tricord_reading != 0) {
    mem_free(g_tricord_reading,"..\\objects\\tricord.cpp",0x241);
    g_tricord_reading = 0;
  }
  screen_restore_text_state();
}

/** @brief Returns the address of the computer's list of entries (+0x22c).
 *  @note DOS VA 0x41abc, 33 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int *Computer::reading_list()

{
  return &this->reading_count;
}

/** The phaser beam of the away team.  The compiler constructs it before the program starts.
 *  @note [asm] DOS VA 0x41ae0, 66 bytes (the module's initialiser). */
PhaserBeam g_phaser_beam;        /**< DOS 0x2101c0 */

/** @brief Window callback: draws the phaser beam.
 *  @note DOS VA 0x41b22, 49 bytes. */
int tricord_draw_phaser_beam(void)

{
  g_phaser_beam.draw(true);
  return EVENT_PASS_ON;
}

/** @brief Works out where a phaser beam starts or ends on a person or an object, and which picture frame goes with it.
 *  @note DOS VA 0x41b53, 496 bytes. */
void tricord_phaser_origin(Sprite *sprite,Object *object,ScreenPoint *out_point,int *out_frame,int facing)

{
  int id;
  ScreenPoint point;   /* not used, but the original constructs it */
  int origin_x;
  int origin_y;
  int dx;
  int dy;
  int scale;
  int default_frame;
  
  default_frame = FRAME_NO_CREW;
  id = object->id;
  if (id <= CREW_ID_LIMIT - 1) {
    scale = sprite->get_scale();
    origin_x = sprite->get_sprite_x();
    origin_y = sprite->get_sprite_y();
    *out_frame = g_phaser_muzzle_offsets[id][facing].frame;
    dx = g_phaser_muzzle_offsets[id][facing].x;
    dy = g_phaser_muzzle_offsets[id][facing].y;
    dx = (scale * dx) >> 8;
    dy = (scale * dy) >> 8;
    origin_x = origin_x + dx;
    origin_y = origin_y - dy;
  }
  else {
    if ((object->universe.x != -1) && (object->universe.y != -1)) {
      origin_x = object->universe.x + object->x;
      origin_y = object->universe.y + object->y;
    }
    else {
      if (object->sprite != 0) {
        origin_x = (object->sprite->rect.right - object->sprite->rect.left) / 2 + object->sprite->rect.left;
        origin_y = (object->sprite->rect.bottom - object->sprite->rect.top) / 2 + object->sprite->rect.top;
      }
      else {
        origin_x = object->x;
        origin_y = object->y - object->height / 2;
      }
    }
    *out_frame = default_frame;
  }
  out_point->set_x(origin_x);
  out_point->set_y(origin_y);
  return;
}

/* ---- the globals that this module owns ---- */
/** Where the phaser's muzzle is in the picture of each shooter (Object::id), for 12 directions: x and y from the
 *  sprite's place, up being positive, at full size, then the frame of the aiming animation at which the shot goes off.  The columns are the
 *  directions of a clock face (WalkDirection); Object::fire_phaser uses seven of them (never 3, see original-bugs.md), and 1, 4, 8 and 11 repeat a neighbour [data]. */
CellOffset g_phaser_muzzle_offsets[SHOOTERS][FACINGS] = {
    /*  0 away         1 (as 2)       2 away right   3 right        4 (as 5)       5 near right
        6 to viewer    7 near left    8 (as 7)       9 left        10 away left   11 (as 10; from row 9 on as 0) */
    {{ 14, 138, 8}, { 36, 105, 8}, { 36, 105, 8}, { 50,  96, 7}, { 28,  97, 8}, { 28,  97, 8},   /* 0 Picard */
     {-21,  82, 8}, {-40,  94, 7}, {-40,  94, 7}, {-56, 101, 8}, {-15, 104, 8}, {-15, 104, 8}},
    {{ 14, 136, 6}, { 37, 127, 6}, { 37, 127, 6}, { 52, 118, 5}, { 25, 105, 5}, { 25, 105, 5},   /* 1 Riker */
     { -5, 107, 6}, {-43,  97, 6}, {-43,  97, 6}, {-79, 117, 6}, {-62, 115, 6}, {-62, 115, 6}},
    {{  7, 129, 7}, { 50, 110, 7}, { 50, 110, 7}, { 55, 110, 7}, { 48, 104, 7}, { 48, 104, 7},   /* 2 Data */
     {-12, 110, 7}, {-48, 100, 7}, {-48, 100, 7}, {-57, 105, 7}, {-40, 106, 7}, {-40, 106, 7}},
    {{  1, 113, 7}, { 38,  94, 7}, { 38,  94, 7}, { 47,  88, 7}, { 39,  77, 7}, { 39,  77, 7},   /* 3 Troi */
     {  1,  75, 6}, {-35,  77, 7}, {-35,  77, 7}, {-41,  91, 7}, {-32,  97, 7}, {-32,  97, 7}},
    {{  2, 154, 6}, { 42, 128, 6}, { 42, 128, 6}, { 61, 120, 6}, { 44, 104, 6}, { 44, 104, 6},   /* 4 Worf */
     {  6,  96, 5}, {-47, 102, 5}, {-47, 102, 5}, {-64, 110, 5}, {-39, 136, 5}, {-39, 136, 5}},
    {{  0, 135, 6}, { 37, 107, 6}, { 37, 107, 6}, { 55,  90, 6}, { 40,  97, 5}, { 40,  97, 5},   /* 5 Crusher */
     {  2, 107, 6}, {-38, 101, 6}, {-38, 101, 6}, {-66, 102, 5}, {-42, 109, 5}, {-42, 109, 5}},
    {{  8, 114, 7}, { 44, 100, 7}, { 44, 100, 7}, { 46,  68, 6}, { 47,  77, 6}, { 47,  77, 7},   /* 6 La Forge */
     { -7,  96, 7}, {-52,  68, 6}, {-52,  68, 6}, {-42,  76, 7}, {-30,  81, 7}, {-30,  81, 7}},
    {{ 23, 118, 6}, { 50, 117, 6}, { 50, 117, 6}, { 59,  95, 6}, { 43,  95, 6}, { 43,  95, 6},   /* 7 Carlstrom */
     {-11,  90, 6}, {-48, 102, 6}, {-48, 102, 6}, {-66,  98, 6}, {-46, 114, 6}, {-46, 114, 6}},
    {{  9, 113, 6}, { 37, 107, 6}, { 37, 107, 6}, { 50,  93, 6}, { 32,  88, 6}, { 32,  88, 6},   /* 8 Butler */
     { -7,  95, 6}, {-43,  89, 6}, {-43,  89, 6}, {-43,  96, 6}, {-29, 106, 6}, {-29, 106, 6}},
    {{ 11, 122, 7}, { 35, 128, 7}, { 35, 128, 7}, { 50, 117, 7}, { 23, 102, 7}, { 23, 102, 7},   /* 9 to 14: nobody of the crew, all the same */
     { -5, 107, 7}, {-39, 101, 7}, {-39, 101, 7}, {-64, 114, 7}, {-64, 114, 7}, { 11, 122, 7}},
    {{ 11, 122, 7}, { 35, 128, 7}, { 35, 128, 7}, { 50, 117, 7}, { 23, 102, 7}, { 23, 102, 7},   /* 10 */
     { -5, 107, 7}, {-39, 101, 7}, {-39, 101, 7}, {-64, 114, 7}, {-64, 114, 7}, { 11, 122, 7}},
    {{ 11, 122, 7}, { 35, 128, 7}, { 35, 128, 7}, { 50, 117, 7}, { 23, 102, 7}, { 23, 102, 7},   /* 11 */
     { -5, 107, 7}, {-39, 101, 7}, {-39, 101, 7}, {-64, 114, 7}, {-64, 114, 7}, { 11, 122, 7}},
    {{ 11, 122, 7}, { 35, 128, 7}, { 35, 128, 7}, { 50, 117, 7}, { 23, 102, 7}, { 23, 102, 7},   /* 12 */
     { -5, 107, 7}, {-39, 101, 7}, {-39, 101, 7}, {-64, 114, 7}, {-64, 114, 7}, { 11, 122, 7}},
    {{ 11, 122, 7}, { 35, 128, 7}, { 35, 128, 7}, { 50, 117, 7}, { 23, 102, 7}, { 23, 102, 7},   /* 13 */
     { -5, 107, 7}, {-39, 101, 7}, {-39, 101, 7}, {-64, 114, 7}, {-64, 114, 7}, { 11, 122, 7}},
    {{ 11, 122, 7}, { 35, 128, 7}, { 35, 128, 7}, { 50, 117, 7}, { 23, 102, 7}, { 23, 102, 7},   /* 14 */
     { -5, 107, 7}, {-39, 101, 7}, {-39, 101, 7}, {-64, 114, 7}, {-64, 114, 7}, { 11, 122, 7}},
};
MrgFile *g_tricord_resource;
Sprite *g_tricord_cursor;
NewwinsButton *g_tricord_buttons[TRICORD_BUTTONS];
NewwinsWindow *g_tricord_numbers[4];
NewwinsWindow *g_tricord_log_window;
int g_tricord_active;
int g_tricord_page_top;
char **g_tricord_page_item;
char **g_tricord_topics;
TricordPicture *g_tricord_picture;
ComputerDbEntry *g_tricord_reading;
int g_tricord_entry_count;
TricordEntry g_tricord_entries[35];
int g_tricord_page_prev;
int g_tricord_last_index;
int g_tricord_scroll;
int g_tricord_visible_rows;
