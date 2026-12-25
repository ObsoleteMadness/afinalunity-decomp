/** @file main.cpp
 *  @brief The program of the SDL build: finds the player's copy of the game, opens the window and starts the game on its own thread. */
#if defined(PLATFORM_SDL)
#define SDL_MAIN_HANDLED
#include "sdl_platform.h"
#include "script.h"
#include "crash.h"
#include <SDL3/SDL_main.h>

/** The game's `main` (main/shiploop.cpp; compat.h names it so). */
extern void trek_main(int argc, int argv);
void crt_set_main_thread(void);
int crt_exit_code(void);
std::string crt_error_text(void);
extern "C" void crt_exit(int code);
extern "C" FILE *crt_fopen(const char *path, const char *mode);
extern "C" int crt_stat(const char *path, void *info);

namespace {

const char USAGE[] =
    "Star Trek: The Next Generation - A Final Unity\n"
    "  trek [GAME DIRECTORY] [--save DIRECTORY] [--script FILE] [--speed N] [--show-mono]\n"
    "The game directory is the CD or a copy of it (sttng.zip and the *.fvf movies); without one, the current directory\n"
    "or the one that the program is in.\n"
    "Options and saved games are kept in the --save directory, and so are crash reports.\n"
    "--speed 10 runs the game ten times as fast (up to 1000, or as fast as the computer can), without sound.\n"
    "--show-mono shows the developers' monochrome debug monitor in a second window; a click in it opens its menu.\n";

/** The options of a first start.  The paths are DOS paths (files.cpp). */
const char OPTIONS[] =
    "; Star Trek: The Next Generation, IBM Version.\n"
    "Audio=SB16\nPort=0x220\nIRQ=0x7\nDMA=0x5\nVideo=HI16\nSound=ON\nMusic=ON\nVoices=ON\nMovies=ON\nAdvice=0x0\nVolMusic=0x7fff\n"
    "VolSound=0x7fff\nDialogs=OFF\nScale=ON\nDPixel=ON\nPath=C:\\STTNG\\\nCD=D:\\\nUniVESA=OFF\n";

int SDLCALL game_thread(void *) {
    crash_enter_thread();
    trek_main(0, 0);
    crt_exit(0);
    return 0;
}

/** The directory that the program lies in; on macOS the one that its .app lies in. */
std::string program_directory(void) {
    const char *base = SDL_GetBasePath();
    std::string path = base ? base : ".";
    size_t app = path.rfind(".app/Contents/");
    if (app == std::string::npos) return path;
    size_t slash = path.rfind('/', app);
    return path.substr(0, slash == std::string::npos ? 0 : slash + 1);
}

int fail(const char *what, const char *why) {
    fprintf(stderr, "%s: %s\n", what, why);
    if (!script_running()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, what, why, 0);
    return 1;
}

}  // namespace

int main(int argc, char **argv) {
    enum { GAME_STACK_BYTES = 8 << 20 };
    std::string game, save;
    if (argc == 3 && strcmp(argv[1], "--crash-report") == 0) return crash_show_report(argv[2]);
    for (int i = 1; i < argc; i++) {
        std::string option = argv[i];
        if (option == "--save" && i + 1 < argc) save = argv[++i];
        else if (option == "--script" && i + 1 < argc) { if (!script_load(argv[++i])) return fail(argv[i], "cannot be read"); }
        else if (option == "--speed" && i + 1 < argc) clock_set_speed(atoi(argv[++i]));
        else if (option == "--show-mono") mono_enable();
        else if (option[0] == '-') { fputs(USAGE, stderr); return 2; }
        else game = option;
    }
    SDL_SetMainReady();
    if (save.empty()) {
        char *path = SDL_GetPrefPath("", "A Final Unity");
        save = path ? path : ".";
        SDL_free(path);
    }
    SDL_CreateDirectory(save.c_str());
    crash_install(argv[0], save, script_running());
    files_set_directories(save, game.empty() ? "." : game);
    crt_set_main_thread();
    if (game.empty() && crt_stat("D:\\sttng.zip", 0) < 0) files_set_directories(save, program_directory());
    if (crt_stat("D:\\sttng.zip", 0) < 0) return fail("sttng.zip was not found", "Put the program into your copy of the game's CD, or start it with the directory of the CD.");
    if (crt_stat("sttng.ini", 0) < 0)
        if (FILE *file = crt_fopen("sttng.ini", "w")) { fputs(OPTIONS, file); fclose(file); }
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) return fail("SDL", SDL_GetError());
    SDL_InitSubSystem(SDL_INIT_AUDIO);      /* without it the game plays in silence (audio.cpp) */
    if (const char *error = video_open()) return fail("The window cannot be opened", error);
    SDL_PropertiesID thread = SDL_CreateProperties();
    SDL_SetPointerProperty(thread, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)game_thread);
    SDL_SetStringProperty(thread, SDL_PROP_THREAD_CREATE_NAME_STRING, "game");
    SDL_SetNumberProperty(thread, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, GAME_STACK_BYTES);
    if (!SDL_CreateThreadWithProperties(thread)) return fail("The game cannot be started", SDL_GetError());
    video_run();
    timer_stop_thread();
    if (std::string error = crt_error_text(); !error.empty()) crash_show_fatal_error(crt_exit_code(), error.c_str());
    fflush(0);
    _exit(crt_exit_code());         /* the game's thread is still in the middle of something: no destructors */
}
#endif
