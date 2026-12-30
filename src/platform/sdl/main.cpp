/** @file main.cpp
 *  @brief The SDL program: finds the player's copy of the game, opens the window and starts the game on its own thread (program.h). */
#include "sdl_platform.h"
#include "program.h"
#include "crash.h"
#include "platform/shared/script/script.h"
#include "platform/shared/script/recorder.h"
#include "platform/shared/version.h"

/** The game's `main` (main/shiploop.cpp; compat.h names it so). */
extern void trek_main(int argc, int argv);

namespace {

const char USAGE[] =
    "Star Trek: The Next Generation - A Final Unity\n"
    "  trek [GAME DIRECTORY or CD IMAGE.iso] [--save DIRECTORY] [--script FILE [--show]] [--record FILE] [--speed N] [--show-mono] [--version]\n"
    "The game directory is the CD or a copy of it (sttng.zip and the *.fvf movies), or holds an image of it (*.iso); without one, the current directory\n"
    "or the one that the program is in.\n"
    "Options and saved games are kept in the --save directory, and so are crash reports.\n"
    "--speed 10 runs the game ten times as fast (up to 1000, or as fast as the computer can), without sound.\n"
    "--script FILE plays the game from a file (docs/playthrough.md).\n"
    "--show plays the script in a window; the mouse and the keyboard are the player's again behind its last command.\n"
    "--record FILE writes such a file from what you play.\n"
    "--show-mono shows the developers' monochrome debug monitor in a second window; a click in it opens its menu.\n";

std::string game;                           /**< the directory of the command line */
SDL_ThreadID main_thread;
bool script_shown;                          /**< --show */

/** The directory that the program lies in; on macOS the one that its .app lies in. */
std::string program_directory(void) {
    const char *base = SDL_GetBasePath();
    std::string path = base ? base : ".";
    size_t app = path.rfind(".app/Contents/");
    if (app == std::string::npos) return path;
    size_t slash = path.rfind('/', app);
    return path.substr(0, slash == std::string::npos ? 0 : slash + 1);
}

int SDLCALL game_thread(void *) {
    crash_enter_thread();
    system_prepare_game();
    trek_main(0, 0);
    crt_exit(0);
    return 0;
}

}  // namespace

std::string program_save_directory;

bool program_hidden(void) { return script_running() && !script_shown; }

int program_fail(const char *what, const char *why) {
    fprintf(stderr, "%s: %s\n", what, why);
    system_show_error(what, why);
    return 1;
}

int program_read_options(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        std::string option = argv[i];
        if (option == "--save" && i + 1 < argc) program_save_directory = argv[++i];
        else if (option == "--script" && i + 1 < argc) { if (!script_load(argv[++i])) return program_fail(argv[i], "cannot be read"); }
        else if (option == "--show") script_shown = true;
        else if (option == "--record" && i + 1 < argc) { if (!recorder_open(argv[++i])) return program_fail(argv[i], "cannot be written"); }
        else if (option == "--speed" && i + 1 < argc) clock_set_speed(atoi(argv[++i]));
        else if (option == "--show-mono") mono_enable();
        else if (option == "--version") { printf("A Final Unity %s\n", trek_version); return 0; }
        else if (option[0] == '-') { fputs(USAGE, stderr); return 2; }
        else game = option;
    }
    return -1;
}

int program_find_game(void) {
    files_set_directories(program_save_directory, game.empty() ? "." : game);
    if (game.empty() && crt_stat("D:\\sttng.zip", 0) < 0) files_set_directories(program_save_directory, program_directory());
    if (crt_stat("D:\\sttng.zip", 0) < 0) return program_fail("sttng.zip was not found", "Put the program into your copy of the game's CD, or start it with the directory of the CD or with an image of it (.iso).");
    files_write_first_options();
    return -1;
}

void program_set_main_thread(void) { main_thread = SDL_GetCurrentThreadID(); }

/** The game's thread stops here, and the main thread closes the window. */
void platform_leave(int code) {
    if (SDL_GetCurrentThreadID() == main_thread) exit(code);
    video_stop();
    for (;;) SDL_Delay(1000);
}

int program_run(void) {
    enum { GAME_STACK_BYTES = 8 << 20 };
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) return program_fail("SDL", SDL_GetError());
    SDL_InitSubSystem(SDL_INIT_AUDIO);      /* without it the game plays in silence (audio.cpp) */
    if (const char *error = video_open()) return program_fail("The window cannot be opened", error);
    SDL_PropertiesID thread = SDL_CreateProperties();
    SDL_SetPointerProperty(thread, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)game_thread);
    SDL_SetStringProperty(thread, SDL_PROP_THREAD_CREATE_NAME_STRING, "game");
    SDL_SetNumberProperty(thread, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, GAME_STACK_BYTES);
    if (!SDL_CreateThreadWithProperties(thread)) return program_fail("The game cannot be started", SDL_GetError());
    video_run();
    timer_stop_thread();
    if (std::string error = crt_error_text(); !error.empty()) crash_show_fatal_error(crt_exit_code(), error.c_str());
    fflush(0);
    _exit(crt_exit_code());         /* the game's thread is still in the middle of something: no destructors */
}
