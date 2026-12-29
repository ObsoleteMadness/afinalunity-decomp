/** @file recorder.h
 *  @brief Writes a script from what somebody plays (`--record FILE`, docs/playthrough.md): the opposite of player.cpp.
 *
 *  The platform's mouse and keyboard tell it what the game takes from them, just before the game acts on it.  The recorder looks at the game's
 *  windows and things to know what the click means, and writes the command of player.h for it.  What came of it goes behind the command: the
 *  condition to wait for, and as comments what was said and which things changed.  It is no copy of every move of the mouse. */
#ifndef TREK_SCRIPT_RECORDER_H
#define TREK_SCRIPT_RECORDER_H

/** Begins; returns 0 when the file cannot be made. */
int recorder_open(const char *file);
/** The game takes a press or a release of a button. */
void recorder_button(int button, int down, int x, int y);
/** The game takes a key.  @param key  as the BIOS gives it: the character is the low byte */
void recorder_key(unsigned key);
/** Looks at what has happened; script_step calls it. */
void recorder_step(void);

#endif
