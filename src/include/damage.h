/** @file damage.h
 *  @brief Functions of engineer/damage.cpp. */
#ifndef TREK_DAMAGE_H
#define TREK_DAMAGE_H
#include "types.h"

/** damage_modify_system / damage_apply_command. */
enum DamageCommand { DAMAGE_REPAIR = 1, DAMAGE_DESTROY = 2, DAMAGE_ADD = 3, DAMAGE_REMOVE = 4 };

struct EngineeringUnit;
struct ListNode;
class SHIPUNIT;

int damage_best_computer_core(SHIPUNIT *ship_ptr);
int damage_get_system_average(SHIPUNIT *ship_ptr, int system_type);
int damage_leak_chance(unsigned int mode, int value);
void damage_modify_system(SHIPUNIT *ship_ptr, int system_type, int cmd);
void damage_play_unit_alert(EngineeringUnit *unit_ptr);
int damage_propulsion_rating(SHIPUNIT *ship_ptr);
int damage_shield_rating(SHIPUNIT *ship_ptr);
EngineeringUnit *damage_unit_concussion(ListNode *slot);
int damage_unit_power_percent(EngineeringUnit *unit);

#endif
