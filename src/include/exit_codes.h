/** @file exit_codes.h
 *  @brief What the program returns to DOS when it stops with a message (sttng_fatal_error). */
#ifndef EXIT_CODES_H
#define EXIT_CODES_H

#define EXIT_MESSAGE 0                   /**< the text says it all */
#define EXIT_INTERNAL_ERROR 1
#define EXIT_SOUND_ERROR 4
#define EXIT_MOVIE_ERROR 5
#define EXIT_OUT_OF_MEMORY 6
#define EXIT_PRINT_OVERFLOW 7            /**< a debug line longer than its buffer */

#endif
