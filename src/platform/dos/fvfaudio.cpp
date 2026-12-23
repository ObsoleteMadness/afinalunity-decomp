/** @file fvfaudio.cpp
 *  @brief Bitmap font bank loading/unloading, string uppercasing, and pixel-width truncation helpers.
 *  @note [asm] DOS STTNG.OVL 0x1673c..0x168b0.
 */

#include "platform.h"
#include "types.h"
#include <string.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_fonts_load
#define NOPROTO_fonts_free
#define NOPROTO_resource_size_unused
#include "protos_loose.h"

/** Table of loaded font handles (resmgr_load); index = font id, picked by screen_select_font. Unrelated to FVF audio: font loading that sits in this module. [inf] (DOS 0x1052fc) */
extern int g_font_table;  /**< DOS 0x1052fc */

/** Currently selected font handle. Unrelated to FVF audio: font loading that sits in this module. [dec] (DOS 0x1052f8) */
extern int g_current_font;  /**< DOS 0x1052f8 */

extern "C" {
int crt_sprintf(char *dst, const char *fmt, ...);
int toupper(int c);
}

void fonts_load(void);
void fonts_free(void);
int resource_size_unused(void);

/** @brief Load the ten game font resources (FONT0.FON..FONT9.FON) and select font 0 as active.
 *  @note Mac TrekGame.ppc: 0x1871fc.
 *  @note [asm] DOS VA 0x1673c, 101 bytes. */
void fonts_load(void)
{
  char font_name[20];
  int i;

  for (i = 0; i < 10; ++i) {
    crt_sprintf(font_name, "FONT%d.FON", i);
    (&g_font_table)[i] = resmgr_load((char *)font_name, (SCRIPT *)(resource_size_unused()));
  }
  g_current_font = g_font_table;
}

/** @brief Release all loaded bitmap font resources in reverse order.
 *  @note [asm] DOS VA 0x167a1, 73 bytes. */
void fonts_free(void)
{
  int i;

  for (i = 9; i >= 0; i -= 1) {
    if ((&g_font_table)[i] != 0) {
      resmgr_free((ListNode *)((&g_font_table)[i]));
    }
  }
}

/** @brief Convert a NUL-terminated string to uppercase in place.
 *  @note [asm] DOS VA 0x167ea, 58 bytes. */
void string_to_upper(ListNode *self)
{
  signed char *p = (signed char *)self;
  while (*p) {
    *p++ = toupper(*p);
  }
}

/** @brief Truncate a string one character at a time until its rendered pixel width fits max_width.
 *  @note [asm] DOS VA 0x16824, 94 bytes. */
void string_fit_width(ListNode *self, int max_width)
{
  int cur_width = text_pixel_width((const char *)self, 500);
  size_t len;

  while (cur_width > max_width) {
    len = strlen((const char *)self);
    ((char *)self)[len - 1] = '\0';
    cur_width = text_pixel_width((const char *)self, 500);
  }
}

/** @brief Return a null resource-size output pointer (0).
 *  @note [asm] DOS VA 0x16894, 29 bytes. */
int resource_size_unused(void)
{
  return 0;
}

