/** @file weapons.h
 *  @brief Functions of space/weapons.cpp. */
#ifndef TREK_WEAPONS_H
#define TREK_WEAPONS_H
#include "types.h"

struct Vec3f;
class Camera;
struct CombatShip;
struct ShipBeam;
struct Star;
struct TorpedoFlight;

int weapons_beam_damage(int range, int power);
short weapons_beam_hit_roll(int range, int evasion);
void weapons_beams_update(CombatShip *ship);
void weapons_camera_rotate(Camera *rot);
void weapons_create_torpedoes(void);
void weapons_draw_star(int x,int y,int kind);
void weapons_draw_starfield(Star *stars);
void weapons_fire_beams(CombatShip *ship);
void weapons_fire_phasers(CombatShip *ship);
void weapons_fire_torpedo(CombatShip *ship, char target_lock, int spread);
void weapons_free_phasers(CombatShip *ship,int keep_model);
void weapons_free_torpedo_model(CombatShip *ship,int keep_model);
void weapons_free_torpedoes(void);
bool weapons_launcher_can_fire(CombatShip *ship, int launcher);
bool weapons_load_phasers(CombatShip *ship,char *anim_name);
void weapons_load_torpedo(CombatShip *ship, char *anim_file);
void weapons_matrix_to_angles(unsigned *heading, unsigned *pitch, unsigned *roll, float *m);
void weapons_mount_offset(CombatShip *ship,Vec3f *out,ShipBeam *mount);
void weapons_shield_gauges_update(int init);
void weapons_ship_hardpoint(CombatShip *ship, Vec3f *out, int index);
CombatShip *weapons_torpedo_find_target(TorpedoFlight *torpedo);
void weapons_torpedo_gauges_update(int init);
int weapons_torpedo_launcher_for(CombatShip *ship, CombatShip *target);
void weapons_torpedoes_cancel_for(CombatShip *ship);
void weapons_torpedoes_update(void);
int weapons_turn_step(int angle);

#endif
