/** @file file_layout.h
 *  @brief Reading and writing the game's files on computers whose memory is not laid out like the PC's.
 *
 *  The files (the CD's resources, the options and the saved games) hold records as MS-DOS has them in memory: little-endian numbers and
 *  32-bit pointers.  The MS-DOS build reads them straight into its structures, and everything here disappears from it.  Other builds describe
 *  each record with a string, and the functions below convert between the file and the memory:
 *
 *      b byte    h 2 bytes    i 4 bytes (int, long, float)    d double    p pointer: 4 bytes in the file
 *
 *  Each letter may be followed by a count, or by * for "until the end": "p i6 h2 b*".  Spaces are ignored.
 *  An offset that a file has in a pointer's place comes out as that number; the loader then makes it a pointer, as on MS-DOS. */
#ifndef TREK_FILE_LAYOUT_H
#define TREK_FILE_LAYOUT_H

#include <stdio.h>

#if defined(PLATFORM_DOS)

#define record_write fwrite
#define record_read fread
#define RECORD_FIELDS(type, fields)
/** A number read in place from a file's image. */
#define FILE_16(value) (value)
#define FILE_32(value) (value)
/** Turns the numbers of a file's image into the computer's byte order, in place. */
#define FILE_NUMBERS(data, bytes, fields)

#else

#include <stddef.h>
#include "intptr.h"

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define TREK_BIG_ENDIAN 1
#define SWAP_16(value) ((((value) & 0xff) << 8) | (((value) >> 8) & 0xff))
#define SWAP_32(value) ((((value) & 0xffu) << 24) | (((value) & 0xff00u) << 8) | (((value) >> 8) & 0xff00u) | (((value) >> 24) & 0xffu))
#define FILE_16(value) ((short)SWAP_16(value))
#define FILE_32(value) ((int)SWAP_32((unsigned)(value)))
#define FILE_NUMBERS(data, bytes, fields) layout_swap(data, bytes, fields)
#else
#define FILE_16(value) (value)
#define FILE_32(value) (value)
#define FILE_NUMBERS(data, bytes, fields)
#endif

#ifdef __cplusplus
extern "C" {
#endif
/** Bytes that one record takes in a file and in memory (fields without a *). */
int layout_file_bytes(const char *fields);
int layout_memory_bytes(const char *fields);
/** Converts @p count records; returns the place in the file's image after them. */
const void *layout_load(void *memory, const void *file, const char *fields, int count);
/** Swaps the numbers of @p bytes bytes (records without pointers) in place. */
void layout_swap(void *data, int bytes, const char *fields);
/** Writes or reads @p bytes bytes of memory that hold records; 0 when that failed. */
int layout_write(const void *memory, int bytes, const char *fields, FILE *file);
int layout_read(void *memory, int bytes, const char *fields, FILE *file);
#ifdef __cplusplus
}

/* The fields of each type that is written as it is.  A structure says its own after its definition: RECORD_FIELDS(Point16, "h2").  A type
 * without one does not compile. */
#define RECORD_FIELDS(type, fields) \
    inline const char *record_fields(const type *) { return fields; }
RECORD_FIELDS(char, "b")
inline const char *record_fields(const signed char *) { return "b"; }
inline const char *record_fields(const unsigned char *) { return "b"; }
inline const char *record_fields(const short *) { return "h"; }
inline const char *record_fields(const unsigned short *) { return "h"; }
inline const char *record_fields(const int *) { return "i"; }
inline const char *record_fields(const unsigned *) { return "i"; }
inline const char *record_fields(const float *) { return "i"; }
inline const char *record_fields(const double *) { return "d"; }
template <class T, size_t N> inline const char *record_fields(const T (*array)[N]) { return record_fields(*array); }

/** fwrite and fread for records. */
template <class T> inline size_t record_write(const T *data, size_t size, size_t count, FILE *file)
{
    return layout_write(data, (int)(size * count), record_fields(data), file) ? count : 0;
}
template <class T> inline size_t record_read(T *data, size_t size, size_t count, FILE *file)
{
    return layout_read(data, (int)(size * count), record_fields(data), file) ? count : 0;
}
#endif

#endif

#endif
