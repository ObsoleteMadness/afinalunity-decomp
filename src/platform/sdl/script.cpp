/** @file script.cpp
 *  @brief Playing the game from a script (script.h). */
#if defined(PLATFORM_SDL) || defined(PLATFORM_SCUMMVM)
#include "sdl_platform.h"
#include "script.h"
#include "player.h"
#include "crash.h"
#include "screen_size.h"
#if defined(PLATFORM_SCUMMVM)
#include "platform/scummvm/trek_game.h"
#endif

namespace {

enum { CLICK_FRAMES = 6 };          /**< how long a button or key stays down */

struct Command { std::string name, text; int x, y; };
std::vector<Command> commands;
size_t position;
bool loaded;
uint64_t resume_at;
int held_frames;
bool begun, follows;
/** `replay N`: after a lost game, or a step without the wanted result, the last `save` is loaded and the script goes on behind it. */
int replays, replays_left;
size_t saved_at;                    /**< the command after the last `save` */
std::string saved_slot;
bool reloading, settling, stuck;
FILE *source;

#if defined(PLATFORM_SDL)
void send_button(int button, bool down, int x, int y) {
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = (Uint8)button;
    event.button.down = down;
    event.button.x = (float)x;
    event.button.y = (float)y;
    input_event(event);
}
void send_key(const std::string &name, bool down) {
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = SDL_GetScancodeFromName(name.c_str());
    if (event.key.scancode == SDL_SCANCODE_UNKNOWN) fprintf(stderr, "script: no key %s\n", name.c_str());
    input_event(event);
}
void save_picture(const std::string &file, const unsigned *picture, int width, int height) {
    SDL_Surface *surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_XRGB8888, (void *)picture, width * (int)sizeof *picture);
    if (!surface || !SDL_SaveBMP(surface, file.c_str())) fprintf(stderr, "script: %s: %s\n", file.c_str(), SDL_GetError());
    SDL_DestroySurface(surface);
}
#else
enum { SDL_BUTTON_LEFT = 0, SDL_BUTTON_RIGHT = 1 };
void send_button(int button, bool down, int x, int y) { input_mouse_button(button, down, x, y); }
void send_key(const std::string &name, bool down) { if (!trek_key(name.c_str(), down)) fprintf(stderr, "script: no key %s\n", name.c_str()); }
#endif

/** Presses on the first call and lets go some frames later; returns true when done. */
template <class Send> bool press(Send send) {
    if (held_frames == 0) send(true);
    if (++held_frames <= CLICK_FRAMES) return false;
    send(false);
    held_frames = 0;
    return true;
}

/** Reads the commands that the file has now. */
void read_commands(void) {
    char line[512];
    while (fgets(line, sizeof line, source)) {
        Command command = {"", "", 0, 0};
        char name[32];
        int used = 0;
        if (sscanf(line, "%31s %n", name, &used) != 1 || name[0] == '#') continue;
        command.name = name;
        command.text = line + used;
        while (!command.text.empty() && isspace((unsigned char)command.text.back())) command.text.pop_back();
        sscanf(command.text.c_str(), "%d %d", &command.x, &command.y);
        commands.push_back(command);
    }
    clearerr(source);
}

/** `follow`: the end of the script is not its end: whoever writes the file goes on, and the game stands still until then. */
void wait_for_more(void) {
    enum { LOOK_MS = 50 };
    fflush(stdout);
#if defined(PLATFORM_SCUMMVM)
    while (position == commands.size()) { delay(LOOK_MS); read_commands(); }
#else
    clock_hold();
    while (position == commands.size()) {
        SDL_Delay(LOOK_MS);
        read_commands();
    }
    clock_release();
#endif
}

/** Loads the last saved game after a lost one.  Returns true while it is at it. */
bool replay_lost_game(void) {
    if (!reloading) {
        if (replays_left <= 0 || saved_slot.empty() || !(stuck || player_lost())) return false;
        replays_left--;
        reloading = true;
        held_frames = 0;
        resume_at = 0;
        printf("-- %s: again from slot %s\n", stuck ? "that went wrong" : "the game is lost", saved_slot.c_str());
        if (stuck && player_in_battle()) player_abandon_battle();
        stuck = false;
        player_begin();
    }
    PlayerResult result = settling ? player_command("settle", "") : player_command("load", saved_slot);
    if (result == PLAYER_BUSY) return true;
    if (!settling && result == PLAYER_DONE) {
        /* the room has to be ready before the script goes on */
        settling = true;
        player_restore_wishes();
        player_begin();
        return true;
    }
    reloading = settling = begun = false;
    if (result == PLAYER_DONE) position = saved_at;
    else replays_left = 0;          /* the command that waits now will report it */
    return false;
}

}  // namespace

void script_mouse(int x, int y) {
#if defined(PLATFORM_SDL)
    SDL_Event event = {};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.x = (float)x;
    event.motion.y = (float)y;
    input_event(event);
#else
    input_mouse_move(x, y);
#endif
}
void script_button(bool down, int x, int y) { send_button(SDL_BUTTON_LEFT, down, x, y); }
void script_key(const char *name, bool down) { send_key(name, down); }

bool script_load(const char *file) {
    source = fopen(file, "r");
    if (!source) return false;
    read_commands();
    return loaded = true;
}
bool script_running(void) { return loaded; }

void script_step(void) {
    if (!loaded || player_busy() || replay_lost_game()) return;
    while (position < commands.size()) {
        const Command command = commands[position];
        if (command.name == "wait") {
            uint64_t now = clock_ns() / 1000000;
            if (resume_at == 0) resume_at = now + command.x;
            if (now < resume_at) return;
            resume_at = 0;
        } else if (command.name == "click" || command.name == "rclick") {
            int button = command.name == "click" ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT;
            if (!press([&](bool down) { send_button(button, down, command.x, command.y); })) return;
        } else if (command.name == "key") {
            if (!press([&](bool down) { send_key(command.text, down); })) return;
        } else if (command.name == "hold") {
            send_key(command.text, true);
        } else if (command.name == "release") {
            send_key(command.text, false);
        } else if (command.name == "speed") {
            clock_set_speed(command.x);
        } else if (command.name == "move") {
            script_mouse(command.x, command.y);
#if defined(PLATFORM_SCUMMVM)
        } else if (command.name == "shot") {
            host_save_picture(command.text.c_str());
#else
        } else if (command.name == "shot") {
            static unsigned picture[SCREEN_WIDTH * SCREEN_HEIGHT];
            video_picture(picture);
            save_picture(command.text, picture, SCREEN_WIDTH, SCREEN_HEIGHT);
        } else if (command.name == "mclick") {
            if (!press([&](bool down) { mono_mouse(0, down, command.x, command.y); mono_mouse(SDL_BUTTON_LEFT, down, command.x, command.y); })) return;
        } else if (command.name == "mshot") {
            int mono_width, mono_height;
            const unsigned *mono = mono_picture(&mono_width, &mono_height);
            save_picture(command.text, mono, mono_width, mono_height);
        } else if (command.name == "crash") {
            if (!crash_request(command.text.c_str())) fprintf(stderr, "script: no crash %s\n", command.text.c_str());
#endif
        } else if (command.name == "quit") {
            fflush(stdout);
#if defined(PLATFORM_SCUMMVM)
            crt_exit(0);
#else
            video_stop();
#endif
        } else if (command.name == "replay") {
            replays = replays_left = command.x;
        } else if (command.name == "follow") {
            follows = true;
        } else {
            if (!begun) player_begin();
            begun = true;
            PlayerResult result = player_command(command.name, command.text);
            if (result == PLAYER_BUSY) return;
            begun = false;
            if (result == PLAYER_UNKNOWN) fprintf(stderr, "script: unknown command %s\n", command.name.c_str());
            if (result == PLAYER_FAILED) {
                printf("FAILED: %s %s: %s\n", command.name.c_str(), command.text.c_str(), player_problem());
                player_print_state();
                fflush(stdout);
                if (replays_left > 0 && !saved_slot.empty()) { stuck = true; return; }
                if (!follows) { crt_exit(SCRIPT_FAILED); return; }
                position = commands.size() - 1;         /* what was to come after it makes no sense now */
            } else if (command.name == "save") {
                saved_at = position + 1;
                player_keep_wishes();
                saved_slot = command.text;
                replays_left = replays;
            }
        }
        position++;
        if (follows && position == commands.size()) wait_for_more();
    }
}
#endif
