/** @file univrtns.cpp
 *  @brief astro\univrtns.cpp: text helpers of the astrogation screens: stardate and coordinate formatting, class letters, line wrapping.
 *
 *  DOS STTNG.OVL 0x5ebfe-0x5f320.  Compiled with Watcom 10.0a `-3s -od -d2 -s`, compared by tools/src/verify_trek.py.
 *  Logic identical on DOS and Mac; no platform code. */

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <string.h>

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
void  crt_itoa(int value, char *buf, int radix);                  /* itoa */
}
void  cpputils_grow_array(int *array, int *capacity, int count, int size, const char *tag);   /* grows a pointer array */
int   text_pixel_width(char *text, unsigned len);                         /* pixel width of the first len characters */
void  mem_free(void *p, const char *file, int line);
extern char g_numbuf[];               /**< 0x210870: shared result buffer */

/** @brief Appends the decimal digits of @p v (1 to 6) to @p out.
 *  @note [asm] DOS VA 0x5ecb2, 213 bytes. */
void univrtns_append_number(short v, char *out)
{
  char digits[8];

  if (v < 0) {
    strcat(out, "-");
  }
  crt_itoa((int)v, digits, 10);
  strncat(out, digits, v < 10 ? 1 : v < 100 ? 2 : v < 1000 ? 3 : v < 10000 ? 4 : v < 100000 ? 5 : 6);
}

/** @brief Formats a fixed-point value as "[-]whole.frac" into the shared buffer.
 *  @note [asm] DOS VA 0x5ebfe, 180 bytes. */
char *univrtns_format_fixed(short v)
{
  short whole;
  short frac;

  g_numbuf[0] = 0;
  if (v < 0) {
    strcpy(g_numbuf, "-");
    v = v * -1;
  }
  whole = v / 10;
  frac = v - whole * 10;
  univrtns_append_number(whole, g_numbuf);
  strcat(g_numbuf, ".");
  univrtns_append_number(frac, g_numbuf);
  strcat(g_numbuf, "");
  return g_numbuf;
}

/** @brief Returns the letter of a star/planet class (A-N, S, otherwise T) in the shared buffer.
 *  @note [asm] DOS VA 0x5ed87, 549 bytes. */
char *univrtns_class_letter(signed char c)
{
  if (c == 0) strcpy(g_numbuf, "A");
  else if (c == 1) strcpy(g_numbuf, "B");
  else if (c == 2) strcpy(g_numbuf, "C");
  else if (c == 3) strcpy(g_numbuf, "D");
  else if (c == 4) strcpy(g_numbuf, "E");
  else if (c == 5) strcpy(g_numbuf, "F");
  else if (c == 6) strcpy(g_numbuf, "G");
  else if (c == 7) strcpy(g_numbuf, "H");
  else if (c == 8) strcpy(g_numbuf, "I");
  else if (c == 9) strcpy(g_numbuf, "J");
  else if (c == 10) strcpy(g_numbuf, "K");
  else if (c == 11) strcpy(g_numbuf, "L");
  else if (c == 12) strcpy(g_numbuf, "M");
  else if (c == 13) strcpy(g_numbuf, "N");
  else if (c == 14) strcpy(g_numbuf, "S");
  else strcpy(g_numbuf, "T");
  return g_numbuf;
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
    while ((int)text_pixel_width(p, n) < (int)width) {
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

int univrtns_get_handler(int obj);

/** @brief Calls the handler stored at +0x2c of @p obj, if any, with @p obj.
 *  @note [asm] DOS VA 0x5f2c1, 56 bytes. */
void univrtns_call_handler(int obj)
{
  int o;
  void (*fn)(int);

  o = obj;
  fn = (void (*)(int))univrtns_get_handler(o);
  if (fn != 0) {
    fn(o);
  }
  return;
}

/** @brief Returns the handler pointer stored at +0x2c of @p obj.
 *  @note [asm] DOS VA 0x5f31c, 31 bytes. */
int univrtns_get_handler(int obj)
{
  return *(int *)(obj + 0x2c);
}
