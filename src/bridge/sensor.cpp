/** @file sensor.cpp
 *  @brief bridge\sensor.cpp: the sensor travel history (the list of places the Enterprise has been, shown in the sensor log) and its
 *  save-game block.
 *
 *  DOS STTNG.OVL 0x652ec-0x657ff.  An entry is one block: a fixed header (0x28 bytes, or 0x58 when it carries a copy of a 0x30-byte state
 *  record), followed by the place name and an optional second string.  Entries are kept in the list `g_travel_history`.  Game logic is
 *  identical on DOS and Mac; the save block is written with the C stdio routines on both.  Compiled with Watcom 10.0a
 *  `-3s -od -d2 -s`, compared by tools/src/verify_trek.py. */

#include "platform.h"
#include "lists.h"
#include "types.h"
#include <stdio.h>
#include <string.h>
#include "trace.h"

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
unsigned crt_fwrite(void *ptr, unsigned size, unsigned count, FILE *f);   /* fwrite */
unsigned crt_fread(void *ptr, unsigned size, unsigned count, FILE *f);   /* fread */
unsigned crt_fgetc(FILE *f);                                             /* fgetc */
}
undefined4 config_error_exit_code(void);
void  sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
void  encountr_copy_description(...);            /* copies a 0x30-byte state record */
void mem_free(void *data, const char *file, int line);

/** @brief Frees a single travel-history entry block. */
static void free_travel_entry(void *data)
{
    mem_free(data, "..\\bridge\\sensor.cpp", __LINE__);
}

extern void *g_travel_history;     /**< 0x2109b8: list of TravelEntry */
extern int   g_travel_cursor;      /**< 0x2109bc */

/** One travel-history entry (header only; the strings follow in the same block).  [dec] 0x28 bytes. */
struct TravelEntry {
  char  *name;       /**< +0x00 first string (place name) */
  char  *text;       /**< +0x04 second string, may be null */
  short  unused_08;         /**< +0x08 */
  short  kind;       /**< +0x0a 0x10 when a 0x30-byte state record follows the header */
  char  *shownText;  /**< +0x0c copy of `text` */
  char  *shownName;  /**< +0x10 copy of `name` */
  int    unused_14;        /**< +0x14 */
  char  *state;      /**< +0x18 the state record, or the name */
  short  sector, system, planet;
  short flags;
  short  body;
};

/** @brief Adds an entry to the travel history.
 *  @param name first string; @param text second string or null; @param mode 0: keep a copy of @p state (if given), 1: append the
 *  marker string; @param state optional 0x30-byte record to copy; @param coords optional position record.
 *  @note [asm] DOS VA 0x652ec, 600 bytes. */
void sensor_add_entry(char *name, char *text, int mode, int state, short *coords, undefined4 flags)
{
  char *copy;
  char *hdr;
  TravelEntry *e;
  int size;

  size = 0;
  if (name != 0) {
    size += strlen(name) + 2;
  }
  if (text != 0) {
    size += strlen(text) + 1;
  }
  if (mode == 0 && state != 0) {
    size += 0x30;
  }
  if (mode == 1) {
    size += 0xe;
  }
  e = (TravelEntry *)mem_alloc(size + 0x28, "sensor", "..\\bridge\\sensor.cpp", 0x2e);
  if (e == 0) {
    trace("%s\n", "No mem");
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\bridge\\sensor.cpp", 0x2f);
    sttng_fatal_error(0, "No mem", config_error_exit_code());
  }
  if (mode == 0 && state != 0) {
    hdr = (char *)e + 8;
    copy = (char *)e + 0x28;
    e->name = copy + 0x30;
    encountr_copy_description(copy, state);
    *(char **)(hdr + 0x10) = copy;
    *(short *)(hdr + 2) = 0x10;
  } else {
    e->name = (char *)e + 0x28;
  }
  e->text = e->name + strlen(name) + 1;
  strcpy(e->name, name);
  if (text != 0) {
    strcpy(e->text, text);
  } else {
    *e->text = 0;
  }
  if (mode == 1) {
    strcat(e->text, ".");
    e->state = e->name;
    e->kind = 0;
  }
  e->unused_08 = 0;
  e->shownText = e->text;
  e->shownName = e->name;
  e->unused_14 = 0;
  if (coords != 0) {
    e->sector = coords[0];
    e->system = coords[1];
    e->planet = coords[2];
    e->flags = (short)(signed char)flags;
    if ((unsigned short)(e->flags & 0xf0) == (unsigned short)0x40) {
      e->body = coords[5];
    } else {
      e->body = coords[4];
    }
  }
  g_travel_history = lists_push_front(g_travel_history, e);
  g_travel_cursor = 0;
  return;
}

/** @brief Save-game block 5: reads or writes the travel history.
 *  @param f the save file; @param size 0 to write the block, otherwise the number of bytes to read.
 *  @return 1 on success, 0xffffffff on failure.
 *  @note [asm] DOS VA 0x65544, 649 bytes. */
undefined4 saveio_travel_history(FILE *f, int size)
{
  undefined4 result;
  void *node;
  int hdrSize;
  unsigned len;
  int total;
  TravelEntry *e;

  result = 0xffffffff;
  if (size == 0) {
    if (fputc(0, f) != -1) {
      for (node = g_travel_history; node != 0; node = *(void **)((char *)node + 8)) {
        e = *(TravelEntry **)node;
        hdrSize = 0x28;
        if (e->kind == (short)0x10) {
          hdrSize += 0x30;
        }
        len = strlen(e->name) + 1;
        if (e->text != 0) {
          len += strlen(e->text) + 1;
        }
        total = len + hdrSize;
        if (crt_fwrite(&total, 4, 1, f) != 1) break;
        if (crt_fwrite(e, hdrSize, 1, f) != 1) break;
        if (fputs(e->name, f) == -1) break;
        if (fputc(0, f) == -1) break;
        if (e->text != 0) {
          if (fputs(e->text, f) == -1) break;
          if (fputc(0, f) == -1) break;
        }
      }
      if (node == 0) {
        result = 1;
      }
    }
  } else {
    lists_free(g_travel_history, free_travel_entry);
    g_travel_history = 0;
    if (crt_fgetc(f) == 0) {
      size--;
      while (size > 0) {
        if (crt_fread(&len, 4, 1, f) != 1) break;
        size -= 4;
        e = (TravelEntry *)mem_alloc(len, "sens. rec", "..\\bridge\\sensor.cpp", 0xa2);
        if (e == 0) break;
        if (crt_fread(e, len, 1, f) != 1) break;
        size -= len;
        if (e->kind == (short)0x10) {
          char *copy = (char *)e + 0x28;
          e->name = copy + 0x30;
        } else {
          e->name = (char *)e + 0x28;
        }
        if (e->text != 0) {
          e->text = e->name;
          do {
          } while (*e->text++ != '\0');
        }
        g_travel_history = lists_append(g_travel_history, e);
      }
      if (size <= 0) {
        result = 1;
      }
    }
  }
  return result;
}
