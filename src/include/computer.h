/** @file computer.h  The ship's computer screen and its database. */
#ifndef TREK_COMPUTER_H
#define TREK_COMPUTER_H

/** Buttons that close the computer. */
enum ComputerResult { COMPUTER_EXIT = 1, COMPUTER_TO_ASTRO = 2, COMPUTER_TO_TACTICAL = 3, COMPUTER_TO_VIEWSCREEN = 4 };

/** Letters with accents of code page 437 that computer titles use. */
enum Cp437 {
    CP437_U_DIAERESIS = 0x81, CP437_E_ACUTE = 0x82, CP437_A_CIRCUMFLEX = 0x83, CP437_A_DIAERESIS = 0x84, CP437_A_GRAVE = 0x85,
    CP437_C_CEDILLA = 0x87, CP437_E_CIRCUMFLEX = 0x88, CP437_E_GRAVE = 0x8a, CP437_I_DIAERESIS = 0x8b, CP437_I_CIRCUMFLEX = 0x8c,
    CP437_O_CIRCUMFLEX = 0x93, CP437_O_DIAERESIS = 0x94, CP437_U_CIRCUMFLEX = 0x96, CP437_U_GRAVE = 0x97
};

struct AudioSample;
struct ComputerDbEntry;
class MrgFile;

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
  BITS_4(unsigned char,
    hidden : 1,                    /**< Not listed (undiscovered, or lost to computer damage). */
    has_picture : 1,
    has_position : 1,              /**< `picture` is the text of a map position ("set course"). */
    never_set : 1,                 /**< 8: no record has it; draw_list tests it, to no effect [data] */
    : 4)
  char flags_hi;
  char *title;
  char *heading;
  char *description;
  char *picture;           /**< Picture (width, height, pixels), or the map position text when flag 4 is set. */
  ComputerDbEntry *children[1];
};
#define COMPUTER_ENTRY_FIELDS "h b2 p4"     /* in the file, then child_count p */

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
/** The part of Computer that COMPSTAT and the saved games keep: hidden, reading_count and readings. */
#define COMPUTER_SAVED_BYTES (0x100 + sizeof(int) + 35 * sizeof(ComputerReading))
#define COMPUTER_SAVED_FIELDS "b256 i71"

class Computer {
public:
  Computer();              /**< DOS 0x54d35 */
  void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
  ComputerDbEntry *entry;  /**< Entry whose text is shown. */
  void **bitmaps;          /**< compute1.pic bitmap table. */
  short bitmap_count;
  short list_scroll;       /**< First child of the open folder that is listed. */
  short list_scroll_max;
  short _pad0e;
  short text_scroll;       /**< First body line shown. */
  short body_lines;
  int text_rows;           /**< Body lines that fit on the page. */
  AudioSample *click_sound;
  AudioSample *select_sound;
  AudioSample *exit_sound;
  int untouched_after_exit_sound;   /**< +0x24 */
  int *database;           /**< computer.db as loaded. */
  char *entries;           /**< Start of the entry records; entry offsets are relative to it. */
  short text_y;
  short heading_lines;
  short selected_row;      /**< Highlighted row, or -1. */
  short _pad36;
  int entry_count;
  int *entry_offsets;
  int untouched_after_entry_offsets;   /**< +0x40 */
  ComputerTextLine *lines; /**< Heading lines, then body lines, of the shown entry. */
  char untouched_after_lines[0x68];   /**< +0x48 */
  MrgFile *picture_archive; /**< Open compute1.pic archive. */
  ComputerRow rows[15];
  unsigned char hidden[0x100]; /**< One bit per entry: hidden from the player. */
  int reading_count;
  ComputerReading readings[35];
  int untouched_after_readings;   /**< +0x348 */
  int untouched_after_readings_2;   /**< +0x34c */
  signed char greeted;            /**< The access greeting has been played. */
  char _pad351[3];
  int working_percent;     /**< Power of the best computer core, 0-100: 100 is a computer without damage. */
  int count_visible_children(ComputerDbEntry *entry);   /**< DOS 0x57915: Number of an entry's children that are not hidden. */
  void draw_database_heading(int row,char *text,ComputerRow *item);   /**< DOS 0x55c3e: Draws a list row's title in upper case, clipped to the list width; the open folder's... */
  void draw_entry(ComputerDbEntry *entry);   /**< DOS 0x567b9: Draws an entry's page: centred heading lines, the picture if it has one, then the body... */
  void draw_list();   /**< DOS 0x56172: Draws the 15 list rows, enables or disables the scroll buttons, and highlights the... */
  char *entry_ptr(int idx);   /**< DOS 0x575d8: Resolves a database entry pointer by index from the offset table. */
  void free_bitmaps();   /**< DOS 0x55ace: Frees the computer screen's bitmap archive and pointer table. */
  void free_database();   /**< DOS 0x55bf5: Frees the text line index and computer.db. */
  void free_sounds();   /**< DOS 0x575b9: Frees the selection sound loaded by computer_load_sounds. */
  void index_page_lines(ComputerDbEntry *entry);   /**< DOS 0x56aa6: Splits an entry's heading and description into lines of at most 53 characters (broken... */
  void link_database();   /**< DOS 0x57381: Marks entries hidden (by the visibility bits, or at random when the computer is... */
  void list_children();   /**< DOS 0x570df: Refills the list rows below the heading path with the open folder's children, from the... */
  void load_bitmaps();   /**< DOS 0x559c8: LoadComputerBitmaps: opens compute1.pic and builds the bitmap pointer table. */
  void load_database();   /**< DOS 0x55b4f: Loads computer.db and allocates the text line index (0x400 lines). */
  void load_sounds();   /**< DOS 0x57574: Picks the computer screen's sounds: two shared samples and the selection sound... */
  void play_greeting();   /**< DOS 0x5785a: On the first call per visit, speaks the access greeting (its wording depends on the... */
  void reset_list(int unused_a,int unused_b);   /**< DOS 0x56011: Shows the database root: row 0 is the root entry, the rows below list its visible... */
  short run_screen(int unused_a,int unused_b);   /**< DOS 0x55723: Runs the computer screen until a button closes it. */
  void select_row(short row);   /**< DOS 0x563b9: Selects a list row: a heading reopens that folder, a folder row opens it below the... */
  void *wrap_tricorder_text(ComputerDbEntry *entry,int pixel_width);   /**< DOS 0x56d4e: Splits an entry's heading and description into freshly allocated line strings for the... */
  bool has_reading(int reading);   /**< DOS 0x54cef: Returns 1 if reading is a valid reading ID in the computer index table, 0 otherwise. */
  void set_entry_hidden(int entry_id,char hidden);   /**< DOS 0x57279: Update one entry's bit in the computer database visibility bitset. */
  void highlight_row(short row,char highlighted);   /**< DOS 0x5707d: Draws a list row's button image, highlighted or not. */
  int *reading_list();   /**< DOS 0x41abc: Returns the address of the computer's list of entries (+0x22c). */
  void *record_reading(int reading_id);   /**< DOS 0x5760f: Records a tricorder reading once (newest first), reveals its folder and entry, and... */
  void show_indexed_entry(int script_index);   /**< DOS 0x572c9: Reveal the database entry selected by a script index. */
  void hide_indexed_entry(int script_index);   /**< DOS 0x572f8: Hide the database entry selected by a script index. */
  void record_indexed_reading(int script_index);   /**< DOS 0x5732a: Record a script-selected reading and release its temporary sprite. */
};

typedef char check_sizeof_Computer[DOS_SIZE(Computer, 0x358) ? 1 : -1];

#include <stdio.h>
#include "types.h"

/* functions of computer */
class NewwinsButton;
class NewwinsWindow;
struct WinHandler;
void computer_create_buttons(NewwinsWindow *window);
int computer_entry_of_reading(int reading_id);
int computer_folder_of_reading(int reading_id);
int computer_on_exit(void);
int computer_on_first_idle(void);
int computer_on_list_down(void);
int computer_on_list_up(void);
int computer_on_set_course(void);
int computer_on_tactical(void);
int computer_on_text_down(void);
int computer_on_text_up(void);
int computer_paint(void);
int computer_reading_of_entry(int entry_id);
int computer_select_database_entry(NewwinsButton *button,WinHandler *selection);
int saveio_compstat(FILE *stream,int size);
#endif
