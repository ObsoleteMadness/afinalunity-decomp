/** @file crt.cpp
 *  @brief What the C runtime does differently in the Windows builds (compat.h), how the game ends, and what only a PC under DOS needs. */
#if defined(PLATFORM_WIN)
#undef exit
#undef read
#undef write
#undef fread
#undef fwrite
#undef open
#undef lseek
#undef close
#undef stat
#undef _dos_findfirst
#undef _dos_findnext
#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "host.h"
#include "platform/cd.h"
#include "lowlevel.h"
#include "mono.h"
#include "fatal.h"

unsigned char g_mono_page[MONO_PAGE_BYTES + MONO_ROW_BYTES];

static char error_text[600];

/** The name of a file in an image of the CD, for paths such as "D:\\GAMES\\UNITY.ISO\\STTNG.ZIP": sttng.ini has the image as the CD's
 *  directory.  0 for every other path. */
static const char *name_in_image(const char *path)
{
    static char opened[_MAX_PATH], name[_MAX_PATH];
    static int found;
    enum { SUFFIX = 5 };                                        /* ".iso" and the backslash */
    int length = 0;
    char *slash;
    while (path[length] && strnicmp(path + length, ".iso\\", SUFFIX) != 0) length++;
    if (!path[length] || length + SUFFIX > (int)sizeof opened) return 0;
    if (strnicmp(opened, path, length + SUFFIX - 1) != 0 || opened[length + SUFFIX - 1]) {
        memcpy(opened, path, length + SUFFIX - 1);
        opened[length + SUFFIX - 1] = 0;
        found = image_open(opened);
    }
    if (!found) return 0;                                       /* a directory may have such a name, too */
    strncpy(name, path + length + SUFFIX, sizeof name - 1);
    while ((slash = strchr(name, '\\')) != 0) *slash = '/';
    return name;
}
static int image_search;                /**< the search under way is in the image ... */
static char searched[_MAX_PATH];        /**< ... in this directory, with a slash behind it */

extern "C" {

void platform_error_text(const char *text)
{
    int room = sizeof error_text - 1 - strlen(error_text);
    strncat(error_text, text, room);
}
void platform_error_place(const char *file, int line)
{
    char text[200];
    sprintf(text, "\n%.120s, line %d: ", file, line);
    platform_error_text(text);
}
void platform_fatal_error(const char *message)
{
    platform_error_text(message);
    host_message(error_text);
}

void trek_exit(int code)
{
    host_close();
    exit(code);
}

int trek_open(const char *path, int flags, ...)
{
    const char *name = name_in_image(path);
    int file;
    if (!name) return open(path, flags);
    file = cd_open(name);
    return file < 0 ? -1 : CD_FILE + file;
}
long trek_lseek(int file, long offset, int from)
{
    return file >= CD_FILE ? cd_seek(file - CD_FILE, offset, from) : lseek(file, offset, from);
}
int trek_close(int file)
{
    if (file < CD_FILE) return close(file);
    cd_close(file - CD_FILE);
    return 0;
}
int trek_stat(const char *path, struct stat *info)
{
    const char *name = name_in_image(path);
    int size;
    if (!name) return stat(path, info);
    size = cd_size(name);
    if (size < 0) return -1;
    memset(info, 0, sizeof *info);
    info->st_mode = S_IFREG;
    info->st_size = size;
    return 0;
}
/** The game asks for all files of a directory ("...\\*.*"). */
unsigned trek_findnext(struct find_t *found)
{
    static char path[_MAX_PATH];
    enum { DOS_NAME = 13 };
    if (!image_search) return _dos_findnext(found);
    if (!cd_next(found->name, DOS_NAME)) return 1;
    sprintf(path, "%s%s", searched, found->name);
    found->size = cd_size(path);
    return 0;
}
unsigned trek_findfirst(const char *pattern, unsigned kind, struct find_t *found)
{
    const char *name = name_in_image(pattern);
    char *end;
    image_search = name != 0;
    if (!name) return _dos_findfirst(pattern, kind, found);
    strcpy(searched, name);
    end = strrchr(searched, '/');
    if (end) *end = 0;
    else searched[0] = 0;
    cd_list(searched);
    if (end) strcpy(end, "/");
    return trek_findnext(found);
}

#if !defined(__WINDOWS_386__)
int trek_read(int file, void *to, unsigned bytes) { return file >= CD_FILE ? cd_read(file - CD_FILE, to, bytes) : read(file, to, bytes); }
#else
/* Watcom 10.0's runtime for the Windows 3.1 extender moves 32 KB at a time and then takes the 16-bit count for a negative one: a larger
 * read stops after the first piece and returns nonsense. */
enum { PIECE = 0x4000 };

int trek_read(int file, void *to, unsigned bytes)
{
    unsigned done = 0;
    if (file >= CD_FILE) return cd_read(file - CD_FILE, to, bytes);
    while (done < bytes) {
        int count = read(file, (char *)to + done, bytes - done < PIECE ? bytes - done : PIECE);
        if (count < 0) return -1;
        if (count == 0) break;
        done += count;
    }
    return done;
}
int trek_write(int file, const void *from, unsigned bytes)
{
    unsigned done = 0;
    while (done < bytes) {
        int count = write(file, (char *)from + done, bytes - done < PIECE ? bytes - done : PIECE);
        if (count < 0) return -1;
        if (count == 0) break;
        done += count;
    }
    return done;
}
size_t trek_fread(void *to, size_t size, size_t count, FILE *file)
{
    size_t bytes = size * count, done = 0, part;
    while (done < bytes) {
        part = bytes - done < PIECE ? bytes - done : PIECE;
        size_t got = fread((char *)to + done, 1, part, file);
        done += got;
        if (got < part) break;
    }
    return size ? done / size : 0;
}
size_t trek_fwrite(const void *from, size_t size, size_t count, FILE *file)
{
    size_t bytes = size * count, done = 0, part;
    while (done < bytes) {
        part = bytes - done < PIECE ? bytes - done : PIECE;
        size_t put = fwrite((char *)from + done, 1, part, file);
        done += put;
        if (put < part) break;
    }
    return size ? done / size : 0;
}
#endif

int trek_printf(const char *, ...) { return 0; }
int trek_puts(const char *) { return 0; }

/** The PC's ports: no monochrome card answers. */
int trek_inp(int) { return 0xff; }
int trek_outp(int, int value) { return value; }

int lock_code_region(void *, int) { return 0; }
int lock_data_region(void *, int) { return 0; }
int unlock_code_region(void *, int) { return 0; }
int unlock_data_region(void *, int) { return 0; }
void critical_error_install(void) {}
void critical_error_remove(void) {}

}
#endif
