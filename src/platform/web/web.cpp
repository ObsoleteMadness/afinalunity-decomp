/** @file web.cpp
 *  @brief The SDL program (platform/sdl/program.h) in a browser: its files, how it ends, and no crash reports (the browser's console has them).
 *
 *  The page (index.html) copies the player's game into the browser's private file system before it starts the program.  Only a thread
 *  may wait for that file system, so the game's thread opens it and reads the command line, and main() only shows the window. */
#define SDL_MAIN_HANDLED
#include "platform/sdl/sdl_platform.h"
#include "platform/sdl/program.h"
#include "platform/sdl/crash.h"
#include <SDL3/SDL_main.h>

const SDL_WindowFlags SYSTEM_WINDOW_FLAGS = SDL_WINDOW_FILL_DOCUMENT;

static int argument_count;
static char **argument_list;
static bool (*show_frame)(void);

void system_show_error(const char *what, const char *why) {
    MAIN_THREAD_EM_ASM({ Module.gameError(UTF8ToString($0), UTF8ToString($1)); }, what, why);
}

/** Makes the browser's private file system (OPFS) the directory /opfs, and finds the game in it. */
void system_prepare_game(void) {
    backend_t files = wasmfs_create_opfs_backend();
    if (!files || wasmfs_create_directory("/opfs", 0777, files) != 0) system_show_error("The browser's file system cannot be opened", "It may be a private window.");
    int code = program_read_options(argument_count, argument_list);
    if (code < 0) code = program_find_game();
    if (code >= 0) crt_exit(code);
}

/** The browser calls for each picture.  When the game is over the page shows its last words. */
static void browser_frame(void) {
    if (show_frame()) return;
    emscripten_cancel_main_loop();
    std::string text = crt_error_text();
    fflush(0);
    EM_ASM({ Module.gameEnded($0, UTF8ToString($1)); }, crt_exit_code(), text.c_str());
}
/** Does not return: main() goes no further. */
void system_run_frames(bool (*frame)(void)) {
    show_frame = frame;
    emscripten_set_main_loop(browser_frame, 0, 1);
}

int main(int argc, char **argv) {
    argument_count = argc;
    argument_list = argv;
    SDL_SetMainReady();
    program_set_main_thread();
    return program_run();
}

/* ---- crash.h ---- */
void crash_install(const char *, const std::string &, bool) {}
void crash_enter_thread(void) {}
void crash_show_fatal_error(int, const char *) {}
int crash_show_report(const char *) { return 2; }
bool crash_request(const char *) { return false; }
void crash_if_requested(void) {}
