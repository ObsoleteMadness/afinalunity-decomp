/** @file dounzip.h
 *  @brief Functions of lib/dounzip.cpp. */
#ifndef TREK_DOUNZIP_H
#define TREK_DOUNZIP_H
#include "types.h"

/** Directories of a file that is not in a ZIP: -(ZipEntry offset).  0x20: on the CD; 0x40: under the base directory. */
enum LooseFileDir {
    CD_ROOT = 0x20, CD_MISC = 0x21, CD_VOICE = 0x22, CD_SCR = 0x25, CD_BST = 0x26, CD_VOICE_0 = 0x28, CD_VOICE_1 = 0x29, CD_VOICE_2 = 0x2a,
    CD_VOICE_3 = 0x2b, CD_VOICE_4 = 0x2c, CD_VOICE_5 = 0x2d, CD_VOICE_6 = 0x2e, CD_VOICE_7 = 0x2f, CD_VOICE_8 = 0x30, CD_VOICE_F = 0x31,
    CD_VOICE_9 = 0x32,
    BASE_ROOT = 0x40, BASE_MISC = 0x41, BASE_VOICE = 0x42, BASE_SCR = 0x45, BASE_BST = 0x46, BASE_VOICE_0 = 0x50, BASE_VOICE_1 = 0x51,
    BASE_VOICE_2 = 0x52, BASE_VOICE_3 = 0x53, BASE_VOICE_4 = 0x54, BASE_VOICE_5 = 0x55, BASE_VOICE_6 = 0x56, BASE_VOICE_7 = 0x57,
    BASE_VOICE_8 = 0x58, BASE_VOICE_F = 0x59, BASE_VOICE_9 = 0x5a
};

#define ENTRY_NAME_BYTES 14              /**< a DOS file name, 8.3, with its end */
#define ZIP_OPEN_FILES 30               /**< entries that can be open at once */

#pragma pack(1)
/** One file the game can open, 32 bytes [asm 0x1602c: `shl eax,5`]. */
struct ZipEntry {
    char      name[14];     /**< +0x00 8.3 name, at most 13 characters */
    short     method;       /**< +0x0e compression method (STORED / DEFLATED); 0 for a loose file */
    long      offset;       /**< +0x10 offset of the data in the archive; < 0: a loose file, -offset its directory (zip_entry_path()) */
    unsigned long ucsize;       /**< +0x14 size of the file */
    long      csize;        /**< +0x18 size of its data in the archive (signed: zip_load() compares it with `jle` [asm 0x155c5]) */
    ZipEntry *next;         /**< +0x1c next entry in the same hash bucket */
};

/** A file opened with zip_fopen(), 24 bytes. */
struct ZipOpen {
    int   fd;               /**< +0x00 file handle, or -1 when the file was decompressed into data */
    long  base;             /**< +0x04 offset of the file in fd (0 for a loose file) */
    long  pos;              /**< +0x08 read position */
    unsigned long size;             /**< +0x0c file size; 0 marks a free slot */
    unsigned char *data;             /**< +0x10 the decompressed file (fd == -1) */
    char *name;             /**< +0x14 copy of the name */
};

/** The archive directory (one instance, DOS 0x18aafc). */
struct ZipDir {
    ZipEntry *hash[0x1000]; /**< +0x0000 bucket heads (zip_hash()) */
    ZipEntry *entries;      /**< +0x4000 */
    int       count;        /**< +0x4004 */
    int       capacity;     /**< +0x4008 */
    char      path[0x90];   /**< +0x400c install directory, for the loose files of codes 0x40.. (zip_set_path()) */
    ZipOpen   open[ZIP_OPEN_FILES];     /**< +0x409c */
};

/** A file name with the code of its directory in the last byte, as zip_add_file() takes it (newwins 0x20e1b). */
struct ZipName {
    char        name[ENTRY_NAME_BYTES - 1];
    signed char where;      /**< 0x20.. CD directories, 0x40.. install directories (zip_entry_path()) */
};
#pragma pack()

int flush(unsigned char *rawbuf, unsigned long size, int unshrink);
int readbyte(void);
void zip_add_file(ZipDir *z, ZipName *f, unsigned long size);
int zip_close(ZipDir *z);
void zip_fclose(ZipDir *z, int slot);
ZipEntry *zip_find(ZipDir *z, char *name);
int zip_fopen(ZipDir *z, char *name, unsigned long *size);
unsigned long zip_fread(ZipDir *z, int slot, void *buf, unsigned long n);
void zip_fseek(ZipDir *z, int slot, long offset, unsigned whence);
int zip_load(ZipDir *z, char *name, unsigned char **data, unsigned long *size);
int zip_open(ZipDir *z, char *zipname, void (*progress)(int));
void zip_set_path(ZipDir *z, char *path);

#endif
