/** @file input.cpp
 *  @brief SDL's mouse and keyboard events for platform/shared/input.cpp.  The main thread brings them, the game's thread reads them. */
#include "sdl_platform.h"

extern int g_mouse_x, g_mouse_y;            /**< DOS 0x158384 */
extern int g_mouse_buttons;                 /**< bit 0 left, bit 1 right */

namespace {

std::mutex guard;
std::atomic<int> warp_wanted(0);

/** The PC's scan code of a key; the grey keys share theirs with the numeric keypad. */
int pc_scan_code(SDL_Scancode code) {
    static const unsigned char letters[] = {    /* A to Z, then 1 to 0 */
        0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f,
        0x11, 0x2d, 0x15, 0x2c, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b};
    if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_0) return letters[code - SDL_SCANCODE_A];
    if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F10) return 0x3b + (code - SDL_SCANCODE_F1);
    switch (code) {
    case SDL_SCANCODE_ESCAPE: return 0x01;
    case SDL_SCANCODE_MINUS: return 0x0c;
    case SDL_SCANCODE_EQUALS: return 0x0d;
    case SDL_SCANCODE_BACKSPACE: return 0x0e;
    case SDL_SCANCODE_TAB: return 0x0f;
    case SDL_SCANCODE_LEFTBRACKET: return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 0x1c;
    case SDL_SCANCODE_SEMICOLON: return 0x27;
    case SDL_SCANCODE_APOSTROPHE: return 0x28;
    case SDL_SCANCODE_GRAVE: return 0x29;
    case SDL_SCANCODE_BACKSLASH: return 0x2b;
    case SDL_SCANCODE_COMMA: return 0x33;
    case SDL_SCANCODE_PERIOD: return 0x34;
    case SDL_SCANCODE_SLASH: case SDL_SCANCODE_KP_DIVIDE: return 0x35;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    case SDL_SCANCODE_SPACE: return 0x39;
    case SDL_SCANCODE_HOME: case SDL_SCANCODE_KP_7: return 0x47;
    case SDL_SCANCODE_UP: case SDL_SCANCODE_KP_8: return 0x48;
    case SDL_SCANCODE_PAGEUP: case SDL_SCANCODE_KP_9: return 0x49;
    case SDL_SCANCODE_KP_MINUS: return 0x4a;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_KP_4: return 0x4b;
    case SDL_SCANCODE_KP_5: return 0x4c;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_KP_6: return 0x4d;
    case SDL_SCANCODE_KP_PLUS: return 0x4e;
    case SDL_SCANCODE_END: case SDL_SCANCODE_KP_1: return 0x4f;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_KP_2: return 0x50;
    case SDL_SCANCODE_PAGEDOWN: case SDL_SCANCODE_KP_3: return 0x51;
    case SDL_SCANCODE_INSERT: case SDL_SCANCODE_KP_0: return 0x52;
    case SDL_SCANCODE_DELETE: case SDL_SCANCODE_KP_PERIOD: return 0x53;
    default: return 0;
    }
}
int shift_flag(SDL_Scancode code) {
    switch (code) {
    case SDL_SCANCODE_LSHIFT: return SHIFT_LEFT;
    case SDL_SCANCODE_RSHIFT: return SHIFT_RIGHT;
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return SHIFT_CONTROL;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return SHIFT_ALT;
    default: return 0;
    }
}

void key_event(SDL_Scancode scancode, bool down) {
    if (int flag = shift_flag(scancode)) input_shift(flag, down);
    else input_key(pc_scan_code(scancode), down);
}

}  // namespace

void input_event(const SDL_Event &event) {
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN: key_event(event.key.scancode, true); break;
    case SDL_EVENT_KEY_UP: key_event(event.key.scancode, false); break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: input_forget_keys(); break;
    case SDL_EVENT_MOUSE_MOTION:
        if (!mono_menu_is_open()) input_mouse_move((int)event.motion.x, (int)event.motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP: {
        if (event.button.button != SDL_BUTTON_LEFT && event.button.button != SDL_BUTTON_RIGHT) break;
        if (mono_menu_is_open() && event.button.down) break;        /* the mouse is on the debug monitor */
        input_mouse_button(event.button.button == SDL_BUTTON_LEFT ? LEFT_BUTTON : RIGHT_BUTTON, event.button.down, (int)event.button.x, (int)event.button.y);
        break;
    }
    }
}
void input_hold_both_buttons(bool down) {
    std::lock_guard<std::mutex> lock(guard);
    g_mouse_buttons = down ? 1 << LEFT_BUTTON | 1 << RIGHT_BUTTON : 0;
}
void input_lock(void) { guard.lock(); }
void input_unlock(void) { guard.unlock(); }

/** Only the main thread may move the mouse. */
void host_move_mouse(int, int) { warp_wanted = 1; }
bool input_take_warp(int *x, int *y) {
    if (!warp_wanted.exchange(0)) return false;
    *x = g_mouse_x;
    *y = g_mouse_y;
    return true;
}
