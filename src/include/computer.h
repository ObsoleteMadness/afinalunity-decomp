/** @file computer.h  The ship's computer screen and its database. */
#ifndef TREK_COMPUTER_H
#define TREK_COMPUTER_H

struct ComputerDbEntry;
struct MrgFile;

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
  unsigned char reserved_08 : 1;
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
class Computer {
public:
  Computer();              /**< DOS 0x54d35 computer_init_state */
  void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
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

typedef char check_sizeof_Computer[sizeof(Computer) == 0x358 ? 1 : -1];

#endif
