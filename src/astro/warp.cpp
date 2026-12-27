/** @file warp.cpp
 *  @brief Astrogation trip planning for impulse and warp speeds, power reserves, and fuel.
 */

#include "platform.h"
#include "types.h"
#include "astro_codes.h"
#include "astro.h"
#include "warp.h"
#include "classes.h"
#include "globals.h"
#include "runtime.h"
#include "diff.h"
#define YEAR_HOURS 8760.0
#define MONTH_HOURS 730.0
#define TENTH_WARP 10                    /**< in the units of a speed */
#define SPEEDS_A_WARP 10                 /**< entries of the speed tables for each whole warp */
#define RATE_UNIT 0x2238U
#define FASTEST_WARP 9                   /**< from here on the power has its own table */
/* Digits that astro_normalize_engine_power keeps, so that the sums stay exact enough. */
#define IMPULSE_DIGITS 5
#define WARP_DIGITS 10
#define HIGH_WARP_DIGITS 3
/** Which drive a power estimate is for. */
#define ENGINE_IMPULSE 1
#define ENGINE_WARP 2
#define NEVER_YEARS 999                  /**< travel time of a ship that does not move */
#define IMPULSE_FULL 10                 /**< a speed up to this is impulse, in tenths of full impulse; above it, warp * 100 */
/** The time of a journey, counted in 10000ths of a year; what is left of the last one in 11415ths of an hour. */
enum { UNITS_A_YEAR = 10000, UNITS_A_MONTH = 833, UNITS_A_DAY = 27, PARTS_AN_HOUR = 11415, PARTS_A_MINUTE = 190, PARTS_A_SECOND = 3 };
/** The delays of g_high_warp_delay_units, in 10000ths of an hour. */
enum { DELAY_HOUR = 10000, DELAY_MINUTE = 167, DELAY_SECOND = 3 };
enum { HOURS_A_YEAR = 8760, HOURS_A_MONTH = 730, HOURS_A_DAY = 24 };
#define WARP_TABLE_TENTHS 9             /**< from this warp on, the power tables go by tenths */

/* The calendar of a journey: every month has 30 days. */
#define SECONDS_A_MINUTE 60
#define MINUTES_AN_HOUR 60
#define HOURS_A_DAY 24
#define DAYS_A_MONTH 30
#define MONTHS_A_YEAR 12

/** @brief Integer power as a double: @p base to the power @p exponent by repeated multiplication.  [dec] 0x644cf */
double astro_warp_integer_power(const void * /*unused*/, int base, int exponent)
{
  int remaining = exponent;
  double result;

  result = 1.0;
  for (; 0 < remaining; remaining = remaining - 1) {
    result = base * result;
  }
  return result;
}

extern unsigned int g_warp_fuel_table[]; /**< DOS 0x160d3c. Warp fuel rates indexed by warp factor. */

/** @brief Computes the deuterium/antimatter fuel cost for travelling at @p warp_factor (hundredths;
 *  <= 10 is impulse with 0 warp fuel cost) over the given duration (years, months, days, hours, min, sec).
 *  @note [asm] DOS VA 0x6451f, 381 bytes. */
double astro_warp_fuel_cost(WarpFuelState * /*unused*/, int warp_factor,
                               int years, int months, int days, int hours, int minutes, int seconds)
{
  if (warp_factor != 0 && warp_factor <= IMPULSE_FULL) {
    return 0.0;
  }
  {
    double total_cost;
    double rate_per_hour;
    double scaled_rate;
    int whole_warp;
    unsigned int raw_rate;
    int table_index;
    int tenth_warp;

    whole_warp = warp_factor / WARP(1);
    tenth_warp = (warp_factor - (warp_factor / WARP(1)) * WARP(1)) / TENTH_WARP;
    table_index = (whole_warp - 1) * SPEEDS_A_WARP;
    table_index += tenth_warp;
    raw_rate = g_warp_fuel_table[(short)table_index];
    scaled_rate = (raw_rate + RATE_UNIT / 2) / RATE_UNIT;
    rate_per_hour = (scaled_rate * 10000.0) / YEAR_HOURS;
    total_cost = 0.0;
    if (years > 0) {
      total_cost += (rate_per_hour * YEAR_HOURS) * years;
    }
    if (months > 0) {
      total_cost += (rate_per_hour * MONTH_HOURS) * months;
    }
    if (days > 0) {
      total_cost += (rate_per_hour * 24.0) * days;
    }
    if (hours > 0) {
      total_cost += hours * rate_per_hour;
    }
    if (minutes > 0) {
      total_cost += (minutes * rate_per_hour + 30.0) / 60.0;
    }
    if (seconds > 0) {
      total_cost += (seconds * rate_per_hour + 1800.0) / 3600.0;
    }
    return total_cost / 10000.0;
  }
}

/** @brief Checks whether deuterium (+0x08) and antimatter (+0x0c) tanks can cover the warp fuel cost.
 *  @return Bitmask: bit 0 = deuterium insufficient, bit 1 = antimatter insufficient.
 *  @note [asm] DOS VA 0x6469c, 145 bytes. */
unsigned int WarpFuelState::check_fuel(int warp_factor,
                                  int years, int months, int days, int hours, int minutes, int seconds)
{
  unsigned int flags = 0;
  double cost = astro_warp_fuel_cost(this, warp_factor, years, months, days, hours, minutes, seconds);
  if (cost > 0.0) {
    if (this->deuterium - cost <= 0.0) {
      flags = 1;
    }
    if (this->antimatter - cost <= 0.0) {
      flags |= 2;
    }
  }
  return (short)flags;
}

/** @brief Evaluates all power and fuel constraints for a proposed warp/impulse trip.
 *  @return Bitmask: bit 0/1 = fuel low, bit 2 = impulse power low, bit 3 = warp power low.
 *  @note [asm] DOS VA 0x6472d, 186 bytes. */
unsigned int WarpFuelState::check_limits(int warp_factor,
                                        int years, int months, int days, int hours, int minutes, int seconds)
{
  unsigned int flags = 0;
  if (astro_estimate_impulse_power(this, warp_factor, years, months, days, hours, minutes, seconds) <= 0) {
    flags |= 4;
  }
  if (warp_factor == 0 || warp_factor > IMPULSE_FULL) {
    if (astro_estimate_warp_power(this, warp_factor, years, months, days, hours, minutes, seconds) <= 0) {
      flags |= 8;
    }
    flags |= this->check_fuel(warp_factor, years, months, days, hours, minutes, seconds);
  }
  return flags;
}

/** @brief Returns 1 if all four propulsion/fuel reserves (warp, impulse, deuterium, antimatter) are non-zero.
 *  @note [asm] DOS VA 0x647e7, 100 bytes. */
int WarpFuelState::systems_ready()
{
  if (this->impulse_power == 0) return 0;
  if (this->warp_power == 0)    return 0;
  if (this->deuterium == 0)     return 0;
  if (this->antimatter == 0)    return 0;
  return 1;
}

/** @brief Searches downwards from @p target_speed for the highest warp/impulse speed that satisfies
 *  all power and fuel limits for @p distance.
 *  @note [asm] DOS VA 0x6484b, 587 bytes. */
int WarpFuelState::find_max_speed(int target_speed, double distance)
{
  int whole_warp;
  int speed;
  int unused_status;  // The DOS routine initializes this slot before searching.
  long years, months, days, hours, minutes, seconds;

  unused_status = 0;
  speed = target_speed;
  if (target_speed != 0 && target_speed <= IMPULSE_FULL) {
    while (speed > 0) {
      speed--;
      astro_estimate_travel_time(this, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
      if (this->check_limits(speed, years, months, days, hours, minutes, seconds) == 0) {
        return speed;
      }
    }
    return 0;
  }

  if (target_speed > WARP(9)) {
    while (speed > WARP(9)) {
      speed -= TENTH_WARP;
      astro_estimate_travel_time(this, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
      if (this->check_limits(speed, years, months, days, hours, minutes, seconds) == 0) {
        return speed;
      }
    }
  }

  whole_warp = (short)(speed / 100);
  speed = (short)(whole_warp * 100);
  while (speed > WARP(1)) {
    speed -= 100;
    astro_estimate_travel_time(this, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
    if (this->check_limits(speed, years, months, days, hours, minutes, seconds) == 0) {
      return speed;
    }
  }

  speed = IMPULSE_FULL + 1;
  while (speed > 0) {
    speed--;
    astro_estimate_travel_time(this, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
    if (this->check_limits(speed, years, months, days, hours, minutes, seconds) == 0) {
      return speed;
    }
  }
  return 0;
}

/** @brief Validates a proposed trip at @p speed for @p distance; if within limits, records the speed
 *  in g_ast_stat (+0x10) and deducts the resulting power and deuterium/antimatter fuel costs.
 *  @return 0 on success, or the constraint failure bitmask from astro_warp_check_limits().
 *  @note [asm] DOS VA 0x64a96, 421 bytes. */
int WarpFuelState::commit_trip(int speed, double distance)
{
  long years, months, days, hours, minutes, seconds;
  int limits;

  astro_estimate_travel_time(this, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
  limits = this->check_limits(speed, years, months, days, hours, minutes, seconds);
  if (limits != 0) {
    return limits;
  }

  g_ast_stat->speed = speed;
  {
    int remaining_power = astro_estimate_impulse_power(this, g_ast_stat->speed, years, months, days, hours, minutes, seconds);
    this->impulse_power = (int)(remaining_power * (double)FULL_IMPULSE_POWER / 100000.0);
    remaining_power = astro_estimate_warp_power(this, g_ast_stat->speed, years, months, days, hours, minutes, seconds);
    this->warp_power = (int)(remaining_power * (double)FULL_WARP_POWER / 100000.0);
  }
  {
    double fuel_cost;

    fuel_cost = astro_warp_fuel_cost(this, speed, years, months, days, hours, minutes, seconds);
    if (fuel_cost > 0.0) {
      this->deuterium -= fuel_cost;
      this->antimatter -= fuel_cost;
    }
  }
  return 0;
}

extern unsigned int g_impulse_distance_table[]; /**< DOS 0x160ea4. Distance units for each impulse speed. */
extern ushort g_impulse_speed_power_rates[];     /**< DOS 0x160f34. */
extern ushort g_warp9_impulse_power_rates[];      /**< DOS 0x160f20. */
extern ushort g_warp9_warp_power_rates[];         /**< DOS 0x160eec. */
extern uint g_whole_warp_impulse_power_rates[];   /**< DOS 0x160f00: of warp 1 to 8. */
extern uint g_whole_warp_power_rates[];           /**< DOS 0x160ecc: of warp 1 to 8. */
extern ushort g_high_warp_delay_units[];          /**< DOS 0x160f58. */

/** Fine-time scale applied to the leftover distance (after whole years/months/days)
 *  before it is split into hours/minutes/seconds in astro_estimate_travel_time.
 *  DOS 0xf6ed8, double. [inf] value not readable from flat.bin (zero there). */
#define TRAVEL_REMAINDER_TIME_SCALE 10000.0
/** Fine-time scale applied to a sub-unit trip (distance < distance_per_unit) before the
 *  hours/minutes/seconds split. DOS 0xf6ee0, double. [inf] */
#define SHORT_TRIP_TIME_SCALE 10000.0
/** Extra engine-charge hours for whole warp 1..8, indexed whole_warp-1 (8 x ushort).
 *  DOS 0x160f48; ends where g_high_warp_delay_units (0x160f58) begins. [inf] */
extern short g_low_warp_delay_hours[];  /**< DOS 0x160f48 */


int astro_estimate_engine_power(const WarpFuelState *state, int speed, int engine,
                                int years, int months, int days, int hours, int minutes, int seconds);
void astro_warp_power_time_offset(const void *state, int speed, uint *hours, uint *minutes, uint *seconds);
uint astro_warp_power_rate(const WarpFuelState *state, int speed, int engine);
double astro_warp_time_scaled_cost(void *state, int rate,
                                   int years, int months, int days, int hours, int minutes, int seconds);
double astro_normalize_engine_power(const WarpFuelState *state, int engine, int scale);

/** @brief Splits a travel interval into three unit counts and returns the truncated remainder.
 *  @note DOS VA 0x63929. */
int astro_split_travel_time(const WarpFuelState * /*unused*/, double interval,
                           int large_unit, int middle_unit, int small_unit,
                           long *large_parts, long *middle_parts, long *small_parts)
{
  *large_parts = 0;
  *middle_parts = 0;
  *small_parts = 0;
  if (interval >= large_unit) {
    *large_parts = interval / large_unit;
    interval -= *large_parts * large_unit;
    *middle_parts = interval / middle_unit;
    interval -= *middle_parts * middle_unit;
    *small_parts = interval / small_unit;
    interval -= *small_parts * small_unit;
  }
  else if (interval >= middle_unit) {
    *middle_parts = interval / middle_unit;
    interval -= *middle_parts * middle_unit;
    *small_parts = interval / small_unit;
    interval -= *small_parts * small_unit;
  }
  else {
    *small_parts = interval / small_unit;
    interval -= *small_parts * small_unit;
  }
  return interval;
}

/** @brief Calculates journey time from the selected impulse or warp speed and distance.
 *  @note DOS VA 0x63a60. */
void astro_estimate_travel_time(const WarpFuelState *state, int speed, double distance,
                               long *years, long *months, long *days,
                               long *hours, long *minutes, long *seconds)
{
  double covered_distance;
  double duration;
  double remaining_distance;
  unsigned int distance_per_unit;
  int tenth_warp;
  int speed_index;
  int whole_warp;

  *years = 0;
  *months = 0;
  *days = 0;
  *hours = 0;
  *minutes = 0;
  *seconds = 0;
  if (speed == 0) {
    *years = NEVER_YEARS;
  }
  else {
    if (speed != 0 && speed <= IMPULSE_FULL) {
      speed_index = speed - 1;
      distance_per_unit = g_impulse_distance_table[(short)speed_index];
    }
    else {
      whole_warp = speed / WARP(1);
      tenth_warp = (speed - (speed / WARP(1)) * WARP(1)) / TENTH_WARP;
      speed_index = (whole_warp - 1) * SPEEDS_A_WARP;
      speed_index += tenth_warp;
      distance_per_unit = g_warp_fuel_table[(short)speed_index];
    }
    remaining_distance = distance;
    if (remaining_distance >= distance_per_unit) {
      duration = remaining_distance / distance_per_unit;
      astro_split_travel_time(state, duration, UNITS_A_YEAR, UNITS_A_MONTH, UNITS_A_DAY, years, months, days);
      covered_distance = *years * UNITS_A_YEAR + *months * UNITS_A_MONTH + *days * UNITS_A_DAY;
      covered_distance *= distance_per_unit;
      if (covered_distance < remaining_distance) {
        remaining_distance -= covered_distance;
        remaining_distance *= TRAVEL_REMAINDER_TIME_SCALE; /* DOS 0x0f6ed8 */
        duration = remaining_distance / distance_per_unit;
        astro_split_travel_time(state, duration, PARTS_AN_HOUR, PARTS_A_MINUTE, PARTS_A_SECOND, hours, minutes, seconds);
      }
    }
    else {
      remaining_distance = distance * SHORT_TRIP_TIME_SCALE; /* DOS 0x0f6ee0 */
      duration = remaining_distance / distance_per_unit;
      astro_split_travel_time(state, duration, PARTS_AN_HOUR, PARTS_A_MINUTE, PARTS_A_SECOND, hours, minutes, seconds);
    }
    if (*seconds >= SECONDS_A_MINUTE) {
      *seconds = *seconds + -SECONDS_A_MINUTE;
      *minutes = *minutes + 1;
    }
    if (*minutes >= MINUTES_AN_HOUR) {
      *minutes = *minutes + -MINUTES_AN_HOUR;
      *hours = *hours + 1;
    }
    if (*hours >= HOURS_A_DAY) {
      *hours = *hours + -HOURS_A_DAY;
      *days = *days + 1;
    }
    if (*days >= DAYS_A_MONTH) {
      *days = *days + -DAYS_A_MONTH;
      *months = *months + 1;
    }
    if (*months >= MONTHS_A_YEAR) {
      *months = *months + -MONTHS_A_YEAR;
      *years = *years + 1;
    }
  }
  return;
}

/** @brief Estimates the impulse power remaining after a trip.
 *  @note DOS VA 0x63cf7. Mac VA 0x17ad30. */
int astro_estimate_impulse_power(const WarpFuelState *state, int speed,
                                int years, int months, int days, int hours, int minutes, int seconds)
{
  return astro_estimate_engine_power(state, speed, 1, years, months, days, hours, minutes, seconds);
}

/** @brief Estimates the warp power remaining after a trip.
 *  @note DOS VA 0x63d3a. Mac VA 0x17ad9c. */
int astro_estimate_warp_power(const WarpFuelState *state, int speed,
                                int years, int months, int days, int hours, int minutes, int seconds)
{
  return astro_estimate_engine_power(state, speed, 2, years, months, days, hours, minutes, seconds);
}

/** @brief Estimates remaining power for the chosen engine and duration.
 *  @note DOS VA 0x63d7d. */
int astro_estimate_engine_power(const WarpFuelState *state, int speed, int engine,
                               int years, int months, int days, int hours, int minutes, int seconds)
{
  double trip_cost;
  double remaining_power;

  if (years == 0 && months == 0 && days == 0 && hours == 0 && minutes == 0 && seconds == 0) {
    remaining_power = astro_normalize_engine_power(state, engine, IMPULSE_DIGITS);
    return remaining_power;
  }

  if (speed != 0 && speed <= IMPULSE_FULL) {
    if (engine == ENGINE_WARP) {
      remaining_power = astro_normalize_engine_power(state, ENGINE_WARP, IMPULSE_DIGITS);
      return remaining_power;
    }
    trip_cost = astro_warp_time_scaled_cost((void *)state,
        astro_warp_power_rate(state, speed, engine), years, months, days, hours, minutes, seconds);
    trip_cost /= 50.0;
    remaining_power = astro_normalize_engine_power(state, engine, IMPULSE_DIGITS);
    remaining_power -= trip_cost;
    return remaining_power;
  }

  {
    uint extra_hours, extra_minutes, extra_seconds;

    astro_warp_power_time_offset(state, speed, &extra_hours, &extra_minutes, &extra_seconds);
    hours += extra_hours;
    minutes += extra_minutes;
    seconds += extra_seconds;
    if (speed != 0 && (speed >= WARP(1) && speed < WARP(9))) {
      trip_cost = astro_warp_time_scaled_cost((void *)state,
          astro_warp_power_rate(state, speed, engine), years, months, days, hours, minutes, seconds);
      trip_cost /= 50.0;
      remaining_power = astro_normalize_engine_power(state, engine, WARP_DIGITS);
      remaining_power -= trip_cost;
      return (int)(remaining_power / 100000.0);
    }

    trip_cost = astro_warp_time_scaled_cost((void *)state,
        astro_warp_power_rate(state, speed, engine), years, months, days, hours, minutes, seconds);
    remaining_power = astro_normalize_engine_power(state, engine, HIGH_WARP_DIGITS);
    remaining_power -= trip_cost;
    return (int)(remaining_power * 100.0);
  }
}

/** @brief Computes the additional time charged to the engines at the chosen warp speed.
 *  @note DOS VA 0x6400a. */
void astro_warp_power_time_offset(const void * /*unused*/, int speed, uint *hours, uint *minutes, uint *seconds)
{
  int table_index;
  int whole_warp;
  int tenth_warp;

  *hours = 0;
  *minutes = 0;
  *seconds = 0;
  if (speed != 0 && speed <= IMPULSE_FULL) {
    return;
  }

  whole_warp = speed / WARP(1);
  tenth_warp = (speed - (speed / WARP(1)) * WARP(1)) / TENTH_WARP;
  if ((short)whole_warp < FASTEST_WARP) {
    table_index = whole_warp - 1;
    *hours = g_low_warp_delay_hours[(short)table_index]; /* DOS 0x160f46 + 2 */
  }
  else {
    ushort extra_time;

    table_index = whole_warp - FASTEST_WARP;
    table_index += tenth_warp;
    extra_time = g_high_warp_delay_units[(short)table_index];
    if (extra_time >= DELAY_HOUR) {
      *hours = (ushort)(extra_time / DELAY_HOUR);
      extra_time -= *hours * DELAY_HOUR;
      *minutes = (ushort)(extra_time / DELAY_MINUTE);
    }
    else if (extra_time >= DELAY_MINUTE) {
      *minutes = (ushort)(extra_time / DELAY_MINUTE);
      extra_time -= *minutes * DELAY_MINUTE;
      *seconds = (ushort)(extra_time / DELAY_SECOND);
    }
    else {
      *seconds = (ushort)(extra_time / DELAY_SECOND);
    }
  }
}

/** @brief Looks up power consumption for an engine at the selected speed.
 *  @note DOS VA 0x6418d. */
uint astro_warp_power_rate(const WarpFuelState *state, int speed, int engine)
{
  int impulse_index;
  int whole_warp;
  int tenth_warp;

  if (speed != 0 && speed <= IMPULSE_FULL) {
    impulse_index = speed - 1;
    if (engine == ENGINE_IMPULSE) {
      return g_impulse_speed_power_rates[(short)impulse_index];
    }
    return 0;
  }

  whole_warp = speed / WARP(1);
  tenth_warp = (speed - (speed / WARP(1)) * WARP(1)) / TENTH_WARP;
  if ((short)whole_warp == WARP_TABLE_TENTHS) {
    if (engine == ENGINE_IMPULSE) {
      return g_warp9_impulse_power_rates[(short)tenth_warp];
    }
    return g_warp9_warp_power_rates[(short)tenth_warp];
  }

  {
    uint power_rate;
    uint whole_warp_rate;
    if (engine == ENGINE_IMPULSE) {
      whole_warp_rate = (g_whole_warp_impulse_power_rates - 1)[(short)whole_warp];
    }
    else {
      whole_warp_rate = (g_whole_warp_power_rates - 1)[(short)whole_warp];
    }
    power_rate = whole_warp_rate;
    if ((short)tenth_warp == 0) {
      return power_rate;
    }
    {
      double fractional_rate = astro_warp_integer_power(state, 2, (short)(12 - whole_warp));
      fractional_rate *= power_rate;
      fractional_rate /= (short)tenth_warp;
      power_rate += fractional_rate;
    }
    return power_rate;
  }
}

/** @brief Accumulates power cost across the components of a trip duration.
 *  @note DOS VA 0x6430c. */
double astro_warp_time_scaled_cost(void *unused,int rate,int years,int months,int days,int hours,
            int minutes,int seconds)

{
  double cost;
  double total_cost;
  
  total_cost = 0.0;
  if (0 < years) {
    total_cost += years * (rate * HOURS_A_YEAR);
  }
  if (0 < months) {
    total_cost = (months * (rate * HOURS_A_MONTH)) + total_cost;
  }
  if (0 < days) {
    total_cost = (days * (rate * HOURS_A_DAY)) + total_cost;
  }
  if (0 < hours) {
    total_cost = (rate * hours) + total_cost;
  }
  if (0 < minutes) {
    total_cost = ((rate * minutes + 30) / 60) + total_cost;
  }
  if (0 < seconds) {
    total_cost = ((rate * seconds + 1800) / 3600) + total_cost;
  }
  if (total_cost > 0.0) {
    cost = total_cost;
  }
  else {
    cost = 1.0;
  }
  return cost;
}

/** @brief Expresses the engine reserve on the requested decimal scale.
 *  @note DOS VA 0x6442b. */
double astro_normalize_engine_power(const WarpFuelState *state,int engine,int scale)

{
  double scaled_power;
  int full_reserve;
  int reserve;
  
  if (engine == ENGINE_IMPULSE) {
    reserve = state->impulse_power;
    full_reserve = FULL_IMPULSE_POWER;
  }
  else {
    reserve = state->warp_power;
    full_reserve = FULL_WARP_POWER;
  }
  if (reserve == full_reserve) {
    scaled_power = astro_warp_integer_power(state,10,scale);
  }
  else {
    scaled_power = reserve;
    scaled_power *= astro_warp_integer_power(state, 10, scale);
    scaled_power /= full_reserve;
  }
  return scaled_power;
}

/* ---- the globals that this module owns ---- */
unsigned int g_warp_fuel_table[90] = {8760, 0x4104, 0x5fd0, 0x7e9c, 0x9d68, 0xbc34, 0xdb00, 0xf9cc, 0x11898, 0x13764, 87600, 0x1b96c,
    0x21ca8, 0x27fe4, 0x2e320, 0x3465c, 0x3a998, 0x40cd4, 0x47010, 0x4d34c, 0x53688, 0x60e1c, 0x6e5b0, 0x7bd44, 0x894d8, 0x96c6c,
    0xa4400, 0xb1b94, 0xbf328, 0xccabc, 0xda250, 0xf2190, 0x10a0d0, 0x122010, 0x139f50, 0x151e90, 0x169dd0, 0x181d10, 0x199c50,
    0x1b1b90, 0x1c9ad0, 0x1efbe8, 0x215d00, 0x23be18, 0x261f30, 0x288048, 0x2ae160, 0x2d4278, 0x2fa390, 0x3204a8, 0x3465c0, 0x37ed20,
    0x3b7480, 0x3efbe0, 0x428340, 0x460aa0, 0x499200, 0x4d1960, 0x50a0c0, 0x542820, 0x57af80, 0x5c9ac0, 0x618600, 0x667140, 0x6b5c80,
    7358400, 0x753300, 0x7a1e40, 0x7f0980, 0x83f4c0, 0x88e000, 0x8f7390, 0x960720, 0x9c9ab0, 0xa32e40, 11125200, 0xb05560, 0xb6e8f0,
    0xbd7c80, 0xc41010, 0xcaa3a0, 0xd353d8, 0xdc6ab8, 0xe51af0, 0xedcb28, 0xf67b60, 0xff2b98, 18834000, 21900000, 0x19815d8};
unsigned int g_impulse_distance_table[10] = {219, 438, 657, 876, 1095, 1314, 1533, 1752, 1971, 2190};
uint g_whole_warp_power_rates[8] = {3, 33, 333, 3333, 0x8235, 0x51615, 0x32dcd5, 0x1fca055};
ushort g_warp9_warp_power_rates[10] = {33, 37, 43, 83, 100, 200, 333, 1167, 3333, 33333};
uint g_whole_warp_impulse_power_rates[8] = {2, 14, 120, 992, 7840, 57600, 368000, 1600000};
ushort g_warp9_impulse_power_rates[10] = {2, 2, 2, 4, 5, 10, 16, 56, 160, 1600};
ushort g_impulse_speed_power_rates[10] = {4, 8, 12, 16, 20, 24, 28, 32, 36, 40};
short g_low_warp_delay_hours[8] = {512, 256, 128, 64, 32, 16, 8, 4};
ushort g_high_warp_delay_units[10] = {20000, 20000, 10000, 8000, 4000, 2000, 1000, 500, 100, 10};
