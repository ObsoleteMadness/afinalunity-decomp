/** @file script.cpp
 *  @brief Playing the game from a script (script.h).
 *  @cflags -5s -ot -s */
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "types.h"
#include "text.h"
#include "script.h"
#include "player.h"
#include "recorder.h"
#include "../layer.h"
#include "../version.h"

enum { CLICK_FRAMES = 6 };          /**< how long a button or key stays down */

struct Command { Text name, text; int x, y; };
static List<Command> commands;
static int position;
static int loaded;
static int waiting;                 /**< a `wait` has begun, at ... */
static unsigned waits_since;
static int held_frames;
static int begun, follows;
/** `replay N`: after a lost game, or a step without the wanted result, the last `save` is loaded and the script goes on behind it.  When N times
 *  did not help, the game was saved too late (a ship without torpedoes): then the save before it is loaded, as a player would do. */
enum { MOST_RETURNS = 5 };
struct Save { Text slot; int next; };       /**< `next`: the command after it */
static List<Save> saves;
static int replays, replays_left, returns;
static int reloading, settling, stuck;
static FILE *source, *output, *recording;
static Text output_name;
static int unwritten;               /**< something was printed since the last flush */
static int printed;                 /**< something was printed since script_step looked */

void script_print(const char *format, ...) {
    va_list values;
    va_start(values, format);
    vfprintf(output ? output : stdout, format, values);
    va_end(values);
    unwritten = printed = 1;
}
/** A file is closed and opened again: DOSBox shows the computer around it no text before that. */
void script_flush(void) {
    if (!unwritten) return;
    unwritten = 0;
    if (output) output = freopen(output_name.c_str(), "a", output);
    else fflush(stdout);
}
int script_print_to(const char *file) {
    output_name = file;
    return (output = fopen(file, "w")) != 0;
}

int script_record_to(const char *file) { return (recording = fopen(file, "wb")) != 0; }
void script_record(long place, const char *text, int length, int blank) {
    fseek(recording, place, SEEK_SET);
    fwrite(text, 1, length, recording);
    while (blank-- > 0) fputc('\n', recording);
    fflush(recording);
}

/** Reads the commands that the file has now. */
static void read_commands(void) {
    char line[512];
    while (fgets(line, sizeof line, source)) {
        Command command;
        char name[32];
        int used = 0, length = (int)strlen(line);
        while (length > 0 && isspace((unsigned char)line[length - 1])) line[--length] = 0;
        if (sscanf(line, "%31s%n", name, &used) != 1 || name[0] == '#') continue;
        while (isspace((unsigned char)line[used])) used++;
        command.name = name;
        command.text = line + used;
        command.x = command.y = 0;
        sscanf(line + used, "%d %d", &command.x, &command.y);
        commands.push_back(command);
    }
    clearerr(source);
}

/** `follow`: the end of the script is not its end: whoever writes the file goes on, and the game stands still until then. */
static void wait_for_more(void) {
    enum { LOOK_MS = 50 };
    script_flush();
    script_hold_time(1);
    while (position == commands.size()) {
        script_sleep(LOOK_MS);
        read_commands();
    }
    script_hold_time(0);
}

static int can_replay(void) { return replays > 0 && !saves.empty() && (replays_left > 0 || (saves.size() > 1 && returns < MOST_RETURNS)); }

/** Loads the last saved game after a lost one.  Returns 1 while it is at it. */
static int replay_lost_game(void) {
    if (!reloading) {
        if (!can_replay() || !(stuck || player_lost())) return 0;
        if (replays_left <= 0) {
            saves.cut(saves.size() - 1);
            replays_left = replays;
            returns++;
        }
        replays_left--;
        reloading = 1;
        held_frames = 0;
        waiting = 0;
        script_print("-- %s: again from slot %s\n", stuck ? "that went wrong" : "the game is lost", saves.back().slot.c_str());
        if (stuck && player_in_battle()) player_abandon_battle();
        stuck = 0;
        player_begin();
    }
    PlayerResult result = settling ? player_command("settle", "") : player_command("load", saves.back().slot);
    if (result == PLAYER_BUSY) return 1;
    if (!settling && result == PLAYER_DONE) {
        /* the room has to be ready before the script goes on */
        settling = 1;
        player_restore_wishes(atoi(saves.back().slot.c_str()));
        player_begin();
        return 1;
    }
    reloading = settling = begun = 0;
    if (result == PLAYER_DONE) position = saves.back().next;
    else replays = 0;          /* the command that waits now will report it */
    return 0;
}

int script_press(void) {
    int first = held_frames == 0;
    if (++held_frames <= CLICK_FRAMES) return first ? SCRIPT_PRESS : SCRIPT_HOLD;
    held_frames = 0;
    return SCRIPT_LET_GO;
}

int script_load(const char *file) {
    source = fopen(file, "r");
    if (!source) return 0;
    read_commands();
    script_print("A Final Unity %s plays %s\n", trek_version, file);
    return loaded = 1;
}
int script_running(void) { return loaded; }
int script_playing(void) { return loaded && position < commands.size(); }

void script_describe(char *out, int size) {
    if (position < commands.size()) sprintf(out, "%d\t%.30s %.200s\t", position, commands[position].name.c_str(), commands[position].text.c_str());
    else sprintf(out, "%d\t\t", position);
    player_describe(out + strlen(out), size - (int)strlen(out));
}

/** A command of player.h.  Returns 1 when the script can go on. */
static int play(const Command &command) {
    if (!begun) player_begin();
    begun = 1;
    PlayerResult result = player_command(command.name, command.text);
    if (result == PLAYER_BUSY) return 0;
    begun = 0;
    if (result == PLAYER_UNKNOWN) script_print("script: unknown command %s\n", command.name.c_str());
    if (result == PLAYER_FAILED) {
        script_print("FAILED: %s %s: %s\n", command.name.c_str(), command.text.c_str(), player_problem());
        player_print_state();
        script_flush();
        if (can_replay()) { stuck = 1; return 0; }
        if (!follows) { script_quit(SCRIPT_FAILED); return 0; }
        position = commands.size() - 1;         /* what was to come after it makes no sense now */
    } else if (command.name.is("save")) {
        Save save;
        for (int i = saves.size() - 1; i >= 0; i--) if (saves[i].slot.is(command.text.c_str())) saves.erase(i, 1);       /* its file is gone */
        save.slot = command.text;
        save.next = position + 1;
        saves.push_back(save);
        player_keep_wishes(atoi(command.text.c_str()));
        replays_left = replays;
    }
    return 1;
}

/** Runs one command, or a part of it.  Returns 1 when the script can go on. */
static int run_command(const Command &command) {
    const Text &name = command.name;
    if (name.is("wait")) {
        unsigned now = script_milliseconds();
        if (!waiting) { waiting = 1; waits_since = now; }
        if (now - waits_since < (unsigned)command.x) return 0;
        waiting = 0;
    } else if (name.is("click") || name.is("rclick") || name.is("key")) {
        int what = script_press();
        if (what == SCRIPT_HOLD) return 0;
        if (name.is("key")) script_key(command.text.c_str(), what == SCRIPT_PRESS);
        else script_button(name.is("click") ? LEFT_BUTTON : RIGHT_BUTTON, what == SCRIPT_PRESS, command.x, command.y);
        return what == SCRIPT_LET_GO;
    } else if (name.is("hold")) {
        script_key(command.text.c_str(), 1);
    } else if (name.is("release")) {
        script_key(command.text.c_str(), 0);
    } else if (name.is("speed")) {
        script_set_speed(command.x);
    } else if (name.is("move")) {
        script_mouse(command.x, command.y);
    } else if (name.is("quit")) {
        script_flush();
        script_quit(0);
    } else if (name.is("replay")) {
        replays = replays_left = command.x;
    } else if (name.is("follow")) {
        follows = 1;
    } else {
        int answer = script_platform_command(name.c_str(), command.text.c_str(), command.x, command.y);
        return answer == SCRIPT_UNKNOWN ? play(command) : answer == SCRIPT_DONE;
    }
    return 1;
}

/** The commands have their own limits, but player_busy comes before them: a game in which nothing is said and no command ends for hours ends the script. */
static void look_for_standstill(void) {
    enum { STANDSTILL_MS = 12000 * 1000 };      /* twice the longest journey */
    static unsigned since;
    static int last = -1;
    unsigned now = script_milliseconds();
    if (printed || position != last) { printed = 0; last = position; since = now; return; }
    if (now - since < (unsigned)STANDSTILL_MS) return;
    script_print("FAILED: nothing happens any more%s%s\n", position < commands.size() ? " at " : "", position < commands.size() ? commands[position].name.c_str() : "");
    player_print_state();
    script_flush();
    script_quit(SCRIPT_FAILED);
}

void script_step(void) {
    recorder_step();
    if (!loaded) return;
    if (script_playing() || player_plays()) look_for_standstill();      /* else a person plays on */
    if (player_busy() || replay_lost_game()) return;
    while (position < commands.size()) {
        const Command command = commands[position];
        if (!run_command(command)) return;
        position++;
        if (follows && position == commands.size()) wait_for_more();
    }
}
