/** @file script.cpp
 *  @brief Playing the game from a script (script.h). */
#include "platform/shared/modern/clock.h"
#include "script.h"
#include "player.h"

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
    clock_hold();
    while (position == commands.size()) {
        script_sleep(LOOK_MS);
        read_commands();
    }
    clock_release();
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

bool script_press(const std::function<void(bool)> &send) {
    if (held_frames == 0) send(true);
    if (++held_frames <= CLICK_FRAMES) return false;
    send(false);
    held_frames = 0;
    return true;
}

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
            int button = command.name == "click" ? LEFT_BUTTON : RIGHT_BUTTON;
            if (!script_press([&](bool down) { script_button(button, down, command.x, command.y); })) return;
        } else if (command.name == "key") {
            if (!script_press([&](bool down) { script_key(command.text.c_str(), down); })) return;
        } else if (command.name == "hold") {
            script_key(command.text.c_str(), true);
        } else if (command.name == "release") {
            script_key(command.text.c_str(), false);
        } else if (command.name == "speed") {
            clock_set_speed(command.x);
        } else if (command.name == "move") {
            script_mouse(command.x, command.y);
        } else if (command.name == "quit") {
            fflush(stdout);
            crt_exit(0);
        } else if (command.name == "replay") {
            replays = replays_left = command.x;
        } else if (command.name == "follow") {
            follows = true;
        } else if (ScriptAnswer answer = script_platform_command(command.name, command.text, command.x, command.y)) {
            if (answer == SCRIPT_BUSY) return;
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
