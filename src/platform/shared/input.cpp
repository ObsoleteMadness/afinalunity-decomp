/** @file input.cpp
 *  @brief Mouse and keyboard with the interface of the DOS drivers: button counts of the mouse driver (INT 33h) and the key buffer of the
 *  BIOS (INT 16h).  The platform puts the events in, on another thread if it has one. */
#include <string.h>
#include "platform/shared/layer.h"
#include "platform/shared/script/recorder.h"
#include "lowlevel.h"
#include "screen_size.h"

extern "C" int g_mouse_x;                       /**< DOS 0x158384 */
extern "C" int g_mouse_y;                       /**< DOS 0x158388 */
extern "C" int g_mouse_buttons;                 /**< bit 0 left, bit 1 right */

enum { BUTTON_COUNT = 2, SHIFT_KEYS = SHIFT_LEFT | SHIFT_RIGHT };
enum { KEYS_WAITING_MAX = 15, SCAN_CODES = 0x54, KEYPAD_FIRST = 0x47, KEYPAD_LAST = 0x53, KEYPAD_LIST_END = 0xff };
/* The keyboard maps of lowlevel.asm: by scan code, the scan code and the character of the key in one word. */
/** Without a shift key. */
static const unsigned short KEYBOARD_MAP_PLAIN[SCAN_CODES] = {
    0x0000, 0x011b, 0x0231, 0x0332, 0x0433, 0x0534, 0x0635, 0x0736, 0x0837, 0x0938, 0x0a39, 0x0b30,
    0x0c2d, 0x0d3d, 0x0e08, 0x0f09, 0x1071, 0x1177, 0x1265, 0x1372, 0x1474, 0x1579, 0x1675, 0x1769,
    0x186f, 0x1970, 0x1a5b, 0x1b5d, 0x1c0d, 0x0000, 0x1e61, 0x1f73, 0x2064, 0x2166, 0x2267, 0x2368,
    0x246a, 0x256b, 0x266c, 0x273b, 0x2827, 0x2960, 0x0000, 0x2b5c, 0x2c7a, 0x2d78, 0x2e63, 0x2f76,
    0x3062, 0x316e, 0x326d, 0x332c, 0x342e, 0x352f, 0x0000, 0x372a, 0x0000, 0x3920, 0x0000, 0x3b00,
    0x3c00, 0x3d00, 0x3e00, 0x3f00, 0x4000, 0x4100, 0x4200, 0x4300, 0x4400, 0x0000, 0x0000, 0x4700,
    0x4800, 0x4900, 0x4a2d, 0x4b00, 0x4c00, 0x4d00, 0x4e00, 0x4f00, 0x5000, 0x5100, 0x5200, 0x5300,
};
/** With a shift key. */
static const unsigned short KEYBOARD_MAP_SHIFT[SCAN_CODES] = {
    0x0000, 0x011b, 0x0221, 0x0340, 0x0423, 0x0524, 0x0625, 0x075e, 0x0826, 0x092a, 0x0a28, 0x0b29,
    0x0c5f, 0x0d2b, 0x0e08, 0x0f00, 0x1051, 0x1157, 0x1245, 0x1352, 0x1454, 0x1559, 0x1655, 0x1749,
    0x184f, 0x1950, 0x1a7b, 0x1b7d, 0x1c0d, 0x0000, 0x1e41, 0x1f53, 0x2044, 0x2146, 0x2247, 0x2348,
    0x244a, 0x254b, 0x264c, 0x273a, 0x2822, 0x297e, 0x0000, 0x2b7c, 0x2c5a, 0x2d58, 0x2e43, 0x2f56,
    0x3042, 0x314e, 0x324d, 0x333c, 0x343e, 0x353f, 0x0000, 0x372a, 0x0000, 0x3920, 0x0000, 0x3b00,
    0x3c00, 0x3d00, 0x3e00, 0x3f00, 0x4000, 0x4100, 0x4200, 0x4300, 0x4400, 0x0000, 0x0000, 0x4737,
    0x4838, 0x4939, 0x4a2d, 0x4b34, 0x4c35, 0x4d36, 0x4e2b, 0x4f31, 0x5032, 0x5133, 0x5230, 0x532e,
};

struct ButtonEvents { int count, x, y, time; };

static ButtonEvents presses[BUTTON_COUNT], releases[BUTTON_COUNT];
static int last_pressed, last_released;
static int range_left, range_top, range_right = SCREEN_WIDTH - 1, range_bottom = SCREEN_HEIGHT - 1;
static volatile int hide_count = 1;
static unsigned keys[KEYS_WAITING_MAX];
static volatile unsigned key_count, shift_flags;
static int keypad_capture;
static unsigned keypad_down, keypad_pressed;
static unsigned char keypad_list[KEYPAD_LAST - KEYPAD_FIRST + 2];

static int clamp(int value, int low, int high) { return value < low ? low : value > high ? high : value; }

static void key_event(int code, int down)
{
    if (keypad_capture && code >= KEYPAD_FIRST && code <= KEYPAD_LAST) {
        unsigned bit = 1u << (code - KEYPAD_FIRST);
        if (down) keypad_down |= bit; else keypad_down &= ~bit;
        keypad_pressed |= keypad_down;
        return;
    }
    if (!down) return;
    unsigned key = shift_flags & SHIFT_KEYS ? KEYBOARD_MAP_SHIFT[code] : KEYBOARD_MAP_PLAIN[code];
    if (key != 0 && key_count < KEYS_WAITING_MAX) keys[key_count++] = key;
}
void input_key(int code, int down)          /* 0x36d3f, the keyboard interrupt */
{
    if (code <= 0 || code >= SCAN_CODES) return;
    input_lock();
    key_event(code, down);
    input_unlock();
}
void input_shift(int flag, int down)
{
    input_lock();
    if (down) shift_flags |= flag; else shift_flags &= ~flag;
    input_unlock();
}
void input_forget_keys(void)
{
    input_lock();
    shift_flags = 0;
    keypad_down = 0;
    input_unlock();
}
void input_mouse_move(int x, int y)
{
    g_mouse_x = clamp(x, range_left, range_right);
    g_mouse_y = clamp(y, range_top, range_bottom);
}
void input_mouse_button(int button, int down, int x, int y)
{
    ButtonEvents *events = down ? &presses[button] : &releases[button];
    int time = g_game_clock;
    input_mouse_move(x, y);
    input_lock();
    events->count++;
    events->x = g_mouse_x;
    events->y = g_mouse_y;
    events->time = time;
    if (down) { last_pressed = button; g_mouse_buttons |= 1 << button; }
    else { last_released = button; g_mouse_buttons &= ~(1 << button); }
    input_unlock();
}

/** Takes the events of the buttons in `mask`; the place and time are those of the last one. */
static ushort take_events(ButtonEvents *events, const int *last, int mask, ushort *x, ushort *y, int *time)
{
    int count = 0, button = mask & 1 ? LEFT_BUTTON : RIGHT_BUTTON, i;
    if ((mask & 3) == 0) return 0;
    input_lock();
    if ((mask & 3) == 3) button = *last;
    for (i = 0; i < BUTTON_COUNT; i++) if (mask >> i & 1) { count += events[i].count; events[i].count = 0; }
    *x = (ushort)events[button].x;
    *y = (ushort)events[button].y;
    *time = events[button].time;
    input_unlock();
    return (ushort)count;
}

extern "C" {

int mouse_init(void) { mouse_set_position(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2); return 0; }
void mouse_reset(void) {}
void mouse_set_range_x(unsigned short left, unsigned short right) { range_left = left; range_right = right < SCREEN_WIDTH ? right : SCREEN_WIDTH - 1; }
void mouse_set_range_y(unsigned short top, unsigned short bottom) { range_top = top; range_bottom = bottom < SCREEN_HEIGHT ? bottom : SCREEN_HEIGHT - 1; }
void mouse_set_position(int x, int y)
{
    mouse_hide();
    if (g_mouse_x != x || g_mouse_y != y) {
        input_mouse_move(x, y);
        host_move_mouse(g_mouse_x, g_mouse_y);
    }
    mouse_show();
}
/** Hiding counts, but one mouse_show undoes them all (0x35706). */
void mouse_hide(void) { input_lock(); hide_count++; input_unlock(); }
void mouse_show(void) { input_lock(); hide_count = 0; input_unlock(); }
bool mouse_is_visible(void) { return hide_count == 0; }

ushort mouse_press_info(char buttons, ushort *x, ushort *y, int *time)
{
    clock_beat();
    ushort count = take_events(presses, &last_pressed, buttons, x, y, time);
    /* the game asks for both buttons only to forget what was pressed */
    if (count && (buttons & 3) != 3) recorder_button(buttons & 1 ? LEFT_BUTTON : RIGHT_BUTTON, 1, *x, *y);
    return count;
}
ushort mouse_release_info(char buttons, ushort *x, ushort *y, int *time)
{
    clock_look();
    ushort count = take_events(releases, &last_released, buttons, x, y, time);
    if (count && (buttons & 3) != 3) recorder_button(buttons & 1 ? LEFT_BUTTON : RIGHT_BUTTON, 0, *x, *y);
    return count;
}

void keyboard_install(void) {}
void keyboard_remove(void) {}
/** While captured, the keypad's keys are held-down flags and not characters. */
void keypad_capture_start(void)
{
    input_lock();
    keypad_down = keypad_pressed = 0;
    keypad_capture = 1;
    input_unlock();
}
void keypad_capture_stop(void) { input_lock(); keypad_capture = 0; input_unlock(); }
/** Scan codes of the keypad keys that are or have been down since the last call, ended by 0xff; 0 when there is none. */
byte *keypad_held_list(void)
{
    unsigned held;
    int count = 0, code;
    clock_look();
    input_lock();
    held = keypad_pressed | keypad_down;
    keypad_pressed = 0;
    input_unlock();
    if (!held) return 0;
    for (code = KEYPAD_FIRST; code <= KEYPAD_LAST; code++) if (held >> (code - KEYPAD_FIRST) & 1) keypad_list[count++] = (unsigned char)code;
    keypad_list[count] = KEYPAD_LIST_END;
    return keypad_list;
}

/** Takes the oldest key; 0 when none waits. */
static unsigned take_key(void)
{
    unsigned key = 0;
    input_lock();
    if (key_count) {
        key = keys[0];
        memmove(keys, keys + 1, --key_count * sizeof keys[0]);
    }
    input_unlock();
    return key;
}

/** The BIOS keyboard functions: 0 waits for a key and takes it, 1 tells whether one waits, 2 returns the shift flags. */
uint bios_kbd_access(uint function)
{
    unsigned key;
    clock_look();
    if ((function & 0xff) >= 2) return shift_flags;
    if ((function & 0xff) == 1) {
        if (key_count) return 1;
        clock_wait(1);              /* the game asks in its waiting loops: leave the processor to others meanwhile */
        return 0;
    }
    while ((key = take_key()) == 0) clock_wait(1);
    recorder_key(key);
    return key;
}
/** Drains the key buffer and returns its last key, waiting for one when it is empty (platform/dos/keyboard_bios.cpp). */
int bios_key_wait(void)
{
    int key = bios_kbd_access(0);
    while (bios_kbd_access(1)) key = bios_kbd_access(0);
    return key;
}
int trek_getch(void) { return bios_key_wait() & 0xff; }

}
