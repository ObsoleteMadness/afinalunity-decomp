/** @file script_input.cpp
 *  @brief What a script (platform/shared/modern/script.h) gets from SDL: input as events, and the commands `shot`, `mclick`, `mshot` and `crash`. */
#include "sdl_platform.h"
#include "crash.h"
#include "screen_size.h"
#include "platform/shared/modern/script.h"

namespace {

void save_picture(const std::string &file, const unsigned *picture, int width, int height) {
    SDL_Surface *surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_XRGB8888, (void *)picture, width * (int)sizeof *picture);
    if (!surface || !SDL_SaveBMP(surface, file.c_str())) fprintf(stderr, "script: %s: %s\n", file.c_str(), SDL_GetError());
    SDL_DestroySurface(surface);
}

}  // namespace

void script_mouse(int x, int y) {
    SDL_Event event = {};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.x = (float)x;
    event.motion.y = (float)y;
    input_event(event);
}
void script_button(int button, bool down, int x, int y) {
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = button == LEFT_BUTTON ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT;
    event.button.down = down;
    event.button.x = (float)x;
    event.button.y = (float)y;
    input_event(event);
}
void script_key(const char *name, bool down) {
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = SDL_GetScancodeFromName(name);
    if (event.key.scancode == SDL_SCANCODE_UNKNOWN) fprintf(stderr, "script: no key %s\n", name);
    input_event(event);
}
void script_sleep(int milliseconds) { SDL_Delay(milliseconds); }

ScriptAnswer script_platform_command(const std::string &name, const std::string &text, int x, int y) {
    if (name == "shot") {
        static unsigned picture[SCREEN_WIDTH * SCREEN_HEIGHT];
        video_picture(picture);
        save_picture(text, picture, SCREEN_WIDTH, SCREEN_HEIGHT);
    } else if (name == "mclick") {
        if (!script_press([&](bool down) { mono_mouse(0, down, x, y); mono_mouse(SDL_BUTTON_LEFT, down, x, y); })) return SCRIPT_BUSY;
    } else if (name == "mshot") {
        int width, height;
        const unsigned *mono = mono_picture(&width, &height);
        save_picture(text, mono, width, height);
    } else if (name == "crash") {
        if (!crash_request(text.c_str())) fprintf(stderr, "script: no crash %s\n", text.c_str());
    } else {
        return SCRIPT_UNKNOWN;
    }
    return SCRIPT_DONE;
}
