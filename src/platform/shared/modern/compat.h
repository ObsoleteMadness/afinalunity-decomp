/** @file compat.h
 *  @brief Included ahead of every source file of a build that is not made with Watcom (the compiler option `-include`): it makes a
 *  modern compiler lay out memory and name types as Watcom 10.0 does.  The MS-DOS build never sees this file.
 *
 *  - Structures are packed to one byte, Watcom 10.0's default.  The build passes `-fpack-struct=1`, so that the `#pragma pack()` at the
 *    end of the game's own headers goes back to one byte; the system's headers are read here first, with their own layout.
 *  - `long` is 32 bits in the game's files and structures, but 64 on Linux and macOS: after the system's headers it means `int`.
 *  - `char` is unsigned (`-funsigned-char`) and an enum takes the smallest type that holds it (`-fshort-enums`), as in Watcom. */
#ifndef TREK_MODERN_COMPAT_H
#define TREK_MODERN_COMPAT_H

#if defined(__WATCOMC__)
#error "compat.h is for the builds that are not made with Watcom"
#endif

#pragma pack(push, 16)
#include <fcntl.h>
#pragma pack(16)                /* macOS's fcntl.h ends with `#pragma pack()`: back to one byte */
#include <ctype.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#if defined(TREK_NEEDS_STL) && defined(__cplusplus)     /* the platforms' own files: before the names below change */
#pragma pack(16)
#include <algorithm>
#include <atomic>
#include <cxxabi.h>
#include <exception>
#include <filesystem>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <typeinfo>
#include <vector>
#pragma pack(16)
#if defined(TREK_SYSTEM_HEADERS)
#include TREK_SYSTEM_HEADERS              /* those of the platform, such as platform/sdl/system_headers.h */
#endif
#endif
#pragma pack(pop)

#define long int

/* The segmented memory of the PC. */
#define __far
#define __near
#undef __cdecl
#define __cdecl
#define __pascal

/* types.h has its own names for the fixed sizes, and C++ has a `bool` where Watcom 10.0 has none. */
#define uint8_t  trek_uint8_t
#define uint16_t trek_uint16_t
#define uint32_t trek_uint32_t
#define int8_t   trek_int8_t
#define ushort   trek_ushort
#define uint     trek_uint
#define ulong    trek_ulong
#ifdef __cplusplus
#define bool     unsigned char
#endif

#ifdef __cplusplus
extern "C" {
#endif
int crt_open(const char *path, int flags, ...);
int crt_read(int file, void *to, unsigned bytes);
int crt_lseek(int file, int offset, int from);
int crt_close(int file);
FILE *crt_fopen(const char *path, const char *mode);
int trek_stat(const char *path, struct stat *info);
int trek_getch(void);
int crt_fprintf(FILE *file, const char *format, ...);
int crt_sprintf(char *text, const char *format, ...);
int crt_vsprintf(char *text, const char *format, void *args);
int crt_strtol(const char *text, char **end, int radix);
void crt_exit(int code);
void crt_sleep(int seconds);
int crt_inp(int port);
int crt_outp(int port, int value);
int crt_rand(void);
void crt_srand(unsigned seed);
int crt_sscanf(const char *text, const char *format, ...);
char *crt_itoa(int value, char *text, int radix);
/** Watcom's delay: waits, and keeps the window alive meanwhile. */
void delay(unsigned milliseconds);
/** The game's clock.  The game waits for it in empty loops, for which it has to be read again each time: as a plain variable an optimising
 *  compiler reads it once, and the loop never ends.  So every `extern int g_game_clock;` of the game declares this function again. */
int *clock_now(void);
#define g_game_clock (*clock_now())
#ifdef __cplusplus
}
#endif

/* The functions of the C runtime that must do in the game's own files what Watcom's do on DOS (crt.cpp): the files take DOS paths, "%ld" is
 * the game's long of 32 bits, random numbers are Watcom's, and `exit` ends the game's thread.  The rest is the system's own.
 * The platform starts the game's `main`.  Its own files (TREK_PLATFORM_FILE) keep the system's names. */
#if !defined(TREK_PLATFORM_FILE)
#define fopen crt_fopen
#define open  crt_open
#define read  crt_read
#define lseek crt_lseek
#define close crt_close
#define stat(path, info) trek_stat(path, info)
#define getch trek_getch
#define itoa  crt_itoa
#define sscanf crt_sscanf
#define sprintf crt_sprintf
#define fprintf crt_fprintf
#define vsprintf crt_vsprintf
#define strtol crt_strtol
#define exit  crt_exit
#define sleep crt_sleep
#define inp   crt_inp
#define outp  crt_outp
#define strcmpi strcasecmp
#define rand  crt_rand
#define srand crt_srand
#define main  trek_main
/* The game keeps these answers in a `bool` of one byte, which glibc's 0x2000 for a space does not fit. */
#define isalnum(c) (isalnum((unsigned char)(c)) != 0)
#define isdigit(c) (isdigit((unsigned char)(c)) != 0)
#define isprint(c) (isprint((unsigned char)(c)) != 0)
#define isspace(c) (isspace((unsigned char)(c)) != 0)
#if !defined(_WIN32)
#define stricmp  strcasecmp
#define strnicmp strncasecmp
#define O_BINARY 0
#endif
#endif

#endif
