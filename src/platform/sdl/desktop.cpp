/** @file desktop.cpp
 *  @brief The SDL program on Windows, Linux and macOS (program.h). */
#define SDL_MAIN_HANDLED
#include "sdl_platform.h"
#include "program.h"
#include "crash.h"
#include "platform/shared/script/script.h"
#include <SDL3/SDL_main.h>

const SDL_WindowFlags SYSTEM_WINDOW_FLAGS = 0;

void system_show_error(const char *what, const char *why) {
    if (!script_running()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, what, why, 0);
}
void system_prepare_game(void) {}
void system_run_frames(bool (*frame)(void)) {
    uint64_t next = SDL_GetTicksNS();
    while (frame()) {
        next += NANOSECONDS / WINDOW_FRAMES_PER_SECOND;
        uint64_t now = SDL_GetTicksNS();
        if (next > now) SDL_DelayPrecise(next - now); else next = now;
    }
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--crash-report") == 0) return crash_show_report(argv[2]);
    SDL_SetMainReady();
    int code = program_read_options(argc, argv);
    if (code >= 0) return code;
    if (program_save_directory.empty()) {
        char *path = SDL_GetPrefPath("", "A Final Unity");
        program_save_directory = path ? path : ".";
        SDL_free(path);
    }
    SDL_CreateDirectory(program_save_directory.c_str());
    crash_install(argv[0], program_save_directory, script_running());
    program_set_main_thread();
    code = program_find_game();
    return code >= 0 ? code : program_run();
}
