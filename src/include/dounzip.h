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

struct ZipDir;
struct ZipEntry;
struct ZipName;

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
