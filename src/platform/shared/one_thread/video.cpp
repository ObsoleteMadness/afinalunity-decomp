/** @file video.cpp
 *  @brief Shows the screen of a platform without threads: the clock calls `video_poll`, and the host puts the picture into its window. */
#include <string.h>
#include "platform/shared/one_thread/host.h"
#include "lowlevel.h"

extern "C" int g_mouse_x;                       /**< DOS 0x158384 */
extern "C" int g_mouse_y;                       /**< DOS 0x158388 */
extern "C" int g_cursor_width, g_cursor_height, g_cursor_hotspot_x, g_cursor_hotspot_y;
extern "C" unsigned char *g_cursor_shape;       /**< the words of image_to_masked_words, without its header */

enum { LEAST_REST = 16, MOST_REST = 200 };

static unsigned char shown[PICTURE_WIDTH * PICTURE_HEIGHT];
static const unsigned char *film;
static int film_mode, changed, colors_changed, pointer_x, pointer_y, pointer_visible;
static unsigned char *pointer_shape;
static unsigned last_shown, rest;

void video_begin_update(void) { clock_beat(); }
void video_changed(int colors) { changed = 1; if (colors) colors_changed = 1; }
void video_repaint(void) { changed = 1; }
void video_show_film(const unsigned char *pixels) { film = pixels; changed = 1; }
void video_set_film(int on)
{
    film_mode = on;
    film = 0;
    if (!on) { video_changed(1); return; }
    memset(shown, 0, sizeof shown);
    host_show(shown);
}

static void show_colors(void)
{
    static unsigned char colors[SCREEN_COLORS * 3];
    unsigned char *to = colors;
    for (int i = 0; i < SCREEN_COLORS; i++) {
        *to++ = (unsigned char)(screen_colors[i] >> 16);
        *to++ = (unsigned char)(screen_colors[i] >> 8);
        *to++ = (unsigned char)screen_colors[i];
    }
    host_set_colors(colors);
}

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
        if (colors_changed) { colors_changed = 0; show_colors(); }
        memcpy(shown, screen_pixels, sizeof shown);
        if (visible) screen_draw_pointer(shown, (const unsigned short *)g_cursor_shape, pointer_x - g_cursor_hotspot_x, pointer_y - g_cursor_hotspot_y, g_cursor_width, g_cursor_height);
        host_show(shown);
    }
    last_shown = host_milliseconds();
    rest = (last_shown - before) * 2;           /* a slow computer shows fewer pictures and plays on */
    if (rest < LEAST_REST) rest = LEAST_REST;
    if (rest > MOST_REST) rest = MOST_REST;
}
