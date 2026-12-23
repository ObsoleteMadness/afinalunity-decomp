/** @file dounzip.h
 *  @brief Functions of lib/dounzip.cpp. */
#ifndef TREK_DOUNZIP_H
#define TREK_DOUNZIP_H
#include "types.h"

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
