/** @file video.cpp
 *  @brief The window.  Sixty times a second the main thread turns the video memory of platform/shared/screen.cpp into the window's picture
 *  through the palette, as a VGA card does, and draws the mouse pointer on it. */
#include "sdl_platform.h"
#include "program.h"
#include "crash.h"
#include "lowlevel.h"
#include "screen_size.h"
#include "platform/shared/script/script.h"
#include "platform/shared/version.h"

extern int g_mouse_x, g_mouse_y;            /**< DOS 0x158384 */
extern int g_cursor_width, g_cursor_height, g_cursor_hotspot_x, g_cursor_hotspot_y;
extern unsigned char *g_cursor_shape;       /**< the words of image_to_masked_words, without its header */

namespace {

enum { SCREEN_PIXELS = SCREEN_WIDTH * SCREEN_HEIGHT };

unsigned film_picture[FILM_WIDTH * FILM_HEIGHT];
std::atomic<int> film_shown(0);
std::atomic<int> stopping(0);
unsigned window_picture[SCREEN_PIXELS];
SDL_Window *window;
SDL_Renderer *renderer;
SDL_Texture *texture;

/** The game frees a pointer's picture while this thread may be drawing it, so the game's thread hands over a copy (video_take_cursor). */
struct Pointer { int width, height, hotspot_x, hotspot_y; std::vector<unsigned short> shape; } pointer;
std::mutex pointer_lock;

}  // namespace

void video_indexed_picture(unsigned char *pixels) {
    memcpy(pixels, screen_pixels, SCREEN_PIXELS);
    std::lock_guard<std::mutex> hold(pointer_lock);
    if (!pointer.shape.empty() && mouse_is_visible())
        screen_draw_pointer(pixels, &pointer.shape[0], g_mouse_x - pointer.hotspot_x, g_mouse_y - pointer.hotspot_y, pointer.width, pointer.height);
}

namespace {

void compose(unsigned *picture) {
    if (film_shown) {
        memset(picture, 0, SCREEN_PIXELS * sizeof *picture);
        for (int y = 0; y < FILM_HEIGHT * 2; y++)
            for (int x = 0; x < FILM_WIDTH * 2; x++)
                picture[(y + FILM_TOP) * SCREEN_WIDTH + x] = film_picture[y / 2 * FILM_WIDTH + x / 2];
        return;
    }
    std::vector<unsigned char> pixels(SCREEN_PIXELS);       /* the game's thread takes pictures, too */
    video_indexed_picture(&pixels[0]);
    for (int i = 0; i < SCREEN_PIXELS; i++) picture[i] = screen_colors[pixels[i]];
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
    if (!SDL_CreateWindowAndRenderer((std::string("Star Trek: The Next Generation - A Final Unity ") + trek_version).c_str(), SCREEN_WIDTH * 2, SCREEN_HEIGHT * 2,
                                     SDL_WINDOW_RESIZABLE | SYSTEM_WINDOW_FLAGS | (program_hidden() ? SDL_WINDOW_HIDDEN : 0), &window, &renderer))
        return SDL_GetError();
    SDL_SetRenderLogicalPresentation(renderer, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
    if (!texture) return SDL_GetError();
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
    if (!program_hidden()) SDL_HideCursor();
    if (const char *error = mono_open(window)) fprintf(stderr, "The debug monitor cannot be shown: %s\n", error);
    return 0;
}

void video_stop(void) { stopping = 1; }

/** Reads the input and shows the picture; false when the game has ended or the player closed the window. */
static bool show_frame(void) {
    SDL_Event event;
    if (stopping) return false;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) return false;
        if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && SDL_GetWindowFromEvent(&event) == window) return false;
        if (mono_event(event)) continue;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_RETURN && (event.key.mod & SDL_KMOD_ALT)) {
            if (!event.key.repeat) SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
            continue;
        }
        if (script_playing()) continue;             /* the player only looks on */
        SDL_ConvertEventToRenderCoordinates(renderer, &event);
        input_event(event);
    }
    int x, y;
    if (input_take_warp(&x, &y) && !script_playing() && SDL_GetMouseFocus() == window) {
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

void video_run(void) { system_run_frames(show_frame); }

void video_picture(unsigned *pixels) { compose(pixels); }

/* ---- for platform/shared/screen.cpp and movie.cpp ---- */

void video_begin_update(void) {
    crash_if_requested();
    clock_beat();
}
/** The main thread shows the screen all the time. */
void video_changed(int) {}
void video_set_film(int on) {
    if (on) memset(film_picture, 0, sizeof film_picture);
    film_shown = on;
}
void video_show_film(const unsigned char *pixels) {
    if (!pixels) return;            /* the last picture stays */
    for (int i = 0; i < FILM_WIDTH * FILM_HEIGHT; i++, pixels += 3) film_picture[i] = pixels[2] << 16 | pixels[1] << 8 | pixels[0];
}
