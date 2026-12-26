/** @file keys.cpp
 *  @brief The PC's scan codes of SDL's names of keys, for the platforms that have no SDL 3.
 *  @cflags -5s -ot -s */
#include <ctype.h>
#include "types.h"
#include "text.h"
#include "script.h"

struct KeyName { const char *name; int scan_code; };
static const KeyName KEY_NAMES[] = {
    {"Escape", 0x01}, {"Backspace", 0x0e}, {"Tab", 0x0f}, {"Return", 0x1c}, {"Left Shift", 0x2a}, {"Space", 0x39}, {"Up", 0x48}, {"Down", 0x50}, {"Left", 0x4b},
    {"Right", 0x4d}, {"Keypad 7", 0x47}, {"Keypad 8", 0x48}, {"Keypad 9", 0x49}, {"Keypad 4", 0x4b}, {"Keypad 5", 0x4c}, {"Keypad 6", 0x4d},
    {"Keypad 1", 0x4f}, {"Keypad 2", 0x50}, {"Keypad 3", 0x51}, {"Keypad 0", 0x52}, {"Keypad -", 0x4a}, {"Keypad +", 0x4e}, {"Keypad .", 0x53}};
static const char *const KEY_ROWS[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
static const int KEY_ROW_SCAN_CODES[] = {0x02, 0x10, 0x1e, 0x2c};
enum { SCAN_F1 = 0x3b };

int script_scan_code(const char *name) {
    int i;
    for (i = 0; i < (int)(sizeof KEY_NAMES / sizeof KEY_NAMES[0]); i++) if (strcmp(KEY_NAMES[i].name, name) == 0) return KEY_NAMES[i].scan_code;
    if (name[0] == 'F' && name[1] >= '1' && name[1] <= '9' && !name[2]) return SCAN_F1 + name[1] - '1';
    for (i = 0; i < 4 && name[0] && !name[1]; i++) {
        const char *at = strchr(KEY_ROWS[i], toupper((unsigned char)name[0]));
        if (at) return KEY_ROW_SCAN_CODES[i] + (int)(at - KEY_ROWS[i]);
    }
    script_print("script: no key %s\n", name);
    return 0;
}
