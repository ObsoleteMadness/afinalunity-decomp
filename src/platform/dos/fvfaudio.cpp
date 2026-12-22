/** @file fvfaudio.cpp
 *  @brief Bitmap font bank loading/unloading, string uppercasing, and pixel-width truncation helpers.
 *  @note [asm] DOS STTNG.OVL 0x1673c..0x168b0.
 */

#include "platform.h"
#include "types.h"
#include <string.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_fvfaudio_1673c
#define NOPROTO_fvfaudio_167a1
#define NOPROTO_fvfaudio_16894
#include "protos_loose.h"

/** Table of loaded font handles (resmgr_2160c); index = font id, picked by awayteam_select_font. Unrelated to FVF audio: font loading that sits in this module. [inf] Was Ghidra DAT_001052fc (DOS 0x1052fc). */
#define g_font_table (DAT_001052fc)

/** Currently selected font handle. Unrelated to FVF audio: font loading that sits in this module. [dec] Was Ghidra DAT_001052f8 (DOS 0x1052f8). */
#define g_current_font (DAT_001052f8)

extern "C" {
int runtime_b0b03(char *dst, const char *fmt, ...);
int toupper(int c);
}

void fvfaudio_1673c(void);
void fvfaudio_167a1(void);
undefined4 fvfaudio_16894(void);

/** @brief Load the ten game font resources (FONT0.FON..FONT9.FON) and select font 0 as active.
 *  @note Mac TrekGame.ppc: 0x1871fc.
 *  @note [asm] DOS VA 0x1673c, 101 bytes. */
void fvfaudio_1673c(void)
{
  char font_name[20];
  int i;

  for (i = 0; i < 10; ++i) {
    runtime_b0b03(font_name, "FONT%d.FON", i);
    (&g_font_table)[i] = resmgr_2160c(font_name, (SCRIPT *)fvfaudio_16894());
  }
  g_current_font = g_font_table;
}

/** @brief Release all loaded bitmap font resources in reverse order.
 *  @note [asm] DOS VA 0x167a1, 73 bytes. */
void fvfaudio_167a1(void)
{
  int i;

  for (i = 9; i >= 0; i -= 1) {
    if ((&g_font_table)[i] != 0) {
      resmgr_free((Menu *)(&g_font_table)[i]);
    }
  }
}

/** @brief Convert a NUL-terminated string to uppercase in place.
 *  @note [asm] DOS VA 0x167ea, 58 bytes. */
void fvfaudio_167ea(Menu *self)
{
  signed char *p = (signed char *)self;

  while (*p != 0) {
    *p++ = (signed char)toupper(*p);
  }
}

/** @brief Truncate a string one character at a time until its rendered pixel width fits max_width.
 *  @note [asm] DOS VA 0x16824, 94 bytes. */
void fvfaudio_16824(Menu *self, int max_width)
{
  int cur_width = awayteam_33d30(self, 500);
  size_t len;

  while (cur_width > max_width) {
    len = strlen((const char *)self);
    ((char *)self)[len - 1] = '\0';
    cur_width = awayteam_33d30(self, 500);
  }
}

/** @brief Return a null resource-size output pointer (0).
 *  @note [asm] DOS VA 0x16894, 29 bytes. */
undefined4 fvfaudio_16894(void)
{
  return 0;
}

