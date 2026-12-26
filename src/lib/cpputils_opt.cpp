/** @file cpputils_opt.cpp
 *  @brief Optimised part of lib/cpputils.cpp: delays, the shadow palette, full-screen pictures, growing arrays, the data file.
 *  Built without inline expansion: the original calls its own small helpers.
 *  @cflags -5s -onatx -s
 */


#include "exit_codes.h"
#include "platform.h"
#include "colors.h"
#include "types.h"
#include <ctype.h>
#include <string.h>
#include <math.h>
#if defined(PLATFORM_DOS)
#define g_game_clock g_game_clock_plain   /* the shared headers declare it plain; this file needs it volatile */
#endif
#include "classes.h"
#include "globals.h"
#if defined(PLATFORM_DOS)
#undef g_game_clock
#endif
#include "panel.h"
#include "runtime.h"
#include "lists.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "resmgr.h"
#include "sprite.h"
#include "sttng.h"
#include "util.h"
#include "string_casts.h"
#include "codes.h"
#include "clip_rect.h"
#include <fcntl.h>
#define ARRAY_STEP 0x200                 /**< arrays grow by this many bytes at least */
#define OPEN_RETRY_UNITS 0xc0          /**< clock units before a file that did not open is tried again */
extern "C" void *g_frame_buffer;  /**< DOS 0x10534c */

#if defined(PLATFORM_DOS)
extern "C" volatile int g_game_clock;           /**< DOS 0x159554: the game clock, 0x123 units a second */
#endif

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */

/** Clip/update rectangle left, set by cpputils_update_rect and passed (as a rect) to screen_set_clip. [inf] (DOS 0x1896b4) */
extern ClipRect g_clip_rect;  /**< DOS 0x1896b4 */


/** Palette update pending flag (set by cpputils_show_picture, tested by cpputils_set_palette). [inf] (DOS 0x1896c4) */
extern byte g_palette_dirty;  /**< DOS 0x1896c4 */

/** Re-entrancy guard toggled by cpputils_load_standard_palette/1499c. [inf] (DOS 0x1896b0) */
extern int g_palette_busy;  /**< DOS 0x1896b0 */

extern int zipfd;
extern char zipfn[];

/** @brief Busy-wait for a delay of (units * 0x123 / 10) game ticks.
 *  @note [asm] DOS VA 0x14804, 59 bytes. */
void cpputils_delay(short units)
{
  unsigned short elapsed = 0;
  unsigned long ticks = SECONDS(units) / 10 /* tenths */;
  unsigned long start = g_game_clock;

  do {
    if (g_game_clock - start > ticks) {
      elapsed = 1;
    }
  } while (!elapsed);
}

void cpputils_update_rect(int left,int top,int right,int bottom)

{
  g_clip_rect.left = left;
  g_clip_rect.top = top;
  g_clip_rect.right = right;
  g_clip_rect.bottom = bottom;
  screen_set_clip(&g_clip_rect);
  return;
}

/** @brief Copies colours into the shadow palette and shows them, or shows them only until the next call.
 *  @param colours 3 bytes for each colour
 *  @param temporary nonzero: show the colours without storing them; the next stored change then restores all 256
 *  @note [asm] DOS VA 0x14874, 129 bytes. */
void cpputils_set_palette(void *colours,int count,int first,signed char temporary)
{
  char *target = (char *)g_palette + first * sizeof(PaletteRgb);
  int size = count * sizeof(PaletteRgb);

  if (!temporary) {
    memcpy(target,colours,size);
    if (!g_palette_dirty) {
      palette_write(g_palette,count,first);
    }
    else {
      g_palette_dirty = 0;
      palette_write(g_palette,PALETTE_COLORS,0);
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
  palette_write(g_palette,PALETTE_COLORS,0);
  return;
}

/** @brief Loads STANDARD.PAL into the upper half of the shadow palette, once.
 *  @note [asm] DOS VA 0x14910, 81 bytes. */
void cpputils_load_standard_palette(void)
{
  if (g_palette_busy == 0) {
    void *colours = resmgr_load("STANDARD.PAL",0);

    memcpy(&g_palette[PALETTE_UPPER_HALF],colours,PALETTE_BYTES / 2);
    resmgr_free(colours);
    g_palette_busy = 1;
  }
}

void cpputils_clear_screen(int color)

{
  memset(g_frame_buffer,color,FRAME_BYTES);
  screen_mark_dirty(WHOLE_SCREEN);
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

  if (flags & PICTURE_RESET_PALETTE) {
    g_palette_busy = 0;
    cpputils_load_standard_palette();
  }
  else {
    cpputils_load_standard_palette();
  }
  file = (char *)resmgr_load(name,&size);
  if (!(flags & PICTURE_KEEP_SCREEN)) {
    cpputils_clear_screen(COLOR_BLACK);
  }
  if ((flags & PICTURE_PALETTE) && !(flags & PICTURE_SKIP_PALETTE)) {
    skip = PALETTE_COLORS;
    if (flags & PICTURE_128_COLOURS) {
      skip = PALETTE_COLORS / 2;
    }
    if (flags & PICTURE_RESET_PALETTE) {
      g_palette_dirty = 1;
    }
    cpputils_set_palette(file,PALETTE_COLORS / 2,0,0);
    skip *= sizeof(PaletteRgb);
  }
  else if ((flags & PICTURE_PALETTE) && (flags & PICTURE_SKIP_PALETTE)) {
    skip = PALETTE_BYTES;
    if (flags & PICTURE_128_COLOURS) {
      skip = PALETTE_BYTES / 2;
    }
  }
  else {
    skip = 0;
  }
  memcpy(g_frame_buffer,file + skip,size - skip);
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
  char *row = (char *)g_frame_buffer + top * g_screen_width + left;
  char *last = (char *)g_frame_buffer + bottom * g_screen_width + left;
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
      count = (count * item_size + ARRAY_STEP - 1) / item_size;
      size = count * item_size;
    }
    void *grown = mem_alloc(size,tag,"..\\lib\\cpputils.cpp",0xee);
    if (grown == 0) {
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"can't alloc",-1);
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
  return (bytes[1] << 8) | bytes[0];
}

/** @brief Read a little-endian 32-bit value from an unaligned byte pointer.
 *  @note [asm] DOS VA 0x14bc4, 44 bytes. */
unsigned long cpputils_read_u32(unsigned char *bytes)
{
  return (bytes[3] << 24) | (bytes[2] << 16) | (bytes[1] << 8) | bytes[0];
}

/** @brief Open the data file (retrying every 0xc0 ticks until it succeeds), storing the handle in a global.
 *  @note [asm] DOS VA 0x14bf0, 55 bytes. */
void cpputils_open_data_file(void)
{
  long deadline;

  for (;;) {
    zipfd = open(zipfn, O_BINARY);
    if (zipfd >= 0) {
      break;
    }
    deadline = g_game_clock + OPEN_RETRY_UNITS;
    while (g_game_clock < deadline) {
    }
  }
}

/** @brief Closes the open archive file (zipfd) and marks it closed.
 *  @note DOS VA 0x14c28, 29 bytes. */
void cpputils_close_data_file(void)

{
  close(zipfd);
  zipfd = -1;
  return;
}

/* ---- the globals that this module owns ---- */
int g_palette_busy;
ClipRect g_clip_rect;
byte g_palette_dirty;
int zipfd;
#if !defined(FIX_1995_BUGS)
char zipfn[0x40];           /* a longer path to sttng.zip runs into the variables behind it */
#else
char zipfn[0x90];
#endif
