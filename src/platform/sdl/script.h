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
#ifndef TREK_SDL_SCRIPT_H
#define TREK_SDL_SCRIPT_H

enum { SCRIPT_FAILED = 3 };

bool script_load(const char *file);
bool script_running(void);
/** Runs the commands that are due; the game's thread calls it 60 times a second of the game's time (`clock_beat`). */
void script_step(void);
/** The input of a script, for player.cpp. */
void script_mouse(int x, int y);
void script_button(bool down, int x, int y);
void script_key(const char *name, bool down);

#endif
