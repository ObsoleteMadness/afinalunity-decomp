/** @file clock.h
 *  @brief The game clock, read where the timer interrupt matters. */
#ifndef TREK_CLOCK_H
#define TREK_CLOCK_H

/** The game clock units (0x123 a second) of 1/n of a second; SECONDS(n) counts whole ones. */
#define SECOND_PART(n) (0x123 / (n))

#define HALF_SECONDS(n) ((n) * 0x123 / 2)

/** Reads the clock again each time: the timer interrupt advances it. */
#define CLOCK_NOW() (*(volatile int *)&g_game_clock)

#endif
