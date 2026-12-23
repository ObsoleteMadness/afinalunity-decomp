/** @file regions.cpp
 *  @brief objects\regions.cpp: screen regions (the clickable and walkable areas of an away-mission screen) and their on/off flags.
 *
 *  DOS STTNG.OVL 0x3fbb7-0x4021c.  Each world has a table of screens (WorldObj::screens: a short count, then packed 8-byte entries
 *  {int id, int data index}).  Loading a screen reads its region table from a resource (WorldObj::screenData: a short count, then packed
 *  8-byte entries {id, offset}) and creates, on first visit, a block of per-region flag bytes kept in WorldObj::regionList so that
 *  scripts can switch regions on and off (ENABLE/DISABLE results).  Logic identical on DOS and Mac; no platform code. */

#include "fatal.h"
#include <stdio.h>
#include "platform.h"
#include "lists.h"
#include "types.h"
#include <string.h>
#include "trace.h"
#include "object.h"
#include "classes.h"
#include "codes.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "regions.h"
#include "resmgr.h"
#include "sttng.h"
#include "util.h"
#define REGION_FLAGS_BYTES 15            /**< bytes saved for a screen besides one for each region */
#define TRICORDER_ROW_HEIGHT 20          /**< a line of the tricorder's text */
/** How many lines fit in the tricorder's text window. */
#define TRICORDER_ROWS ((g_tricord_log_window->inner.bottom - g_tricord_log_window->inner.top - 16) / TRICORDER_ROW_HEIGHT + 1)


/** Packed 8-byte region entry starting immediately after the 2-byte count header. */
struct RegionTableEntry {
  int id;
  int offset;
};

/** A visited screen's region flags: world, screen, count, then one flag byte per region. */
struct RegionFlags {
  int world;
  int screen;
  int count;
  signed char flags[1];
};

RECORD_FIELDS(RegionFlags, "i3 b*")

#if !defined(PLATFORM_DOS)
void *regions_unpack_table(void *file, int size)
{
  struct Table { short count; struct { int id; char *data; } rows[1]; } *table;     /* what both kinds of file start with */
  char *data;
  int count;
  int i;

  count = FILE_16(*(short *)file);
  table = (Table *)mem_alloc(sizeof(Table) + count * sizeof(table->rows[0]) + size, "ZIPLOAD", "..\\objects\\regions.cpp", __LINE__);
  table->count = count;
  layout_load(table->rows, (short *)file + 1, "i p", count);
  data = (char *)&table->rows[count];
  memcpy(data, file, size);
  for (i = 0; i < count; i++) {
    table->rows[i].data += (intptr)data;
  }
  resmgr_free(file);
  return table;
}
#endif

/** @brief Loads the region table of screen @p screen of world @p world and creates its flag block on first visit.
 *  @note [asm] DOS VA 0x3fbb7, 635 bytes. */
void regions_load_screen(int world, int screen)
{
  int info;
  int i;
  ScreenRegions *table;
  WorldEntrances *screens;
  ScreenEntrances *entrances;

  entrances = 0;
  if (g_vmstate->screenData != 0) {
    resmgr_free(g_vmstate->screenData);
    g_vmstate->screenData = 0;
  }
  screens = g_vmstate->screens;
  for (i = 0; i < screens->count; ++i) {
    if (screens->screens[i].screen == screen) {
      entrances = screens->screens[i].entrances;
      break;
    }
  }
  if (entrances == 0) {
    trace("Couldn't find screen data\n");
    FATAL_ERROR("No screen", "..\\objects\\regions.cpp", 0x394);
  }
  cpputils_show_picture(entrances->picture_file, PICTURE_PALETTE | PICTURE_128_COLOURS);
  if ((g_vmstate->screenData = (ScreenRegions *)resmgr_load(entrances->regions_file, &info)) != 0) {
    ListNode *node;
    RegionFlags *rf;

#if defined(PLATFORM_DOS)
    table = g_vmstate->screenData;
    for (i = 0; i < table->count; ++i) {
      int *off_ptr = (int *)&table->regions[i].shape;
      table->regions[i].shape = (RegionShape *)((int)table + *off_ptr);
    }
#else
    table = g_vmstate->screenData = (ScreenRegions *)regions_unpack_table(g_vmstate->screenData, info);
    for (i = 0; i < table->count; ++i) {
      FILE_NUMBERS(table->regions[i].shape->points, table->regions[i].shape->count * sizeof(RegionPoint), "h*");
    }
#endif
    for (node = g_vmstate->regionList; node != 0; node = node->next) {
      rf = (RegionFlags *)node->data;
      if (rf->world == world && rf->screen == screen) {
        break;
      }
    }
    if (node == 0) {
      rf = (RegionFlags *)mem_alloc(table->count + 0x10, "vdata", "..\\objects\\regions.cpp", 0x3af);
      if (rf == 0) {
        trace("No mem\n");
      }
      rf->world = world;
      rf->screen = screen;
      rf->count = table->count;
      for (i = 0; i < table->count; ++i) {
        rf->flags[i] = *(char *)table->regions[i].shape;
      }
      g_vmstate->regionList = lists_push_front(g_vmstate->regionList, rf);
    }
  }
  else {
    trace("Cannot load screen data\n");
  }
}

/** @brief Index of region @p id in the current screen's table, or -1.
 *  @note [asm] DOS VA 0x3fe32, 108 bytes. */
int regions_find_index(int id)
{
  int i;
  ScreenRegions *table;

  table = g_vmstate->screenData;
  if (table == 0) {
    return -1;
  }
  for (i = 0; i < table->count; ++i) {
    if (table->regions[i].id == id) {
      return i;
    }
  }
  return -1;
}

/** @brief Address of the flag byte of region @p id on the current screen, or 0.
 *  @note [asm] DOS VA 0x3fe9e, 162 bytes. */
signed char *regions_flag_ptr(int id)
{
  RegionFlags *rf;
  ListNode *node;
  int index;

  for (node = g_vmstate->regionList; node != 0; node = node->next) {
    rf = (RegionFlags *)node->data;
    if (rf->world == g_vmstate->world && rf->screen == g_vmstate->screen) {
      index = regions_find_index(id);
      if (index != -1) {
        return &rf->flags[index];
      }
      break;
    }
  }
  trace("Couldn't find region %d\n", id);
  return 0;
}

/** @brief Switches region @p id on.
 *  @note [asm] DOS VA 0x3ff40, 46 bytes. */
void regions_enable(int id)
{
  signed char *flag;

  flag = regions_flag_ptr(id);
  if (flag != 0) {
    *flag = 1;
  }
}

/** @brief Switches region @p id off.
 *  @note [asm] DOS VA 0x3ff6e, 46 bytes. */
void regions_disable(int id)
{
  signed char *flag;

  flag = regions_flag_ptr(id);
  if (flag != 0) {
    *flag = 0;
  }
}

/** @brief Save-game block 3: the region flags.
 *  @note [asm] DOS VA 0x3ff9c, 433 bytes. */
int saveio_screen_regions(FILE *f, int size)
{
  RegionFlags *rf;
  ListNode *node;
  int result;
  unsigned len;

  result = 1;
  if (size == 0) {
    for (node = g_vmstate->regionList; node != 0; node = node->next) {
      rf = (RegionFlags *)node->data;
      len = rf->count + REGION_FLAGS_BYTES;
      if (record_write(&len, sizeof(len), 1, f) != 1) {
        return -1;
      }
      if (record_write(rf, len, 1, f) != 1) {
        return -1;
      }
    }
    len = -1;
    if (record_write(&len, sizeof(len), 1, f) != 1) {
      return -1;
    }
  }
  else {
    lists_free(g_vmstate->regionList, (ListRelease)mem_free);
    g_vmstate->regionList = 0;
    while (1) {
      if (record_read(&len, sizeof(len), 1, f) != 1) {
        return -1;
      }
      if (len == -1) {
        break;
      }
      rf = (RegionFlags *)mem_alloc(len, "regions", "..\\objects\\regions.cpp", 0x42a);
      if (rf == 0) {
        return -1;
      }
      if (record_read(rf, len, 1, f) != 1) {
        return -1;
      }
      g_vmstate->regionList = lists_append(g_vmstate->regionList, rf);
    }
  }
  return result;
}

/** @brief Returns the field at +0xac of a record.
 *  @note [asm] DOS VA 0x4015c, 34 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::get_region()
{
  return this->region;
}

extern int   g_tricord_page_top;       /**< 0x210080 */
extern char **g_tricord_page_item;       /**< 0x210084 */
extern int   g_tricord_page_prev;    /**< 0x2101b0 */
extern int   g_tricord_visible_rows; /**< 0x2101bc */
class NewwinsWindow;
extern NewwinsWindow *g_tricord_log_window;     /**< 0x210078 */
extern char **g_tricord_topics;    /**< 0x210088: pointer to zero-terminated array of dword entries */

/** @brief Counts the pages of the conversation list ("doab"), resetting the cursor and page index.
 *  @note [asm] DOS VA 0x40180, 156 bytes. */
void regions_count_replay_pages(void)
{
  int perpage;
  int n;
  char **p;

  g_tricord_page_top = 0;
  g_tricord_page_item = g_tricord_topics;
  perpage = g_tricord_visible_rows;
  n = 0;
  p = g_tricord_topics;
  g_tricord_page_prev = 0;
  while (*p++ != 0) {
    n++;
    if (n > perpage) {
      g_tricord_page_prev++;
      n = 1;
      perpage = TRICORDER_ROWS;
    }
  }
}
