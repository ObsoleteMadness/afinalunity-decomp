/** @file web.cpp
 *  @brief The game in a browser: its files, how it ends, and no crash reports (the browser's console has them).
 *
 *  The page (web/index.html) copies the player's game into the browser's private file system before it starts the program.  Only a thread
 *  may wait for that file system, so the game's thread opens it and reads the command line, and main() only shows the window. */
#if defined(PLATFORM_SDL) && defined(__EMSCRIPTEN__)
#include "sdl_platform.h"
#include "crash.h"
#include "web.h"

int crt_exit_code(void);
std::string crt_error_text(void);

void web_open_files(void) {
    backend_t files = wasmfs_create_opfs_backend();
    if (!files || wasmfs_create_directory("/opfs", 0777, files) != 0) web_show_error("The browser's file system cannot be opened", "It may be a private window.");
}

void web_show_error(const char *what, const char *why) {
    MAIN_THREAD_EM_ASM({ Module.gameError(UTF8ToString($0), UTF8ToString($1)); }, what, why);
}
void web_game_ended(void) {
    std::string text = crt_error_text();
    fflush(0);
    EM_ASM({ Module.gameEnded($0, UTF8ToString($1)); }, crt_exit_code(), text.c_str());
}

/* ---- crash.h ---- */
void crash_install(const char *, const std::string &, bool) {}
void crash_enter_thread(void) {}
void crash_show_fatal_error(int, const char *) {}
int crash_show_report(const char *) { return 2; }
bool crash_request(const char *) { return false; }
void crash_if_requested(void) {}
#endif
