/** @file warp.h
 *  @brief Travel-time and propulsion estimates used by astrogation.
 */
#ifndef TREK_WARP_H
#define TREK_WARP_H

class AstroCourse;

/** The ship's available propulsion power and fuel, and the course it flies (DOS 0x210980). */
struct WarpFuelState {
  WarpFuelState();               /**< DOS 0x638dd: full tanks */
  int warp_power;
  int impulse_power;
  int deuterium;
  int antimatter;
  unsigned short unused_10;      /**< +0x10 set to 1 */
  short reserved_12;
  AstroCourse *course;           /**< +0x14 */
};

/** Splits an estimated journey duration into calendar and clock components. */
void astro_estimate_travel_time(const WarpFuelState *state, int speed, double distance,
                               long *years, long *months, long *days,
                               long *hours, long *minutes, long *seconds);

/** Estimate the remaining impulse and warp power for a proposed trip. */
int astro_estimate_impulse_power(const WarpFuelState *state, int speed,
                                int years, int months, int days, int hours, int minutes, int seconds);
int astro_estimate_warp_power(const WarpFuelState *state, int speed,
                             int years, int months, int days, int hours, int minutes, int seconds);

#endif
