/** @file sttng3d.cpp
 *  @brief 3d\sttng3d.cpp: file and memory glue of the 3D library (the "3DALLOC" layer): the library calls these instead of the C runtime.
 *
 *  DOS STTNG.OVL 0x9a744-0x9ab7f.  The 3D code reads its model files through the game's resource manager: a file is opened by name from
 *  STTNG.ZIP (`sttng3d_open`), then read through a 4 KB buffer (`sttng3d_getc`, `sttng3d_read`).  Memory comes from `mem_alloc` tagged "3DALLOC" (the
 *  read buffer "iobuf").  The empty stubs are debugging hooks compiled out of the retail build.  The logic is identical on DOS and
 *  Mac (Mac TrekGame.ppc 0x19b140..); no platform code here.  Compiled with Watcom 10.0a `-3s -od -d2 -s`, compared by
 *  tools/src/verify_trek.py. */

#include "platform.h"
#include "types.h"
#include <string.h>
#include "trace.h"

/** The read buffer of 3D files, and the most read at once. */
#define IO_BUFFER_BYTES 0x1000
/** What sttng3d_getc and sttng3d_read return at the end of the file or on an error. */
#define READ_FAILED 0xffffffff

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
}
bool mem_free(int ptr, char *file, int line);
int resmgr_stream_open(int res_name, int out_size);          /* open a resource by name, returns handle or <0 */
uint resmgr_stream_read(int handle, int dst_buf, int byte_count);          /* read bytes from a resource handle */
void resmgr_stream_seek(int handle, int offset, int origin);          /* seek a resource handle */
void resmgr_stream_close(int handle);          /* close a resource handle */
int config_error_exit_code(void);
void  sttng_fatal_error(int code, char *message, int unused);
int crt_strcmp(int a, int b);

extern int   g_3d_handle;          /**< 0x1683a8: resource handle of the open model file, -1 when none */
extern char *g_3d_buffer;          /**< 0x2114cc: 4096-byte read buffer */
extern char *g_3d_next;            /**< 0x2114d0: next unread byte in the buffer */
extern int   g_3d_left;            /**< 0x2114d4: unread bytes left in the buffer */

/** @brief Prints a message line to the debug monitor.  [dec] 0x9a744 */
void sttng3d_mono_print_wrapper(int message)
{
  mono_print("%s\n", message);
  return;
}

/** @brief Debug hook, compiled out of the retail build.  [dec] 0x9a767 */
void sttng3d_debug_enter_stub(void)
{
  return;
}

/** @brief Debug hook, compiled out of the retail build.  [dec] 0x9a778 */
void sttng3d_debug_leave_stub(void)
{
  return;
}

/** @brief Allocates zeroed memory for the 3D library.  [dec] 0x9a789 (`mem_alloc` with the allocator tag "3DALLOC") */
void *sttng3d_alloc(unsigned size)
{
  return mem_alloc(size, "3DALLOC", "..\\3d\\sttng3d.cpp", 0x12f);
}

/** @brief Frees memory allocated by the 3D library (no-op for null).  [dec] 0x9a7bf */
void sttng3d_free(int p)
{
  if (p != 0) {
    mem_free(p, "..\\3d\\sttng3d.cpp", 0x141);
  }
  return;
}

/** @brief Opens a 3D file (name without directory) from the resource archive and allocates the read buffer.  [dec] 0x9a7ed
 *  Only one file can be open at a time.  @return 1 on success, 0 on failure.
 *  @note NEAR (273 against 270 bytes): the original keeps one stack slot fewer and loads `name` before incrementing it. */
int sttng3d_open(char *path, char *mode)
{
  char info[4];
  char *name;

  name = strrchr(path, 0x5c);
  if (name == 0) {
    name = path;
  } else {
    name++;
  }
  if (g_3d_handle >= 0 || mode == 0) {
    sttng3d_mono_print_wrapper((int)"File handle has already been used!\n");
    return 0;
  }
  g_3d_handle = resmgr_stream_open((int)name, (int)info);
  if (g_3d_handle < 0) {
    return 0;
  }
  g_3d_buffer = (char *)mem_alloc(IO_BUFFER_BYTES, "iobuf", "..\\3d\\sttng3d.cpp", 0x169);
  if (g_3d_buffer == 0) {
    trace("%s\n", "no mem");
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\3d\\sttng3d.cpp", 0x16b);
    sttng_fatal_error(0, "no mem", config_error_exit_code());
  }
  g_3d_left = 0;
  return 1;
}

/** @brief Closes the open 3D file and frees its buffer.  [dec] 0x9a8fb */
void sttng3d_close(void)
{
  resmgr_stream_close(g_3d_handle);
  if (g_3d_buffer != 0) {
    mem_free((int)g_3d_buffer, "..\\3d\\sttng3d.cpp", 0x17f);
    g_3d_buffer = 0;
  }
  g_3d_handle = 0xffffffff;
  return;
}

/** @brief Reads one byte from the open file; refills the buffer when empty.  @return the byte, or 0xffffffff at end of file.  [dec] 0x9a950
 *  @note NEAR: only `movzx` against the original's `xor eax,eax; mov al,..` differs (compiler version). */
unsigned sttng3d_getc(void)
{
  unsigned char c;

  if (g_3d_left-- < 1) {
    g_3d_left = resmgr_stream_read(g_3d_handle, (int)g_3d_buffer, IO_BUFFER_BYTES);
    if (g_3d_left < 0) {
      return READ_FAILED;
    }
    g_3d_next = g_3d_buffer;
    g_3d_left = g_3d_left - 1;
  }
  c = *g_3d_next++;
  return c;
}

/** @brief Reads @p count bytes from the open file into @p dest.  @return @p count, or 0xffffffff on a read error.  [dec] 0x9a9ce
 *  @note NEAR (235 against 234 bytes): frame-slot difference in the loop locals. */
unsigned sttng3d_read(void *dest, int count)
{
  if (count <= g_3d_left) {
    memcpy(dest, g_3d_next, count);
    g_3d_next += count;
    g_3d_left -= count;
  } else {
    char *dst;
    int got;
    int remaining;
    int chunk;

    remaining = count;
    memcpy(dest, g_3d_next, g_3d_left);
    dst = (char *)dest + g_3d_left;
    remaining -= g_3d_left;
    g_3d_left = 0;
    while (remaining != 0) {
      chunk = remaining < IO_BUFFER_BYTES ? remaining : IO_BUFFER_BYTES;
      got = resmgr_stream_read(g_3d_handle, (int)dst, chunk);
      if (got < 0) {
        return READ_FAILED;
      }
      dst += got;
      remaining -= got;
    }
  }
  return count;
}

/** @brief Seeks the open file (resets the read buffer).  [dec] 0x9aae3 */
int sttng3d_seek(int offset, int whence)
{
  g_3d_left = 0;
  resmgr_stream_seek(g_3d_handle, offset, whence);
  return 1;
}

/** @brief Wrapper for strcpy.  [dec] 0x9ab20 */
void sttng3d_strcpy_wrapper(char *dst, char *src)
{
  strcpy(dst, src);
  return;
}

/** @brief Wrapper for strcat.  [dec] 0x9ab41 */
void sttng3d_strcat_wrapper(char *dst, char *src)
{
  strcat(dst, src);
  return;
}

/** @brief Wrapper for a runtime routine (0xb2860, two arguments, 32-bit result; Ghidra typed it 64-bit).  [dec] 0x9ab62 */
int sttng3d_compare_names(int a, int b)
{
  return crt_strcmp(a, b);
}

/** @brief Read-only 3D file I/O write stub; prints a warning to the mono monitor and returns 0.
 *  @note [dec] DOS VA 0x9aab8, 43 bytes. */
int sttng3d_write_stub(void)
{
  mono_print("Writing should not be happening\n");
  return 0;
}

/** @brief Copies @p src path into @p dst, stripping any existing file extension and appending '.' + @p ext.
 *  @param dst  destination path buffer.
 *  @param src  source filename (leading '.' or '\\.' path components are preserved).
 *  @param ext  replacement extension without leading dot.
 *  @note [asm] DOS VA 0x9ab8b, 131 bytes. */
void sttng3d_replace_ext(char *dst, signed char *src, char *ext)
{
  signed char prev = '.';
  while (*src != 0) {
    if (*src == '.' && !(prev == '.' || prev == '\\')) {
      break;
    }
    prev = *src++;
    *dst++ = prev;
  }
  *dst++ = '.';
  while (*ext) {
    *dst++ = *ext++;
  }
  *dst = '\0';
}
