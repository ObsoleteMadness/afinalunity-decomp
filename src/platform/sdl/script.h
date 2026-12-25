/** @file script.h
 *  @brief Playing the game from a script, for tests: `--script FILE`.  Each line is one command:
 *    speed N                              N times as fast as normal (--speed)
 *    wait MILLISECONDS | move X Y | click X Y | rclick X Y | key NAME | hold NAME | release NAME | shot FILE.bmp | quit |
 *    mclick COLUMN ROW | mshot FILE.bmp   the same on the debug monitor (--show-mono)
 *    crash KIND [show]                    the game's thread fails at its next picture (crash.h): a test of the crash report
 *  X and Y are pixels of the game's 640 x 480 screen, NAME is SDL's name of a key ("Escape", "A", "Left Shift").  The window stays hidden. */
#ifndef TREK_SDL_SCRIPT_H
#define TREK_SDL_SCRIPT_H

bool script_load(const char *file);
bool script_running(void);
/** Runs the commands that are due; the game's thread calls it 60 times a second of the game's time (`clock_beat`). */
void script_step(void);

#endif
