/** @file sensor.h
 *  @brief Functions of bridge/sensor.cpp. */
#ifndef TREK_SENSOR_H
#define TREK_SENSOR_H
#include <stdio.h>
#include "types.h"

class AstroCourse;
struct AstroLocation;

int saveio_travel_history(FILE *f, int size);
void sensor_add_entry(char *name, char *text, int mode, AstroCourse *course, AstroLocation *place, signed char flags);

#endif
