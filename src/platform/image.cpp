/** @file image.cpp
 *  @brief The files of a CD image (cd.h) for the SDL and the Windows versions.  In the C++ of 1994, which builds the latter. */
#if defined(PLATFORM_SDL) || defined(PLATFORM_WIN)
#undef open                     /* the system's own, not those that come here (compat.h) */
#undef lseek
#undef close
#include <fcntl.h>
#if defined(PLATFORM_WIN)
#include <io.h>
#define strcasecmp stricmp
#define strncasecmp strnicmp
#else
#include <unistd.h>
#include <strings.h>
#endif
#include <stdio.h>
#include "platform/cd.h"
#include "platform/iso9660.h"
#if !defined(O_BINARY)
#define O_BINARY 0
#endif

enum { OPEN_FILES = 40, ENTRIES_AT_ONCE = 64 };         /* the game has 30 files open at most */

struct ImageEntry { char *path; unsigned begin, bytes; };
struct ImageFile { const ImageEntry *entry; unsigned at; };

static int image = -1;
static unsigned image_bytes;
static ImageEntry *entries;
static int entry_count;
static ImageFile files[OPEN_FILES];
static char listed[ISO_PATH];
static int list_at;

static int read_image(void *, unsigned at, void *to, unsigned bytes)
{
    if (at > image_bytes || bytes > image_bytes - at) return 0;
    return lseek(image, at, SEEK_SET) >= 0 && (unsigned)read(image, to, bytes) == bytes;
}

static void add_entry(void *, const char *path, unsigned begin, unsigned bytes)
{
    if (begin > image_bytes || bytes > image_bytes - begin) return;         /* the image is cut off */
    if (entry_count % ENTRIES_AT_ONCE == 0) {
        ImageEntry *more = (ImageEntry *)realloc(entries, (entry_count + ENTRIES_AT_ONCE) * sizeof(ImageEntry));
        if (!more) return;
        entries = more;
    }
    ImageEntry *entry = &entries[entry_count];
    entry->path = (char *)malloc(strlen(path) + 1);
    if (!entry->path) return;
    strcpy(entry->path, path);
    entry->begin = begin;
    entry->bytes = bytes;
    entry_count++;
}

static const ImageEntry *find(const char *name)
{
    for (int i = 0; i < entry_count; i++) if (strcasecmp(entries[i].path, name) == 0) return &entries[i];
    return 0;
}

static void forget_image(void)
{
    while (entry_count) free(entries[--entry_count].path);
    free(entries);
    entries = 0;
    memset(files, 0, sizeof files);
    if (image >= 0) close(image);
    image = -1;
}

int image_open(const char *file)
{
    forget_image();
    image = open(file, O_RDONLY | O_BINARY);
    if (image < 0) return 0;
    int size = lseek(image, 0, SEEK_END);
    image_bytes = size < 0 ? 0 : size;
    iso_list(read_image, add_entry, 0);
    if (find("sttng.zip")) return 1;
    forget_image();
    return 0;
}

int cd_open(const char *name)
{
    const ImageEntry *entry = find(name);
    if (!entry) return -1;
    for (int i = 0; i < OPEN_FILES; i++) {
        if (files[i].entry) continue;
        files[i].entry = entry;
        files[i].at = 0;
        return i;
    }
    return -1;
}
int cd_read(int number, void *to, unsigned bytes)
{
    ImageFile *file = &files[number];
    unsigned left = file->at < file->entry->bytes ? file->entry->bytes - file->at : 0;
    if (bytes > left) bytes = left;
    if (bytes == 0) return 0;
    if (!read_image(0, file->entry->begin + file->at, to, bytes)) return -1;
    file->at += bytes;
    return bytes;
}
int cd_seek(int number, int offset, int from)
{
    ImageFile *file = &files[number];
    int base = from == SEEK_CUR ? (int)file->at : from == SEEK_END ? (int)file->entry->bytes : 0;
    if (base + offset < 0) return -1;
    file->at = base + offset;
    return file->at;
}
void cd_close(int number) { files[number].entry = 0; }
int cd_size(const char *name)
{
    const ImageEntry *entry = find(name);
    return entry ? (int)entry->bytes : -1;
}

void cd_list(const char *directory)
{
    listed[0] = 0;
    strncat(listed, directory, sizeof listed - 1);
    list_at = 0;
}
int cd_next(char *name, unsigned bytes)
{
    unsigned length = strlen(listed);
    while (list_at < entry_count) {
        const char *path = entries[list_at++].path;
        if (length) {
            if (strncasecmp(path, listed, length) != 0 || path[length] != '/') continue;
            path += length + 1;
        }
        if (strchr(path, '/') || strlen(path) >= bytes) continue;
        strcpy(name, path);
        return 1;
    }
    return 0;
}
#endif
