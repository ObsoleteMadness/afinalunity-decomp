/** @file platform.h
 *  @brief Build selector: exactly one of PLATFORM_DOS, PLATFORM_MAC, PLATFORM_SDL, PLATFORM_WIN or PLATFORM_SCUMMVM is defined by the build.
 *
 *  Shared code includes only this header for anything the host provides.  Where DOS and Mac differ the code is
 *  wrapped in `#if defined(PLATFORM_DOS)` / `#elif defined(PLATFORM_MAC)` / `#elif defined(PLATFORM_SDL)`; the
 *  functions of the host layer live in platform/<host>/, and in platform/shared/ what all hosts but MS-DOS have in common. */
#ifndef STTNG_PLATFORM_H
#define STTNG_PLATFORM_H
#if defined(PLATFORM_DOS) + defined(PLATFORM_MAC) + defined(PLATFORM_SDL) + defined(PLATFORM_WIN) + defined(PLATFORM_SCUMMVM) != 1
#error "define exactly one of PLATFORM_DOS, PLATFORM_MAC, PLATFORM_SDL, PLATFORM_WIN, PLATFORM_SCUMMVM"
#endif

/** The bugs of 1995 (docs/engine/original-bugs.md) are fixed in every version but one: dos-original, which is to be the original program
 *  byte for byte.  dos-modern is the same MS-DOS code with TREK_MODERN defined (tools/build_trek_dos.py). */
#if !defined(PLATFORM_DOS) || defined(TREK_MODERN)
#define FIX_1995_BUGS
#endif
#include "types.h"

/** Seconds in units of the game clock, which counts 0x123 a second. */
#define SECONDS(n) ((n) * 0x123)

/** How far a time of the game clock is from now, before or after.  A distance that is too great means that the clock was set. */
#define CLOCK_DISTANCE(time) \
    ((int)(time - g_game_clock) > 0 ? (int)(time - g_game_clock) : -(int)(time - g_game_clock))

/** Tells `watch` (platform/sdl/watch.cpp) that a sound or a film starts; nothing on the other platforms. */
#if defined(PLATFORM_SDL)
void watch_sound(const char *name, int volume);
void watch_film(const char *name);
#define WATCH_SOUND(name, volume) watch_sound(name, volume)
#define WATCH_FILM(name) watch_film(name)
#else
#define WATCH_SOUND(name, volume)
#define WATCH_FILM(name)
#endif

#endif /* STTNG_PLATFORM_H */
