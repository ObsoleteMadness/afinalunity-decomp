/** @file space.h
 *  @brief Functions of space/space.cpp. */
#ifndef TREK_SPACE_H
#define TREK_SPACE_H
#include <stdio.h>
#include "types.h"

class SpcEnv;
struct TacticDeltaCondition;
struct TacticPositionCondition;
struct TacticProximityCondition;
struct TacticSpeedCondition;
struct TacticWayCondition;

int saveio_enterprise(FILE *file,int loading);
bool space_combat_close(void);
bool space_combat_open(void);
SpcEnv *space_environment_create(void);
bool space_environment_destroy(void);
void space_load_block(FILE *file);
void space_panels_hide(void);
void space_panels_show(void);
int space_run_combat(void);
void space_save_block(FILE *file);
bool tactics_when_delay(TacticDeltaCondition *condition);
bool tactics_when_orientation_stub(void);
bool tactics_when_position(TacticPositionCondition *condition);
bool tactics_when_proximity(TacticProximityCondition *condition);
bool tactics_when_random(int *args);
bool tactics_when_speed(TacticSpeedCondition *condition);
bool tactics_when_waypoint(TacticWayCondition *condition);

#endif
