/** @file flight.h
 *  @brief Functions of space/flight.cpp. */
#ifndef TREK_FLIGHT_H
#define TREK_FLIGHT_H
#include "types.h"

struct CombatShip;
struct ShipMotion;

void flight_apply_rotation(ShipMotion *ship);
void flight_combined_reactor_output(CombatShip *ship);
bool flight_ships_too_close(CombatShip *ship1, CombatShip *ship2);
void flight_smooth_controls(float *history, float *ch0, float *ch1, float *ch2, float *ch3);
unsigned char flight_smooth_value(float *history, float maxSpeed, float target);
void flight_update_engine_draw(CombatShip *ship);
void flight_update_max_speed(CombatShip *ship);

#endif
