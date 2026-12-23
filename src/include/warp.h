/** @file warp.h
 *  @brief Travel-time and propulsion estimates used by astrogation.
 */
#ifndef TREK_WARP_H
#define TREK_WARP_H

#define FULL_WARP_POWER 200000000        /**< the reserves of a ship with everything on board */
#define FULL_IMPULSE_POWER 2000000000
#define FULL_DEUTERIUM 1200000
#define FULL_ANTIMATTER 2000000

class AstroCourse;

/** The ship's available propulsion power and fuel, and the course it flies (DOS 0x210980). */
struct WarpFuelState {
  WarpFuelState();               /**< DOS 0x638dd: full tanks */
  int warp_power;
  int impulse_power;
  int deuterium;
  int antimatter;
  unsigned short unused_flag;      /**< +0x10 set to 1 */
  short _pad12;
  AstroCourse *course;           /**< +0x14 */
  void set_course(AstroCourse *course);   /**< DOS 0x509fc: Sets the course the ship flies. */
  AstroCourse *get_course();   /**< DOS 0x50a18: Returns the course the ship flies. */
  unsigned int check_fuel(int warp_factor, int years, int months, int days, int hours, int minutes, int seconds);   /**< DOS 0x6469c: Checks whether deuterium (+0x08) and antimatter (+0x0c) tanks can cover the warp fuel... */
  unsigned int check_limits(int warp_factor, int years, int months, int days, int hours, int minutes, int seconds);   /**< DOS 0x6472d: Evaluates all power and fuel constraints for a proposed warp/impulse trip. */
  int systems_ready();   /**< DOS 0x647e7: Returns 1 if all four propulsion/fuel reserves (warp, impulse, deuterium, antimatter)... */
  int find_max_speed(int target_speed, double distance);   /**< DOS 0x6484b: Searches downwards from @p target_speed for the highest warp/impulse speed that satisfies */
  int commit_trip(int speed, double distance);   /**< DOS 0x64a96: Validates a proposed trip at @p speed for @p distance; if within limits, records the... */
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

#include "types.h"

/* functions of warp */
WarpFuelState *warp_state_init(WarpFuelState *state);
#endif
