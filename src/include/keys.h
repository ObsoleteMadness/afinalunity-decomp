/** @file keys.h
 *  @brief Key codes and control characters. */
#ifndef TREK_KEYS_H
#define TREK_KEYS_H

/** BIOS key codes (scan code in the high byte, no character). */
enum KeyCode {
    KEY_NONE = 0, KEY_ESC = 0x100, KEY_1 = 0x200, KEY_2 = 0x300, KEY_3 = 0x400, KEY_4 = 0x500, KEY_5 = 0x600, KEY_6 = 0x700, KEY_7 = 0x800,
    KEY_8 = 0x900, KEY_9 = 0xa00, KEY_0 = 0xb00, KEY_TAB = 0xf00, KEY_W = 0x1100, KEY_T = 0x1400, KEY_ENTER = 0x1c00,
    KEY_S = 0x1f00, KEY_D = 0x2000, KEY_F = 0x2100, KEY_C = 0x2e00, KEY_F1 = 0x3b00, KEY_UP = 0x4800, KEY_DOWN = 0x5000
};

enum { CHAR_BACKSPACE = 8, CHAR_ENTER = 0xd, CHAR_ESC = 0x1b };

#endif
