/** @file fatal.h
 *  @brief How the game stops on an error it cannot go on from. */
#ifndef TREK_FATAL_H
#define TREK_FATAL_H

#include "exit_codes.h"

/** Prints the message and where it happened on the monochrome debug monitor, then leaves the game showing the message.  A macro in
 *  the original too: every use has the file name and line number of its own source line.  More than one statement: use it in braces. */
#ifdef PLATFORM_DOS
#define FATAL_ERROR(message, file, line)                                      \
    mono_print("%s\n", message);                                              \
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", file, line);           \
    sttng_fatal_error(EXIT_MESSAGE, message, config_error_exit_code())
#else   /* no debug monitor */
#define FATAL_ERROR(message, file, line) sttng_fatal_error(EXIT_MESSAGE, message, config_error_exit_code())
#endif

#endif
