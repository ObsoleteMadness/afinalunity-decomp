/** @file script.cpp
 *  @brief What a script (platform/shared/script/script.h) needs of the Windows builds: host.cpp starts it with --script. */
#include <stdlib.h>
#include <string.h>
#include "platform/shared/one_thread/host.h"
#include "platform/shared/script/script.h"

/** The scan code of the left Shift key, which is no key of its own for the game. */
enum { SCAN_LEFT_SHIFT = 0x2a };

unsigned script_milliseconds(void) { return (unsigned)clock_time(); }
void script_mouse(int x, int y) { input_mouse_move(x, y); }
void script_button(int button, int down, int x, int y) { input_mouse_button(button, down, x, y); }
void script_key(const char *name, int down)
{
    int code = script_scan_code(name);
    if (code == SCAN_LEFT_SHIFT) input_shift(SHIFT_LEFT, down);
    else input_key(code, down);
}
/** Keeps the window alive.  The game's time goes on. */
void script_sleep(int milliseconds) { clock_wait(milliseconds); }
void script_hold_time(int) {}
void script_set_speed(int times) { clock_set_speed(times); }
void script_seed(int seed) { srand(seed); }
void script_quit(int code) { exit(code); }
int script_platform_command(const char *name, const char *text, int, int)
{
    if (strcmp(name, "shot") != 0) return SCRIPT_UNKNOWN;
    if (!host_save_picture(text)) script_print("script: %s cannot be written\n", text);
    return SCRIPT_DONE;
}
