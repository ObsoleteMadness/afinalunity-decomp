/** @file computer.cpp */

#define NOPROTO_computer_on_exit
#define NOPROTO_computer_on_astrogation
#define NOPROTO_computer_on_list_up
#define NOPROTO_computer_on_list_down
#define NOPROTO_computer_on_first_idle
#define NOPROTO_computer_on_set_course
#define NOPROTO_computer_on_text_up
#define NOPROTO_computer_on_text_down
#define NOPROTO_computer_select_database_entry
#define NOPROTO_computer_paint
#define NOPROTO_computer_highlight_row
#define NOPROTO_computer_set_entry_hidden
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_computer_index_page_lines
#define NOPROTO_computer_draw_database_heading
#define NOPROTO_computer_wrap_tricorder_text

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "newwins.h"
#include "resmgr.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Sprite list/manager passed to sprite_update_all. [inf] Was Ghidra DAT_0020fa10 (DOS 0x20fa10). */
#define g_sprite_list (DAT_0020fa10)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +8. [inf] Was Ghidra DAT_00210930 (DOS 0x210930). */
#define g_space_env_b (DAT_00210930)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Menu entry record currently highlighted on the computer screen (flag byte +0x14). [inf] Was Ghidra DAT_002107dc (DOS 0x2107dc). */
#define g_computer_hilite_entry (DAT_002107dc)

/** Set to 1 once computer_on_first_idle has initialised the screen. [inf] Was Ghidra DAT_002107b8 (DOS 0x2107b8). */
#define g_computer_init_done (DAT_002107b8)

/** Table of ushort-indexed entry ids (high word of each dword) hidden/shown by computer_set_entry_hidden. [inf] Was Ghidra DAT_0015a1f6 (DOS 0x15a1f6). */
#define g_computer_entry_ids (DAT_0015a1f6)

/** Computer index table, stride 0xc: field +4 (id lookup). [inf] Was Ghidra DAT_0015a290 (DOS 0x15a290). */
#define g_computer_index_table_b (DAT_0015a290)

/** Computer index table, stride 0xc: field +0 (value lookup). [inf] Was Ghidra DAT_0015a28c (DOS 0x15a28c). */
#define g_computer_index_table_a (DAT_0015a28c)

/** Rectangle field written by computer_on_set_course (starts at 0x210340; this is +2). [inf] Was Ghidra DAT_00210342 (DOS 0x210342). */
#define g_computer_rect_x0 (DAT_00210342)

/** Rectangle field written by computer_on_set_course. [inf] Was Ghidra DAT_00210346 (DOS 0x210346). */
#define g_computer_rect_y0 (DAT_00210346)

/** Rectangle field written by computer_on_set_course (word pair at +0 and +2). [inf] Was Ghidra DAT_00210348 (DOS 0x210348). */
#define g_computer_rect_x1 (DAT_00210348)

/** Rectangle field written by computer_on_set_course. [inf] Was Ghidra DAT_0021034c (DOS 0x21034c). */
#define g_computer_rect_y1 (DAT_0021034c)

/** Non-zero once the computer rectangle has been set. [inf] Was Ghidra DAT_00210350 (DOS 0x210350). */
#define g_computer_rect_valid (DAT_00210350)

/** Menu button record A (flags at +0x14/+0x15) toggled by the computer screen. [inf] Was Ghidra DAT_002107e8 (DOS 0x2107e8). */
#define g_computer_button_a (DAT_002107e8)

/** Menu button record B. [inf] Was Ghidra DAT_002107ec (DOS 0x2107ec). */
#define g_computer_button_b (DAT_002107ec)

/** Menu button record C (set in computer_create_buttons/56172). [inf] Was Ghidra DAT_002107e0 (DOS 0x2107e0). */
#define g_computer_button_c (DAT_002107e0)

/** Menu button record D. [inf] Was Ghidra DAT_002107e4 (DOS 0x2107e4). */
#define g_computer_button_d (DAT_002107e4)

/** Rectangle record passed to awayteam_35064 in computer_draw_list. [inf] Was Ghidra DAT_0015a1e8 (DOS 0x15a1e8). */
#define g_computer_rect_table (DAT_0015a1e8)
undefined4 computer_on_exit(void);
undefined4 computer_on_astrogation(void);
undefined4 computer_on_list_up(void);
undefined4 computer_on_list_down(void);
undefined4 computer_on_first_idle(void);

int crt_rand(...);
int runtime_b0dcd(...);
int runtime_b1123(...);
int runtime_b1b79(...);
int runtime_b2daa(...);
int runtime_b55b8(...);
undefined4 computer_on_set_course(void);
undefined4 computer_on_text_up(void);
undefined4 computer_on_text_down(void);
undefined4 computer_select_database_entry(int param_1,int param_2);
undefined4 computer_paint(void);
void computer_highlight_row(int param_1,short param_2,char param_3);
void computer_set_entry_hidden(int computer,undefined4 entry_id,char hidden);
void *resmgr_entry_ptr(int res, short idx);

struct ComputerDbEntry;
struct Computer;
void computer_index_page_lines(Computer *self,ComputerDbEntry *entry);

/** Handler record passed to newwins_add_item (3 click, 8 paint, 10 idle). */
struct ComputerWindowEvent {
  char type;
  char pad_01[11];
  int arg;
  void *handler;
};

/** One visible row of the database list on the left of the computer screen (8 bytes). */
struct ComputerRow {
  ComputerDbEntry *entry;  /**< Database entry shown in the row; 0 when the row is empty. */
  char has_children;       /**< Copy of the entry's first byte: the entry is a folder. */
  char visible;            /**< The row is drawn and can be selected. */
  char is_child;           /**< The row belongs to the open folder (compact font), not to the heading path. */
  char pad;
};

/** A computer.db entry. The four pointers are file offsets until computer_link_database relocates them. */
struct ComputerDbEntry {
  short child_count;       /**< Number of child pointers after the header. */
  unsigned char hidden : 1;        /**< Not listed (undiscovered, or lost to computer damage). */
  unsigned char has_picture : 1;
  unsigned char has_position : 1;  /**< `picture` is the text of a map position ("set course"). */
  unsigned char unknown_08 : 1;
  char flags_hi;
  char *title;
  char *heading;
  char *description;
  short *picture;          /**< Picture (width, height, pixels), or the map position text when flag 4 is set. */
  ComputerDbEntry *children[1];
};

/** A line of the wrapped entry text. */
struct ComputerTextLine {
  short length;
  short pad;
  char *text;
};

/** A tricorder reading recorded in the computer. */
struct ComputerReading {
  int arg;
  int id;
};

/** The ship's computer screen (COMPSTAT state from 0x12c). */
struct Computer {
  ComputerDbEntry *entry;  /**< Entry whose text is shown. */
  void **bitmaps;          /**< compute1.pic bitmap table. */
  short bitmap_count;
  short list_scroll;       /**< First child of the open folder that is listed. */
  short list_scroll_max;
  short pad_0e;
  short text_scroll;       /**< First body line shown. */
  short body_lines;
  int text_rows;           /**< Body lines that fit on the page. */
  int sound_18;
  void *select_sound;
  int exit_sound;
  int pad_24;
  int *database;           /**< computer.db as loaded. */
  char *entries;           /**< Start of the entry records; entry offsets are relative to it. */
  short text_y;
  short heading_lines;
  short selected_row;      /**< Highlighted row, or -1. */
  short pad_36;
  int entry_count;
  int *entry_offsets;
  int pad_40;
  ComputerTextLine *lines; /**< Heading lines, then body lines, of the shown entry. */
  char pad_48[0x68];
  MrgFile *picture_archive; /**< Open compute1.pic archive. */
  ComputerRow rows[15];
  unsigned char hidden[0x100]; /**< One bit per entry: hidden from the player. */
  int reading_count;
  ComputerReading readings[35];
  int saved_348;
  int saved_34c;
  char greeted;            /**< The access greeting has been played. */
  char pad_351[3];
  int damage_percent;      /**< Computer system condition, 0-100. */
};

/** The computer screen being shown. [asm] DOS 0x2107d8. */
#define g_computer (*(Computer **)&DAT_002107d8)

/** Destination picked with "set course" (sector x, y, z and position). [asm] DOS 0x210344. */
#define g_computer_course ((short *)((char *)&g_computer_rect_x0 + 2))

/** @brief Constructor: loads the initial COMPSTAT state (hidden-entry bits and recorded readings).
 *  @note [asm] DOS VA 0x54d35, 87 bytes. */
Computer *computer_init_state(Computer *self)
{
  int size;
  void *state;

  state = (void *)resmgr_2160c("COMPSTAT",(SCRIPT *)&size);
  memcpy(self->hidden,state,0x21c);
  resmgr_free((Menu *)state);
  return self;
}

/** @brief "Exit" button: closes the computer screen with result 1.
 *  @note [asm] DOS VA 0x54d8c, 51 bytes. */
undefined4 computer_on_exit(void)
{
  sounds_play_sample(g_computer->exit_sound,adminmnu_get_dat_102ac4());
  return 1;
}

/** @brief Third button: closes the computer screen with result 3 (computer_run returns screen 7).
 *  @note [asm] DOS VA 0x54eea, 51 bytes. */
undefined4 computer_on_astrogation(void)
{
  sounds_play_sample(g_computer->exit_sound,adminmnu_get_dat_102ac4());
  return 3;
}

/** @brief Scrolls the database list up one row.
 *  @note [asm] DOS VA 0x54f1d, 96 bytes. */
undefined4 computer_on_list_up(void)
{
  if (g_computer->list_scroll > 0) {
    g_computer->list_scroll -= 1;
  }
  computer_list_children(g_computer);
  sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
  return 0xfffffffc;
}

/** @brief Scrolls the database list down one row.
 *  @note [asm] DOS VA 0x54f7d, 102 bytes. */
undefined4 computer_on_list_down(void)
{
  if (g_computer->list_scroll < g_computer->list_scroll_max) {
    g_computer->list_scroll += 1;
  }
  computer_list_children(g_computer);
  sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
  return 0xfffffffc;
}

/** @brief Idle handler: plays the access greeting and runs the background game updates; guarded against re-entry.
 *  @note [asm] DOS VA 0x556ba, 105 bytes. */
undefined4 computer_on_first_idle(void)
{
  if (g_computer_init_done == 0) {
    g_computer_init_done = 1;
    computer_play_greeting(g_computer);
    awayteam_3bc19(1);
    if (g_player_ship != 0) {
      gl_update_ship_power(g_player_ship);
    }
    g_computer_init_done = 0;
  }
  return 0xffffffff;
}

/** @brief Frees the text line index and computer.db.
 *  @note [asm] DOS VA 0x55bf5. */
void computer_free_database(Computer *self)
{
  if (self->lines != 0) {
    util_free(self->lines);
  }
  if (self->database != 0) {
    resmgr_free((Menu *)self->database);
    self->database = 0;
  }
}

/** @brief Reveal the database entry selected by a script index.
 *  @note DOS VA 0x572c9, 47 bytes. */
void computer_show_indexed_entry(undefined4 computer,int script_index)
{
  computer_set_entry_hidden(computer,*(int *)(&g_computer_entry_ids + script_index * 2) >> 0x10,0);
}

/** @brief Hide the database entry selected by a script index.
 *  @note DOS VA 0x572f8, 50 bytes. */
void computer_hide_indexed_entry(undefined4 computer,int script_index)
{
  computer_set_entry_hidden(computer,*(int *)(&g_computer_entry_ids + script_index * 2) >> 0x10,1);
}

/** @brief Record a script-selected reading and release its temporary sprite.
 *  @note DOS VA 0x5732a, 87 bytes. */
void computer_record_indexed_reading(undefined4 computer,int script_index)
{
  undefined4 reading_id;
  void *reading_sprite;
  
  reading_id = computer_reading_of_entry(*(int *)(&g_computer_entry_ids + script_index * 2) >> 0x10);
  reading_sprite = computer_record_reading(computer,reading_id);
  sprite_free(reading_sprite,"..\\astro\\computer.cpp",0x67f);
}

/** @brief Frees the selection sound loaded by computer_load_sounds.
 *  @note Mac TrekGame.ppc: 0x1151e8.
 *  @note [asm] DOS VA 0x575b9, 31 bytes. */
void computer_free_sounds(Computer *self)
{
  sound_free_sample((Menu *)self->select_sound);
}

extern char * PTR_s_fe090081_vac_0015a42c;
extern char * PTR_s_fe090082_vac_0015a430;
extern char * PTR_s_fe090098_vac_0015a438;
extern char * PTR_s_fe0900aa_vac_0015a434;
/** @brief On the first call per visit, speaks the access greeting (its wording depends on the computer's condition) and starts the ambience track.
 *  @note [asm] DOS VA 0x5785a. */
void computer_play_greeting(Computer *self)
{
  if (*(signed char *)&self->greeted == (signed char)0) {
    self->greeted = 1;
    if (self->damage_percent != 0) {
      voice_play(PTR_s_fe090081_vac_0015a42c,1);
    }
    cpputils_wait_ticks(0x3c);
    if (self->damage_percent == 100) {
      voice_play(PTR_s_fe090082_vac_0015a430,1);
    }
    else if (self->damage_percent == 0) {
      voice_play(PTR_s_fe090098_vac_0015a438,1);
    }
    else {
      voice_play(PTR_s_fe0900aa_vac_0015a434,1);
    }
    sounds_load_ambient_track("compute.rac",1,0x19740,0x3fff);
  }
}

/** @brief Number of an entry's children that are not hidden.
 *  @note [asm] DOS VA 0x57915, 87 bytes. */
int computer_count_visible_children(Computer *self,ComputerDbEntry *entry)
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

/** 35 (reading, folder, entry) ID triples linking tricorder readings to computer.db. [asm] DOS 0x15a288. */
#define g_computer_reading_table ((int *)((char *)&g_computer_index_table_a - 4))

/** @brief Maps a tricorder reading ID to its computer database entry ID (-1 and a fatal error if unknown).
 *  @note [asm] DOS VA 0x54ba8, 109 bytes. */
int computer_entry_of_reading(int reading_id)
{
  int i;

  for (i = 0; i < 0x23; i++) {
    if (g_computer_reading_table[i * 3] == reading_id) {
      return g_computer_reading_table[i * 3 + 2];
    }
  }
  sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  return -1;
}

/** @brief Maps a tricorder reading ID to its computer database folder ID (-1 and a fatal error if unknown).
 *  @note [asm] DOS VA 0x54c15, 109 bytes. */
int computer_folder_of_reading(int reading_id)
{
  int i;

  for (i = 0; i < 0x23; i++) {
    if (g_computer_reading_table[i * 3] == reading_id) {
      return g_computer_reading_table[i * 3 + 1];
    }
  }
  sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  return -1;
}

/** @brief Maps a computer database entry ID back to its tricorder reading ID (-1 and a fatal error if unknown).
 *  @note [asm] DOS VA 0x54c82, 109 bytes. */
int computer_reading_of_entry(int entry_id)
{
  int i;

  for (i = 0; i < 0x23; i++) {
    if (g_computer_reading_table[i * 3 + 2] == entry_id) {
      return g_computer_reading_table[i * 3];
    }
  }
  sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  return -1;
}

/** @brief Returns 1 if param_2 is a valid reading ID in the computer index table, 0 otherwise.
 *  @see docs/engine/vm-functions.md
 *  @note [asm] DOS VA 0x54cef, 70 bytes. */
undefined1 computer_54cef(undefined4 param_1,int param_2)
{
  int idx;

  for (idx = 0; idx < 0x23; idx++) {
    if (g_computer_reading_table[idx * 3] == param_2) {
      return 1;
    }
  }
  return 0;
}

/** @brief "Set course" button: reads the five numbers of the entry's map position into g_computer_course and closes the screen.
 *  @note [asm] DOS VA 0x54dbf, 299 bytes. */
undefined4 computer_on_set_course(void)
{
  sounds_play_sample(g_computer->exit_sound,adminmnu_get_dat_102ac4());
  if (g_computer->entry->has_position) {
    int sector_x;
    int sector_y;
    int sector_z;
    int pos_x;
    int pos_y;
    char *text;

    text = (char *)g_computer->entry->picture;
    sector_x = runtime_b55b8(text);
    while (*text != ' ') text++;
    text++;
    sector_y = runtime_b55b8(text);
    while (*text != ' ') text++;
    text++;
    sector_z = runtime_b55b8(text);
    while (*text != ' ') text++;
    text++;
    pos_x = runtime_b55b8(text);
    while (*text != ' ') text++;
    text++;
    pos_y = runtime_b55b8(text);
    g_computer_course[0] = sector_x;
    g_computer_course[1] = sector_y;
    g_computer_course[2] = sector_z;
    g_computer_course[3] = pos_x;
    g_computer_course[4] = pos_y;
    g_computer_rect_valid = 1;
  }
  return 2;
}

/** @brief Scrolls the entry text up by one line and updates the scroll buttons.
 *  @note [asm] DOS VA 0x54fe3, 171 bytes. */
undefined4 computer_on_text_up(void)
{
  sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
  if (g_computer->text_scroll > 0) {
    g_computer->text_scroll -= 1;
    computer_draw_entry(g_computer,g_computer->entry);
    if (g_computer->text_scroll == 0) {
      *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
    }
    else {
      *(byte *)(g_computer_button_a + 0x15) &= 0xef;
      *(byte *)(g_computer_button_a + 0x14) |= 4;
    }
    *(byte *)(g_computer_button_b + 0x15) &= 0xef;
    *(byte *)(g_computer_button_b + 0x14) |= 4;
  }
  else {
    *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
  }
  return 0xfffffffc;
}

/** @brief Scrolls the entry text down by one line and updates the scroll buttons.
 *  @note [asm] DOS VA 0x5508e, 209 bytes. */
undefined4 computer_on_text_down(void)
{
  sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
  if (g_computer->text_scroll <= g_computer->body_lines - g_computer->text_rows) {
    g_computer->text_scroll += 1;
    computer_draw_entry(g_computer,g_computer->entry);
    if (g_computer->text_scroll > g_computer->body_lines - g_computer->text_rows) {
      *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
    }
    else {
      *(byte *)(g_computer_button_b + 0x15) &= 0xef;
      *(byte *)(g_computer_button_b + 0x14) |= 4;
    }
    *(byte *)(g_computer_button_a + 0x15) &= 0xef;
    *(byte *)(g_computer_button_a + 0x14) |= 4;
  }
  else {
    *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
  }
  return 0xfffffffc;
}

/** @brief Plays the selection sound, redraws the selected button, and selects its database entry.
 *  @note DOS VA 0x5515f, 238 bytes. */
undefined4 computer_select_database_entry(int button,int selection)

{
  
  sounds_play_sample(*(undefined4 *)(DAT_002107d8 + 0x1c),adminmnu_get_dat_102ac4());
  awayteam_329bc((*(int *)(button + 0x1e) >> 0x10) + ((*(int *)(button + 0x22) >> 0x10) - (*(int *)(button + 0x1e) >> 0x10)) / 2, (*(int *)(button + 0x20) >> 0x10) + ((*(int *)(button + 0x24) >> 0x10) - (*(int *)(button + 0x20) >> 0x10)) / 2,**(undefined4 **)(DAT_002107d8 + 4));
  awayteam_update_span_bounds (*(int *)(button + 0x1e) >> 0x10,*(int *)(button + 0x20) >> 0x10, *(int *)(button + 0x22) >> 0x10,*(int *)(button + 0x24) >> 0x10);
  computer_select_row(DAT_002107d8,*(int *)(selection + 10) >> 0x10);
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
  return 0xfffffffe;
}

/** @brief Creates the 15 list-row hit areas, the four scroll buttons and the exit / set course / astrogation buttons.
 *  @note [asm] DOS VA 0x5524d, 1033 bytes. */
void computer_create_buttons(undefined4 window)
{
  ComputerWindowEvent event;
  void *button;
  int i;

  for (i = 0; i < 0xf; i++) {
    button = new("..\\astro\\computer.cpp",0x212) NewwinsWindow((void *)window,0x12,i * 0x17 + 0x38,0x9e,i * 0x17 + 0x4d,0);
    event.type = 3;
    event.arg = i;
    event.handler = (void *)computer_select_database_entry;
    newwins_add_item(button,&event);
  }
  g_computer_button_c = (undefined4)new("..\\astro\\computer.cpp",0x216) NewwinsButton((void *)window,0x3d,0x19c,0x76,0x1b8,(long)g_computer->bitmaps[2],(long)g_computer->bitmaps[3],(long)g_computer->bitmaps[12],(void *)computer_on_list_up);
  g_computer_button_d = (undefined4)new("..\\astro\\computer.cpp",0x219) NewwinsButton((void *)window,0x3d,0x1b8,0x76,0x1d4,(long)g_computer->bitmaps[4],(long)g_computer->bitmaps[5],(long)g_computer->bitmaps[13],(void *)computer_on_list_down);
  g_computer_button_a = (undefined4)new("..\\astro\\computer.cpp",0x21c) NewwinsButton((void *)window,0xd9,0x19c,0x112,0x1b8,(long)g_computer->bitmaps[2],(long)g_computer->bitmaps[3],(long)g_computer->bitmaps[12],(void *)computer_on_text_up);
  g_computer_button_b = (undefined4)new("..\\astro\\computer.cpp",0x21f) NewwinsButton((void *)window,0xd9,0x1b8,0x112,0x1d4,(long)g_computer->bitmaps[4],(long)g_computer->bitmaps[5],(long)g_computer->bitmaps[13],(void *)computer_on_text_down);
  button = new("..\\astro\\computer.cpp",0x223) NewwinsButton((void *)window,0x1ea,0x172,0x25a,0x190,(long)g_computer->bitmaps[6],(long)g_computer->bitmaps[7],0,(void *)computer_on_exit);
  button = new("..\\astro\\computer.cpp",0x224) NewwinsButton((void *)window,0x1ea,0x192,0x25a,0x1b0,(long)g_computer->bitmaps[8],(long)g_computer->bitmaps[9],0,(void *)computer_on_set_course);
  button = new("..\\astro\\computer.cpp",0x226) NewwinsButton((void *)window,0x1ea,0x1b2,0x25a,0x1d0,(long)g_computer->bitmaps[10],(long)g_computer->bitmaps[11],0,(void *)computer_on_astrogation);
}

/** @brief Paint handler: redraws the list, the shown entry's text and the whole screen area.
 *  @note [asm] DOS VA 0x55656, 100 bytes. */
undefined4 computer_paint(void)
{
  computer_draw_list(g_computer);
  if (g_computer->entry != 0) {
    computer_draw_entry(g_computer,g_computer->entry);
  }
  awayteam_update_span_bounds(0,0,g_screen_width - 1,g_screen_height - 1);
  return 0xffffffff;
}

/** @brief Runs the computer screen until a button closes it.
 *  @return the next screen: 0 exit, 4 or 0x104 astrogation (0x104 with a course set), 7, or 0x102.
 *  @note [asm] DOS VA 0x55723, 677 bytes. */
short computer_run(Computer *self,undefined4 param_2,undefined4 param_3)
{
  ComputerWindowEvent event;
  int result;
  int idle_item;
  int start_clock;

  g_computer_hilite_entry = (undefined4)new("..\\astro\\computer.cpp",0x25b) NewwinsWindow(&g_main_window,0,0,g_screen_width - 1,g_screen_height - 1,0);
  event.type = 8;
  event.arg = 0;
  event.handler = (void *)computer_paint;
  newwins_add_item(g_computer_hilite_entry,&event);
  computer_load_bitmaps(self);
  cpputils_show_picture("compupnl.ast",3);
  awayteam_update_span_bounds(0,0,g_screen_width - 1,g_screen_height - 1);
  self->damage_percent = damage_6f508(0);
  computer_load_sounds(self);
  computer_load_database(self);
  computer_link_database(self);
  computer_create_buttons(g_computer_hilite_entry);
  computer_reset_list(self,param_2,param_3);
  event.type = 10;
  event.arg = 0;
  event.handler = (void *)computer_on_first_idle;
  idle_item = newwins_add_item(g_computer_hilite_entry,&event);
  computer_draw_entry(self,self->rows[0].entry);
  self->greeted = 0;
  start_clock = g_game_clock;
  result = newwins_run_window_events(g_computer_hilite_entry,2);
  int elapsed = g_game_clock - start_clock;
  g_game_clock = start_clock;
  sprite_2754c(&g_sprite_list,elapsed);
  newwins_remove_item(g_computer_hilite_entry,idle_item);
  self->entry = 0;
  computer_free_database(self);
  computer_free_bitmaps(self);
  computer_free_sounds(self);
  sounds_set_channel_mode(2,3);
  sounds_enable_ambient(0);
  delete (NewwinsWindow *)g_computer_hilite_entry;
  switch (result) {
  case 1:
    return 0;
  case 2:
    if (g_computer_rect_valid != 0) {
      return 0x104;
    }
    return 4;
  case 3:
    return 7;
  case 4:
    return 0x102;
  default:
    return 0;
  }
}

/** @brief LoadComputerBitmaps: opens compute1.pic and builds the bitmap pointer table.
 *  @note [asm] DOS VA 0x559c8, 262 bytes. */
void computer_load_bitmaps(Computer *self)
{
  short i;

  self->picture_archive = new("..\\astro\\computer.cpp",0x2ba) MrgFile("compute1.pic");
  self->bitmap_count = phasanim_42d80(self->picture_archive);
  self->bitmaps = (void **)util_alloc_zeroed_b(self->bitmap_count << 2,"..\\astro\\computer.cpp",0x2bf);
  if (self->bitmaps == 0) {
    sttng_fatal_error(6,"LOADCOMPUTERBITMAPS() - BMTABLE",config_error_exit_code());
  }
  for (i = 0; i < self->bitmap_count; i++) {
    self->bitmaps[i] = resmgr_entry_ptr((int)self->picture_archive,i);
  }
}

/** @brief Frees the computer screen's bitmap archive and pointer table.
 *  @note [asm] DOS VA 0x55ace, 129 bytes. */
void computer_free_bitmaps(Computer *self)
{
  if (self->picture_archive != 0) {
    delete self->picture_archive;
    self->picture_archive = 0;
  }
  if (self->bitmaps != 0) {
    util_free(self->bitmaps);
    self->bitmaps = 0;
  }
}

/** @brief Loads computer.db and allocates the text line index (0x400 lines).
 *  @note [asm] DOS VA 0x55b4f, 166 bytes. */
void computer_load_database(Computer *self)
{
  int size;

  self->database = (int *)resmgr_2160c("computer.db",(SCRIPT *)&size);
  self->lines = (ComputerTextLine *)util_alloc_zeroed_b(0x2000,"..\\astro\\computer.cpp",0x2ed);
  if (self->lines == 0) {
    sttng_fatal_error(6,"ALLOCATELINES()",config_error_exit_code());
  }
  self->entry_count = *self->database;
  self->entry_offsets = self->database + 1;
  self->entries = (char *)(self->database + 1) + (self->entry_count + 1) * 4;
}

/** @brief Draws a list row's title in upper case, clipped to the list width; the open folder's child marker is underlined.
 *
 *  A heading row uses the large font at text_y; a child row uses the compact font, indented by 5.
 *  Accented letters (code page 437) map to the few accented capitals the font has.
 *  @note [asm] DOS VA 0x55c3e, 979 bytes. */
void computer_draw_database_heading(Computer *self,int row,char *text,ComputerRow *item)
{
  int width;
  int bottom;
  unsigned char *p;
  int left;
  unsigned char title[128];

  awayteam_save_draw_state();
  strcpy((char *)title,text);
  if (!item->is_child) {
    self->text_y = row * 5 + 0x19;
    left = self->text_y;
    awayteam_select_font(2);
  }
  else {
    left = self->text_y + 5;
    awayteam_select_font(3);
  }
  p = title;
  while (*p) {
    if (*(int *)p & 0x80) {
      switch (*p) {
      case 0x82: *p++ = 0x45; break;
      case 0x8a: *p++ = 0x45; break;
      case 0x88: *p++ = 0x45; break;
      case 0x85: *p++ = 0x41; break;
      case 0x83: *p++ = 0x41; break;
      case 0x8c: *p++ = 0x49; break;
      case 0x81: *p++ = 0x9a; break;
      case 0x8b: *p++ = 0x49; break;
      case 0x87: *p++ = 0x80; break;
      case 0x93: *p++ = 0x4f; break;
      case 0x96: *p++ = 0x55; break;
      case 0x97: *p++ = 0x55; break;
      case 0x84: *p++ = 0x8e; break;
      case 0x94: *p++ = 0x99; break;
      default: p++; break;
      }
    }
    else {
      *p++ = toupper((signed char)*p);
    }
  }
  if (item->has_children && item->is_child) {
    bottom = (short)row * 0x17 + 0x44;
    awayteam_clip_rect_contains(0xa1,bottom,0xa4,bottom - 3,0xff);
    awayteam_clip_rect_contains(0xa1,bottom - 6,0xa4,bottom - 3,0xff);
  }
  width = 0xa1 - left - 2;
  fvfaudio_16824((Menu *)title,width);
  awayteam_33e06(left,(short)row * 0x17 + 0x3d,(Menu *)title);
  awayteam_restore_draw_state();
}

/** @brief Shows the database root: row 0 is the root entry, the rows below list its visible children.
 *  @note [asm] DOS VA 0x56011, 353 bytes. */
void computer_reset_list(Computer *self,undefined4 param_2,undefined4 param_3)
{
  ComputerDbEntry *root;
  ComputerDbEntry *child;
  short i;
  short row;

  self->selected_row = 0;
  self->list_scroll = 0;
  self->list_scroll_max = 0;
  root = (ComputerDbEntry *)self->entries;
  self->rows[0].entry = root;
  self->rows[0].has_children = 1;
  self->rows[0].visible = 1;
  self->rows[0].is_child = 0;
  for (i = 1; i < (short)0xf; i++) {
    self->rows[i].entry = 0;
    self->rows[i].has_children = 0;
    self->rows[i].visible = 0;
    self->rows[i].is_child = 0;
  }
  row = 1;
  for (i = 0; i < root->child_count; i++) {
    child = root->children[i];
    if (!child->hidden) {
      self->rows[row].entry = root->children[i];
      self->rows[row].has_children = *(char *)child;
      self->rows[row].visible = 1;
      self->rows[row++].is_child = 1;
    }
  }
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
}

/** @brief Draws the 15 list rows, enables or disables the scroll buttons, and highlights the selected row.
 *  @note [asm] DOS VA 0x56172, 583 bytes. */
void computer_draw_list(Computer *self)
{
  char *title;
  ComputerRow *row;
  short i;

  cpputils_fill_rect(0xe,0x2e,0xa7,0x34,0x80);
  awayteam_update_span_bounds(0xe,0x2e,0xa7,0x34);
  awayteam_35064(&g_computer_rect_table);
  for (i = 0; i < (short)0xf; i++) {
    cpputils_fill_rect(0xf,i * 0x17 + 0x37,0xa7,i * 0x17 + 0x4c,0x80);
    awayteam_update_span_bounds(0xf,i * 0x17 + 0x37,0xa7,i * 0x17 + 0x4c);
    row = &self->rows[i];
    if (row->visible) {
      if (!(*(int *)((char *)row->entry + 2) & 0xc)) {
        title = row->entry->title;
      }
      else {
        ComputerDbEntry *entry;
        entry = row->entry;
        title = entry->title;
      }
      computer_draw_database_heading(self,i,title,row);
    }
  }
  if (g_computer->list_scroll == 0) {
    *(ushort *)(g_computer_button_c + 0x14) |= 0x1004;
  }
  else {
    *(byte *)(g_computer_button_c + 0x15) &= 0xef;
    *(byte *)(g_computer_button_c + 0x14) |= 4;
  }
  if (g_computer->list_scroll < g_computer->list_scroll_max) {
    *(byte *)(g_computer_button_d + 0x15) &= 0xef;
    *(byte *)(g_computer_button_d + 0x14) |= 4;
  }
  else {
    *(ushort *)(g_computer_button_d + 0x14) |= 0x1004;
  }
  if (self->selected_row != -1) {
    computer_highlight_row((int)self,self->selected_row,1);
    if (g_computer->text_scroll == 0) {
      *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
    }
    else {
      *(byte *)(g_computer_button_a + 0x15) &= 0xef;
      *(byte *)(g_computer_button_a + 0x14) |= 4;
    }
    if (g_computer->text_scroll <= g_computer->body_lines - g_computer->text_rows) {
      *(byte *)(g_computer_button_b + 0x15) &= 0xef;
      *(byte *)(g_computer_button_b + 0x14) |= 4;
    }
    else {
      *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
    }
  }
  else {
    *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
    *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
  }
  awayteam_update_span_bounds(0xf,0x37,0xa7,0x18e);
}

/** @brief Selects a list row: a heading reopens that folder, a folder row opens it below the path, an entry row is highlighted. Shows the entry's text.
 *  @note [asm] DOS VA 0x563b9, 1024 bytes. */
void computer_select_row(Computer *self,short row)
{
  ComputerDbEntry *folder;
  ComputerDbEntry *child;
  int next;
  ComputerDbEntry *entry;
  int i;
  short parent;

  if (self->rows[row].visible) {
    if (self->selected_row != -1) {
      computer_highlight_row((int)self,self->selected_row,0);
      self->selected_row = -1;
    }
    if (!self->rows[row].is_child) {
      self->selected_row = row;
      self->list_scroll = 0;
      for (i = row + 1; i < 0xf; i++) {
        self->rows[i].entry = 0;
        self->rows[i].has_children = 0;
        self->rows[i].visible = 0;
        self->rows[i].is_child = 0;
      }
      entry = self->rows[row].entry;
      next = row + 1;
      if (computer_count_visible_children(self,entry) + next - 1 < 0xf) {
        self->list_scroll_max = 0;
      }
      else {
        self->list_scroll_max = next + computer_count_visible_children(self,entry) - 0xf;
      }
      for (i = 0; i < entry->child_count; i++) {
        if (next < 0xf) {
          child = entry->children[i];
          if (!child->hidden) {
            self->rows[next].entry = entry->children[i];
            self->rows[next].visible = 1;
            self->rows[next].has_children = *(char *)child;
            self->rows[next++].is_child = 1;
          }
        }
      }
    }
    else if (self->rows[row].has_children) {
      self->list_scroll = 0;
      folder = self->rows[row].entry;
      parent = row;
      while (self->rows[parent].is_child) parent--;
      for (i = parent + 1; i < 0xf; i++) {
        self->rows[i].entry = 0;
        self->rows[i].has_children = 0;
        self->rows[i].visible = 0;
        self->rows[i].is_child = 0;
      }
      parent++;
      self->selected_row = parent;
      self->rows[parent].entry = folder;
      self->rows[parent].has_children = 1;
      self->rows[parent].visible = 1;
      self->rows[parent].is_child = 0;
      entry = self->rows[parent].entry;
      next = parent + 1;
      if (computer_count_visible_children(self,entry) + next - 1 < 0xf) {
        self->list_scroll_max = 0;
      }
      else {
        self->list_scroll_max = next + computer_count_visible_children(self,entry) - 0xf;
      }
      for (i = 0; i < entry->child_count; i++) {
        if (next < 0xf) {
          child = entry->children[i];
          if (!child->hidden) {
            self->rows[next].entry = entry->children[i];
            self->rows[next].visible = 1;
            self->rows[next].has_children = *(char *)child;
            self->rows[next++].is_child = 1;
          }
        }
      }
    }
    else {
      self->selected_row = row;
    }
    entry = self->rows[self->selected_row].entry;
    if (entry->heading != 0) {
      computer_draw_entry(self,entry);
    }
  }
}

/** @brief Draws an entry's page: centred heading lines, the picture if it has one, then the body lines from the scroll position.
 *  @note [asm] DOS VA 0x567b9, 749 bytes. */
void computer_draw_entry(Computer *self,ComputerDbEntry *entry)
{
  char line[256];
  char *text;
  short y;
  short length;
  short i;

  awayteam_save_draw_state();
  awayteam_select_font(2);
  if (entry != self->entry) {
    self->entry = entry;
    computer_index_page_lines(self,entry);
  }
  cpputils_fill_rect(0xc4,0x37,0x27f,0x164,0x80);
  awayteam_update_span_bounds(0xc4,0x37,0x27f,0x164);
  y = 0x3e;
  i = 0;
  while (i < self->heading_lines && y < 0x156) {
    text = self->lines[i].text;
    length = self->lines[i].length;
    runtime_b2daa(line,text,length);
    line[length] = 0;
    astgrid_draw_centered_text(0x19f,y,(Menu *)line);
    y += 0x11;
    i++;
  }
  if (entry->has_picture) {
    short left;
    short height;
    short width;
    short *picture;
    short *image;

    y += 10;
    image = entry->picture;
    picture = image;
    width = picture[0];
    height = picture[1];
    left = 0x19f - width / 2;
    awayteam_32b99(left,y,image);
    awayteam_update_span_bounds(left,y,left + width,y + height);
    y += height + 10;
    g_computer->text_rows = 0x10 - (height + 8) / 0x11;
  }
  else {
    g_computer->text_rows = 0x10;
    y += 0x11;
  }
  i = self->text_scroll;
  while (i < self->body_lines && y < 0x156) {
    text = self->lines[i + self->heading_lines].text;
    length = self->lines[i + self->heading_lines].length;
    runtime_b2daa(line,text,length);
    line[length] = 0;
    awayteam_33e06(200,y,(Menu *)line);
    y += 0x11;
    i++;
  }
  awayteam_restore_draw_state();
  awayteam_update_span_bounds(0xc0,0x37,0x280,0x166);
}

/** @brief Splits an entry's heading and description into lines of at most 53 characters (broken at a space), as pointers into the entry.
 *
 *  A word longer than a line is never split: the backward scan for a space has no lower bound, as in the original.
 *  @note [asm] DOS VA 0x56aa6, 680 bytes. */
void computer_index_page_lines(Computer *self,ComputerDbEntry *entry)
{
  char *body;
  char *line;
  char *scan;
  char *heading;
  int remaining;
  short length;

  self->text_scroll = 0;
  self->body_lines = 0;
  self->heading_lines = 0;
  heading = entry->heading;
  line = heading;
  remaining = strlen(heading);
  line = heading;
  while (remaining != 0 && self->heading_lines < (short)0x400) {
    while (*line == ' ' || (signed char)*line == '\r') {
      line++;
      remaining--;
    }
    scan = line;
    length = 0;
    if (*scan) {
      do {
        length++;
        scan++;
      } while ((signed char)*scan != '\r' && length < 0x35 && (signed char)*scan != 0);
    }
    if (length == 0x35) {
      while (*scan != ' ' && (signed char)*scan != 0) {
        scan--;
        length--;
      }
    }
    self->lines[self->heading_lines].length = length;
    self->lines[self->heading_lines++].text = line;
    line += length;
    remaining -= length;
  }
  body = entry->description;
  line = body;
  remaining = strlen(body);
  line = body;
  while (remaining != 0 && self->body_lines + self->heading_lines < 0x400) {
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
      } while ((signed char)*scan != '\r' && length < 0x35 && (signed char)*scan != 0);
      if (length == 0x35) {
        while (*scan != ' ' && (signed char)*scan != 0) {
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
    self->lines[self->heading_lines + self->body_lines].length = length;
    self->lines[self->body_lines++ + self->heading_lines].text = line;
    line += length;
    remaining -= length;
  }
}

/** @brief Splits an entry's heading and description into freshly allocated line strings for the tricorder display.
 *  @param pixel_width text width; a character is 8 pixels wide.
 *  @return a null-terminated array of lines (at most 320 with the terminator; the original does not check).
 *  @note [asm] DOS VA 0x56d4e, 815 bytes. */
void *computer_wrap_tricorder_text(Computer *self,ComputerDbEntry *entry,int pixel_width)
{
  char *line;
  char buffer[256];
  char *scan;
  char *lines[320];
  int remaining;
  short length;
  char *body;
  int count;
  void *result;

  count = 0;
  char *heading = entry->heading;
  line = heading;
  remaining = strlen(heading);
  line = heading;
  while (remaining != 0) {
    while (*line == ' ' || (signed char)*line == '\r') {
      line++;
      remaining--;
    }
    scan = line;
    length = 0;
    if (*scan) {
      do {
        length++;
        scan++;
      } while ((signed char)*scan != '\r' && length < pixel_width / 8 && (signed char)*scan != 0);
    }
    if (length == pixel_width / 8) {
      while (*scan != ' ' && (signed char)*scan != 0) {
        scan--;
        length--;
      }
    }
    runtime_b2daa(buffer,line,length);
    buffer[length] = 0;
    lines[count++] = util_27a08(buffer);
    line += length;
    remaining -= length;
  }
  body = entry->description;
  line = body;
  remaining = strlen(body);
  line = body;
  while (remaining != 0 && self->body_lines + self->heading_lines < 0x400) {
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
        if (*scan == ' ') unbroken = 0;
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
    runtime_b2daa(buffer,line,length);
    buffer[length] = 0;
    lines[count++] = util_27a08(buffer);
    line += length;
    remaining -= length;
  }
  lines[count++] = 0;
  result = util_alloc_zeroed_b(count * 4,"..\\astro\\computer.cpp",0x5f4);
  memcpy(result,lines,count * 4);
  return result;
}

/** @brief Draws a list row's button image, highlighted or not.
 *  @note [asm] DOS VA 0x5707d, 98 bytes. */
void computer_highlight_row(int computer,short row,char highlighted)
{
  void *unused_bitmap;

  if (highlighted) {
    awayteam_329bc(0x58,row * 0x17 + 0x42,((Computer *)computer)->bitmaps[1]);
  }
  else {
    awayteam_329bc(0x58,row * 0x17 + 0x42,((Computer *)computer)->bitmaps[0]);
  }
  unused_bitmap = ((Computer *)computer)->bitmaps[1];
}

/** @brief Refills the list rows below the heading path with the open folder's children, from the scroll position.
 *  @note [asm] DOS VA 0x570df, 410 bytes. */
void computer_list_children(Computer *self)
{
  int i;
  ComputerDbEntry *folder;
  ComputerDbEntry *child;
  int next;
  short index;
  short row;

  if (self->selected_row != -1) {
    if (self->rows[self->selected_row].is_child) {
      computer_highlight_row((int)self,self->selected_row,0);
      self->selected_row = -1;
    }
  }
  row = 0xe;
  while (self->rows[row].is_child) row--;
  for (i = row + 1; i < 0xf; i++) {
    self->rows[i].entry = 0;
    self->rows[i].has_children = 0;
    self->rows[i].visible = 0;
    self->rows[i].is_child = 0;
  }
  folder = self->rows[row].entry;
  index = self->list_scroll;
  next = row + 1;
  for (i = 0; i < folder->child_count; i++) {
    if (next < 0xf) {
      child = folder->children[index];
      if (!child->hidden) {
        self->rows[next].entry = folder->children[index];
        self->rows[next].visible = 1;
        self->rows[next].has_children = *(char *)child;
        self->rows[next++].is_child = 1;
      }
    }
    index++;
  }
}

/** @brief Update one entry's bit in the computer database visibility bitset.
 *  @note [asm] DOS VA 0x57279, 80 bytes. */
void computer_set_entry_hidden(int computer,undefined4 entry_id,char hidden)
{
  byte entry_mask;
  byte *visibility_byte;

  visibility_byte = &((byte *)(computer + 300))[(int)(short)entry_id >> 3];
  entry_mask = '\x01' << ((byte)entry_id & 7);
  if (hidden) {
    *visibility_byte = *visibility_byte | entry_mask;
  }
  else {
    *visibility_byte = *visibility_byte & ~entry_mask;
  }
}

/** @brief Marks entries hidden (by the visibility bits, or at random when the computer is damaged) and turns their file offsets into pointers.
 *  @note [asm] DOS VA 0x57381, 365 bytes. */
void computer_link_database(Computer *self)
{
  ComputerDbEntry *entry;
  int *child;
  int offset;
  int roll;
  short i;
  short k;
  char hidden;
  unsigned char bits;

  runtime_b1b79(0x139);
  for (i = 0; i < self->entry_count; i++) {
    offset = self->entry_offsets[i];
    bits = self->hidden[i >> 3];
    hidden = bits & (1 << (i & 7));
    entry = (ComputerDbEntry *)(offset + self->entries);
    if (hidden) {
      entry->hidden = 1;
    }
    else if (self->damage_percent == 100) {
      entry->hidden = 0;
    }
    else {
      roll = (int)crt_rand() % 100;
      if (roll >= self->damage_percent) {
        entry->hidden = 1;
      }
      else {
        entry->hidden = 0;
      }
    }
    if (entry->title != 0) *(int *)&entry->title += (int)self->entries;
    if (entry->heading != 0) *(int *)&entry->heading += (int)self->entries;
    if (entry->description != 0) *(int *)&entry->description += (int)self->entries;
    if (entry->picture != 0) *(int *)&entry->picture += (int)self->entries;
    child = (int *)entry->children;
    for (k = 0; k < entry->child_count; k++) {
      *child++ += (int)self->entries;
    }
  }
}

/** @brief Reads or writes the 0x21c-byte COMPSTAT computer visibility table in a savegame stream.
 *  @note [asm] DOS VA 0x574ee, 134 bytes. */
int saveio_compstat(undefined4 param_1,int param_2)
{
  int result;

  result = -1;
  if (param_2 == 0) {
    if (runtime_b1123(DAT_002107d8 + 300, 0x21c, 1, param_1) == 1) {
      result = 0x21c;
    }
  }
  else if (param_2 == 0x21c) {
    if (runtime_b0dcd(DAT_002107d8 + 300, param_2, 1, param_1) == 1) {
      result = param_2;
    }
  }
  return result;
}

/** @brief Picks the computer screen's sounds: two shared samples and the selection sound level2.mac.
 *  @note [asm] DOS VA 0x57574. */
void computer_load_sounds(Computer *self)
{
  self->sound_18 = g_space_env_a;
  self->select_sound = (void *)sound_load_sample("level2.mac",0,0);
  self->exit_sound = g_space_env_b;
}

/** @brief Resolves a database entry pointer by index from the offset table.
 *  @note [asm] DOS VA 0x575d8, 55 bytes. */
/** @brief Resolves a database entry pointer by index from the offset table.
 *  @note [asm] DOS VA 0x575d8, 55 bytes. */
char *computer_entry_ptr(Computer *self, int idx)
{
  char *entry;
  entry = self->entry_offsets[idx] + self->entries;
  return entry;
}

/** @brief Records a tricorder reading once (newest first), reveals its folder and entry, and loads that entry from computer.db.
 *  @return the allocated entry with its pointers relocated, or 0 for reading -1.
 *  @see docs/engine/vm-functions.md
 *  @note [asm] DOS VA 0x5760f, 587 bytes. */
void *computer_record_reading(Computer *self,int reading_id)
{
  int start;
  int end;
  int file;
  int entry_id;
  int folder_id;
  int i;
  int size;
  char *entry;
  char known;

  if (reading_id == -1) {
    return 0;
  }
  known = 0;
  for (i = 0; i < self->reading_count; i++) {
    if (self->readings[i].id == reading_id) {
      known = 1;
    }
  }
  entry_id = computer_entry_of_reading(reading_id);
  folder_id = computer_folder_of_reading(reading_id);
  if (entry_id == -1) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  if (!known) {
    computer_set_entry_hidden((int)self,(short)entry_id,0);
    computer_set_entry_hidden((int)self,(short)folder_id,0);
    ++self->reading_count;
    for (i = self->reading_count - 2; i >= 0; i--) {
      self->readings[i + 1] = self->readings[i];
    }
    self->readings[0].id = reading_id;
  }
  file = resmgr_21699("computer.db",&size);
  resmgr_216d2(file,&self->entry_count,4);
  resmgr_2170f(file,entry_id * 4 + 4,0);
  resmgr_216d2(file,&start,4);
  resmgr_216d2(file,&end,4);
  size = end - start;
  entry = (char *)_ncalloc(size,"CMPENTRY","..\\astro\\computer.cpp",0x738);
  resmgr_2170f(file,(self->entry_count + 1) * 4 + 4 + start,0);
  resmgr_216d2(file,entry,size);
  resmgr_2173a(file);
  if (((int *)entry)[1] != 0) ((int *)entry)[1] += (int)entry - start;
  if (((int *)entry)[2] != 0) ((int *)entry)[2] += (int)entry - start;
  if (((int *)entry)[3] != 0) ((int *)entry)[3] += (int)entry - start;
  if (((int *)entry)[4] != 0) ((int *)entry)[4] += (int)entry - start;
  return entry;
}
