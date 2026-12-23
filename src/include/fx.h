/** @file fx.h
 *  @brief Functions of space/fx.cpp. */
#ifndef TREK_FX_H
#define TREK_FX_H
#include "types.h"

struct CombatShip;
class Damage;

void fx_apply_damage_texture(CombatShip *ship, int tex_idx);
void fx_apply_damage_textures(CombatShip *ship);
void fx_cloak_begin(CombatShip *ship);
void fx_cloak_expire(CombatShip *ship);
void fx_decloak_begin(CombatShip *ship);
void fx_detonation_countdown(CombatShip *ship);
void fx_explosion_start(CombatShip *ship);
void fx_explosion_step(CombatShip *ship);
void fx_free_alert_levels(void);
void fx_free_explosions(void);
void fx_free_ship_explosions(void);
void fx_free_tactics(void);
Damage *fx_load_damage_textures(char *file_name);
void fx_load_explosions(void);
void fx_load_space_background(const char *picture_name);
void fx_morph_reset(CombatShip *ship);
void fx_morph_step(CombatShip *ship, char reverse);
void fx_raise_shields_full(void);
void fx_restore_textures(CombatShip *ship);
void fx_set_alert_level(int level);
void fx_set_alert_level_quiet(int level);
void fx_set_cloak_level(CombatShip *ship, int cloak_level);
void fx_ship_destroyed(CombatShip *ship);
void fx_update_cloak(CombatShip *ship);
void fx_update_self_destruct(void);
void fx_update_ship_explosions(void);

#endif
