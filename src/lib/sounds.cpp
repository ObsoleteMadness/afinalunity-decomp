/** @file sounds.cpp
 *  @brief Savegame file-existence probe packaged at the start of the sounds translation unit.
 */

#include "platform.h"
#include "types.h"
#include <stdio.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "diff.h"
#include "sounds.h"
#include "string_casts.h"

/* External Watcom C runtime POSIX I/O functions (clib3s.lib). */
extern "C" {
  int open(const char *path, int oflag, ...); /**< DOS 0xb292a (clib3s.lib) */
  int close(int fd);                          /**< DOS 0xb2b94 (clib3s.lib) */
}

/** @brief Returns true if `<g_install_path>SAVEGAME\<filename>` exists and can be opened for reading.
 *  @param filename  savegame file basename inside the SAVEGAME directory.
 *  @note [asm] DOS VA 0x21bab, 101 bytes. */
bool sounds_savegame_exists(const char *filename)
{
  char path[144];
  int fd;

  sprintf(path, "%sSAVEGAME\\%s", &g_install_path, filename);
  fd = open(path, 0);
  if (fd >= 0) {
    close(fd);
    return 1;
  }
  return 0;
}

