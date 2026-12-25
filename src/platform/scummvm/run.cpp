/** @file run.cpp
 *  @brief Starts and ends the game inside ScummVM, and what the files of platform/sdl and platform/win need besides (trek_game.h).
 *
 *  There is one thread, as in the Windows builds: the game runs in the engine's `run`, and host.h's functions read ScummVM's events. */
#if defined(PLATFORM_SCUMMVM)
#include <setjmp.h>
#include "platform/sdl/sdl_platform.h"
#include "platform/scummvm/trek_game.h"
#include "platform/sdl/script.h"
#include "platform/sdl/crash.h"
#include "mono.h"

unsigned char g_mono_page[MONO_PAGE_BYTES + MONO_ROW_BYTES];

/** The game's `main` (main/shiploop.cpp; compat.h names it so). */
extern void trek_main(int argc, int argv);
int crt_exit_code(void);
std::string crt_error_text(void);
extern "C" void crt_exit(int code);
extern "C" FILE *crt_fopen(const char *path, const char *mode);
extern "C" int crt_stat(const char *path, void *info);

namespace {

/** The options of a first start.  The paths are DOS paths (platform/sdl/files.cpp). */
const char OPTIONS[] =
    "; Star Trek: The Next Generation, IBM Version.\n"
    "Audio=SB16\nPort=0x220\nIRQ=0x7\nDMA=0x5\nVideo=HI16\nSound=ON\nMusic=ON\nVoices=ON\nMovies=ON\nAdvice=0x0\nVolMusic=0x7fff\n"
    "VolSound=0x7fff\nDialogs=OFF\nScale=ON\nDPixel=ON\nPath=C:\\STTNG\\\nCD=D:\\\nUniVESA=OFF\n";

struct KeyName { const char *name; int scan_code; };
const KeyName KEY_NAMES[] = {
    {"Escape", 0x01}, {"Backspace", 0x0e}, {"Tab", 0x0f}, {"Return", 0x1c}, {"Space", 0x39}, {"Up", 0x48}, {"Down", 0x50}, {"Left", 0x4b},
    {"Right", 0x4d}, {"Keypad 7", 0x47}, {"Keypad 8", 0x48}, {"Keypad 9", 0x49}, {"Keypad 4", 0x4b}, {"Keypad 5", 0x4c}, {"Keypad 6", 0x4d},
    {"Keypad 1", 0x4f}, {"Keypad 2", 0x50}, {"Keypad 3", 0x51}, {"Keypad 0", 0x52}, {"Keypad -", 0x4a}, {"Keypad +", 0x4e}, {"Keypad .", 0x53}};
const char KEY_ROWS[][11] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
const int KEY_ROW_SCAN_CODES[] = {0x02, 0x10, 0x1e, 0x2c};
enum { SHIFT_LEFT = 2, SCAN_F1 = 0x3b };

jmp_buf leave;
std::string error;

}  // namespace

void trek_leave(void) { longjmp(leave, 1); }
void trek_quit(void) { crt_exit(0); }
const char *trek_error(void) { return error.c_str(); }

int trek_run(const char *game, const char *saves, int speed, const char *script) {
    files_set_directories(saves, game);
    if (crt_stat("sttng.ini", 0) < 0)
        if (FILE *file = crt_fopen("sttng.ini", "w")) { fputs(OPTIONS, file); fclose(file); }
    if (speed > 1) clock_set_speed(speed);
    if (script && !script_load(script)) { error = std::string(script) + " cannot be read"; return 1; }
    if (setjmp(leave) == 0) trek_main(0, 0);
    fflush(stdout);
    error = crt_error_text();
    return crt_exit_code();
}

int trek_key(const char *name, int down) {
    if (strcmp(name, "Left Shift") == 0) { input_shift(SHIFT_LEFT, down); return 1; }
    for (const KeyName &key : KEY_NAMES) if (strcmp(key.name, name) == 0) { input_key(key.scan_code, down); return 1; }
    if (name[0] == 'F' && name[1] >= '1' && name[1] <= '9' && !name[2]) { input_key(SCAN_F1 + name[1] - '1', down); return 1; }
    for (int row = 0; row < 4 && name[0] && !name[1]; row++)
        if (const char *at = strchr(KEY_ROWS[row], toupper((unsigned char)name[0]))) { input_key(KEY_ROW_SCAN_CODES[row] + (int)(at - KEY_ROWS[row]), down); return 1; }
    return 0;
}

uint64_t clock_ns(void) { return (uint64_t)(clock_time() * 1000000); }

extern "C" {
/** The PC's ports: no monochrome card answers. */
int crt_inp(int) { return 0xff; }
int crt_outp(int, int value) { return value; }
}
#endif
