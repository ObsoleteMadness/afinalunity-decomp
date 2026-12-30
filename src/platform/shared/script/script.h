/** @file script.h
 *  @brief Playing the game from a script, for tests: `--script FILE`.  Each line is one command:
 *    speed N                              N times as fast as normal (--speed); not in the MS-DOS version
 *    wait MILLISECONDS | move X Y | click X Y | rclick X Y | key NAME | hold NAME | release NAME | shot FILE.bmp | quit |
 *    mclick COLUMN ROW | mshot FILE.bmp   the same on the debug monitor (--show-mono)
 *    crash KIND [show]                    the game's thread fails at its next picture (crash.h): a test of the crash report
 *    replay TIMES                         after a lost game the last `save` is loaded and the script goes on behind it, TIMES times for each save
 *    watch DIR [MS]                       writes the pictures, one every MS milliseconds of the game (250), and all sounds to files in DIR (watch.cpp); SDL only
 *    follow                               goes on with the lines that are added to the file later; a command that fails ends only the lines so far
 *    and the commands of player.h, which play the game.  One that fails ends the program with SCRIPT_FAILED.
 *  X and Y are pixels of the game's 640 x 480 screen, NAME is SDL's name of a key ("Escape", "A", "Left Shift").  The window stays hidden.
 *
 *  The files of this directory are the same for every platform, MS-DOS included: C++ of 1994, without the C++ library (text.h). */
#ifndef TREK_SCRIPT_H
#define TREK_SCRIPT_H

enum { SCRIPT_FAILED = 3 };

int script_load(const char *file);
int script_running(void);
/** There are commands left; behind the last one a person can play on. */
int script_playing(void);
/** For `watch`: the number of the command that runs now and its text, then what player_describe says; separated by tabs. */
void script_describe(char *out, int size);
/** Runs the commands that are due; the game's thread calls it 60 times a second of the game's time. */
void script_step(void);
/** A click or a key of several frames, for the commands `click` and `key` and those of the platform: call it at each step until it says SCRIPT_LET_GO. */
enum { SCRIPT_HOLD, SCRIPT_PRESS, SCRIPT_LET_GO };
int script_press(void);
/** Writes to the standard output, or to the file of `script_print_to`. */
void script_print(const char *format, ...);
void script_flush(void);
/** Returns 0 when the file cannot be made. */
int script_print_to(const char *file);
/** The file of the recorder (recorder.h).  Here, because the game's files open theirs with the paths of MS-DOS.  Returns 0 when it cannot be made. */
int script_record_to(const char *file);
/** Writes the text at a place of the file, and `blank` empty lines over what is left of an older one behind it. */
void script_record(long place, const char *text, int length, int blank);
/** The PC's scan code of a key by SDL's name (keys.cpp), or 0, with a message. */
int script_scan_code(const char *name);

/* ---- from the platform ---- */
/** The time that the game lives in. */
unsigned script_milliseconds(void);
/** The input of a script, as if it came from the window. */
void script_mouse(int x, int y);
/** @param button  LEFT_BUTTON or RIGHT_BUTTON (platform/shared/layer.h) */
void script_button(int button, int down, int x, int y);
void script_key(const char *name, int down);
/** Waits for the computer's time, not the game's. */
void script_sleep(int milliseconds);
/** The game's time stands still from here to the next call with 0. */
void script_hold_time(int hold);
void script_set_speed(int times);
/** Makes the game's random numbers repeatable. */
void script_seed(int seed);
/** Ends the program. */
void script_quit(int code);
/** The commands that need the platform, such as `shot`. */
enum { SCRIPT_UNKNOWN, SCRIPT_BUSY, SCRIPT_DONE };
int script_platform_command(const char *name, const char *text, int x, int y);

#endif
