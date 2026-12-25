/** @file script.cpp
 *  @brief Playing the game from a script (script.h). */
#if defined(PLATFORM_SDL)
#include "sdl_platform.h"
#include "script.h"
#include "crash.h"
#include "screen_size.h"

namespace {

enum { CLICK_FRAMES = 6 };          /**< how long a button or key stays down */

struct Command { std::string name, text; int x, y; };
std::vector<Command> commands;
size_t position;
bool loaded;
uint64_t resume_at;
int held_frames;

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

/** Presses on the first call and lets go some frames later; returns true when done. */
template <class Send> bool press(Send send) {
    if (held_frames == 0) send(true);
    if (++held_frames <= CLICK_FRAMES) return false;
    send(false);
    held_frames = 0;
    return true;
}

}  // namespace

bool script_load(const char *file) {
    FILE *stream = fopen(file, "r");
    char line[512];
    if (!stream) return false;
    while (fgets(line, sizeof line, stream)) {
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
    fclose(stream);
    return loaded = true;
}
bool script_running(void) { return loaded; }

void script_step(void) {
    while (position < commands.size()) {
        const Command &command = commands[position];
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
            SDL_Event event = {};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.x = (float)command.x;
            event.motion.y = (float)command.y;
            input_event(event);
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
        } else if (command.name == "quit") {
            video_stop();
        } else {
            fprintf(stderr, "script: unknown command %s\n", command.name.c_str());
        }
        position++;
    }
}
#endif
