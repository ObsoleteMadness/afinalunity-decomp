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

#if defined(PLATFORM_DOS)

/** fwrite and fread for records; the _as forms are told the fields, and their sizes are those of the file. */
#define record_write fwrite
#define record_read fread
#define record_write_as(data, size, count, file, fields) fwrite(data, size, count, file)
#define record_read_as(data, size, count, file, fields) fread(data, size, count, file)
#define RECORD_FIELDS(type, fields)
/** Copies records out of a file's image. */
#define RECORDS_COPY(to, from, type, count) memcpy(to, from, (count) * sizeof(type))
/** Enough memory for records that take so many bytes in a file. */
#define LAYOUT_SPACE(bytes) (bytes)
/** Bytes that a record takes in a file. */
#define FILE_BYTES(type) sizeof(type)
/** Turns a number that was read into the computer's byte order; also one of 2 bytes read into an int that was 0. */
#define FILE_ORDER(number)
/** A number in place in a file's image. */
#define FILE_16(value) (value)
#define FILE_32(value) (value)
/** Turns the numbers of a file's image into the computer's byte order, in place. */
#define FILE_NUMBERS(data, bytes, fields)

#else

#include <stddef.h>
#include <stdio.h>
#include "intptr.h"

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define TREK_BIG_ENDIAN 1
#define FILE_16(value) (CHECK_BYTES(value, 2), (short)__builtin_bswap16(value))
#define FILE_32(value) (CHECK_BYTES(value, 4), (int)__builtin_bswap32(value))
#define FILE_NUMBERS(data, bytes, fields) layout_swap(data, bytes, fields)
#define FILE_ORDER(number) ((number) = FILE_32(number))
#else
#define FILE_16(value) (CHECK_BYTES(value, 2), (value))
#define FILE_32(value) (CHECK_BYTES(value, 4), (value))
#define FILE_NUMBERS(data, bytes, fields)
#define FILE_ORDER(number)
#endif
/** Does not compile when a number of a file has another size than its reader says. */
#define CHECK_BYTES(value, bytes) ((void)sizeof(char[sizeof(value) == (bytes) ? 1 : -1]))
#define LAYOUT_SPACE(bytes) ((bytes) * sizeof(void *) / 4)

#ifdef __cplusplus
extern "C" {
#endif
/** Whether the fields end with a *; such a record has no size of its own. */
int layout_is_open(const char *fields);
/** Bytes that one record takes in a file and in memory (fields without a *). */
int layout_file_bytes(const char *fields);
int layout_memory_bytes(const char *fields);
/** Converts @p count records; returns the place in the file's image after them. */
const void *layout_load(void *memory, const void *file, const char *fields, int count);
void *layout_store(void *file, const void *memory, const char *fields, int count);
/** Swaps the numbers of @p bytes bytes (records without pointers) in place. */
void layout_swap(void *data, int bytes, const char *fields);
/** Writes or reads records that take @p bytes bytes in the file; 0 when that failed. */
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
#if !defined(__WATCOMC__)                 /* Watcom 10.0 does not know templates for arrays of any length */
template <class T, size_t N> inline const char *record_fields(const T (*array)[N]) { return record_fields(*array); }
#endif

#define FILE_BYTES(type) layout_file_bytes(record_fields((const type *)0))
#define RECORDS_COPY(to, from, type, count) layout_load(to, from, record_fields((const type *)0), count)

/** The bytes in a file of @p bytes bytes of records in memory.  A record with an open end has no pointers, and so the same size in both. */
inline int record_file_bytes(const char *fields, size_t bytes)
{
    if (layout_is_open(fields)) return (int)bytes;
    return (int)bytes / layout_memory_bytes(fields) * layout_file_bytes(fields);
}
/** fwrite and fread for records; the _as forms are told the fields, and their sizes are those of the file. */
inline size_t record_write_as(const void *data, size_t size, size_t count, FILE *file, const char *fields)
{
    return layout_write(data, (int)(size * count), fields, file) ? count : 0;
}
inline size_t record_read_as(void *data, size_t size, size_t count, FILE *file, const char *fields)
{
    return layout_read(data, (int)(size * count), fields, file) ? count : 0;
}
#if defined(__WATCOMC__)                  /* it cannot make the templates either, and its records are those of the file */
#define record_write fwrite
#define record_read fread
#else
template <class T> inline size_t record_write(const T *data, size_t size, size_t count, FILE *file)
{
    return layout_write(data, record_file_bytes(record_fields(data), size * count), record_fields(data), file) ? count : 0;
}
template <class T> inline size_t record_read(T *data, size_t size, size_t count, FILE *file)
{
    return layout_read(data, record_file_bytes(record_fields((const T *)data), size * count), record_fields((const T *)data), file) ? count : 0;
}
#endif
#endif

#endif

/* Parts of a number that the game also uses as a whole.  The lowest part comes first in memory on the PC, last on a big-endian computer. */
#if defined(TREK_BIG_ENDIAN)
#define LOW_FIRST(low, high) high; low;
#define BITS_1(type, a, rest) type rest; type a;
#define BITS_2(type, a, b, rest) type rest; type b; type a;
#define BITS_4(type, a, b, c, d, rest) type rest; type d; type c; type b; type a;
#define BITS_5(type, a, b, c, d, e, rest) type rest; type e; type d; type c; type b; type a;
#define BYTE_OF(number, n) ((unsigned char *)&(number))[sizeof(number) - 1 - (n)]
#define LOW_HALF(number) ((unsigned short *)&(number) + 1)      /* where the low 16 bits of an int are */
#else
#define LOW_FIRST(low, high) low; high;
#define BITS_1(type, a, rest) type a;
#define BITS_2(type, a, b, rest) type a; type b;
#define BITS_4(type, a, b, c, d, rest) type a; type b; type c; type d;
#define BITS_5(type, a, b, c, d, e, rest) type a; type b; type c; type d; type e;
#define BYTE_OF(number, n) ((unsigned char *)&(number))[n]
#define LOW_HALF(number) ((unsigned short *)&(number))
#endif

#endif
