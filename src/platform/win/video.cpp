/** @file video.cpp
 *  @brief The screen of the Windows builds: the copy of the game's frame buffer that a VGA card would hold, the palette and the mouse
 *  pointer.  It works like platform/sdl/video.cpp; host.cpp puts the finished picture into the window. */
#if defined(PLATFORM_WIN) || defined(PLATFORM_SCUMMVM)
#include <string.h>
#include "host.h"
#include "config.h"
#include "lowlevel.h"

extern "C" unsigned char *g_frame_buffer;       /**< DOS 0x10534c */
extern "C" int g_screen_width;                  /**< DOS 0x105340 */
extern "C" int g_screen_height;                 /**< DOS 0x105344 */
extern "C" unsigned char *g_screen_row_table[]; /**< DOS 0x150350 */
extern "C" int g_display_busy;                  /**< DOS 0x151358 */
extern "C" int g_palette_fade;                  /**< DOS 0x15135c: the screen keeps its picture during a fade */
extern "C" int g_mouse_x;                       /**< DOS 0x158384 */
extern "C" int g_mouse_y;                       /**< DOS 0x158388 */
extern "C" int g_cursor_width, g_cursor_height, g_cursor_hotspot_x, g_cursor_hotspot_y;
extern "C" unsigned char *g_cursor_shape;       /**< the words of image_to_masked_words, without its header */

enum { COLORS = 256, NOT_DIRTY = 0xffff, MOST_REST = 200 };
static const double FRAME = 1000.0 / 60;

static unsigned char screen[PICTURE_WIDTH * PICTURE_HEIGHT], shown[PICTURE_WIDTH * PICTURE_HEIGHT];
static unsigned char colors[COLORS * 3];
static int dirty_left[PICTURE_HEIGHT], dirty_right[PICTURE_HEIGHT];
static const unsigned char *film;
static int film_mode, changed, colors_changed, pointer_x, pointer_y, pointer_visible;
static unsigned char *pointer_shape;
static unsigned last_shown, rest;

static void clean_rows(void)
{
    for (int y = 0; y < PICTURE_HEIGHT; y++) { dirty_left[y] = NOT_DIRTY; dirty_right[y] = 0; }
}

static void draw_pointer(void)
{
    const unsigned short *shape = (const unsigned short *)g_cursor_shape;
    int left = pointer_x - g_cursor_hotspot_x, top = pointer_y - g_cursor_hotspot_y;
    if (!shape || !pointer_visible) return;
    for (int row = 0; row < g_cursor_height; row++)
        for (int column = 0; column < g_cursor_width; column++, shape++) {
            int x = left + column, y = top + row;
            if (x < 0 || x >= PICTURE_WIDTH || y < 0 || y >= PICTURE_HEIGHT) continue;
            unsigned char *at = shown + y * PICTURE_WIDTH + x;
            *at = (unsigned char)((*at & *shape & 0xff) | *shape >> 8);
        }
}

void video_repaint(void) { changed = 1; }

void video_poll(void)
{
    unsigned before = host_milliseconds();
    int visible = mouse_is_visible() && g_cursor_shape != 0;
    if (g_mouse_x != pointer_x || g_mouse_y != pointer_y || visible != pointer_visible || g_cursor_shape != pointer_shape) changed = 1;
    if (!changed || before - last_shown < rest) return;
    changed = 0;
    pointer_x = g_mouse_x;
    pointer_y = g_mouse_y;
    pointer_visible = visible;
    pointer_shape = g_cursor_shape;
    if (film_mode) {
        if (film) host_show_film(film);
    } else {
        if (colors_changed) { colors_changed = 0; host_set_colors(colors); }
        memcpy(shown, screen, sizeof shown);
        draw_pointer();
        host_show(shown);
    }
    last_shown = host_milliseconds();
    rest = (last_shown - before) * 2;           /* a slow computer shows fewer pictures and plays on */
    if (rest < 16) rest = 16;
    if (rest > MOST_REST) rest = MOST_REST;
}

static void wait_retrace(void)
{
    double now = clock_time();
    clock_wait_until(((int)(now / FRAME) + 1) * FRAME);
}

static void load_colors(const unsigned char *from, int first, int count)
{
    for (int i = first * 3; i < (first + count) * 3 && i < COLORS * 3; i++, from++) colors[i] = (unsigned char)((*from & 0x3f) << 2 | (*from & 0x3f) >> 4);
    colors_changed = changed = 1;
}

void video_show_film(const unsigned char *pixels) { film = pixels; changed = 1; }

extern "C" {

/** 0x34240.  The game's screen is always 640 x 480 in 256 colours. */
int display_init(void)
{
    g_screen_width = PICTURE_WIDTH;
    g_screen_height = PICTURE_HEIGHT;
    if (!g_frame_buffer) return -1;
    for (int y = 0; y < PICTURE_HEIGHT; y++) g_screen_row_table[y] = g_frame_buffer + y * PICTURE_WIDTH;
    clean_rows();
    display_restore_mode();
    return 0;
}
int display_shutdown(void) { return 0; }

/** Goes back to the game's screen after a movie; setting the mode clears the video memory. */
void display_restore_mode(void)
{
    memset(screen, 0, sizeof screen);
    film_mode = 0;
    film = 0;
    colors_changed = changed = 1;
}
/** 0x34320: the screen for a movie; returns its bytes in a line.  Every mode is shown in full colour here. */
int display_set_movie_mode(int mode)
{
    film_mode = 1;
    film = 0;
    memset(shown, 0, sizeof shown);
    host_show(shown);
    switch (mode) {
    case VIDEO_640_8: return PICTURE_WIDTH;
    case VIDEO_640_15: case VIDEO_640_16: return PICTURE_WIDTH * 2;
    case VIDEO_320_15: case VIDEO_320_16: return FILM_WIDTH * 2;
    }
    return FILM_WIDTH;
}

/** 0x343ee: shows what was drawn since the last call, unless the palette is being faded.  With nothing to show it returns at once: the game
 *  also calls it from its loading loops. */
void display_update(void)
{
    static double last;
    int y;
    clock_beat();
    if (g_palette_fade != 0) return;
    for (y = 0; y < PICTURE_HEIGHT; y++) if (dirty_right[y] > dirty_left[y]) break;
    if (y == PICTURE_HEIGHT) return;
    clock_wait_until(last + FRAME);
    last = clock_time();
    g_display_busy = 1;
    for (y = 0; y < PICTURE_HEIGHT; y++) {
        int left = dirty_left[y] < 0 ? 0 : dirty_left[y], right = dirty_right[y] > PICTURE_WIDTH ? PICTURE_WIDTH : dirty_right[y];
        if (right > left) memcpy(screen + y * PICTURE_WIDTH + left, g_frame_buffer + y * PICTURE_WIDTH + left, right - left);
        dirty_left[y] = NOT_DIRTY;
        dirty_right[y] = 0;
    }
    g_display_busy = 0;
    changed = 1;
}

/** 0x345ba: display_update copies whole groups of four pixels. */
void screen_mark_dirty(int left, int top, int right, int bottom)
{
    left &= ~3;
    right = (right + 4) & ~3;
    for (int y = top < 0 ? 0 : top; y <= bottom && y < PICTURE_HEIGHT; y++) {
        if (left < dirty_left[y]) dirty_left[y] = left;
        if (right > dirty_right[y]) dirty_right[y] = right;
    }
}

static void invert(int x, int y)
{
    if (x >= 0 && x < PICTURE_WIDTH && y >= 0 && y < PICTURE_HEIGHT) screen[y * PICTURE_WIDTH + x] ^= 0xff;
}
/** 0x34044: inverts a frame in the video memory only, so that a second call takes it away again. */
void screen_xor_frame(int left, int top, int right, int bottom)
{
    int x, y;
    for (y = top; y <= bottom; y++) { invert(left, y); if (right != left) invert(right, y); }
    for (x = left + 1; x < right; x++) { invert(x, top); if (bottom != top) invert(x, bottom); }
    changed = 1;
}

/** Colours are three bytes of 6 bits. */
void palette_write(void *table, int count, int first)
{
    wait_retrace();
    load_colors((const unsigned char *)table + first * 3, first, count);
}
/** 0x33af8: a count of blocks, each a colour count, the first colour and the colours. */
void palette_write_queue(char *queue)
{
    const unsigned char *p = (const unsigned char *)queue;
    int blocks = *p++;
    wait_retrace();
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
    wait_retrace();
    for (int i = 0; i < COLORS; i++) {
        color[0] = r[i] >> 2; color[1] = g[i] >> 2; color[2] = b[i] >> 2;
        load_colors(color, i, 1);
    }
}
void dac_get(unsigned char *r, unsigned char *g, unsigned char *b)
{
    for (int i = 0; i < COLORS; i++) { r[i] = colors[i * 3] & 0xfc; g[i] = colors[i * 3 + 1] & 0xfc; b[i] = colors[i * 3 + 2] & 0xfc; }
}
void dac_load(void) { dac_put(g_pal_r, g_pal_g, g_pal_b); }

/** 0x367c0: the movie player shows its picture doubled, if this returns nonzero.  movie.cpp hands the picture over itself. */
int movie_double_init(int, int, int, void *) { return 1; }
int movie_double_present(void) { return 0; }
int movie_double_close(void) { return 0; }
void movie_double_page_address(void) {}

}
#endif
