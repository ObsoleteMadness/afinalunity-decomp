/** @file crash.h
 *  @brief Crash reports: what went wrong, where, and what the game was doing. */
#ifndef TREK_SDL_CRASH_H
#define TREK_SDL_CRASH_H

/** Catches access violations, stack overflows, uncaught exceptions and the like of the whole program.  The report goes to a file
 *  crash-DATE-TIME.txt in @p directory, to the standard error output and, unless @p quiet, into a message box.
 *  @param program  argv[0] */
void crash_install(const char *program, const std::string &directory, bool quiet);
/** Every thread that runs the game's code calls it at its start: it gives the handler room of its own after a stack overflow. */
void crash_enter_thread(void);
/** The game ends itself with an error code: shows what it printed. */
void crash_show_fatal_error(int code, const char *text);
/** Shows the report @p file in a message box (`--crash-report FILE`: how the systems without Windows show it, in a new process). */
int crash_show_report(const char *file);

/** For tests (script command `crash KIND`): the game's thread fails at its next picture.
 *  KIND: read, write, call, divide, stack, abort, throw, fatal.  With " show" behind it the message box opens.
 *  Returns false for another word. */
bool crash_request(const char *kind);
void crash_if_requested(void);

#endif
