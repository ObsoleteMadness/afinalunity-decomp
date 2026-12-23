/** @file space.h
 *  @brief Functions of space/space.cpp. */
#ifndef TREK_SPACE_H
#define TREK_SPACE_H
#include <stdio.h>
#include "types.h"

/** Pages of the tactical screen (g_space_page), by their tabs. */
enum SpacePage {
    SPACE_PAGE_SHIELDS = 0, SPACE_PAGE_TORPEDOES = 1, SPACE_PAGE_TARGET_SENSORS = 2, SPACE_PAGE_OVERVIEW = 3,
    SPACE_PAGE_TACTICS = 4, SPACE_PAGE_SHIP_SENSORS = 5
};

/** Alert levels (g_alert_level): each has a table of unit powers, level<n>.dat. */
enum AlertLevel { ALERT_LEVEL_0 = 0, ALERT_LEVEL_1 = 1, ALERT_LEVEL_2 = 2, ALERT_LEVEL_3 = 3, ALERT_SHIELDS_UP = 4, ALERT_LEVELS = 5 };

/** The combat screen of a starbase (g_viewscr_trigger_arg). */
#define COMBAT_SCREEN_STARBASE 0x50

#define COMBAT_SCREEN_DEFAULT 8         /**< when no script names one */

/** Bits of g_space_flags: which of the two combat screens are loaded, and which was opened from which. */
enum SpaceFlag {
    ENGINEERING_LOADED = 1, TACTICAL_FROM_ENGINEERING = 2, TACTICAL_LOADED = 4, ENGINEERING_FROM_TACTICAL = 8
};

class SpcEnv;
struct TacticDeltaCondition;
struct TacticOrientationCondition;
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
bool tactics_when_orientation(TacticOrientationCondition *condition);
bool tactics_when_orientation_stub(void);
bool tactics_when_position(TacticPositionCondition *condition);
bool tactics_when_proximity(TacticProximityCondition *condition);
bool tactics_when_random(int *args);
bool tactics_when_speed(TacticSpeedCondition *condition);
bool tactics_when_waypoint(TacticWayCondition *condition);

#endif
