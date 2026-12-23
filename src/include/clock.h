/** @file clock.h
 *  @brief The game clock, read where the timer interrupt matters. */
#ifndef TREK_CLOCK_H
#define TREK_CLOCK_H

/** Reads the clock again each time: the timer interrupt advances it. */
#define CLOCK_NOW() (*(volatile int *)&g_game_clock)

#endif
