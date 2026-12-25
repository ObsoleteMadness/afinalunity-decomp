/** @file screen.cpp
 *  @brief The screen: the copy of the game's frame buffer that a VGA card would hold, and the palette.
 *
 *  The game draws in g_frame_buffer and marks what it changed; display_update copies that to `screen_pixels`, the video memory.  The
 *  platform makes the window's picture of it, as the card does, and draws the mouse pointer on it. */
#include <string.h>
#include "platform/shared/layer.h"
#include "config.h"
#include "lowlevel.h"
#include "screen_size.h"

extern "C" unsigned char *g_frame_buffer;       /**< DOS 0x10534c */
extern "C" int g_screen_width;                  /**< DOS 0x105340 */
extern "C" int g_screen_height;                 /**< DOS 0x105344 */
extern "C" unsigned char *g_screen_row_table[]; /**< DOS 0x150350 */
extern "C" int g_display_busy;                  /**< DOS 0x151358 */
extern "C" int g_palette_fade;                  /**< DOS 0x15135c: the screen keeps its picture during a fade */

enum { SCREEN_PIXELS = SCREEN_WIDTH * SCREEN_HEIGHT, NOT_DIRTY = 0xffff };

unsigned char screen_pixels[SCREEN_PIXELS];
unsigned screen_colors[SCREEN_COLORS];
static int dirty_left[SCREEN_HEIGHT], dirty_right[SCREEN_HEIGHT];

static void clean_rows(void)
{
    for (int y = 0; y < SCREEN_HEIGHT; y++) { dirty_left[y] = NOT_DIRTY; dirty_right[y] = 0; }
}

void screen_draw_pointer(unsigned char *picture, const unsigned short *shape, int left, int top, int width, int height)
{
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++, shape++) {
            int x = left + column, y = top + row;
            if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) continue;
            unsigned char *at = picture + y * SCREEN_WIDTH + x;
            *at = (unsigned char)((*at & *shape & 0xff) | *shape >> 8);
        }
}

/** Colours of three bytes with 6 bits each. */
static void load_colors(const unsigned char *from, int first, int count)
{
    for (int i = first; i < first + count && i < SCREEN_COLORS; i++, from += 3) {
        unsigned color = 0xff;
        for (int k = 0; k < 3; k++) color = color << 8 | (from[k] & 0x3f) << 2 | (from[k] & 0x3f) >> 4;
        screen_colors[i] = color;
    }
    video_changed(1);
}

extern "C" {

/** 0x34240.  The game's screen is always 640 x 480 in 256 colours. */
int display_init(void)
{
    g_screen_width = SCREEN_WIDTH;
    g_screen_height = SCREEN_HEIGHT;
    if (!g_frame_buffer) return -1;
    for (int y = 0; y < SCREEN_HEIGHT; y++) g_screen_row_table[y] = g_frame_buffer + y * SCREEN_WIDTH;
    clean_rows();
    display_restore_mode();
    return 0;
}
int display_shutdown(void) { return 0; }

/** Goes back to the game's screen after a movie; setting the mode clears the video memory. */
void display_restore_mode(void)
{
    memset(screen_pixels, 0, sizeof screen_pixels);
    video_set_film(0);
}
/** 0x34320: the screen for a movie; returns its bytes in a line.  Every mode is shown in full colour here. */
int display_set_movie_mode(int mode)
{
    video_set_film(1);
    switch (mode) {
    case VIDEO_640_8: return SCREEN_WIDTH;
    case VIDEO_640_15: case VIDEO_640_16: return SCREEN_WIDTH * 2;
    case VIDEO_320_15: case VIDEO_320_16: return FILM_WIDTH * 2;
    }
    return FILM_WIDTH;
}

/** 0x343ee: shows what was drawn since the last call, unless the palette is being faded.
 *  A changed picture waits for its turn: the window cannot show more.  With nothing to show it returns at once, because the game also calls
 *  it from its loading loops (once for each of the thousands of files of sttng.zip). */
void display_update(void)
{
    int y;
    video_begin_update();
    if (g_palette_fade != 0) return;
    for (y = 0; y < SCREEN_HEIGHT; y++) if (dirty_right[y] > dirty_left[y]) break;
    if (y == SCREEN_HEIGHT) return;
    clock_wait_picture();
    g_display_busy = 1;
    for (y = 0; y < SCREEN_HEIGHT; y++) {
        int left = dirty_left[y] < 0 ? 0 : dirty_left[y], right = dirty_right[y] > SCREEN_WIDTH ? SCREEN_WIDTH : dirty_right[y];
        if (right > left) memcpy(screen_pixels + y * SCREEN_WIDTH + left, g_frame_buffer + y * SCREEN_WIDTH + left, right - left);
        dirty_left[y] = NOT_DIRTY;
        dirty_right[y] = 0;
    }
    g_display_busy = 0;
    video_changed(0);
}

/** 0x345ba: display_update copies whole groups of four pixels. */
void screen_mark_dirty(int left, int top, int right, int bottom)
{
    left &= ~3;
    right = (right + 4) & ~3;
    for (int y = top < 0 ? 0 : top; y <= bottom && y < SCREEN_HEIGHT; y++) {
        if (left < dirty_left[y]) dirty_left[y] = left;
        if (right > dirty_right[y]) dirty_right[y] = right;
    }
}

static void invert(int x, int y)
{
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) screen_pixels[y * SCREEN_WIDTH + x] ^= 0xff;
}
/** 0x34044: inverts a frame in the video memory only, so that a second call takes it away again. */
void screen_xor_frame(int left, int top, int right, int bottom)
{
    int x, y;
    for (y = top; y <= bottom; y++) { invert(left, y); if (right != left) invert(right, y); }
    for (x = left + 1; x < right; x++) { invert(x, top); if (bottom != top) invert(x, bottom); }
    video_changed(0);
}

/** Colours are three bytes of 6 bits. */
void palette_write(void *table, int count, int first)
{
    clock_wait_retrace();
    load_colors((const unsigned char *)table + first * 3, first, count);
}
/** 0x33af8: a count of blocks, each a colour count, the first colour and the colours. */
void palette_write_queue(char *queue)
{
    const unsigned char *p = (const unsigned char *)queue;
    int blocks = *p++;
    clock_wait_retrace();
    for (; blocks > 0; blocks--) {
        int count = p[0], first = p[1];
        load_colors(p + 2, first, count);
        p += 2 + count * 3;
    }
}

/* ---- the 3D library's own access to the palette (the MS-DOS build has it inline) ---- */
extern unsigned char g_pal_r[256], g_pal_g[256], g_pal_b[256];

/** Colours with 8 bits each, in three tables. */
void dac_put(unsigned char *r, unsigned char *g, unsigned char *b)
{
    unsigned char color[3];
    clock_wait_retrace();
    for (int i = 0; i < SCREEN_COLORS; i++) {
        color[0] = r[i] >> 2; color[1] = g[i] >> 2; color[2] = b[i] >> 2;
        load_colors(color, i, 1);
    }
}
void dac_get(unsigned char *r, unsigned char *g, unsigned char *b)
{
    for (int i = 0; i < SCREEN_COLORS; i++) {
        r[i] = (unsigned char)(screen_colors[i] >> 16 & 0xfc);
        g[i] = (unsigned char)(screen_colors[i] >> 8 & 0xfc);
        b[i] = (unsigned char)(screen_colors[i] & 0xfc);
    }
}
void dac_load(void) { dac_put(g_pal_r, g_pal_g, g_pal_b); }

/** 0x367c0: the movie player shows its picture doubled, if this returns nonzero.  movie.cpp hands the picture over itself. */
int movie_double_init(int, int, int, void *) { return 1; }
int movie_double_present(void) { return 0; }
int movie_double_close(void) { return 0; }
void movie_double_page_address(void) {}

}
