/** @file resmgr.cpp
 *  @brief ZIP resource archive manager, background chunked loader, and .MRG indexed table access.
 *  @note [asm] DOS STTNG.OVL 0x20fb9..0x21bab.
 */

#define NOPROTO_resmgr_close_archive
#define NOPROTO_resmgr_background_finish
#define NOPROTO_resmgr_background_read
#define NOPROTO_resmgr_mrg_open
#define NOPROTO_resmgr_mrg_close
#define NOPROTO_resmgr_entry_ptr

#include "platform.h"
#include "types.h"
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"

/** Data directory prefix prepended to sttng.zip, MISC\ and VOICE\ resource paths. [dec] (DOS 0x1895f0) */
extern byte g_cd_path;  /**< DOS 0x1895f0 */

/** Open zip record for the game resource archive (sttng.zip) used by resmgr. [dec] (DOS 0x18aafc) */
extern byte g_resource_zip;  /**< DOS 0x18aafc */

extern "C" int crt_sprintf(char *dst, const char *fmt, ...);

struct MrgArchive {
  uint32_t vtbl_or_flags;
  short entry_count;
  short pad_06;
  uint32_t unused_08;
  int *offsets;
};

void resmgr_close_archive(void);
void resmgr_background_finish(void);
int resmgr_background_read(int target_ticks, int *bytes_loaded_out);
MrgArchive *resmgr_mrg_open(MrgArchive *mrg, int res_name);
MrgArchive *resmgr_mrg_close(MrgArchive *mrg, int dtor_flags);
void *resmgr_entry_ptr(MrgArchive *mrg, short entry_index);

/** Handle of the background file being streamed into memory by resmgr. [inf] (DOS 0x102f78) */
extern int g_bg_handle;  /**< DOS 0x102f78 */
/** Ticks allowed per 2 KB of background loading. [inf] (DOS 0x102f7c) */
extern int g_bg_ticks_per_2k;  /**< DOS 0x102f7c */
/** Write pointer of the background load buffer. [inf] (DOS 0x18ee68) */
extern char *g_bg_write_ptr;  /**< DOS 0x18ee68 */
/** Bytes remaining to be background-loaded. [inf] (DOS 0x18ee6c) */
extern int g_bg_remaining;  /**< DOS 0x18ee6c */
/** Non-zero once the background load has finished. [inf] (DOS 0x18ee70) */
extern int g_bg_loaded;  /**< DOS 0x18ee70 */
#define g_clock_signed    (*(int *)&g_game_clock)

/** @brief Open STTNG.ZIP and register all local and CD-ROM resource directory prefixes.
 *  @note [asm] DOS VA 0x20fb9, 1500 bytes. */
void resmgr_init(void *cache_entries)
{
  char path_buf[144];

  crt_sprintf(path_buf, "%s%s", &g_cd_path, "sttng.zip");
  if (zip_open((ZipDir *)&g_resource_zip, (char *)path_buf, (void (*)(int))cache_entries) != 0) {
    mono_print("%s\n", "Cannot open resource file");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0xb1);
    sttng_fatal_error(0, "Cannot open resource file", config_error_exit_code());
  }
  crt_sprintf(path_buf, "%sMISC\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x21);
  crt_sprintf(path_buf, "%sVOICE\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x22);
  crt_sprintf(path_buf, "%sSCR\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x25);
  crt_sprintf(path_buf, "%sBST\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x26);
  crt_sprintf(path_buf, "%sVOICE.0\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x28);
  crt_sprintf(path_buf, "%sVOICE.1\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x29);
  crt_sprintf(path_buf, "%sVOICE.2\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x2a);
  crt_sprintf(path_buf, "%sVOICE.3\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x2b);
  crt_sprintf(path_buf, "%sVOICE.4\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x2c);
  crt_sprintf(path_buf, "%sVOICE.5\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x2d);
  crt_sprintf(path_buf, "%sVOICE.6\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x2e);
  crt_sprintf(path_buf, "%sVOICE.7\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x2f);
  crt_sprintf(path_buf, "%sVOICE.8\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, (int)0x30);
  crt_sprintf(path_buf, "%sVOICE.f\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, 0x31);
  crt_sprintf(path_buf, "%sVOICE.9\\", &g_cd_path);
  newwins_register_directory((char *)path_buf, 0x32);
  crt_sprintf(path_buf, "%sMISC\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x41);
  crt_sprintf(path_buf, "%sVOICE\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x42);
  crt_sprintf(path_buf, "%sSCR\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x45);
  crt_sprintf(path_buf, "%sBST\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x46);
  crt_sprintf(path_buf, "%sVOICE.0\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x50);
  crt_sprintf(path_buf, "%sVOICE.1\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x51);
  crt_sprintf(path_buf, "%sVOICE.2\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x52);
  crt_sprintf(path_buf, "%sVOICE.3\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x53);
  crt_sprintf(path_buf, "%sVOICE.4\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x54);
  crt_sprintf(path_buf, "%sVOICE.5\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x55);
  crt_sprintf(path_buf, "%sVOICE.6\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x56);
  crt_sprintf(path_buf, "%sVOICE.7\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x57);
  crt_sprintf(path_buf, "%sVOICE.8\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x58);
  crt_sprintf(path_buf, "%sVOICE.f\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x59);
  crt_sprintf(path_buf, "%sVOICE.9\\", &g_install_path);
  newwins_register_directory((char *)path_buf, 0x5a);
  newwins_register_directory((char *)&g_cd_path, 0x20);
  newwins_register_directory((char *)&g_install_path, 0x40);
}

/** @brief Close the main STTNG.ZIP resource archive.
 *  @note [asm] DOS VA 0x21595, 31 bytes. */
void resmgr_close_archive(void)
{
  zip_close((ZipDir *)&g_resource_zip);
}

/** @brief Return true if a named resource exists in the archive or registered paths.
 *  @note [asm] DOS VA 0x215b4, 88 bytes. */
bool resmgr_exists(char *res_name)
{
  if (res_name == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  return zip_find((ZipDir *)&g_resource_zip, (char *)res_name) != 0;
}

/** @brief Load an entire named resource into heap memory, returning NULL on failure.
 *  @note Mac TrekGame.ppc: 0x190b4c.
 *  @note [asm] DOS VA 0x2160c, 73 bytes. */
int resmgr_load(char *res_name, SCRIPT *out_size)
{
  int buffer = 0;

  if (zip_load((ZipDir *)&g_resource_zip, (char *)res_name, (void *)&buffer, (unsigned long *)out_size) == -1) {
    buffer = 0;
  }
  return buffer;
}

/** @brief Free a resource buffer previously allocated by the resource manager.
 *  @note [asm] DOS VA 0x21655, 68 bytes. */
void resmgr_free(ListNode *res_buf)
{
  if (res_buf == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  mem_free((int)res_buf, (int)("..\\lib\\resmgr.cpp"), 0x14a);
}

/** @brief Open a streaming resource handle inside STTNG.ZIP.
 *  @note Mac TrekGame.ppc: 0x190bfc.
 *  @note [asm] DOS VA 0x21699, 57 bytes. */
int resmgr_stream_open(int res_name, int out_size)
{
  int handle = zip_fopen((ZipDir *)&g_resource_zip, (char *)res_name, (unsigned long *)out_size);
  if (handle < 0) {
    /* Debug trace compiled out in release build. */
  }
  return handle;
}

/** @brief Read bytes from an open streaming resource handle.
 *  @note [asm] DOS VA 0x216d2, 61 bytes. */
uint resmgr_stream_read(int handle, int dst_buf, int byte_count)
{
  uint bytes_read = zip_fread((ZipDir *)&g_resource_zip, handle, (void *)dst_buf, byte_count);
  if ((int)bytes_read < 0) {
    /* Debug trace compiled out in release build. */
  }
  return bytes_read;
}

/** @brief Seek within an open streaming resource handle.
 *  @note Mac TrekGame.ppc: 0x190ce0.
 *  @note [asm] DOS VA 0x2170f, 43 bytes. */
void resmgr_stream_seek(int handle, int offset, int origin)
{
  zip_fseek((ZipDir *)&g_resource_zip, handle, offset, origin);
}

/** @brief Close an open streaming resource handle.
 *  @note Mac TrekGame.ppc: 0x190d20.
 *  @note [asm] DOS VA 0x2173a, 35 bytes. */
void resmgr_stream_close(int handle)
{
  zip_fclose((ZipDir *)&g_resource_zip, handle);
}

/** @brief Start asynchronous/chunked background loading of a named resource file.
 *  @note [asm] DOS VA 0x2175d, 291 bytes. */
void *resmgr_background_start(char *res_name)
{
  int handle;

  if (g_bg_handle != -1) {
    return 0;
  }
  handle = zip_fopen((ZipDir *)&g_resource_zip, (char *)res_name, (unsigned long *)&g_bg_remaining);
  if (handle < 0) {
    mono_print("%s\n", "Couldn't open BG file");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0x193);
    sttng_fatal_error(0, "Couldn't open BG file", config_error_exit_code());
  }
  g_bg_handle = handle;
  g_bg_loaded = 0;
  g_bg_ticks_per_2k = -1;
  g_bg_write_ptr = (char *)mem_alloc(g_bg_remaining, "bgload", "..\\lib\\resmgr.cpp", 0x199);
  if (g_bg_write_ptr == 0) {
    mono_print("%s\n", "Couldn't allocate BG load memory");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0x19a);
    sttng_fatal_error(0, "Couldn't allocate BG load memory", config_error_exit_code());
  }
  return g_bg_write_ptr;
}

/** @brief Pump one time-sliced chunk of the active background resource read.
 *  @note [asm] DOS VA 0x21880, 506 bytes. */
int resmgr_background_read(int target_ticks, int *bytes_loaded_out)
{
  int start_clock = g_clock_signed;
  int bytes_read;
  int is_done = 0;
  int chunk_bytes;
  int blocks_2k;

  if (g_bg_remaining <= 0) {
    *bytes_loaded_out = g_bg_loaded;
    return 1;
  }
  if (g_bg_ticks_per_2k == -1) {
    if (g_bg_remaining < 0x800) {
      chunk_bytes = g_bg_remaining;
      is_done = 1;
    } else {
      chunk_bytes = 0x800;
      bytes_read = zip_fread((ZipDir *)&g_resource_zip, g_bg_handle, (void *)g_bg_write_ptr, chunk_bytes);
      if (bytes_read < 0) {
        mono_print("%s\n", "Bad read in BG res reader");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0x1b6);
        sttng_fatal_error(0, "Bad read in BG res reader", config_error_exit_code());
      }
      g_bg_ticks_per_2k = g_clock_signed - start_clock;
    }
  } else {
    blocks_2k = target_ticks / (g_bg_ticks_per_2k < 1 ? 1 : g_bg_ticks_per_2k);
    if (blocks_2k == 0) {
      blocks_2k = 1;
    }
    chunk_bytes = blocks_2k << 11;
    if (chunk_bytes >= g_bg_remaining) {
      chunk_bytes = g_bg_remaining;
      is_done = 1;
    }
    bytes_read = zip_fread((ZipDir *)&g_resource_zip, g_bg_handle, (void *)g_bg_write_ptr, chunk_bytes);
    if (bytes_read < 0) {
      mono_print("%s\n", "Bad read in BG res reader");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0x1c9);
      sttng_fatal_error(0, "Bad read in BG res reader", config_error_exit_code());
    }
    g_bg_ticks_per_2k = (g_clock_signed - start_clock) / blocks_2k;
  }
  g_bg_write_ptr += chunk_bytes;
  g_bg_remaining -= chunk_bytes;
  g_bg_loaded += chunk_bytes;
  *bytes_loaded_out = g_bg_loaded;
  return is_done;
}

/** @brief Finish and close the active background resource stream.
 *  @note [asm] DOS VA 0x21a7a, 47 bytes. */
void resmgr_background_finish(void)
{
  zip_fclose((ZipDir *)&g_resource_zip, g_bg_handle);
  g_bg_handle = -1;
}

/** @brief Construct an MrgArchive index wrapper by loading a .MRG table resource.
 *  @note [asm] DOS VA 0x21aa9, 123 bytes. */
MrgArchive *resmgr_mrg_open(MrgArchive *mrg, int res_name)
{
  if (res_name == 0) {
    mrg->entry_count = 0;
    mrg->unused_08 = 0;
    mrg->offsets = 0;
  } else {
    char *raw_data = (char *)resmgr_load((char *)res_name, (SCRIPT *)(resource_size_unused()));
    short *count_ptr = (short *)raw_data;
    int *offset_table = (int *)(raw_data + 2);
    mrg->entry_count = *count_ptr;
    mrg->offsets = offset_table;
  }
  return mrg;
}

/** @brief Destroy an MrgArchive wrapper and free its underlying .MRG resource buffer.
 *  @note [asm] DOS VA 0x21b24, 46 bytes. */
MrgArchive *resmgr_mrg_close(MrgArchive *mrg, int dtor_flags)
{
  resmgr_free((ListNode *)((char *)mrg->offsets - 2));
  return mrg;
}

/** @brief Look up a pointer to an indexed entry inside a loaded .MRG resource table.
 *  @note [asm] DOS VA 0x21b52, 89 bytes. */
void *resmgr_entry_ptr(MrgArchive *mrg, short entry_index)
{
  if (entry_index >= mrg->entry_count) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  return (void *)(mrg->offsets[entry_index] + ((int)mrg->offsets - 2));
}
