/** @file script.h
 *  @brief Playing the game from a script, for tests: `--script FILE`.  Each line is one command:
 *    speed N                              N times as fast as normal (--speed)
 *    wait MILLISECONDS | move X Y | click X Y | rclick X Y | key NAME | hold NAME | release NAME | shot FILE.bmp | quit |
 *    mclick COLUMN ROW | mshot FILE.bmp   the same on the debug monitor (--show-mono)
 *    crash KIND [show]                    the game's thread fails at its next picture (crash.h): a test of the crash report
 *    replay TIMES                         after a lost game the last `save` is loaded and the script goes on behind it, TIMES times for each save
 *    follow                               goes on with the lines that are added to the file later; a command that fails ends only the lines so far
 *    and the commands of player.h, which play the game.  One that fails ends the program with SCRIPT_FAILED.
 *  X and Y are pixels of the game's 640 x 480 screen, NAME is SDL's name of a key ("Escape", "A", "Left Shift").  The window stays hidden. */
#ifndef TREK_MODERN_SCRIPT_H
#define TREK_MODERN_SCRIPT_H

enum { SCRIPT_FAILED = 3 };

bool script_load(const char *file);
bool script_running(void);
/** Runs the commands that are due; the game's thread calls it 60 times a second of the game's time. */
void script_step(void);
/** Presses on the first call and lets go some frames later; returns true when done. */
bool script_press(const std::function<void(bool)> &send);

/* ---- from the platform ---- */
/** The input of a script, as if it came from the window. */
void script_mouse(int x, int y);
/** @param button  LEFT_BUTTON or RIGHT_BUTTON (platform/shared/layer.h) */
void script_button(int button, bool down, int x, int y);
void script_key(const char *name, bool down);
/** Waits for the computer's time, not the game's. */
void script_sleep(int milliseconds);
/** The commands that need the platform, such as `shot`. */
enum ScriptAnswer : int { SCRIPT_UNKNOWN, SCRIPT_BUSY, SCRIPT_DONE };
ScriptAnswer script_platform_command(const std::string &name, const std::string &text, int x, int y);

#endif
