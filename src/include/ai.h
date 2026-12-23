/** @file ai.h
 *  @brief Prototypes of what the enemy ships decide, and the battle's balance */
#ifndef TREK_AI_H
#define TREK_AI_H
#include "types.h"

/** The balance of a battle as ai_battle_report_number sees it: the number of the battle script that the ships run
 *  (CombatShip::scripts).  Scripts 2 and 3 run when a side fires first. */
enum BattleScript {
    BATTLE_WEAPONS_LOCKED = 0,     /**< the player raises the shields and locks on */
    BATTLE_PLAYER_FIRES = 2, BATTLE_ENEMY_FIRES = 3,
    BATTLE_EVEN = 5, BATTLE_ENEMY_AHEAD = 6, BATTLE_PLAYER_AHEAD = 7, BATTLE_ENEMY_WINS = 9, BATTLE_PLAYER_WINS = 10,
    BATTLE_SHIP_DESTROYED = 11
};

class CTX;
struct CombatShip;
struct EngineeringUnit;
class Object;

void ai_aim_beside_target(CombatShip *ship, int amount);
int ai_battle_report_number(CombatShip *ship);
void ai_clear_hail(void);
byte ai_handle_pending_screen(void);
void ai_power_readiness_0(EngineeringUnit *self);
void ai_power_readiness_10(EngineeringUnit *self);
void ai_power_readiness_100(EngineeringUnit *self);
void ai_power_readiness_20(EngineeringUnit *self);
void ai_power_readiness_30(EngineeringUnit *self);
void ai_power_readiness_40(EngineeringUnit *self);
void ai_power_readiness_50(EngineeringUnit *self);
void ai_power_readiness_60(EngineeringUnit *self);
void ai_power_readiness_70(EngineeringUnit *self);
void ai_power_readiness_80(EngineeringUnit *self);
void ai_power_readiness_90(EngineeringUnit *self);
void ai_restore_combat_screen(void);
void ai_restore_ship_units(CombatShip *ship);
void ai_run_battle_script(CombatShip *ship,int number);
void ai_run_damaged_script(CTX *event);
void ai_run_destroyed_script(CTX *event);
char ai_run_ship_script(CombatShip *ship,int number);
void ai_set_delegate(uint screen,char enabled);
void ai_ship_reports(CombatShip *ship);
void ai_units_hold_power(EngineeringUnit *base, int *list);
void ai_units_raise_power(EngineeringUnit *base, int *list, float f);
void ai_units_reduce_power(EngineeringUnit *base, int *list, float f);
void ai_update_combat_tactics(CombatShip *ship_address);
void ai_use_object(Object *object);
void ai_warp_out_if_target_alive(CombatShip *ship);

#endif
