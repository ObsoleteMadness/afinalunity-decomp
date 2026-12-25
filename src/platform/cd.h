/** @file cd.h
 *  @brief The files of a CD image, which the game reads as if the CD were in the drive (docs/building.md).
 *
 *  Names are such as "STTNG.ZIP" or "VESA/README", in any letter case.  Two parts give the files: platform/image.cpp for the versions of
 *  their own, and the ScummVM engine by ScummVM's archives (platform/scummvm/engine/trek.cpp). */
#ifndef TREK_CD_H
#define TREK_CD_H

enum { CD_FILE = 0x10000 };             /**< in the game's hands, the file numbers from here on are cd_open's */

/** A number for the other functions, or -1. */
int cd_open(const char *name);
/** The number of bytes that were read, or -1. */
int cd_read(int file, void *to, unsigned bytes);
/** @param from  SEEK_SET, SEEK_CUR or SEEK_END.  The new position, or -1. */
int cd_seek(int file, int offset, int from);
void cd_close(int file);
/** -1 when there is no such file. */
int cd_size(const char *name);
/** Starts a list of the files right in a directory ("" is the CD's root); cd_next gives one name after the other, and 0 at the end. */
void cd_list(const char *directory);
int cd_next(char *name, unsigned bytes);

/** Takes this CD image from now on; 0 when it is none, or not of this game (platform/image.cpp). */
int image_open(const char *file);

#endif
