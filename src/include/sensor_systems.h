/** @file sensor_systems.h
 *  @brief The systems on the sensor panels. */
#ifndef SENSOR_SYSTEMS_H
#define SENSOR_SYSTEMS_H

/** The eleven systems of a ship that the sensor panels show: two gauges each (level, then damage), and
 *  the unit whose picture lights up. */
enum SensorSystem {
    SENSOR_PORT_SHIELDS = 0, SENSOR_STARBOARD_SHIELDS = 1, SENSOR_AFT_SHIELDS = 2, SENSOR_FORE_SHIELDS = 3, SENSOR_POWER = 4,
    SENSOR_IMPULSE = 5, SENSOR_AFT_TORPEDO = 6, SENSOR_AFT_PHASERS = 7, SENSOR_FORE_TORPEDO = 8, SENSOR_WARP = 9,
    SENSOR_FORE_PHASERS = 10, SENSOR_GAUGES = 11
};

/** The two gauges of a system, 0 to 1. */
struct SystemGauge { float level, damage; };

#endif
