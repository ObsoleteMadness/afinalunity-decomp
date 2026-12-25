/** @file iso9660.h
 *  @brief Lists the files of a CD image (ISO 9660, ECMA-119).
 *
 *  Included by platform/image.cpp and by the ScummVM engine, so it is in the C++ of 1994 and leaves reading to its caller.  Only plain
 *  images with 2048 bytes per sector, and only the plain names: the game's CDs are from 1995 and have no others. */
#ifndef TREK_ISO9660_H
#define TREK_ISO9660_H
#include <stdlib.h>
#include <string.h>

/** Reads from the image; nonzero when all bytes were read. */
typedef int (*IsoRead)(void *context, unsigned at, void *to, unsigned bytes);
/** Gets each file: its path with '/', its first byte in the image and its size. */
typedef void (*IsoFound)(void *context, const char *path, unsigned begin, unsigned bytes);

enum {
    ISO_SECTOR = 2048, ISO_FIRST_DESCRIPTOR = 16, ISO_DESCRIPTORS = 16, ISO_PRIMARY = 1, ISO_ROOT_RECORD = 156,
    ISO_EXTENT = 2, ISO_SIZE = 10, ISO_FLAGS = 25, ISO_NAME_LENGTH = 32, ISO_NAME = 33,         /* in a directory's record */
    ISO_DIRECTORY = 2, ISO_CONTINUED = 0x80,
    ISO_PATH = 256, ISO_MOST_DEPTH = 8, ISO_MOST_DIRECTORY = 1024 * 1024
};

static unsigned iso_number(const unsigned char *from) { return from[0] | from[1] << 8 | from[2] << 16 | (unsigned)from[3] << 24; }

static void iso_list_directory(IsoRead read, IsoFound found, void *context, const unsigned char *directory, const char *path, int depth)
{
    const unsigned limit = 0xffffffffu / ISO_SECTOR;
    unsigned sector = iso_number(directory + ISO_EXTENT), size = iso_number(directory + ISO_SIZE), at = 0;
    unsigned char *bytes;
    if (depth >= ISO_MOST_DEPTH || size == 0 || size > ISO_MOST_DIRECTORY || sector >= limit) return;
    bytes = (unsigned char *)malloc(size);
    if (!bytes) return;
    if (!read(context, sector * ISO_SECTOR, bytes, size)) { free(bytes); return; }
    while (at + ISO_NAME < size) {
        const unsigned char *record = bytes + at;
        unsigned length = record[0], name_length = record[ISO_NAME_LENGTH], i, end = strlen(path);
        char name[ISO_PATH];
        if (length == 0) {                                      /* no record crosses a sector */
            at = (at / ISO_SECTOR + 1) * ISO_SECTOR;
            continue;
        }
        if (length < ISO_NAME + name_length || at + length > size) break;
        at += length;
        if (name_length == 0 || (name_length == 1 && record[ISO_NAME] <= 1)) continue;          /* the directory itself and the one above */
        if (end + name_length + 2 > sizeof name) continue;
        memcpy(name, path, end);
        if (end) name[end++] = '/';
        for (i = 0; i < name_length && record[ISO_NAME + i] != ';'; i++) name[end++] = (char)record[ISO_NAME + i];
        if (name[end - 1] == '.') end--;                        /* "LIST.;1" */
        name[end] = 0;
        if (record[ISO_FLAGS] & ISO_DIRECTORY) iso_list_directory(read, found, context, record, name, depth + 1);
        else if (!(record[ISO_FLAGS] & ISO_CONTINUED) && iso_number(record + ISO_EXTENT) < limit)
            found(context, name, iso_number(record + ISO_EXTENT) * ISO_SECTOR, iso_number(record + ISO_SIZE));
    }
    free(bytes);
}

/** Calls `found` for each file of the image; none when it is not an image. */
static void iso_list(IsoRead read, IsoFound found, void *context)
{
    unsigned char sector[ISO_SECTOR];
    for (int i = 0; i < ISO_DESCRIPTORS; i++) {
        if (!read(context, (ISO_FIRST_DESCRIPTOR + i) * ISO_SECTOR, sector, ISO_SECTOR) || memcmp(sector + 1, "CD001", 5) != 0) return;
        if (sector[0] != ISO_PRIMARY) continue;
        iso_list_directory(read, found, context, sector + ISO_ROOT_RECORD, "", 0);
        return;
    }
}

#endif
