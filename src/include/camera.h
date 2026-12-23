/** @file camera.h
 *  @brief Functions of space/camera.cpp. */
#ifndef TREK_CAMERA_H
#define TREK_CAMERA_H
#include "types.h"

struct CombatShip;
struct EngineeringUnit;

void camera_aim_at_target(void);
void camera_auto_cycle(void);
void camera_bind_scanner_ship(CombatShip *ship);
void camera_clear_scanner_ships(void);
void camera_create(void);
void camera_cut_to(CombatShip *ship, int mode);
void camera_frame_all_ships(void);
void camera_free(void);
bool camera_mode_all_ships(void);
bool camera_mode_bottom(void);
char camera_mode_fly_in(void);
bool camera_mode_front(void);
bool camera_mode_hold(void);
bool camera_mode_over_shoulder(void);
bool camera_mode_port(void);
bool camera_mode_rear_chase(void);
char camera_mode_roll_orbit(void);
bool camera_mode_starboard(void);
bool camera_mode_static_first(void);
bool camera_mode_static_second(void);
bool camera_mode_top(void);
bool camera_mode_torpedo(void);
bool camera_mode_turret(void);
bool camera_mode_user_orbit(void);
char camera_mode_yaw_orbit(void);
void camera_own_system_gauges(EngineeringUnit *ship,float *gauges);
void camera_pick_from_stack(void);
bool camera_place_behind_turret(void);
void camera_place_horizontal(CombatShip *ship, uint angle, float dist);
void camera_place_vertical(CombatShip *ship, uint angle, float dist, char flip_up);
void camera_push_out_of_ship(void);
void camera_remove_ship(CombatShip *ship);
void camera_request(CombatShip *ship, int mode, int priority);
void camera_reset_view(void);
CombatShip *camera_ship_in_range(void);
void camera_stack_clear(void);
void camera_step_orbit(int delta_angle);
void camera_target_system_gauges(EngineeringUnit *ship,float *gauges);
void camera_try_warp_out(CombatShip *ship);
void camera_unit_group_gauge(EngineeringUnit *units, int *ids, float *out);
void camera_update(void);
bool camera_within_distance(float *pos_a, float *pos_b, float max_dist);

#endif
