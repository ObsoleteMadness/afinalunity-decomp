/** @file video.cpp
 *  @brief The screen: the game's frame buffer, the copy of it that a VGA card would hold, the palette, the mouse pointer and the window.
 *
 *  The game draws in g_frame_buffer and marks what it changed; display_update copies that to `screen`, the video memory.  Sixty times a
 *  second the main thread turns `screen` into the window's picture through the palette, as the card does, and draws the pointer on it. */
#if defined(PLATFORM_SDL)
#include "sdl_platform.h"
#include "crash.h"
#include "config.h"
#include "lowlevel.h"
#include "palette.h"
#include "script.h"
#include "screen_size.h"
#if defined(__EMSCRIPTEN__)
#include "web.h"
#endif

extern unsigned char *g_frame_buffer;       /**< DOS 0x10534c */
extern int g_screen_width, g_screen_height; /**< DOS 0x105340 */
extern unsigned char *g_screen_row_table[];      /**< DOS 0x150350 */
extern int g_display_busy;                  /**< DOS 0x151358 */
extern int g_palette_fade;                  /**< DOS 0x15135c: the screen keeps its picture during a fade */
extern int g_mouse_x, g_mouse_y;            /**< DOS 0x158384 */
extern int g_cursor_width, g_cursor_height, g_cursor_hotspot_x, g_cursor_hotspot_y;
extern unsigned char *g_cursor_shape;       /**< the words of image_to_masked_words, without its header */

namespace {

enum { SCREEN_PIXELS = SCREEN_WIDTH * SCREEN_HEIGHT, MOVIE_COLUMNS = 320, MOVIE_ROWS = 200, MOVIE_TOP = 40 };

unsigned char screen[SCREEN_PIXELS];
unsigned colors[PALETTE_COLORS];            /**< the palette as 0xAARRGGBB */
int dirty_left[SCREEN_HEIGHT], dirty_right[SCREEN_HEIGHT];
unsigned movie_picture[MOVIE_COLUMNS * MOVIE_ROWS];
std::atomic<int> movie_shown(0);
std::atomic<int> stopping(0);
unsigned window_picture[SCREEN_PIXELS];
SDL_Window *window;
#if defined(__EMSCRIPTEN__)
const SDL_WindowFlags WINDOW_FLAGS = SDL_WINDOW_FILL_DOCUMENT;
#else
const SDL_WindowFlags WINDOW_FLAGS = 0;
#endif
SDL_Renderer *renderer;
SDL_Texture *texture;

void clean_rows(void) {
    for (int y = 0; y < SCREEN_HEIGHT; y++) { dirty_left[y] = 0xffff; dirty_right[y] = 0; }
}

/** The game frees a pointer's picture while this thread may be drawing it, so the game's thread hands over a copy (video_take_cursor). */
struct Pointer { int width, height, hotspot_x, hotspot_y; std::vector<unsigned short> shape; } pointer;
std::mutex pointer_lock;

void compose_cursor(unsigned *picture) {
    std::lock_guard<std::mutex> hold(pointer_lock);
    if (pointer.shape.empty() || !mouse_is_visible()) return;
    const unsigned short *shape = &pointer.shape[0];
    int width = pointer.width, height = pointer.height, left = g_mouse_x - pointer.hotspot_x, top = g_mouse_y - pointer.hotspot_y;
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++, shape++) {
            int x = left + column, y = top + row;
            if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) continue;
            int at = y * SCREEN_WIDTH + x;
            picture[at] = colors[(screen[at] & *shape & 0xff) | *shape >> 8];
        }
}

void compose(unsigned *picture) {
    if (movie_shown) {
        memset(picture, 0, SCREEN_PIXELS * sizeof *picture);
        for (int y = 0; y < MOVIE_ROWS * 2; y++)
            for (int x = 0; x < MOVIE_COLUMNS * 2; x++)
                picture[(y + MOVIE_TOP) * SCREEN_WIDTH + x] = movie_picture[y / 2 * MOVIE_COLUMNS + x / 2];
        return;
    }
    for (int i = 0; i < SCREEN_PIXELS; i++) picture[i] = colors[screen[i]];
    compose_cursor(picture);
}

void load_colors(const unsigned char *from, int first, int count) {
    for (int i = first; i < first + count && i < PALETTE_COLORS; i++, from += 3) {
        unsigned color = 0xff;
        for (int k = 0; k < 3; k++) color = color << 8 | (from[k] & 0x3f) << 2 | (from[k] & 0x3f) >> 4;
        colors[i] = color;
    }
}

}  // namespace

void video_take_cursor(void) {
    const unsigned short *shape = (const unsigned short *)g_cursor_shape;
    std::lock_guard<std::mutex> hold(pointer_lock);
    pointer.width = g_cursor_width;
    pointer.height = g_cursor_height;
    pointer.hotspot_x = g_cursor_hotspot_x;
    pointer.hotspot_y = g_cursor_hotspot_y;
    if (shape && pointer.width > 0 && pointer.height > 0) pointer.shape.assign(shape, shape + pointer.width * pointer.height);
    else pointer.shape.clear();
}

const char *video_open(void) {
    if (!SDL_CreateWindowAndRenderer("Star Trek: The Next Generation - A Final Unity", SCREEN_WIDTH * 2, SCREEN_HEIGHT * 2,
                                     SDL_WINDOW_RESIZABLE | WINDOW_FLAGS | (script_running() ? SDL_WINDOW_HIDDEN : 0), &window, &renderer))
        return SDL_GetError();
    SDL_SetRenderLogicalPresentation(renderer, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
    if (!texture) return SDL_GetError();
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
    if (!script_running()) SDL_HideCursor();
    if (const char *error = mono_open(window)) fprintf(stderr, "The debug monitor cannot be shown: %s\n", error);
    return 0;
}

void video_stop(void) { stopping = 1; }

/** Reads the input and shows the picture; false when the player closed the window. */
static bool show_frame(void) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) return false;
        if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && SDL_GetWindowFromEvent(&event) == window) return false;
        if (mono_event(event)) continue;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_RETURN && (event.key.mod & SDL_KMOD_ALT)) {
            if (!event.key.repeat) SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
            continue;
        }
        SDL_ConvertEventToRenderCoordinates(renderer, &event);
        input_event(event);
    }
    int x, y;
    if (input_take_warp(&x, &y) && !script_running() && SDL_GetMouseFocus() == window) {
        float window_x, window_y;
        if (SDL_RenderCoordinatesToWindow(renderer, (float)x, (float)y, &window_x, &window_y)) SDL_WarpMouseInWindow(window, window_x, window_y);
    }
    compose(window_picture);
    SDL_UpdateTexture(texture, 0, window_picture, SCREEN_WIDTH * (int)sizeof(unsigned));
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, 0, 0);
    SDL_RenderPresent(renderer);
    mono_show();
    return true;
}

#if defined(__EMSCRIPTEN__)
/** The browser calls for each picture, and main() goes no further. */
static void browser_frame(void) {
    if (!stopping && show_frame()) return;
    emscripten_cancel_main_loop();
    web_game_ended();
}
void video_run(void) { emscripten_set_main_loop(browser_frame, 0, 1); }
#else
void video_run(void) {
    uint64_t next = SDL_GetTicksNS();
    while (!stopping && show_frame()) {
        next += NANOSECONDS / WINDOW_FRAMES_PER_SECOND;
        uint64_t now = SDL_GetTicksNS();
        if (next > now) SDL_DelayPrecise(next - now); else next = now;
    }
}
#endif

void video_wait_retrace(void) {
    const uint64_t frame = NANOSECONDS / WINDOW_FRAMES_PER_SECOND;
    uint64_t now = clock_ns();
    clock_wait_until(now + frame - now % frame);
}

void video_picture(unsigned *pixels) { compose(pixels); }

void video_show_movie_frame(const unsigned *pixels) { memcpy(movie_picture, pixels, sizeof movie_picture); }

extern "C" {

/** 0x34240.  The game's screen is always 640 x 480 in 256 colours. */
int display_init(void) {
    g_screen_width = SCREEN_WIDTH;
    g_screen_height = SCREEN_HEIGHT;
    if (!g_frame_buffer) return -1;
    for (int y = 0; y < SCREEN_HEIGHT; y++) g_screen_row_table[y] = (unsigned char *)g_frame_buffer + y * SCREEN_WIDTH;
    clean_rows();
    display_restore_mode();
    return 0;
}
int display_shutdown(void) { return 0; }

/** Goes back to the game's screen after a movie; setting the mode clears the video memory. */
void display_restore_mode(void) {
    memset(screen, 0, sizeof screen);
    movie_shown = 0;
}
/** 0x34320: the screen for a movie; returns its bytes in a line.  Every mode is shown in full colour here. */
int display_set_movie_mode(int mode) {
    memset(movie_picture, 0, sizeof movie_picture);
    movie_shown = 1;
    switch (mode) {
    case VIDEO_640_8: return SCREEN_WIDTH;
    case VIDEO_640_15: case VIDEO_640_16: return SCREEN_WIDTH * 2;
    case VIDEO_320_15: case VIDEO_320_16: return MOVIE_COLUMNS * 2;
    }
    return MOVIE_COLUMNS;
}

/** 0x343ee: shows what was drawn since the last call, unless the palette is being faded.
 *  A changed picture waits for its turn: the window cannot show more.  With nothing to show it returns at once, because the game also calls
 *  it from its loading loops (once for each of the thousands of files of sttng.zip). */
void display_update(void) {
    crash_if_requested();
    clock_beat();
    static uint64_t shown;
    const uint64_t frame = NANOSECONDS / WINDOW_FRAMES_PER_SECOND;
    bool changed = false;
    if (g_palette_fade != 0) return;
    for (int y = 0; y < SCREEN_HEIGHT && !changed; y++) changed = dirty_right[y] > dirty_left[y];
    if (!changed) return;
    clock_wait_until(shown + frame);
    shown = clock_ns();
    g_display_busy = 1;
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        int left = std::max(dirty_left[y], 0), right = std::min(dirty_right[y], (int)SCREEN_WIDTH);
        if (right > left) memcpy(screen + y * SCREEN_WIDTH + left, g_frame_buffer + y * SCREEN_WIDTH + left, right - left);
        dirty_left[y] = 0xffff;
        dirty_right[y] = 0;
    }
    g_display_busy = 0;
}

/** 0x345ba: display_update copies whole groups of four pixels. */
void screen_mark_dirty(int left, int top, int right, int bottom) {
    left &= ~3;
    right = (right + 4) & ~3;
    for (int y = std::max(top, 0); y <= bottom && y < SCREEN_HEIGHT; y++) {
        dirty_left[y] = std::min(dirty_left[y], left);
        dirty_right[y] = std::max(dirty_right[y], right);
    }
}

/** 0x34044: inverts a frame in the video memory only, so that a second call takes it away again. */
void screen_xor_frame(int left, int top, int right, int bottom) {
    auto invert = [](int x, int y) {
        if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) screen[y * SCREEN_WIDTH + x] ^= 0xff;
    };
    for (int y = top; y <= bottom; y++) { invert(left, y); if (right != left) invert(right, y); }
    for (int x = left + 1; x < right; x++) { invert(x, top); if (bottom != top) invert(x, bottom); }
}

/** Colours are three bytes of 6 bits. */
void palette_write(void *table, int count, int first) {
    video_wait_retrace();
    load_colors((const unsigned char *)table + first * 3, first, count);
}
/** 0x33af8: a count of blocks, each a colour count, the first colour and the colours. */
void palette_write_queue(char *queue) {
    const unsigned char *p = (const unsigned char *)queue;
    video_wait_retrace();
    for (int blocks = *p++; blocks > 0; blocks--) {
        int count = p[0], first = p[1];
        load_colors(p + 2, first, count);
        p += 2 + count * 3;
    }
}

/* ---- the 3D library's own access to the palette (platform/dos has it inline) ---- */
extern unsigned char g_pal_r[256], g_pal_g[256], g_pal_b[256];

/** Colours with 8 bits each, in three tables. */
void dac_put(unsigned char *r, unsigned char *g, unsigned char *b) {
    video_wait_retrace();
    for (int i = 0; i < PALETTE_COLORS; i++) {
        unsigned char color[3] = {(unsigned char)(r[i] >> 2), (unsigned char)(g[i] >> 2), (unsigned char)(b[i] >> 2)};
        load_colors(color, i, 1);
    }
}
void dac_get(unsigned char *r, unsigned char *g, unsigned char *b) {
    for (int i = 0; i < PALETTE_COLORS; i++) { r[i] = colors[i] >> 16 & 0xfc; g[i] = colors[i] >> 8 & 0xfc; b[i] = colors[i] & 0xfc; }
}
void dac_load(void) { dac_put(g_pal_r, g_pal_g, g_pal_b); }

/* ---- the VBE row routines are called only by the DOS mode tables ---- */

/** 0x367c0: the movie player shows its picture doubled, if this returns nonzero.  movie.cpp hands the picture over itself. */
int movie_double_init(int, int, int, void *) { return 1; }
int movie_double_present(void) { return 0; }
int movie_double_close(void) { return 0; }
void movie_double_page_address(void) {}

}  // extern "C"
#endif
