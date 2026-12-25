/** @file run.cpp
 *  @brief Starts and ends the game inside ScummVM, and what the files of platform/shared need besides (trek_game.h).
 *
 *  There is one thread, as in the Windows builds (platform/shared/one_thread): the game runs in the engine's `run`, and host.h's functions read ScummVM's events. */
#include <setjmp.h>
#include "platform/scummvm/trek_game.h"
#include "platform/shared/cd.h"
#include "platform/shared/modern/clock.h"
#include "platform/shared/modern/files.h"
#include "platform/shared/modern/script.h"
#include "mono.h"

unsigned char g_mono_page[MONO_PAGE_BYTES + MONO_ROW_BYTES];

/** The game's `main` (main/shiploop.cpp; compat.h names it so). */
extern void trek_main(int argc, int argv);

namespace {

struct KeyName { const char *name; int scan_code; };
const KeyName KEY_NAMES[] = {
    {"Escape", 0x01}, {"Backspace", 0x0e}, {"Tab", 0x0f}, {"Return", 0x1c}, {"Space", 0x39}, {"Up", 0x48}, {"Down", 0x50}, {"Left", 0x4b},
    {"Right", 0x4d}, {"Keypad 7", 0x47}, {"Keypad 8", 0x48}, {"Keypad 9", 0x49}, {"Keypad 4", 0x4b}, {"Keypad 5", 0x4c}, {"Keypad 6", 0x4d},
    {"Keypad 1", 0x4f}, {"Keypad 2", 0x50}, {"Keypad 3", 0x51}, {"Keypad 0", 0x52}, {"Keypad -", 0x4a}, {"Keypad +", 0x4e}, {"Keypad .", 0x53}};
const char KEY_ROWS[][11] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
const int KEY_ROW_SCAN_CODES[] = {0x02, 0x10, 0x1e, 0x2c};
enum { SCAN_F1 = 0x3b };

jmp_buf leave;
std::string error;

}  // namespace

/** Goes back to the engine. */
void platform_leave(int) { longjmp(leave, 1); }
void trek_quit(void) { crt_exit(0); }
const char *trek_error(void) { return error.c_str(); }

int trek_run(const char *saves, int speed, const char *script) {
    files_set_directories(saves, "");
    files_write_first_options();
    if (speed > 1) clock_set_speed(speed);
    if (script && !script_load(script)) { error = std::string(script) + " cannot be read"; return 1; }
    if (setjmp(leave) == 0) trek_main(0, 0);
    fflush(stdout);
    error = crt_error_text();
    return crt_exit_code();
}

static int key_by_name(const char *name, int down) {
    if (strcmp(name, "Left Shift") == 0) { input_shift(SHIFT_LEFT, down); return 1; }
    for (const KeyName &key : KEY_NAMES) if (strcmp(key.name, name) == 0) { input_key(key.scan_code, down); return 1; }
    if (name[0] == 'F' && name[1] >= '1' && name[1] <= '9' && !name[2]) { input_key(SCAN_F1 + name[1] - '1', down); return 1; }
    for (int row = 0; row < 4 && name[0] && !name[1]; row++)
        if (const char *at = strchr(KEY_ROWS[row], toupper((unsigned char)name[0]))) { input_key(KEY_ROW_SCAN_CODES[row] + (int)(at - KEY_ROWS[row]), down); return 1; }
    return 0;
}

/** The engine's archives have the CD's files, those of an image as well. */
int image_open(const char *) { return 0; }

/* ---- the script ---- */
void host_beat(void) { script_step(); }
void script_mouse(int x, int y) { input_mouse_move(x, y); }
void script_button(int button, bool down, int x, int y) { input_mouse_button(button, down, x, y); }
void script_key(const char *name, bool down) { if (!key_by_name(name, down)) fprintf(stderr, "script: no key %s\n", name); }
/** Keeps the window alive.  The game's time goes on. */
void script_sleep(int milliseconds) { clock_wait(milliseconds); }
void clock_hold(void) {}
void clock_release(void) {}
ScriptAnswer script_platform_command(const std::string &name, const std::string &text, int, int) {
    if (name != "shot") return SCRIPT_UNKNOWN;
    host_save_picture(text.c_str());
    return SCRIPT_DONE;
}

uint64_t clock_ns(void) { return (uint64_t)(clock_time() * 1000000); }

extern "C" {
void delay(unsigned milliseconds) { clock_wait(milliseconds); }
/** The PC's ports: no monochrome card answers. */
int crt_inp(int) { return 0xff; }
int crt_outp(int, int value) { return value; }
}
