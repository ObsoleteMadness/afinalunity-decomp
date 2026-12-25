/** @file input.cpp
 *  @brief Mouse and keyboard with the interface of the DOS drivers: button counts of the mouse driver (INT 33h) and the key buffer of the
 *  BIOS (INT 16h).  The main thread fills them, the game's thread reads them. */
#if defined(PLATFORM_SDL)
#include "sdl_platform.h"
#include "lowlevel.h"
#include "screen_size.h"

extern int g_mouse_x, g_mouse_y;            /**< DOS 0x158384 */
extern int g_mouse_buttons;                 /**< bit 0 left, bit 1 right */
extern int g_game_clock;                    /**< DOS 0x159554 */

namespace {

enum { LEFT_BUTTON = 0, RIGHT_BUTTON = 1, BUTTON_COUNT = 2 };
/** The BIOS's shift flags. */
enum ShiftFlag { SHIFT_RIGHT = 1, SHIFT_LEFT = 2, SHIFT_CONTROL = 4, SHIFT_ALT = 8 };
enum { KEYS_WAITING_MAX = 15, SCAN_CODES = 0x54, KEYPAD_FIRST = 0x47, KEYPAD_LAST = 0x53, KEYPAD_LIST_END = 0xff };
/* The keyboard maps of lowlevel.asm: by scan code, the scan code and the character of the key in one word. */
/** Without a shift key. */
const unsigned short KEYBOARD_MAP_PLAIN[SCAN_CODES] = {
    0x0000, 0x011b, 0x0231, 0x0332, 0x0433, 0x0534, 0x0635, 0x0736, 0x0837, 0x0938, 0x0a39, 0x0b30,
    0x0c2d, 0x0d3d, 0x0e08, 0x0f09, 0x1071, 0x1177, 0x1265, 0x1372, 0x1474, 0x1579, 0x1675, 0x1769,
    0x186f, 0x1970, 0x1a5b, 0x1b5d, 0x1c0d, 0x0000, 0x1e61, 0x1f73, 0x2064, 0x2166, 0x2267, 0x2368,
    0x246a, 0x256b, 0x266c, 0x273b, 0x2827, 0x2960, 0x0000, 0x2b5c, 0x2c7a, 0x2d78, 0x2e63, 0x2f76,
    0x3062, 0x316e, 0x326d, 0x332c, 0x342e, 0x352f, 0x0000, 0x372a, 0x0000, 0x3920, 0x0000, 0x3b00,
    0x3c00, 0x3d00, 0x3e00, 0x3f00, 0x4000, 0x4100, 0x4200, 0x4300, 0x4400, 0x0000, 0x0000, 0x4700,
    0x4800, 0x4900, 0x4a2d, 0x4b00, 0x4c00, 0x4d00, 0x4e00, 0x4f00, 0x5000, 0x5100, 0x5200, 0x5300,
};
/** With a shift key. */
const unsigned short KEYBOARD_MAP_SHIFT[SCAN_CODES] = {
    0x0000, 0x011b, 0x0221, 0x0340, 0x0423, 0x0524, 0x0625, 0x075e, 0x0826, 0x092a, 0x0a28, 0x0b29,
    0x0c5f, 0x0d2b, 0x0e08, 0x0f00, 0x1051, 0x1157, 0x1245, 0x1352, 0x1454, 0x1559, 0x1655, 0x1749,
    0x184f, 0x1950, 0x1a7b, 0x1b7d, 0x1c0d, 0x0000, 0x1e41, 0x1f53, 0x2044, 0x2146, 0x2247, 0x2348,
    0x244a, 0x254b, 0x264c, 0x273a, 0x2822, 0x297e, 0x0000, 0x2b7c, 0x2c5a, 0x2d58, 0x2e43, 0x2f56,
    0x3042, 0x314e, 0x324d, 0x333c, 0x343e, 0x353f, 0x0000, 0x372a, 0x0000, 0x3920, 0x0000, 0x3b00,
    0x3c00, 0x3d00, 0x3e00, 0x3f00, 0x4000, 0x4100, 0x4200, 0x4300, 0x4400, 0x0000, 0x0000, 0x4737,
    0x4838, 0x4939, 0x4a2d, 0x4b34, 0x4c35, 0x4d36, 0x4e2b, 0x4f31, 0x5032, 0x5133, 0x5230, 0x532e,
};

struct ButtonEvents { int count, x, y, time; };

std::mutex guard;
ButtonEvents presses[BUTTON_COUNT], releases[BUTTON_COUNT];
int last_pressed, last_released;
int range_left, range_top, range_right = SCREEN_WIDTH - 1, range_bottom = SCREEN_HEIGHT - 1;
std::atomic<int> hide_count(1);
std::atomic<int> warp_wanted(0);

std::vector<unsigned> keys;
std::atomic<unsigned> shift_flags(0);
bool keypad_capture;
unsigned keypad_down, keypad_pressed;
unsigned char keypad_list[KEYPAD_LAST - KEYPAD_FIRST + 2];

int clamp(int value, int low, int high) { return value < low ? low : value > high ? high : value; }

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
unsigned shift_flag(SDL_Scancode code) {
    switch (code) {
    case SDL_SCANCODE_LSHIFT: return SHIFT_LEFT;
    case SDL_SCANCODE_RSHIFT: return SHIFT_RIGHT;
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return SHIFT_CONTROL;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return SHIFT_ALT;
    default: return 0;
    }
}

void key_event(SDL_Scancode scancode, bool down) {      /* 0x36d3f, the keyboard interrupt */
    unsigned flag = shift_flag(scancode);
    if (flag) { if (down) shift_flags |= flag; else shift_flags &= ~flag; return; }
    int code = pc_scan_code(scancode);
    if (code == 0 || code >= SCAN_CODES) return;
    std::lock_guard<std::mutex> lock(guard);
    if (keypad_capture && code >= KEYPAD_FIRST && code <= KEYPAD_LAST) {
        unsigned bit = 1u << (code - KEYPAD_FIRST);
        if (down) keypad_down |= bit; else keypad_down &= ~bit;
        keypad_pressed |= keypad_down;
        return;
    }
    if (!down) return;
    unsigned key = (shift_flags & (SHIFT_LEFT | SHIFT_RIGHT) ? KEYBOARD_MAP_SHIFT : KEYBOARD_MAP_PLAIN)[code];
    if (key != 0 && keys.size() < KEYS_WAITING_MAX) keys.push_back(key);
}

void button_event(int button, bool down, int x, int y) {
    std::lock_guard<std::mutex> lock(guard);
    ButtonEvents &events = (down ? presses : releases)[button];
    events.count++;
    events.x = x;
    events.y = y;
    events.time = g_game_clock;
    (down ? last_pressed : last_released) = button;
    if (down) g_mouse_buttons |= 1 << button; else g_mouse_buttons &= ~(1 << button);
}

/** Takes the events of the buttons in `mask`; the place and time are those of the last one. */
unsigned short take_events(ButtonEvents *events, int last, int mask, unsigned short *x, unsigned short *y, int *time) {
    std::lock_guard<std::mutex> lock(guard);
    int count = 0, button = mask & 1 ? LEFT_BUTTON : RIGHT_BUTTON;
    if ((mask & 3) == 0) return 0;
    if ((mask & 3) == 3) button = last;
    for (int i = 0; i < BUTTON_COUNT; i++)
        if (mask >> i & 1) { count += events[i].count; events[i].count = 0; }
    *x = (unsigned short)events[button].x;
    *y = (unsigned short)events[button].y;
    *time = events[button].time;
    return (unsigned short)count;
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
        input_mouse_button(event.button.button, event.button.down, (int)event.button.x, (int)event.button.y);
        break;
    }
    }
}
void input_mouse_move(int x, int y) {
    g_mouse_x = clamp(x, range_left, range_right);
    g_mouse_y = clamp(y, range_top, range_bottom);
}
void input_mouse_button(int button, bool down, int x, int y) {
    input_mouse_move(x, y);
    button_event(button == SDL_BUTTON_LEFT ? LEFT_BUTTON : RIGHT_BUTTON, down, g_mouse_x, g_mouse_y);
}
void input_hold_both_buttons(bool down) {
    std::lock_guard<std::mutex> lock(guard);
    g_mouse_buttons = down ? 1 << LEFT_BUTTON | 1 << RIGHT_BUTTON : 0;
}
void input_forget_keys(void) {
    std::lock_guard<std::mutex> lock(guard);
    shift_flags = 0;
    keypad_down = 0;
}
bool input_take_warp(int *x, int *y) {
    if (!warp_wanted.exchange(0)) return false;
    *x = g_mouse_x;
    *y = g_mouse_y;
    return true;
}

extern "C" {

int mouse_init(void) {
    mouse_set_position(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    return 0;
}
void mouse_reset(void) {}
void mouse_set_range_x(unsigned short left, unsigned short right) { range_left = left; range_right = std::min<int>(right, SCREEN_WIDTH - 1); }
void mouse_set_range_y(unsigned short top, unsigned short bottom) { range_top = top; range_bottom = std::min<int>(bottom, SCREEN_HEIGHT - 1); }
void mouse_set_position(int x, int y) {
    mouse_hide();
    if (g_mouse_x != x || g_mouse_y != y) {
        g_mouse_x = clamp(x, range_left, range_right);
        g_mouse_y = clamp(y, range_top, range_bottom);
        warp_wanted = 1;
    }
    mouse_show();
}
/** Hiding counts, but one mouse_show undoes them all (0x35706). */
void mouse_hide(void) { hide_count++; }
void mouse_show(void) { hide_count = 0; }
bool mouse_is_visible(void) { return hide_count == 0; }

ushort mouse_press_info(char buttons, ushort *x, ushort *y, int *time) {
    clock_beat();
    return take_events(presses, last_pressed, buttons, x, y, time);
}
ushort mouse_release_info(char buttons, ushort *x, ushort *y, int *time) { return take_events(releases, last_released, buttons, x, y, time); }

void keyboard_install(void) {}
void keyboard_remove(void) {}
/** While captured, the keypad's keys are held-down flags and not characters. */
void keypad_capture_start(void) {
    std::lock_guard<std::mutex> lock(guard);
    keypad_down = keypad_pressed = 0;
    keypad_capture = true;
}
void keypad_capture_stop(void) {
    std::lock_guard<std::mutex> lock(guard);
    keypad_capture = false;
}
/** Scan codes of the keypad keys that are or have been down since the last call, ended by 0xff; 0 when there is none. */
byte *keypad_held_list(void) {
    std::lock_guard<std::mutex> lock(guard);
    unsigned held = keypad_pressed | keypad_down;
    int count = 0;
    keypad_pressed = 0;
    if (!held) return 0;
    for (int code = KEYPAD_FIRST; code <= KEYPAD_LAST; code++) if (held >> (code - KEYPAD_FIRST) & 1) keypad_list[count++] = (unsigned char)code;
    keypad_list[count] = KEYPAD_LIST_END;
    return keypad_list;
}

/** The BIOS keyboard functions: 0 waits for a key and takes it, 1 tells whether one waits, 2 returns the shift flags. */
uint bios_kbd_access(uint function) {
    if ((function & 0xff) >= 2) return shift_flags;
    for (;;) {
        {
            std::lock_guard<std::mutex> lock(guard);
            if ((function & 0xff) == 1 && !keys.empty()) return 1;
            if ((function & 0xff) == 0 && !keys.empty()) {
                unsigned key = keys.front();
                keys.erase(keys.begin());
                return key;
            }
        }
        clock_delay(NANOSECONDS / 1000);       /* the game asks in its waiting loops: leave the processor to others meanwhile */
        if ((function & 0xff) == 1) return 0;
    }
}
/** Drains the key buffer and returns its last key, waiting for one when it is empty (platform/dos/keyboard_bios.cpp). */
int bios_key_wait(void) {
    int key = bios_kbd_access(0);
    while (bios_kbd_access(1)) key = bios_kbd_access(0);
    return key;
}

}  // extern "C"
#endif
