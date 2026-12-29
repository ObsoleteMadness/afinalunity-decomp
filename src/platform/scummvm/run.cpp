/** @file run.cpp
 *  @brief Starts and ends the game inside ScummVM, and what the files of platform/shared need besides (trek_game.h).
 *
 *  There is one thread, as in the Windows builds (platform/shared/one_thread): the game runs in the engine's `run`, and host.h's functions read ScummVM's events. */
#include <setjmp.h>
#include <stdlib.h>
#include <unistd.h>
#include "platform/scummvm/trek_game.h"
#include "platform/shared/cd.h"
#include "platform/shared/modern/clock.h"
#include "platform/shared/modern/files.h"
#include "platform/shared/script/script.h"
#include "platform/shared/script/recorder.h"
#include "mono.h"

unsigned char g_mono_page[MONO_PAGE_BYTES + MONO_ROW_BYTES];

/** The game's `main` (main/shiploop.cpp; compat.h names it so). */
extern void trek_main(int argc, int argv);

namespace {

jmp_buf leave;
std::string error;

}  // namespace

/** Goes back to the engine. */
void platform_leave(int) { longjmp(leave, 1); }
void trek_quit(void) { crt_exit(0); }
const char *trek_error(void) { return error.c_str(); }

int trek_run(const char *saves, int speed, const char *script, const char *record) {
    files_set_directories(saves, "");
    files_write_first_options();
    if (speed > 1) clock_set_speed(speed);
    if (script && !script_load(script)) { error = std::string(script) + " cannot be read"; return 1; }
    if (record && !recorder_open(record)) { error = std::string(record) + " cannot be written"; return 1; }
    if (setjmp(leave) == 0) trek_main(0, 0);
    error = crt_error_text();
    if (script && crt_exit_code() != 0) {      /* no message box, in which nobody presses the button */
        script_print("%s\n", error.c_str());
        fflush(stdout);
        _exit(crt_exit_code());
    }
    fflush(stdout);
    return crt_exit_code();
}

/** The engine's archives have the CD's files, those of an image as well. */
int image_open(const char *) { return 0; }

/* ---- the script ---- */
void host_beat(void) { script_step(); }
void script_mouse(int x, int y) { input_mouse_move(x, y); }
void script_button(int button, int down, int x, int y) { input_mouse_button(button, down, x, y); }
void script_key(const char *name, int down) {
    enum { SCAN_LEFT_SHIFT = 0x2a };
    int code = script_scan_code(name);
    if (code == SCAN_LEFT_SHIFT) input_shift(SHIFT_LEFT, down);
    else input_key(code, down);
}
/** Keeps the window alive.  The game's time goes on. */
void script_sleep(int milliseconds) { clock_wait(milliseconds); }
void clock_hold(void) {}
void clock_release(void) {}
int script_platform_command(const char *name, const char *text, int, int) {
    if (strcmp(name, "shot") != 0) return SCRIPT_UNKNOWN;
    host_save_picture(text);
    return SCRIPT_DONE;
}

uint64_t clock_ns(void) { return (uint64_t)(clock_time() * 1000000); }

extern "C" {
void delay(unsigned milliseconds) { clock_wait(milliseconds); }
/** The PC's ports: no monochrome card answers. */
int crt_inp(int) { return 0xff; }
int crt_outp(int, int value) { return value; }
}
