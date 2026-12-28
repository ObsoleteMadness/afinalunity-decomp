/** @file computer.cpp */


#include <stdio.h>
#include "exit_codes.h"
#include "colors.h"
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "course_place.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "astgrid.h"
#include "astro.h"
#include "awayteam.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "damage.h"
#include "diff.h"
#include "fvfaudio.h"
#include "lowlevel.h"
#include "sounds.h"
#include "sttng.h"
#include "util.h"
#include "string_casts.h"
#include "computer.h"
#include "newwins.h"
#include "win_handler.h"
#include "resmgr.h"
#define LIST_ROWS 15                    /**< entries of the list that fit on the screen */
#define READING_COUNT 35                /**< entries that can be read before the game shows them (ComputerReading) */
#define PAGE_BOTTOM 0x156
#define LINE_LETTERS 53                 /**< a line of text breaks after so many letters */
#define MOST_LINES 1024

/* Rectangles of the screen: left, top, right, bottom. */
#define SEARCH_LINE 0xe, 0x2e, 0xa7, 0x34   /**< the strip above the list of the entries */
#define ENTRY_PAGE 0xc4, 0x37, 0x27f, 0x164   /**< the text and pictures of the entry */
/** Fills in a row of the database list. */
#define SET_ROW(row, db_entry, children, shown, child_row) \
  this->rows[row].entry = db_entry; \
  this->rows[row].has_children = children; \
  this->rows[row].visible = shown; \
  this->rows[row].is_child = child_row

extern char *g_voice_computer_access;  /**< DOS 0x15a42c */
extern char *g_voice_computer_ready;  /**< DOS 0x15a430 */
extern char *g_voice_computer_impaired;  /**< DOS 0x15a434 */
extern char *g_voice_computer_offline;  /**< DOS 0x15a438 */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
#include "sprite_table.h"

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

#include "bridge_sounds.h"
#define GREETING_PAUSE 60                /**< timer ticks between the computer's two sentences */
#define COMPUTER_LOOP 0x19740            /**< where its ambience starts again, in samples */
#define TEXT_ROWS 16                     /**< lines of text on the screen */
#define TEXT_ROW_HEIGHT 17
/** Pictures of the computer screen (Computer::bitmaps). */
enum ComputerPicture {
  PIC_ROW_UNMARKED, PIC_ROW_MARKED, PIC_UP, PIC_UP_PRESSED,
  PIC_DOWN, PIC_DOWN_PRESSED, PIC_BRIDGE, PIC_BRIDGE_PRESSED,
  PIC_ASTROGATION, PIC_ASTROGATION_PRESSED, PIC_TACTICAL, PIC_TACTICAL_PRESSED,
  PIC_UP_DISABLED, PIC_DOWN_DISABLED
};
#define LIST_ROW_HEIGHT 23
#define LIST_TOP 0x37

/* Places on the screen: left, top, right, bottom (or left, top). */
#define LIST_UP_BUTTON 0x3d, 0x19c, 0x76, 0x1b8
#define LIST_DOWN_BUTTON 0x3d, 0x1b8, 0x76, 0x1d4
#define TEXT_UP_BUTTON 0xd9, 0x19c, 0x112, 0x1b8
#define TEXT_DOWN_BUTTON 0xd9, 0x1b8, 0x112, 0x1d4
#define BRIDGE_BUTTON 0x1ea, 0x172, 0x25a, 0x190
#define ASTROGATION_BUTTON 0x1ea, 0x192, 0x25a, 0x1b0
#define TACTICAL_BUTTON 0x1ea, 0x1b2, 0x25a, 0x1d0
#define LIST_AREA 0xf, 0x37, 0xa7, 0x18e
#define TEXT_AREA 0xc0, 0x37, 0x280, 0x166
#define LIST_ROWS 15                    /**< rows of the topic list */
#define COMPUTER_LINES 1024             /**< lines of text of one entry */
enum { CP437_C_CEDILLA_CAPITAL = 0x80, CP437_A_DIAERESIS_CAPITAL = 0x8e, CP437_O_DIAERESIS_CAPITAL = 0x99, CP437_U_DIAERESIS_CAPITAL = 0x9a };


/** Menu entry record currently highlighted on the computer screen (flag byte +0x14). [inf] (DOS 0x2107dc) */
extern NewwinsWindow *g_computer_hilite_entry;  /**< DOS 0x2107dc */

/** Set to 1 once computer_on_first_idle has initialised the screen. [inf] (DOS 0x2107b8) */
extern int g_computer_init_done;  /**< DOS 0x2107b8 */

/** The database entries that a script can hide and show, by the number it uses. [asm] (DOS 0x15a1f8) */
#define SCRIPT_ENTRIES 282
extern short g_computer_entry_ids[];  /**< DOS 0x15a1f8 */


/** Non-zero once the computer rectangle has been set. [inf] (DOS 0x210350) */
extern int g_course_pending;  /**< DOS 0x210350 */

/** Menu button record A (flags at +0x14/+0x15) toggled by the computer screen. [inf] (DOS 0x2107e8) */
extern NewwinsButton *g_computer_text_up_button;  /**< DOS 0x2107e8 */

/** Menu button record B. [inf] (DOS 0x2107ec) */
extern NewwinsButton *g_computer_text_down_button;  /**< DOS 0x2107ec */

/** Menu button record C (set in computer_create_buttons/56172). [inf] (DOS 0x2107e0) */
extern NewwinsButton *g_computer_list_up_button;  /**< DOS 0x2107e0 */

/** Menu button record D. [inf] (DOS 0x2107e4) */
extern NewwinsButton *g_computer_list_down_button;  /**< DOS 0x2107e4 */

/** Rectangle record passed to screen_set_clip in computer_draw_list. [inf] (DOS 0x15a1e8) */
extern ClipRect g_computer_view_clip;  /**< DOS 0x15a1e8: 10,10 to 620,470 [data] */


/** The computer screen being shown. [asm] DOS 0x2107d8. */
extern Computer *g_computer_screen;  /**< DOS 0x2107d8 */


/** @brief Constructor: loads the initial COMPSTAT state (hidden-entry bits and recorded readings).
 *  @note [asm] DOS VA 0x54d35, 87 bytes. */
Computer::Computer()
{
  int size;
  void *state;

  state = (void *)resmgr_load("COMPSTAT",&size);
#if !defined(FIX_1995_BUGS)
  memcpy(hidden,state,COMPUTER_SAVED_BYTES);
#else                                      /* the file is shorter than the state: the rest has no readings */
  memset(hidden,0,COMPUTER_SAVED_BYTES);
  memcpy(hidden,state,size < COMPUTER_SAVED_BYTES ? size : COMPUTER_SAVED_BYTES);
#endif
  FILE_NUMBERS(hidden,COMPUTER_SAVED_BYTES,COMPUTER_SAVED_FIELDS);
  resmgr_free(state);
}

/** @brief "Exit" button: closes the computer screen with result 1.
 *  @note [asm] DOS VA 0x54d8c, 51 bytes. */
int computer_on_exit(void)
{
  sound_play(g_computer_screen->exit_sound,sound_get_volume());
  return COMPUTER_EXIT;
}

/** @brief Third button: closes the computer screen with result 3 (computer_run returns screen 7).
 *  @note [asm] DOS VA 0x54eea, 51 bytes. */
int computer_on_tactical(void)
{
  sound_play(g_computer_screen->exit_sound,sound_get_volume());
  return COMPUTER_TO_TACTICAL;
}

/** @brief Scrolls the database list up one row.
 *  @note [asm] DOS VA 0x54f1d, 96 bytes. */
int computer_on_list_up(void)
{
  if (g_computer_screen->list_scroll > 0) {
    g_computer_screen->list_scroll -= 1;
  }
  g_computer_screen->list_children();
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  g_computer_hilite_entry->flags |= WIN_REDRAW;
  return EVENT_REPEAT_PRESS;
}

/** @brief Scrolls the database list down one row.
 *  @note [asm] DOS VA 0x54f7d, 102 bytes. */
int computer_on_list_down(void)
{
  if (g_computer_screen->list_scroll < g_computer_screen->list_scroll_max) {
    g_computer_screen->list_scroll += 1;
  }
  g_computer_screen->list_children();
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  g_computer_hilite_entry->flags |= WIN_REDRAW;
  return EVENT_REPEAT_PRESS;
}

/** @brief Idle handler: plays the access greeting and runs the background game updates; guarded against re-entry.
 *  @note [asm] DOS VA 0x556ba, 105 bytes. */
int computer_on_first_idle(void)
{
  if (g_computer_init_done == 0) {
    g_computer_init_done = 1;
    g_computer_screen->play_greeting();
    awayteam_pump(1);
    if (g_player_systems != 0) {
      g_player_systems->update_power();
    }
    g_computer_init_done = 0;
  }
  return EVENT_PASS_ON;
}

/** @brief Frees the text line index and computer.db.
 *  @note [asm] DOS VA 0x55bf5. */
void Computer::free_database()
{
  if (this->lines != 0) {
    util_free(this->lines);
  }
  if (this->database != 0) {
    resmgr_free(this->database);
    this->database = 0;
  }
}

/** @brief Reveal the database entry selected by a script index.
 *  @note DOS VA 0x572c9, 47 bytes. */
void Computer::show_indexed_entry(int script_index)
{
#if defined(FIX_1995_BUGS)
  /* One script gives an entry's own number, 345, for its place in this table.  The original reads a 6 there, far behind the table. */
  if (script_index >= SCRIPT_ENTRIES) {
    this->set_entry_hidden(6,0);
    return;
  }
#endif
  this->set_entry_hidden(g_computer_entry_ids[script_index],0);
}

/** @brief Hide the database entry selected by a script index.
 *  @note DOS VA 0x572f8, 50 bytes. */
void Computer::hide_indexed_entry(int script_index)
{
  this->set_entry_hidden(g_computer_entry_ids[script_index],1);
}

/** @brief Record a script-selected reading and release its temporary sprite.
 *  @note DOS VA 0x5732a, 87 bytes. */
void Computer::record_indexed_reading(int script_index)
{
  int reading_id;
  void *reading_sprite;
  
  reading_id = computer_reading_of_entry(g_computer_entry_ids[script_index]);
  reading_sprite = this->record_reading(reading_id);
  mem_free(reading_sprite,"..\\astro\\computer.cpp",0x67f);
}

/** @brief Frees the selection sound loaded by computer_load_sounds.
 *  @note Mac TrekGame.ppc: 0x1151e8.
 *  @note [asm] DOS VA 0x575b9, 31 bytes. */
void Computer::free_sounds()
{
  sound_free_sample(this->select_sound);
}

/** @brief On the first call per visit, says what works: "access" and, after a pause, ready, impaired or (when nothing works) offline alone, and starts the ambience track.
 *  @note [asm] DOS VA 0x5785a. */
void Computer::play_greeting()
{
  if (this->greeted == (signed char)0) {
    this->greeted = 1;
    if (this->working_percent != 0) {
      voice_play(g_voice_computer_access,1);
    }
    cpputils_wait_ticks(GREETING_PAUSE);
    if (this->working_percent == 100) {
      voice_play(g_voice_computer_ready,1);
    }
    else if (this->working_percent == 0) {
      voice_play(g_voice_computer_offline,1);
    }
    else {
      voice_play(g_voice_computer_impaired,1);
    }
    sounds_load_ambient_track("compute.rac",1,COMPUTER_LOOP,AMBIENT_VOLUME);
  }
}

/** @brief Number of an entry's children that are not hidden.
 *  @note [asm] DOS VA 0x57915, 87 bytes. */
int Computer::count_visible_children(ComputerDbEntry *entry)
{
  int i;
  int count;

  count = 0;
  for (i = 0; i < entry->child_count; i++) {
    if (!entry->children[i]->hidden) {
      count++;
    }
  }
  return count;
}

/** 35 tricorder readings, three numbers each: the reading, and its folder and entry in computer.db. A plain int table: indexing a struct compiles differently. (DOS 0x15a288) */
extern int g_computer_reading_table[];
#define TABLE_READING(row) g_computer_reading_table[(row) * 3]
#define TABLE_FOLDER(row) g_computer_reading_table[(row) * 3 + 1]
#define TABLE_ENTRY(row) g_computer_reading_table[(row) * 3 + 2]  /**< DOS 0x15a288 */

/** @brief Maps a tricorder reading ID to its computer database entry ID (-1 and a fatal error if unknown).
 *  @note [asm] DOS VA 0x54ba8, 109 bytes. */
int computer_entry_of_reading(int reading_id)
{
  int i;

  for (i = 0; i < READING_COUNT; i++) {
    if (TABLE_READING(i) == reading_id) {
      return TABLE_ENTRY(i);
    }
  }
  sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  return -1;
}

/** @brief Maps a tricorder reading ID to its computer database folder ID (-1 and a fatal error if unknown).
 *  @note [asm] DOS VA 0x54c15, 109 bytes. */
int computer_folder_of_reading(int reading_id)
{
  int i;

  for (i = 0; i < READING_COUNT; i++) {
    if (TABLE_READING(i) == reading_id) {
      return TABLE_FOLDER(i);
    }
  }
  sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  return -1;
}

/** @brief Maps a computer database entry ID back to its tricorder reading ID (-1 and a fatal error if unknown).
 *  @note [asm] DOS VA 0x54c82, 109 bytes. */
int computer_reading_of_entry(int entry_id)
{
  int i;

  for (i = 0; i < READING_COUNT; i++) {
    if (TABLE_ENTRY(i) == entry_id) {
      return TABLE_READING(i);
    }
  }
  sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  return -1;
}

/** @brief Returns 1 if reading is a valid reading ID in the computer index table, 0 otherwise.
 *  @see docs/engine/vm-functions.md
 *  @note [asm] DOS VA 0x54cef, 70 bytes. */
bool Computer::has_reading(int reading)
{
  int idx;

  for (idx = 0; idx < READING_COUNT; idx++) {
    if (TABLE_READING(idx) == reading) {
      return 1;
    }
  }
  return 0;
}

/** @brief "Set course" button: reads the five numbers of the entry's map position into g_course_place and closes the screen.
 *  @note [asm] DOS VA 0x54dbf, 299 bytes. */
int computer_on_set_course(void)
{
  sound_play(g_computer_screen->exit_sound,sound_get_volume());
  if (g_computer_screen->entry->has_position) {
    int sector;
    int system;
    int planet;
    int kind;
    int index;
    char *text;

    text = g_computer_screen->entry->picture;
    sector = atoi(text);
    while (*text != ' ') text++;
    text++;
    system = atoi(text);
    while (*text != ' ') text++;
    text++;
    planet = atoi(text);
    while (*text != ' ') text++;
    text++;
    kind = atoi(text);
    while (*text != ' ') text++;
    text++;
    index = atoi(text);
    g_course_place.sector = sector;
    g_course_place.system = system;
    g_course_place.planet = planet;
    g_course_place.kind = kind;
    g_course_place.index = index;
    g_course_pending = 1;
  }
  return COMPUTER_TO_ASTRO;
}

/** @brief Scrolls the entry text up by one line and updates the scroll buttons.
 *  @note [asm] DOS VA 0x54fe3, 171 bytes. */
int computer_on_text_up(void)
{
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  if (g_computer_screen->text_scroll > 0) {
    g_computer_screen->text_scroll -= 1;
    g_computer_screen->draw_entry(g_computer_screen->entry);
    if (g_computer_screen->text_scroll == 0) {
      DISABLE_BUTTON(g_computer_text_up_button);
    }
    else {
      ENABLE_BUTTON(g_computer_text_up_button);
    }
    ENABLE_BUTTON(g_computer_text_down_button);
  }
  else {
    DISABLE_BUTTON(g_computer_text_up_button);
  }
  return EVENT_REPEAT_PRESS;
}

/** @brief Scrolls the entry text down by one line and updates the scroll buttons.
 *  @note [asm] DOS VA 0x5508e, 209 bytes. */
int computer_on_text_down(void)
{
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  if (g_computer_screen->text_scroll <= g_computer_screen->body_lines - g_computer_screen->text_rows) {
    g_computer_screen->text_scroll += 1;
    g_computer_screen->draw_entry(g_computer_screen->entry);
    if (g_computer_screen->text_scroll > g_computer_screen->body_lines - g_computer_screen->text_rows) {
      DISABLE_BUTTON(g_computer_text_down_button);
    }
    else {
      ENABLE_BUTTON(g_computer_text_down_button);
    }
    ENABLE_BUTTON(g_computer_text_up_button);
  }
  else {
    DISABLE_BUTTON(g_computer_text_down_button);
  }
  return EVENT_REPEAT_PRESS;
}

/** @brief Plays the selection sound, redraws the selected button, and selects its database entry.
 *  @note DOS VA 0x5515f, 238 bytes. */
int computer_select_database_entry(NewwinsButton *button,WinHandler *selection)

{
  
  sound_play(g_computer_screen->select_sound,sound_get_volume());
  screen_draw_image_clipped(button->rect.left + (button->rect.right - button->rect.left) / 2, button->rect.top + (button->rect.bottom - button->rect.top) / 2,g_computer_screen->bitmaps[PIC_ROW_UNMARKED]);
  screen_mark_dirty (button->rect.left,button->rect.top, button->rect.right,button->rect.bottom);
  g_computer_screen->select_row(selection->arg);
  g_computer_hilite_entry->flags |= WIN_REDRAW;
  return EVENT_DONE;
}

/** @brief Creates the 15 list-row hit areas, the four scroll buttons and the exit / set course / astrogation buttons.
 *  @note [asm] DOS VA 0x5524d, 1033 bytes. */
void computer_create_buttons(NewwinsWindow *window)
{
  WinHandler event;
  NewwinsButton *button;
  int i;

  for (i = 0; i < LIST_ROWS; i++) {
    button = (NewwinsButton *)new("..\\astro\\computer.cpp",0x212) NewwinsWindow(window,0x12,i * LIST_ROW_HEIGHT + 0x38,0x9e,i * LIST_ROW_HEIGHT + 0x4d,0);
    ADD_HANDLER(button, event, WIN_PRESS, i, computer_select_database_entry);
  }
  g_computer_list_up_button = new("..\\astro\\computer.cpp",0x216) NewwinsButton(window,LIST_UP_BUTTON,g_computer_screen->bitmaps[PIC_UP],g_computer_screen->bitmaps[PIC_UP_PRESSED],g_computer_screen->bitmaps[PIC_UP_DISABLED],(void *)computer_on_list_up);
  g_computer_list_down_button = new("..\\astro\\computer.cpp",0x219) NewwinsButton(window,LIST_DOWN_BUTTON,g_computer_screen->bitmaps[PIC_DOWN],g_computer_screen->bitmaps[PIC_DOWN_PRESSED],g_computer_screen->bitmaps[PIC_DOWN_DISABLED],(void *)computer_on_list_down);
  g_computer_text_up_button = new("..\\astro\\computer.cpp",0x21c) NewwinsButton(window,TEXT_UP_BUTTON,g_computer_screen->bitmaps[PIC_UP],g_computer_screen->bitmaps[PIC_UP_PRESSED],g_computer_screen->bitmaps[PIC_UP_DISABLED],(void *)computer_on_text_up);
  g_computer_text_down_button = new("..\\astro\\computer.cpp",0x21f) NewwinsButton(window,TEXT_DOWN_BUTTON,g_computer_screen->bitmaps[PIC_DOWN],g_computer_screen->bitmaps[PIC_DOWN_PRESSED],g_computer_screen->bitmaps[PIC_DOWN_DISABLED],(void *)computer_on_text_down);
  button = new("..\\astro\\computer.cpp",0x223) NewwinsButton(window,BRIDGE_BUTTON,g_computer_screen->bitmaps[PIC_BRIDGE],g_computer_screen->bitmaps[PIC_BRIDGE_PRESSED],0,(void *)computer_on_exit);
  button = new("..\\astro\\computer.cpp",0x224) NewwinsButton(window,ASTROGATION_BUTTON,g_computer_screen->bitmaps[PIC_ASTROGATION],g_computer_screen->bitmaps[PIC_ASTROGATION_PRESSED],0,(void *)computer_on_set_course);
  button = new("..\\astro\\computer.cpp",0x226) NewwinsButton(window,TACTICAL_BUTTON,g_computer_screen->bitmaps[PIC_TACTICAL],g_computer_screen->bitmaps[PIC_TACTICAL_PRESSED],0,(void *)computer_on_tactical);
}

/** @brief Paint handler: redraws the list, the shown entry's text and the whole screen area.
 *  @note [asm] DOS VA 0x55656, 100 bytes. */
int computer_paint(void)
{
  g_computer_screen->draw_list();
  if (g_computer_screen->entry != 0) {
    g_computer_screen->draw_entry(g_computer_screen->entry);
  }
  screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
  return EVENT_PASS_ON;
}

/** @brief Runs the computer screen until a button closes it.
 *  @return the next screen: 0 exit, 4 or 0x104 astrogation (0x104 with a course set), 7, or 0x102.
 *  @note [asm] DOS VA 0x55723, 677 bytes. */
short Computer::run_screen(int unused_a,int unused_b)
{
  WinHandler event;
  int result;
  int idle_item;
  int start_clock;

  g_computer_hilite_entry = new("..\\astro\\computer.cpp",0x25b) NewwinsWindow(&g_main_window,0,0,g_screen_width - 1,g_screen_height - 1,0);
  ADD_HANDLER(g_computer_hilite_entry, event, WIN_DRAW, 0, computer_paint);
  this->load_bitmaps();
  cpputils_show_picture("compupnl.ast",PICTURE_PALETTE | PICTURE_128_COLOURS);
  screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
  this->working_percent = damage_best_computer_core(0);
  this->load_sounds();
  this->load_database();
  this->link_database();
  computer_create_buttons(g_computer_hilite_entry);
  this->reset_list(unused_a,unused_b);
  idle_item = ADD_HANDLER(g_computer_hilite_entry, event, WIN_POLL, 0, computer_on_first_idle);
  this->draw_entry(this->rows[0].entry);
  this->greeted = 0;
  start_clock = g_game_clock;
  result = newwins_run_window_events(g_computer_hilite_entry,RUN_LOOP);
  int elapsed = g_game_clock - start_clock;
  g_game_clock = start_clock;
  g_sprite_table.shift_clock(elapsed);
  g_computer_hilite_entry->remove_item(idle_item);
  this->entry = 0;
  this->free_database();
  this->free_bitmaps();
  this->free_sounds();
  sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
  sounds_enable_ambient(0);
  delete g_computer_hilite_entry;
  switch (result) {
  case COMPUTER_EXIT:
    return SCREEN_BRIDGE;
  case COMPUTER_TO_ASTRO:
    if (g_course_pending != 0) {
      return SCREEN_WITH_ARG(SCREEN_ASTRO, 1);
    }
    return SCREEN_ASTRO;
  case COMPUTER_TO_TACTICAL:
    return SCREEN_TACTICAL;
  case COMPUTER_TO_VIEWSCREEN:
    return SCREEN_WITH_ARG(SCREEN_VIEWSCREEN, 1);
  default:
    return SCREEN_BRIDGE;
  }
}

/** @brief LoadComputerBitmaps: opens compute1.pic and builds the bitmap pointer table.
 *  @note [asm] DOS VA 0x559c8, 262 bytes. */
void Computer::load_bitmaps()
{
  short i;

  this->picture_archive = new("..\\astro\\computer.cpp",0x2ba) MrgFile("compute1.pic");
  this->bitmap_count = this->picture_archive->count();
  this->bitmaps = (void **)util_alloc_zeroed_array(size_t(this->bitmap_count * sizeof(void *)),"..\\astro\\computer.cpp",0x2bf);
  if (this->bitmaps == 0) {
    sttng_fatal_error(EXIT_OUT_OF_MEMORY,"LOADCOMPUTERBITMAPS() - BMTABLE",config_error_exit_code());
  }
  for (i = 0; i < this->bitmap_count; i++) {
    this->bitmaps[i] = this->picture_archive->entry(i);
  }
}

/** @brief Frees the computer screen's bitmap archive and pointer table.
 *  @note [asm] DOS VA 0x55ace, 129 bytes. */
void Computer::free_bitmaps()
{
  if (this->picture_archive != 0) {
    delete this->picture_archive;
    this->picture_archive = 0;
  }
  if (this->bitmaps != 0) {
    util_free(this->bitmaps);
    this->bitmaps = 0;
  }
}

/** @brief Loads computer.db and allocates the text line index (0x400 lines).
 *  @note [asm] DOS VA 0x55b4f, 166 bytes. */
#if !defined(PLATFORM_DOS)
/** Gives computer.db the computer's layout: its entries with pointers of the right size, the root first, then the entries of the file as they
 *  are, for their texts and pictures. */
static int *computer_unpack_database(char *file,int size)
{
  int count;
  int i;
  int k;
  int headers;
  int *database;
  int *offsets;
  int *file_offsets;
  char *file_entries;
  char *entries;

  FILE_NUMBERS(file,sizeof(int),"i");
  count = *(int *)file;
  file_offsets = (int *)file + 1;
  FILE_NUMBERS(file_offsets,(count + 1) * sizeof(int),"i");
  file_entries = (char *)(file_offsets + count + 1);
  headers = 0;
  for (i = 0; i < count; i++) {
    headers += sizeof(ComputerDbEntry) + FILE_16(*(short *)(file_entries + file_offsets[i])) * sizeof(void *);
  }
  database = (int *)mem_alloc(size + headers,"ZIPLOAD","..\\astro\\computer.cpp",__LINE__);
  memcpy(database,file,file_entries - file);
  offsets = database + 1;
  entries = (char *)(offsets + count + 1);
  memcpy(entries + headers,file_entries,file + size - file_entries);
  headers = 0;
  for (i = 0; i < count; i++) {
    ComputerDbEntry *entry = (ComputerDbEntry *)(entries + headers);
    const char *from = (const char *)layout_load(entry,file_entries + file_offsets[i],COMPUTER_ENTRY_FIELDS,1);

    layout_load(entry->children,from,"p",entry->child_count);
    offsets[i] = headers;
    headers += sizeof(ComputerDbEntry) + entry->child_count * sizeof(void *);
  }
  for (i = 0; i < count; i++) {
    ComputerDbEntry *entry = (ComputerDbEntry *)(entries + offsets[i]);

    if (entry->title != 0) entry->title += headers;
    if (entry->heading != 0) entry->heading += headers;
    if (entry->description != 0) entry->description += headers;
    if (entry->picture != 0) entry->picture += headers;
    if (entry->has_picture) FILE_NUMBERS(entries + (intptr)entry->picture,2 * sizeof(short),"h2");
    for (k = 0; k < entry->child_count; k++) {
      int child;

      for (child = 0; child < count && file_offsets[child] != (intptr)entry->children[k]; child++)
        ;
      if (child == count)
        sttng_fatal_error(EXIT_INTERNAL_ERROR,"computer.db\n",config_error_exit_code());
      entry->children[k] = (ComputerDbEntry *)(intptr)offsets[child];
    }
  }
  resmgr_free(file);
  return database;
}

#define READING_FILE file_entry
#else
/** What the offsets of a single entry are relative to, less its place in the file. */
#define READING_FILE entry
#endif

void Computer::load_database()
{
  int size;

  this->database = (int *)resmgr_load("computer.db",&size);
  this->lines = (ComputerTextLine *)util_alloc_zeroed_array(COMPUTER_LINES * sizeof(ComputerTextLine),"..\\astro\\computer.cpp",0x2ed);
  if (this->lines == 0) {
    sttng_fatal_error(EXIT_OUT_OF_MEMORY,"ALLOCATELINES()",config_error_exit_code());
  }
#if !defined(PLATFORM_DOS)
  this->database = computer_unpack_database((char *)this->database,size);
#endif
  this->entry_count = *this->database;
  this->entry_offsets = this->database + 1;
  this->entries = (char *)(this->database + 1) + (this->entry_count + 1) * sizeof(int);
}

/** @brief Draws a list row's title in upper case, clipped to the list width; the open folder's child marker is underlined.
 *
 *  A heading row uses the large font at text_y; a child row uses the compact font, indented by 5.
 *  Accented letters (code page 437) map to the few accented capitals the font has.
 *  @note [asm] DOS VA 0x55c3e, 979 bytes. */
void Computer::draw_database_heading(int row,char *text,ComputerRow *item)
{
  int width;
  int bottom;
  char *p;
  int left;
  char title[128];

  screen_save_text_state();
  strcpy(title,text);
  if (!item->is_child) {
    this->text_y = row * 5 + 0x19;
    left = this->text_y;
    screen_select_font(FONT_BLUE);
  }
  else {
    left = this->text_y + 5;
    screen_select_font(FONT_GREY);
  }
  p = title;
  while (*p) {
    if (FILE_32(*(int *)p) & 0x80) {
      switch (*p) {
      case CP437_E_ACUTE: *p++ = 'E'; break;
      case CP437_E_GRAVE: *p++ = 'E'; break;
      case CP437_E_CIRCUMFLEX: *p++ = 'E'; break;
      case CP437_A_GRAVE: *p++ = 'A'; break;
      case CP437_A_CIRCUMFLEX: *p++ = 'A'; break;
      case CP437_I_CIRCUMFLEX: *p++ = 'I'; break;
      case CP437_U_DIAERESIS: *p++ = CP437_U_DIAERESIS_CAPITAL; break;
      case CP437_I_DIAERESIS: *p++ = 'I'; break;
      case CP437_C_CEDILLA: *p++ = CP437_C_CEDILLA_CAPITAL; break;
      case CP437_O_CIRCUMFLEX: *p++ = 'O'; break;
      case CP437_U_CIRCUMFLEX: *p++ = 'U'; break;
      case CP437_U_GRAVE: *p++ = 'U'; break;
      case CP437_A_DIAERESIS: *p++ = CP437_A_DIAERESIS_CAPITAL; break;
      case CP437_O_DIAERESIS: *p++ = CP437_O_DIAERESIS_CAPITAL; break;
      default: p++; break;
      }
    }
    else {
      *p++ = toupper((signed char)*p);
    }
  }
  if (item->has_children && item->is_child) {
    bottom = (short)row * LIST_ROW_HEIGHT + 0x44;
    screen_draw_line(0xa1,bottom,0xa4,bottom - 3,COLOR_WHITE_LAST);
    screen_draw_line(0xa1,bottom - 6,0xa4,bottom - 3,COLOR_WHITE_LAST);
  }
  width = 0xa1 - left - 2;
  string_fit_width(title,width);
  screen_draw_text(left,(short)row * LIST_ROW_HEIGHT + 0x3d,title);
  screen_restore_text_state();
}

/** @brief Shows the database root: row 0 is the root entry, the rows below list its visible children.
 *  @note [asm] DOS VA 0x56011, 353 bytes. */
void Computer::reset_list(int unused_a,int unused_b)
{
  ComputerDbEntry *root;
  ComputerDbEntry *child;
  short i;
  short row;

  this->selected_row = 0;
  this->list_scroll = 0;
  this->list_scroll_max = 0;
  root = (ComputerDbEntry *)this->entries;
  SET_ROW(0, root, 1, 1, 0);
  for (i = 1; i < (short)LIST_ROWS; i++) {
    SET_ROW(i, 0, 0, 0, 0);
  }
  row = 1;
  for (i = 0; i < root->child_count; i++) {
    child = root->children[i];
    if (!child->hidden) {
      this->rows[row].entry = root->children[i];
      this->rows[row].has_children = BYTE_OF(child->child_count, 0);
      this->rows[row].visible = 1;
      this->rows[row++].is_child = 1;
    }
  }
  g_computer_hilite_entry->flags |= WIN_REDRAW;
}

/** @brief Draws the 15 list rows, enables or disables the scroll buttons, and highlights the selected row.
 *  @note [asm] DOS VA 0x56172, 583 bytes. */
void Computer::draw_list()
{
  char *title;
  ComputerRow *row;
  short i;

  cpputils_fill_rect(SEARCH_LINE,COLOR_BLACK);
  screen_mark_dirty(SEARCH_LINE);
  screen_set_clip(&g_computer_view_clip);
  for (i = 0; i < (short)LIST_ROWS; i++) {
    cpputils_fill_rect(0xf,i * LIST_ROW_HEIGHT + LIST_TOP,0xa7,i * LIST_ROW_HEIGHT + 0x4c,COLOR_BLACK);
    screen_mark_dirty(0xf,i * LIST_ROW_HEIGHT + LIST_TOP,0xa7,i * LIST_ROW_HEIGHT + 0x4c);
    row = &this->rows[i];
    if (row->visible) {
      if (!(FILE_32(*(int *)((char *)row->entry + 2)) & 0xc)) {
        title = row->entry->title;
      }
      else {
        ComputerDbEntry *entry;
        entry = row->entry;
        title = entry->title;
      }
      this->draw_database_heading(i,title,row);
    }
  }
  if (g_computer_screen->list_scroll == 0) {
    DISABLE_BUTTON(g_computer_list_up_button);
  }
  else {
    ENABLE_BUTTON(g_computer_list_up_button);
  }
  if (g_computer_screen->list_scroll < g_computer_screen->list_scroll_max) {
    ENABLE_BUTTON(g_computer_list_down_button);
  }
  else {
    DISABLE_BUTTON(g_computer_list_down_button);
  }
  if (this->selected_row != -1) {
    this->highlight_row(this->selected_row,1);
    if (g_computer_screen->text_scroll == 0) {
      DISABLE_BUTTON(g_computer_text_up_button);
    }
    else {
      ENABLE_BUTTON(g_computer_text_up_button);
    }
    if (g_computer_screen->text_scroll <= g_computer_screen->body_lines - g_computer_screen->text_rows) {
      ENABLE_BUTTON(g_computer_text_down_button);
    }
    else {
      DISABLE_BUTTON(g_computer_text_down_button);
    }
  }
  else {
    DISABLE_BUTTON(g_computer_text_up_button);
    DISABLE_BUTTON(g_computer_text_down_button);
  }
  screen_mark_dirty(LIST_AREA);
}

/** Lists the visible children of an entry from row next on, and sets how far the list can scroll. */
#define SHOW_CHILDREN(entry, next) \
  if (this->count_visible_children(entry) + next - 1 < LIST_ROWS) { \
    this->list_scroll_max = 0; \
  } \
  else { \
    this->list_scroll_max = next + this->count_visible_children(entry) - LIST_ROWS; \
  } \
  for (i = 0; i < entry->child_count; i++) { \
    if (next < LIST_ROWS) { \
      child = entry->children[i]; \
      if (!child->hidden) { \
        this->rows[next].entry = entry->children[i]; \
        this->rows[next].visible = 1; \
        this->rows[next].has_children = BYTE_OF(child->child_count, 0); \
        this->rows[next++].is_child = 1; \
      } \
    } \
  }

/** @brief Selects a list row: a heading reopens that folder, a folder row opens it below the path, an entry row is highlighted. Shows the entry's text.
 *  @note [asm] DOS VA 0x563b9, 1024 bytes. */
void Computer::select_row(short row)
{
  ComputerDbEntry *folder;
  ComputerDbEntry *child;
  int next;
  ComputerDbEntry *entry;
  int i;
  short parent;

  if (this->rows[row].visible) {
    if (this->selected_row != -1) {
      this->highlight_row(this->selected_row,0);
      this->selected_row = -1;
    }
    if (!this->rows[row].is_child) {
      this->selected_row = row;
      this->list_scroll = 0;
      for (i = row + 1; i < LIST_ROWS; i++) {
        SET_ROW(i, 0, 0, 0, 0);
      }
      entry = this->rows[row].entry;
      next = row + 1;
      SHOW_CHILDREN(entry, next);
    }
    else if (this->rows[row].has_children) {
      this->list_scroll = 0;
      folder = this->rows[row].entry;
      parent = row;
      while (this->rows[parent].is_child) parent--;
      for (i = parent + 1; i < LIST_ROWS; i++) {
        SET_ROW(i, 0, 0, 0, 0);
      }
      parent++;
      this->selected_row = parent;
      SET_ROW(parent, folder, 1, 1, 0);
      entry = this->rows[parent].entry;
      next = parent + 1;
      SHOW_CHILDREN(entry, next);
    }
    else {
      this->selected_row = row;
    }
    entry = this->rows[this->selected_row].entry;
    if (entry->heading != 0) {
      this->draw_entry(entry);
    }
  }
}

/** @brief Draws an entry's page: centred heading lines, the picture if it has one, then the body lines from the scroll position.
 *  @note [asm] DOS VA 0x567b9, 749 bytes. */
void Computer::draw_entry(ComputerDbEntry *entry)
{
  char line[256];
  char *text;
  short y;
  short length;
  short i;

  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  if (entry != this->entry) {
    this->entry = entry;
    this->index_page_lines(entry);
  }
  cpputils_fill_rect(ENTRY_PAGE,COLOR_BLACK);
  screen_mark_dirty(ENTRY_PAGE);
  y = 0x3e;
  i = 0;
  while (i < this->heading_lines && y < PAGE_BOTTOM) {
    text = this->lines[i].text;
    length = this->lines[i].length;
    strncpy(line,text,length);
    line[length] = 0;
    astgrid_draw_centered_text(0x19f,y,line);
    y += TEXT_ROW_HEIGHT;
    i++;
  }
  if (entry->has_picture) {
    short left;
    short height;
    short width;
    short *picture;
    short *image;

    y += 10;
    image = (short *)entry->picture;
    picture = image;
    width = picture[0];
    height = picture[1];
    left = 0x19f - width / 2;
    screen_draw_image(left,y,image);
    screen_mark_dirty(left,y,left + width,y + height);
    y += height + 10;
    g_computer_screen->text_rows = TEXT_ROWS - (height + 8) / TEXT_ROW_HEIGHT;
  }
  else {
    g_computer_screen->text_rows = TEXT_ROWS;
    y += TEXT_ROW_HEIGHT;
  }
  i = this->text_scroll;
  while (i < this->body_lines && y < PAGE_BOTTOM) {
    text = this->lines[i + this->heading_lines].text;
    length = this->lines[i + this->heading_lines].length;
    strncpy(line,text,length);
    line[length] = 0;
    screen_draw_text(200,y,line);
    y += TEXT_ROW_HEIGHT;
    i++;
  }
  screen_restore_text_state();
  screen_mark_dirty(TEXT_AREA);
}

/** A heading's line starts at its next letter. */
#define SKIP_BLANKS() \
  while (*line == ' ' || (signed char)*line == '\r') { \
    line++; \
    remaining--; \
  }

/** Goes on behind the line just taken. */
#define NEXT_LINE() \
  line += length; \
  remaining -= length

/** A line that is full ends after its last whole word. */
#define BACK_TO_WORD_END() \
  while (*scan != ' ' && (signed char)*scan != 0) { \
    scan--; \
    length--; \
  }

/** @brief Splits an entry's heading and description into lines of at most 53 characters (broken at a space), as pointers into the entry.
 *
 *  A word longer than a line is never split: the backward scan for a space has no lower bound, as in the original.
 *  @note [asm] DOS VA 0x56aa6, 680 bytes. */
void Computer::index_page_lines(ComputerDbEntry *entry)
{
  char *body;
  char *line;
  char *scan;
  char *heading;
  int remaining;
  short length;

  this->text_scroll = 0;
  this->body_lines = 0;
  this->heading_lines = 0;
  heading = entry->heading;
  line = heading;
  remaining = strlen(heading);
  line = heading;
  while (remaining != 0 && this->heading_lines < (short)COMPUTER_LINES) {
    SKIP_BLANKS();
    scan = line;
    length = 0;
    if (*scan) {
      do {
        length++;
        scan++;
      } while ((signed char)*scan != '\r' && length < LINE_LETTERS && (signed char)*scan != 0);
    }
    if (length == LINE_LETTERS) {
      BACK_TO_WORD_END();
    }
    this->lines[this->heading_lines].length = length;
    this->lines[this->heading_lines++].text = line;
    NEXT_LINE();
  }
  body = entry->description;
  line = body;
  remaining = strlen(body);
  line = body;
  while (remaining != 0 && this->body_lines + this->heading_lines < MOST_LINES) {
    if ((signed char)*line != '\r') {
      while (*line == ' ') {
        line++;
        remaining--;
      }
      scan = line;
      length = 0;
      do {
        length++;
        scan++;
      } while ((signed char)*scan != '\r' && length < LINE_LETTERS && (signed char)*scan != 0);
      if (length == LINE_LETTERS) {
        BACK_TO_WORD_END();
      }
    }
    else if ((signed char)line[1] == '\r') {
      length = 2;
    }
    else {
      length = 1;
    }
    this->lines[this->heading_lines + this->body_lines].length = length;
    this->lines[this->body_lines++ + this->heading_lines].text = line;
    NEXT_LINE();
  }
}

/** Copies a line of the text to the list. */
#define TAKE_LINE() \
  strncpy(buffer,line,length); \
  buffer[length] = 0; \
  lines[count++] = util_strdup(buffer)

/** @brief Splits an entry's heading and description into freshly allocated line strings for the tricorder display.
 *  @param pixel_width text width; a character is 8 pixels wide.
 *  @return a null-terminated array of lines (at most 320 with the terminator; the original does not check).
 *  @note [asm] DOS VA 0x56d4e, 815 bytes. */
void *Computer::wrap_tricorder_text(ComputerDbEntry *entry,int pixel_width)
{
  char *body;
  char *line;
  char *scan;
  short length;
  char *heading;
  int remaining;
  char *lines[320];
  char buffer[256];
  int count;
  void *result;

  count = 0;
  heading = entry->heading;
  line = heading;
  remaining = strlen(heading);
  line = heading;
  while (remaining != 0) {
    SKIP_BLANKS();
    scan = line;
    length = 0;
    if (*scan) {
      do {
        length++;
        scan++;
      } while ((signed char)*scan != '\r' && length < pixel_width / 8 && (signed char)*scan != 0);
    }
    if (length == pixel_width / 8) {
      BACK_TO_WORD_END();
    }
    TAKE_LINE();
    NEXT_LINE();
  }
  body = entry->description;
  line = body;
  remaining = strlen(body);
  line = body;
  while (remaining != 0 && this->body_lines + this->heading_lines < MOST_LINES) {
    if ((signed char)*line != '\r') {
      while (*line == ' ') {
        line++;
        remaining--;
      }
      scan = line;
      length = 0;
      char unbroken = 1;
      do {
        length++;
        scan++;
        if (*scan == ' ') {
          unbroken = 0;
        }
      } while ((signed char)*scan != '\r' && length < pixel_width / 8 && (signed char)*scan != 0);
      if (length == pixel_width / 8) {
        while (*scan != ' ' && (signed char)*scan != 0 && !unbroken) {
          scan--;
          length--;
        }
      }
    }
    else if ((signed char)line[1] == '\r') {
      length = 2;
    }
    else {
      length = 1;
    }
    TAKE_LINE();
    NEXT_LINE();
  }
  lines[count++] = 0;
  result = util_alloc_zeroed_array(size_t(count * sizeof(char *)),"..\\astro\\computer.cpp",0x5f4);
  memcpy(result,lines,count * sizeof(char *));
  return result;
}

/** @brief Draws a list row's button image, highlighted or not.
 *  @note [asm] DOS VA 0x5707d, 98 bytes. */
void Computer::highlight_row(short row,char highlighted)
{
  void *unused_bitmap;

  if (highlighted) {
    screen_draw_image_clipped(0x58,row * LIST_ROW_HEIGHT + 0x42,this->bitmaps[PIC_ROW_MARKED]);
  }
  else {
    screen_draw_image_clipped(0x58,row * LIST_ROW_HEIGHT + 0x42,this->bitmaps[PIC_ROW_UNMARKED]);
  }
  unused_bitmap = this->bitmaps[PIC_ROW_MARKED];
}

/** @brief Refills the list rows below the heading path with the open folder's children, from the scroll position.
 *  @note [asm] DOS VA 0x570df, 410 bytes. */
void Computer::list_children()
{
  int i;
  ComputerDbEntry *folder;
  ComputerDbEntry *child;
  int next;
  short index;
  short row;

  if (this->selected_row != -1) {
    if (this->rows[this->selected_row].is_child) {
      this->highlight_row(this->selected_row,0);
      this->selected_row = -1;
    }
  }
  row = LIST_ROWS - 1;
  while (this->rows[row].is_child) row--;
  for (i = row + 1; i < LIST_ROWS; i++) {
    SET_ROW(i, 0, 0, 0, 0);
  }
  folder = this->rows[row].entry;
#if !defined(FIX_1995_BUGS)
  index = this->list_scroll;
#else                                      /* list_scroll_max counts the visible entries, so skip as many of those */
  int skipped = this->list_scroll;

  for (index = 0; index < folder->child_count && (folder->children[index]->hidden || skipped-- > 0); index++)
    ;
#endif
  next = row + 1;
  for (i = 0; i < folder->child_count; i++) {
    if (next < LIST_ROWS) {
      child = folder->children[index];
      if (!child->hidden) {
        this->rows[next].entry = folder->children[index];
        this->rows[next].visible = 1;
        this->rows[next].has_children = BYTE_OF(child->child_count, 0);
        this->rows[next++].is_child = 1;
      }
    }
    index++;
  }
}

/** @brief Update one entry's bit in the computer database visibility bitset.
 *  @note [asm] DOS VA 0x57279, 80 bytes. */
void Computer::set_entry_hidden(int entry_id,char hidden)
{
  byte entry_mask;
  byte *visibility_byte;

  visibility_byte = &this->hidden[(short)entry_id >> 3];
  entry_mask = '\x01' << (entry_id & 7);
  if (hidden) {
    *visibility_byte = *visibility_byte | entry_mask;
  }
  else {
    *visibility_byte = *visibility_byte & ~entry_mask;
  }
}

/** @brief Marks entries hidden (by the visibility bits, or at random when the computer does not work fully) and turns their file offsets into pointers.
 *  @note [asm] DOS VA 0x57381, 365 bytes. */
void Computer::link_database()
{
  ComputerDbEntry *entry;
  intptr *child;
  int offset;
  int roll;
  short i;
  short k;
  char hidden;
  unsigned char bits;

  srand(0x139);
  for (i = 0; i < this->entry_count; i++) {
    offset = this->entry_offsets[i];
    bits = this->hidden[i >> 3];
    hidden = bits & (1 << (i & 7));
    entry = (ComputerDbEntry *)(offset + this->entries);
    if (hidden) {
      entry->hidden = 1;
    }
    else if (this->working_percent == 100) {
      entry->hidden = 0;
    }
    else {
      roll = rand() % 100;
      if (roll >= this->working_percent) {
        entry->hidden = 1;
      }
      else {
        entry->hidden = 0;
      }
    }
    if (entry->title != 0) entry->title += (intptr)this->entries;
    if (entry->heading != 0) entry->heading += (intptr)this->entries;
    if (entry->description != 0) entry->description += (intptr)this->entries;
    if (entry->picture != 0) entry->picture += (intptr)this->entries;
    child = (intptr *)entry->children;
    for (k = 0; k < entry->child_count; k++) {
      *child++ += (intptr)this->entries;
    }
  }
}

/** @brief Reads or writes the 0x21c-byte COMPSTAT computer visibility table in a savegame stream.
 *  @note [asm] DOS VA 0x574ee, 134 bytes. */
int saveio_compstat(FILE *stream,int size)
{
  int result;

  result = -1;
  if (size == 0) {
    if (record_write_as(&g_computer_screen->hidden, COMPUTER_SAVED_BYTES, 1, stream, COMPUTER_SAVED_FIELDS) == 1) {
      result = COMPUTER_SAVED_BYTES;
    }
  }
  else if (size == COMPUTER_SAVED_BYTES) {
    if (record_read_as(&g_computer_screen->hidden, size, 1, stream, COMPUTER_SAVED_FIELDS) == 1) {
      result = size;
    }
  }
  return result;
}

/** @brief Picks the computer screen's sounds: two shared samples and the selection sound level2.mac.
 *  @note [asm] DOS VA 0x57574. */
void Computer::load_sounds()
{
  this->click_sound = g_bridge_sounds[SOUND_CLICK];
  this->select_sound = sound_load_sample("level2.mac",0,0);
  this->exit_sound = g_bridge_sounds[SOUND_SELECT];
}

/** @brief Resolves a database entry pointer by index from the offset table.
 *  @note [asm] DOS VA 0x575d8, 55 bytes. */
/** @brief Resolves a database entry pointer by index from the offset table.
 *  @note [asm] DOS VA 0x575d8, 55 bytes. */
char *Computer::entry_ptr(int idx)
{
  char *entry;
  entry = this->entry_offsets[idx] + this->entries;
  return entry;
}

/** @brief Records a tricorder reading once (newest first), reveals its folder and entry, and loads that entry from computer.db.
 *  @return the allocated entry with its pointers relocated, or 0 for reading -1.
 *  @see docs/engine/vm-functions.md
 *  @note [asm] DOS VA 0x5760f, 587 bytes. */
void *Computer::record_reading(int reading_id)
{
  int start;
  int end;
  int file;
  int entry_id;
  int folder_id;
  int i;
  int size;
  int *entry;
  char known;

  if (reading_id == -1) {
    return 0;
  }
  known = 0;
  for (i = 0; i < this->reading_count; i++) {
    if (this->readings[i].id == reading_id) {
      known = 1;
    }
  }
  entry_id = computer_entry_of_reading(reading_id);
  folder_id = computer_folder_of_reading(reading_id);
  if (entry_id == -1) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  }
  if (!known) {
    this->set_entry_hidden((short)entry_id,0);
    this->set_entry_hidden((short)folder_id,0);
    ++this->reading_count;
    for (i = this->reading_count - 2; i >= 0; i--) {
      this->readings[i + 1] = this->readings[i];
    }
    this->readings[0].id = reading_id;
  }
  file = resmgr_stream_open("computer.db",&size);
  resmgr_stream_read(file,&this->entry_count,sizeof(this->entry_count));
  FILE_ORDER(this->entry_count);
  resmgr_stream_seek(file,entry_id * sizeof(int) + sizeof(this->entry_count),0);
  resmgr_stream_read(file,&start,sizeof(start));
  resmgr_stream_read(file,&end,sizeof(end));
  FILE_ORDER(start);
  FILE_ORDER(end);
  size = end - start;
  entry = (int *)mem_alloc(size,"CMPENTRY","..\\astro\\computer.cpp",0x738);
  resmgr_stream_seek(file,(this->entry_count + 1) * sizeof(int) + sizeof(this->entry_count) + start,0);
  resmgr_stream_read(file,entry,size);
  resmgr_stream_close(file);
#if !defined(PLATFORM_DOS)
  char *file_entry;
  {
    int *unpacked = (int *)mem_alloc(sizeof(ComputerDbEntry) + size,"CMPENTRY","..\\astro\\computer.cpp",__LINE__);
    file_entry = (char *)unpacked + sizeof(ComputerDbEntry);
    memcpy(file_entry,entry,size);
    layout_load(unpacked,file_entry,COMPUTER_ENTRY_FIELDS,1);
    mem_free(entry,"..\\astro\\computer.cpp",__LINE__);
    entry = unpacked;
  }
#endif
  if (((ComputerDbEntry *)entry)->title != 0) ((ComputerDbEntry *)entry)->title += (intptr)READING_FILE - start;
  if (((ComputerDbEntry *)entry)->heading != 0) ((ComputerDbEntry *)entry)->heading += (intptr)READING_FILE - start;
  if (((ComputerDbEntry *)entry)->description != 0) ((ComputerDbEntry *)entry)->description += (intptr)READING_FILE - start;
  if (((ComputerDbEntry *)entry)->picture != 0) ((ComputerDbEntry *)entry)->picture += (intptr)READING_FILE - start;
  return entry;
}

/* ---- the globals that this module owns ---- */
/** The 35 tricorder readings (TABLE_READING, TABLE_FOLDER, TABLE_ENTRY).  A reading is world * 10000 + N * 10 + k, where the talk string ~N
 *  takes it; the folder and the entry are places in computer.db, whose titles stand here as comments [data]. */
int g_computer_reading_table[READING_COUNT * 3] = {
    /* reading, folder, entry */
    /* World 2: Allanor */
    20010, 215, 216, /* Drone */
    20020, 215, 217, /* Schedule */
    20030, 215, 218, /* Door */
    20040, 215, 219, /* Door */
    20050, 215, 220, /* System Log */
    20060, 215, 221, /* Door */
    20070, 215, 222, /* Sensor */
    20080, 215, 223, /* Letter */
    20090, 215, 224, /* Transmission */
    20100, 215, 225, /* Communique */
    20110, 215, 226, /* Holostat */
    20120, 215, 227, /* Chart */
    20130, 215, 228, /* Hole */
    20000, 215, 229, /* Objective */
    /* World 3: Morassia */
    30000, 230, 231, /* Background */
    30001, 230, 232, /* LLiksze */
    30010, 230, 233, /* Morassia */
    30030, 230, 234, /* Hyunh-Foertsch */
    30031, 230, 235, /* Inongo */
    30032, 230, 236, /* MiVeit */
    30033, 230, 237, /* ZZolis */
    30034, 230, 238, /* Iydia */
    30090, 230, 239, /* Statement */
    30100, 230, 240, /* Memo */
    30110, 230, 241, /* Objective */
    /* World 4: Mertens */
    40010, 245, 246, /* Unknown */
    40020, 245, 247, /* Device */
    40030, 245, 248, /* Transporter */
    40040, 245, 249, /* Conduit */
    40050, 245, 250, /* Containment */
    40000, 245, 251, /* Objectives */
    /* World 5: Frigis */
    50010, 242, 243, /* Chant */
    50000, 242, 244, /* Objective */
    /* World 6: Unity Device */
    60000, 254, 255, /* Objective */
    /* World 7: Horst III */
    70000, 252, 253  /* Objective */
};
ClipRect g_computer_view_clip = {10, 10, 620, 470};
short g_computer_entry_ids[SCRIPT_ENTRIES] = {339, 340, 341, 342, 343, 344, 345, 257, 272, 273, 274, 259, 258, 269, 270, 271, 260, 275, 261, 276,
    262, 277, 263, 278, 264, 279, 280, 265, 281, 266, 282, 267, 283, 268, 284, 200, 197, 198, 199, 213, 201, 202, 203, 204, 205, 207,
    208, 209, 210, 194, 195, 196, 206, 164, 165, 214, 160, 161, 169, 170, 171, 172, 173, 174, 229, 241, 244, 251, 255, 253, 243, 0,
    20010, 0, 215, 0, 216, 0, 20020, 0, 215, 0, 217, 0, 20030, 0, 215, 0, 218, 0, 20040, 0, 215, 0, 219, 0, 20050, 0, 215, 0, 220, 0,
    20060, 0, 215, 0, 221, 0, 20070, 0, 215, 0, 222, 0, 20080, 0, 215, 0, 223, 0, 20090, 0, 215, 0, 224, 0, 20100, 0, 215, 0, 225, 0,
    20110, 0, 215, 0, 226, 0, 20120, 0, 215, 0, 227, 0, 20130, 0, 215, 0, 228, 0, 20000, 0, 215, 0, 229, 0, 30000, 0, 230, 0, 231, 0,
    30001, 0, 230, 0, 232, 0, 30010, 0, 230, 0, 233, 0, 30030, 0, 230, 0, 234, 0, 30031, 0, 230, 0, 235, 0, 30032, 0, 230, 0, 236, 0,
    30033, 0, 230, 0, 237, 0, 30034, 0, 230, 0, 238, 0, 30090, 0, 230, 0, 239, 0, 30100, 0, 230, 0, 240, 0, 30110, 0, 230, 0, 241, 0,
    -25526, 0, 245, 0, 246, 0, -25516, 0, 245, 0, 247, 0, -25506, 0, 245, 0, 248, 0, -25496, 0, 245, 0, 249, 0, -25486, 0, 245, 0, 250,
    0, -25536, 0, 245, 0, 251, 0, -15526, 0, 242, 0, 243, 0, -15536, 0, 242, 0, 244, 0, -5536, 0, 254, 0, 255, 0, 4464, 1, 252, 0, 253};
char *g_voice_computer_access = "fe090081.vac";
char *g_voice_computer_ready = "fe090082.vac";
char *g_voice_computer_impaired = "fe0900aa.vac";
char *g_voice_computer_offline = "fe090098.vac";
int g_computer_init_done;
Computer *g_computer_screen;
NewwinsWindow *g_computer_hilite_entry;
NewwinsButton *g_computer_list_up_button;
NewwinsButton *g_computer_list_down_button;
NewwinsButton *g_computer_text_up_button;
NewwinsButton *g_computer_text_down_button;
