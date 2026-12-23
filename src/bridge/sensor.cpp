/** @file sensor.cpp
 *  @brief bridge\sensor.cpp: the sensor travel history (the list of places the Enterprise has been, shown in the sensor log) and its
 *  save-game block.
 *
 *  DOS STTNG.OVL 0x652ec-0x657ff.  An entry is one block: a fixed header (0x28 bytes, or 0x58 when it carries a copy of a 0x30-byte state
 *  record), followed by the place name and an optional second string.  Entries are kept in the list `g_travel_history`.  Game logic is
 *  identical on DOS and Mac; the save block is written with the C stdio routines on both.  Compiled with Watcom 10.0a
 *  `-3s -od -d2 -s`, compared by tools/src/verify_trek.py. */

#include "fatal.h"
#include "platform.h"
#include "lists.h"
#include "types.h"
#include "astro_codes.h"
#include "astro.h"
void *util_alloc_zeroed(size_t bytes, int file, int line);
void util_free(void *block);
#include "astro_course.h"
#include <stdio.h>
#include <string.h>
#include "trace.h"

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
unsigned crt_fwrite(void *ptr, unsigned size, unsigned count, FILE *f);   /* fwrite */
unsigned crt_fread(void *ptr, unsigned size, unsigned count, FILE *f);   /* fread */
unsigned crt_fgetc(FILE *f);                                             /* fgetc */
}
int config_error_exit_code(void);
void  sttng_fatal_error(int code, char *message, int unused);
bool mem_free(void *ptr, char *file, int line);

/** @brief Frees a single travel-history entry block. */
static void free_travel_entry(void *data)
{
    mem_free(data, "..\\bridge\\sensor.cpp", __LINE__);
}

extern ListNode *g_travel_history;     /**< 0x2109b8: list of TravelEntry */
extern int   g_travel_cursor;      /**< 0x2109bc */


/** @brief Adds an entry to the travel history.
 *  @param name first string; @param text second string or null; @param mode 0: keep a copy of @p state (if given), 1: append the
 *  marker string; @param state optional 0x30-byte record to copy; @param coords optional position record.
 *  @note [asm] DOS VA 0x652ec, 600 bytes. */
void sensor_add_entry(char *name, char *text, int mode, AstroCourse *course, AstroLocation *place, signed char flags)
{
  AstroCourse *copy;
  TravelEntry::TravelRow *row;
  TravelEntry *e;
  int size;

  size = 0;
  if (name != 0) {
    size += strlen(name) + 2;
  }
  if (text != 0) {
    size += strlen(text) + 1;
  }
  if (mode == 0 && course != 0) {
    size += sizeof(AstroCourse);
  }
  if (mode == 1) {
    size += 0xe;
  }
  e = (TravelEntry *)mem_alloc(size + sizeof(TravelEntry), "sensor", "..\\bridge\\sensor.cpp", 0x2e);
  if (e == 0) {
    FATAL_ERROR("No mem", "..\\bridge\\sensor.cpp", 0x2f);
  }
  if (mode == 0 && course != 0) {
    row = &e->row;
    copy = (AstroCourse *)(e + 1);
    e->name = (char *)(copy + 1);
    *copy = *course;
    row->course = copy;
    row->kind = TRAVEL_HAS_COURSE;
  } else {
    e->name = (char *)(e + 1);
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
    e->row.place = e->name;
    e->row.kind = 0;
  }
  e->row.unused_00 = 0;
  e->row.text = e->text;
  e->row.name = e->name;
  e->row.unused_0c = 0;
  if (place != 0) {
    e->sector = place->sector;
    e->system = place->system;
    e->planet = place->planet;
    e->flags = flags;
    if ((unsigned short)(e->flags & KIND_GROUP) == (unsigned short)KIND_GROUP_BODY) {
      e->body = place->body;
    } else {
      e->body = place->station;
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
int saveio_travel_history(FILE *f, int size)
{
  int result;
  ListNode *node;
  int hdrSize;
  unsigned len;
  int total;
  TravelEntry *e;

  result = -1;
  if (size == 0) {
    if (fputc(0, f) != -1) {
      for (node = g_travel_history; node != 0; node = node->next) {
        e = (TravelEntry *)node->data;
        hdrSize = sizeof(TravelEntry);
        if (e->row.kind == (short)TRAVEL_HAS_COURSE) {
          hdrSize += sizeof(AstroCourse);
        }
        len = strlen(e->name) + 1;
        if (e->text != 0) {
          len += strlen(e->text) + 1;
        }
        total = len + hdrSize;
        if (crt_fwrite(&total, sizeof(total), 1, f) != 1) break;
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
        if (crt_fread(&len, sizeof(len), 1, f) != 1) break;
        size -= 4;
        e = (TravelEntry *)mem_alloc(len, "sens. rec", "..\\bridge\\sensor.cpp", 0xa2);
        if (e == 0) break;
        if (crt_fread(e, len, 1, f) != 1) break;
        size -= len;
        if (e->row.kind == (short)TRAVEL_HAS_COURSE) {
          AstroCourse *copy = (AstroCourse *)(e + 1);
          e->name = (char *)(copy + 1);
        } else {
          e->name = (char *)(e + 1);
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
