/** @file regions.cpp
 *  @brief objects\regions.cpp: screen regions (the clickable and walkable areas of an away-mission screen) and their on/off flags.
 *
 *  DOS STTNG.OVL 0x3fbb7-0x4021c.  Each world has a table of screens (WorldObj::screens: a short count, then packed 8-byte entries
 *  {int id, int data index}).  Loading a screen reads its region table from a resource (WorldObj::screenData: a short count, then packed
 *  8-byte entries {id, offset}) and creates, on first visit, a block of per-region flag bytes kept in WorldObj::regionList so that
 *  scripts can switch regions on and off (ENABLE/DISABLE results).  Logic identical on DOS and Mac; no platform code. */

#include <stdio.h>
#include "platform.h"
#include "lists.h"
#include "types.h"
#include <string.h>
#include "trace.h"
#include "object.h"
#include "classes.h"

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
}
void resmgr_free(void *res_buf);
void  cpputils_show_picture(int a, int b);
int   resmgr_load(const char *index, int *info);
bool mem_free(void *ptr, char *file, int line);

unsigned crt_fread(void *ptr, unsigned size, unsigned count, FILE *f);   /* fread */
unsigned crt_fwrite(void *ptr, unsigned size, unsigned count, FILE *f);   /* fwrite */
int config_error_exit_code(void);
void  sttng_fatal_error(int code, char *message, int unused);

#define IN(p, off) (*(int *)((char *)(p) + (off)))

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
  char flags[1];
};

/** @brief Loads the region table of screen @p screen of world @p world and creates its flag block on first visit.
 *  @note [asm] DOS VA 0x3fbb7, 635 bytes. */
void regions_load_screen(int world, int screen)
{
  int info;
  int i;
  ScreenRegions *table;
  WorldEntrances *screens;
  int index;

  index = 0;
  if (g_vmstate->screenData != 0) {
    resmgr_free(g_vmstate->screenData);
    g_vmstate->screenData = 0;
  }
  screens = g_vmstate->screens;
  for (i = 0; i < screens->count; ++i) {
    if (screens->screens[i].screen == screen) {
      index = (int)screens->screens[i].entrances;
      break;
    }
  }
  if (index == 0) {
    trace("Couldn't find screen data\n");
    trace("%s\n", "No screen");
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\objects\\regions.cpp", 0x394);
    sttng_fatal_error(0, "No screen", config_error_exit_code());
  }
  cpputils_show_picture(index + 1, 3);
  if ((g_vmstate->screenData = (ScreenRegions *)resmgr_load((char *)(index + 0xf), &info)) != 0) {
    int *node;
    RegionFlags *rf;

    table = g_vmstate->screenData;
    for (i = 0; i < table->count; ++i) {
      int *off_ptr = (int *)&table->regions[i].shape;
      table->regions[i].shape = (RegionShape *)((int)table + *off_ptr);
    }
    for (node = (int *)g_vmstate->regionList; node != 0; node = (int *)node[2]) {
      rf = (RegionFlags *)*node;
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
char *regions_flag_ptr(int id)
{
  RegionFlags *rf;
  int *node;
  int index;

  for (node = (int *)g_vmstate->regionList; node != 0; node = (int *)node[2]) {
    rf = (RegionFlags *)*node;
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
  char *flag;

  flag = regions_flag_ptr(id);
  if (flag != 0) {
    *flag = 1;
  }
}

/** @brief Switches region @p id off.
 *  @note [asm] DOS VA 0x3ff6e, 46 bytes. */
void regions_disable(int id)
{
  char *flag;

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
  int *node;
  int result;
  unsigned len;

  result = 1;
  if (size == 0) {
    for (node = (int *)g_vmstate->regionList; node != 0; node = (int *)node[2]) {
      rf = (RegionFlags *)*node;
      len = rf->count + 0xf;
      if (crt_fwrite(&len, sizeof(len), 1, f) != 1) {
        return -1;
      }
      if (crt_fwrite(rf, len, 1, f) != 1) {
        return -1;
      }
    }
    len = 0xffffffff;
    if (crt_fwrite(&len, sizeof(len), 1, f) != 1) {
      return -1;
    }
  }
  else {
    lists_free(g_vmstate->regionList, (ListRelease)mem_free);
    g_vmstate->regionList = 0;
    while (1) {
      if (crt_fread(&len, sizeof(len), 1, f) != 1) {
        return -1;
      }
      if (len == 0xffffffff) {
        break;
      }
      rf = (RegionFlags *)mem_alloc(len, "regions", "..\\objects\\regions.cpp", 0x42a);
      if (rf == 0) {
        return -1;
      }
      if (crt_fread(rf, len, 1, f) != 1) {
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
      perpage = ((IN(g_tricord_log_window, 0x1c) >> 0x10) - (IN(g_tricord_log_window, 0x18) >> 0x10) - 0x10) / 0x14 + 1;
    }
  }
}
