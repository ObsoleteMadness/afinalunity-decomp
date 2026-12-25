/** @file shields.h
 *  @brief Functions of space/shields.cpp. */
#ifndef TREK_SHIELDS_H
#define TREK_SHIELDS_H
#include "types.h"

struct Vec3f;
struct CombatShip;

void shields_start(CombatShip *ship, Vec3f *pos, int side);
void shields_update(CombatShip *ship);

#endif
