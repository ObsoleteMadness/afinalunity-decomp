/** @file clock.h
 *  @brief The clock of platform/shared/layer.h with the numbers of today's compilers, for files that wait and measure. */
#ifndef TREK_MODERN_CLOCK_H
#define TREK_MODERN_CLOCK_H
#include "platform/shared/layer.h"

/** The time that the game lives in, in nanoseconds. */
uint64_t clock_ns(void);
/** The time stands still from here to `clock_release`; only for the game's thread. */
void clock_hold(void);
void clock_release(void);

#endif
