/** @file resmgr.cpp
 *  @brief ZIP resource archive manager, background chunked loader, and .MRG indexed table access.
 *  @note [asm] DOS STTNG.OVL 0x20fb9..0x21bab.
 */

#define NOPROTO_resmgr_21595
#define NOPROTO_resmgr_21a7a
#define NOPROTO_resmgr_bad_read_bg
#define NOPROTO_resmgr_21aa9
#define NOPROTO_resmgr_free_entry_data
#define NOPROTO_resmgr_entry_ptr

#include "platform.h"
#include "types.h"
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"

/** Data directory prefix prepended to sttng.zip, MISC\ and VOICE\ resource paths. [dec] Was Ghidra DAT_001895f0 (DOS 0x1895f0). */
#define g_data_dir_prefix (DAT_001895f0)

/** Open zip record for the game resource archive (sttng.zip) used by resmgr. [dec] Was Ghidra DAT_0018aafc (DOS 0x18aafc). */
#define g_resource_zip (DAT_0018aafc)

extern "C" int runtime_b0b03(char *dst, const char *fmt, ...);

struct MrgArchive {
  uint32_t vtbl_or_flags;
  short entry_count;
  short pad_06;
  uint32_t field_08;
  int *offsets;
};

void resmgr_21595(void);
void resmgr_21a7a(void);
int resmgr_bad_read_bg(int target_ticks, int *bytes_loaded_out);
MrgArchive *resmgr_21aa9(MrgArchive *mrg, int res_name);
MrgArchive *resmgr_free_entry_data(MrgArchive *mrg, undefined4 dtor_flags);
void *resmgr_entry_ptr(MrgArchive *mrg, short entry_index);

/** Handle of the background file being streamed into memory by resmgr. [inf] Was Ghidra DAT_00102f78 (DOS 0x102f78). */
#define g_bg_handle       (*(int *)&DAT_00102f78)
/** Ticks allowed per 2 KB of background loading. [inf] Was Ghidra DAT_00102f7c (DOS 0x102f7c). */
#define g_bg_ticks_per_2k (*(int *)&DAT_00102f7c)
/** Write pointer of the background load buffer. [inf] Was Ghidra DAT_0018ee68 (DOS 0x18ee68). */
#define g_bg_write_ptr    (*(char **)&DAT_0018ee68)
/** Bytes remaining to be background-loaded. [inf] Was Ghidra DAT_0018ee6c (DOS 0x18ee6c). */
#define g_bg_remaining    (*(int *)&DAT_0018ee6c)
/** Non-zero once the background load has finished. [inf] Was Ghidra DAT_0018ee70 (DOS 0x18ee70). */
#define g_bg_loaded       (*(int *)&DAT_0018ee70)
#define g_clock_signed    (*(int *)&g_game_clock)

/** @brief Open STTNG.ZIP and register all local and CD-ROM resource directory prefixes.
 *  @note [asm] DOS VA 0x20fb9, 1500 bytes. */
void resmgr_cannot_open_resource(undefined4 cache_entries)
{
  char path_buf[144];

  runtime_b0b03(path_buf, "%s%s", &g_data_dir_prefix, "sttng.zip");
  if (zip_open(&g_resource_zip, path_buf, cache_entries) != 0) {
    mono_print("%s\n", "Cannot open resource file");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0xb1);
    sttng_fatal_error(0, "Cannot open resource file", config_error_exit_code());
  }
  runtime_b0b03(path_buf, "%sMISC\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x21);
  runtime_b0b03(path_buf, "%sVOICE\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x22);
  runtime_b0b03(path_buf, "%sSCR\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x25);
  runtime_b0b03(path_buf, "%sBST\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x26);
  runtime_b0b03(path_buf, "%sVOICE.0\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x28);
  runtime_b0b03(path_buf, "%sVOICE.1\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x29);
  runtime_b0b03(path_buf, "%sVOICE.2\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x2a);
  runtime_b0b03(path_buf, "%sVOICE.3\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x2b);
  runtime_b0b03(path_buf, "%sVOICE.4\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x2c);
  runtime_b0b03(path_buf, "%sVOICE.5\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x2d);
  runtime_b0b03(path_buf, "%sVOICE.6\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x2e);
  runtime_b0b03(path_buf, "%sVOICE.7\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x2f);
  runtime_b0b03(path_buf, "%sVOICE.8\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x30);
  runtime_b0b03(path_buf, "%sVOICE.f\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x31);
  runtime_b0b03(path_buf, "%sVOICE.9\\", &g_data_dir_prefix);
  newwins_register_directory(path_buf, 0x32);
  runtime_b0b03(path_buf, "%sMISC\\", &g_install_path);
  newwins_register_directory(path_buf, 0x41);
  runtime_b0b03(path_buf, "%sVOICE\\", &g_install_path);
  newwins_register_directory(path_buf, 0x42);
  runtime_b0b03(path_buf, "%sSCR\\", &g_install_path);
  newwins_register_directory(path_buf, 0x45);
  runtime_b0b03(path_buf, "%sBST\\", &g_install_path);
  newwins_register_directory(path_buf, 0x46);
  runtime_b0b03(path_buf, "%sVOICE.0\\", &g_install_path);
  newwins_register_directory(path_buf, 0x50);
  runtime_b0b03(path_buf, "%sVOICE.1\\", &g_install_path);
  newwins_register_directory(path_buf, 0x51);
  runtime_b0b03(path_buf, "%sVOICE.2\\", &g_install_path);
  newwins_register_directory(path_buf, 0x52);
  runtime_b0b03(path_buf, "%sVOICE.3\\", &g_install_path);
  newwins_register_directory(path_buf, 0x53);
  runtime_b0b03(path_buf, "%sVOICE.4\\", &g_install_path);
  newwins_register_directory(path_buf, 0x54);
  runtime_b0b03(path_buf, "%sVOICE.5\\", &g_install_path);
  newwins_register_directory(path_buf, 0x55);
  runtime_b0b03(path_buf, "%sVOICE.6\\", &g_install_path);
  newwins_register_directory(path_buf, 0x56);
  runtime_b0b03(path_buf, "%sVOICE.7\\", &g_install_path);
  newwins_register_directory(path_buf, 0x57);
  runtime_b0b03(path_buf, "%sVOICE.8\\", &g_install_path);
  newwins_register_directory(path_buf, 0x58);
  runtime_b0b03(path_buf, "%sVOICE.f\\", &g_install_path);
  newwins_register_directory(path_buf, 0x59);
  runtime_b0b03(path_buf, "%sVOICE.9\\", &g_install_path);
  newwins_register_directory(path_buf, 0x5a);
  newwins_register_directory(&g_data_dir_prefix, 0x20);
  newwins_register_directory(&g_install_path, 0x40);
}

/** @brief Close the main STTNG.ZIP resource archive.
 *  @note [asm] DOS VA 0x21595, 31 bytes. */
void resmgr_21595(void)
{
  zip_close(&g_resource_zip);
}

/** @brief Return true if a named resource exists in the archive or registered paths.
 *  @note [asm] DOS VA 0x215b4, 88 bytes. */
bool resmgr_215b4(int res_name)
{
  if (res_name == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  return zip_find(&g_resource_zip, res_name) != 0;
}

/** @brief Load an entire named resource into heap memory, returning NULL on failure.
 *  @note Mac TrekGame.ppc: 0x190b4c.
 *  @note [asm] DOS VA 0x2160c, 73 bytes. */
undefined4 resmgr_2160c(undefined4 res_name, SCRIPT *out_size)
{
  undefined4 buffer = 0;

  if (zip_load(&g_resource_zip, res_name, &buffer, out_size) == -1) {
    buffer = 0;
  }
  return buffer;
}

/** @brief Free a resource buffer previously allocated by the resource manager.
 *  @note [asm] DOS VA 0x21655, 68 bytes. */
void resmgr_free(Menu *res_buf)
{
  if (res_buf == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  sprite_free(res_buf, "..\\lib\\resmgr.cpp", 0x14a);
}

/** @brief Open a streaming resource handle inside STTNG.ZIP.
 *  @note Mac TrekGame.ppc: 0x190bfc.
 *  @note [asm] DOS VA 0x21699, 57 bytes. */
int resmgr_21699(undefined4 res_name, undefined4 out_size)
{
  int handle = zip_fopen(&g_resource_zip, res_name, out_size);
  if (handle < 0) {
    /* Debug trace compiled out in release build. */
  }
  return handle;
}

/** @brief Read bytes from an open streaming resource handle.
 *  @note [asm] DOS VA 0x216d2, 61 bytes. */
uint resmgr_216d2(undefined4 handle, undefined4 dst_buf, undefined4 byte_count)
{
  uint bytes_read = zip_fread(&g_resource_zip, handle, dst_buf, byte_count);
  if ((int)bytes_read < 0) {
    /* Debug trace compiled out in release build. */
  }
  return bytes_read;
}

/** @brief Seek within an open streaming resource handle.
 *  @note Mac TrekGame.ppc: 0x190ce0.
 *  @note [asm] DOS VA 0x2170f, 43 bytes. */
void resmgr_2170f(undefined4 handle, undefined4 offset, undefined4 origin)
{
  zip_fseek(&g_resource_zip, handle, offset, origin);
}

/** @brief Close an open streaming resource handle.
 *  @note Mac TrekGame.ppc: 0x190d20.
 *  @note [asm] DOS VA 0x2173a, 35 bytes. */
void resmgr_2173a(undefined4 handle)
{
  zip_fclose(&g_resource_zip, handle);
}

/** @brief Start asynchronous/chunked background loading of a named resource file.
 *  @note [asm] DOS VA 0x2175d, 291 bytes. */
void *resmgr_2175d(undefined4 res_name)
{
  int handle;

  if (g_bg_handle != -1) {
    return 0;
  }
  handle = zip_fopen(&g_resource_zip, res_name, &g_bg_remaining);
  if (handle < 0) {
    mono_print("%s\n", "Couldn't open BG file");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0x193);
    sttng_fatal_error(0, "Couldn't open BG file", config_error_exit_code());
  }
  g_bg_handle = handle;
  g_bg_loaded = 0;
  g_bg_ticks_per_2k = -1;
  g_bg_write_ptr = (char *)_ncalloc(g_bg_remaining, "bgload", "..\\lib\\resmgr.cpp", 0x199);
  if (g_bg_write_ptr == 0) {
    mono_print("%s\n", "Couldn't allocate BG load memory");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\lib\\resmgr.cpp", 0x19a);
    sttng_fatal_error(0, "Couldn't allocate BG load memory", config_error_exit_code());
  }
  return g_bg_write_ptr;
}

/** @brief Pump one time-sliced chunk of the active background resource read.
 *  @note [asm] DOS VA 0x21880, 506 bytes. */
int resmgr_bad_read_bg(int target_ticks, int *bytes_loaded_out)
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
      bytes_read = zip_fread(&g_resource_zip, g_bg_handle, g_bg_write_ptr, chunk_bytes);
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
    bytes_read = zip_fread(&g_resource_zip, g_bg_handle, g_bg_write_ptr, chunk_bytes);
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
void resmgr_21a7a(void)
{
  zip_fclose(&g_resource_zip, g_bg_handle);
  g_bg_handle = -1;
}

/** @brief Construct an MrgArchive index wrapper by loading a .MRG table resource.
 *  @note [asm] DOS VA 0x21aa9, 123 bytes. */
MrgArchive *resmgr_21aa9(MrgArchive *mrg, int res_name)
{
  if (res_name == 0) {
    mrg->entry_count = 0;
    mrg->field_08 = 0;
    mrg->offsets = 0;
  } else {
    char *raw_data = (char *)resmgr_2160c(res_name, (SCRIPT *)fvfaudio_16894());
    short *count_ptr = (short *)raw_data;
    int *offset_table = (int *)(raw_data + 2);
    mrg->entry_count = *count_ptr;
    mrg->offsets = offset_table;
  }
  return mrg;
}

/** @brief Destroy an MrgArchive wrapper and free its underlying .MRG resource buffer.
 *  @note [asm] DOS VA 0x21b24, 46 bytes. */
MrgArchive *resmgr_free_entry_data(MrgArchive *mrg, undefined4 dtor_flags)
{
  resmgr_free((Menu *)((char *)mrg->offsets - 2));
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
