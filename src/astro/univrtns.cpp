/** @file univrtns.cpp
 *  @brief astro\univrtns.cpp: text helpers of the astrogation screens: stardate and coordinate formatting, class letters, line wrapping.
 *
 *  DOS STTNG.OVL 0x5ebfe-0x5f320.  Compiled with Watcom 10.0a `-3s -od -d2 -s`, compared by tools/src/verify_trek.py.
 *  Logic identical on DOS and Mac; no platform code. */

#include "platform.h"
#include "types.h"
#include "trigger.h"
#include <ctype.h>
#include <string.h>

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
void  crt_itoa(int value, char *buf, int radix);                  /* itoa */
}
void  cpputils_grow_array(int *array, int *capacity, int count, int size, const char *tag);   /* grows a pointer array */
int   text_pixel_width(char *text, unsigned len);                         /* pixel width of the first len characters */
void  mem_free(void *p, const char *file, int line);
extern char g_universe_number_text[];               /**< 0x210870: shared result buffer */

/** @brief Appends the decimal digits of @p v (1 to 6) to @p out.
 *  @note [asm] DOS VA 0x5ecb2, 213 bytes. */
void univrtns_append_number(short v, char *out)
{
  char digits[8];

  if (v < 0) {
    strcat(out, "-");
  }
  crt_itoa(v, digits, 10);
  strncat(out, digits, v < 10 ? 1 : v < 100 ? 2 : v < 1000 ? 3 : v < 10000 ? 4 : v < 100000 ? 5 : 6);
}

/** @brief Formats a fixed-point value as "[-]whole.frac" into the shared buffer.
 *  @note [asm] DOS VA 0x5ebfe, 180 bytes. */
char *univrtns_format_fixed(short v)
{
  short whole;
  short frac;

  g_universe_number_text[0] = 0;
  if (v < 0) {
    strcpy(g_universe_number_text, "-");
    v = v * -1;
  }
  whole = v / 10;
  frac = v - whole * 10;
  univrtns_append_number(whole, g_universe_number_text);
  strcat(g_universe_number_text, ".");
  univrtns_append_number(frac, g_universe_number_text);
  strcat(g_universe_number_text, "");
  return g_universe_number_text;
}

/** One class of univrtns_class_letter. */
#define LETTER_IF(value, letter) if (c == value) strcpy(g_universe_number_text, letter)

/** @brief Returns the letter of a star/planet class (A-N, S, otherwise T) in the shared buffer.
 *  @note [asm] DOS VA 0x5ed87, 549 bytes. */
char *univrtns_class_letter(signed char c)
{
  LETTER_IF(0, "A");
  else LETTER_IF(1, "B");
  else LETTER_IF(2, "C");
  else LETTER_IF(3, "D");
  else LETTER_IF(4, "E");
  else LETTER_IF(5, "F");
  else LETTER_IF(6, "G");
  else LETTER_IF(7, "H");
  else LETTER_IF(8, "I");
  else LETTER_IF(9, "J");
  else LETTER_IF(10, "K");
  else LETTER_IF(11, "L");
  else LETTER_IF(12, "M");
  else LETTER_IF(13, "N");
  else LETTER_IF(14, "S");
  else strcpy(g_universe_number_text, "T");
  return g_universe_number_text;
}

/** @brief Wraps @p text into lines no wider than @p width pixels; returns a null-terminated array of heap strings (blank line for each
 *  line break), or 0 when @p text is 0.
 *  @note [asm] DOS VA 0x5efac, 694 bytes. */
char **univrtns_wrap_text(char *text, int unused, short width)
{
  int count;
  int capacity;
  char **lines;
  char *p;
  char *q;
  size_t n;
  size_t keep;

  capacity = 0;
  count = 0;
  if (text == 0) {
    return 0;
  }
  lines = 0;
  cpputils_grow_array((int *)&lines, &capacity, count + 2, 4, "cvt string");
  p = text;
  while ((bool)isspace(*p)) {
    p++;
  }
  if (!*p) {
    lines[count] = (char *)mem_alloc(1, "empty", "..\\astro\\univrtns.cpp", 0x286);
    *lines[count] = 0;
    count++;
  }
  while (*p) {
    n = 1;
    q = p;
    while (text_pixel_width(p, n) < width) {
      n++;
      q++;
      if (!*q) break;
      if (*q == '\r' || *q == '\n') break;
    }
    n--;
    if (*q) {
      if (*q != '\r' && *q != '\n') {
        n--;
        keep = n;
        while (!(bool)isspace(p[n]) && n != 0) {
          n--;
        }
        if (n == 0) {
          n = keep - 1;
        }
      }
    }
    cpputils_grow_array((int *)&lines, &capacity, count + 1, 4, "cvt string");
    lines[count] = (char *)mem_alloc(n + 1, "string", "..\\astro\\univrtns.cpp", 0x2a4);
    memcpy(lines[count], p, n);
    lines[count][n] = 0;
    count++;
    p += n;
    if (*q == '\r' || *q == '\n') {
      cpputils_grow_array((int *)&lines, &capacity, count + 1, 4, "cvt string");
      lines[count] = (char *)mem_alloc(1, "crlf", "..\\astro\\univrtns.cpp", 0x2ae);
      *lines[count] = 0;
      count++;
    }
    while ((bool)isspace(*p)) {
      p++;
    }
  }
  cpputils_grow_array((int *)&lines, &capacity, count + 1, 4, "cvt string");
  lines[count] = 0;
  return lines;
}

/** @brief Frees a null-terminated line array returned by univrtns_wrap_text.
 *  @note [asm] DOS VA 0x5f262, 95 bytes. */
void univrtns_free_lines(void **lines)
{
  void **p;

  if (lines != 0) {
    p = lines;
    while (*p != 0) {
      mem_free(*p, "..\\astro\\univrtns.cpp", 0x32d);
      p++;
    }
    mem_free(lines, "..\\astro\\univrtns.cpp", 0x331);
  }
  return;
}

TriggerHandlerFunction univrtns_get_handler(TriggerHandler *handler);

/** @brief Runs what a dynamic trigger does when it fires, if anything.
 *  @note [asm] DOS VA 0x5f2c1, 56 bytes. */
void univrtns_call_handler(TriggerHandler *handler)
{
  TriggerHandler *fired;
  TriggerHandlerFunction run;

  fired = handler;
  run = univrtns_get_handler(fired);
  if (run != 0) {
    run(fired);
  }
  return;
}

/** @brief Returns the function a dynamic trigger runs.
 *  @note [asm] DOS VA 0x5f31c, 31 bytes. */
TriggerHandlerFunction univrtns_get_handler(TriggerHandler *handler)
{
  return handler->run;
}
