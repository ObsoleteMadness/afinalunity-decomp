/** @file mono_window.cpp
 *  @brief The monochrome debug monitor in a window of its own (`--show-mono`).
 *
 *  The developers had a second monitor on a monochrome card.  The game writes its trace lines there (`mono_print`) and has a debug
 *  menu with windows on it (lib/win.cpp), which it switches on when `g_mono_enabled` is set and the card answers.  Here the card's text page
 *  is `g_mono_page`, and this file shows it as the card does: 80 x 25 characters, 9 pixels wide with the VGA's font.
 *
 *  The debug menu stops the game while it is open.  As on DOS, holding both mouse buttons opens it; a click in this window does too.
 *  Its [RETURN] goes back to the game. */
#include "sdl_platform.h"
#include "mono.h"
#include "screen_size.h"
#include "platform/shared/modern/script.h"
#include "vga_font.h"

extern int g_mono_enabled;                  /**< DOS 0x1896ac */
extern int g_mono_menu_in;                  /**< DOS 0x20fc6c: the debug menu is open and has the mouse */

/** The card's text page.  The game's checks let one cell behind it through. */
unsigned char g_mono_page[MONO_PAGE_BYTES + MONO_ROW_BYTES];

namespace {

enum { CELL_WIDTH = FONT_WIDTH + 1, WIDTH = MONO_COLUMNS * CELL_WIDTH, HEIGHT = MONO_ROWS * FONT_HEIGHT, UNDERLINE_ROW = 13 };
enum { MOUSE_CELL_WIDTH = SCREEN_WIDTH / MONO_COLUMNS, MOUSE_CELL_HEIGHT = 19 };
/** Characters that the card draws on through its ninth column, so that lines join. */
enum { FIRST_JOINED = 0xc0, LAST_JOINED = 0xdf };
/** The attribute byte of a cell. */
enum { ATTRIBUTE_UNDERLINE = 0x01, ATTRIBUTE_INK = 0x07, ATTRIBUTE_BRIGHT = 0x08, ATTRIBUTE_PAPER = 0x70 };
/** A green monitor. */
enum : unsigned { COLOR_OFF = 0xff041004, COLOR_NORMAL = 0xff20b040, COLOR_BRIGHT = 0xff70ff90 };

unsigned picture[WIDTH * HEIGHT];
SDL_Window *window;
SDL_Renderer *renderer;
SDL_Texture *texture;
int cursor_register;
bool opened_by_click;

void compose_cell(int column, int row) {
    const unsigned char *cell = g_mono_page + row * MONO_ROW_BYTES + column * 2;
    int character = cell[0], attribute = cell[1];
    bool inverse = (attribute & ATTRIBUTE_PAPER) != 0, dark = !inverse && (attribute & ATTRIBUTE_INK) == 0;
    unsigned ink = attribute & ATTRIBUTE_BRIGHT ? COLOR_BRIGHT : COLOR_NORMAL, paper = COLOR_OFF;
    if (inverse) { paper = ink; ink = COLOR_OFF; }
    if (dark) ink = paper;
    for (int y = 0; y < FONT_HEIGHT; y++) {
        unsigned bits = VGA_FONT[character][y] << 1;
        if (character >= FIRST_JOINED && character <= LAST_JOINED) bits |= bits >> 1 & 1;
        if (y == UNDERLINE_ROW && !inverse && (attribute & ATTRIBUTE_INK) == ATTRIBUTE_UNDERLINE) bits = ~0u;
        unsigned *to = picture + (row * FONT_HEIGHT + y) * WIDTH + column * CELL_WIDTH;
        for (int x = 0; x < CELL_WIDTH; x++) to[x] = bits >> (CELL_WIDTH - 1 - x) & 1 ? ink : paper;
    }
}

/** Another monitor when there is one, as the developers had; else the corner of the screen. */
void place_window(SDL_Window *game_window) {
    int count = 0;
    SDL_DisplayID game_display = SDL_GetDisplayForWindow(game_window), *displays = SDL_GetDisplays(&count);
    SDL_Rect area;
    for (int i = 0; displays && i < count; i++)
        if (displays[i] != game_display) {
            SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED_DISPLAY(displays[i]), SDL_WINDOWPOS_CENTERED_DISPLAY(displays[i]));
            SDL_free(displays);
            return;
        }
    SDL_free(displays);
    int top = 0;
    SDL_GetWindowBordersSize(window, &top, 0, 0, 0);
    if (SDL_GetDisplayUsableBounds(game_display, &area)) SDL_SetWindowPosition(window, area.x, area.y + top);
}

}  // namespace

void mono_enable(void) { g_mono_enabled = 1; }

const char *mono_open(SDL_Window *game_window) {
    if (!g_mono_enabled) return 0;
    if (!SDL_CreateWindowAndRenderer("A Final Unity - debug monitor", WIDTH * 3 / 2, HEIGHT * 3 / 2,
                                     SDL_WINDOW_RESIZABLE | (script_running() ? SDL_WINDOW_HIDDEN : 0), &window, &renderer))
        return SDL_GetError();
    SDL_SetRenderLogicalPresentation(renderer, WIDTH, HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    if (!texture) return SDL_GetError();
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
    if (!script_running()) {
        place_window(game_window);
        SDL_RaiseWindow(game_window);
    }
    return 0;
}

bool mono_menu_is_open(void) { return g_mono_menu_in != 0; }

void mono_mouse(int button, bool down, int column, int row) {
    /* The debug menu reads the mouse in the game's 640 x 480 pixels.  A cell is 8 x 19 of them for a click, but 19.9 high for the mark
     * under the pointer: the last line of a cell suits both, except in the bottom rows. */
    int x = column * MOUSE_CELL_WIDTH + MOUSE_CELL_WIDTH / 2, y = (row + 1) * MOUSE_CELL_HEIGHT - 1;
    if (button == 0) {
        if (g_mono_menu_in) input_mouse_move(x, y);
    } else if (down && !g_mono_menu_in) {
        opened_by_click = true;
        input_hold_both_buttons(true);
    } else if (!down && opened_by_click) {
        opened_by_click = false;
        input_hold_both_buttons(false);
    } else if (g_mono_menu_in || !down) {
        input_mouse_button(button == SDL_BUTTON_LEFT ? LEFT_BUTTON : RIGHT_BUTTON, down, x, y);
    }
}

bool mono_event(SDL_Event &event) {
    if (!window || SDL_GetWindowFromEvent(&event) != window) return false;
    switch (event.type) {
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: SDL_HideWindow(window); return true;
    case SDL_EVENT_WINDOW_MOUSE_ENTER: SDL_ShowCursor(); return true;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: SDL_HideCursor(); return true;
    case SDL_EVENT_MOUSE_MOTION: case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP: {
        SDL_ConvertEventToRenderCoordinates(renderer, &event);
        bool moved = event.type == SDL_EVENT_MOUSE_MOTION;
        float x = moved ? event.motion.x : event.button.x, y = moved ? event.motion.y : event.button.y;
        int column = std::min(std::max((int)x / CELL_WIDTH, 0), MONO_LAST_COLUMN), row = std::min(std::max((int)y / FONT_HEIGHT, 0), MONO_LAST_ROW);
        mono_mouse(moved ? 0 : event.button.button, !moved && event.button.down, column, row);
        return true;
    }
    }
    return false;           /* keys go to the game: the debug menu reads the same keyboard */
}

const unsigned *mono_picture(int *width, int *height) {
    for (int row = 0; row < MONO_ROWS; row++)
        for (int column = 0; column < MONO_COLUMNS; column++) compose_cell(column, row);
    *width = WIDTH;
    *height = HEIGHT;
    return picture;
}

void mono_show(void) {
    int width, height;
    if (!window || (SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN)) return;
    SDL_UpdateTexture(texture, 0, mono_picture(&width, &height), WIDTH * (int)sizeof *picture);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, 0, 0);
    SDL_RenderPresent(renderer);
}

/** The game finds the card by its cursor register, which keeps what is written to it (mono_debug_enabled). */
extern "C" int crt_inp(int port) { return port == MONO_CRTC_DATA && g_mono_enabled ? cursor_register : 0xff; }
extern "C" int crt_outp(int port, int value) { if (port == MONO_CRTC_DATA) cursor_register = value; return value; }
