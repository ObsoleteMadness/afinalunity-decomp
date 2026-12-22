/** @file warp.cpp
 *  @brief Astrogation trip planning for impulse and warp speeds, power reserves, and fuel.
 */

#include "platform.h"
#include "types.h"
#include "astro.h"
#include "warp.h"
#include "classes.h"
#include "globals.h"
#include "runtime.h"

/** @brief Integer power as a double: @p base to the power @p exponent by repeated multiplication.  [dec] 0x644cf */
double astro_warp_integer_power(int /*unused*/, int base, int exponent)
{
  int remaining = exponent;
  double result;

  result = 1.0;
  for (; 0 < remaining; remaining = remaining - 1) {
    result = (double)base * result;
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
  if (warp_factor != 0 && warp_factor <= 10) {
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

    whole_warp = warp_factor / 100;
    tenth_warp = (warp_factor - (warp_factor / 100) * 100) / 10;
    table_index = (whole_warp - 1) * 10;
    table_index += tenth_warp;
    raw_rate = g_warp_fuel_table[(short)table_index];
    scaled_rate = (double)((raw_rate + 0x111cU) / 0x2238U);
    rate_per_hour = (scaled_rate * 10000.0) / 8760.0;
    total_cost = 0.0;
    if (years > 0) {
      total_cost += (rate_per_hour * 8760.0) * (double)years;
    }
    if (months > 0) {
      total_cost += (rate_per_hour * 730.0) * (double)months;
    }
    if (days > 0) {
      total_cost += (rate_per_hour * 24.0) * (double)days;
    }
    if (hours > 0) {
      total_cost += (double)hours * rate_per_hour;
    }
    if (minutes > 0) {
      total_cost += ((double)minutes * rate_per_hour + 30.0) / 60.0;
    }
    if (seconds > 0) {
      total_cost += ((double)seconds * rate_per_hour + 1800.0) / 3600.0;
    }
    return total_cost / 10000.0;
  }
}

/** @brief Checks whether deuterium (+0x08) and antimatter (+0x0c) tanks can cover the warp fuel cost.
 *  @return Bitmask: bit 0 = deuterium insufficient, bit 1 = antimatter insufficient.
 *  @note [asm] DOS VA 0x6469c, 145 bytes. */
unsigned int astro_warp_check_fuel(WarpFuelState *state, int warp_factor,
                                  int years, int months, int days, int hours, int minutes, int seconds)
{
  unsigned int flags = 0;
  double cost = astro_warp_fuel_cost(state, warp_factor, years, months, days, hours, minutes, seconds);
  if (cost > 0.0) {
    if ((double)state->deuterium - cost <= 0.0) {
      flags = 1;
    }
    if ((double)state->antimatter - cost <= 0.0) {
      flags |= 2;
    }
  }
  return (short)flags;
}

/** @brief Evaluates all power and fuel constraints for a proposed warp/impulse trip.
 *  @return Bitmask: bit 0/1 = fuel low, bit 2 = impulse power low, bit 3 = warp power low.
 *  @note [asm] DOS VA 0x6472d, 186 bytes. */
unsigned int astro_warp_check_limits(WarpFuelState *state, int warp_factor,
                                        int years, int months, int days, int hours, int minutes, int seconds)
{
  unsigned int flags = 0;
  if (astro_estimate_impulse_power(state, warp_factor, years, months, days, hours, minutes, seconds) <= 0) {
    flags |= 4;
  }
  if (warp_factor == 0 || warp_factor > 10) {
    if (astro_estimate_warp_power(state, warp_factor, years, months, days, hours, minutes, seconds) <= 0) {
      flags |= 8;
    }
    flags |= astro_warp_check_fuel(state, warp_factor, years, months, days, hours, minutes, seconds);
  }
  return flags;
}

/** @brief Returns 1 if all four propulsion/fuel reserves (warp, impulse, deuterium, antimatter) are non-zero.
 *  @note [asm] DOS VA 0x647e7, 100 bytes. */
int astro_warp_systems_ready(WarpFuelState *state)
{
  if (state->impulse_power == 0) return 0;
  if (state->warp_power == 0)    return 0;
  if (state->deuterium == 0)     return 0;
  if (state->antimatter == 0)    return 0;
  return 1;
}

/** @brief Searches downwards from @p target_speed for the highest warp/impulse speed that satisfies
 *  all power and fuel limits for @p distance.
 *  @note [asm] DOS VA 0x6484b, 587 bytes. */
int astro_warp_find_max_speed(WarpFuelState *state, int target_speed, double distance)
{
  int whole_warp;
  int speed;
  int unused_status;  // The DOS routine initializes this slot before searching.
  long years, months, days, hours, minutes, seconds;

  unused_status = 0;
  speed = target_speed;
  if (target_speed != 0 && target_speed <= 10) {
    while (speed > 0) {
      speed--;
      astro_estimate_travel_time(state, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
      if (astro_warp_check_limits(state, speed, years, months, days, hours, minutes, seconds) == 0) {
        return speed;
      }
    }
    return 0;
  }

  if (target_speed > 900) {
    while (speed > 900) {
      speed -= 10;
      astro_estimate_travel_time(state, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
      if (astro_warp_check_limits(state, speed, years, months, days, hours, minutes, seconds) == 0) {
        return speed;
      }
    }
  }

  whole_warp = (short)(speed / 100);
  speed = (short)(whole_warp * 100);
  while (speed > 100) {
    speed -= 100;
    astro_estimate_travel_time(state, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
    if (astro_warp_check_limits(state, speed, years, months, days, hours, minutes, seconds) == 0) {
      return speed;
    }
  }

  speed = 11;
  while (speed > 0) {
    speed--;
    astro_estimate_travel_time(state, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
    if (astro_warp_check_limits(state, speed, years, months, days, hours, minutes, seconds) == 0) {
      return speed;
    }
  }
  return 0;
}

/** @brief Validates a proposed trip at @p speed for @p distance; if within limits, records the speed
 *  in g_ast_stat (+0x10) and deducts the resulting power and deuterium/antimatter fuel costs.
 *  @return 0 on success, or the constraint failure bitmask from astro_warp_check_limits().
 *  @note [asm] DOS VA 0x64a96, 421 bytes. */
int astro_warp_commit_trip(WarpFuelState *state, int speed, double distance)
{
  long years, months, days, hours, minutes, seconds;
  int limits;

  astro_estimate_travel_time(state, speed, distance, &years, &months, &days, &hours, &minutes, &seconds);
  limits = astro_warp_check_limits(state, speed, years, months, days, hours, minutes, seconds);
  if (limits != 0) {
    return limits;
  }

  ((AstroStat *)g_ast_stat)->speed = speed;
  {
    int remaining_power = astro_estimate_impulse_power(state, ((AstroStat *)g_ast_stat)->speed, years, months, days, hours, minutes, seconds);
    state->impulse_power = (int)((double)remaining_power * 2000000000.0 / 100000.0);
    remaining_power = astro_estimate_warp_power(state, ((AstroStat *)g_ast_stat)->speed, years, months, days, hours, minutes, seconds);
    state->warp_power = (int)((double)remaining_power * 200000000.0 / 100000.0);
  }
  {
    double fuel_cost;

    fuel_cost = astro_warp_fuel_cost(state, speed, years, months, days, hours, minutes, seconds);
    if (fuel_cost > 0.0) {
      state->deuterium -= fuel_cost;
      state->antimatter -= fuel_cost;
    }
  }
  return 0;
}

extern unsigned int g_impulse_distance_table[]; /**< DOS 0x160ea4. Distance units for each impulse speed. */
extern ushort g_impulse_speed_power_rates[];     /**< DOS 0x160f34. */
extern ushort g_warp9_impulse_power_rates[];      /**< DOS 0x160f20. */
extern ushort g_warp9_warp_power_rates[];         /**< DOS 0x160eec. */
extern uint g_whole_warp_impulse_power_rates[];   /**< DOS 0x160efc. */
extern uint g_whole_warp_power_rates[];           /**< DOS 0x160ec8. */
extern ushort g_high_warp_delay_units[];          /**< DOS 0x160f58. */

/** Fine-time scale applied to the leftover distance (after whole years/months/days)
 *  before it is split into hours/minutes/seconds in astro_estimate_travel_time.
 *  Was Ghidra DAT_000f6ed8 (DOS 0xf6ed8, double). [inf] value not readable from flat.bin (zero there). */
#define g_travel_remainder_time_scale (*(double *)&DAT_000f6ed8)
/** Fine-time scale applied to a sub-unit trip (distance < distance_per_unit) before the
 *  hours/minutes/seconds split. Was Ghidra DAT_000f6ee0 (DOS 0xf6ee0, double). [inf] */
#define g_short_trip_time_scale (*(double *)&DAT_000f6ee0)
/** Extra engine-charge hours for whole warp 1..8, indexed whole_warp-1 (8 x ushort).
 *  Was Ghidra DAT_00160f46 + 2, i.e. DOS 0x160f48; ends where g_high_warp_delay_units (0x160f58) begins. [inf] */
#define g_low_warp_delay_hours ((short *)((char *)&DAT_00160f46 + 2))


int astro_estimate_engine_power(const WarpFuelState *state, int speed, int engine,
                                int years, int months, int days, int hours, int minutes, int seconds);
void astro_warp_power_time_offset(undefined4 state, int speed, uint *hours, uint *minutes, uint *seconds);
uint astro_warp_power_rate(undefined4 state, int speed, int engine);
double astro_warp_time_scaled_cost(undefined4 state, int rate,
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
  if (interval >= (double)large_unit) {
    *large_parts = (long)(interval / (double)large_unit);
    interval -= (double)(*large_parts * large_unit);
    *middle_parts = (long)(interval / (double)middle_unit);
    interval -= (double)(*middle_parts * middle_unit);
    *small_parts = (long)(interval / (double)small_unit);
    interval -= (double)(*small_parts * small_unit);
  }
  else if (interval >= (double)middle_unit) {
    *middle_parts = (long)(interval / (double)middle_unit);
    interval -= (double)(*middle_parts * middle_unit);
    *small_parts = (long)(interval / (double)small_unit);
    interval -= (double)(*small_parts * small_unit);
  }
  else {
    *small_parts = (long)(interval / (double)small_unit);
    interval -= (double)(*small_parts * small_unit);
  }
  return (int)interval;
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
    *years = 999;
  }
  else {
    if (speed != 0 && speed <= 10) {
      speed_index = speed - 1;
      distance_per_unit = g_impulse_distance_table[(short)speed_index];
    }
    else {
      whole_warp = speed / 100;
      tenth_warp = (speed - (speed / 100) * 100) / 10;
      speed_index = (whole_warp - 1) * 10;
      speed_index += tenth_warp;
      distance_per_unit = g_warp_fuel_table[(short)speed_index];
    }
    remaining_distance = distance;
    if (remaining_distance >= (double)distance_per_unit) {
      duration = remaining_distance / (double)distance_per_unit;
      astro_split_travel_time(state, duration, 10000, 0x341, 0x1b, years, months, days);
      covered_distance = (double)(*years * 10000 + *months * 0x341 + *days * 0x1b);
      covered_distance *= (double)distance_per_unit;
      if (covered_distance < remaining_distance) {
        remaining_distance -= covered_distance;
        remaining_distance *= g_travel_remainder_time_scale; /* DAT_000f6ed8 */
        duration = remaining_distance / (double)distance_per_unit;
        astro_split_travel_time(state, duration, 0x2c97, 0xbe, 3, hours, minutes, seconds);
      }
    }
    else {
      remaining_distance = distance * g_short_trip_time_scale; /* DAT_000f6ee0 */
      duration = remaining_distance / (double)distance_per_unit;
      astro_split_travel_time(state, duration, 0x2c97, 0xbe, 3, hours, minutes, seconds);
    }
    if (*seconds >= 60) {
      *seconds = *seconds + -0x3c;
      *minutes = *minutes + 1;
    }
    if (*minutes >= 60) {
      *minutes = *minutes + -0x3c;
      *hours = *hours + 1;
    }
    if (*hours >= 24) {
      *hours = *hours + -0x18;
      *days = *days + 1;
    }
    if (*days >= 30) {
      *days = *days + -0x1e;
      *months = *months + 1;
    }
    if (*months >= 12) {
      *months = *months + -0xc;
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
    remaining_power = astro_normalize_engine_power(state, engine, 5);
    return (int)remaining_power;
  }

  if (speed != 0 && speed <= 10) {
    if (engine == 2) {
      remaining_power = astro_normalize_engine_power(state, 2, 5);
      return (int)remaining_power;
    }
    trip_cost = astro_warp_time_scaled_cost((undefined4)state,
        astro_warp_power_rate((undefined4)state, speed, engine), years, months, days, hours, minutes, seconds);
    trip_cost /= 50.0;
    remaining_power = astro_normalize_engine_power(state, engine, 5);
    remaining_power -= trip_cost;
    return (int)remaining_power;
  }

  {
    uint extra_hours, extra_minutes, extra_seconds;

    astro_warp_power_time_offset((undefined4)state, speed, &extra_hours, &extra_minutes, &extra_seconds);
    hours += extra_hours;
    minutes += extra_minutes;
    seconds += extra_seconds;
    if (speed != 0 && (speed >= 100 && speed < 900)) {
      trip_cost = astro_warp_time_scaled_cost((undefined4)state,
          astro_warp_power_rate((undefined4)state, speed, engine), years, months, days, hours, minutes, seconds);
      trip_cost /= 50.0;
      remaining_power = astro_normalize_engine_power(state, engine, 10);
      remaining_power -= trip_cost;
      return (int)(remaining_power / 100000.0);
    }

    trip_cost = astro_warp_time_scaled_cost((undefined4)state,
        astro_warp_power_rate((undefined4)state, speed, engine), years, months, days, hours, minutes, seconds);
    remaining_power = astro_normalize_engine_power(state, engine, 3);
    remaining_power -= trip_cost;
    return (int)(remaining_power * 100.0);
  }
}

/** @brief Computes the additional time charged to the engines at the chosen warp speed.
 *  @note DOS VA 0x6400a. */
void astro_warp_power_time_offset(undefined4 /*unused*/, int speed, uint *hours, uint *minutes, uint *seconds)
{
  int table_index;
  int whole_warp;
  int tenth_warp;

  *hours = 0;
  *minutes = 0;
  *seconds = 0;
  if (speed != 0 && speed <= 10) {
    return;
  }

  whole_warp = speed / 100;
  tenth_warp = (speed - (speed / 100) * 100) / 10;
  if ((short)whole_warp < 9) {
    table_index = whole_warp - 1;
    *hours = g_low_warp_delay_hours[(short)table_index]; /* DAT_00160f46 + 2 */
  }
  else {
    ushort extra_time;

    table_index = whole_warp - 9;
    table_index += tenth_warp;
    extra_time = g_high_warp_delay_units[(short)table_index];
    if (extra_time >= 10000) {
      *hours = (ushort)(extra_time / 10000);
      extra_time -= (short)*hours * 10000;
      *minutes = (ushort)(extra_time / 167);
    }
    else if (extra_time >= 167) {
      *minutes = (ushort)(extra_time / 167);
      extra_time -= (short)*minutes * 167;
      *seconds = (ushort)(extra_time / 3);
    }
    else {
      *seconds = (ushort)(extra_time / 3);
    }
  }
}

/** @brief Looks up power consumption for an engine at the selected speed.
 *  @note DOS VA 0x6418d. */
uint astro_warp_power_rate(undefined4 state, int speed, int engine)
{
  int impulse_index;
  int whole_warp;
  int tenth_warp;

  if (speed != 0 && speed <= 10) {
    impulse_index = speed - 1;
    if (engine == 1) {
      return g_impulse_speed_power_rates[(short)impulse_index];
    }
    return 0;
  }

  whole_warp = speed / 100;
  tenth_warp = (speed - (speed / 100) * 100) / 10;
  if ((short)whole_warp == 9) {
    if (engine == 1) {
      return g_warp9_impulse_power_rates[(short)tenth_warp];
    }
    return g_warp9_warp_power_rates[(short)tenth_warp];
  }

  {
    uint power_rate;
    uint whole_warp_rate;
    if (engine == 1) {
      whole_warp_rate = g_whole_warp_impulse_power_rates[(short)whole_warp];
    }
    else {
      whole_warp_rate = g_whole_warp_power_rates[(short)whole_warp];
    }
    power_rate = whole_warp_rate;
    if ((short)tenth_warp == 0) {
      return power_rate;
    }
    {
      double fractional_rate = astro_warp_integer_power(state, 2, (short)(12 - whole_warp));
      fractional_rate *= (double)power_rate;
      fractional_rate /= (short)tenth_warp;
      power_rate += fractional_rate;
    }
    return power_rate;
  }
}

/** @brief Accumulates power cost across the components of a trip duration.
 *  @note DOS VA 0x6430c. */
double astro_warp_time_scaled_cost(undefined4 unused,int rate,int years,int months,int days,int hours,
            int minutes,int seconds)

{
  double cost;
  double total_cost;
  
  total_cost = 0.0;
  if (0 < years) {
    total_cost += (double)(years * (rate * 8760));
  }
  if (0 < months) {
    total_cost = (double)(months * (rate * 730)) + total_cost;
  }
  if (0 < days) {
    total_cost = (double)(days * (rate * 24)) + total_cost;
  }
  if (0 < hours) {
    total_cost = (double)(rate * hours) + total_cost;
  }
  if (0 < minutes) {
    total_cost = (double)((rate * minutes + 0x1e) / 0x3c) + total_cost;
  }
  if (0 < seconds) {
    total_cost = (double)((rate * seconds + 0x708) / 0xe10) + total_cost;
  }
  if (total_cost > 0.0) {
    *(undefined4 *)&cost = (*(undefined4 *)&total_cost);
    *((undefined4 *)&cost + 1) = (*(undefined4 *)((char *)&total_cost + 4));
  }
  else {
    *(undefined4 *)&cost = 0;
    *((undefined4 *)&cost + 1) = 0x3ff00000;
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
  
  if (engine == 1) {
    reserve = state->impulse_power;
    full_reserve = 2000000000;
  }
  else {
    reserve = state->warp_power;
    full_reserve = 200000000;
  }
  if (reserve == full_reserve) {
    scaled_power = astro_warp_integer_power((int)state,10,scale);
  }
  else {
    scaled_power = (double)reserve;
    scaled_power *= astro_warp_integer_power((int)state, 10, scale);
    scaled_power /= (double)full_reserve;
  }
  return scaled_power;
}
