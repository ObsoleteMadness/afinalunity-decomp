/** @file test_platform.h
 *  @brief The platform of the tests (test_platform.cpp). */
#ifndef TREK_TESTS_PLATFORM_H
#define TREK_TESTS_PLATFORM_H
#include "digest.h"

/** Starts what the readers need: options, sttng.zip, sound, fonts, cursors, the script machine.  @param work is written to. */
void game_start(const std::string &game, const std::string &work);
/** The archive alone, for the tests with files of their own. */
void archive_open(const std::string &game, const std::string &work);
/** Plays a movie; its first @p frames pictures and the sound until then go into the digests. */
int movie_digest(const char *name, int frames, Digest *pictures, Digest *sound);
/** Loads a sound effect or a voice and plays it to its end. */
void sound_digest(char *name, Digest *sound);

#endif
