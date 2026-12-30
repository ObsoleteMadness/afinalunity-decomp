/** @file program.h
 *  @brief The SDL program (main.cpp, video.cpp), and what differs between a desktop computer (desktop.cpp) and a browser (platform/web).
 *  Each of the two has the program's `main`. */
#ifndef TREK_SDL_PROGRAM_H
#define TREK_SDL_PROGRAM_H

extern std::string program_save_directory;      /**< of the command line, or empty */

/** Tells the player what is wrong; returns the program's exit code. */
int program_fail(const char *what, const char *why);
/** Reads the command line; the program's exit code, or -1 to go on. */
int program_read_options(int argc, char **argv);
/** A script plays without a window (no --show). */
bool program_hidden(void);
/** Finds the player's copy of the game and writes the options of a first start; the program's exit code, or -1 to go on. */
int program_find_game(void);
/** Opens the window and plays the game on a thread of its own; the exit code if it cannot be started. */
int program_run(void);
/** The calling thread is the one that ends the program. */
void program_set_main_thread(void);

/* ---- from desktop.cpp or platform/web/web.cpp ---- */
extern const SDL_WindowFlags SYSTEM_WINDOW_FLAGS;
void system_show_error(const char *what, const char *why);
/** On the game's thread, before the game starts. */
void system_prepare_game(void);
/** Calls `frame` for each picture until it returns false. */
void system_run_frames(bool (*frame)(void));

#endif
