/** @file crt.cpp
 *  @brief What the C runtime does differently in the Windows builds (compat.h), how the game ends, and what only a PC under DOS needs. */
#if defined(PLATFORM_WIN)
#undef exit
#undef read
#undef write
#undef fread
#undef fwrite
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host.h"
#include "lowlevel.h"
#include "mono.h"
#include "fatal.h"

unsigned char g_mono_page[MONO_PAGE_BYTES + MONO_ROW_BYTES];

static char error_text[600];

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

#if defined(__WINDOWS_386__)
/* Watcom 10.0's runtime for the Windows 3.1 extender moves 32 KB at a time and then takes the 16-bit count for a negative one: a larger
 * read stops after the first piece and returns nonsense. */
enum { PIECE = 0x4000 };

int trek_read(int file, void *to, unsigned bytes)
{
    unsigned done = 0;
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
