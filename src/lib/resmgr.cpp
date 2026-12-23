/** @file resmgr.cpp
 *  @brief ZIP resource archive manager, background chunked loader, and .MRG indexed table access.
 *  @note [asm] DOS STTNG.OVL 0x20fb9..0x21bab.
 */


#include "fatal.h"
#include "minmax.h"
#include "platform.h"
#include "types.h"
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "config.h"
#include "crt.h"
#include "diff.h"
#include "dounzip.h"
#include "fvfaudio.h"
#include "newwins.h"
#include "sttng.h"
#include "trace.h"
#include "util.h"
#include "resmgr.h"

/* The background reader reads whole sectors of the CD. */
#define CD_SECTOR_BYTES 0x800
#define CD_SECTOR_SHIFT 11

/** Data directory prefix prepended to sttng.zip, MISC\ and VOICE\ resource paths. [dec] (DOS 0x1895f0) */
extern char g_cd_path[];  /**< DOS 0x1895f0 */

/** Open zip record for the game resource archive (sttng.zip) used by resmgr. [dec] (DOS 0x18aafc) */
extern ZipDir g_resource_zip;  /**< DOS 0x18aafc */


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
#define g_clock_signed    g_game_clock

/** Registers a directory of the CD or the installation under a number of LooseFileDir. */
#define REGISTER_DIRECTORY(root, name, id) \
  crt_sprintf(path_buf, "%s" name "\\", &root); \
  newwins_register_directory(path_buf, id)

/** @brief Open STTNG.ZIP and register all local and CD-ROM resource directory prefixes.
 *  @note [asm] DOS VA 0x20fb9, 1500 bytes. */
void resmgr_init(void (*pump)(int))
{
  char path_buf[144];

  crt_sprintf(path_buf, "%s%s", g_cd_path, "sttng.zip");
  if (zip_open(&g_resource_zip, path_buf, pump) != 0) {
    FATAL_ERROR("Cannot open resource file", "..\\lib\\resmgr.cpp", 0xb1);
  }
  REGISTER_DIRECTORY(g_cd_path, "MISC", CD_MISC);
  REGISTER_DIRECTORY(g_cd_path, "VOICE", CD_VOICE);
  REGISTER_DIRECTORY(g_cd_path, "SCR", CD_SCR);
  REGISTER_DIRECTORY(g_cd_path, "BST", CD_BST);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.0", CD_VOICE_0);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.1", CD_VOICE_1);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.2", CD_VOICE_2);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.3", CD_VOICE_3);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.4", CD_VOICE_4);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.5", CD_VOICE_5);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.6", CD_VOICE_6);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.7", CD_VOICE_7);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.8", CD_VOICE_8);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.f", CD_VOICE_F);
  REGISTER_DIRECTORY(g_cd_path, "VOICE.9", CD_VOICE_9);
  REGISTER_DIRECTORY(g_install_path, "MISC", BASE_MISC);
  REGISTER_DIRECTORY(g_install_path, "VOICE", BASE_VOICE);
  REGISTER_DIRECTORY(g_install_path, "SCR", BASE_SCR);
  REGISTER_DIRECTORY(g_install_path, "BST", BASE_BST);
  REGISTER_DIRECTORY(g_install_path, "VOICE.0", BASE_VOICE_0);
  REGISTER_DIRECTORY(g_install_path, "VOICE.1", BASE_VOICE_1);
  REGISTER_DIRECTORY(g_install_path, "VOICE.2", BASE_VOICE_2);
  REGISTER_DIRECTORY(g_install_path, "VOICE.3", BASE_VOICE_3);
  REGISTER_DIRECTORY(g_install_path, "VOICE.4", BASE_VOICE_4);
  REGISTER_DIRECTORY(g_install_path, "VOICE.5", BASE_VOICE_5);
  REGISTER_DIRECTORY(g_install_path, "VOICE.6", BASE_VOICE_6);
  REGISTER_DIRECTORY(g_install_path, "VOICE.7", BASE_VOICE_7);
  REGISTER_DIRECTORY(g_install_path, "VOICE.8", BASE_VOICE_8);
  REGISTER_DIRECTORY(g_install_path, "VOICE.f", BASE_VOICE_F);
  REGISTER_DIRECTORY(g_install_path, "VOICE.9", BASE_VOICE_9);
  newwins_register_directory(g_cd_path, CD_ROOT);
  newwins_register_directory(g_install_path, BASE_ROOT);
}

/** @brief Close the main STTNG.ZIP resource archive.
 *  @note [asm] DOS VA 0x21595, 31 bytes. */
void resmgr_close_archive(void)
{
  zip_close(&g_resource_zip);
}

/** @brief Return true if a named resource exists in the archive or registered paths.
 *  @note [asm] DOS VA 0x215b4, 88 bytes. */
bool resmgr_exists(char *res_name)
{
  if (res_name == 0) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  }
  return zip_find(&g_resource_zip, res_name) != 0;
}

/** @brief Load an entire named resource into heap memory, returning NULL on failure.
 *  @note Mac TrekGame.ppc: 0x190b4c.
 *  @note [asm] DOS VA 0x2160c, 73 bytes. */
void *resmgr_load(const char *res_name, int *out_size)
{
  void *buffer = 0;

  if (zip_load(&g_resource_zip, (char *)res_name, (unsigned char **)&buffer, (unsigned long *)out_size) == -1) {
    buffer = 0;
  }
  return buffer;
}

/** @brief Free a resource buffer previously allocated by the resource manager.
 *  @note [asm] DOS VA 0x21655, 68 bytes. */
void resmgr_free(void *res_buf)
{
  if (res_buf == 0) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  }
  mem_free(res_buf, "..\\lib\\resmgr.cpp", 0x14a);
}

/** @brief Open a streaming resource handle inside STTNG.ZIP.
 *  @note Mac TrekGame.ppc: 0x190bfc.
 *  @note [asm] DOS VA 0x21699, 57 bytes. */
int resmgr_stream_open(char *res_name, int *out_size)
{
  int handle = zip_fopen(&g_resource_zip, res_name, (unsigned long *)out_size);
  if (handle < 0) {
    /* Debug trace compiled out in release build. */
  }
  return handle;
}

/** @brief Read bytes from an open streaming resource handle.
 *  @note [asm] DOS VA 0x216d2, 61 bytes. */
uint resmgr_stream_read(int handle, void *dst_buf, int byte_count)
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
void resmgr_stream_seek(int handle, int offset, int origin)
{
  zip_fseek(&g_resource_zip, handle, offset, origin);
}

/** @brief Close an open streaming resource handle.
 *  @note Mac TrekGame.ppc: 0x190d20.
 *  @note [asm] DOS VA 0x2173a, 35 bytes. */
void resmgr_stream_close(int handle)
{
  zip_fclose(&g_resource_zip, handle);
}

/** @brief Start asynchronous/chunked background loading of a named resource file.
 *  @note [asm] DOS VA 0x2175d, 291 bytes. */
void *resmgr_background_start(char *res_name)
{
  int handle;

  if (g_bg_handle != -1) {
    return 0;
  }
  handle = zip_fopen(&g_resource_zip, res_name, (unsigned long *)&g_bg_remaining);
  if (handle < 0) {
    FATAL_ERROR("Couldn't open BG file", "..\\lib\\resmgr.cpp", 0x193);
  }
  g_bg_handle = handle;
  g_bg_loaded = 0;
  g_bg_ticks_per_2k = -1;
  g_bg_write_ptr = (char *)mem_alloc(g_bg_remaining, "bgload", "..\\lib\\resmgr.cpp", 0x199);
  if (g_bg_write_ptr == 0) {
    FATAL_ERROR("Couldn't allocate BG load memory", "..\\lib\\resmgr.cpp", 0x19a);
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
    if (g_bg_remaining < CD_SECTOR_BYTES) {
      chunk_bytes = g_bg_remaining;
      is_done = 1;
    } else {
      chunk_bytes = CD_SECTOR_BYTES;
      bytes_read = zip_fread(&g_resource_zip, g_bg_handle, g_bg_write_ptr, chunk_bytes);
      if (bytes_read < 0) {
        FATAL_ERROR("Bad read in BG res reader", "..\\lib\\resmgr.cpp", 0x1b6);
      }
      g_bg_ticks_per_2k = g_clock_signed - start_clock;
    }
  } else {
    blocks_2k = target_ticks / (MAX(1, g_bg_ticks_per_2k));
    if (blocks_2k == 0) {
      blocks_2k = 1;
    }
    chunk_bytes = blocks_2k << CD_SECTOR_SHIFT;
    if (chunk_bytes >= g_bg_remaining) {
      chunk_bytes = g_bg_remaining;
      is_done = 1;
    }
    bytes_read = zip_fread(&g_resource_zip, g_bg_handle, g_bg_write_ptr, chunk_bytes);
    if (bytes_read < 0) {
      FATAL_ERROR("Bad read in BG res reader", "..\\lib\\resmgr.cpp", 0x1c9);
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
  zip_fclose(&g_resource_zip, g_bg_handle);
  g_bg_handle = -1;
}

/** @brief Opens a .MRG archive: loads the whole file. Without a name the archive is empty.
 *  @note [asm] DOS VA 0x21aa9, 123 bytes. */
MrgFile::MrgFile(const char *name)
{
  if (name == 0) {
    this->entry_count = 0;
    this->unused_zero = 0;
    this->offsets = 0;
  } else {
    char *raw_data = (char *)resmgr_load(name, resource_size_unused());
    short *count_ptr = (short *)raw_data;
    int *offset_table = (int *)(raw_data + 2);
    this->entry_count = *count_ptr;
    this->offsets = offset_table;
#if defined(TREK_BIG_ENDIAN)
    this->entry_count = FILE_16(this->entry_count);
    layout_swap(offset_table, this->entry_count * sizeof(int), "i*");
    for (int i = 0; i < this->entry_count; i++) {
      layout_swap(raw_data + offset_table[i], 2 * sizeof(short), "h2");     /* a picture: width, height, pixels */
    }
#endif
  }
}

/** @brief Closes the archive: frees the loaded file.
 *  @note [asm] DOS VA 0x21b24, 46 bytes. */
MrgFile::~MrgFile()
{
  resmgr_free((char *)this->offsets - 2);
}

/** @brief Returns the address of entry @p index; a bad index is a fatal error.
 *  @note [asm] DOS VA 0x21b52, 89 bytes. */
void *MrgFile::entry(short index)
{
  if (index >= this->entry_count) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  }
  return (void *)(this->offsets[index] + ((intptr)this->offsets - 2));
}

/* ---- the globals that this module owns ---- */
int g_bg_handle = -1;
int g_bg_ticks_per_2k = -1;
char *g_bg_write_ptr;
int g_bg_remaining;
int g_bg_loaded;
