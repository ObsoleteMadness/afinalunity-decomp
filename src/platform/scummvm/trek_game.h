/** @file trek_game.h
 *  @brief The game as a library for the ScummVM engine (platform/scummvm/engine): how the engine starts it, and what it needs besides host.h.
 *
 *  The library is compiled with the game's own memory layout, and the engine with ScummVM's: only plain types go between them. */
#ifndef TREK_SCUMMVM_GAME_H
#define TREK_SCUMMVM_GAME_H
#include "platform/win/host.h"

/** Plays the game until it ends; the exit code.  Only once in a program: the game's variables are not set back to their first values.
 *  @param game    the directory of the player's copy of the CD
 *  @param saves   the directory for the options and the saved games
 *  @param speed   1, or how many times as fast
 *  @param script  a script of tools/playthrough, or 0 */
int trek_run(const char *game, const char *saves, int speed, const char *script);
/** Ends the game from inside one of the host's functions; does not return. */
void trek_quit(void);
/** What the game printed about its error; "" when it ended without one. */
const char *trek_error(void);
/** A key by its name ("Escape", "A", "Keypad 4"); 0 for one that the game does not know. */
int trek_key(const char *name, int down);

/* ---- from the engine ---- */
/** Writes the picture that the player sees as a BMP file. */
void host_save_picture(const char *file);

#endif
