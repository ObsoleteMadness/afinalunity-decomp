/** @file cpputils_opt.cpp
 *  @brief Optimised part of lib/cpputils.cpp: delays, the shadow palette, full-screen pictures, growing arrays, the data file.
 *  Built without inline expansion: the original calls its own small helpers.
 *  @cflags -5s -onatx -s
 */

#define NOPROTO_cpputils_show_palette
#define NOPROTO_cpputils_close_data_file
#define NOPROTO_cpputils_delay
#define NOPROTO_cpputils_load_standard_palette
#define NOPROTO_cpputils_set_palette
#define NOPROTO_cpputils_show_picture
#define NOPROTO_cpputils_wait_ticks
#define NOPROTO_cpputils_grow_array
#define NOPROTO_cpputils_fill_rect
#define NOPROTO_cpputils_open_data_file

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <string.h>
#include <math.h>
#include "classes.h"
#define g_game_clock g_game_clock_untyped   /* globals.h types it undefined4; this file needs it volatile */
#include "globals.h"
#undef g_game_clock
#include "protos_loose.h"
#include "draft_compat.h"
extern void *g_frame_buffer;  /**< DOS 0x10534c */

extern volatile long g_game_clock;           /**< DOS 0x159554: 18.2 Hz BIOS tick counter */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern undefined4 g_screen_width;  /**< DOS 0x105340 */

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] (DOS 0x20f6e8) */
extern undefined1 g_palette;  /**< DOS 0x20f6e8 */

/** Upper 128 colours of g_palette (g_palette + 0x180). [asm] (DOS 0x20f868) */
extern undefined4 g_palette_upper_half;  /**< DOS 0x20f868 */

/** Clip/update rectangle left, set by cpputils_update_rect and passed (as a rect) to screen_set_clip. [inf] (DOS 0x1896b4) */
extern undefined4 g_clip_rect_left;  /**< DOS 0x1896b4 */

/** Clip/update rectangle top. [inf] (DOS 0x1896b8) */
extern undefined4 g_clip_rect_top;  /**< DOS 0x1896b8 */

/** Clip/update rectangle right. [inf] (DOS 0x1896bc) */
extern undefined4 g_clip_rect_right;  /**< DOS 0x1896bc */

/** Clip/update rectangle bottom. [inf] (DOS 0x1896c0) */
extern undefined4 g_clip_rect_bottom;  /**< DOS 0x1896c0 */

/** Palette update pending flag (set by cpputils_show_picture, tested by cpputils_set_palette). [inf] (DOS 0x1896c4) */
extern undefined1 g_palette_dirty;  /**< DOS 0x1896c4 */

/** Re-entrancy guard toggled by cpputils_load_standard_palette/1499c. [inf] (DOS 0x1896b0) */
extern undefined4 g_palette_busy;  /**< DOS 0x1896b0 */
int crt_close(...);
void cpputils_show_palette(void);
void cpputils_close_data_file(void);

int crt_open(...);
void cpputils_delay(undefined4 units);
void cpputils_load_standard_palette(void);
void cpputils_set_palette(void *colours,int count,int first,char temporary);
void cpputils_open_data_file(void);
extern int zipfd;
extern char zipfn[0x40];

/** @brief Busy-wait for a delay of (units * 0x123 / 10) game ticks.
 *  @note [asm] DOS VA 0x14804, 59 bytes. */
void cpputils_delay(short units)
{
  unsigned short elapsed = 0;
  unsigned long ticks = units * 0x123 / 10;
  unsigned long start = g_game_clock;

  do {
    if ((unsigned long)g_game_clock - start > ticks) {
      elapsed = 1;
    }
  } while (!elapsed);
}

void cpputils_update_rect(undefined4 left,undefined4 top,undefined4 right,undefined4 bottom)

{
  g_clip_rect_left = left;
  g_clip_rect_top = top;
  g_clip_rect_right = right;
  g_clip_rect_bottom = bottom;
  screen_set_clip(&g_clip_rect_left);
  return;
}

/** @brief Copies colours into the shadow palette and shows them, or shows them only until the next call.
 *  @param colours 3 bytes for each colour
 *  @param temporary nonzero: show the colours without storing them; the next stored change then restores all 256
 *  @note [asm] DOS VA 0x14874, 129 bytes. */
void cpputils_set_palette(void *colours,int count,int first,char temporary)
{
  char *target = (char *)&g_palette + first * 3;
  int size = count * 3;

  if (!temporary) {
    memcpy(target,colours,size);
    if (!g_palette_dirty) {
      palette_write(&g_palette,count,first);
    }
    else {
      g_palette_dirty = 0;
      palette_write(&g_palette,0x100,0);
    }
  }
  else {
    g_palette_dirty = 1;
    palette_write(colours,count,first);
  }
}

/** @brief Writes all 256 colours of the shadow palette to the display.
 *  @note DOS VA 0x148f8, 21 bytes. */
void cpputils_show_palette(void)

{
  palette_write(&g_palette,0x100,0);
  return;
}

/** @brief Loads STANDARD.PAL into the upper half of the shadow palette, once.
 *  @note [asm] DOS VA 0x14910, 81 bytes. */
void cpputils_load_standard_palette(void)
{
  if (g_palette_busy == 0) {
    void *colours = (void *)resmgr_load("STANDARD.PAL",0);

    memcpy(&g_palette_upper_half,colours,0x180);
    resmgr_free(colours);
    g_palette_busy = 1;
  }
}

void cpputils_clear_screen(int color)

{
  memset(g_frame_buffer,color,0x4b000);
  screen_mark_dirty(0,0,0x27f,0x1df);
  screen_update_frame();
  return;
}

/** @brief Shows a full-screen picture file: an optional palette followed by the pixels.
 *  @param flags 1 the file starts with a palette, 2 of 128 colours instead of 256, 0x20 reload the standard
 *         palette, 0x40 do not clear the screen first, 0x80 skip the file's palette
 *  @note [asm] DOS VA 0x1499c, 217 bytes. */
void cpputils_show_picture(char *name,int flags)
{
  int size;
  char *file;
  int skip;

  if (flags & 0x20) {
    g_palette_busy = 0;
  }
  cpputils_load_standard_palette();
  file = (char *)resmgr_load(name,&size);
  if (!(flags & 0x40)) {
    cpputils_clear_screen(0x80);
  }
  if ((flags & 1) && !(flags & 0x80)) {
    skip = 0x100;
    if (flags & 2) {
      skip = 0x80;
    }
    if (flags & 0x20) {
      g_palette_dirty = 1;
    }
    cpputils_set_palette(file,0x80,0,0);
    skip *= 3;
  }
  else if ((flags & 1) && (flags & 0x80)) {
    skip = 0x300;
    if (flags & 2) {
      skip = 0x180;
    }
  }
  else {
    skip = 0;
  }
  memcpy(*(char **)&g_frame_buffer,file + skip,size - skip);
  resmgr_free(file);
}

/** @brief Waits for a number of clock ticks.
 *  @note [asm] DOS VA 0x14a78, 26 bytes. */
void cpputils_wait_ticks(int ticks)
{
  int end = g_game_clock + ticks;

  while (g_game_clock < end) {
  }
}

/** @brief Fills a rectangle (all edges included) of the screen buffer with one colour.
 *  @note [asm] DOS VA 0x14a94, 83 bytes. */
void cpputils_fill_rect(int left,int top,int right,int bottom,int colour)
{
  char *row = *(char **)&g_frame_buffer + top * g_screen_width + left;
  char *last = *(char **)&g_frame_buffer + bottom * g_screen_width + left;
  int width = right - left + 1;

  while (row <= last) {
    memset(row,colour,width);
    row += g_screen_width;
  }
}

/** @brief Grows an array so that an index fits; the new size is rounded up by 0x1ff bytes at a time.
 *  @param array address of the pointer to the items
 *  @param capacity number of items allocated, updated
 *  @param index the item that must fit
 *  @param item_size bytes for each item
 *  @param tag name of the allocation
 *  @return 1
 *  @note [asm] DOS VA 0x14ae8, 192 bytes. */
int cpputils_grow_array(void **array,int *capacity,int index,int item_size,const char *tag)
{
  if (index >= *capacity) {
    int count = *capacity;
    int old_size = count * item_size;
    int size;

    while (index >= count) {
      count = (count * item_size + 0x1ff) / item_size;
      size = count * item_size;
    }
    void *grown = (void *)mem_alloc(size,tag,"..\\lib\\cpputils.cpp",0xee);
    if (grown == 0) {
      sttng_fatal_error(1,"can't alloc",-1);
    }
    if (old_size > 0) {
      memcpy(grown,*array,old_size);
    }
    *capacity = count;
    if (*array != 0) {
      mem_free(*array,"..\\lib\\cpputils.cpp",0xf9);
    }
    *array = grown;
  }
  return 1;
}

/** @brief Read a little-endian 16-bit value from an unaligned byte pointer.
 *  @note [asm] DOS VA 0x14bb0, 19 bytes. */
unsigned short cpputils_read_u16(unsigned char *bytes)
{
  return (unsigned short)((bytes[1] << 8) | bytes[0]);
}

/** @brief Read a little-endian 32-bit value from an unaligned byte pointer.
 *  @note [asm] DOS VA 0x14bc4, 44 bytes. */
unsigned long cpputils_read_u32(unsigned char *bytes)
{
  return ((unsigned long)bytes[3] << 24) | ((unsigned long)bytes[2] << 16) | ((unsigned long)bytes[1] << 8) | bytes[0];
}

/** @brief Open the data file (retrying every 0xc0 ticks until it succeeds), storing the handle in a global.
 *  @note [asm] DOS VA 0x14bf0, 55 bytes. */
void cpputils_open_data_file(void)
{
  long deadline;

  for (;;) {
    zipfd = crt_open(zipfn, 0x200);
    if (zipfd >= 0) {
      break;
    }
    deadline = g_game_clock + 0xc0;
    while (g_game_clock < deadline) {
    }
  }
}

/** @brief Closes the open archive file (zipfd) and marks it closed.
 *  @note DOS VA 0x14c28, 29 bytes. */
void cpputils_close_data_file(void)

{
  crt_close(zipfd);
  zipfd = -1;
  return;
}
